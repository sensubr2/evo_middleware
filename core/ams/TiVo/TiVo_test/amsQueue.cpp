#include "ams.h"
#include "outBuffer.h"
#include "amsQueue.h"
#include "amsDebug.h"
#include "ams_version.h"
#include "configParams.h"
#include <Windows.h>

AMS_DEBUG_DEFINE_FILE_INFO("amsQueue.cpp");
/*********************************************************

*********************************************************/
unsigned long  AmsQueue::ProcessHandle_;
#define	AMS_QUEUE_NUM_MSG 255
typedef struct
{
	char				q[ AMS_QUEUE_NUM_MSG ][ MAX_AMS_DESC_SIZE ];
	int					post_indx;
	int					get_indx;
	CRITICAL_SECTION	cs;
} AMS_QUEUE;

static AMS_QUEUE Queue;

#ifdef AMS_DEBUG
	static const char AmsVersionId[]    = "@@" AMS_VERSION "@TEST" "@DEBUG@";
#else
	static const char AmsVersionId[]    = "@@" AMS_VERSION "@TEST" "@PRODUCT@";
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
	AMS_API_STATUS	stat = AMS_API_STATUS_OK;
	HANDLE			h;

	PrintVersion();

	Queue.get_indx = 0;
	Queue.post_indx = 0;

/*	h = CreateThread( NULL, AMS_STACK_SIZE,
					(LPTHREAD_START_ROUTINE)func,
					NULL, 0, NULL );
*/	h = (HANDLE)999;
	if( NULL != h )
	{
		InitializeCriticalSection( &Queue.cs );
		ProcessHandle_ = 1;
		stat = AMS_API_STATUS_OK;
	}
	else
	{
		ProcessHandle_ = 0;
		stat = AMS_API_STATUS_FAILURE;
	}

	AMS_DEBUG_TRACE(("task %d[0x%08X], %s", ProcessHandle_, h, getAmsApiStatusName( stat )));

	return stat;
}

/*********************************************************

*********************************************************/
AMS_API_STATUS AmsQueue::PendPayload(unsigned char *buf)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PendPayload");
	AMS_API_STATUS stat = AMS_API_STATUS_FAILURE;

	EnterCriticalSection( &Queue.cs );
	if( Queue.get_indx != Queue.post_indx )
	{
		memcpy( buf, &Queue.q[ Queue.get_indx ][ 0 ], MAX_AMS_DESC_SIZE );
		Queue.get_indx++;
		if( AMS_QUEUE_NUM_MSG == Queue.get_indx )
		{
			Queue.get_indx = 0;
		}
		stat = AMS_API_STATUS_OK;
	}
	LeaveCriticalSection( &Queue.cs );

	return stat;
}

/*********************************************************

*********************************************************/
AMS_API_STATUS AmsQueue::PostPayload(unsigned char *buf, unsigned short len)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsQueue::PostPayload");

    AMS_API_STATUS stat = AMS_API_QUEUE_FULL;
	int size = ( len < MAX_AMS_DESC_SIZE ) ? len : MAX_AMS_DESC_SIZE;

	EnterCriticalSection( &Queue.cs );
	memcpy( &Queue.q[ Queue.post_indx ][ 0 ], buf, size );
	stat = AMS_API_STATUS_OK;
	Queue.post_indx++;
	if( AMS_QUEUE_NUM_MSG == Queue.post_indx )
	{
		Queue.post_indx = 0;
	}
	LeaveCriticalSection( &Queue.cs );
	return stat;
}
