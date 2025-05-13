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
DVRCompactor::DVRCompactor(EventProcessor *e, DvrAdapter* dvr_ad): Compactor(e)
{
    AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::DVRCompactor");

    for (unsigned int i=0;i<MAX_START_EVENT_COUNTER;i++){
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

    unsigned int i=0;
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

    unsigned int i=0;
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
            AMS_DEBUG_TRACE(("VIASAT DVRCompactor: Write EV_RECORD \n"));
            b<< newDvr_.GetNetwork()
            << newDvr_.GetStream()
            << newDvr_.GetChannelObgect()
            << newDvr_.GetStartRecord()
            << newDvr_.GetEndRecord()
            << newDvr_.GetReviewBufferFlag(); 
            break;
            
        case EV_DELETE_PROG:
            AMS_DEBUG_TRACE(("VIASATPVR DVRCompactor: Write Delete_Prog\n"));
            b<< newDvr_.GetNetwork()
            << newDvr_.GetStream()
            << newDvr_.GetChannelObgect()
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

    int counter;
    StartEvent *pStartEvent=0;

    AMS_DEBUG_TRACE(("Record Table before new event:\n")); 
    for( unsigned int i = 0; i < MAX_START_EVENT_COUNTER; i++)
    {
        AMS_DEBUG_TRACE(("%d, %d, %d, %d, %d\n",_startEvents[i].channelObjectId, _startEvents[i].progId,_startEvents[i].duration,_startEvents[i].startTime,_startEvents[i].IsReviewBuffer)); 
    }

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
        if(pStartEvent!=0)
        {
            if (duration <= pStartEvent->duration+DEFAULT_RECORD_DURATION_MS)
            {
                deletStartEvent(pStartEvent);
                AMS_DEBUG_TRACE(("The current recording shorter than DEFAULT_RECORD_DURATION_MS \n"));
                return;
            }
            newDvr_.SetStartRecord(pStartEvent->startTime); 
            deletStartEvent(pStartEvent);
        }
        else{   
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
        if(pStartEvent!=0)
        {
            if (duration <= pStartEvent->duration+DEFAULT_RECORD_DURATION_MS)
            {
                deletStartEvent(pStartEvent);
                AMS_DEBUG_TRACE(("The current recording shorter than DEFAULT_RECORD_DURATION_MS \n"));
                return;
            }
            newDvr_.SetStartRecord(pStartEvent->startTime); 
            deletStartEvent(pStartEvent);
        }
        else
        {   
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
        AMS_DEBUG_TRACE(("Store Prepare Recording event\n"));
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

    default:
        break;
    }

    AMS_DEBUG_TRACE(("Record Table after new event:\n")); 
    for( unsigned int i = 0; i < MAX_START_EVENT_COUNTER; i++)
    {
        AMS_DEBUG_TRACE(("%d, %d, %d, %d, %d\n",
            _startEvents[i].channelObjectId, _startEvents[i].progId,_startEvents[i].duration,
            _startEvents[i].startTime,_startEvents[i].IsReviewBuffer)); 
    }

}

