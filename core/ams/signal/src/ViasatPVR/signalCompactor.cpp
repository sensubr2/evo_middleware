#include <signal/inc/signalCompactor.h>
#include <framework/inc/utils.h>

#include "amsDebug.h"



AMS_DEBUG_DEFINE_FILE_INFO("signalCompactor.cpp");
/************************************************************************/
/*                                                                      */
/************************************************************************/
void SignalCompactor::WriteData(OutBufferBe &b)
{
    AMS_DEBUG_DEFINE_FUNC_INFO("SignalCompactor::WriteData");

    switch(recType_){
        case EV_SIGNAL_LOSS:
            b << tunerData_[currTuner_].GetTunerId() 
            << tunerData_[currTuner_].GetNetworkId()
            << tunerData_[currTuner_].GetTransponderId()
            << tunerData_[currTuner_].GetServiceId();
            AMS_DEBUG_TRACE(("AMS Write tuner id = %d\n",currTuner_)); 
            AMS_DEBUG_TRACE(("AMS Write : Signal loss network %02x transponder %02x service %02x\n", tunerData_[currTuner_].GetNetworkId(),tunerData_[currTuner_].GetTransponderId(), tunerData_[currTuner_].GetServiceId()));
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
    AMS_DEBUG_DEFINE_FUNC_INFO("SignalCompactor::Store");

    SetEventClass(0);
    SetRecordType(NO_CHANGE);

    switch((des[0] & 0xff)){
        case SIGNAL_LOSS:
            currTuner_ = SetLong(des + 1 );
            tunerData_[currTuner_].SetTunerId(currTuner_);
            tunerData_[currTuner_].SetNetworkId(SetLong(des + 5));
            tunerData_[currTuner_].SetTransponderId(SetLong(des + 9));
            tunerData_[currTuner_].SetServiceId(SetLong(des + 13));
            AMS_DEBUG_TRACE(("AMS Store SIGNAL_LOSS tuner id = %d",currTuner_));
            AMS_DEBUG_TRACE(("AMS Store : Signal loss network %02x transponder %02x service %02x\n", SetLong(des + 5),SetLong(des + 9), SetLong(des + 13)));
            break;
        case SIGNAL_TIMERTICK:
            currTuner_ = SetLong(des + 1 );
            AMS_DEBUG_TRACE(("AMS Store SIGNAL_TIMERTICK tuner id = %d",currTuner_));
            SetRecordType(EV_SIGNAL_LOSS);
            SetEventClass(0X2000);
            break;
        default:
            break;
    }
}
