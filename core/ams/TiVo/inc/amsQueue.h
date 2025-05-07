#ifndef AMS_QUEUE_H
#define AMS_QUEUE_H

#include "ams_tivo_api.h"
#include "configParams.h"
#include "ams.h"

typedef void (*taskMain) (void* b);

class AmsQueue{
public:
	static AmsQueue* GetInstance();
	AMS_API_STATUS CreateTask(taskMain t, unsigned char priority);
    AMS_API_STATUS PendPayload(unsigned char *buf);
	AMS_API_STATUS PostPayload(unsigned char *buf, unsigned short len);
	void PrintVersion();

private:
	AmsQueue(){};
	static const unsigned short  AMS_QUEUE_SIZE = 255;
	static const unsigned short  AMS_STACK_SIZE = (16*1024);
	static const unsigned short  PL_SIZE = MAX_AMS_DESC_SIZE;
	static unsigned long ProcessHandle_;
};


#endif
