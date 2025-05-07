#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct ResizeOp:BaseBlitterStruct
{
	ResizeOp()
		:
	driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData, &driver),ResizeOpStatus(-1),operationMem(NULL),blitOp(NULL),blitOp1(NULL),davinciPixelFormat(0),pixf(2),dstCanvas(&drvData,&driver),Opmem(NULL),sx(10),sy(10),sw(60),sh(60),dx(20),dy(20),dw(30),dh(30)
	{
		f_davinciBlit->fd = 1;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;		
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
		f_davinciBlit->caps.v1.capsV1.operationListMax = 0;
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
		f_blitterList->noOfOperation = 0;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 2;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsNoGlobalBlending = 0;
		f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.horizontalUpScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.horizontalDownScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.verticalUpScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.verticalDownScaleFactorMax = 8;
	}
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	int32_t ResizeOpStatus;
	void *Opmem;
	void *operationMem;
	BlitterOperation *blitOp;
	BlitterOperationList operationList ;
	BlitterOperation *blitOp1;
	int davinciPixelFormat;
	int pixf;
	TestDavinciCanvas dstCanvas;
	BlitterOperationCaps operationCaps;
	int sx,sy,sw,sh,dx,dy,dw,dh;
	BlitterOperationList blitExecuteList;
	BatchBlit *toBlitExecuteList;
};

BMOCK_TEST(ResizeOp, TestResizeOp)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_NoResizeReq)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, 30, 30,&dstCanvas,dx,dy,30,30));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_OutOfBounds_WidthUp)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, 1, 30,&dstCanvas,dx,dy,100,30));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_NOResizeV1)
{
	/*blitExecuteList.operationListLength = 0*/
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsNoGlobalBlending = 0;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_HsFmtConstraints)
{
	/*blitExecuteList.operationListLength = 0*/
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 2;
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 3;
	f_davinciBlit->caps.v1.formatconstraints [1].yAlignment = 3;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, 40, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_HsDstFmtConstraints)
{
	/*blitExecuteList.operationListLength = 0*/
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 2;
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 3;
	f_davinciBlit->caps.v1.formatconstraints [1].yAlignment = 3;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, 3, 3, 60, 60,&dstCanvas,10,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_OutOfScalingBounds_WidthDown)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,1,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_ScalingNotSup)
{
	/*blitExecuteList.operationListLength = 0*/
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 2;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.horizontalUpScaleFactorMax = 1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, 3, 3, 60, 60,&dstCanvas,10,dy,100,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_OutOfScalingBounds_width_HeightDown)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,1,1));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_OutOfScalingBounds_heightDown)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,1));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_OutOfScalingBounds_WidthUPscaling)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, 1, sh,&dstCanvas,dx,dy,100,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_OutOfScalingBounds_Widthup)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, 1, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_OutOfScalingBounds_HeightUp)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, 1,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_OutOfScalingBounds_WidthHeightUP)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, 1, 1,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_ScalingFactorAs1)
{
	f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.horizontalUpScaleFactorMax = 1;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.horizontalDownScaleFactorMax = 1;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.verticalUpScaleFactorMax = 1;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.verticalDownScaleFactorMax = 1;

	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_ioctlPass)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	f_davinciBlit->caps.v1.capsV1.operationListMax = 3;
	f_blitterList->noOfOperation = 1;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
        toBlitExecuteList = &f_blitterList[0];
	blitExecuteList.operationListLength = toBlitExecuteList->noOfOperation;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_ioctlFails)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	f_davinciBlit->caps.v1.capsV1.operationListMax = 3;
	f_blitterList->noOfOperation = 1;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	toBlitExecuteList = &f_blitterList[0];
	blitExecuteList.operationListLength = toBlitExecuteList->noOfOperation;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

/*case for Negative pixel format then output ERR_DAVINCI_NOT_SUPPORTED from HW*/
BMOCK_TEST(ResizeOp, TestResizeOp_Negative_pixelFormat)
{
	/*blitExecuteList.operationListLength = 0*/
	pixf = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, ERR_DAVINCI_INVALID_PIXEL_FORMAT);	/*TO check this case output ERR_DAVINCI_NOT_SUPPORTED from HW ,Actually it should be made out b4 reaching 								HW_OP*/
	BMOCK_VERIFY;
}

/* NO batchBlit started*/
BMOCK_TEST(ResizeOp, TestResizeOp_NBB)
{
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_NBB_diffTask)
{
	f_blitterList[0].taskID = -12;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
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
BMOCK_TEST(ResizeOp, TestResizeOp_NB)
{
	f_davinciBlit->fd = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}


BMOCK_TEST(ResizeOp, TestResizeOp_NB_NBB)
{
	f_davinciBlit->fd = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}
#endif
/*NO blitter suppport for capsVersion V1*/
BMOCK_TEST(ResizeOp, TestResize_NOV1_BB)
{
	f_davinciBlit->capsVersion = 0;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeOp, TestResizeOp_NV1_NBB)
{
	f_davinciBlit->capsVersion = 0;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeOpStatus = Blitter_ResizeOperation(&srcCanvas, sx, sy, sw, sh,&dstCanvas,dx,dy,dw,dh));
	BOOST_CHECK_EQUAL(ResizeOpStatus, 0);
	BMOCK_VERIFY;
}

