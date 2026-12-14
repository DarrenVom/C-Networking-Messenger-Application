#ifndef __fileManipulation__
#define __fileManipulation__

#include <fstream>
#include <mutex>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <wx/stdpaths.h>


/*

The plan for filemanipulation is to create a class that saves and write information sorted 
by IP, port number, date, and time of day. Folders will be made based on the IP and Port of
the host. File names will be created based on the date. 


*/
class fileManipulation {
    public:
        explicit fileManipulation(const std::string& ipPortRoom = "default");
        
        bool makeFolder(const std::string& ipPortFolder);
        bool writeText(const std::string& message);
        bool saveNickname(const std::string& ipPort, const std::string& nickname);

        std::string loadNickname(const std::string& ipPort);

        std::vector<std::string> loadAllLines();
        std::vector<std::string> loadDateLines(const std::string& dateStr);
        std::vector<std::string> getSavedDates();
        std::vector<std::string> loadEndpoints();

        void clearHistory();
        void setRoom(const std::string& ipPort);
        
        bool deleteRoom(const std::string& ipPort);
        

    private:
        std::string m_filename;
        std::string m_baseDir;
        std::mutex m_fileMutex;

        std::string sanitizeName(const std::string& raw) const;
        std::string getTodayDateString() const;
        std::string m_roomFolder;
        std::vector<std::string> savedEndPoints;




        

     



};
#endif // __fileManipulation__
