#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct CopyOp:BaseBlitterStruct
{
	CopyOp()
		:
	driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData, &driver),CopyOpStatus(-1),operationMem(NULL),blitOp(NULL),blitOp1(NULL),davinciPixelFormat(0),pixf(2),dstCanvas(&drvData,&driver),Opmem(NULL)
	{
		f_davinciBlit->fd = 1;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
		f_davinciBlit->caps.v1.capsV1.operationListMax = 0;
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
		f_blitterList->noOfOperation = 0;
		f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsGlobalBlending = pixf;
		f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
	}
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	int32_t CopyOpStatus;
	void *Opmem;
	void *operationMem;
	BlitterOperation *blitOp;
	BlitterOperationList operationList ;
	BlitterOperation *blitOp1;
	int davinciPixelFormat;
	int pixf;
	TestDavinciCanvas dstCanvas;
	BlitterOperationCaps operationCaps;
	BlitterOperationList blitExecuteList;
	BatchBlit *toBlitExecuteList;
};

BMOCK_TEST(CopyOp, TestCopyOp)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CopyOp, TestCopyOp_DesthasFmtConstraints)
{
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 4;
	f_davinciBlit->caps.v1.formatconstraints [1].yAlignment = 4;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 4, 4, 40, 40,&dstCanvas,30,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CopyOp, TestCopyOp_HasFormatConstraints)
{
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 4;
	f_davinciBlit->caps.v1.formatconstraints [1].yAlignment = 4;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
	f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
}

BMOCK_TEST(CopyOp, TestCopyOp_srcFMT0_ioctlFails_ONScreenCanvas)
{
	f_davinciBlit->caps.v1.capsV1.operationListMax = 3;
	f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsNoGlobalBlending = 0;
	f_blitterList->noOfOperation = 1;
	
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	toBlitExecuteList = &f_blitterList[0];
	blitExecuteList.operationListLength = toBlitExecuteList->noOfOperation;
	BMOCK_EXPECT_RETURN(-1,ioctl(Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST,out_raw_mem((const unsigned char*)&blitExecuteList, sizeof(blitExecuteList))));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

/*UV to correct this*/
BMOCK_TEST(CopyOp, TestCopyOp_srcFMT0_ioctlFails)
{
	f_davinciBlit->caps.v1.capsV1.operationListMax = 3;
	f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_blitterList->noOfOperation = 1;
	driver.type = DRIVER_TYPE_DYNAMIC;
	driver.pfLock = Lock;
	driver.pfUnLock = UnLock;
	driver.pfGetPointer = GetPointer;
	driver.pfReleasePointer = ReleasePointer;
	srcCanvas.driver = &driver;

	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	toBlitExecuteList = &f_blitterList[0];
	blitExecuteList.operationListLength = toBlitExecuteList->noOfOperation;
	BMOCK_EXPECT_RETURN(-1,ioctl(Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST,out_raw_mem((const unsigned char*)&blitExecuteList, sizeof(blitExecuteList))));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

/*UV to correct this*/
BMOCK_TEST(CopyOp, TestCopyOp_srcFMT0_ioctlPass1)
{
	f_davinciBlit->caps.v1.capsV1.operationListMax = 3;
	f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_blitterList->noOfOperation = 1;

	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	toBlitExecuteList = &f_blitterList[0];
	blitExecuteList.operationListLength = toBlitExecuteList->noOfOperation;
	BMOCK_EXPECT_RETURN(0,ioctl(Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST,out_raw_mem((const unsigned char*)&blitExecuteList, sizeof(blitExecuteList))));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

/*case for Negative pixel format then output ERR_DAVINCI_NOT_SUPPORTED from HW*/
BMOCK_TEST(CopyOp, TestCopyOp_pixelFormatNegative)
{
	/*blitExecuteList.operationListLength = 0*/
	pixf = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, ERR_DAVINCI_INVALID_PIXEL_FORMAT);
	BMOCK_VERIFY;
}

/* NO batchBlit started*/
BMOCK_TEST(CopyOp, TestCopyOp_NBB)
{
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CopyOp, TestCopyOp_NBB_diffTask)
{
	f_blitterList[0].taskID = -12;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CopyOp, TestCopyOpDstFormatNOGlobalBlending)
{
	f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsNoGlobalBlending = 2;

	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;

}

/*NO blitter suppport for capsVersion V1*/
BMOCK_TEST(CopyOp, TestCopyOp_NV1_BB)
{
	f_davinciBlit->capsVersion = 0;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CopyOp, TestCopyOp_NV1_NBB)
{
	f_davinciBlit->capsVersion = 0;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}
/*
 * Assuming that only one blitter is available in the system and
 * if open blitter device fails box will not boot for cdi devices
 * so always return true from here.
 * TODO: Whenever we have another blitter device please enable the code
 */
/* No blittersupport and BatchblitStarted with 0 operationListLength*/
#if 0
BMOCK_TEST(CopyOp, TestCopyOp_NB)
{
	f_davinciBlit->fd = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CopyOp, TestCopyOp_NB_NBB)
{
	f_davinciBlit->fd = -1;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(CopyOpStatus = Blitter_CopyOperation(&srcCanvas, 10, 10, 60, 60,&dstCanvas,20,20));
	BOOST_CHECK_EQUAL(CopyOpStatus, 0);
	BMOCK_VERIFY;
}
#endif
