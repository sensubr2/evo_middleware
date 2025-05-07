#include <stdafx.h>
#define __wtypes_h__
#include <config/inc/Config.h>
#include <ssfmngr/inc/ssfMngrEP.h>
#include <ssfmngr/inc/ssfAdapter.h>
#include "SsfMngrEPTest.h"
#include <amsportinglayer/inc/Timer.h>
#include <ssfmngr/inc/VerifierAdapter.h>
#include <framework/inc/scheduler.h>
#include <framework/inc/utils.h>
#include <ssfmngr/inc/headersCompactor.h>


BMOCK_TEST(SsfMngrEPFixture,testProcEventFSUpdate) {
	char buf[] = {FS_UPDATE};
	AmsTimer tmr_;
	long curTime = 1180000000;
	unsigned long ConWin_ = 1180000010;
	//BMOCK_EXPECT_RETURN(0,SsfMngr::GetInstance()->UpdateConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(RESTART_TIMER ,0));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(CALLBACK_TIMER ,0));
//	BMOCK_EXPECT_RETURN(curTime,tmr_.GetCurrTime());
//	BMOCK_EXPECT_RETURN(ConWin_,SsfMngr::GetInstance()->GetConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(5,RESTART_TIMER ,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrEPFixture,testProcEventCallbackTmr) {
	char buf[] = {CALLBACK_TIMER};
	AmsTimer tmr_;
	long curTime = 1180000000;
	unsigned long ConWin_ = 1180000010;
	BMOCK_EXPECT(SsfMngr::GetInstance()->CallbackTimerArrived(buf));
	BMOCK_EXPECT_RETURN(0,SsfMngr::GetInstance()->UpdateConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(RESTART_TIMER ,0));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(CALLBACK_TIMER ,0));
	BMOCK_EXPECT_RETURN(curTime,tmr_.GetCurrTime());
	BMOCK_EXPECT_RETURN(ConWin_,SsfMngr::GetInstance()->GetConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(TIMER_VALUE, RESTART_TIMER ,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
}


BMOCK_TEST(SsfMngrEPFixture,testProcEventRestartTmr) {
	char buf[] = {RESTART_TIMER};
	AmsTimer tmr_;
	long curTime = 1180000000;
	unsigned long ConWin_ = 1180000050;
	BMOCK_EXPECT_RETURN(0,SsfMngr::GetInstance()->UpdateConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(RESTART_TIMER ,0));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(CALLBACK_TIMER ,0));
	BMOCK_EXPECT_RETURN(curTime,tmr_.GetCurrTime());
	BMOCK_EXPECT_RETURN(ConWin_,SsfMngr::GetInstance()->GetConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(ConWin_-curTime-1,CALLBACK_TIMER ,0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
}



BMOCK_TEST(SsfMngrEPFixture,testProcEventImmCallBK) {
	char buf[] = {IMMEDIATE_CALLBACK};
	BMOCK_EXPECT(SsfMngr::GetInstance()->ImmediateCallback());
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrEPFixture,testProcEventInitSystem) {
	char buf[] = {INIT_SYSTEM};
	BMOCK_EXPECT(SsfMngr::GetInstance()->SystemInit());
	BMOCK_EXPECT_RETURN(100,SsfMngr::GetInstance()->UpdateConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(RESTART_TIMER ,0));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(CALLBACK_TIMER ,0));
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(10, RESTART_TIMER, 0));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
}


BMOCK_TEST(SsfMngrEPFixture,testProcEventGadbage) {
	char buf[] = {LAST_EVENT};
	pEventProc->ProcessEvent(buf);
}

BMOCK_TEST(SsfMngrEPFixture,testProcessNotificationAddPanel) {
	AmsTimer tmr_;
	long curTime = 1180000000;
	unsigned long ConWin_ = 1180000010;
	BMOCK_EXPECT_RETURN(0,SsfMngr::GetInstance()->UpdateConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(RESTART_TIMER ,0));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(CALLBACK_TIMER ,0));
	BMOCK_EXPECT_RETURN(curTime,tmr_.GetCurrTime());
	BMOCK_EXPECT_RETURN(ConWin_,SsfMngr::GetInstance()->GetConnectionWin());
	BMOCK_EXPECT(Scheduler::GetInstance()->StartTimer(ConWin_-curTime-1,CALLBACK_TIMER ,0));
	BMOCK_EXPECT_RETURN(0,SsfMngr::GetInstance()->Open());
	BMOCK_REPLAY;
	pEventProc->ProcessNotification(ADD_PANEL);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrEPFixture,testProcessNotificationRemovePanel) {
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(RESTART_TIMER ,0));
	BMOCK_EXPECT(Scheduler::GetInstance()->StopTimer(CALLBACK_TIMER ,0));
	BMOCK_EXPECT(SsfMngr::GetInstance()->InitFiles());
	BMOCK_REPLAY;
	pEventProc->ProcessNotification(REMOVE_PANEL);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrEPFixture,testProcessNotificationChangePanel) {
	BMOCK_EXPECT(SsfMngr::GetInstance()->InitFiles());
	BMOCK_REPLAY;
	pEventProc->ProcessNotification(CHANGE_PANEL);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrEPFixture,testProcessNotificationChangeEvClass) {
	BMOCK_EXPECT(SsfMngr::GetInstance()->Close(true,SSF_CLOSE));
	BMOCK_REPLAY;
	pEventProc->ProcessNotification(CHANGE_EVENT_CLASS);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrEPFixture,testProcessNotificationOpenFile) {
	pEventProc->ProcessNotification(OPEN_FILE);
}

//Cannot check this function because SetDefaultCompactor needs a compactor
//BMOCK_TEST(SsfMngrEPFixture,testProcessNotificationCloseFile) {
//	HeaderCompactor hdr(pEventProc);
//	BMOCK_REPLAY;
//	pEventProc->SetDefualtCompactor(&hdr);
//	pEventProc->ProcessNotification(CLOSE_FILE);
//	BMOCK_VERIFY;
//}

BMOCK_TEST(SsfMngrEPFixture,testProcessNotificationGarbage) {
	pEventProc->ProcessNotification(NO_NOTIFICATION);
}