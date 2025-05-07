#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

#define BLITTER_CAP_V1 (0x00000002U)

struct FillOP:BaseBlitterStruct
{
	FillOP()
		:
	    driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData,&driver),FillOpStatus(-1),Opmem(NULL),blitOp(NULL),blitOp1(NULL),davinciPixelFormat(0),pixf(2),dblit(10,2)
	{
		f_davinciBlit->fd = dblit.fd;
		f_davinciBlit->caps.v1.fillAreaCaps.dstFormats = 2;
		f_davinciBlit->caps.v1.capsV1.srcFormats = 2;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
		f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
		f_davinciBlit->caps.v1.capsV1.operationListMax = 0;
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
		f_blitterList->noOfOperation = 0;
	}
	TestDavinciDriverData drvData;
	TestDavinciDriver driver;
	TestDavinciCanvas srcCanvas;
	int32_t FillOpStatus;
	void *Opmem;
	BlitterOperation *blitOp;
	BlitterOperationList operationList ;
	BlitterOperation *blitOp1;
	int davinciPixelFormat;
	Testf_davinciBlitterTag dblit;
	int pixf;
	BlitterOperationList blitExecuteList;
	BatchBlit *toBlitExecuteList;
};

/*blitExecuteList.operationListLength = 0*/
BMOCK_TEST(FillOP, TestFillOp)
{
	pixf = 2;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(FillOP, TestFillOp_DynamicCanvas)
{
	pixf = 2;
	driver.type = DRIVER_TYPE_DYNAMIC;
	driver.pfLock = Lock;
	driver.pfUnLock = UnLock;
	driver.pfGetPointer = GetPointer;
	driver.pfReleasePointer = ReleasePointer;
	srcCanvas.driver = &driver;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(FillOP, TestFillOp_OffScrnCanvas)
{
	pixf = 2;
	driver.type = DRIVER_TYPE_OFFSCREEN;
	driver.pfLock = Lock;
	driver.pfUnLock = UnLock;
	srcCanvas.driver = &driver;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(FillOP, TestFillOp_DynamicDriverCanvas)
{
	pixf = 2;
	driver.type = DRIVER_TYPE_DYNAMIC_SURFACE;
	driver.pfLock = planeSurfaceLock;
	driver.pfUnLock = planeSurfaceUnLock;
	srcCanvas.driver = &driver;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(FillOP, TestFillOp_NoFillV1)
{
	f_davinciBlit->caps.v1.fillAreaCaps.dstFormats = 0;
	pixf = 2;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(FillOP, TestFillOp_HsFmtConstraints)
{
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 3;
	pixf = 2;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 50, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

/*Negative pixel format*/
BMOCK_TEST(FillOP, TestFillOp_pixelformat_Negative)
{
	pixf = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, ERR_DAVINCI_INVALID_PIXEL_FORMAT);
	BMOCK_VERIFY;
}

/* NO batchBlit started*/
BMOCK_TEST(FillOP, TestFillOp_NBB)
{
	f_blitterList[0].isBatchBlitStarted = FALSE;
	pixf = 2;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(FillOP, TestFillOp_srcFmt0)
{
	f_davinciBlit->caps.v1.fillAreaCaps.dstFormats = 2;
	f_davinciBlit->caps.v1.capsV1.operationListMax = 3;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	f_blitterList->noOfOperation = 1;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
        BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	toBlitExecuteList = &f_blitterList[0];
	blitExecuteList.operationListLength = toBlitExecuteList->noOfOperation;
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

/* NO batchBlit started*/
BMOCK_TEST(FillOP, TestFillOp_NBB_diffTask)
{
	f_blitterList[0].taskID = -11;
	pixf = 2;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

/*UV to check*/
BMOCK_TEST(FillOP, TestFillOp_dstFormats)
{
	f_davinciBlit->caps.v1.fillAreaCaps.dstFormats = 10;
	/*blitExecuteList.operationListLength = 0*/
	pixf = 2;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

/*
 * Assuming that only one blitter is available in the system and
 * if open blitter device fails box will not boot for cdi devices
 * so always return true from here.
 * TODO: Whenever we have another blitter device please enable the code
 */
/*case No blitterSupport and BatchBlit not supported*/
#if 0
BMOCK_TEST(FillOP,TestFillOp_blitterNotsupported_batchblitNotstarted)
{
	f_davinciBlit->fd = -1;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}
#endif

/*NO blitter suppport for capsVersion V1*/
BMOCK_TEST(FillOP,TestFillOp_blittersupported_NOV1)
{
	f_davinciBlit->capsVersion = 0;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(FillOP,TestFillOp_NO_SUP_V1)
{
	f_davinciBlit->capsVersion = 0;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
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
BMOCK_TEST(FillOP,TestFillOp_blitterNotsupported)
{
	f_davinciBlit->fd = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(FillOpStatus = Blitter_FillOperation (&srcCanvas, 10, 10, 60, 60, 0xFF0000FF));
	BOOST_CHECK_EQUAL(FillOpStatus, 0);
	BMOCK_VERIFY;
}
#endif

