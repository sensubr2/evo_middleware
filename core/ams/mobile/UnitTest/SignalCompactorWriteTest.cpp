#include <stdafx.h>
#include <stdio.h>
#include <Signal/SignalCompactor.h>
#include <Mobile/UnitTest/SignalCompactorTest.h>
#include <Framework/outBuffer.h>
#include <AmsPortingLayer/System.h>
using namespace bmock;

static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};


BMOCK_TEST(SignalCompactoreFixture,writeSignalLoss){
	pComp->GetTunerDataById(0)->SetNetworkId(4);
	pComp->GetTunerDataById(0)->SetTransportStreamId(4);
	pComp->GetTunerDataById(0)->SetServiceId(5);
	pComp->GetTunerDataById(0)->SetComponentTag(3);
	pComp->GetTunerDataById(0)->SetSrcAddressType(10);
	pComp->GetTunerDataById(0)->SetSrcAddress("123456");
	pComp->GetTunerDataById(0)->SetDestAddressType(10);
	pComp->GetTunerDataById(0)->SetDestAddress("654321");
	static unsigned char ld[] = {0x00,0x04,0x00,0x04,0x00,0x05,0x03,0x0A,'1','2','3','4','5','6',0x0A,'6','5','4','3','2','1'};
	pComp->SetRecordType(EV_SIGNAL_LOSS);
	OutBufferBe b(buffer);
	pComp->SetCurrTuner(0);
	pComp->WriteData(b);
	int asd = b.GetBufLength();
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 21);
	BOOST_CHECK_EQUAL(compareData(), 0);
}


