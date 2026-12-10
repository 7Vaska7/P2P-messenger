#include "SystemMessegesHandler.h"

void SystemMessegesHandler::SystemLeave(MessegesMutex& mmIn)
{
	mmIn.push("\n\nThe person you were speaking with has ended the conversation. \n");
}