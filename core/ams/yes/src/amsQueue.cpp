#include <framework/inc/outBuffer.h>
#include "amsQueue.h"
#include "amsDebug.h"
#include "ams_version.h"

void* AmsQueue::amsQueue_[AMS_QUEUE_SIZE];
unsigned long AmsQueue::amsStack_[AMS_STACK_SIZE/4];
OS_EVENT* AmsQueue::pAmsQueue_;

#ifdef AMS_DEBUG
static const char AmsRcsId[] = "@@" COMP_NAME "@ObjectVer@" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME "@DEBUG@" __DATE__ "@";
#else
static const char AmsRcsId[] = "@@" COMP_NAME "@ObjectVer@" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME "@PRODUCT@" __DATE__ "@";
#endif

extern "C"{

	AMS_STATUS AMS_GetDebugVersionNumber(AMS_USHORT *ams_version);
}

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
	/*to prevent strip by compiler/linker*/ 
	AMS_Debug(("AMS ::AMS_Init Version = %s\n",  AmsRcsId));
}

/*********************************************************

*********************************************************/
OS_STATUS AmsQueue::CreateTask(taskMain func, AMS_UCHAR priority)
{
	PrintVersion(AmsRcsId);
	return OSAddTask(func, priority, amsStack_, AMS_STACK_SIZE);
}

/*********************************************************

*********************************************************/
OS_EVENT* AmsQueue::CreateQueue()
{
	pAmsQueue_ = OSQCreate(amsQueue_, AMS_QUEUE_SIZE);

	return pAmsQueue_;
}

/*********************************************************

*********************************************************/
OS_STATUS AmsQueue::PendPayload(ULONG *ev, OS_PAYLOAD *payload, USHORT *payloadSize)
{
	return OSQPendPayload(pAmsQueue_, ev, payload, payloadSize,0);
}

/*********************************************************

*********************************************************/
void AmsQueue::PostPayload(unsigned char *buf, unsigned short len)
{
	OS_PAYLOAD payload;
	OutBufferBe b(payload.buffer);

	AMS_Debug(("AMS: in PostPayload type = %d\n", buf[0]));
	b.SetIdx(len);

	b << (char*)buf;

	OSQPostPayload(pAmsQueue_, AMS_EV_OFFSET, &payload, OS_MAX_PAYLOAD_SIZE);
}

/*********************************************************
 This function returns special diagnostic number for EPG,
 rather than AMS version!!!
*********************************************************/          
AMS_STATUS AMS_GetDebugVersionNumber(AMS_USHORT *ams_version)
{
	*ams_version = AMS_DIAGNOSTIC_NUMBER_HIGH*256+AMS_DIAGNOSTIC_NUMBER_LOW;
	return AMS_SUCCEEDED;
}
