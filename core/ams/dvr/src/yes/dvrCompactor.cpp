#include <dvr/inc/dvrCompactor.h>
#include <framework/inc/utils.h>
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("DvrCompactor.cpp");
DVRCompactor::DVRCompactor(EventProcessor *e): Compactor(e){}
/******************************************************
*
******************************************************/
void DVRCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::WriteData");
	switch(recType_)
	{
	case EV_RECORD:
		AMS_DEBUG_TRACE((" YES DVRCompactor: Write EV_RECORD\n"));
		b << (short)newDvr_.GetNetwork()
			<< (char) newDvr_.GetStream()
			<<newDvr_.GetChannelObgect()
			<< newDvr_.GetStartRecord()
			<< newDvr_.GetEndRecord()
			<< newDvr_.GetReviewBufferFlag(); 
		break;
	case EV_DELETE_PROG:
		AMS_DEBUG_TRACE((" YES DVRCompactor: Write EV_DELETE_PROG\n"));
		b << (short)newDvr_.GetNetwork()
			<< (char)newDvr_.GetStream()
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
	recType_ = NO_CHANGE;
	evClass_ = 0;
	switch((des[0] & 0xff)){
	case RECORD:
		newDvr_.SetChannelObject(SetLong(des + 1));
		newDvr_.SetStartRecord(SetLong(des + 5));
		newDvr_.SetEndRecord(timeStamp_);
		newDvr_.SetReviewBufferFlag(des[9]);
		newDvr_.SetNetwork(SetLong(des + 10));
		newDvr_.SetStream(SetLong(des + 14));
		if (0 == newDvr_.GetStartRecord())
			return;
		recType_ = EV_RECORD;
		evClass_ = newDvr_.GetDataClass();
		break;
	case DELETE_PROG:
		newDvr_.SetChannelObject(SetLong(des + 1));
		newDvr_.SetRecordedTime(SetLong(des + 5));
		newDvr_.SetNetwork(SetLong(des + 9));
		newDvr_.SetStream(SetLong(des + 13));
		if (0 == newDvr_.GetRecordedTime())
			return;
		recType_ = EV_DELETE_PROG;
		evClass_ = newDvr_.GetDataClass();
		break;
	default:
		break;
	}
}

