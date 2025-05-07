#include <stdafx.h>
#define __wtypes_h__
#include <framework/inc/compactor.h>
#include <framework/inc/framworkTest/compactorTest.h>
#include <framework/inc/outBuffer.h>
#include <ssfmngr/inc/ssfMngr.h>





BMOCK_TEST(compactorFixture, write)
{
	EventProcessor eventProc;
	Compactor comp(&eventProc);

	comp.SetRecordType(EV_SURF);
	unsigned char buf[] = {EV_SURF,0x00,0x01};
	BMOCK_EXPECT(SsfMngr::GetInstance()->Write((short)3,(char*)buf));
    BMOCK_REPLAY;
	comp.Write((unsigned short)1);
    BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(compareBuffer(buf,comp.GetRecord(),3), 0); 
}
