#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BatchBlitBegin: BaseBlitterStruct
{
	BatchBlitBegin(): status(-1)
	{
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
	}
	int32_t status;
};

BMOCK_TEST(BatchBlitBegin, TestBatchBlit_Begin)
{
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_BatchBegin());	
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

