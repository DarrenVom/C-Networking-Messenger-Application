#include "fileManipulation.h"

using namespace std::filesystem;
fileManipulation::fileManipulation(const std::string& filename)
    : m_filename(filename)
{
    //For final release, use commented code instead. 
    std::filesystem::path exePath = wxStandardPaths::Get().GetExecutablePath().ToStdString();
    //std::string base = wxStandardPaths::Get().GetUserDataDir().ToStdString();
    std::filesystem::path appFolder = exePath.parent_path().parent_path().parent_path();
    //m_baseDir = (std::filesystem::path(base) / "savedEndPoints").string();
    m_baseDir = (appFolder / "savedEndPoints").string();
    m_roomFolder = m_baseDir;
}

void fileManipulation::setRoom(const std::string& ipPort) {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::string sanitized = sanitizeName(ipPort);
    m_roomFolder = (std::filesystem::path(m_baseDir) / sanitized).string();
    m_filename = (std::filesystem::path(m_roomFolder)  /  (getTodayDateString() + ".txt")).string();

}

//This function replaces characters that cant be used in file names with '_' from the endpoint.
std::string fileManipulation::sanitizeName(const std::string& raw) const
{
    std::string clean = raw;
    for (char& c : clean) {
        if (c == ':' || c == '/' || c == '\\') {
            c = '_';
        }
    }
    return clean;
}

//This function gets today's date and returns it using a formatted string. 
std::string fileManipulation::getTodayDateString() const 
{
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm local_tm{};
    #ifdef _WIN32
        localtime_s(&local_tm, &now_c);
    #else
        localtime_r(&now_c, &local_tm);
    #endif

    std::ostringstream oss;
    oss << std::put_time(&local_tm, "%Y-%m-%d");
    return oss.str();

}

// This function creates a folder in SavedEndPoints that contains IP and Port data.
bool fileManipulation::makeFolder(const std::string& ipPortRoom)
{
    try {
    // automatically creates savedEndPoints folder if it doesn't exist. 
        std::lock_guard<std::mutex> lock(m_fileMutex);
        m_roomFolder = (std::filesystem::path(m_baseDir)  /  sanitizeName(ipPortRoom)).string();
        create_directories(m_roomFolder);
        return true;
    } catch(std::exception&) {
        return false;
    }


}

// This is the file writer.
bool fileManipulation::writeText(const std::string& message)
{
    try { 
        std::lock_guard<std::mutex> lock(m_fileMutex);
        create_directories(m_roomFolder);
        m_filename = (std::filesystem::path(m_roomFolder) / (getTodayDateString() + ".txt")).string();

        std::ofstream out(m_filename, std::ios::app);
        if (out.is_open()) {
            out << message << "\n";
            return true;
        } else {
            return false;
        }
     } catch(std::exception& e) {
        return false;
     }
}

// This is the file reader. 
std::vector<std::string> fileManipulation::loadDateLines(const std::string& dateStr) 
{
    
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::vector<std::string> lines;
    std::string filePath = (std::filesystem::path(m_roomFolder) / (dateStr + ".txt")).string();

    std::ifstream in(filePath);
    std::string line;
    while(std::getline(in, line)) {
        lines.push_back(line);
    }
    return lines;
}

// returns the active file's most recent day of chat messages. 
std::vector<std::string> fileManipulation::loadAllLines() {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::vector<std::string> lines;
    std::ifstream in(m_filename);
    std::string line;
    while (std::getline(in, line)) {
        lines.push_back(line);
    }
    return lines;

}

// This function returns all dates inside the active or used folder.
std::vector<std::string> fileManipulation::getSavedDates() 
{
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::vector<std::string> dates;
    if(!exists(m_roomFolder)) {
        return dates;
    }
    for (const auto& entry : directory_iterator(m_roomFolder)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") {
            dates.push_back(entry.path().stem().string());
        
        }
    }
    std::sort(dates.begin(), dates.end());
    return dates;
}

// This function loads all endpoints located in the history folder and saves it in a vector
std::vector<std::string> fileManipulation::loadEndpoints() {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::filesystem::path endpointsPath = m_baseDir;
    std::vector<std::string> endpoints;
    if (!std::filesystem::exists(endpointsPath)) {
        return endpoints;
    }
    for (const auto& entry : std::filesystem::directory_iterator(endpointsPath)) {
        if (entry.is_directory()) {
            std::string endpoint = entry.path().filename().string();
            size_t lastUnderscore = endpoint.rfind('_');
            if(lastUnderscore != std::string::npos) {
                endpoint[lastUnderscore] = ':';
            }
            endpoints.push_back(endpoint);
        }
    }
    std::sort(endpoints.begin(), endpoints.end());
    return endpoints;

}

void fileManipulation::clearHistory() {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    m_filename = (std::filesystem::path(m_roomFolder) / (getTodayDateString() + ".txt")).string();

    std::ofstream out(m_filename, std::ios::trunc);

}

/*
This function deletes all the contents and history of each room or IP. 
*/

bool fileManipulation::deleteRoom(const std::string& ipPort) {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::string sanitized = sanitizeName(ipPort);
    std::filesystem::path targetFolder = std::filesystem::path(m_baseDir) / sanitized;
    if (std::filesystem::exists(targetFolder)) { // checks if the target folder exists and proceeds to remove the contents. 
        std::error_code ec;
        bool deleted = std::filesystem::remove_all(targetFolder, ec) > 0 && !ec;
        if (deleted && m_roomFolder == targetFolder.string()) {
            m_roomFolder = m_baseDir; // sets the current folder to the base directory.
        }
        return deleted;
    }
    return false; // returns false if the targetFolder does not exist 
}

/* 

This function saves a nickname entered by the user. It handles two arguments:

* The nickname will be stored in the folder associated with the IP and port stored in the first argument.
* If the nickname is empty, the nickname file will be removed, and the return statement will execute. 
* When the file is opened, the second parameter in ofstream will cause the file's contents to be erased. 
*/

bool fileManipulation::saveNickname(const std::string& ipPort, const std::string& nickname) {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::filesystem::path folder = (std::filesystem::path(m_baseDir) / sanitizeName(ipPort)).string();
    std::filesystem::path nicknameFile = (std::filesystem::path(folder) / "nickname.txt").string(); // Saves the path to be used in the creation of the file.
    if(!std::filesystem::exists(folder)) { // checks if the folder exists, if not, the folder is created.
        std::filesystem::create_directories(folder);
    }
    if(nickname.empty()) { // if the nickname entered by the user is empty, the file is removed. 
            std::filesystem::remove(nicknameFile);
            return true;
    }
    std::ofstream output(nicknameFile, std::ios::trunc); // when the file is opened, all the contents inside are erased (std::ios::trunc)
    if(output.is_open()) { // if the file is open, the nickname is written inside the file and closed. 
        output << nickname;
        output.close();
        return true;
    } else {
        output.close(); 
        return false;

    }
}

std::string fileManipulation::loadNickname(const std::string& ipPort) {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::filesystem::path folder = (std::filesystem::path(m_baseDir) / sanitizeName(ipPort)).string();
    std::filesystem::path file = (std::filesystem::path(folder) / "nickname.txt").string();
    std::ifstream readFile(file);
    std::string nickname;
    if(readFile.is_open()) {
        std::getline(readFile, nickname);
    } 
    return nickname;
}






