#pragma once

#include <cstdint>

enum class MessageType : uint8_t
{
    Message = 0,
    Command = 1,
    System = 2,
    File = 3
};