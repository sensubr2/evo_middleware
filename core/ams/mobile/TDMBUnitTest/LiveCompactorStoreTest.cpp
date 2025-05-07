#include <stdafx.h>
#include <Live/LiveCompactor.h>
#include <Mobile/TDMBUnitTest/LiveCompactorTest.h>
#include "amsQueue.h"


static const char EvProgramOpen[] = {AMSDescTag_TDMBProg_open, 0x04,0x03,0x2,0x01, 0x02};
static const char EvProgramOpen2[] = {AMSDescTag_TDMBProg_open, 0x04,0x02,0x2,0x01, 0x02};
static const char EvProgramOpen3[] = {AMSDescTag_TDMBProg_open, 0x04,0x02,0x2,0x01, 0x01};
static const char EvProgramOff[]  = {AMSDescTag_TDMBProg_off,  0x04,0x03,0x2,0x01, 0x02};
static const char EvSurfing[]     = {SURFING};
static const char EvStandbyIn[]   = {STANDBY_IN};
static const char EvStandbyOut[]  = {STANDBY_OUT};
static const char EvTimerTick[]   = {LIVE_TIMERTICK};
static const char EvLiveOff[]	  = {LIVE_OFF};
unsigned char buf[] = {0x04,0x03,0x02,0x01};
unsigned char bufEmpty[] = {0x00,0x00,0x00,0x00};
static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00};
OutBufferBe b(buffer);


BMOCK_TEST(LiveCompactoreFixture,testProgramOpen) {
	pComp->Store(EvProgramOpen);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSCIds(),0x02);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->GetNewData()->GetSid(),buf, 4), 0); 

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}


BMOCK_TEST(LiveCompactoreFixture,testStandbyIn) {
	pComp->Store(EvStandbyIn);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetSCIds(),'0');
	BOOST_CHECK_EQUAL(compareBuffer(pComp->GetCurrData()->GetSid(),bufEmpty, 4), 0); 

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STANDBY_IN);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testStandbyOut) {
	pComp->Store(EvStandbyOut);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetSCIds(),'0');
	BOOST_CHECK_EQUAL(compareBuffer(pComp->GetCurrData()->GetSid(),bufEmpty, 4), 0); 

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STANDBY_OUT);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testSurfing) {
	pComp->Store(EvSurfing);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetSCIds(),'0');
	BOOST_CHECK_EQUAL(compareBuffer(pComp->GetCurrData()->GetSid(),bufEmpty, 4), 0); 

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SURF);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testLiveOff) {
	pComp->Store(EvLiveOff);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetSCIds(),'0');
	BOOST_CHECK_EQUAL(compareBuffer(pComp->GetCurrData()->GetSid(),bufEmpty, 4), 0); 

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testPrgOffSuspectedSurf) {
	pComp->Store(EvProgramOff);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSCIds(),0x02);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->GetNewData()->GetSid(),buf, 4), 0); 

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PRG_OFF);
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
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSCIds(),0x02);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->GetNewData()->GetSid(),buf, 4), 0); 

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testProgramCompare) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvTimerTick); 
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSCIds(),0x02);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->GetNewData()->GetSid(),buf, 4), 0); 
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);

	//Check write function
	static unsigned char ld[] = {0x04,0x03,0x02,0x01,0x02};
	pComp->WriteData(b);

	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 5);
	BOOST_CHECK_EQUAL(compareData(), 0);

	//Program On arrived
	pComp->Store(EvProgramOpen);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);

	//Timer arrived, compare with the old program On (should be identical)
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);

	//Program On (same scids only) arrived
	pComp->Store(EvProgramOpen2);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);

	//Timer arrived, compare with the old program On
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);

	//Program On (same sid only) arrived
	pComp->Store(EvProgramOpen3);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);

	//Timer arrived, compare with the old program On
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);

}

BMOCK_TEST(LiveCompactoreFixture,StoreGarbage){
	char garbage[] = {0x97};
	pComp->Store(garbage);
}

BMOCK_TEST(LiveCompactoreFixture,writeGarbage){
	pComp->SetRecordType(EV_EOF); //Live Compactor does't support EOF --> Garbage
	pComp->WriteData(b);
}

