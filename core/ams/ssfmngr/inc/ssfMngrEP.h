#ifndef SSFMNGR_EVENT_PROCESSOR_H
#define SSFMNGR_EVENT_PROCESSOR_H

#include "eventProcessor.h"
#include "ssfMngr.h"

class SsfMngrEP : public EventProcessor
{
public:
	SsfMngrEP();
	virtual void   ProcessEvent(const char *descriptor);
	virtual void   ProcessNotification(unsigned short message);

private:
	void		startCallbackTimer(int status);
	void		stopCallbackTimer();
	long		getTimeTillConnectionWin();
	void        HandleIntervalMethodTimer();

	SsfMngr* ssf_;
	AmsEvent ev_;
};





#endif
