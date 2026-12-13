#include "ServerUtils.h"

#define DEFAULT_BUFLEN 512

void ServerUtils::messegeGetHandler(SOCKET& clientSocket, MessegesMutex& mmIn, FileWorker& fileWorker)
{
    SystemMessegesHandler sysHandler;

    bool getResult;

    char recvbuf[DEFAULT_BUFLEN];
    int recvbuflen = DEFAULT_BUFLEN;

    while (true)
    {
        std::string body;
        getResult = messegeGet(clientSocket, body);
        if (getResult > 0)
        {
            uint8_t typeInt = 0;

            std::memcpy(&typeInt, body.data(), 1);

            body.erase(0, 1);

            MessageType typeMessage = static_cast<MessageType>(typeInt);

            if (typeMessage == MessageType::System)
            {
                if (body == "Leave")
                {
                    sysHandler.SystemLeave(mmIn);
                    break;
                }
            }
            if (typeMessage == MessageType::File)
            {
                if (body == "Can")
                {
                    fileWorker.canDownload = true;
                    continue;
                }
                else if (body == "Seeding")
                {
                    fileWorker.seedFile();
                }
            }

            Messege msg(typeMessage, body);
            mmIn.push(msg);
        }
        else if (getResult == 0)
        {
            mmIn.push(MessageType::Message, "\n\nConnection closed\n");
            mmIn.push(MessageType::System, "Leave");
            break;
        }
        else
        {
            mmIn.push(MessageType::Message, "\n\nrecv failed\n");
            mmIn.push(MessageType::System, "Leave");
            break;
        }
    }
}

bool ServerUtils::messegeGet(SOCKET& clientSocket, std::string& outData)
{
    char sizeBuf[4];
    size_t sizeReceived = 0;

    while (sizeReceived < sizeof(sizeBuf))
    {
        int n = recv(
            clientSocket,
            sizeBuf + sizeReceived,
            static_cast<int>(sizeof(sizeBuf) - sizeReceived),
            0
        );
        if (n <= 0)
            return false;

        sizeReceived += static_cast<size_t>(n);
    }

    uint32_t netSize = 0;
    std::memcpy(&netSize, sizeBuf, sizeof(netSize));
    uint32_t dataSize = ntohl(netSize);

    outData.resize(dataSize);
    size_t totalReceived = 0;

    while (totalReceived < dataSize) 
    {
        int received = recv(
            clientSocket,
            outData.data() + totalReceived,
            static_cast<int>(dataSize - totalReceived),
            0
        );

        if (received == SOCKET_ERROR) 
        {
            return false;
        }
        if (received == 0) 
        {
            return false;
        }

        totalReceived += received;
    }

    return true;
}

void ServerUtils::messegeOutHendler(SOCKET& clientSocket, MessegesMutex& mmIn, MessegesMutex& mmOut, FileWorker& fileWorker)
{
    int iResult;

    Messege outMessege;

    while (true)
    {
        outMessege = mmOut.pop();

        std::string outMessegeString = outMessege.getMessege();
        uint8_t type = static_cast<uint8_t>(outMessege.getMessageType());

        if (outMessege.size() != 0)
        {
            if (outMessege.getMessageType() == MessageType::File && outMessegeString[0] == '+')
            {
                fileWorker.setDownloadFromPath(outMessegeString.substr(1));
                continue;
            }
            else if (outMessege.getMessageType() == MessageType::File && outMessegeString == "Download")
            {
                fileWorker.downLoadFile(mmIn);
                continue;
            }

            bool isSended = messegeSender(clientSocket, outMessegeString, type);

            if (!isSended)
            {
                messegeSender(clientSocket, outMessegeString, type);
            }
        }
    }
}

bool ServerUtils::messegeSender(SOCKET& clientSocket, std::string_view mOut, uint8_t type)
{
    uint32_t payloadLen = static_cast<uint32_t>(1 + mOut.size());
    uint32_t netLen = htonl(payloadLen);

    std::string packet;
    packet.reserve(sizeof(netLen) + payloadLen);
    packet.append(reinterpret_cast<const char*>(&netLen), sizeof(netLen));
    packet.push_back(static_cast<char>(type));
    packet.append(mOut);

    size_t totalSent = 0;
    size_t dataSize = packet.size();
    const char* dataPtr = packet.data();

    while (totalSent < dataSize) {
        int sent = send(clientSocket, dataPtr + totalSent, static_cast<int>(dataSize - totalSent), 0);

        if (sent == SOCKET_ERROR || sent == 0) {
            return false;
        }

        totalSent += sent;
    }

    return true;
}

int ServerUtils::waitReturnIP(int port)
{
    char recvbuf[DEFAULT_BUFLEN];
    int recvbuflen = DEFAULT_BUFLEN;
    sockaddr_in sender{};
    int senderLen = sizeof(sender);

    SOCKET socketFull = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    BOOL broadcast = TRUE;
    setsockopt(socketFull, SOL_SOCKET, SO_BROADCAST, (const char*)&broadcast, sizeof(broadcast));

    BOOL reuse = TRUE;
    setsockopt(socketFull, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(socketFull,
        (SOCKADDR*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        wprintf(L"bind failed with error: %ld\n", WSAGetLastError());
        closesocket(socketFull);
        WSACleanup();
        return 1;
    }

    while (true)
    {
        senderLen = sizeof(sender);

        int iResult = recvfrom(
            socketFull,
            recvbuf,
            DEFAULT_BUFLEN - 1,
            0,
            reinterpret_cast<sockaddr*>(&sender),
            &senderLen
        );

        if (iResult == SOCKET_ERROR)
        {
            wprintf(L"recvfrom failed: %ld\n", WSAGetLastError());
            break;
        }

        recvbuf[iResult] = '\0';

        if (strcmp(recvbuf, "DISCOVER") == 0)
        {
            const char* response = "AVAILABLE";

            int sendResult = sendto(
                socketFull,
                response,
                static_cast<int>(strlen(response)),
                0,
                reinterpret_cast<sockaddr*>(&sender),
                senderLen
            );

            if (sendResult == SOCKET_ERROR)
            {
                wprintf(L"sendto failed: %ld\n", WSAGetLastError());
            }
        }
    }

    return 0;
}

std::vector<std::pair<std::string, std::string>> ServerUtils::getIPs(SOCKET IPsock, sockaddr_in broadcastAddr)
{
    std::vector<std::pair<std::string, std::string>> IPs;

    sockaddr_in senderAddr{};
    int senderAddrLen = sizeof(senderAddr);
    char recvbuf[512];
    int recvbuflen = 512;

    const char* response = "DISCOVER";

    int sendResult = sendto(
        IPsock,
        response,
        static_cast<int>(strlen(response)),
        0,
        reinterpret_cast<sockaddr*>(&broadcastAddr),
        sizeof(broadcastAddr)
    );

    while (true)
    {
        senderAddrLen = sizeof(senderAddr);
        int resultRecv = recvfrom(IPsock, recvbuf, recvbuflen - 1, NULL, (sockaddr*)&senderAddr, &senderAddrLen);

        if (resultRecv == SOCKET_ERROR)
        {
            int error = WSAGetLastError();
            if (error == WSAETIMEDOUT)
            {
                break;
            }
            else
            {
                std::cerr << "Error recvfrom: " << error << std::endl;
                break;
            }
        }
        else
        {
            recvbuf[resultRecv] = '\0';
            char ipStr[INET_ADDRSTRLEN]{};
            inet_ntop(AF_INET, &senderAddr.sin_addr, ipStr, sizeof(ipStr));

            IPs.push_back({ ipStr, recvbuf });
        }
    }

    return IPs;
}