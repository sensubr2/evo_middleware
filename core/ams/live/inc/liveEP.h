#ifndef LIVE_EVENT_PROCESSOR_H
#define LIVE_EVENT_PROCESSOR_H

#include <framework/inc/eventProcessor.h>
#include <framework/inc/compactor.h>
#include "liveState.h"



class LiveEP : public EventProcessor 
{
public:
	LiveEP();
    virtual void   ProcessEvent   (const char *descriptor);
	virtual void   ProcessNotification(unsigned short message);
	LiveStateBase *GetCurrentState() const { return state_; }
	void		   SetCurrentState(LiveStateBase *s){state_ = s;}

private:
	LiveStateBase     *state_;
};

#endif




