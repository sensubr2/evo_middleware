#include <framework/inc/scheduler.h>
#include <framework/inc/outBuffer.h>
#include "amsDebug.h"
#include "amsQueue.h"

AMS_DEBUG_DEFINE_FILE_INFO("scheduler.cpp");

TimerInfo Scheduler::timersInfo_[TIMERS_NUM]; 
/****************************************************
*
****************************************************/
Scheduler* Scheduler::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Scheduler::GetInstance");
	
	static Scheduler sced;
	return &sced;
}

/****************************************************
*
****************************************************/
Scheduler::Scheduler()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Scheduler::Scheduler");

	for (int i = 0; i < TIMERS_NUM; i++){
		timersInfo_[i].tag   = 0;
		timersInfo_[i].ev    = NO_AMS_EVENT;
		timersInfo_[i].param = 0;
	}

	timer_.Init(SchedulerCallback, 0 );
}

/****************************************************
*
****************************************************/
void Scheduler::SchedulerCallback(unsigned long tag)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Scheduler::SchedulerCallback");
	unsigned char buf[5];
	OutBufferBe b(buf);
	
	for (int i=0 ; i< TIMERS_NUM; i ++){
		if (Scheduler::timersInfo_[i].tag == tag ){
			b << (unsigned char)(Scheduler::timersInfo_[i].ev )
				<< Scheduler::timersInfo_[i].param;

			Scheduler::timersInfo_[i].tag    = 0;
			Scheduler::timersInfo_[i].ev     = NO_AMS_EVENT;
			Scheduler::timersInfo_[i].param  = 0;

			AmsQueue::GetInstance()->PostPayload(buf,5);
			return;
		}
	}
}

/****************************************************
*
****************************************************/
void Scheduler::StartTimer(int sec, AmsEvent eventType, unsigned long param )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Scheduler::StartTimer");
	int idx = 0;

	AMS_DEBUG_TRACE(("event %s, time = %d\n", getAmsEventName(eventType), AmsTimer::GetCurrTime()));

	for (idx = 0 ; idx < TIMERS_NUM; idx ++){
		if ((timersInfo_[idx].ev == eventType) && (timersInfo_[idx].param == param)){
			timersInfo_[idx].tag = timer_.Start(sec, timersInfo_[idx]);
			printTable();
			return;
		}
	}

	if (idx < TIMERS_NUM )
		return;

	for (idx = 0 ; idx < TIMERS_NUM; idx ++){
		if(timersInfo_[idx].tag == 0){
			timersInfo_[idx].ev    = eventType;
			timersInfo_[idx].param = param;
			timersInfo_[idx].tag   = timer_.Start(sec, timersInfo_[idx]);
			printTable();
			return;
		}
	}
}

/****************************************************
*
****************************************************/
void Scheduler::StopTimer(AmsEvent eventType, unsigned long param )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Scheduler::StopTimer");
	printTable();
	for (int i = 0 ; i < TIMERS_NUM; i ++){
		if((timersInfo_[i].ev == eventType) && (timersInfo_[i].param == param)){
			timer_.Stop(timersInfo_[i]);
			timersInfo_[i].tag    = 0;
			timersInfo_[i].ev     = NO_AMS_EVENT;
			timersInfo_[i].param  = 0;
			printTable();
			return;
		}
	}
}

/****************************************************
*
****************************************************/
void Scheduler::printTable()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Scheduler::printTable");
	int numT = 0;

	AMS_DEBUG_TRACE(("=== Timers Info: ================================\n"));
	for( int i = 0; i < TIMERS_NUM; i++ )
	{
		if( NO_AMS_EVENT != timersInfo_[i].ev )
		{
			if( 0 == numT )
			{
				AMS_DEBUG_TRACE(("tag). event                  param\n"));
			}
			numT++;
			AMS_DEBUG_TRACE((" %d).  %s  %d\n",
							timersInfo_[i].tag,
							getAmsEventName(timersInfo_[i].ev),
							timersInfo_[i].param));
		}
	}
	AMS_DEBUG_TRACE(("=== %d timer[s] is ON ===========================\n", numT));
}
