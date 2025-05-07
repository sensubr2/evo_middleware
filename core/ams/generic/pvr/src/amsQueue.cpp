#include <framework/inc/outBuffer.h>
#include "amsQueue.h"
#include "amsDebug.h"
#include "ams_version.h"

opentv_pid_t AmsQueue::amsTaskPid_ = 0; 

#ifdef AMS_DEBUG
static char _what_string[] = "@(#)" COMP_NAME" @ObjectVer@" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME "@DEBUG@" __DATE__ "@";
#else
static char _what_string[] = "@(#)" COMP_NAME" @ObjectVer@" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME "@PRODUCT@" __DATE__ "@";
#endif

AMS_DEBUG_DEFINE_FILE_INFO("amsQueue.cpp");
/*********************************************************
queue for PVR
*********************************************************/
AmsQueue* AmsQueue::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::GetInstance");

	static AmsQueue queue;
	return &queue;
}
/******************************************************
* 
******************************************************/
void AmsQueue::PrintVersion(const char *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PrintVersion");

	AMS_DEBUG_TRACE(("AMS Version = %s\n",  _what_string));
}

/******************************************************
* 
******************************************************/
int AmsQueue::CreateTask(taskMain t, unsigned char priority)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::CreateTask");

	amsTaskPid_ = system_process_create(t, NULL, priority, AMS_STACK_SIZE, AMS_QUEUE_SIZE, MAX_AMS_DESC_SIZE);
	if(amsTaskPid_== 0){
		AMS_DEBUG_ERROR(("Failed\n"));
		return 1;
	}

	AMS_DEBUG_TRACE(("Succeed\n"));
	PrintVersion(_what_string); //To save string in release versions. 
	return 0;
}

/******************************************************
* 
******************************************************/
void AmsQueue::PendPayload(char *payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PendPayload");

	user_queue_wait_data(payload);
}

/******************************************************
* 
******************************************************/
void AmsQueue::PostPayload(unsigned char *buf, unsigned short len)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PostPayload");

	unsigned char payload[MAX_AMS_DESC_SIZE];

	if(!amsTaskPid_){
		AMS_DEBUG_ERROR(("The AMS still not init\n"));
		return;
	}

	OutBufferBe b(payload);
	AMS_DEBUG_TRACE(("in PostPayload type = %d\n", buf[0]));
	b.SetIdx(len);
	if (b.GetBufLength() > MAX_AMS_DESC_SIZE){
		AMS_DEBUG_ERROR(("buf length is greater then MAX_AMS_DESC_SIZE"));
		return;
	}
	b << (char*)buf;
	system_queue_put_data(amsTaskPid_, MAX_AMS_DESC_SIZE , payload);
}

/******************************************************
* 
******************************************************/
unsigned short AmsQueue::GetNetworkId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::GetNetworkId");

	ns_service_t service;

	o_dvb_name_current_service_get_ids(&service);
	return service.onid;
}

/******************************************************
* 
******************************************************/
unsigned long AmsQueue::GetPipeTag(const char* pipe_name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::GetPipeTag");

	unsigned long pipeTag = o_pipe_get_tag(pipe_name);
	return pipeTag;
}
