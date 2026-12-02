#include "MessegesOutMutexClass.h"

void MessegesMutex::push(std::string packet)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(std::move(packet));
    }
    cv_.notify_one();
}

std::string MessegesMutex::pop()
{
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return !queue_.empty(); });

    std::string packet = std::move(queue_.front());
    queue_.pop();
    return packet;
}