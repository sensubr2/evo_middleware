#include <stdafx.h>
#include "liveCompactor.h"
#include "liveEP.h"
#include "liveState.h"
#include "liveEventProcessorTest.h"
#include "liveCompactorTest.h"
#include "Config.h"


static unsigned char buffer[15];
static const char EvProgramOpen[] = {PROGRAM_OPEN,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x44};
static const char EvSurfing[]     = {SURFING};
static const char EvLiveOff[]     = {LIVE_OFF,0x00,0x03,0x02,0x11,0x22,0x33,0x44};
static const char EvStandbyIn[]   = {STANDBY_IN,0x00,0x03,0x02,0x11,0x22,0x33,0x44};
static const char EvStandbyOut[] = {STANDBY_OUT,0x00,0x03,0x02,0x11,0x22,0x33,0x44};
static const char EvVideoOpen[] = {STREAM_OPEN,'V',0x00,0xA};
static const char EvAudioOpen[] = {STREAM_OPEN,'A',0x00,0xB};
static const char EvDataOpen[] = {STREAM_OPEN,'D',0x00,0xC};
static const char EvVideoClose[] = {STREAM_CLOSE,'V',0x00,0xA};
static const char EvAudioClose[] = {STREAM_CLOSE,'A',0x00,0xB};
static const char EvDataClose[] = {STREAM_CLOSE,'D',0x00,0xC};
static const char EvTimerTick[]   = {LIVE_TIMERTICK};
 
static const unsigned short minDuration = 5;

BMOCK_TEST(LiveEventProcessorFixture,testsendProgramOpen)
{
	Config::GetInstance()->SetPanelId(5);
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	//BMOCK_EXPECT_RETURN(minDuration,Config::GetInstance()->GetMinDuration());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvProgramOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedSurfState::GetInstance(),pEventProc->GetCurrentState());
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
}

BMOCK_TEST(LiveEventProcessorFixture,writeProgram)
{
	static unsigned char ld[] = {0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x44,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
	OutBufferBe b(buffer);
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvProgramOpen);
	pComp->Store(EvProgramOpen);
	BMOCK_VERIFY;
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("Timer"));
	BMOCK_EXPECT(pComp->Send(EvTimerTick));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvTimerTick);
	pComp->Store(EvTimerTick);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(LiveState::GetInstance(),pEventProc->GetCurrentState());
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_CHANNEL);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
}

BMOCK_TEST(LiveEventProcessorFixture,writeVideo)
{
	static unsigned char ld[] = {0x00,0x00,0x00,0x0A};
	OutBufferBe b(buffer);
	pEventProc->SetCurrentState(LiveState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("StreamOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvVideoOpen);
	pComp->Store(EvVideoOpen);
	BMOCK_VERIFY;
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("Timer"));
	BMOCK_EXPECT(pComp->Send(EvTimerTick));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvTimerTick);
	pComp->Store(EvTimerTick);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(LiveState::GetInstance(),pEventProc->GetCurrentState());
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_VIDEO);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
}
