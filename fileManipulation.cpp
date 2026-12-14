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
    m_baseDir = (appFolder / "savedEndPoints").string(); // the base folder where the IP:Port is stored. 
    m_roomFolder = m_baseDir; 
}

// This function sets the room or current working directory based on the string passed into the function.
void fileManipulation::setRoom(const std::string& ipPort) {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::string sanitized = sanitizeName(ipPort);
    m_roomFolder = (std::filesystem::path(m_baseDir) / sanitized).string();
    m_filename = (std::filesystem::path(m_roomFolder)  /  (getTodayDateString() + ".txt")).string();

}

//This function replaces characters that can't be used in file names with '_' from the endpoint.
std::string fileManipulation::sanitizeName(const std::string& raw) const
{
    std::string clean = raw; // the clean string is looped and searched for characters that don't work in file names.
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
    #ifdef _WIN32 // OS dependenant 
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

// This is the file writer function. The message is passed and written in today's file.
bool fileManipulation::writeText(const std::string& message)
{
    try { 
        std::lock_guard<std::mutex> lock(m_fileMutex);
        create_directories(m_roomFolder); // this function creates the directory if it doesn't exist already. 
        m_filename = (std::filesystem::path(m_roomFolder) / (getTodayDateString() + ".txt")).string(); // the filename and path is created.

        std::ofstream out(m_filename, std::ios::app); // the file is created or opened with (std::ios::app) meaning that it is opened with the intention of appending.
        if (out.is_open()) {
            out << message << "\n";
            return true;
        } else {
            return false;
        }
     } catch(std::exception& e) { // if an error occurs, the function returns false. 
        return false;
     }
}

// This is the file reader. This function reads files based on the date.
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

// This function returns all lines written inside the save file of m_filename. By default, it is the active room or today's chat.
std::vector<std::string> fileManipulation::loadAllLines() {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::vector<std::string> lines;
    std::ifstream in(m_filename);
    std::string line; // every line is stored inside a vector and returned. 
    while (std::getline(in, line)) 
        lines.push_back(line);
    
    return lines;

}

// This function returns all dates inside the active or used folder.
std::vector<std::string> fileManipulation::getSavedDates() 
{
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::vector<std::string> dates;
    if(!exists(m_roomFolder)) {
        return dates;
    } // this statement loops through all dates inside the active folder or IP:Port folder and stores it in vector 
    for (const auto& entry : directory_iterator(m_roomFolder)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") {
            dates.push_back(entry.path().stem().string());
        
        }
    }
    // the dates are sorted inside the vector, and the vector is returned. 
    std::sort(dates.begin(), dates.end());
    return dates; 
}

// This function loads all endpoints located in the history folder and saves it in vector.
std::vector<std::string> fileManipulation::loadEndpoints() {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::filesystem::path endpointsPath = m_baseDir;
    std::vector<std::string> endpoints;
    // if the path doesnt exist, then the function returns an empty vector of endpoints. 
    if (!std::filesystem::exists(endpointsPath)) {
        return endpoints;
    } // this statement loops through the directories stored inside the folder of endpoints and stories it in the vector.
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
    std::sort(endpoints.begin(), endpoints.end()); // the order of endpoints is sorted through this function using these iterators
    return endpoints; // the function returns the vector of endpoints. 

}

//This function clears the chat history of today. 
void fileManipulation::clearHistory() {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    // The path to today's history of the current working room folder  is stored inside the variable (m_filename)
    m_filename = (std::filesystem::path(m_roomFolder) / (getTodayDateString() + ".txt")).string();

    std::ofstream out(m_filename, std::ios::trunc); // the second parameter causes the file's contents to be erased


}

// This function deletes all the history and contents associated with the IP and Port. 
bool fileManipulation::deleteRoom(const std::string& ipPort) {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    std::string sanitized = sanitizeName(ipPort);
    std::filesystem::path targetFolder = std::filesystem::path(m_baseDir) / sanitized;
    if (std::filesystem::exists(targetFolder)) { // if the target folder exists then all the contents inside are removed. 
        std::error_code ec;
        bool deleted = std::filesystem::remove_all(targetFolder, ec) > 0 && !ec;
        if (deleted && m_roomFolder == targetFolder.string()) {
            m_roomFolder = m_baseDir; // the current roomFolder is set to the base directory of file operations. 
        }
        return deleted;
    }
    return false;
}

// This function saves the nickname passed in second argument for the IP and port of the first argument. 
bool fileManipulation::saveNickname(const std::string& ipPort, const std::string& nickname) {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    // The path to the folder and nicknameFile is stored and called in conditional statements.
    std::filesystem::path folder = (std::filesystem::path(m_baseDir) / sanitizeName(ipPort)).string();
    std::filesystem::path nicknameFile = (std::filesystem::path(folder) / "nickname.txt").string();
    if(!std::filesystem::exists(folder)) { // if the folder does not exist, then it is created. 
        std::filesystem::create_directories(folder);
    }
    if(nickname.empty()) { // if the user entered a empty nickname, the nickname file is removed. 
            std::filesystem::remove(nicknameFile);
            return true;
    }
    std::ofstream output(nicknameFile, std::ios::trunc); // all of the contents inside the file are erased (std::ios::trunc)
    if(output.is_open()) { // if the file is open, the nickname is written inside the file and closed. 
        output << nickname;
        output.close();
        return true;
    } else {
        output.close();
        return false;

    }
}

// This function open the file where the nickname is stored and returns the stored nickname. 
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

