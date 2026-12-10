#include "MessageClass.h"

Messege::Messege() : indexOfSymbol(0) {}
Messege::Messege(MessageType type, std::string message)
{
    messegeType = type;
    messege = message;
}

std::string Messege::getMessege() const 
{
    return messege;
}

void Messege::deleteMessege() 
{
    messege.clear();
    indexOfSymbol = 0;
}

void Messege::backspaceMessege() 
{
    if (!messege.empty() && indexOfSymbol > 0) 
    {
        messege.erase(indexOfSymbol - 1, 1);
        indexOfSymbol--;
    }
}

void Messege::addSybmol(char symbol) 
{
    messege.insert(indexOfSymbol, 1, symbol);
    indexOfSymbol++;
}

bool Messege::arrowsFunc(int arrow) 
{
    if (arrow == ARROWLEFT) 
    {
        if (indexOfSymbol > 0) 
        {
            indexOfSymbol--;
            return true;
        }
    }
    else if (arrow == ARROWRIGHT) 
    {
        if (indexOfSymbol < messege.length()) 
        {
            indexOfSymbol++;
            return true;
        }
    }

    return false;
}

bool Messege::isEmpty()
{
    return messege.empty();
}

const char* Messege::c_str()
{
    return messege.c_str();
}

int Messege::size()
{
    return messege.size();
}

int Messege::getPositionOfCursor()
{
    return indexOfSymbol;
}

MessageType Messege::getMessageType()
{
    return messegeType;
}

void Messege::setType(uint8_t type)
{
    messegeType = static_cast<MessageType>(type);
}