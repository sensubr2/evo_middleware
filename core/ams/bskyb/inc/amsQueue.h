#ifndef AMS_QUEUE_H_
#define AMS_QUEUE_H_

extern "C"{
#include "opentv_sspfunc.h"
}

#include "configParams.h"

typedef void (*taskMain) (void* b);

class AmsQueue{
public:
	static AmsQueue* GetInstance();
	int   CreateTask(taskMain t, unsigned char priority);
	void  PendPayload(char *payload);
	void  PostPayload(unsigned char *payload, unsigned short len);
	void  PrintVersion(const char* ver_str);
	unsigned short GetNetworkId();
	unsigned long  GetPipeTag(const char* pipe_name);

private:
	AmsQueue(){}
	static const unsigned short  AMS_QUEUE_SIZE = 50;
	static const unsigned short  AMS_STACK_SIZE = 4096;
	static opentv_pid_t amsTaskPid_; 
};


#endif
