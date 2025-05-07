#include <stdafx.h>
#include <stdio.h>
#include <live/inc/liveCompactor.h>
#include <mobile/UnitTest/liveCompactorTest.h>
#include <framework/inc/outBuffer.h>
#include <amsportinglayer/inc/System.h>
using namespace bmock;

static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
static const char EvTimerTickWrite[]   = {LIVE_TIMERTICK};

BMOCK_TEST(LiveCompactoreFixture,writeProgram){
	pComp->GetNewData()->SetNetworkId(4);
	pComp->GetNewData()->SetTransportStreamId(4);
	pComp->GetNewData()->SetServiceId(5);
	pComp->GetNewData()->SetComponentTag(3);
	pComp->GetNewData()->SetSrcAddressType(10);
	pComp->GetNewData()->SetSrcAddress("123456");
	pComp->GetNewData()->SetDestAddressType(10);
	pComp->GetNewData()->SetDestAddress("654321");
	static unsigned char ld[] = {0x00,0x04,0x00,0x04,0x00,0x05,0x03,0x0A,'1','2','3','4','5','6',0x0A,'6','5','4','3','2','1'};
	pComp->SetRecordType(EV_CHANNEL);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	int asd = b.GetBufLength();
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 21);
	BOOST_CHECK_EQUAL(compareData(), 0);
}


BMOCK_TEST(LiveCompactoreFixture,writeProgramCompare){
	pComp->GetNewData()->SetNetworkId(4);
	pComp->GetNewData()->SetTransportStreamId(4);
	pComp->GetNewData()->SetServiceId(5);
	pComp->GetNewData()->SetComponentTag(3);
	pComp->GetNewData()->SetSrcAddressType(10);
	pComp->GetNewData()->SetSrcAddress("123456");
	pComp->GetNewData()->SetDestAddressType(10);
	pComp->GetNewData()->SetDestAddress("654321");
	static unsigned char ld[] = {0x00,0x04,0x00,0x04,0x00,0x05,0x03,0x0A,'1','2','3','4','5','6',0x0A,'6','5','4','3','2','1'};
	pComp->SetRecordType(EV_CHANNEL);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 21);
	BOOST_CHECK_EQUAL(compareData(), 0);
	pComp->Store(EvTimerTickWrite);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}
