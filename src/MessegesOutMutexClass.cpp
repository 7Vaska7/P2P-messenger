#include "MessegesOutMutexClass.h"

void MessegesMutex::push(Messege packet)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(std::move(packet));
    }
    cv_.notify_one();
}

void MessegesMutex::push(std::string packet)
{
    Messege messege(MessageType::Message, packet);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(std::move(messege));
    }
    cv_.notify_one();
}

void MessegesMutex::push(MessageType type, std::string packet)
{
    Messege messege(type, packet);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(std::move(messege));
    }
    cv_.notify_one();
}

Messege MessegesMutex::pop()
{
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return !queue_.empty(); });

    Messege packet = std::move(queue_.front());
    queue_.pop();
    return packet;
}