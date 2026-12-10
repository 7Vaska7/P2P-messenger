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
        else if (tempMes.getMessageType() == MessageType::System)
        {
            if (tempMes.getMessege() == "Leave")
            {
                break;
            }

            continue;
        }
        else if (tempMes.getMessageType() == MessageType::Command)
        {
            if (tempMes.getMessege() == "Copy")
            {
                temp = clientUtils.getClientMessege();
            }
        }

        std::cout << temp;
    }

    return 0;
}
