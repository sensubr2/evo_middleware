#include <stdafx.h>
#include <play/inc/playCompactor.h>
#include <framework/inc/amsEvents.h>
#include <generic_core/Mor_Test/Test/TestPlayCompactor.h>
#include <framework/inc/outBuffer.h>


static const char EvPlayStart[]   = {PLAY_START,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x03,0xE8,0x01,0x00,0x00,0x00,0x08,0x00,0x00,0x00,0x09};
static const char EvPlayOff[]   =   {PLAY_OFF,0x00,0x00,0x00,0x00};
static const char EvPlayEof[]   =   {PLAY_EOF};
static const char Evoffset[]      = {OFFSET,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x03,0xE8,0x01,0x00,0x00,0x00,0x08,0x00,0x00,0x00,0x09};
static const char EvSpeed3[]      = {SPEED,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x07,0xD0,0x01,0x00,0x00,0x00,0x08,0x00,0x00,0x00,0x09};
static const char EvSpeed2[]      = {SPEED,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01};
static const char EvTimerTick[]   = {PLAY_TIMERTICK,0x00,0x00,0x00,0x00};
static const char EvPDLPlayStart[] = {PLAY_START_PDL,0x03,0xaa,0xbb,0xcc,0x00,0x00,0x00,0x20,0x00,0x00,0x00,0x02};
static const char EvPDLEndOfFile[] = {PLAY_EOF_PDL,0x04,0xaa,0xbb,0xcc,0xaa,0x00,0x00,0x00,0x20};

static const char EvGarbage[] = {NO_AMS_EVENT,0x00};
static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};


/* ==========  EVOLUTION PDL Tests =============================*/

BMOCK_TEST(PlayCompactoreFixture,testPDLPlayStart) {
	static unsigned char ld[] = {0xaa,0xbb,0xcc};
	pComp->Store(EvPDLPlayStart);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAssetIdLen(),3);
	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)(pComp->GetNewData()->GetAssetId()),ld, 3), 0); 
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetOffset(),32);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSpeed(),2);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK_PDL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),4096);
}

BMOCK_TEST(PlayCompactoreFixture,testPDLEndOfFile) {
	static unsigned char ld[] = {0xaa,0xbb,0xcc,0xaa};
	pComp->Store(EvPDLEndOfFile);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAssetIdLen(),4);
	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)(pComp->GetNewData()->GetAssetId()),ld, 4), 0); 
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetOffset(),32);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_END_PLAYBACK_PDL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),4096);
}

BMOCK_TEST(PlayCompactoreFixture,writePDLPlayBack){
	unsigned char buf[] = {0x03,0xaa,0xbb,0xcc,0x00,0x00,0x00,0x20,0x00,0x00,0x00,0x02};
	pComp->Store(EvPDLPlayStart);
	//pComp->SetRecordType(EV_PLAYBACK_PDL);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,buf, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 12);
	BOOST_CHECK_EQUAL(compareData(), 0);

}

BMOCK_TEST(PlayCompactoreFixture,writePDLEndOfFile){
	unsigned char buf[] = {0x04,0xaa,0xbb,0xcc,0xaa,0x00,0x00,0x00,0x20};
	pComp->Store(EvPDLEndOfFile);
	//pComp->SetRecordType(EV_END_PLAYBACK_PDL);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,buf, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 9);
	BOOST_CHECK_EQUAL(compareData(), 0);
}
/* ==========   End of PDL Tests =============================*/

BMOCK_TEST(PlayCompactoreFixture,testPlayStart) {
	pComp->Store(EvPlayStart);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStream(),9);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetNetwork(),8);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetRecordedTime(),34);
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

	static unsigned char ld[] = {0x00,0x08,0x09,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x03,0xE8,0x01};
								
	pComp->Store(EvPlayStart);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0);
	BOOST_CHECK_EQUAL(b.GetBufLength(),16);
	BOOST_CHECK_EQUAL(compareData(),0);
}
/* No PLAY_EOF event in EVOLUTION
BMOCK_TEST(PlayCompactoreFixture,writeEndPlayBackFile){
	static unsigned char ld[] = {0x00,0x08,0x09,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x03,0xE8,0x01};
	pComp->Store(EvPlayStart);
	pComp->SetRecordType(EV_END_PLAYBACK_FILE);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 17); 
	BOOST_CHECK_EQUAL(compareData(), 0);
}
*/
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
