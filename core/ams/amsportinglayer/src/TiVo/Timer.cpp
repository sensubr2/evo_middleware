#include "ams.h"
#include "Timer.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("timer.cpp");

/******************************************************
*
******************************************************/
void AmsTimer::Init(TimerCallback t, unsigned long )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Init");

	 timerCallback_ = t;
}

/******************************************************
*
******************************************************/
unsigned long AmsTimer::Start(int sec, TimerInfo info)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Start");
	unsigned long tag = info.tag;
	void *ptag = (void *)&tag;

	tag = Stop( info );

#ifdef AMS_DEBUG
	int rc = 
#endif
			NDS_OS_WaitOnTimer( (void*)timerCallback_, sec * 1000, &ptag );
	AMS_DEBUG_TRACE(("rc = %d, value = %d, timer tag = %d\n", rc, sec, tag));
	info.tag = tag;

	return tag;
}

/******************************************************
*
******************************************************/
unsigned long AmsTimer::Stop(TimerInfo info)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Stop");
	unsigned long tag = info.tag;
	void *ptag = (void *)&tag;

	if( tag )
	{
		AMS_DEBUG_TRACE(("timer tag = %d\n", tag));
		NDS_OS_AbortTimer( ptag );
	}

	return tag;
}

/******************************************************
*
******************************************************/
long AmsTimer::GetCurrTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::GetCurrTime");
	XTIME t = XTIME_NULL;
	if( TIVO_NDS_STATUS_OK != NDS_OS_GetCurrentTime( &t ) )
	{
		AMS_DEBUG_ERROR(("Failed!!!"));
		t.time = 0;
	}

	return t.time;
}

/******************************************************
*
******************************************************/
long AmsTimer::GetHour()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::GetHour");

	AMS_DEBUG_ERROR(("Not supported!!!"));

	return 0;
}
