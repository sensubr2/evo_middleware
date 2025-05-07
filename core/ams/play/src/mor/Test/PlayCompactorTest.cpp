#include <stdafx.h>
#include <play/inc/playCompactor.h>
#include <framework/inc/amsEvents.h>
#include <generic_core/Mor_Test/Test/TestPlayCompactor.h>
#include <framework/inc/outBuffer.h>


static const char EvPlayStart[]	=	{PLAY_START,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x7B,0x00,0x00,0x03,0xE8,0x01,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x04};
static const char EvPlayOff[]	=	{PLAY_OFF,0x00,0x00,0x00,0x00};
static const char Evoffset[]	=	{OFFSET,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x7B,0x00,0x00,0x07,0xD0,0x01,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x04};
static const char EvSpeed3[]	=	{SPEED,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x7B,0x00,0x00,0x07,0xD0,0x01,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x04};
static const char EvGarbage[]	=	{NO_AMS_EVENT,0x00};
static unsigned char buffer[]	=	{0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};

BMOCK_TEST(PlayCompactoreFixture,testPlayStart) {
	pComp->Store(EvPlayStart);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStream(),4);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetNetwork(),3);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetRecordedTime(),123);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSpeed(),1000);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
}

BMOCK_TEST(PlayCompactoreFixture,SpeedChange) {
	pComp->Store(EvSpeed3);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSpeed(),2000);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
}

BMOCK_TEST(PlayCompactoreFixture,offsetChange) {
	pComp->Store(Evoffset);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
}

BMOCK_TEST(PlayCompactoreFixture,PlayOff) {
	pComp->Store(EvPlayOff);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),1);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(PlayCompactoreFixture,StoreGarbage) {
	pComp->Store(EvGarbage);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(PlayCompactoreFixture,writePlayBack){
	static unsigned char ld[] = {0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x04,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x7B,0x00,0x00,0x03,0xE8,0x01};
	pComp->Store(EvPlayStart);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 21); 
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(PlayCompactoreFixture,writeEndPlayBackFile){
	static unsigned char ld[] = {0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x04,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x7B,0x01};
	pComp->Store(EvPlayStart);
	pComp->SetRecordType(EV_END_PLAYBACK_FILE);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 17);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(PlayCompactoreFixture,writeGarbage){
	pComp->SetRecordType(EV_VIDEO);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 0);
}

BMOCK_TEST(PlayCompactoreFixture,ResetTest){
	pComp->ResetData();
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),0);
}
