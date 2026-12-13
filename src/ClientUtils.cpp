#include <conio.h>

#include "ClientUtils.h"
#include "FileWorker.h"

const std::string ClientUtils::getClientMessege() const
{
    return messege.getMessege();
}

void ClientUtils::messegesGetter(MessegesMutex& mmOut, MessegesMutex& mmIn)
{
    while (true)
    {
        if (_kbhit() && canWrite)
        {
            unsigned char ch = _getch();

            if (ch == '\r' || ch == '\n')
            {
                if (messege.getMessege().length() > 0)
                {
                    mmIn.push("\r\x1b[2K");
                    mmIn.push(messege.getMessege());
                    mmIn.push("\n>> ");

                    mmOut.push("\r\x1b[2K");
                    mmOut.push(messege.getMessege());
                    mmOut.push("\n>> ");
                    mmOut.push(MessageType::Command, "Copy");

                    messege.deleteMessege();
                }
            }
            else if (ch == '\b')
            {
                if (!messege.isEmpty())
                {
                    messege.backspaceMessege();
                    mmIn.push("\b \b");
                }
            }
            else if (ch == 224 || ch == 0)
            {
                ch = _getch();

                if (ch == 75)
                {
                    bool isChanged = messege.arrowsFunc(ARROWLEFT);

                    if (isChanged)
                        mmIn.push("\x1b[D");
                }
                else if (ch == 77)
                {
                    bool isChanged = messege.arrowsFunc(ARROWRIGHT);

                    if (isChanged)
                        mmIn.push("\x1b[C");
                }

                else if (ch == 134)
                {
                    mmIn.push("\r\x1b[2K");
                    mmIn.push("You have ended the conversation");
                    mmIn.push("\n");

                    mmOut.push(MessageType::System, "Leave");
                    break;
                }

                else if (ch == 60)
                {
                    canWrite = false;

                    messege.deleteMessege();

                    std::string filePath = FileWorker::selectFile();

                    if (filePath == "")
                        continue;

                    std::string toSent = "FILE: " + FileWorker::getFileName(filePath) + "\n";

                    mmIn.push("\r\x1b[2K");
                    mmIn.push(toSent);
                    mmIn.push("\n>> ");
                    mmIn.push(MessageType::Command, "Copy");

                    toSent += "FILE:\t f5 to Load";

                    mmOut.push("\r\x1b[2K");
                    mmOut.push(toSent);
                    mmOut.push("\n>> ");
                    mmOut.push(MessageType::Command, "Copy");
                    mmOut.push(MessageType::File, "Can");
                    mmOut.push(MessageType::File, "+" + filePath);

                    canWrite = true;
                }
                else if (ch == 63)
                {
                    mmOut.push(MessageType::File, "Download");
                    mmOut.push(MessageType::File, "Seeding");
                }
            }
            else
            {
                messege.addSybmol(ch);

                std::string s(1, ch);
                std::string text = messege.getMessege();
                size_t pos = messege.getPositionOfCursor();

                if (pos < text.size())
                {
                    mmIn.push(text.substr(pos - 1));
                    mmIn.push("\x1b[" + std::to_string(text.size() - pos) + "D");
                }
                else
                    mmIn.push(s);
            }
        }
    }
}