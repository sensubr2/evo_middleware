#include <Framework\outBuffer.h>
#include "ssp.h"
#include "amsQueue.h"
#include "amsDebug.h"
#include "ams_version.h"

opentv_pid_t AmsQueue::amsTaskPid_ = 0; 


#ifdef AMS_DEBUG
static char _what_string[] = "@(#)" COMP_NAME" @ObjectVer@" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME "@DEBUG@" __DATE__ "@";
#else
static char _what_string[] = "@(#)" COMP_NAME" @ObjectVer@" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME "@PRODUCT@" __DATE__ "@";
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
	AMS_Debug(("AMS ::AMS_Init Version = %s\n", _what_string));
}

/******************************************************
* 
******************************************************/
int AmsQueue::CreateTask(taskMain t, unsigned char priority)
{
	/*Quese size should be 4x param. size*/
	amsTaskPid_ = system_process_create(t, NULL, priority, AMS_STACK_SIZE, MAX_AMS_DESC_SIZE*4 , MAX_AMS_DESC_SIZE);
		
	if(amsTaskPid_== 0)
		return 1;
   
    PrintVersion(_what_string); //To save string in release versions. 
	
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
	OutBufferBe b(payload);

	AMS_Debug(("AMS: in PostPayload type = %d\n", buf[0]));
	b.SetIdx(len);

	if (b.GetBufLength() > MAX_AMS_DESC_SIZE){
		AMS_Debug(("ERROR: buf length is greater then MAX_AMS_DESC_SIZE"));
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
	ns_service_t service;

	o_dvb_name_current_service_get_ids(&service);

	return service.onid;
}


