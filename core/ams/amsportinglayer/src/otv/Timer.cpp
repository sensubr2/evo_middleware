#include <amsportinglayer/inc/Timer.h>
#include "amsDebug.h"
#include "opentv_sspfunc.h"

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

	int idx = TIMERS_NUM;

	for (int i = 0 ; i < TIMERS_NUM; i++){
		if (handles[i].tag == (unsigned long)info.ev){
				idx = i;
		}
	}

	if (idx == TIMERS_NUM) idx = timerIdx_;
	
	if (handles[idx].handle == 0){
		handles[idx].handle = (void *)(system_timer_callback_new(timerCallback_, info.ev));
		handles[idx].tag = (unsigned long)info.ev;
		timerIdx_++;
		AMS_DEBUG_TRACE(("Create timer timer tag %s handle = %d\n",
						getAmsEventName(info.ev), handles[idx].handle ));
	}

	system_timer_start((system_timer *)(handles[idx].handle) ,(long)(sec * 1000));
	AMS_DEBUG_TRACE(("Start timer timer tag %s, num of timers = %d\n",
					getAmsEventName(info.ev), timerIdx_));

	return info.ev;
}

/******************************************************
*
******************************************************/
unsigned long AmsTimer::Stop(TimerInfo info)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Stop");

	for (int i = 0 ; i < TIMERS_NUM; i++){
		if (handles[i].tag == (unsigned long)info.ev){
			system_timer_stop((system_timer *)(handles[i].handle));
			AMS_DEBUG_TRACE(("stop timer tag = %s\n",
							getAmsEventName(info.ev)));
			return 0;
		}
	}
	return 0;
}

/******************************************************
*
******************************************************/
long AmsTimer::GetCurrTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::GetCurrTime");

	return o_date_get();
}

/******************************************************
*
******************************************************/
long AmsTimer::GetHour()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::GetHour");

	time_o  time;
	o_tm    gmtTime;;
	long seconds;
	
	o_time_get(&time);
	AMS_DEBUG_TRACE(("gmt time = %d\n", time ));

	o_time_to_gmt_tm(&time, &gmtTime);

    seconds = (gmtTime.tm_hour * 3600) + (gmtTime.tm_min * 60); 
	AMS_DEBUG_TRACE(("gmt hour = %d\n", seconds ));

	return seconds;
}
