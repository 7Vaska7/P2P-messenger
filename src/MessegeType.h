#pragma once

#include <cstdint>

enum class MessageType : uint8_t
{
    Message = 3,
    Command = 1,
    System = 2
};