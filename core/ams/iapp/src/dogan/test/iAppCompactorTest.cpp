#include <stdafx.h>
#include <iapp/inc/iAppCompactor.h>
#include <framework/inc/amsEvents.h>
#include <iapp/dogan/test/TestiAppCompactor.h>
#include <framework/inc/outBuffer.h>


static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};
static const char EvIAppLoad[] = {APP_START,0x00,0x0,0x0,0x01,0x00,0x00,0x00,0x11};
static const char EviAppExit[] = {APP_END,0x00,0x0,0x0,0x02,0x00,0x00,0x00,0x12};
static const char EvPrivateData[] = {APP_DATA,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x13,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x00};


BMOCK_TEST(iAppCompactoreFixture,AppLoad)
{
	static unsigned char ob[] = {0x00,0x00,0x00,0x11,0x00,0x00,0x00,0x01};
	pComp->Store(EvIAppLoad);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 8);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_APP_STARTING);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),512);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ob, b.GetBufLength()), 0); 
}

BMOCK_TEST(iAppCompactoreFixture,AppExit)
{
	static unsigned char ob[] = {0x00,0x00,0x00,0x12,0x00,0x00,0x00,0x02};
	pComp->Store(EviAppExit);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 8);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_APP_END);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),512);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ob, b.GetBufLength()), 0); 
}

BMOCK_TEST(iAppCompactoreFixture,AppPrivateData)
{
	static unsigned char ob[] = {0x00,0x00,0x00,0x13,0x00,0x00,0x00,0x03,0x10,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x00};
	pComp->Store(EvPrivateData);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 25);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_APP_DATA);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),1024);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ob, b.GetBufLength()), 0); 
}