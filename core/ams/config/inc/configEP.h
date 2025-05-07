#ifndef CONFIG_EVENT_PROCESSOR_H
#define CONFIG_EVENT_PROCESSOR_H


#include <framework/inc/eventProcessor.h>
#include <framework/inc/compactor.h>
#include <config/inc/config.h>


class ConfigEP : public EventProcessor 
{
public:
	ConfigEP();
	virtual void   ProcessEvent   (const char *descriptor);
	Config *cfg_;

};




#endif

