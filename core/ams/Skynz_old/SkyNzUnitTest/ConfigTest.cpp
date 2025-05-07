#include <stdafx.h>
#define __wtypes_h__
#include <config/inc/Config.h>
#include <config/inc/configEP.h>
#include <framework/inc/eventProcessor.h>
#include <amsportinglayer/inc/Timer.h>
#include <framework/inc/scheduler.h>
#include <framework/inc/utils.h>
#include <skynz/inc/amsQueue.h>
#include "ConfigTest.h"

BMOCK_TEST(ConfigEPFixture,testProcessNZInitFailed) {
	char Buf[] = {INIT_CONFIGURATION,1,2,3,4,0x81,4};
	int len = 1;

	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->RegisterNativeClient((int)CLIENT_ID, Config::npCallback, IVGSSF, 0x0100,0x8102));
	// 33024 = 0x8100 in short (PANEL_ID_NP)
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , (unsigned short)33024, &len, bmock::out_raw_mem((char*)NULL,0)));
	// 33025 = 0x8101 in short (MIN_DURATION_NP)
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , (unsigned short)33025, &len, bmock::out_raw_mem((char*)NULL,0)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),0);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),65535);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),DEFAULT_LIVE_DURATION);
}

BMOCK_TEST(ConfigEPFixture,testProcessNZNewClass) {
	char Buf[] = {NP_PARAM,0x81,4,1,2,3,4};
	char nBuf[1] = {3};
	int len = 1;

	// 33028 = 0x8104 in short (EVENT_CLASS_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33028, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),3);
}

BMOCK_TEST(ConfigEPFixture,testProcessNZSameClass) {
	char Buf[] = {NP_PARAM,0x81,4,1,2,3,4};
	char nBuf[1] = {3};
	int len = 1;

	// 33028 = 0x8104 in short (EVENT_CLASS_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33028, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),3);
}

BMOCK_TEST(ConfigEPFixture,testProcessNZMinDuration) {
	char Buf[] = {NP_PARAM,0x81,1,1,2,3,4};
	char nBuf[1] = {9};
	int len = 1;

	// 33025 = 0x8101 in short (MIN_DURATION_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33025, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),9);
}

BMOCK_TEST(ConfigEPFixture,testProcessNZMinDurationSmall) {
	char Buf[] = {NP_PARAM,0x81,1,1,2,3,4};
	char nBuf[1] = {5};
	int len = 1;

	// 33025 = 0x8101 in short (MIN_DURATION_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33025, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),5);
}

BMOCK_TEST(ConfigEPFixture,testProcessNZAddPanel) {
	char Buf[] = {NP_PARAM,0x81,0,1,2,3,4};
	char nBuf[1] = {9};
	int len = 1;

	// 33024 = 0x8100 in short (PANEL_ID_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33024, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),9);
}

BMOCK_TEST(ConfigEPFixture,testProcessNZChangePanel) {
	char Buf[] = {NP_PARAM,0x81,0,1,2,3,4};
	char nBuf[1] = {2};
	int len = 1;

	// 33024 = 0x8100 in short (PANEL_ID_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33024, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),2);
}

BMOCK_TEST(ConfigEPFixture,testProcessNZSamePanel) {
	char Buf[] = {NP_PARAM,0x81,0,1,2,3,4};
	char nBuf[1] = {2};
	int len = 1;

	// 33024 = 0x8100 in short (PANEL_ID_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33024, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),2);
}


BMOCK_TEST(ConfigEPFixture,testProcessNZRemovePanel) {
	char Buf[] = {NP_PARAM,0x81,0,1,2,3,4};
	char nBuf[1] = {0};
	int len = 1;

	// 33024 = 0x8100 in short (PANEL_ID_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33024, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),0);
}


BMOCK_TEST(ConfigEPFixture,testProcessNZMGarbage) {
	char Buf[] = {NP_PARAM,0x81,5,1,2,3,4};
	char nBuf[1] = {9};
	int len = 1;

	// 33029 = 0x8105 in short (END_SSP_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem((int)CLIENT_ID, (unsigned char)IVGSSF , (unsigned short)33029, &len, bmock::out_raw_mem(nBuf,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
}

BMOCK_TEST(ConfigEPFixture,testProcessNZInit) {
	char Buf[] = {INIT_CONFIGURATION,1,2,3,4,0x81,1};
	char nBuf[1] = {3};
	char nBuf2[1] = {6};
	int len = 1;

	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->RegisterNativeClient((int)CLIENT_ID, Config::npCallback, IVGSSF, 0x0100,0x8102));
	// 33024 = 0x8100 in short (PANEL_ID_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , (unsigned short)33024, &len, bmock::out_raw_mem(nBuf,1)));
	// 33025 = 0x8101 in short (MIN_DURATION_NP)
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , (unsigned short)33025, &len, bmock::out_raw_mem(nBuf2,1)));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(Buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),3);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),6);
}


BMOCK_TEST(ConfigEPFixture,testConfigCallbackGarbage) {
	NP_ITEM_ACTION npAct;
	npAct.action = (long)INIT_CONFIGURATION;
	npAct.name = 1;
	npAct.usage_group = 0;
	npAct.length = (long)sizeof(long);

	Config::GetInstance()->npCallback(0,&npAct);
}

BMOCK_TEST(ConfigEPFixture,testNZConfigCallbackNP) {
	char payload[] = {NP_PARAM,0x81,0,0,0,0,INIT_CONFIGURATION,0,0,0,0,4};

	NP_ITEM_ACTION npAct;
	npAct.action = (long)INIT_CONFIGURATION;
	npAct.name = PANEL_ID_NP; //0x8100
	npAct.usage_group = 0;
	npAct.length = (long)sizeof(long);

	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload((unsigned char*)payload, sizeof(payload)));
	BMOCK_REPLAY;
	Config::GetInstance()->npCallback(0,&npAct);
	BMOCK_VERIFY;
}

BMOCK_TEST(ConfigEPFixture,testNZConfigCallbackMinDur) {
	char payload[] = {NP_PARAM,0x81,1,0,0,0,INIT_CONFIGURATION,0,0,0,0,4};

	NP_ITEM_ACTION npAct;
	npAct.action = (long)INIT_CONFIGURATION;
	npAct.name = MIN_DURATION_NP; //0x8101
	npAct.usage_group = 0;
	npAct.length = (long)sizeof(long);

	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload((unsigned char*)payload, sizeof(payload)));
	BMOCK_REPLAY;
	Config::GetInstance()->npCallback(0,&npAct);
	BMOCK_VERIFY;
}

BMOCK_TEST(ConfigEPFixture,testNZConfigCallbackFWSchame) {
	char payload[] = {FS_UPDATE,1,0,0,0,0,INIT_CONFIGURATION,0,0,0,0,4};

	NP_ITEM_ACTION npAct;
	npAct.action = (long)INIT_CONFIGURATION;
	npAct.name = AMS_FORWARD_SCHEMA;
	npAct.usage_group = 0;
	npAct.length = (long)sizeof(long);

	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload((unsigned char*)payload, sizeof(payload)));
	BMOCK_REPLAY;
	Config::GetInstance()->npCallback(0,&npAct);
	BMOCK_VERIFY;
}

BMOCK_TEST(ConfigEPFixture,testSetPanelID) {
	Config::GetInstance()->SetPanelId(5);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),5);
}

BMOCK_TEST(ConfigEPFixture,testSetEventClass) {
	Config::GetInstance()->SetEventClass(7);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),7);
}

BMOCK_TEST(ConfigEPFixture,testNoSendEmptyFile) {
	BOOST_CHECK_EQUAL(Config::GetInstance()->SendEmptyFile(),1);
}

BMOCK_TEST(ConfigEPFixture,testNZGetPlayMinDur) {
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPlayMinDuration(),DEFAULT_PLAY_DURATION);
}

BMOCK_TEST(ConfigEPFixture,testNZGetSpeedMinDur) {
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetSpeedMinDuration(),DEFAULT_SPEED_DURATION);
}