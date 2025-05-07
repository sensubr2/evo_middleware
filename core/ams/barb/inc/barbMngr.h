#ifndef BARB_COMPACTOR_H
#define BARB_COMPACTOR_H

#include <framework/inc/amsData.h>
#include <framework/inc/outBuffer.h>
#include "barb.h"
#include "barbData.h"
#include "configParams.h"


class BarbMngr{
public:
	static BarbMngr*        GetInstance();
	void                    ProcessEvent(const char *des);
	void                    Send(BarbLiveData &l);
	void                    Send(BarbPlayData &p); 
	
	void                    ResetData();
	static void	            SetReportFunc(pvr_monitor_fct f) {reportFunc_ = f;}
    static void			    DummyFunc(char *data);

private:
	BarbMngr(){}
	unsigned char           record_[LARGEST_RECORD];
	BarbLiveData            barbLiveData_;
	BarbPlayData			barbPlayData_;
	static pvr_monitor_fct	reportFunc_;
};

#endif


