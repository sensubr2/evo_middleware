#include "dvrCompactor.h"
#include "utils.h"
#include "amsDebug.h"
#define SUCCESS 1
#define FAILED 0
#define DEFAULT_RECORD_DURATION_MS DEFAULT_RECORD_DURATION*1000

AMS_DEBUG_DEFINE_FILE_INFO("DvrCompactor.cpp");
/****************************************************
*
****************************************************/
void deletStartEvent( StartEvent * pStartEvent );
/******************************************************
*
******************************************************/
DVRCompactor::DVRCompactor(EventProcessor *e): Compactor(e)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::DVRCompactor");

	for (unsigned int i=0;i<MAX_START_EVENT_COUNTER;i++){
		deletStartEvent(_startEvents+i);
	}
}
/******************************************************
*
******************************************************/
void deletStartEvent( StartEvent * pStartEvent )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("deletStartEvent");

	pStartEvent->channelObjectId=0;
	pStartEvent->progId=0;
	pStartEvent->duration=0;
	pStartEvent->IsReviewBuffer=0;
	pStartEvent->startTime=0;
}
/******************************************************
*
******************************************************/
int DVRCompactor::findMatchingStart(StartEvent **pStartEvent, long progId)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::findMatchingStart");

	unsigned int i=0;
	while (i<MAX_START_EVENT_COUNTER){
		if (_startEvents[i].progId==progId){
			*pStartEvent=_startEvents;
			*pStartEvent+=(int)i;
			return SUCCESS;
		}
		i++;
	}
	return FAILED;
}
/******************************************************
*
******************************************************/
int DVRCompactor::findFreeEvent(int* counter)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::findFreeEvent");

	unsigned int i=0;
	while (i<MAX_START_EVENT_COUNTER){ 
		if (_startEvents[i].channelObjectId==0){
			*counter=(int)i;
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
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::WriteData");

	switch(recType_)
	{
	case EV_RECORD:
		AMS_DEBUG_TRACE(("SKY_NZ DVRCompactor: Write EV_RECORD\n"));
		b << (short)newDvr_.GetChannelObgect()
		  << newDvr_.GetStartRecord()
		  << newDvr_.GetEndRecord()
		  << newDvr_.GetReviewBufferFlag();	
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
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::Store");

	recType_ = NO_CHANGE;
	evClass_ = 0;

	long duration;
	char IsReviewBuffer=1;
	long channelObjectId;
	long progId=-1;
	long startTime;
	long endTime;

	int counter;
	StartEvent *pStartEvent=0;

	switch((des[0] & 0xff))
	{
	case RB_RECORDING_START:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		duration=SetLong(des+13);
		if ((duration<DEFAULT_RECORD_DURATION_MS)||findMatchingStart(&pStartEvent,progId))  //if RB starts on event that is already being recorded.
			break;
		if(findFreeEvent(&counter)){
			_startEvents[counter].channelObjectId=channelObjectId;
			_startEvents[counter].progId=progId;			
			_startEvents[counter].duration=duration;
			_startEvents[counter].startTime=timeStamp_;
			_startEvents[counter].IsReviewBuffer=1;
		}
		break;
	case RECORDING_START:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		duration=SetLong(des+13);
		IsReviewBuffer=des[17];

		if (IsReviewBuffer){
			break;
		}

		if(findFreeEvent(&counter)){
			_startEvents[counter].channelObjectId=channelObjectId;
			_startEvents[counter].progId=progId;
			_startEvents[counter].duration=duration;
			_startEvents[counter].startTime=timeStamp_;
			_startEvents[counter].IsReviewBuffer=IsReviewBuffer;
		}
		break; 
	case RECORDING_STOP:
		IsReviewBuffer=des[21] ;
		if (IsReviewBuffer)
		{ //count on cut and save to report this
			break;
		}
	case CUT_AND_SAVE:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		endTime=SetLong(des+13);
		duration=SetLong(des+17);
		findMatchingStart(&pStartEvent,progId);
		if(pStartEvent!=0){
			if (duration <= pStartEvent->duration+DEFAULT_RECORD_DURATION_MS){
				deletStartEvent(pStartEvent);
			return;
			}
			newDvr_.SetStartRecord(pStartEvent->startTime); 
			deletStartEvent(pStartEvent);
		}else{			
			newDvr_.SetStartRecord(startTime); 			
		}
		if (0 == startTime)
			return;
		newDvr_.SetChannelObject(channelObjectId);
		newDvr_.SetEndRecord(endTime); 
		newDvr_.SetReviewBufferFlag(IsReviewBuffer);

		recType_ = EV_RECORD;
		evClass_ = newDvr_.GetDataClass();
		break;

	case DELETE_PROG:
		newDvr_.SetChannelObject(SetLong(des + 1));
		newDvr_.SetRecordedTime(SetLong(des + 5));
		progId=SetLong(des+9);
		IsReviewBuffer=des[13];
		if (findMatchingStart(&pStartEvent,progId))
			deletStartEvent(pStartEvent);
		if ((0 == newDvr_.GetRecordedTime())||IsReviewBuffer)
			return;
		recType_ = EV_DELETE_PROG;
		evClass_ = newDvr_.GetDataClass();
		break;
	default:
		break;
	}
}
