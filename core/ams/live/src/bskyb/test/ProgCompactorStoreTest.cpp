#include <stdafx.h>
#include <Live/BSkyB/ProgCompactor.h>
#include <Live/BSkyB/test/ProgCompactorTest.h>
#include "amsQueue.h"

static const char EvProgramOpen[] = {PROGRAM_OPEN,0x00,0x00,0x00,0x9,0x00,0x00,0x00,0x3};

BMOCK_TEST(ProgCompactorFixture, testProgramOpen){

	/*BMOCK_EXPECT_RETURN((unsigned short)4,AmsQueue::GetInstance()->GetNetworkId());
	BMOCK_REPLAY;
	pComp->Store(EvProgramOpen);
	BMOCK_VERIFY;

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetNetwork(),3);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetTransponder(),0x9);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetService(),0x3);

	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetNetwork(),1);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetTransponder(),1);
	BOOST_CHECK_EQUAL(pComp->GetCurrData()->GetService(),1);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);*/
}
