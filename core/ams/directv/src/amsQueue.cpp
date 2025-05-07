#include <framework/inc/outBuffer.h>
#include "amsQueue.h"
#include "amsDebug.h"
#include "ams_version.h"

AMS_DEBUG_DEFINE_FILE_INFO("amsQueue.cpp");
/*********************************************************

*********************************************************/
void* AmsQueue::amsQueue_[AMS_QUEUE_SIZE];
unsigned long AmsQueue::amsStack_[AMS_STACK_SIZE/4];
OS_EVENT* AmsQueue::pAmsQueue_;

#ifdef AMS_DEBUG
static const char AmsRcsId[]    = "@@" COMP_NAME "@ObjectVer@" AMS_VERSION "@" TOOLSET_NAME "@DEBUG@" __DATE__ "@";
static const char AmsSysRcsId[] = "@@AMS_SYSTEM@ObjectVer@" VERSION_PREFIX SYS_VERSION "@" TOOLSET_NAME "@DEBUG@" __DATE__ "@";
#else
static const char AmsRcsId[]    = "@@" COMP_NAME "@ObjectVer@" AMS_VERSION "@" TOOLSET_NAME "@PRODUCT@" __DATE__ "@";
static const char AmsSysRcsId[] = "@@AMS_SYSTEM@ObjectVer@" VERSION_PREFIX SYS_VERSION "@" TOOLSET_NAME "@PRODUCT@" __DATE__ "@";
#endif
/*********************************************************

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
void AmsQueue::PrintVersion(const char *ver_str, const char *sys_str)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PrintVersion");

	/*to prevent strip by compiler/linker*/ 
	const char *buf1 = AmsRcsId;
	const char *buf2 = AmsSysRcsId;
	AMS_DEBUG_TRACE(("Version = %s\n",  AmsRcsId));
	AMS_DEBUG_TRACE(("System Version = %s\n",  AmsSysRcsId));
}

/*********************************************************

*********************************************************/
OS_STATUS AmsQueue::CreateTask(taskMain func, AMS_UCHAR priority)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::CreateTask");

	PrintVersion(AmsRcsId, AmsSysRcsId);
	return OSAddTask(func, priority, amsStack_, AMS_STACK_SIZE);
}

/*********************************************************

*********************************************************/
OS_EVENT* AmsQueue::CreateQueue()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::CreateQueue");

	pAmsQueue_ = OSQCreate(amsQueue_, AMS_QUEUE_SIZE);

	AMS_DEBUG_TRACE(("amsQueue_ = %d, pAmsQueue_ = %d, size = %d\n", amsQueue_ , pAmsQueue_, AMS_QUEUE_SIZE ));

	return pAmsQueue_;
}

/*********************************************************

*********************************************************/
OS_STATUS AmsQueue::PendPayload(ULONG *ev, OS_PAYLOAD *payload, USHORT *payloadSize)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PendPayload");

    OS_STATUS status;        /* return state of OSQPostPayload */

	status = OSQPendPayload(pAmsQueue_, ev, payload, payloadSize,0);

	AMS_DEBUG_TRACE(("ev = %d, status = %d\n", ev, status));

	return status;

}

/*********************************************************

*********************************************************/
void AmsQueue::PostPayload(unsigned char *buf, unsigned short len)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PostPayload");

	OS_PAYLOAD payload;
	OutBufferBe b(payload.buffer);
    OS_STATUS status;        /* return state of OSQPostPayload */

	// AMS_Debug(("AMS: in PostPayload type = %d\n", buf[0]));
	b.SetIdx(len);
	b << (char*)buf;
	status = OSQPostPayload(pAmsQueue_, AMS_EV_OFFSET, &payload, OS_MAX_PAYLOAD_SIZE);
	AMS_DEBUG_TRACE(("status = %d\n", status));
}
