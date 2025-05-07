#include <stdafx.h>
#include "sysInfoCompactor.h"
#include "MorCompactorTest.h"




static const char EvComponentData[] = {COMPONENT_DATA,0x01,0x02,0x00,0x0A,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x10};




BMOCK_TEST(MorCompactoreFixture,testCompData) {
	pComp->Store(EvComponentData);
	BOOST_CHECK_EQUAL(pComp->GetData()->GetCompId(),1);
	BOOST_CHECK_EQUAL(pComp->GetData()->GetDataType(),2);
	BOOST_CHECK_EQUAL(pComp->GetData()->GetDataSize(),10);

	BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)pComp->GetData()->GetCompData(),(unsigned char*)(EvComponentData + 5), 10), 0);
   
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_COMPONENT_DATA);
	BOOST_CHECK_EQUAL(pComp->GetData()->GetDataClass(),128);

}

