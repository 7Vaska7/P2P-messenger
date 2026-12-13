#include "FileWorker.h"

#define DOWNLOAD_PORT 25017

FileWorker::FileWorker(std::string& IP)
{
    downLoadToPath = getDownloadPathSys();
    downLoadFromPath = "";
    canDownload = false;
    clientIP = IP;
}

fs::path FileWorker::getDownloadPathSys()
{
    PWSTR raw_path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads, 0, nullptr, &raw_path))) 
    {
        fs::path result(raw_path);
        CoTaskMemFree(raw_path);
        return result;
    }
    return {};
}

fs::path FileWorker::getDownloadFromPath() const
{
    return downLoadFromPath;
}

void FileWorker::setDownloadFromPath(std::string path)
{
    downLoadFromPath = path;
}


std::string FileWorker::selectFile()
{
    wchar_t fileName[MAX_PATH] = L"";

    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;

    ofn.lpstrFilter = L"Все файлы (*.*)\0";
    ofn.nFilterIndex = 1;

    ofn.lpstrTitle = L"Выберите файл";

    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    GetOpenFileNameW(&ofn);

    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, fileName, -1, NULL, 0, NULL, NULL);
    std::string strTo(sizeNeeded - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, fileName, -1, &strTo[0], sizeNeeded, NULL, NULL);

    return strTo;
}

std::string FileWorker::getFileName(const std::string& path)
{
    fs::path p(path);

    std::string fileNameToSent = p.filename().string();

    return fileNameToSent;
}

void FileWorker::seedFile()
{
    std::thread([this]() {
        SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        sockaddr_in clientAddr{};
        clientAddr.sin_family = AF_INET;
        clientAddr.sin_port = htons(DOWNLOAD_PORT);
        clientAddr.sin_addr.s_addr = INADDR_ANY;
        inet_pton(AF_INET, clientIP.c_str(), &clientAddr.sin_addr);

        int clientAddrSize = sizeof(clientAddr);

        int iResult = connect(clientSocket, reinterpret_cast<sockaddr*>(&clientAddr), clientAddrSize);

        std::ifstream file(downLoadFromPath, std::ios::binary);
        if (!file.is_open())
        {
            closesocket(clientSocket);
            canDownload = true;
            return;
        }

        constexpr size_t CHUNK_SIZE = 65536;
        std::vector<char> buffer(CHUNK_SIZE);

        int totalTotalSent = 0;
        int totalSent = 0;

        std::string fileName = downLoadFromPath.filename().string();
        uint64_t fileSize = fs::file_size(downLoadFromPath);
        std::string header = std::to_string(fileSize) + "\n" + fileName + "\n";

        while (totalSent < static_cast<int>(header.size()))
        {
            int sent = send(clientSocket, header.data() + totalSent, static_cast<int>(header.length() - totalSent), 0);

            if (sent == SOCKET_ERROR || sent == 0) 
            {
                return ;
            }

            totalSent += sent;
        }


        while (file.read(buffer.data(), static_cast<std::streamsize>(buffer.size())) || file.gcount() > 0)
        {
            int bytesToSend = static_cast<int>(file.gcount());
            totalSent = 0;

            while (totalSent < bytesToSend)
            {
                int sent = send(clientSocket, buffer.data() + totalSent, static_cast<int>(bytesToSend - totalSent), 0);

                if (sent == SOCKET_ERROR || sent == 0) 
                {
                    return ;
                }

                totalSent += sent;
            }
        }
        
        file.close();
        closesocket(clientSocket);

        }).detach();
}

void FileWorker::downLoadFile(MessegesMutex& mmIn)
{
    if (canDownload == false)
    {
        return;
    }

    canDownload = false;


    std::thread([this, &mmIn]() {

        mmIn.push("\r\x1b[2K");
        mmIn.push("\nFILE: Download Start\n");
        mmIn.push("\n>> ");
        mmIn.push(MessageType::Command, "Copy");

        SOCKET lisSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (lisSocket == INVALID_SOCKET)
        {
            canDownload = true;
            return;
        }

        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(DOWNLOAD_PORT);
        serverAddr.sin_addr.s_addr = INADDR_ANY;

        if (bind(lisSocket, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR)
        {
            closesocket(lisSocket);
            canDownload = true;
            return;
        }

        if (listen(lisSocket, SOMAXCONN) == SOCKET_ERROR)
        {
            closesocket(lisSocket);
            canDownload = true;
            return;
        }

        sockaddr_in clientAddr{};
        int clientAddrSize = sizeof(clientAddr);
        SOCKET clientSocket = accept(lisSocket, reinterpret_cast<sockaddr*>(&clientAddr), &clientAddrSize);

        closesocket(lisSocket);

        if (clientSocket == INVALID_SOCKET)
        {
            canDownload = true;
            return;
        }

        char sizeBuf[64];
        int sizeReceived = 0;

        while (sizeReceived < sizeof(sizeBuf))
        {
            int n = recv(
                clientSocket,
                sizeBuf + sizeReceived,
                static_cast<int>(sizeof(sizeBuf) - sizeReceived),
                0
            );
            if (n <= 0)
                return;

            sizeReceived += static_cast<int>(n);
        }

        uint64_t fileSize;

        bool isSizeComplete = false;
        std::string fileSizeString;
        std::string fileName;

        int i = 0;
        for (; i < 64; i++)
        {
            if (!isSizeComplete)
            {
                if (sizeBuf[i] == '\n')
                {
                    isSizeComplete = true;
                    continue;
                }
                fileSizeString += sizeBuf[i];
            }
            else
            {
                if (sizeBuf[i] == '\n')
                {
                    i++;
                    break;
                }
                fileName += sizeBuf[i];
            }
        }

        fileSize = std::stoull(fileSizeString, nullptr, 10);

        std::ofstream file(downLoadToPath / fileName, std::ios::out | std::ios::binary | std::ios::trunc);
        uint64_t totalReceived = 0;

        for (; i < 64 && totalReceived < fileSize; i++)
        {
            char c = sizeBuf[i];
            file.write(&c, 1);
            totalReceived++;
        }

        constexpr size_t CHUNK_SIZE = 65536;
        std::vector<char> buffer(CHUNK_SIZE);


        while (totalReceived < fileSize)
        {
            int received = recv(
                clientSocket,
                buffer.data(),
                static_cast<int>(buffer.size()),
                0
            );

            if (received == 0)
                break;

            file.write(buffer.data(), received);

            totalReceived += static_cast<uint64_t>(received);
        }

        file.close();
        closesocket(clientSocket);
        canDownload = true;

        mmIn.push("\r\x1b[2K");
        mmIn.push("\nFILE: Download End\n");
        mmIn.push("\n>> ");
        mmIn.push(MessageType::Command, "Copy");
        }).detach();
}