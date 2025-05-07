#ifndef SSFMNGR_EVENT_PROCESSOR_H
#define SSFMNGR_EVENT_PROCESSOR_H

#include "eventProcessor.h"
#include "ssfMngr.h"

#define TIMER_VALUE      1800
 
class SsfMngrEP : public EventProcessor
{
public:
	SsfMngrEP();
	virtual void   ProcessEvent(const char *descriptor);
	virtual void   ProcessNotification(unsigned short message);

private:
	SsfMngr* ssf_;
};





#endif
