#include "stdafx.h"
#include "BaseBlitterStruct.cpp"
#define GRAPHICS_HW_BLITTER_THRESHOLD 0x4000

struct ResizeAndBlendOp:BaseBlitterStruct
{
	ResizeAndBlendOp()
		:
	    driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData, &driver),dstCanvas(&drvData,&driver),ResizeAndBlendOpStatus(-1),Opmem(NULL),blitOp(NULL),blitOp1(NULL),davinciPixelFormat(0),pixf(2),rule(DAVINCI_ALPHA_BLEND_SRC_OVER),sx(4),sy(4),sw(40),sh(40),dx(20),dy(20),dw(30),dh(30)
			,globalAlpha(124)
	{
		f_davinciBlit->fd = 1;
		f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 2;
		f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsNoGlobalBlending = 0;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
		f_davinciBlit->caps.v1.capsV1.blendingRules = rule;
		f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
		f_davinciBlit->caps.v1.capsV1.operationListMax = 0;
		f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].scalingCaps.horizontalUpScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].scalingCaps.horizontalDownScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].scalingCaps.verticalUpScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].scalingCaps.verticalDownScaleFactorMax = 8;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
		f_blitterList->noOfOperation = 0;
	}
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	int32_t ResizeAndBlendOpStatus;
	void *Opmem;
	BlitterOperation *blitOp;
	BlitterOperationList operationList ;
	BlitterOperation *blitOp1;
	int davinciPixelFormat;
	int pixf;
	davinci_AlphaBlendRule rule;
	int sx,sy,sw,sh,dx,dy,dw,dh;
	uint8_t globalAlpha;
	TestDavinciCanvas dstCanvas;
	BlitterOperationList blitExecuteList;
	BatchBlit *toBlitExecuteList;
	
};

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2)); 
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_scalingSup_INHORIZONTAL)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2)); 
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,20,sh,&dstCanvas,dx,dy,40,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_scalingSup_INHORIZONTAL_INVERTICAL)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2)); 
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,20,20,&dstCanvas,dx,dy,40,40,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NOGlobalBlending)
{
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsNoGlobalBlending = 2;
	globalAlpha = 0xFF;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NOGlobalBlendingFOrPartialALPHA)
{
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsNoGlobalBlending = 2;
	globalAlpha = 104;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NoBlendV1)
{
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsNoGlobalBlending = 0;
	globalAlpha = 0xFF;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_HasFmtConstraints)
{
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsNoGlobalBlending = 2;
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 4;
	f_davinciBlit->caps.v1.formatconstraints [1].yAlignment = 4;
	globalAlpha = 0xFF;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,30,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_HasDstFmtConstraints)
{
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsNoGlobalBlending = 2;
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 4;
	f_davinciBlit->caps.v1.formatconstraints [1].yAlignment = 4;
	globalAlpha = 0xFF;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,4,4,40,40,&dstCanvas,dx,dy,dw,50,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_ScalingNotSupported)
{
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsNoGlobalBlending = 2;
	globalAlpha = 0xFF;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].scalingCaps.verticalUpScaleFactorMax = 1;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,20,&dstCanvas,dx,dy,dw,90,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_ScalingNotSupported_verticalDown)
{
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsNoGlobalBlending = 2;
	globalAlpha = 0xFF;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].scalingCaps.verticalDownScaleFactorMax = 1;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,90,&dstCanvas,dx,dy,dw,20,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

/*UV to correct*/
BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_ioctlFail)
{
	f_davinciBlit->caps.v1.capsV1.operationListMax = 3;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	f_blitterList->noOfOperation = 1;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	toBlitExecuteList = &f_blitterList[0];
	blitExecuteList.operationListLength = toBlitExecuteList->noOfOperation;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

/*UV to correct*/
BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_ioctlPass)
{
	f_davinciBlit->caps.v1.capsV1.operationListMax = 3;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	f_blitterList->noOfOperation = 1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	/*blitExecuteList.operationListLength = 0*/
	pixf = 2;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	toBlitExecuteList = &f_blitterList[0];
	blitExecuteList.operationListLength = toBlitExecuteList->noOfOperation;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

/*case for Negative pixel format then output ERR_DAVINCI_NOT_SUPPORTED from HW*/
BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_pixelFormatNegative)
{
	/*blitExecuteList.operationListLength = 0*/
	pixf = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, ERR_DAVINCI_INVALID_PIXEL_FORMAT);
	BMOCK_VERIFY;
}

/* NO batchBlit started*/
BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NBB_HWBlit)
{
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
		 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus =  Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

/* NO batchBlit started*/
BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NBB_HWBlit_diffTaskID)
{
	f_blitterList[0].taskID = -12;

	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus =  Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NBB_SWBlit)
{
	f_blitterList[0].isBatchBlitStarted = FALSE;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus =  Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,60,60,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NBB_NV1)
{
	f_blitterList[0].isBatchBlitStarted = FALSE;
	f_davinciBlit->capsVersion = 0;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus =  Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,60,60,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}


/*NO blitter suppport for capsVersion V1*/
BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NV1_BB)
{
	f_davinciBlit->capsVersion = 0;
	f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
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
BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NB)
{
	f_davinciBlit->fd = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}


BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_NB_NBB)
{
	f_davinciBlit->fd = -1;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,rule,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}
#endif

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_InvalidRule)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,-1,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ResizeAndBlendOp, TestResizeAndBlendOp_InvalidRuleBig100)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ResizeAndBlendOpStatus = Blitter_ResizeAndBlendOperation(&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,dw,dh,100,globalAlpha));
	BOOST_CHECK_EQUAL(ResizeAndBlendOpStatus, 0);
	BMOCK_VERIFY;
}

