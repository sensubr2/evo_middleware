#ifndef __EVENT_PROCESSOR_H
#define __EVENT_PROCESSOR_H

#include <framework/inc/amsEvents.h>
#include <framework/inc/observer.h>
#include "configParams.h"

class SsfMngr;
class Display;
class Compactor;

class EventProcessor : public Observer
{

public:
	EventProcessor();
	virtual void ProcessEvent(const char *descriptor);
	void		 AddCompactor(Compactor *c);
	Compactor*   GetDefualtCompactor(){return defaultCompactor;}
	void         SetDefualtCompactor(Compactor* comp){defaultCompactor = comp;
													  compactors_[0] = comp;}

private:
	Compactor      *compactors_[MAX_COMPACTORS];
	Compactor      *defaultCompactor;
	int             compIdx_;
};




#endif
