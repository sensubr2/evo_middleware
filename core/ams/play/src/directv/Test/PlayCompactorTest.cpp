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
static const char EvSpeed4[]      = {SPEED,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x4,0x01};
static const char EvSpeed2[]      = {SPEED,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01};
static const char EvTimerTick[]   = {PLAY_TIMERTICK,0x00,0x00,0x00,0x00};
static const char EvSusTimerTick[]   = {PLAY_SUSPECTED_TIMERTICK,0x00,0x00,0x00,0x00};
static const char EvGarbage[] = {NO_AMS_EVENT,0x00};
static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};


BMOCK_TEST(PlayCompactoreFixture,testPlayStart) {
	pComp->Store(EvPlayStart);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);

}

BMOCK_TEST(PlayCompactoreFixture,testPlayStartwithTimeBuff) {
	static unsigned char ld[] = {0x02,0x00,0x00,0x00,0x11};
	pComp->compBuff_->ResetBuff();
	pComp->Store(EvPlayStart);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
	BOOST_CHECK_EQUAL(pComp->compBuff_->GetLen(),5);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->compBuff_->GetBuff(),ld, 5), 0); 
}


BMOCK_TEST(PlayCompactoreFixture,testPlayStartwithCompBuff) {
	static unsigned char ld[] = {0x02,0x00,0x00,0x00,0x11,EV_PLAYBACK,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01};
	pComp->compBuff_->ResetBuff();
	pComp->Store(EvPlayStart);
	pComp->Store(EvSusTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
	BOOST_CHECK_EQUAL(pComp->IsCompBuffReady(),false);
	BOOST_CHECK_EQUAL(pComp->compBuff_->GetLen(),21);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->compBuff_->GetBuff(),ld, 21), 0); 
}

BMOCK_TEST(PlayCompactoreFixture,testPlayStartwithCompBuff2) {
	static unsigned char ld[] = {0x02,0x00,0x00,0x00,0x11,EV_PLAYBACK,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01,EV_PLAYBACK,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x03,0x01};
	pComp->compBuff_->ResetBuff();
	pComp->Store(EvPlayStart);
	pComp->Store(EvSusTimerTick);
	pComp->Store(EvSpeed3);
	pComp->Store(EvSusTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
	BOOST_CHECK_EQUAL(pComp->IsCompBuffReady(),false);
	BOOST_CHECK_EQUAL(pComp->compBuff_->GetLen(),37);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->compBuff_->GetBuff(),ld, 37), 0); 
}

BMOCK_TEST(PlayCompactoreFixture,testSpeedChangeAfterTimeBuff) {
	static unsigned char ld[] = {0x02,0x00,0x00,0x00,0x11,EV_PLAYBACK,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01,EV_PLAYBACK,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x03,0x01};
	pComp->compBuff_->ResetBuff();
	pComp->Store(EvPlayStart);
	pComp->Store(EvTimerTick);
	pComp->compBuff_->ResetBuff();
	pComp->Store(EvSpeed4);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetSpeed(),4);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
	BOOST_CHECK_EQUAL(pComp->compBuff_->GetLen(),0);
}

BMOCK_TEST(PlayCompactoreFixture,testPlayStartwithCompBuff3) {
	static unsigned char ld[] = {0x02,0x00,0x00,0x00,0x11,EV_PLAYBACK,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01};
	pComp->compBuff_->ResetBuff();
	pComp->Store(EvPlayStart);
	pComp->Store(EvSusTimerTick);
	pComp->Store(EvSpeed3);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
	BOOST_CHECK_EQUAL(pComp->IsCompBuffReady(),true);
	BOOST_CHECK_EQUAL(pComp->compBuff_->GetLen(),21);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->compBuff_->GetBuff(),ld, 21), 0); 
}

BMOCK_TEST(PlayCompactoreFixture,testPlayStartwithWriteCompBuff) {
	static unsigned char ld[] = {0x02,0x00,0x00,0x00,0x11,EV_PLAYBACK,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x22,0x00,0x00,0x00,0x2,0x01};
	pComp->compBuff_->ResetBuff();
	pComp->Store(EvPlayStart);
	pComp->Store(EvSusTimerTick);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_PLAYBACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
	BOOST_CHECK_EQUAL(pComp->IsCompBuffReady(),true);
	BOOST_CHECK_EQUAL(pComp->compBuff_->GetLen(),21);
	BOOST_CHECK_EQUAL(compareBuffer(pComp->compBuff_->GetBuff(),ld, 21), 0); 
}

BMOCK_TEST(PlayCompactoreFixture,SpeedChange) {
	pComp->Store(EvSpeed3);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObjectId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),1);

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

BMOCK_TEST(PlayCompactoreFixture,TimeTick) {
	pComp->Store(EvPlayStart);
	pComp->Store(EvTimerTick);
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

BMOCK_TEST(PlayCompactoreFixture,PlayEof) {
	pComp->Store(EvPlayEof);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),2);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_END_PLAYBACK_FILE);
}

BMOCK_TEST(PlayCompactoreFixture,StoreGarbage) {
	pComp->Store(EvGarbage);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}


BMOCK_TEST(PlayCompactoreFixture,writePlayBack){
	static unsigned char ld[] = {0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x011,0x00,0x00,0x03,0xE8,0x01};
	pComp->SetRecordType(EV_PLAYBACK);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 13);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(PlayCompactoreFixture,writeEndPlayBackFile){
	static unsigned char ld[] = {0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x011,0x01};
	pComp->SetRecordType(EV_END_PLAYBACK_FILE);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 9);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(PlayCompactoreFixture,writeGarbage){
	pComp->SetRecordType(EV_VIDEO);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
}


BMOCK_TEST(PlayCompactoreFixture,ResetTest){
	pComp->ResetData();
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetChannelObjectId(),0);
}