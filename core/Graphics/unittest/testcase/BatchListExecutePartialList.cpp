#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BatchListExecutePartialList: BaseBlitterStruct
{
	BatchListExecutePartialList():status(-1),blitOp(NULL),pixf(2)
	{
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
	}
	int32_t status;
	int32_t pixf;
	void *blitOp;
};

BMOCK_TEST(BatchListExecutePartialList, TestBatchListExecutePartialList)
{	
	f_blitterList[0].taskID = 10;
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = BatchList_ExecutePartialList());	
	BOOST_CHECK_EQUAL(status, BLITTER_ERR_FAILED);
	BMOCK_VERIFY;
}

