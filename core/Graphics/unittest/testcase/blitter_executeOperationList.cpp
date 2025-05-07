#include "stdafx.h"
#include "BaseBlitterStruct.cpp"
#include "testblitter.h"

namespace Blitter
{
	struct blitter_cdiExecuteBlitteroperationlist : BaseBlitterStruct
	{
		    blitter_cdiExecuteBlitteroperationlist()
			:rc(0),
			expectedrc(65535),
			numOfOperations(1),
			defaultSrc(0,TestBlitterBitmapEx(0,0,0,NULL,0,defaultDimension)),
			defaultDst(0,TestBlitterBitmapEx(0,0,0,NULL,0,defaultDimension)),
			defaultPosition(0,0),
			position(0,0),
			src1Area(defaultPosition,defaultDimension),
			defaultDimension(100,100),
			defaultArea(defaultPosition, defaultDimension),
			copyOp(BLITTER_OPERATION_COPY_AREA, TestBlitterCopyAreaOperation(defaultSrc,defaultArea, defaultDst, defaultPosition, 0)),
			expectedCopyOp(BLITTER_OPERATION_COPY_AREA,TestBlitterCopyAreaOperation(src1, src1Area, dst, position, 0)),
			blitterOpList(&expectedCopyOp,1)

		{

		}
		int rc;
		int expectedrc;
		int numOfOperations;
		uint32_t globalBlendFactor;
		TestBlitterOperation <TestBlitterCopyAreaOperation>copyOp;
		TestBlitterOperation <TestBlitterCopyAreaOperation>expectedCopyOp;
		TestDimension defaultDimension;
		TestPosition defaultPosition , position;
		TestBlitterArea defaultArea;
		TestBlitterArea src1Area;
		TestBlitterBufferEx <TestBlitterBitmapEx>defaultSrc;
		TestBlitterBufferEx <TestBlitterBitmapEx>src1;
		TestBlitterBufferEx <TestBlitterBitmapEx>dst;

		TestBlitterBufferEx <TestBlitterBitmapEx>defaultDst;
		TestBlitterOperationList blitterOpList;
	};

    BMOCK_TEST(blitter_cdiExecuteBlitteroperationlist, func_test)
	{
			f_davinciBlit->fd= -1; //set the expected value of global variable 'hw_blitter_fd'
			BMOCK_REPLAY;
			BOOST_CHECK_NO_THROW(rc = blitter_executeOperationList(&copyOp, numOfOperations));
			BOOST_CHECK_EQUAL(expectedrc, rc);
			BMOCK_VERIFY;
	}
	/*Copy Functionality to be checked*/
	BMOCK_TEST(blitter_cdiExecuteBlitteroperationlist, func_test1)
	{
		int count = 0;
		f_davinciBlit->fd= 10; //set the expected value of global variable 'hw_blitter_fd'
		BMOCK_EXPECT_RETURN(0,ioctl(Blitter_GetBlitterDeviceFD(),BLITTER_EXECUTE_OPERATION_LIST,out_raw_mem((const unsigned char *)&blitterOpList, sizeof(blitterOpList))));
		BMOCK_REPLAY;
		BOOST_CHECK_NO_THROW(rc = blitter_executeOperationList(&copyOp, numOfOperations));
		BOOST_CHECK_EQUAL(0, rc);
		BMOCK_VERIFY;
	}

	BMOCK_TEST(blitter_cdiExecuteBlitteroperationlist, func_test2)
	{
		int count = 0;
		f_davinciBlit->fd= 10; //set the expected value of global variable 'hw_blitter_fd'
		BMOCK_EXPECT_RETURN(-1,ioctl(Blitter_GetBlitterDeviceFD(),BLITTER_EXECUTE_OPERATION_LIST,out_raw_mem((const unsigned char *)&blitterOpList, sizeof(blitterOpList))));
		BMOCK_REPLAY;
		BOOST_CHECK_NO_THROW(rc = blitter_executeOperationList(&copyOp, numOfOperations));
		BOOST_CHECK_EQUAL(expectedrc, rc);
		BMOCK_VERIFY;
	}

	/*BlitterOp and numberOfOperation(is 0)are invalid*/
	BMOCK_TEST(blitter_cdiExecuteBlitteroperationlist, func_test5)
	{
		int count = 0;
		f_davinciBlit->fd= 10;
		BMOCK_REPLAY;
		BOOST_CHECK_NO_THROW(rc = blitter_executeOperationList(NULL, 0));
		BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM, rc);
		BMOCK_VERIFY;
	}

	/*BlitterOp and numberOfOperation are invalid*/
	BMOCK_TEST(blitter_cdiExecuteBlitteroperationlist, func_test6)
	{
		int count = 0;
		f_davinciBlit->fd= 10; //set the expected value of global variable 'hw_blitter_fd'
		BMOCK_REPLAY;
		BOOST_CHECK_NO_THROW(rc = blitter_executeOperationList(&copyOp, 0));
		BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM, rc);
		BMOCK_VERIFY;
	}

}

