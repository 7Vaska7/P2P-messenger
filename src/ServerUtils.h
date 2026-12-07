#pragma once

#include <winsock2.h>
#include <WS2tcpip.h>
#include <vector>

#include "MessageClass.h"
#include "MessegesOutMutexClass.h"

#pragma comment(lib, "Ws2_32.lib")

class ServerUtils
{
private:

public:
	void messegeGetter(SOCKET& clientSocket, MessegesMutex& mmIn);

	void messegeOutHendler(SOCKET& clientSocket, MessegesMutex& mmOut);
	bool messegeSender(SOCKET& clientSocket, std::string_view mOut, uint8_t type);

	static int waitReturnIP(int port);
	std::vector<std::pair<std::string, std::string>> getIPs(SOCKET IPsock, sockaddr_in broadcastAddr);
};

