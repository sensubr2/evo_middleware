#include <framework/inc/outBuffer.h>
#include "ams.h"
#include "amsQueue.h"
#include "amsDebug.h"
#include "ams_version.h"

opentv_pid_t AmsQueue::amsTaskPid_ = 0; 

#ifdef AMS_DEBUG
char *_what_string = "@(#)" "AMS Engine Version=" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME " DEBUG " __DATE__ " ";
#else
char *_what_string = "@(#)" "AMS Engine Version=" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME " PRODUCT " __DATE__ " ";
#endif

/*********************************************************

*********************************************************/
AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue queue;

	return &queue;
}
/******************************************************
* 
******************************************************/
void AmsQueue::PrintVersion(const char *ver_str)
{
	ver_str = _what_string;
	AMS_Debug(("AMS ::AMS_Init Version = %s TaskId = %d\n",  _what_string, amsTaskPid_));
}

/******************************************************
* 
******************************************************/
int AmsQueue::CreateTask(taskMain t, unsigned char priority)
{
	amsTaskPid_ = system_process_create(t, NULL, priority, AMS_STACK_SIZE, AMS_QUEUE_SIZE, MAX_AMS_DESC_SIZE);
	
	PrintVersion(_what_string); //To save string in release versions. 

	if(amsTaskPid_== 0){
		AMS_Debug(("AMS: AMS init failed\n"));
		return 1;
	}
   	
	AMS_Debug(("AMS: AMS init succeed\n"));
	return 0;
}

/******************************************************
* 
******************************************************/
void AmsQueue::PendPayload(char *payload)
{
	user_queue_wait_data(payload);
}

/******************************************************
* 
******************************************************/
void AmsQueue::PostPayload(unsigned char *buf, unsigned short len)
{
	unsigned char payload[MAX_AMS_DESC_SIZE];

	if(!amsTaskPid_){
		AMS_Debug(("AMS: The AMS still not init\n"));
		return;
	}

	OutBufferBe b(payload);

	AMS_Debug(("AMS: in PostPayload type = %d \nAMS: payload= ", buf[0]));
	
	b.SetIdx(len);

	b << (char*)buf;

	for (int i=0 ; i< b.GetBufLength();i++)
		AMS_Debug(("%02x-", payload[i] & 0xFF));
	AMS_Debug(("\n "));
	
	
	if (b.GetBufLength() > MAX_AMS_DESC_SIZE){
		AMS_Debug(("ERROR: buf length is greater then MAX_AMS_DESC_SIZE"));
		return;
	}
	
	system_queue_put_data(amsTaskPid_, b.GetBufLength() , (void*)payload);
}

/******************************************************
* 
******************************************************/
unsigned short AmsQueue::GetNetworkId()
{
	ns_service_t service;

	o_dvb_name_current_service_get_ids(&service);

	return service.onid;
}

/******************************************************
* 
******************************************************/
unsigned long AmsQueue::GetPipeTag(const char* pipe_name)
{
	unsigned long pipeTag = o_pipe_get_tag(pipe_name);
	return pipeTag;
}


