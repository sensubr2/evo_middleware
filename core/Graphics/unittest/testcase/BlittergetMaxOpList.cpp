#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BlitterGetMaxOpList: BaseBlitterStruct
{
	BlitterGetMaxOpList():status(-1)
	{
		f_davinciBlit->capsVersion = BLITTER_CAP_V1; 
		f_davinciBlit->caps.v1.capsV1.operationListMax = 2;
	}
	int32_t status;
};

BMOCK_TEST(BlitterGetMaxOpList, TestBlitterGetMaxOpList)
{	
	f_davinciBlit->capsVersion = 0; 
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_GetMaxOpList());	
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

