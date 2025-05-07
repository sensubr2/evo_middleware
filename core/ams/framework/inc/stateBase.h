#ifndef _STATE_BASE_H
#define _STATE_BASE_H

#include <framework/inc/scheduler.h>
#include <framework/inc/amsEvents.h>

#define mCfgInstance Config::GetInstance()

class StateBase 
{
public:
	StateBase(){}
	void PrintName();	
	void PrintName(const char *event);	

protected:
	char   *name_;
};

#endif
