#include <amsportinglayer/inc/Timer.h>

#include "amsDebug.h"

extern "C"{
#include "ucos.h"
#include "ams.h"
}

AMS_DEBUG_DEFINE_FILE_INFO("timer.cpp");
/******************************************************
*
******************************************************/
#ifdef CORE_USE_AMS_TIMER_API
// copied from xt_t048.h
typedef struct XTIME_
{
	unsigned long time;    /* standard ANSI time in seconds (from Jan 1970) */
	unsigned long milli;   /* where TOD clock supports it else 0            */
} XTIME;

#define ALARM_Set AMS_SetTimer
#define ALARM_Cancel AMS_CancelTimer
#else
extern "C" {
	typedef void (*AMS_ALARM_CALLBACK)(unsigned long tag);
	int XMW_ALARM_Set(const long time_offset, AMS_ALARM_CALLBACK cb, unsigned long *tag);
	int XMW_ALARM_Cancel(unsigned long tag);
}
#define ALARM_Set XMW_ALARM_Set
#define ALARM_Cancel XMW_ALARM_Cancel
#endif
/******************************************************
*
******************************************************/
void AmsTimer::Init(TimerCallback t, unsigned long)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Init");

	timerCallback_ = t;
}

/******************************************************
*
******************************************************/
unsigned long AmsTimer::Start(int sec,  TimerInfo info)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Start");
	unsigned long tag = info.tag;

	if(tag){
		ALARM_Cancel(tag);
		tag = 0;
	}

#ifdef AMS_DEBUG
	int rc = 
#endif
		ALARM_Set(sec * 1000, timerCallback_, &tag);
	AMS_DEBUG_TRACE(("rc = %d, value = %d timer tag = %d\n", rc, sec, tag));

	return tag;
}

/******************************************************
*
******************************************************/
unsigned long AmsTimer::Stop(TimerInfo info)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Stop");
	unsigned long tag = info.tag;

	if( tag )
	{
		AMS_DEBUG_TRACE(("timer tag = %d\n", tag));
		ALARM_Cancel( tag );
		tag = 0;
	}

	return tag;
}

/******************************************************
*
******************************************************/
long AmsTimer::GetCurrTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::GetCurrTime");

	AMS_ULONG sysTime = 0;
	AMS_GetCurrentTimeStamp(&sysTime);
	return  sysTime;
}

/******************************************************
*
******************************************************/
long AmsTimer::GetHour()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::GetHour");

	AMS_TIME time;
	AMS_GetCurrentTime(&time);
	return time.start_time;
}
