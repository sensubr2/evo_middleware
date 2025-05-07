#include <stdafx.h>
#include <stdio.h>
#include <SsfMngr/headersCompactor.h>
#include "TestHeaderCompactor.h"
#include <Framework/outBuffer.h>
#include <Config/config.h>
#include <SsfMngr/VerifierAdapter.h>
#include <AmsPortingLayer/System.h>
#include <AmsPortingLayer/Timer.h>
using namespace bmock;

static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};

static unsigned char EvClose[] = {CLOSE_FILE};
static unsigned char EvOpen[] = {OPEN_FILE};
static unsigned char EvGarbage[] = {NO_NOTIFICATION};

BMOCK_TEST(HeaderCompactoreFixture,testSendClose){
	AmsTimer tmr_;
	BMOCK_EXPECT(SsfMngr::GetInstance()->WriteSize());
	BMOCK_REPLAY;
	pComp->Send((char*)EvClose);
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testSendOpenFirstTime){
	AmsTimer tmr_;

	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(23, false));
	BMOCK_REPLAY;
	pComp->Send((char*)EvOpen);
	BMOCK_VERIFY;
}

BMOCK_TEST(HeaderCompactoreFixture,testSendOpen){
	AmsTimer tmr_;
	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(20, false));
	BMOCK_REPLAY;
	pComp->sysState = 1;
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


BMOCK_TEST(HeaderCompactoreFixture,testWriteHeader){
	static unsigned char ld[] = {HEADER,0x00,0x01,0,0,0,1,LOG_FORMAT_VERSION,0x00,0x00,0x00,0x01,BUFF_SIZE,BUFF_SIZE,CLIENT,DATE_TIME,0,0,0,1};
	pComp->SetRecordType(HEADER);
	OutBufferBe b(buffer);
	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(20, false));
	BMOCK_REPLAY;
	pComp->sysState = 1;
	Config::GetInstance()->SetPanelId(1);
	pComp->SetTimeStamp(1);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 20);
}

BMOCK_TEST(HeaderCompactoreFixture,testWriteHeaderFirstTime){
	static unsigned char ld[] = {HEADER,0x00,0x01,0,0,0,1,LOG_FORMAT_VERSION,0x00,0x00,0x00,0x01,BUFF_SIZE,BUFF_SIZE,CLIENT,DATE_TIME,0,0,0,0,EV_POWER_UP,0x00,0x00};

	pComp->SetRecordType(HEADER);
	OutBufferBe b(buffer);
	BMOCK_EXPECT_RETURN((long)1,VerifierAdapter::GetInstance()->GetCardId());
	BMOCK_EXPECT(pComp->WriteToMngr(23, false));
	BMOCK_REPLAY;
	Config::GetInstance()->SetPanelId(1);
	pComp->SetTimeStamp(1);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 23);
}

BMOCK_TEST(HeaderCompactoreFixture,testPerDataSaveName){
	PerData_.SaveFileName(1);
}

BMOCK_TEST(HeaderCompactoreFixture,testPerDataReadFileName){
	PerData_.ReadFileName();
}