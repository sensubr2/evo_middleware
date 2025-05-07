#include <stdafx.h>
#define __wtypes_h__
#include "liveEP.h"
#include "liveCompactor.h"
#include "Config.h"
#include "Scheduler.h"
#include "amsEvents.h"
#include "liveEventProcessorTest.h"



unsigned short minDuration = 5;
char EvProgramOpen[1]  = {PROGRAM_OPEN};
char EvProgramOff[1]   = {PROGRAM_OFF};
char EvTimerTick[1]    = {LIVE_TIMERTICK};
char EvStreamOpen[1]   = {STREAM_OPEN};
char EvStreamClose[1]  = {STREAM_CLOSE};
char EvStandbyIn[1]    = {STANDBY_IN};
char EvStandbyOut[1]   = {STANDBY_OUT};
char EvLiveOff[1]      = {LIVE_OFF};
char EvVideoStatus[1]  = {VIDEO_STATUS};
char EvGarbage[1] = {NO_AMS_EVENT};

BMOCK_TEST(LiveEventProcessorFixture,testInitState) {
	BOOST_CHECK_EQUAL(InitState::GetInstance(),pEventProc->GetCurrentState());
}

/* Live off test */

BMOCK_TEST(LiveEventProcessorFixture,testLiveOff) {
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("LiveOff"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK,0));
	//BMOCK_EXPECT(pComp->Store(EvLiveOff));
	BMOCK_REPLAY;
	pComp->Store(EvLiveOff);
	pEventProc->ProcessEvent(EvLiveOff);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(LiveOffState::GetInstance(),pEventProc->GetCurrentState());
}

/* Program Off test */
BMOCK_TEST(LiveEventProcessorFixture,testProgramOff) {
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOff"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK,0));
	BMOCK_EXPECT(pComp->Send(EvProgramOff));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvProgramOff);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(InitState::GetInstance(),pEventProc->GetCurrentState());
}

/* Standby in\out tests */

BMOCK_TEST(LiveEventProcessorFixture,testStandbyIn_init) {
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("Standby"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvStandbyIn);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(InitState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testStandbyIn) {
	pEventProc->SetCurrentState(LiveState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("Standby"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK,0));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Send(EvStandbyIn));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvStandbyIn);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(StandbyState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testLiveOffStateStandbyIn) {
	pEventProc->SetCurrentState(LiveOffState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("Standby"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Send(EvStandbyIn));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvStandbyIn);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(StandbyState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testLiveOffStateStandbyOut) {
	pEventProc->SetCurrentState(LiveOffState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("Standby"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvStandbyOut);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(LiveOffState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testStandbyOut) {
	pEventProc->SetCurrentState(LiveState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("Standby"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvStandbyOut);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(LiveState::GetInstance(),pEventProc->GetCurrentState());
}

/* stream tests */
BMOCK_TEST(LiveEventProcessorFixture,testStreanOpen_init) {
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("StreamOpen"));
	BMOCK_REPLAY;
	pComp->Store(EvStreamOpen);
	pEventProc->ProcessEvent(EvStreamOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(InitState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testStreanClose_init) {
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("StreamClose"));
	BMOCK_REPLAY;
	pComp->Store(EvStreamClose);
	pEventProc->ProcessEvent(EvStreamClose);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(InitState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testStreamOpen) {
	pEventProc->SetCurrentState(LiveState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("StreamOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	BMOCK_REPLAY;
	pComp->Store(EvStreamOpen);
	pEventProc->ProcessEvent(EvStreamOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(LiveState::GetInstance(),pEventProc->GetCurrentState());
}

/* Program Open */

BMOCK_TEST(LiveEventProcessorFixture,testProgramOpen) {
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	pEventProc->ProcessEvent(EvProgramOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedSurfState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testProgramOpen_surf) {
	char newDes[] = {SURFING,0};

    pEventProc->SetCurrentState(SuspectedSurfState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOpen"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	//BMOCK_EXPECT(pComp->Store(EvProgramOpen));
	BMOCK_EXPECT(pComp->Send(newDes));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvProgramOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SurfState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testProgramOpen_IdleState) {
	pEventProc->SetCurrentState(IdleState::GetInstance());	
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	pEventProc->ProcessEvent(EvProgramOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedSurfState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testProgramOpen_InitState) {
	pEventProc->SetCurrentState(InitState::GetInstance());	
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	pEventProc->ProcessEvent(EvProgramOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedSurfState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testProgramOpen_LiveOffState) {
	pEventProc->SetCurrentState(LiveOffState::GetInstance());	
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetMinDuration(),LIVE_TIMERTICK,0));
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	pEventProc->ProcessEvent(EvProgramOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedSurfState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testProgramOpen_StandbyState) {
	pEventProc->SetCurrentState(StandbyState::GetInstance());	
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("ProgramOpen"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	pEventProc->ProcessEvent(EvProgramOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(StandbyState::GetInstance(),pEventProc->GetCurrentState());
}

/* timer tick test */
BMOCK_TEST(LiveEventProcessorFixture,testTimerTick) {
	pEventProc->SetCurrentState(SuspectedSurfState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("Timer"));
	BMOCK_EXPECT(pComp->Send(EvTimerTick));
	BMOCK_REPLAY;
    pEventProc->ProcessEvent(EvTimerTick);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(LiveState::GetInstance(),pEventProc->GetCurrentState());
}



BMOCK_TEST(LiveEventProcessorFixture,testVideoStatus) {
	pEventProc->SetCurrentState(LiveState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("VideoStatus"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Send(EvVideoStatus));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvVideoStatus);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(LiveState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testVideoStatus_Surf) {
	pEventProc->SetCurrentState(SurfState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("VideoStatus"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Send(EvVideoStatus));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvVideoStatus);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SurfState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testVideoStatus_SuspectedSurf) {
	pEventProc->SetCurrentState(SuspectedSurfState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("VideoStatus"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Send(EvVideoStatus));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvVideoStatus);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedSurfState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(LiveEventProcessorFixture,testLiveEPGarbage) {
	pEventProc->ProcessEvent(EvGarbage);
}