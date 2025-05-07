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
		  << tunerData_[currTuner_].GetChannelObgect()
		  << tunerData_[currTuner_].GetTransponderId();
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
			tunerData_[currTuner_].SetTunerId((unsigned long)currTuner_);
			tunerData_[currTuner_].SetChannelObject((unsigned long)SetLong(des + 5));
			tunerData_[currTuner_].SetTransponderId((unsigned char)des[9]);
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



