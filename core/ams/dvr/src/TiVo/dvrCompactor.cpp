#include <dvr/inc/dvrCompactor.h>
#include <framework/inc/utils.h>
#include <amsportinglayer/inc/Timer.h>
#include "amsDebug.h"
#define SUCCESS 1
#define FAILED 0
#define DEFAULT_RECORD_DURATION_MS DEFAULT_RECORD_DURATION*1000

void deletStartEvent( StartEvent * pStartEvent )
{
	pStartEvent->channelObjectId=0;
	pStartEvent->progId=0;
	pStartEvent->duration=0;
	pStartEvent->IsReviewBuffer=0;
	pStartEvent->startTime=0;
}
/******************************************************
*
******************************************************/
DVRCompactor::DVRCompactor(EventProcessor *e): Compactor(e){
	for (int i=0;i<MAX_START_EVENT_COUNTER;i++){
		deletStartEvent(_startEvents+i);
	}
}
/******************************************************
*
******************************************************/
int DVRCompactor::findMatchingStart(StartEvent **pStartEvent, long progId){
	int i=0;
	while (i<MAX_START_EVENT_COUNTER){
		if (_startEvents[i].progId==progId){
			*pStartEvent=_startEvents;
			*pStartEvent+=i;
			return SUCCESS;
		}
		i++;
	}
	return FAILED;
}
/******************************************************
*
******************************************************/
int DVRCompactor::findFreeEvent(int* counter){
	int i=0;
	while (i<MAX_START_EVENT_COUNTER){ 
		if (_startEvents[i].channelObjectId==0){
			*counter=i;
			return SUCCESS;
		}
		i++;
	}
	return FAILED;
}
/******************************************************
*
******************************************************/
void DVRCompactor::WriteData(OutBufferBe &b)
{
	switch(recType_)
	{
	case EV_RECORD:
		b << newDvr_.GetChannelObgect()
		  << newDvr_.GetStartRecord()
		  << newDvr_.GetEndRecord()
		  << newDvr_.GetReviewBufferFlag();	
		break;
	case EV_DELETE_PROG:
		b << newDvr_.GetChannelObgect()
          << newDvr_.GetRecordedTime();
		break;
	default:
		break;
	}
}

/******************************************************
*
******************************************************/
void DVRCompactor::Store(const char *des)
{
	recType_ = NO_CHANGE;
	evClass_ = 0;

	switch((des[0] & 0xff)){
	case RECORD:
		newDvr_.SetChannelObject(SetLong(des + 1));
		newDvr_.SetStartRecord(SetLong(des + 5));
		newDvr_.SetEndRecord(SetLong(des + 9));
		newDvr_.SetReviewBufferFlag(des[13]);
		recType_ = EV_RECORD;
		evClass_ = newDvr_.GetDataClass();
		break; 

	case DELETE_PROG:
		newDvr_.SetChannelObject(SetLong(des + 1));
		newDvr_.SetRecordedTime(SetLong(des + 5));
		recType_ = EV_DELETE_PROG;
		evClass_ = newDvr_.GetDataClass();
		break;
	default:
		break;
	}
}

