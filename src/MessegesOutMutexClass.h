#pragma once

#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <vector>

#include "MessageClass.h"

class MessegesMutex
{
private:
    std::queue<Messege> queue_;
    std::mutex mutex_;
    std::condition_variable cv_;

public:
    void push(Messege packet);
    void push(std::string packet);
    void push(MessageType type, std::string packet);
    Messege pop();
};
