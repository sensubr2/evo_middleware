#include <stdafx.h>
#include <stdio.h>
#include  <Live/liveCompactor.h>
#include <SkyNZ/SkyNzUnitTest/liveCompactorTest.h>
#include <Framework/outBuffer.h>
#include <AmsPortingLayer/System.h>
using namespace bmock;

static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};


BMOCK_TEST(LiveCompactoreFixture,writeProgram){
	pComp->GetNewData()->SetProgram(4,4,5);
	static unsigned char ld[] = {0x00,0x04,0x00,0x04,0x00,0x05,0x01,0x01,0x01,0x00,0x00,0x01};
	pComp->SetRecordType(EV_FULL_LIVE_DVB);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 12);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writeXPONDER_SVR){
	pComp->GetNewData()->SetProgram(4,4,5);
	static unsigned char ld[] = {0x00,0x04,0x00,0x05};
	pComp->SetRecordType(EV_XPONDER_SVR);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 4);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writestreams){
	pComp->GetNewData()->SetVideo(3);
	static unsigned char ld[] = {0x03,0x01,0x01};
	pComp->SetRecordType(EV_TRACK_TAG);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 3);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writeVideo){
	pComp->GetNewData()->SetVideo(2);
	static unsigned char ld[] = {0x02};
	pComp->SetRecordType(EV_VIDEO_TRACK);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 1);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writeAudio){
	pComp->GetNewData()->SetAudio(9);
	static unsigned char ld[] = {0x09};
	pComp->SetRecordType(EV_AUDIO_TRACK);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 1);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writeData){
	pComp->GetNewData()->SetData(3);
	static unsigned char ld[] = {0x03};
	pComp->SetRecordType(EV_DATA_TRACK);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 1);
	BOOST_CHECK_EQUAL(compareData(), 0);
}
