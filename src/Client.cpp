#include <iostream>
#include <string>
#include <limits>
#include <thread>

#include "NetworkUtilsP.h"
#include "ClientUtils.h"
#include "MessegesOutMutexClass.h"

int startClient(MessegesMutex& mmOut, MessegesMutex& mmIn)
{
    std::cout << "Connected to server!\n";

    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');

    std::cout << ">> ";

    ClientUtils clientUtils;
    std::thread tMessege(&ClientUtils::messegesGetter, std::ref(clientUtils), std::ref(mmOut), std::ref(mmIn));

    while (true)
    {
        Messege tempMes = mmIn.pop();
        std::string temp;

        if (tempMes.getMessageType() == MessageType::Message)
            temp = tempMes.getMessege();
        else
            continue;

        std::cout << temp;

        if (temp[0] == '\x1A')
        {
            break;
        }
        if (temp == "\n>> ")
        {
            std::cout << clientUtils.getClientMessege();
        }
    }

    return 0;
}
