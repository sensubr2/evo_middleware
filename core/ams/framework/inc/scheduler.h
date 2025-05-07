#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <amsportinglayer/inc/Timer.h>

class Scheduler{
public:
	static Scheduler* GetInstance();
	static void SchedulerCallback(unsigned long tag);
	void StartTimer(int sec, AmsEvent eventType, unsigned long param );
	void StopTimer(AmsEvent eventType, unsigned long param );
	void SetTimerInfoById(short id, TimerInfo info){timersInfo_[id] = info;}
	TimerInfo GetTimerInfoById(short id){return timersInfo_[id];}
	AmsTimer  GetTimer(){return timer_;}

private:
	Scheduler();
	AmsTimer timer_;
	static TimerInfo timersInfo_[TIMERS_NUM];
	void printTable();
};


#endif



