#include <stdafx.h>
#include <Signal/SignalCompactor.h>
#include <Mobile/UnitTest/SignalCompactorTest.h>
#include "amsQueue.h"


static const char EvSignalLoss[] =  {SIGNAL_LOSS, 24,0x00,0x02,0x00,0x4,0x00,0x05,0x07,0x0A,'6','5','4','3','2','1',0x0A,'1','2','3','4','5','6'};
static const char EvTimerTick[]   = {SIGNAL_TIMERTICK};


BMOCK_TEST(SignalCompactoreFixture,testSignalLoss) {
	pComp->Store(EvSignalLoss);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetTransportStreamId(),2);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetNetworkId(),4);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetServiceId(),5);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetComponentTag(),7);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetSrcAddressType(),10);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetDestAddressType(),10);
	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)pComp->GetTunerDataById(0)->GetSrcAddress(),(unsigned char*)"654321",6),0);
	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)pComp->GetTunerDataById(0)->GetDestAddress(),(unsigned char*)"123456",6),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}



BMOCK_TEST(SignalCompactoreFixture,testSignalTimerTick) {
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SIGNAL_LOSS);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),128);
}



BMOCK_TEST(SignalCompactoreFixture,testSignalLossWithTimer) {
	pComp->Store(EvSignalLoss);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetTransportStreamId(),2);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetNetworkId(),4);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetServiceId(),5);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetComponentTag(),7);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetSrcAddressType(),10);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetDestAddressType(),10);
	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)pComp->GetTunerDataById(0)->GetSrcAddress(),(unsigned char*)"654321",6),0);
	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)pComp->GetTunerDataById(0)->GetDestAddress(),(unsigned char*)"123456",6),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SIGNAL_LOSS);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),128);
}
