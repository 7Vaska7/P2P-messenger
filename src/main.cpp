#include <iostream>
#include <limits>
#include <thread>
#include <future>

#include "ClientP.h"
#include "ServerP.h"
#include "MessegesOutMutexClass.h"

int main()
{
    MessegesMutex mmOut;
    MessegesMutex mmIn;

    std::promise<void> clientStartPromise;
    std::future<void> clientStartFuture = clientStartPromise.get_future();

    std::thread servert(startServer, std::ref(mmOut), std::ref(mmIn), std::move(clientStartPromise));
    clientStartFuture.wait();
    std::thread clientt(startClient, std::ref(mmOut), std::ref(mmIn));

    servert.join();
    clientt.join();

    //std::cout << "\nPress Enter to exit...";
    //std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    //std::cin.get();
}