#ifndef SYSINFO_EVENT_PROCESSOR_H
#define SYSINFO_EVENT_PROCESSOR_H

#include "eventProcessor.h"
#include "compactor.h"



class sysInfoEP : public EventProcessor 
{
public:
	sysInfoEP();
    virtual void   ProcessEvent   (const char *descriptor);
	virtual void   ProcessNotification(unsigned short message);
	
private:
	
};

#endif




