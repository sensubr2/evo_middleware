#ifndef SIGNAL_STATE_H
#define SIGNAL_STATE_H

#include <framework/inc/compactor.h>
#include <framework/inc/stateBase.h>
#include <framework/inc/scheduler.h>
#include <config/inc/config.h>

#include "amsDebug.h"

#define TUNER_INFO      1   /* location of tuner id in the descriptor */


class SignalStateBase: public StateBase
{
public:
	SignalStateBase(){}
	virtual void SignalLock(const char*  , Compactor *){};
	virtual void SignalLoss(const char* , Compactor *){};
	virtual void TimerTick(const char* , Compactor *){};
	
	
};


class ApgBootendState: public SignalStateBase
{
public:
	static ApgBootendState* GetInstance();
	virtual void SignalLock(const char* desc , Compactor *comp);
	virtual void SignalLoss(const char* desc , Compactor *comp);
	virtual void TimerTick(const char* desc , Compactor *comp);

private:
	ApgBootendState(){name_=((char*) "ApgBootendState");}
	

};

class ApgBootscanState: public SignalStateBase
{
public:
	static ApgBootscanState* GetInstance();

private:
	ApgBootscanState(){name_ = ((char*) "ApgBootscanState");}

};


#endif


