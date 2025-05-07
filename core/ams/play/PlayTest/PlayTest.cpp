#include <stdafx.h>
#define __wtypes_h__
#include <play/inc/PlayEP.h>
#include <play/inc/PlayCompactor.h>
#include <config/inc/Config.h>
#include <framework/inc/Scheduler.h>
#include <framework/inc/amsEvents.h>
#include <play/PlayTest/PlayEventProcessorTest.h>



unsigned short PlayMinDuration = 5;
unsigned short SpeedMinDuration = 5;
char EvPlayOpen[1]  = {PLAY_OPEN};
char evPlayStart[1] = {PLAY_START};
char evEof[1] = {PLAY_EOF};
char evPlayOff[1] = {PLAY_OFF};
char evTimerTick[1] = {PLAY_TIMERTICK};
char evPlayOffset[1] = {OFFSET};
char evPlaySpeed[1] = {SPEED};
int garbage = NO_AMS_EVENT;
char evGarbage[1] = {NO_AMS_EVENT};

BMOCK_TEST(PlayEventProcessorFixture,testPlayInitState) {
	BOOST_CHECK_EQUAL(InitPlayState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,PlayOpen) {
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlayOpen"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetPlayMinDuration(),PLAY_TIMERTICK,0));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvPlayOpen);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedPlayState::GetInstance(),pEventProc->GetCurrentState());
}


//BMOCK_TEST(PlayEventProcessorFixture,PlayStart) {
//	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlayStart"));
//	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetPlayMinDuration(),PLAY_TIMERTICK,0));
//	BMOCK_EXPECT(pComp->SetTimeStamp());
//	BMOCK_EXPECT(pComp->Store(evPlayStart));
//	BMOCK_REPLAY;
//	pEventProc->ProcessEvent(evPlayStart);
//	BMOCK_VERIFY;
//	BOOST_CHECK_EQUAL(SuspectedPlayState::GetInstance(),pEventProc->GetCurrentState());
//}

BMOCK_TEST(PlayEventProcessorFixture,PlayEOF) {
	pEventProc->SetCurrentState(PlaybackState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlayEof"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Send(evEof));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evEof);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(PlaybackState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,PlayOff) {
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlayOff"));
	BMOCK_EXPECT(pComp->Store(evPlayOff));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(PLAY_SUSPECTED_TIMERTICK,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evPlayOff);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(InitPlayState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,SuspectedPlayTimerTick) {
	pEventProc->SetCurrentState(SuspectedPlayState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("TimerTick"));
	//BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(PLAY_SUSPECTED_TIMERTICK,0));
	BMOCK_EXPECT(pComp->Send(evTimerTick));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evTimerTick);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(PlaybackState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,SuspectedPlayOffset) {
	pEventProc->SetCurrentState(SuspectedPlayState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlayOffset"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evPlayOffset);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedPlayState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,SuspectedPlaySpeed) {
	pEventProc->SetCurrentState(SuspectedPlayState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlaySpeed"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Store(evPlaySpeed));
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetSpeedMinDuration(),PLAY_SUSPECTED_TIMERTICK,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evPlaySpeed);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SuspectedPlayState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,PlayOffset) {
	pEventProc->SetCurrentState(PlaybackState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlayOffset"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evPlayOffset);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(OffsetState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,PlaySpeed) {
	pEventProc->SetCurrentState(PlaybackState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlaySpeed"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetSpeedMinDuration(),PLAY_TIMERTICK,0));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Store(evPlaySpeed));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evPlaySpeed);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SpeedWaitingState::GetInstance(),pEventProc->GetCurrentState());
}


BMOCK_TEST(PlayEventProcessorFixture,SpdWaitingPlayOffset) {
	pEventProc->SetCurrentState(SpeedWaitingState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlayOffset"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evPlayOffset);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(OffsetState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,SpdWaitingPlaySpeed) {
	pEventProc->SetCurrentState(SpeedWaitingState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlaySpeed"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(Config::GetInstance()->GetSpeedMinDuration(),PLAY_TIMERTICK,0));
	BMOCK_EXPECT(pComp->Store(evPlaySpeed));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evPlaySpeed);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(SpeedWaitingState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,SpdWaitingTimerTick) {
	pEventProc->SetCurrentState(SpeedWaitingState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("TimerTick"));
	BMOCK_EXPECT(pComp->Send(evTimerTick));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evTimerTick);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(PlaybackState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,OffsetStatePlaySpeed) {
	pEventProc->SetCurrentState(OffsetState::GetInstance());
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("PlaySpeed"));
	BMOCK_EXPECT(pComp->SetTimeStamp());
	BMOCK_EXPECT(pComp->Send(evPlaySpeed));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(evPlaySpeed);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(PlaybackState::GetInstance(),pEventProc->GetCurrentState());
}

/*BMOCK_TEST(PlayEventProcessorFixture,BasePlayOffset) {
	pEventProc->ProcessEvent(evPlayOffset);
	
	//Cannot get instance of PlayStateBase
	//BOOST_CHECK_EQUAL(PlayStateBase::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(PlayEventProcessorFixture,BasePlaySpeed) {
	pEventProc->ProcessEvent(evPlaySpeed);
	//Cannot get instance of PlayStateBase
	//BOOST_CHECK_EQUAL(PlayStateBase::GetInstance(),pEventProc->GetCurrentState());
}


BMOCK_TEST(PlayEventProcessorFixture,GarbageEvent) {
	pEventProc->ProcessEvent(evGarbage);
}*/

BMOCK_TEST(PlayEventProcessorFixture,ProcessNotificationCloseFile) {
	BMOCK_EXPECT(pComp->ResetData());
	BMOCK_REPLAY;
	pEventProc->ProcessNotification(CLOSE_FILE);
	BMOCK_VERIFY;
}

BMOCK_TEST(PlayEventProcessorFixture,ProcessNotificationDefault) {
	pEventProc->ProcessNotification(garbage);
}