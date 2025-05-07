#include <stdafx.h>
#include <play/inc/playCompactor.h>
#include <framework/inc/amsEvents.h>
#include <TestPlayCompactor.h>
#include <framework/inc/outBuffer.h>


static const char EvPlayStart[]   = {PLAY_START,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01};
static const char EvPlayOff[]   =   {PLAY_OFF,0x00,0x00,0x00,0x00};
static const char EvPlayEof[]   =   {PLAY_EOF};
static const char Evoffset[]      = {OFFSET,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x33,0x00,0x00,0x00,0x2,0x01};
static const char EvSpeed3[]      = {SPEED,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x3,0x01};
static const char EvSpeed2[]      = {SPEED,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01};
static const char EvTimerTick[]   = {PLAY_TIMERTICK,0x00,0x00,0x00,0x00};
static const char EvPDLPlayStart[] = {PLAY_START_PDL,0x03,0xaa,0xbb,0xcc,0x00,0x00,0x00,0x20,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x05,0x00,0x00,0x00,0x06};
static const char EvPDLEndOfFile[] = {PLAY_EOF_PDL,0x04,0xaa,0xbb,0xcc,0xaa,0x00,0x00,0x00,0x20,0x00,0x00,0x00,0x05,0x00,0x00,0x00,0x06};

static const char EvGarbage[] = {NO_AMS_EVENT,0x00};
static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};


/* ==========  PDL Tests =============================*/

BMOCK_TEST(PlayCompactoreFixture,testPDLPlayStart) {
	static unsigned char ld[] = {0xaa,0xbb, 0xcc};
	pComp->Store(EvPDLPlayStart);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAssetIdLen(),3);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetProgId(),5);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetCatalogId(),6);
	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)(pComp->GetNewData()->GetAssetId()),ld, 3), 0); 
	
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK_PDL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),4096);
}

BMOCK_TEST(PlayCompactoreFixture,testPDLEndOfFile) {
	static unsigned char ld[] = {0xaa,0xbb,0xcc,0xaa};
	pComp->Store(EvPDLEndOfFile);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAssetIdLen(),4);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetProgId(),5);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetCatalogId(),6);
	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)(pComp->GetNewData()->GetAssetId()),ld, 4), 0); 
	
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_END_PLAYBACK_PDL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),4096);
}

BMOCK_TEST(PlayCompactoreFixture,writePDLPlayBack){
	unsigned char buf[] = {0x00,0x00,0x00,0x05,0x00,0x00,0x000,0x06,0x00,0x00,0x00,0x02,0x00,0x00,0x03,0xE8};
	pComp->SetRecordType(EV_PLAYBACK_PDL);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,buf, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 16);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(PlayCompactoreFixture,writePDLEndOfFile){
	unsigned char buf[] = {0x00,0x00,0x00,0x05,0x00,0x00,0x00,0x06};
	pComp->SetRecordType(EV_END_PLAYBACK_PDL);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,buf, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 8);
	BOOST_CHECK_EQUAL(compareData(), 0);
}
/* ==========   End of PDL Tests =============================*/

BMOCK_TEST(PlayCompactoreFixture,testPlayStart) {
	pComp->Store(EvPlayStart);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelKey(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelKey(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);

}

BMOCK_TEST(PlayCompactoreFixture,SpeedChange) {
	pComp->Store(EvSpeed3);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelKey(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelKey(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);

}

BMOCK_TEST(PlayCompactoreFixture,offsetChange) {
	pComp->Store(Evoffset);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelKey(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelKey(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);

}

//BMOCK_TEST(PlayCompactoreFixture,TimeTick) {
//	pComp->Store(EvPlayStart);
//	pComp->Store(EvTimerTick);
//	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelKey(),2);
//	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelKey(),1);
//
//	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
//	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
//
//}

BMOCK_TEST(PlayCompactoreFixture,PlayOff) {
	pComp->Store(EvPlayOff);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelKey(),1);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelKey(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

//BMOCK_TEST(PlayCompactoreFixture,PlayEof) {
//	pComp->Store(EvPlayEof);
//	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
//	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_END_PLAYBACK_FILE);
//}

BMOCK_TEST(PlayCompactoreFixture,StoreGarbage) {
	pComp->Store(EvGarbage);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}


BMOCK_TEST(PlayCompactoreFixture,writePlayBack){
	static unsigned char ld[] = {0x00,0x01,0x00,0x00,0x00,0x011,0x00,0x00,0x03,0xE8,0x01,0x00,0x00,0x00,0x01};
	pComp->SetRecordType(EV_PLAYBACK);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 15);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(PlayCompactoreFixture,writeEndPlayBackFile){
	static unsigned char ld[] = {0x00,0x01,0x00,0x00,0x00,0x011,0x01,0x00,0x00,0x00,0x01};
	pComp->SetRecordType(EV_END_PLAYBACK_FILE);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 11);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(PlayCompactoreFixture,writeGarbage){
	pComp->SetRecordType(EV_VIDEO);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
}


BMOCK_TEST(PlayCompactoreFixture,ResetTest){
	pComp->ResetData();
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelKey(),0);
}