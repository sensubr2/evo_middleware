#include <stdafx.h>
#define __wtypes_h__
#include <config/inc/Config.h>
#include <config/inc/configEP.h>
#include <framework/inc/eventProcessor.h>
#include <amsportinglayer/inc/Timer.h>
#include <framework/inc/scheduler.h>
#include <framework/inc/utils.h>
#include <directv/inc/amsQueue.h>
#include "ConfigTest.h"


BMOCK_TEST(ConfigEPFixture,testProcessNPparamFailed) {
	char buf[] = {NP_PARAM,0x81,0x01};
	char npBuf[] = {1,1,1,35,1,33,1,6,0,0};
	int len = 10;
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8101_NP, &len, npBuf));
	BMOCK_REPLAY;
	//Should restart the values, headercompactor changes them to 1
	Config::GetInstance()->SetPanelId(0);
	Config::GetInstance()->SetEventClass(DEFAULT_EVENT_CLASS);
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),0);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),DEFAULT_LIVE_DURATION);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPlayMinDuration(),DEFAULT_PLAY_DURATION);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetSpeedMinDuration(),DEFAULT_SPEED_DURATION);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),DEFAULT_EVENT_CLASS);
}

BMOCK_TEST(ConfigEPFixture,testProcessInitFailed) {
	char buf[] = {INIT_CONFIGURATION};
	char npBuf[] = {1,1,1,35,1,33,1,6,0,0};
	int len = 10;
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->RegisterNativeClient((int)CLIENT_ID, Config::npCallback, IVGSSF, 0x0100,0x8104));
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8101_NP, &len, npBuf));
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8103_NP, &len, npBuf));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
}
BMOCK_TEST(ConfigEPFixture,testProcessNPparam) {
	char buf[] = {NP_PARAM,0x81,0x01};
	char npBuf[] = {1,1,1,1,1,1,1,1,1,0xff};
	int len = 10;
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8101_NP, &len, npBuf));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),256+1);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),256+1);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPlayMinDuration(),256+1);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetSpeedMinDuration(),256+1);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),256+255);
}

BMOCK_TEST(ConfigEPFixture,testProcessNPparamChangePanel) {
	char buf[] = {NP_PARAM,0x81,0x01};
	char npBuf[] = {1,2,1,1,1,1,1,1,1,0xff};
	int len = 10;
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8101_NP, &len, npBuf));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),256+2);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),256+1);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPlayMinDuration(),256+1);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetSpeedMinDuration(),256+1);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),256+255);
}

BMOCK_TEST(ConfigEPFixture,testProcessNPparamRemovePanel) {
	char buf[] = {NP_PARAM,0x81,0x01};
	char npBuf[] = {0};
	int len = 10;
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8101_NP, &len, npBuf));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),0);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),DEFAULT_LIVE_DURATION);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPlayMinDuration(),DEFAULT_PLAY_DURATION);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetSpeedMinDuration(),DEFAULT_SPEED_DURATION);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),DEFAULT_EVENT_CLASS);
}

BMOCK_TEST(ConfigEPFixture,testProcessInitConf) {
	char buf[] = {INIT_CONFIGURATION};
	char npBuf[] = {1,1,1,35,1,33,1,6,0xff,0xff};
	int len = 10;
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->RegisterNativeClient((int)CLIENT_ID, Config::npCallback, IVGSSF, 0x0100,0x8104));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8101_NP, &len, npBuf));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8103_NP, &len, npBuf));
	BMOCK_REPLAY;
	pEventProc->ProcessEvent(buf);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),256+1);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMinDuration(),256+35);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPlayMinDuration(),256+33);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetSpeedMinDuration(),256+6);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),65535);
}


BMOCK_TEST(ConfigEPFixture,testProcessGarbage) {
	char buf[] = {LAST_EVENT};
	pEventProc->ProcessEvent(buf);
}


BMOCK_TEST(ConfigEPFixture,testConfigCallbackNP) {
	char payload[] = {NP_PARAM,0x81,1,0,0,0,INIT_CONFIGURATION,0,0,0,0,4};

	NP_ITEM_ACTION npAct;
	npAct.action = (long)INIT_CONFIGURATION;
	npAct.name = AMS_8101_NP;
	npAct.usage_group = 0;
	npAct.length = (long)sizeof(long);

	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload((unsigned char*)payload, sizeof(payload)));
	BMOCK_REPLAY;
	Config::GetInstance()->npCallback(0,&npAct);
	BMOCK_VERIFY;
}

BMOCK_TEST(ConfigEPFixture,testConfigCallbackFWschema) {
	char payload[] = {FS_UPDATE,1,0,0,0,0,INIT_CONFIGURATION,0,0,0,0,4};

	NP_ITEM_ACTION npAct;
	npAct.action = (long)INIT_CONFIGURATION;
	npAct.name = AMS_FORWARD_SCHEMA_0;
	npAct.usage_group = 0;
	npAct.length = (long)sizeof(long);

	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload((unsigned char*)payload, sizeof(payload)));
	BMOCK_REPLAY;
	Config::GetInstance()->npCallback(0,&npAct);
	BMOCK_VERIFY;
}

BMOCK_TEST(ConfigEPFixture,testNZConfigCallbackGarbage) {
	NP_ITEM_ACTION npAct;
	npAct.action = (long)INIT_CONFIGURATION;
	npAct.name = 1;
	npAct.usage_group = 0;
	npAct.length = (long)sizeof(long);

	Config::GetInstance()->npCallback(0,&npAct);
}

BMOCK_TEST(ConfigEPFixture,testNZSetPanelID) {
	Config::GetInstance()->SetPanelId(5);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetPanelId(),5);
}

BMOCK_TEST(ConfigEPFixture,testNZSetEventClass) {
	Config::GetInstance()->SetEventClass(7);
	BOOST_CHECK_EQUAL(Config::GetInstance()->GetEventClass(),7);
}

BMOCK_TEST(ConfigEPFixture,testNZNoSendEmptyFile) {
	BOOST_CHECK_EQUAL(Config::GetInstance()->SendEmptyFile(),0);
}

//BMOCK_TEST(ConfigEPFixture,testProcessNP8103param) {
//	char buf[] = {NP_PARAM,0x81,0x03};
//	unsigned char npBuf[] = "000100C800960002000200020005";
//	int len = 14;
//	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_8103_NP, &len, (char*)npBuf));
//	BMOCK_REPLAY;
//	pEventProc->ProcessEvent(buf);
//	BMOCK_VERIFY;
//	
//	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMaxFileSize(), 200);
//	BOOST_CHECK_EQUAL(Config::GetInstance()->GetThresholdSize(),150);
//	BOOST_CHECK_EQUAL(Config::GetInstance()->OnceCalbackPerPeriod(),1);
//	BOOST_CHECK_EQUAL(Config::GetInstance()->SendEmptyFile(),1);
//	BOOST_CHECK_EQUAL(Config::GetInstance()->GetFillFileToMaxSize(),FILL_FILE_TO_MAX_SIZE);
//	BOOST_CHECK_EQUAL(Config::GetInstance()->GetMaxFilesNum(),5);
//}
