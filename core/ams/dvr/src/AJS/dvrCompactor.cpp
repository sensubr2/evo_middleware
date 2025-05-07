#include "dvrCompactor.h"
#include "utils.h"
#include "amsDebug.h"
#define SUCCESS 1
#define FAILED 0
#define DEFAULT_RECORD_DURATION_MS DEFAULT_RECORD_DURATION*1000

#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY

extern "C" {

	int AMS_IsPvrModeEnabled();
	void AMS_SetPvrModeDisable();
}
#endif

AMS_DEBUG_DEFINE_FILE_INFO("DvrCompactor.cpp");
/****************************************************
*
****************************************************/
void deletStartEvent( StartEvent * pStartEvent );
/******************************************************
*
******************************************************/
DVRCompactor::DVRCompactor(EventProcessor *e, DvrAdapter* dvr_ad): Compactor(e)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::DVRCompactor");

	for (int i=0;i<MAX_START_EVENT_COUNTER;i++){
		deletStartEvent(_startEvents+i);
	}
	dvr_ad_ = dvr_ad;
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
		AMS_DEBUG_TRACE(("NewCo DVRCompactor: Write EV_RECORD\n"));
		b	<< newDvr_.GetChannelObgect()
			<< newDvr_.GetStream()
			<< newDvr_.GetNetwork()
			<< newDvr_.GetStartRecord()
			<< newDvr_.GetEndRecord()
			<< newDvr_.GetReviewBufferFlag(); 
		break;
	case EV_DELETE_PROG:
		AMS_DEBUG_TRACE(("NewCo DVRCompactor: Write EV_DELETE_PROG\n"));
		b	<< newDvr_.GetChannelObgect()
			<< newDvr_.GetStream()
			<< newDvr_.GetNetwork()
			<< newDvr_.GetRecordedTime(); 
		break;
	case EV_VOD_DOWNLOAD:
        AMS_DEBUG_TRACE(("NewCo DVRCompactor: Write EV_VOD_DOWNLOAD\n"));
		b.SetIdx(newDvr_.GetAssetIdLen());
		b	<< newDvr_.GetAssetIdLen();
		b	<< newDvr_.GetAssetId();
		b	<< newDvr_.GetFinalDownloadSize();
		b	<< newDvr_.GetDownloadSize();
		b	<< newDvr_.GetCimpDuration();
		b	<< newDvr_.GetDownloadStat();
		b	<< newDvr_.GetCompletionStat();
		b	<< newDvr_.GetStopReas();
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
	long networkId;
	long streamId;
    char assetIdLen;
    char asset_id[XCATALOG_XTV_S_ASSET_ID_LEN];

	int counter;
	StartEvent *pStartEvent=0;
    
	AMS_DEBUG_TRACE(("Record Table before new event:\n")); 
	for( int i = 0; i < MAX_START_EVENT_COUNTER; i++){
      AMS_DEBUG_TRACE(("%d, %d, %d, %d, %d\n",_startEvents[i].channelObjectId, _startEvents[i].progId,_startEvents[i].duration,_startEvents[i].startTime,_startEvents[i].IsReviewBuffer)); 
	}

#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY

	if(AMS_IsPvrModeEnabled() == 0)
	{
		AMS_DEBUG_TRACE(("<<<<<<<< AMS_IsPvrModeEnabled mode off >>>>>>>>\n")); 
		return;
	}

#endif

	switch((des[0] & 0xff))
	{
	case RB_RECORDING_START:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		duration=SetLong(des+13);
		networkId=SetLong(des+17);
		streamId=SetLong(des+21);
		if ((duration<DEFAULT_RECORD_DURATION_MS)||findMatchingStart(&pStartEvent,progId))  //if RB starts on event that is already being recorded.
			break;

		if(findFreeEvent(&counter)){
			_startEvents[counter].channelObjectId=channelObjectId;
			_startEvents[counter].progId=progId;			
			_startEvents[counter].duration=duration;
			_startEvents[counter].startTime=timeStamp_;
			_startEvents[counter].IsReviewBuffer=1;
			AMS_DEBUG_TRACE(("Store RB_RECORDING_START  counter = %d\n", counter));
		}
		break;
	case RECORDING_START:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		duration=SetLong(des+13);
		IsReviewBuffer=des[17];
		networkId=SetLong(des+18);
		streamId=SetLong(des+22);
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
			 AMS_DEBUG_TRACE(("Store RECORDING_START counter = %d\n", counter));
		}
		break; 
	case RECORDING_STOP:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		endTime=SetLong(des+13);
		duration=SetLong(des+17);
		IsReviewBuffer=des[21] ;
		networkId=SetLong(des+22);
		streamId=SetLong(des+26);
		AMS_DEBUG_TRACE(("get RECORDING_STOP IsReviewBuffer = %d\n", IsReviewBuffer));
		if (IsReviewBuffer)
		{ //count on cut and save to report this
			break;
		}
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
		newDvr_.SetNetwork(networkId);
		newDvr_.SetStream(streamId);

		recType_ = EV_RECORD;
		evClass_ = newDvr_.GetDataClass();
		AMS_DEBUG_TRACE(("Store Prepare Recrding event\n"));
		break;
	case CUT_AND_SAVE:
		channelObjectId=SetLong(des+1);
		progId=SetLong(des+5);
		startTime=SetLong(des+9);
		endTime=SetLong(des+13);
		duration=SetLong(des+17);
		networkId=SetLong(des+21);
		streamId=SetLong(des+25);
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
		newDvr_.SetNetwork(networkId);
		newDvr_.SetStream(streamId);

		recType_ = EV_RECORD;
		evClass_ = newDvr_.GetDataClass();
		AMS_DEBUG_TRACE(("Store Prepare Recrding event\n"));
		break;
	case DELETE_PROG:
		newDvr_.SetChannelObject(SetLong(des + 1));
		newDvr_.SetRecordedTime(SetLong(des + 5));
		progId=SetLong(des+9);
		IsReviewBuffer=des[13];
		networkId=SetLong(des+14);
		streamId=SetLong(des+18);
		newDvr_.SetNetwork(networkId);
		newDvr_.SetStream(streamId);
		if (findMatchingStart(&pStartEvent,progId))
			deletStartEvent(pStartEvent);
		if ((0 == newDvr_.GetRecordedTime())||IsReviewBuffer)
			return;
		recType_ = EV_DELETE_PROG;
		evClass_ = newDvr_.GetDataClass();
		break;
    case VOD_DOWNLOAD:
        if(dvr_ad_->FindCatProgHandle(SetLong(des + 1))!= X_OK){
            AMS_DEBUG_ERROR(("couldn't get the prog handle with %08x prog id", SetLong(des + 1)));
            break;
        }
        dvr_ad_->GetCatAssetId(asset_id, &assetIdLen);       
		if(assetIdLen == 0){
			asset_id[0] = '0';
			assetIdLen = 1;
		}
        newDvr_.SetAssetId(asset_id, assetIdLen);
        newDvr_.SetDownloadStat((char)(SetLong(des + 5)));
        newDvr_.SetCompletionStat((char)(SetLong(des + 9)));
        newDvr_.SetStopReas((char)(SetLong(des + 13)));
        newDvr_.SetDownloadSize(dvr_ad_->GetCatDownloadSizeInKb());
        newDvr_.SetFinalDownloadSize(dvr_ad_->GetCatFinalDownloadSizeInKb());
        newDvr_.SetCimpDuration(dvr_ad_->GetCatCimpDuration());
        SetEventClass(4096); //the 13th bit
        SetRecordType(EV_VOD_DOWNLOAD);
        break;
#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY
	case STOP_DVR:
		/*Recived event to disable pvr and return call back to XTV with user habdler and device handler*/
		AMS_DEBUG_TRACE(("STOP_DVR devicehandle : %lu : userHandle : %lu\n",SetLong(des+1), SetLong(des+5)));
		AMS_SetPvrModeDisable();
		XINIT_ClientStoppedDevice(SetLong(des+5), SetLong(des+1), XSTATUS_OK);
		break;
#endif
	default:
		break;
	}

	AMS_DEBUG_TRACE(("Record Table after new event:\n")); 
	for( int i = 0; i < MAX_START_EVENT_COUNTER; i++){
		  AMS_DEBUG_TRACE(("%d, %d, %d, %d, %d\n",_startEvents[i].channelObjectId, _startEvents[i].progId,_startEvents[i].duration,_startEvents[i].startTime,_startEvents[i].IsReviewBuffer)); 
	}
}
