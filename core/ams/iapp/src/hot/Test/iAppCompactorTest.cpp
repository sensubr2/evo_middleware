#include <stdafx.h>
#include <iapp/inc/iAppCompactor.h>
#include <framework/inc/amsEvents.h>
#include <iapp/dogan/Test/TestiAppCompactor.h>
#include <framework/inc/outBuffer.h>


static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0,0x00,0x0,0x00,0x0,0x00,0x00};
static const char EvIAppLoad[] = {APP_START,0x00,0x0,0x0,0x01,0x00,0x00,0x00,0x11};



BMOCK_TEST(iAppCompactoreFixture,AppLoad)
{
	static unsigned char ob[] = {0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x11};
	pComp->Store(EvIAppLoad);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 8);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_APP_STARTING);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),512);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ob, b.GetBufLength()), 0); 
}

