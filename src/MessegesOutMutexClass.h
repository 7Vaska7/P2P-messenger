#pragma once

#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <vector>

class MessegesMutex
{
private:
    std::queue<std::string> queue_;
    std::mutex mutex_;
    std::condition_variable cv_;

public:
    void push(std::string packet);
    std::string pop();
};
