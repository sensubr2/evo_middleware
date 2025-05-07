#include "dvrCompactor.h"
#include "utils.h"
#include "amsDebug.h"
#include "amsQueue.h"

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

	for (int i=0;i<MAX_START_EVENT_COUNTER;i++){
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

	int i=0;
	while (i<MAX_START_EVENT_COUNTER){
		if (_startEvents[i].progId==progId){
			*pStartEvent=_startEvents;
			*pStartEvent+=i;
			return SUCCESS;
		}
		i++;
	}
	AMS_DEBUG_ERROR(("fail\n"));
	return FAILED;
}
/******************************************************
*
******************************************************/
int DVRCompactor::findFreeEvent(int* counter)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::findFreeEvent");

	int i=0;
	while (i<MAX_START_EVENT_COUNTER){ 
		if (_startEvents[i].channelObjectId==0){
			*counter=i;
			return SUCCESS;
		}
		i++;
	}
	AMS_DEBUG_ERROR(("fail\n"));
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
		AMS_DEBUG_TRACE(("FOXTEL DVRCompactor: Write EV_RECORD\n"));
		b << (short)newDvr_.GetChannelObgect()
		  << newDvr_.GetStartRecord()
		  << newDvr_.GetEndRecord()
		  << newDvr_.GetReviewBufferFlag()
		  << newDvr_.GetBookingType();
		break;
	case EV_BOOKING:
		AMS_DEBUG_TRACE(("FOXTEL DVRCompactor: Write EV_BOOKING\n"));
		b << newDvr_.GetLiveNetwork()
			<< newDvr_.GetLiveTransponder()
			<< newDvr_.GetLiveService()
			<< (short)newDvr_.GetChannelObgect()
			<< newDvr_.GetRecordedTime()
			<< newDvr_.GetBookingType();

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
    unsigned short network = 0;
	recType_ = NO_CHANGE;
	evClass_ = 0;

	long duration;
	char IsReviewBuffer=1;
	long channelObjectId;
	long progId=-1;
	long startTime;
	long endTime;
	long booking_type = 0;

	int counter;
	StartEvent *pStartEvent=0;
    
	AMS_DEBUG_TRACE(("Record Table before new event:\n")); 
	for( int i = 0; i < MAX_START_EVENT_COUNTER; i++){
      AMS_DEBUG_TRACE(("%d, %d, %d, %d, %d\n",_startEvents[i].channelObjectId, _startEvents[i].progId,_startEvents[i].duration,_startEvents[i].startTime,_startEvents[i].IsReviewBuffer)); 
	}

	switch((des[0] & 0xff))
	{
	case PROGRAM_OPEN: 
		network = AmsQueue::GetInstance()->GetNetworkId();
		newDvr_.SetProgram(network,
			(unsigned short)(SetLong(des+1)),
			(unsigned short)(SetLong(des+5)));
		break;
	case RB_RECORDING_START:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		duration=SetLong(des+13);
		booking_type = SetLong(des + 25);
		if ((duration<DEFAULT_RECORD_DURATION_MS)||findMatchingStart(&pStartEvent,progId))  //if RB starts on event that is already being recorded.
			break;

		if(findFreeEvent(&counter)){
			_startEvents[counter].channelObjectId=channelObjectId;
			_startEvents[counter].progId=progId;			
			_startEvents[counter].duration=duration;
			_startEvents[counter].startTime=timeStamp_;
			_startEvents[counter].IsReviewBuffer=1;
			_startEvents[counter].booking_type=booking_type;
			AMS_DEBUG_TRACE(("Store RB_RECORDING_START  counter = %d\n", counter));
		}
		break;
	case RECORDING_START:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		duration=SetLong(des+13);
		IsReviewBuffer=des[17];
		booking_type = SetLong(des + 25);
        AMS_DEBUG_TRACE(("get RECORDING_START IsReviewBuffer = %d\n", IsReviewBuffer));
		
		if (IsReviewBuffer){
			break;
		}

		if(findFreeEvent(&counter)){
			_startEvents[counter].channelObjectId=channelObjectId;
			_startEvents[counter].progId=progId;
			_startEvents[counter].duration=duration;
			_startEvents[counter].startTime=timeStamp_;
			_startEvents[counter].IsReviewBuffer=IsReviewBuffer;
			_startEvents[counter].booking_type=booking_type;
			 AMS_DEBUG_TRACE(("Store RECORDING_START counter = %d\n", counter));
		}
		break; 
	case RECORDING_STOP:
		IsReviewBuffer=des[21] ;
		AMS_DEBUG_TRACE(("get RECORDING_STOP IsReviewBuffer = %d\n", IsReviewBuffer));
		if (IsReviewBuffer)
		{ //count on cut and save to report this
			break;
		}
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		endTime=SetLong(des+13);
		duration=SetLong(des+17);
		booking_type = SetLong(des+30);
		findMatchingStart(&pStartEvent,progId);
		if(pStartEvent!=0){
			if (duration <= pStartEvent->duration+DEFAULT_RECORD_DURATION_MS){
				deletStartEvent(pStartEvent);
				AMS_DEBUG_TRACE(("The current recording shorter than DEFAULT_RECORD_DURATION_MS \n"));
				return;
			}
			newDvr_.SetStartRecord(pStartEvent->startTime); 
			deletStartEvent(pStartEvent);
		}else{	
			if (0 == startTime)
				return;
			newDvr_.SetStartRecord(startTime); 			
		}
		newDvr_.SetChannelObject(channelObjectId);
		newDvr_.SetEndRecord(endTime); 
		newDvr_.SetReviewBufferFlag(IsReviewBuffer);
		newDvr_.SetBookingType(booking_type);

		recType_ = EV_RECORD;
		evClass_ = newDvr_.GetDataClass();
		AMS_DEBUG_TRACE(("RECORDING_STOP Store Prepare Recrding event\n"));
		break;
	case CUT_AND_SAVE:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		endTime=SetLong(des+13);
		duration=SetLong(des+17);
		booking_type = SetLong(des+29);
		findMatchingStart(&pStartEvent,progId);
		if(pStartEvent!=0){
			if (duration <= pStartEvent->duration+DEFAULT_RECORD_DURATION_MS){
				deletStartEvent(pStartEvent);
				AMS_DEBUG_TRACE(("The current recording shorter than DEFAULT_RECORD_DURATION_MS \n"));
				return;
			}
			newDvr_.SetStartRecord(pStartEvent->startTime); 
			deletStartEvent(pStartEvent);
		}else{	
			if (0 == startTime)
				return;
			newDvr_.SetStartRecord(startTime); 			
		}
		newDvr_.SetChannelObject(channelObjectId);
		newDvr_.SetEndRecord(endTime); 
		newDvr_.SetReviewBufferFlag(IsReviewBuffer);
		newDvr_.SetBookingType(booking_type);

		recType_ = EV_RECORD;
		evClass_ = newDvr_.GetDataClass();
		AMS_DEBUG_TRACE(("CUT_AND_SAVE Store Prepare Recrding event\n"));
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
	case BOOKING:
		newDvr_.SetChannelObject(SetLong(des + 1));
		newDvr_.SetRecordedTime(SetLong(des + 5));
		newDvr_.SetBookingType(SetLong(des + 17));
		recType_ = EV_BOOKING;
		evClass_ = newDvr_.GetDataClass();
		break;
	default:
		break;
	}

	AMS_DEBUG_TRACE(("Record Table after new event:\n")); 
	for( int i = 0; i < MAX_START_EVENT_COUNTER; i++){
		  AMS_DEBUG_TRACE(("%d, %d, %d, %d, %d\n",_startEvents[i].channelObjectId, _startEvents[i].progId,_startEvents[i].duration,_startEvents[i].startTime,_startEvents[i].IsReviewBuffer)); 
	}
}
