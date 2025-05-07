#ifndef AMS_TIMER_H
#define AMS_TIMER_H

#include <framework/inc/amsEvents.h>

#define TIMERS_NUM 5

typedef void (*TimerCallback)(unsigned long tag);


struct TimerInfo{
	unsigned long tag;
	AmsEvent      ev;
	unsigned long param;
};


struct TimerHandle{
	unsigned long tag;
	void*         handle;
};


class AmsTimer{
public:
	AmsTimer():timerIdx_(0),timerCallback_(0)
	{
		for (int i = 0; i < TIMERS_NUM; i++){
			handles[i].tag    = 0;
			handles[i].handle = 0;
   		}
	}

	void Init(TimerCallback t, unsigned long tag);
	unsigned long Start(int sec, TimerInfo info);
	unsigned long Stop(TimerInfo info);
	static long GetCurrTime();
	static long GetHour();
	//void CALLBACK lpTimerFunc(HWND hwnd, UINT uMsg, UINT idEvent, DWORD dwTime);
	//TIMERPROC lpTimerFunc;

	TimerHandle     handles[TIMERS_NUM];
	int             timerIdx_;
	TimerCallback  timerCallback_;
};


#endif
