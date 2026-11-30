#include <iostream>
#include <winsock2.h>
#include <WS2tcpip.h>
#include <string>
#include <thread>
#include <future>

#include "MessageClass.h"
#include "NetworkUtilsP.h"
#include "ServerUtils.h"
#include "MessegesOutMutexClass.h"

#pragma comment(lib, "Ws2_32.lib")

inline constexpr uint16_t DEFAULT_PORT = 27015;
inline constexpr uint16_t DEFAULT_PORT_UDP = DEFAULT_PORT + 1;

int startServer(MessegesMutex& mmOut, MessegesMutex& mmIn, std::promise<void> clientPromise)
{
    WSADATA wsaData;

    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        std::cout << "WSAStartup failed: " << result << '\n';
        return 1;
    }

    std::thread ipReturnerT(&ServerUtils::waitReturnIP, DEFAULT_PORT_UDP);

    SOCKET lisSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    std::string local_ip = getLocalIp();

    sockaddr_in service{};
    service.sin_family = AF_INET;
    service.sin_port = htons(DEFAULT_PORT);
    service.sin_addr.s_addr = INADDR_ANY;
    inet_pton(AF_INET, local_ip.c_str(), &service.sin_addr);

    if (::bind(lisSocket,
        (SOCKADDR*)&service, sizeof(service)) == SOCKET_ERROR) {
        wprintf(L"bind failed with error: %ld\n", WSAGetLastError());
        closesocket(lisSocket);
        WSACleanup();
        return 1;
    }

    ServerUtils serverUtils;

    SOCKET IPsock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (IPsock == INVALID_SOCKET) {
        std::cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }
    BOOL broadcast = TRUE;
    setsockopt(IPsock, SOL_SOCKET, SO_BROADCAST, (const char*)&broadcast, sizeof(broadcast));

    DWORD timeout = 3000;
    if (setsockopt(IPsock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout)) == SOCKET_ERROR) {
        std::cerr << "Error setsockopt: " << WSAGetLastError() << std::endl;
    }

    sockaddr_in localUdpAddr{};
    localUdpAddr.sin_family = AF_INET;
    localUdpAddr.sin_port = htons(0);
    localUdpAddr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(IPsock, reinterpret_cast<sockaddr*>(&localUdpAddr), sizeof(localUdpAddr)) == SOCKET_ERROR) {
        std::cerr << "Error bind IPsock: " << WSAGetLastError() << "\n";
    }

    sockaddr_in broadcastAddr{};
    broadcastAddr.sin_family = AF_INET;
    broadcastAddr.sin_port = htons(DEFAULT_PORT_UDP);
    broadcastAddr.sin_addr.s_addr = INADDR_BROADCAST;

    std::string userIPInput;
    std::vector<std::pair<std::string, std::string>> availavleIPs;
    std::string fullIP;

    while (true)
    {
        std::cout << "Your local IP: " << local_ip << '\n';
        
        availavleIPs = serverUtils.getIPs(IPsock, broadcastAddr);

        {
            int counter = 0;

            for (const auto& IP : availavleIPs)
            {
                counter++;

                std::cout << counter << " IP: " << IP.first << " Is " << IP.second << "\n";
            }
        }

        std::cout << "\nEnter the number that corresponds to the desired IP (or enter your own option): ";
        std::cin >> userIPInput;

        bool isIndex = false;
        int index = 0;
        try
        {
            size_t processedChars = 0;
            index = std::stoi(userIPInput, &processedChars);

            if (processedChars == userIPInput.size())
            {
                isIndex = true;
            }
        }
        catch (...)
        {
            isIndex = false;
        }

        if (userIPInput == "r")
            std::cout << "\n\n\n\n" << std::flush;
        if (isIndex && index >= 1 && index <= static_cast<int>(availavleIPs.size()))
        {
            fullIP = availavleIPs[index - 1].first;
            break;
        }
        else
        {
            fullIP = userIPInput;
            break;
        }
    }

    std::cout << fullIP;

    closesocket(IPsock);
    clientPromise.set_value();

    while (true)
    {
        
    }
    
    closesocket(lisSocket);

    WSACleanup();
    return 0;
}