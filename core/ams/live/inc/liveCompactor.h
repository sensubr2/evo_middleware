#ifndef LIVE_COMPACTOR_H
#define LIVE_COMPACTOR_H

#include <framework/inc/compactor.h>
#include <framework/inc/amsData.h>
#include <framework/inc/outBuffer.h>
#include "liveData.h"



class LiveCompactor :public Compactor{
public:
	LiveCompactor(EventProcessor *e): Compactor(e){}
	virtual void  Store(const char *descriptor);
    virtual void  WriteData(OutBufferBe &b);
	virtual void  ResetData();
	LiveData* GetNewData(){return &newLive_;}
	LiveData* GetCurrData(){return &currLive_;}

private:
	RecordType compare();
	void copyData(){currLive_ = newLive_;}
					
    LiveData            newLive_;
	LiveData            currLive_;
};

#endif


