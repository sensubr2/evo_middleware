#ifndef DVR_COMPACTOR_H
#define DVR_COMPACTOR_H

#include "compactor.h"
#include "dvrData.h"
#include "DvrAdapter.h"

struct StartEvent{
	long channelObjectId;
	long progId;
	long duration;
	long startTime;
	char IsReviewBuffer;
	long booking_type;
};

class DVRCompactor :public Compactor{
public:
	DVRCompactor(EventProcessor *e, DvrAdapter* dvr_ad = NULL);
	virtual void  Store(const char *descriptor);
	virtual void  WriteData(OutBufferBe &b);
	DvrData* GetNewData(){return &newDvr_;}
	int findMatchingStart(StartEvent **pStartEvent, long progHandle);
	int findFreeEvent(int* counter);

private:
	DvrData     newDvr_;
	StartEvent _startEvents[MAX_START_EVENT_COUNTER];
	DvrAdapter*	dvr_ad_;
};


#endif

