#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BatchBlit_END:BaseBlitterStruct
{
	BatchBlit_END():status(-1),blitOp(NULL),pixf(2)
	{
		f_davinciBlit->fd = 1;
		f_davinciBlit->caps.v1.fillAreaCaps.dstFormats = 2;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1; 
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
		f_blitterList->noOfOperation = 0;
	}
	int32_t status;
	int32_t pixf;
	void *blitOp;
};

/*NoofOp = 0*/
BMOCK_TEST(BatchBlit_END, TestBatchBlit_END)
{	
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_BatchEnd());	
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BatchBlit_END, TestBatchBlit_END_diffTask)
{
	f_blitterList[0].taskID = 11;
		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_BatchEnd());
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_FAILED);
	BMOCK_VERIFY;
}

BMOCK_TEST(BatchBlit_END, TestBatchBlit_END_NBB)
{
	f_blitterList[0].taskID = 10;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_BatchEnd());
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_FAILED);
	BMOCK_VERIFY;
}

