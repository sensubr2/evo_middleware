#include <signal/inc/signalCompactor.h>
#include <framework/inc/outBuffer.h>
#include <framework/inc/utils.h>

#include "amsDebug.h"

/******************************************************
*
******************************************************/
void SignalCompactor::WriteData(OutBufferBe &b)
{
	b.SetIdx(6);
	switch(recType_){
	case EV_SIGNAL_LOSS:
		b << tunerData_[currTuner_].GetTransportStreamId()
		  << tunerData_[currTuner_].GetNetworkId()
		  << tunerData_[currTuner_].GetServiceId()
		  << tunerData_[currTuner_].GetComponentTag()
		  << tunerData_[currTuner_].GetSrcAddressType()
		  << (char*)tunerData_[currTuner_].GetSrcAddress()
		  << tunerData_[currTuner_].GetDestAddressType()
		  << (char*)tunerData_[currTuner_].GetDestAddress();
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
			currTuner_ = 0;
			tunerData_[currTuner_].SetTransportStreamId(SetShort(des + 2));
			tunerData_[currTuner_].SetNetworkId(SetShort(des + 4));
			tunerData_[currTuner_].SetServiceId(SetShort(des + 6));
			tunerData_[currTuner_].SetComponentTag(des[8]);
			tunerData_[currTuner_].SetSrcAddressType(des[9]);
			tunerData_[currTuner_].SetSrcAddress(((char*)des + 10));
			tunerData_[currTuner_].SetDestAddressType(des[16]);
			tunerData_[currTuner_].SetDestAddress((char*)des + 17);
			break;
		case SIGNAL_TIMERTICK:
			currTuner_ = 0;
			SetRecordType(EV_SIGNAL_LOSS);
			SetEventClass(tunerData_[currTuner_].GetDataClass());
			break;
		default:
			break;
	}
}



