#include <stdafx.h>
#include <Signal/signalCompactor.h>
#include <Framework/amsEvents.h>
#include <Signal/Dogan/SignalTest/TestSignalCompactor.h>
#include <Framework/outBuffer.h>

static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};
static const char EvSignalLoss0[] = {SIGNAL_LOSS,0x00,0x0,0x0,0x00,0x00,0x11,0x12,0x00,0x00,0x00,0x13};
static const char EvSignalLoss1[] = {SIGNAL_LOSS,0x00,0x0,0x0,0x01,0x00,0x22,0x33,0x00,0x00,0x00,0x44};
static const char EvSignalTimer0[] = {SIGNAL_TIMERTICK,0x00,0x00,0x00,0x00};
static const char EvSignalTimer1[] = {SIGNAL_TIMERTICK,0x00,0x00,0x00,0x01};


BMOCK_TEST(SignalCompactoreFixture,StoreSignal0) {
	pComp->Store(EvSignalLoss0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetTransponderId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetNetworkId(),0x11);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetTransponderId(),0x12);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetServiceId(),0x13);
    
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(SignalCompactoreFixture,StoreSignal1) {
	pComp->Store(EvSignalLoss1);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetNetworkId(),0x22);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetTransponderId(),0x33);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetServiceId(),0x44);

	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetTransponderId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(SignalCompactoreFixture,StoretimerTick0) {
	pComp->Store(EvSignalTimer0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetTransponderId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetTransponderId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SIGNAL_LOSS);
	BOOST_CHECK_EQUAL(pComp->GetCurrTuner(),0);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),128);
}

BMOCK_TEST(SignalCompactoreFixture,StoretimerTick1) {
	pComp->Store(EvSignalTimer1);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetTransponderId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(1)->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetTransponderId(),0);
	BOOST_CHECK_EQUAL(pComp->GetTunerDataById(0)->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SIGNAL_LOSS);
	BOOST_CHECK_EQUAL(pComp->GetCurrTuner(),1);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),128);
}

BMOCK_TEST(SignalCompactoreFixture,writeSignal0)
{
	static unsigned char ob[] = {0x00,0x00,0x00,0x00,0x00,0x11,0x12,0x00,0x00,0x00,0x13};
	pComp->Store(EvSignalLoss0);
	pComp->Store(EvSignalTimer0);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 11);
	BOOST_CHECK_EQUAL(pComp->GetCurrTuner(),0);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SIGNAL_LOSS);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ob, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),128);
}

BMOCK_TEST(SignalCompactoreFixture,writeSignal1)
{
	static unsigned char ob[] = {0x00,0x00,0x00,0x01,0x00,0x22,0x33,0x00,0x00,0x00,0x44};
	pComp->Store(EvSignalLoss1);
	pComp->Store(EvSignalTimer1);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 11);
	BOOST_CHECK_EQUAL(pComp->GetCurrTuner(),1);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SIGNAL_LOSS);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ob, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),128);
}