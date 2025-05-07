#include <stdafx.h>
#include  <Live/liveCompactor.h>
#include <SkyNZ/SkyNzUnitTest/liveCompactorTest.h>
#include "amsQueue.h"



static const char EvProgramOpen[] = {PROGRAM_OPEN,0x00,0x00,0x00,0x9,0x00,0x00,0x00,0x3};
static const char EvSurfing[]     = {SURFING};
static const char EvLiveOff[]     = {LIVE_OFF};
static const char EvStandbyIn[]   = {STANDBY_IN};
static const char EvStandbyOut[] = {STANDBY_OUT};
static const char EvVideoOpen[] = {STREAM_OPEN,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x0A};
static const char EvAudioOpen[] = {STREAM_OPEN,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0xB};
static const char EvDataOpen[] = {STREAM_OPEN,0x00,0x00,0x00,0x04,0x00,0x00,0x00,0xC};
static const char EvVideoClose[] = {STREAM_CLOSE,0x00,0x00,0x00,0x01};
static const char EvAudioClose[] = {STREAM_CLOSE,0x00,0x00,0x00,0x02};
static const char EvDataClose[] = {STREAM_CLOSE,0x00,0x00,0x00,0x04};
static const char EvTimerTick[]   = {LIVE_TIMERTICK};
static const char EvGarbage[] = {NO_AMS_EVENT,0x00};




BMOCK_TEST(LiveCompactoreFixture,testProgramOpen) {
	BMOCK_EXPECT_RETURN((unsigned short)3,AmsQueue::GetInstance()->GetNetworkId());
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetNetwork(),3);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetTransponder(),0x9);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetService(),0x3);

	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetwork(),3);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponder(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetService(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testVideoOpen)
{
	pComp->Store(EvVideoOpen);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideo(),0xA);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAudio(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetData(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideoFlag(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testAudioOpen) {
	pComp->Store(EvAudioOpen);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideo(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAudio(),0xB);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetData(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testDataOpen) {
	pComp->Store(EvDataOpen);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideo(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAudio(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetData(),0xC);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testVideoClose) {
	pComp->Store(EvVideoClose);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideo(),INVALID_TRACK);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAudio(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetData(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideoFlag(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testAudioClose) {
	pComp->Store(EvAudioClose);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideo(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAudio(),INVALID_TRACK);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetData(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testDataClose) {
	pComp->Store(EvDataClose);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideo(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAudio(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetData(),INVALID_TRACK);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testStandbyIn) {
	pComp->Store(EvStandbyIn);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetwork(),3);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponder(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetService(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STANDBY_IN);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testStandbyOut) {
	pComp->Store(EvStandbyOut);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetwork(),3);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponder(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetService(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STANDBY_OUT);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testSurfing) {
	pComp->Store(EvSurfing);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetwork(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponder(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetService(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SURF);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testLiveOff) {
	pComp->Store(EvLiveOff);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetwork(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponder(),0);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetService(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTick) {
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannel) {
	BMOCK_EXPECT_RETURN((unsigned short)3,AmsQueue::GetInstance()->GetNetworkId());
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	BMOCK_VERIFY;
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_XPONDER_SVR);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelfull) {
	BMOCK_EXPECT_RETURN((unsigned short)4,AmsQueue::GetInstance()->GetNetworkId());
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	BMOCK_VERIFY;
	pComp->Store(EvTimerTick); 
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_FULL_LIVE_DVB);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}


BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelStream) {
	BMOCK_EXPECT_RETURN((unsigned short)3,AmsQueue::GetInstance()->GetNetworkId());
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	BMOCK_VERIFY;
	pComp->Store(EvVideoOpen);
	pComp->Store(EvTimerTick); 
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_FULL_LIVE_DVB);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}


BMOCK_TEST(LiveCompactoreFixture,testTimerTickVideo) {
	pComp->Store(EvVideoOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_VIDEO_TRACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickAudio) {
	pComp->Store(EvAudioOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_AUDIO_TRACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickData) {
	pComp->Store(EvDataOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_DATA_TRACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickDataClose) {
	pComp->Store(EvDataClose);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_DATA_TRACK);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickstreams) {
	pComp->Store(EvDataClose);
	pComp->Store(EvAudioOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_TRACK_TAG);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testLiveNZStoreGarbage) {
	pComp->Store(EvGarbage);
}