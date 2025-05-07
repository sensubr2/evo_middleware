#ifndef TUNER_PROCESS_H
#define TUNER_PROCESS_H

#include <framework/inc/compactor.h>
#include <framework/inc/scheduler.h>
#include <config/inc/config.h>

#define TUNER_INFO      1   /* location of tuner id in the descriptor */

class Tuner{
public:
	Tuner(){}
	void SignalLock(const char* desc , Compactor *comp);
	void SignalLoss(const char* desc , Compactor *comp);
	void TimerTick(const char* desc , Compactor *comp);
};

#endif
