#include <stdafx.h>
#include <stdio.h>
#include <ssfmngr/inc/headersCompactor.h>
#include <TestHeaderCompactor.h>
#include <framework/inc/outBuffer.h>
#include <config/inc/config.h>
#include <ssfmngr/inc/VerifierAdapter.h>
#include <amsportinglayer/inc/System.h>
#include <amsportinglayer/inc/Timer.h>
using namespace bmock;

static long  const   PERSISTENT_FILE_NAME_ = 100;
static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};

static unsigned char EvClose[] = {CLOSE_FILE};
static unsigned char EvOpen[] = {OPEN_FILE};
static unsigned char EvGarbage[] = {NO_NOTIFICATION};

BMOCK_TEST(HeaderCompactoreFixture,testSendClose){
	AmsTimer tmr_;
	BMOCK_EXPECT_RETURN((long)1180000000,tmr_.GetCurrTime());
	BMOCK_EXPECT(pComp->WriteToMngr(5, false));
	BMOCK_REPLAY;
	pComp->Send((char*)EvClose);
	BMOCK_VERIFY;
}

#define SIZEOF(p) sizeof(p)/sizeof(p[0])

BMOCK_TEST(HeaderCompactoreFixture,testSendOpenFirstTime){
	AmsTimer tmr_;

	BMOCK_EXPECT_RETURN((long)1180000000,tmr_.GetCurrTime());
	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(24, false));
	BMOCK_REPLAY;
	pComp->Send((char*)EvOpen);
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testSendOpen){
	AmsTimer tmr_;
	BMOCK_EXPECT_RETURN((long)1180000000,tmr_.GetCurrTime());
	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(21, false));
	BMOCK_REPLAY;
	pComp->sysState = 1;
	pComp->Send((char*)EvOpen);
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testSendOpenNoEventClass){
	AmsTimer tmr_;
	BMOCK_EXPECT_RETURN((long)1180000000,tmr_.GetCurrTime());
	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(21, false));
	BMOCK_REPLAY;
	Config::GetInstance()->SetEventClass(2); //EventClass != 1(STbhistory) and !=0 (ffff)
	pComp->Send((char*)EvOpen);
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testSendGarbage){
	pComp->Send((char*)EvGarbage);
}

BMOCK_TEST(HeaderCompactoreFixture,testWriteGarbage){
	unsigned char buf[LARGEST_RECORD];
	OutBufferBe b(buf);
	pComp->WriteData(b);
}


BMOCK_TEST(HeaderCompactoreFixture,testWriteEOF){
	static unsigned char ld[] = {0x00,0x00,0x00,0x00,0x00};
	pComp->SetRecordType(EV_EOF);
	OutBufferBe b(buffer);
	BMOCK_EXPECT(pComp->WriteToMngr(5, false));
	BMOCK_REPLAY;
	pComp->WriteData(b);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 5);
}

BMOCK_TEST(HeaderCompactoreFixture,testWriteHeader){
	static unsigned char ld[] = {HEADER,LOG_FORMAT_VERSION,HEADER_FLAG,0x00,0x00,0x00,0x01,CLIENT,0,0,0,1,0x00,0x01,0x00,0x01,DATE_TIME,0,0,0,1};
	pComp->SetRecordType(HEADER);
	OutBufferBe b(buffer);
	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(21, false));
	BMOCK_REPLAY;
	pComp->sysState = 1;
	Config::GetInstance()->SetPanelId(1);
	Config::GetInstance()->SetEventClass(1);
	pComp->SetTimeStamp(1);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 21);
}

BMOCK_TEST(HeaderCompactoreFixture,testWriteHeaderFirstTime){
	static unsigned char ld[] = {HEADER,LOG_FORMAT_VERSION,HEADER_FLAG,0x00,0x00,0x00,0x01,CLIENT,0,0,0,1,0x00,0x01,0x00,0x01,DATE_TIME,0x00,0x00,0x00,0x00,EV_POWER_UP,0x00,0x00};
	pComp->SetRecordType(HEADER);
	OutBufferBe b(buffer);
	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(24, false));
	BMOCK_REPLAY;
	pComp->SetTimeStamp(1);
	Config::GetInstance()->SetPanelId(1);
	Config::GetInstance()->SetEventClass(1);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 24);
}

BMOCK_TEST(HeaderCompactoreFixture,testPersistencyReadFileNameFirstTime){
	int fHdl=3;
	char data[4] = {0,0,0,0};
	int  dataLength = 4;
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->Open(PERSISTENT_FILE_NAME_, SSF_OPEN_EXISTING, &fHdl));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->SetForwardMode(fHdl, SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED));
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Seek(fHdl, 0, SSF_SEEK_SET));
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Read(fHdl, data, &dataLength));
	BMOCK_REPLAY;
	//PerData.SetPersistentHandle(2);
	PerData.ReadFileName();
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testPersistencyReadFileNameFirstTimeFailed){
	int fHdl=0;
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->Open(PERSISTENT_FILE_NAME_, SSF_OPEN_EXISTING, &fHdl));
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->Open(PERSISTENT_FILE_NAME_, SSF_CREATE_ALWAYS, &fHdl));
	BMOCK_REPLAY;
	PerData.ReadFileName();
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testPersistencyReadFileName){
	int fHdl=3;
	char data[4] = {0,0,0,0};
	int  dataLength = 4;
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Seek(fHdl, 0, SSF_SEEK_SET));
	BMOCK_EXPECT_RETURN((int)1,SsfAdapter::GetInstance()->Read(fHdl, data, &dataLength));
	BMOCK_REPLAY;
	PerData.SetPersistentHandle(fHdl);
	PerData.ReadFileName();
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testPersistencySaveFileNameFirstTime){
	int fHdl=5;
	char  data[4] = {0,0,0,3};
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->Open(PERSISTENT_FILE_NAME_, SSF_OPEN_EXISTING, &fHdl));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->SetForwardMode(fHdl, SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED));
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Seek(fHdl, 0, SSF_SEEK_SET));
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Write(fHdl, data, sizeof(data)));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->Close(fHdl,SSF_CLOSE));
	BMOCK_REPLAY;
	PerData.SaveFileName(3);
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testPersistencySaveFileName){
	int fHdl=5;
	char  data[4] = {0,0,0,3};
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Seek(fHdl, 0, SSF_SEEK_SET));
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Write(fHdl, data, sizeof(data)));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->Close(fHdl,SSF_CLOSE));
	BMOCK_REPLAY;
	PerData.SetPersistentHandle(fHdl);
	PerData.SaveFileName(3);
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testPersistencySaveFileNameFailed){
	int fHdl=0;
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->Open(PERSISTENT_FILE_NAME_, SSF_OPEN_EXISTING, &fHdl));
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->Open(PERSISTENT_FILE_NAME_, SSF_CREATE_ALWAYS, &fHdl));
	BMOCK_REPLAY;
	PerData.SaveFileName(3);
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testPersistencySaveFileNameFailedOverwrite){
	int fHdl=0;
	char  data[4] = {0,0,0,3};
	BMOCK_EXPECT_RETURN(1,SsfAdapter::GetInstance()->Open(PERSISTENT_FILE_NAME_, SSF_OPEN_EXISTING, &fHdl));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->Open(PERSISTENT_FILE_NAME_, SSF_CREATE_ALWAYS, &fHdl));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->SetForwardMode(fHdl, SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED));
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Seek(fHdl, 0, SSF_SEEK_SET));
	BMOCK_EXPECT_RETURN((int)0,SsfAdapter::GetInstance()->Write(fHdl, data, sizeof(data)));
	BMOCK_EXPECT_RETURN(0,SsfAdapter::GetInstance()->Close(fHdl,SSF_CLOSE));
	BMOCK_REPLAY;
	PerData.SaveFileName(3);
	BMOCK_VERIFY;
}