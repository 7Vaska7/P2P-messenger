#pragma once
#include <string>
#include <winsock2.h>
#include <WS2tcpip.h>
#include <commdlg.h>
#include <filesystem>
#include <fstream>
#include <shlobj.h>
#include <cstdint>
#include <thread>

#include "MessegesOutMutexClass.h"

#pragma comment(lib, "comdlg32.lib")

namespace fs = std::filesystem;

class FileWorker
{
private:
    std::string clientIP;

    fs::path downLoadToPath;
    fs::path downLoadFromPath;

public:
    std::atomic<bool> canDownload;

    FileWorker(std::string& IP);
    fs::path getDownloadPathSys();

    fs::path getDownloadFromPath() const;

    void setDownloadFromPath(std::string path);

    void seedFile();
    void downLoadFile(MessegesMutex& mmIn);

    static std::string selectFile();
    static std::string getFileName(const std::string& path);
};

