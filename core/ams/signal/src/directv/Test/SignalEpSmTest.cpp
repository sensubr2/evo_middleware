#include <stdafx.h>
#include <signal/inc/SignalCompactor.h>
#include <signal/inc/SignalEP.h>
#include <signal/inc/SignalState.h>
#include <signalEventProcessorTest.h>
#include <TestSignalCompactor.h>
#include <config/inc/Config.h>


static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};
static const char EvAPGBootScan[] = {APG_BOOTSCAN};
static const char EvAPGBootEnd[]     = {APG_BOOTEND};
static const char EvSignalLoss0[] = {SIGNAL_LOSS,0x00,0x0,0x0,0x00,0x00,0x00,0x00,0x02,0x13};
static const char EvSignalLoss1[] = {SIGNAL_LOSS,0x00,0x0,0x0,0x01,0x00,0x00,0x00,0x01,0x44};
static const char EvSignalLoss2[] = {SIGNAL_LOSS,0x00,0x0,0x0,0x05,0x00,0x00,0x00,0x02,0x13};
static const char EvSignalLock0[] = {SIGNAL_LOCK,0x00,0x0,0x0,0x00,0x00,0x00,0x00,0x02,0x13};
static const char EvSignalLock1[] = {SIGNAL_LOCK,0x00,0x0,0x0,0x01,0x00,0x00,0x00,0x01,0x44};
static const char EvSignalLock2[] = {SIGNAL_LOCK,0x00,0x0,0x0,0x05,0x00,0x00,0x00,0x01,0x44};
static const char EvSignalTimer0[] = {SIGNAL_TIMERTICK,0x00,0x00,0x00,0x00};
static const char EvSignalTimer1[] = {SIGNAL_TIMERTICK,0x00,0x00,0x00,0x01};
static const char EvSignalTimer2[] = {SIGNAL_TIMERTICK,0x00,0x00,0x00,0x05};
static const char NonExistEvent[] = {NO_AMS_EVENT};
static const short minDuration = 5;
static const long curTime = 1000;


BMOCK_TEST(SignalEventProcessorFixture,testsendAPGBootEnd)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(SignalEventProcessorFixture,testsendAPGBootScan)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTSCAN\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootScan);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootscanState::GetInstance(),pEventProc->GetCurrentState());
}

BMOCK_TEST(SignalEventProcessorFixture,testSignalLossBootScanState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTSCAN\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootScan);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootscanState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_LOSS\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalLoss0);
	BMOCK_VERIFY;
}

BMOCK_TEST(SignalEventProcessorFixture,testSignalLockBootScanState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTSCAN\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootScan);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootscanState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_LOCK\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalLock1);
	BMOCK_VERIFY;
}

BMOCK_TEST(SignalEventProcessorFixture,testTimerTickBootScanState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTSCAN\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootScan);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootscanState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_TIMERTICK\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalTimer0);
	BMOCK_VERIFY;
}


BMOCK_TEST(SignalEventProcessorFixture,testSignalLoss0BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_LOSS\n"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(mCfgInstance->GetSignalLossMinDuration(), SIGNAL_TIMERTICK , 0 ));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalLoss0);
	BMOCK_VERIFY;
}

BMOCK_TEST(SignalEventProcessorFixture,testSignalLoss1BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_LOSS\n"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(mCfgInstance->GetSignalLossMinDuration(), SIGNAL_TIMERTICK , 1 ));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalLoss1);
	BMOCK_VERIFY;
}

BMOCK_TEST(SignalEventProcessorFixture,testSignalLoss2BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_LOSS\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalLoss2);
	BMOCK_VERIFY;
}

BMOCK_TEST(SignalEventProcessorFixture,testSignalLock0BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_LOCK\n"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(SIGNAL_TIMERTICK, 0 ));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalLock0);
	BMOCK_VERIFY;
}

BMOCK_TEST(SignalEventProcessorFixture,testSignalLock1BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_LOCK\n"));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(SIGNAL_TIMERTICK, 1 ));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalLock1);
	BMOCK_VERIFY;
}

BMOCK_TEST(SignalEventProcessorFixture,testSignalLock2BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_LOCK\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalLock2);
	BMOCK_VERIFY;
}


BMOCK_TEST(SignalEventProcessorFixture,testTimerTick0BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_TIMERTICK\n"));
	BMOCK_EXPECT_RETURN(curTime, AmsTimer::GetCurrTime());
	BMOCK_EXPECT(pComp->Send(EvSignalTimer0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalTimer0);
	BMOCK_VERIFY;
}


BMOCK_TEST(SignalEventProcessorFixture,testTimerTick1BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_TIMERTICK\n"));
	BMOCK_EXPECT_RETURN(curTime, AmsTimer::GetCurrTime());
	BMOCK_EXPECT(pComp->Send(EvSignalTimer1));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalTimer1);
	BMOCK_VERIFY;
}

BMOCK_TEST(SignalEventProcessorFixture,testTimerTick2BootEndState)
{
	BMOCK_EXPECT(pEventProc->GetCurrentState()->PrintName("APG_BOOTEND\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvAPGBootEnd);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ApgBootendState::GetInstance(),pEventProc->GetCurrentState());
	BMOCK_EXPECT(pEventProc->state_->PrintName("SIGNAL_TIMERTICK\n"));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(EvSignalTimer2);
	BMOCK_VERIFY;
}


BMOCK_TEST(SignalEventProcessorFixture,testNonExistEvent)
{
	
	pEventProc->ProcessEvent(NonExistEvent);
	
}


