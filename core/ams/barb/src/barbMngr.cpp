#include <framework/inc/outBuffer.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/utils.h>
#include "barb.h"
#include "barbMngr.h"
#include "amsDebug.h"
#include "amsQueue.h"

AMS_DEBUG_DEFINE_FILE_INFO("barbMndr.cpp");
/***********************************************************
*
***********************************************************/
pvr_monitor_fct BarbMngr::reportFunc_ = BarbMngr::DummyFunc;
/***********************************************************
*
***********************************************************/
BarbMngr* BarbMngr::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("BarbMngr::GetInstance");

	static BarbMngr barbMngr;

	return &barbMngr;
}

/***********************************************************
*
***********************************************************/
void BarbMngr::ProcessEvent(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("BarbMngr::ProcessEvent");

	BarbLiveData live;
	BarbPlayData play;
    
	AMS_DEBUG_TRACE(("event type = %d\n", des[0]));

	switch((des[0] & 0xff))
	{
	case PROGRAM_OPEN:
		live.SetLiveData(AmsQueue::GetInstance()->GetNetworkId(), SetLong(des + 1), SetLong(des + 5));
	    Send(live);
		break;
	case LIVE_OFF:
		barbLiveData_.Reset();
		break;
	case SPEED:
		play.SetPlayData(SetLong(des + 1),SetLong(des + 5), SetLong(des + 9));
	    Send (play);
		break;
	case PLAY_OFF:
		barbPlayData_.Reset();
		break;
	default:
		break;
	}
}

/***********************************************************
*
***********************************************************/
void BarbMngr::Send(BarbLiveData &l)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("BarbMngr::Send(BarbLiveData &)");

	OutBufferLe b(record_);

	if (barbLiveData_ == l ){
		AMS_DEBUG_TRACE(("Same live event, ignore!\n"));
		return;
	}

	barbLiveData_ = l;
    barbLiveData_.Write(b);
	AMS_DEBUG_TRACE(("BarbMessage :%02x-%02x-%02x-%02x-%02x-%02x-%02x-%02x",
					record_[0], record_[1], record_[2], record_[3],
					record_[4], record_[5], record_[6], record_[7]));
	reportFunc_((char *)record_);
}

/***********************************************************
*
***********************************************************/
void BarbMngr::Send(BarbPlayData &p)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("BarbMngr::Send(BarbPlayData &)");

	OutBufferLe b(record_);

	if(p.GetRecordedTime() == 0){
	   AMS_DEBUG_ERROR(("Invalid recorded time!\n"));
	   return;
	}

	if (barbPlayData_ == p){
		AMS_DEBUG_TRACE(("Same play event, ignore!\n"));
		return;
	}

	barbPlayData_ = p;
	barbPlayData_.Write(b);
    AMS_DEBUG_TRACE(("BarbMessage :%02x-%02x-%02x-%02x-%02x-%02x-%02x-%02x-%02x",
					record_[0], record_[1], record_[2], record_[3],
					record_[4], record_[5], record_[6], record_[7], record_[8]));
	reportFunc_((char *)record_);
}

/***********************************************************
*
***********************************************************/
void  BarbMngr::DummyFunc(char *data)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("BarbMngr::DummyFunc");

	AMS_DEBUG_ERROR(("Barb is not initialized\n" ));
	return ;
}
