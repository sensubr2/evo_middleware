#include "dvrCompactor.h"
#include "utils.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("dvrCompactor.cpp");
/****************************************************
*
****************************************************/
DVRCompactor::DVRCompactor(EventProcessor *e, DvrAdapter* dvr_ad): Compactor(e){}
/******************************************************
*
******************************************************/
void DVRCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DVRCompactor::WriteData");

	switch(recType_)
	{
	case EV_RECORD:
		AMS_DEBUG_TRACE(("VIASATPVR DVRCompactor: Write EV_RECORD\n"));
		b	<< newDvr_.GetChannelObgect()
			<< newDvr_.GetStream()
			<< newDvr_.GetNetwork()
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
	switch((des[0] & 0xff)){
	case RECORD:
		newDvr_.SetChannelObject(SetLong(des + 1));
		newDvr_.SetStartRecord(SetLong(des + 5));
		newDvr_.SetEndRecord(timeStamp_);
		newDvr_.SetReviewBufferFlag(des[9]);
		newDvr_.SetNetwork(SetLong(des + 13));
		newDvr_.SetStream(SetLong(des + 17));
		if (0 == newDvr_.GetStartRecord())
			return;
		recType_ = EV_RECORD;
		evClass_ = newDvr_.GetDataClass();
		break;
	default:
		break;
	}
}

