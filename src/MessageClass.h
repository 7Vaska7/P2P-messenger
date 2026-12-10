#pragma once
#include <iostream>

#include "MessegeType.h"

#define ARROWLEFT 0
#define ARROWRIGHT 1

class Messege 
{
private:
    MessageType messegeType;

    std::string messege;
    int indexOfSymbol;

public:
    Messege();
    Messege(MessageType type, std::string message);

    std::string getMessege() const;

    void deleteMessege();
    void backspaceMessege();
    void addSybmol(char symbol);
    bool arrowsFunc(int arrow);
    bool isEmpty();
    const char* c_str();
    int size();
    void messegeOut(const char* messegeOut, int length);
    int getPositionOfCursor();

    MessageType getMessageType();
    void setType(uint8_t type);
};