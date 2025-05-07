#ifndef SIGNAL_EVENT_PROCESSOR_H
#define SIGNAL_EVENT_PROCESSOR_H


#include <framework/inc/eventProcessor.h>
#include <framework/inc/compactor.h>
#include <signal/inc/signalState.h>
#include "configParams.h"


class SignalEP : public EventProcessor{
public:
	SignalEP(){state_ = ApgBootendState::GetInstance();}
	virtual void ProcessEvent(const char *descriptor);
	SignalStateBase *GetCurrentState() const { return state_; }
	void		 SetCurrentState(SignalStateBase *s){state_ = s;}

	SignalStateBase* state_;
};

#endif

