#include <stdafx.h>
#include <Live/LiveCompactor.h>
#include <Mobile/UnitTest/LiveCompactorTest.h>
#include "amsQueue.h"



static const char EvProgramOpen[] = {PROGRAM_OPEN,24,0x00,0x02,0x00,0x4,0x00,0x05,0x07,0x0A,'6','5','4','3','2','1',0x0A,'1','2','3','4','5','6'};
static const char EvProgramOff[] = {PROGRAM_OPEN,24,0x00,0x02,0x00,0x4,0x00,0x05,0x07,0x0A,'6','5','4','3','2','1',0x0A,'1','2','3','4','5','6'};
static const char EvSurfing[]     = {SURFING};
static const char EvStandbyIn[]   = {STANDBY_IN};
static const char EvStandbyOut[] = {STANDBY_OUT};
static const char EvTimerTick[]   = {LIVE_TIMERTICK};



BMOCK_TEST(LiveCompactoreFixture,testProgramOpen) {
	pComp->Store(EvProgramOpen);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetTransportStreamId(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetNetworkId(),4);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetServiceId(),5);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetComponentTag(),7);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSrcAddressType(),10);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetDestAddressType(),10);

	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransportStreamId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetComponentTag(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetSrcAddressType(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetDestAddressType(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}


BMOCK_TEST(LiveCompactoreFixture,testStandbyIn) {
	pComp->Store(EvStandbyIn);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetTransportStreamId(),0);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STANDBY_IN);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testStandbyOut) {
	pComp->Store(EvStandbyOut);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransportStreamId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STANDBY_OUT);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testSurfing) {
	pComp->Store(EvSurfing);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransportStreamId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SURF);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTick) {
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}


BMOCK_TEST(LiveCompactoreFixture,testProgramWithTimer) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetTransportStreamId(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetNetworkId(),4);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetServiceId(),5);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetComponentTag(),7);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSrcAddressType(),10);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetDestAddressType(),10);

	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransportStreamId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetComponentTag(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetSrcAddressType(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetDestAddressType(),0);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelfull) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvTimerTick); 
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

