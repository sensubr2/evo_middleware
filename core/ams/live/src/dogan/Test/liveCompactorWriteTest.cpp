#include <stdafx.h>
#include <stdio.h>
#include  <Live/liveCompactor.h>
#include <Live/Dogan/test/liveCompactorTest.h>
#include <Framework/outBuffer.h>
#include <AmsPortingLayer/System.h>
using namespace bmock;

static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};


BMOCK_TEST(LiveCompactoreFixture,writeProgram){
	static unsigned char ld[] = {0x00,0x01,0x01,0x00,0x00,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x00};
	pComp->SetRecordType(EV_CHANNEL);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 13);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writestream){
	static unsigned char ld[] = {0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
	pComp->SetRecordType(EV_STREAM_CHANGE);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
    BOOST_CHECK_EQUAL(b.GetBufLength(), 6);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writeVideo){
	static unsigned char ld[] = {0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
	pComp->SetRecordType(EV_VIDEO);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 2);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writeAudio){
	static unsigned char ld[] = {0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
	pComp->SetRecordType(EV_AUDIO);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 2);
	BOOST_CHECK_EQUAL(compareData(), 0);
}

BMOCK_TEST(LiveCompactoreFixture,writeData){
	static unsigned char ld[] = {0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
	pComp->SetRecordType(EV_DATA);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 2);
	BOOST_CHECK_EQUAL(compareData(), 0);
} 

BMOCK_TEST(LiveCompactoreFixture,NoWrite){
	static unsigned char ld[] = {0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
	pComp->SetRecordType(EV_SURF);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 1); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 0);
	BOOST_CHECK_EQUAL(compareData(), 1);
}
