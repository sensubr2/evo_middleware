#include <framework/inc/outBuffer.h>
#include "amsQueue.h"
#include "amsDebug.h"
#include "ams_version.h"
#include "config.h"

#include <stdio.h>
#include <string.h>

AMS_DEBUG_DEFINE_FILE_INFO("amsQueue.cpp");
/*********************************************************

*********************************************************/
void* AmsQueue::amsQueue_[AMS_QUEUE_SIZE];
unsigned long AmsQueue::amsStack_[AMS_STACK_SIZE/4];
OS_EVENT* AmsQueue::pAmsQueue_;

#ifdef AMS_DEBUG
static const char AmsRcsId[] = "@(#)" COMP_NAME "@ObjectVer@" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME "@DEBUG@" __DATE__ "@";
#else
static const char AmsRcsId[] = "@(#)" COMP_NAME "@ObjectVer@" VERSION_PREFIX "_" AMS_VERSION "@" TOOLSET_NAME "@PRODUCT@" __DATE__ "@";
#endif

extern "C"{

	AMS_STATUS AMS_GetDebugVersionNumber(AMS_USHORT *ams_version);
	AMS_STATUS AMS_GetCompVersionNumber(char *amsVersion, USHORT *strSize);
}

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
void AmsQueue::PrintVersion(const char *ver_str)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PrintVersion");
    AMS_USHORT ams_version;
	/*to prevent strip by compiler/linker*/ 
	AMS_DEBUG_TRACE(("Version = %s\n",  AmsRcsId));
	(void)AMS_GetDebugVersionNumber(&ams_version);

}

/*********************************************************

*********************************************************/
OS_STATUS AmsQueue::CreateTask(taskMain func, AMS_UCHAR priority)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::CreateTask");

	PrintVersion(AmsRcsId);
	return OSAddTask(func, priority, amsStack_, AMS_STACK_SIZE);
}

/*********************************************************

*********************************************************/
OS_EVENT* AmsQueue::CreateQueue()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::CreateQueue");

	pAmsQueue_ = OSQCreate(amsQueue_, AMS_QUEUE_SIZE);

	AMS_DEBUG_TRACE(("amsQueue_ = %d\n", amsQueue_ ));
	AMS_DEBUG_TRACE(("pAmsQueue_ = %d\n", pAmsQueue_ ));
	AMS_DEBUG_TRACE(("Queue size = %d\n", AMS_QUEUE_SIZE ));

	return pAmsQueue_;
}

/*********************************************************

*********************************************************/
OS_STATUS AmsQueue::PendPayload(ULONG *ev, OS_PAYLOAD *payload, USHORT *payloadSize)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PendPayload");

    OS_STATUS status;        /* return state of OSQPostPayload */

	status = OSQPendPayload(pAmsQueue_, ev, payload, payloadSize,0);

	AMS_DEBUG_TRACE(("ev = %d\n", ev));

	AMS_DEBUG_TRACE(("status = %d\n", status));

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


	AMS_DEBUG_TRACE(("type = %d\n", buf[0]));
	b.SetIdx(len);

	b << (char*)buf;

	status = OSQPostPayload(pAmsQueue_, AMS_EV_OFFSET, &payload, len);

	AMS_DEBUG_TRACE(("status = %d\n", status));


}

/*********************************************************
 This function returns special diagnostic number for EPG,
 rather than AMS version!!!
*********************************************************/          
AMS_STATUS AMS_GetDebugVersionNumber(AMS_USHORT *ams_version)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_GetDebugVersionNumber");

	*ams_version = AMS_DIAGNOSTIC_NUMBER_HIGH*256+AMS_DIAGNOSTIC_NUMBER_LOW;
	return AMS_SUCCEEDED;
}

/*********************************************************
 This function returns component version to display in EPG
 ********************************************************/
AMS_STATUS AMS_GetCompVersionNumber(char *amsVersion, USHORT *strSize)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_GetCompVersionNumber");

	printf("Version = %s Length = %d\n", AMS_VERSION, strlen(AMS_VERSION));

    /*if (*strSize < strlen(AMS_VERSION)+1) {
        return AMS_ERROR_FAILURE;
    }*/

    strncpy(amsVersion, AMS_VERSION, strlen(AMS_VERSION));
	return AMS_SUCCEEDED;
}

/*********************************************************
 This function returns  diagnostic parameters for the EPG,
 *********************************************************/  
AMS_STATUS AMS_GetAMSDiagnosticsInfo(AMS_DIAGNOSTIC_PAYLOAD *diagnostics_info)

{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_GetAMSDiagnosticsInfo");
	
	AMS_ULONG forward_time = AmsQueue::GetInstance()->GetLastForwardTime();
	AMS_STATUS forward_status = (AMS_STATUS)AmsQueue::GetInstance()->GetLastForwardStatus();

	if (Config::GetInstance()->GetPanelId() != 0)
	{
		 diagnostics_info->ams_enabled_status  = AMS_ENABLED_STATUS_ENABLED;
	}
	else
	{
		diagnostics_info->ams_enabled_status = AMS_ENABLED_STATUS_DISABLED;
	}

	diagnostics_info->last_forward_time = forward_time;
	diagnostics_info->last_forward_status = forward_status;
	diagnostics_info->forward_recurrence = Config::GetInstance()->GetForwardRecurrence();
    
	AMS_DEBUG_TRACE(("last_forward_time = %d,last_forward_status = %d \n", forward_time, forward_status));
    
    return AMS_SUCCEEDED;
}