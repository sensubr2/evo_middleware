#include <signal/inc/signalCompactor.h>
#include <framework/inc/utils.h>

#include "amsDebug.h"

/******************************************************
*
******************************************************/
void SignalCompactor::WriteData(OutBufferBe &b)
{
	switch(recType_){
	case EV_SIGNAL_LOSS:
		b << tunerData_[currTuner_].GetTunerId() 
		  << tunerData_[currTuner_].GetNetworkId()
		  << tunerData_[currTuner_].GetTransponderId()
		  << tunerData_[currTuner_].GetServiceId();
		break;
	default:
		break;
	}
}

/************************************************
*
************************************************/
void SignalCompactor::Store(const char *des)
{
	SetEventClass(0);
	SetRecordType(NO_CHANGE);

	switch((des[0] & 0xff)){
		case SIGNAL_LOSS:
			currTuner_ = SetLong(des + 1 );
			tunerData_[currTuner_].SetTunerId(currTuner_);
			tunerData_[currTuner_].SetNetworkId(SetShort(des + 5));
			tunerData_[currTuner_].SetTransponderId(des[7]);
			tunerData_[currTuner_].SetServiceId(SetLong(des + 8));
			break;
		case SIGNAL_TIMERTICK:
			currTuner_ = SetLong(des + 1 );
			SetRecordType(EV_SIGNAL_LOSS);
			SetEventClass(tunerData_[currTuner_].GetDataClass());
			break;
		default:
			break;
	}
}



