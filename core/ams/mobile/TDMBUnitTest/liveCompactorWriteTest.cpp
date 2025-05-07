#include <stdafx.h>
#include <stdio.h>
#include <live/inc/liveCompactor.h>
#include <mobile/TDMBUnitTest/liveCompactorTest.h>
#include <framework/inc/outBuffer.h>
#include <amsportingLayer/System.h>
using namespace bmock;

static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
static const char EvTimerTickWrite[]   = {LIVE_TIMERTICK};

BMOCK_TEST(LiveCompactoreFixture,writeProgram){
	pComp->GetNewData()->SetSCIds(4);
	pComp->GetNewData()->SetSid((unsigned char *)"1234");
	static unsigned char ld[] = {0x10,0x0,0x0,0x01,0x02,0x03,0x04,0x04};
	pComp->SetRecordType(EV_CHANNEL);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 6);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

