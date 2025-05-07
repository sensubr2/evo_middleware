#include <stdafx.h>
#include  "liveCompactor.h"
#include "liveCompactorTest.h"




static const char EvProgramOpen[] = {PROGRAM_OPEN,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x02,0x11,0x22,0x33,0x44};
static const char EvSurfing[]     = {SURFING};
static const char EvLiveOff[]     = {LIVE_OFF};
static const char EvStandbyIn[]   = {STANDBY_IN};
static const char EvStandbyOut[] = {STANDBY_OUT};
static const char EvVideoOpen[] = {STREAM_OPEN,'V',0x00,0xA};
static const char EvAudioOpen[] = {STREAM_OPEN,'A',0x00,0xB};
static const char EvDataOpen[] = {STREAM_OPEN,'D',0x00,0xC};
static const char EvVideoClose[] = {STREAM_CLOSE,'V',0x00,0xA};
static const char EvAudioClose[] = {STREAM_CLOSE,'A',0x00,0xB};
static const char EvDataClose[] = {STREAM_CLOSE,'D',0x00,0xC};
static const char EvTimerTick[]   = {LIVE_TIMERTICK};



BMOCK_TEST(LiveCompactoreFixture,testProgramOpen) {
	pComp->Store(EvProgramOpen);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetNetworkId(),3);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetTransponderId(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetServiceId(),0x11223344);

	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),3);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponderId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0x11223344);
    
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);

}

BMOCK_TEST(LiveCompactoreFixture,testStandbyIn) {
	pComp->Store(EvStandbyIn);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),3);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponderId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STANDBYIN);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testStandbyOut) {
	pComp->Store(EvStandbyOut);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),3);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponderId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0x11223344);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STANDBYOUT);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testLiveOff) {
	pComp->Store(EvLiveOff);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),3);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponderId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(LiveCompactoreFixture,testSurfing) {
	pComp->Store(EvSurfing);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetworkId(),3);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponderId(),2);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetServiceId(),0);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_SURF);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testVideoOpen) {
	pComp->Store(EvVideoOpen);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetVideo(),0xA);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetAudio(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetData(),1);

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

BMOCK_TEST(LiveCompactoreFixture,testTimerTick) {
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannel) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STREAM_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelStreams1) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvVideoOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STREAM_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelStreams2) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvAudioOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STREAM_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelStreams3) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvDataOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_STREAM_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelAudi0) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvVideoOpen);
	pComp->Store(EvDataOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_AUDIO);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelVideo) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvAudioOpen);
	pComp->Store(EvDataOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_VIDEO);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}

BMOCK_TEST(LiveCompactoreFixture,testTimerTickChannelData) {
	pComp->Store(EvProgramOpen);
	pComp->Store(EvVideoOpen);
	pComp->Store(EvAudioOpen);
	pComp->Store(EvTimerTick);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_DATA);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1);
}