#include <outRecords.h>
#include <framework/inc/utils.h>
#include <live/inc/liveCompactor.h>
#include "amsDebug.h"
extern "C"{
#include <TDMB/ams.h>
}


/************************************************
*
************************************************/
void LiveCompactor::WriteData(OutBufferBe &b)
{
	b.SetIdx(4);
	switch(recType_){
	case EV_CHANNEL:
		{
				b  << (char*)newLive_.GetSid() << newLive_.GetSCIds();
    copyData();
			break;
		}
		case EV_PRG_OFF:
			{
				b  << (char*)newLive_.GetSid() << newLive_.GetSCIds();
				ResetData();
				break;
			}
	default:
		break;
	}
}

/******************************************************
*
******************************************************/
RecordType LiveCompactor::compare()
{
	//Compare if the last Tune event is identical
	if ((newLive_.GetSCIds()==currLive_.GetSCIds()) &&
		(strncmp((const char*)newLive_.GetSid(),(const char*)currLive_.GetSid(),4)==0)) {
		//Same as before
		SetRecordType(NO_CHANGE);
		return NO_CHANGE;
	}
	else { 
	//New tunning
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_CHANNEL);
		return EV_CHANNEL;
	}
}

/******************************************************
*
******************************************************/
void LiveCompactor::Store(const char *des)
{
	SetEventClass(0);
	SetRecordType(NO_CHANGE);

	switch((des[0] & 0xff)){
	case PROGRAM_OPEN: 
		newLive_.SetSCIds(((AMSDesc_TDMBProgramOpen_*)des)->SCIdS);
		newLive_.SetSid(((AMSDesc_TDMBProgramOpen_*)des)->Sid);
		break;
		case PROGRAM_OFF: 
			//TDMB: should report every program off
			SetEventClass(newLive_.GetDataClass());
			SetRecordType(EV_PRG_OFF);
			newLive_.SetSCIds(((AMSDesc_TDMBProgramOpen_*)des)->SCIdS);
			newLive_.SetSid(((AMSDesc_TDMBProgramOpen_*)des)->Sid);
			break;
	case LIVE_OFF:
			ResetData();
		break;
	case STANDBY_IN:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBY_IN);
			ResetData();
		break;
	case STANDBY_OUT:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBY_OUT);
			ResetData();
		break;
	case SURFING:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_SURF);
			ResetData();
		break;
	case LIVE_TIMERTICK:
		SetRecordType(compare());
		break;
	default:
		break;
	}
}

/******************************************************
*
******************************************************/
void LiveCompactor::ResetData()
{
	currLive_.SetSCIds('0');
	currLive_.SetSid('0');
}




