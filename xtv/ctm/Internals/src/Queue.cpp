#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE



#include <string.h>
#include "ndsos.hpp"
#include "config.h"

#include "Queue.hpp"
#include "MsgProcessor.hpp"
#include "Task.hpp"
#include "Event.hpp"

#include <string.h>

using namespace NDS_NS;

/*===========================================================================*/
bool Queue::getMsg(char* msg, unsigned short length) {
	char buff[MAX_MSG_LENGTH_SIZE]; /* buffer for storing received message */

	memset(buff, 0, MAX_MSG_LENGTH_SIZE);
	if (NDSOS::getMessageEx(task_->getHandle(), buff, MAX_MSG_LENGTH_SIZE))
		return false;
	memcpy(msg, buff, min(length, MAX_MSG_LENGTH_SIZE));

	return true;
}

/*===========================================================================*/
bool Queue::postMsg(const char* msg, unsigned short length) {
	char buff[MAX_MSG_LENGTH_SIZE]; /* buffer for storing sent message */

	memset(buff, 0, MAX_MSG_LENGTH_SIZE);
	memcpy(buff, msg, min(length, MAX_MSG_LENGTH_SIZE));

	return !NDSOS::sendMessageEx(task_->getHandle(), buff, MAX_MSG_LENGTH_SIZE);
}

/*===========================================================================*/
bool Queue::processNextMsg() {
	char msg[Queue::MAX_MSG_LENGTH_SIZE]; /* message to be processed */

	if (!getMsg(msg, Queue::MAX_MSG_LENGTH_SIZE)) return false;

	return msgProcessor_.processMsg(msg);
}
