#ifndef AMS_QUEUE_H
#define AMS_QUEUE_H
extern "C"{
#include "ams.h"
}
typedef void (*taskMain) (void* b);

class AmsQueue{
public:
	static AmsQueue* GetInstance();
	/*OS_STATUS CreateTask(taskMain t, AMS_UCHAR priority);
 	OS_EVENT* CreateQueue();
	void  PrintVersion(const char* ver_str);*/
    AMSStatus PendPayload(unsigned long *event, void *payload, unsigned short *payload_size);
	void PostPayload(unsigned char *buf, unsigned short len);

private:
	AmsQueue(){}
	/*static const unsigned short  AMS_QUEUE_SIZE = 255;
	static const unsigned short  AMS_STACK_SIZE = 4096;
	static const unsigned short  PL_SIZE = OS_MAX_PAYLOAD_SIZE;
	static void *amsQueue_[AMS_QUEUE_SIZE];
	static unsigned long amsStack_[AMS_STACK_SIZE];
	static OS_EVENT *pAmsQueue_;*/
};


#endif
