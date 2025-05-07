#include "ams.h"
#include "outBuffer.h"
#include "amsQueue.h"
#include "amsDebug.h"
#include "ams_version.h"
#include "configParams.h"

AMS_DEBUG_DEFINE_FILE_INFO("amsQueue.cpp");
/*********************************************************

*********************************************************/
unsigned long  AmsQueue::ProcessHandle_;

#ifdef AMS_DEBUG
static const char AmsVersionId[]    = "@@" AMS_VERSION "@DEBUG@";
#else
static const char AmsVersionId[]    = "@@" AMS_VERSION "@PRODUCT@";
#endif
/*********************************************************

*********************************************************/
AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue queue;
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::GetInstance");

	return &queue;
}

/******************************************************
* 
******************************************************/
void AmsQueue::PrintVersion()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PrintVersion");

	AMS_DEBUG_TRACE(("Version = %s\n",  AmsVersionId));
}

/*********************************************************

*********************************************************/
AMS_API_STATUS AmsQueue::CreateTask(taskMain func, unsigned char priority)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::CreateTask");

	PrintVersion();
	return ( 0 == NDS_OS_CreateProcess( "AMS_Task",
										(NDS_OS_MAIN_FUNCTION*)func,
										priority,
										AMS_STACK_SIZE,
										AMS_QUEUE_SIZE,
										PL_SIZE,
										&ProcessHandle_)
										? AMS_API_STATUS_OK : AMS_API_STATUS_FAILURE );
}

/*********************************************************

*********************************************************/
AMS_API_STATUS AmsQueue::PendPayload(unsigned char *buf)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PendPayload");

    AMS_API_STATUS status;        /* return state of OSQPostPayload */

	status = ( 0 == NDS_OS_Get_MessageEx( ProcessHandle_, (unsigned long *)buf, MAX_AMS_DESC_SIZE )
										? AMS_API_STATUS_OK : AMS_API_STATUS_FAILURE );
	AMS_DEBUG_TRACE(("status = %d\n", status));

	return status;
}

/*********************************************************

*********************************************************/
AMS_API_STATUS AmsQueue::PostPayload(unsigned char *buf, unsigned short len)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PostPayload");

    AMS_API_STATUS status;

	status = ( 0 == NDS_OS_Send_MessageEx( ProcessHandle_, (void *)buf, (int)len )
										? AMS_API_STATUS_OK : AMS_API_STATUS_FAILURE );
	AMS_DEBUG_TRACE(("status = %d\n", status));
	return status;
}
