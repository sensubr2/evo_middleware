#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BlendOp:BaseBlitterStruct
{
	BlendOp()
		:
	driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData,&driver),dstCanvas(&drvData,&driver),BlendOpStatus(-1),Opmem(NULL),blitOp(NULL),blitOp1(NULL),davinciPixelFormat(0),pixf(2),rule(DAVINCI_ALPHA_BLEND_SRC_OVER),sx(4),sy(4),sw(40),sh(40),dx(30),dy(20)
			,globalAlpha(124)
	{
	    	f_davinciBlit->fd = 1;
    		f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = pixf;
    		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
	    	f_davinciBlit->caps.v1.capsV1.blendingRules = rule;
	    	f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
			f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 0;
			f_davinciBlit->capsVersion = BLITTER_CAP_V1;
			f_davinciOSDPixelFormat = pixf;
			f_blitterList[0].taskID = 100;
    		f_blitterList[0].isBatchBlitStarted = TRUE;
	    	f_blitterList->noOfOperation = 0;
	}
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	int32_t BlendOpStatus;
	void *Opmem;
	BlitterOperation *blitOp;
	BlitterOperationList operationList ;
	BlitterOperation *blitOp1;
	int davinciPixelFormat;
	int pixf;
	davinci_AlphaBlendRule rule;
	int sx,sy,sw,sh,dx,dy;
	uint8_t globalAlpha;
	TestDavinciCanvas dstCanvas;
	BlitterOperationList blitExecuteList;
	BatchBlit *toBlitExecuteList;
	int f_davinciOSDPixelFormat;
};

BMOCK_TEST(BlendOp, TestBlendOp)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));	
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlendOp, TestBlendOp_GlobalAlpha225)
{
	globalAlpha = 255;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlendOp, TestBlendOp_NOGlobalFormatsBlending)
{
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsNoGlobalBlending = pixf;
	globalAlpha = 255;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

/*NOGlobalFormatsBlending and Global_alpha is not 225*/
BMOCK_TEST(BlendOp, TestBlendOp_NOGlobalFormatsBlendingAndBlendingReq)
{
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsNoGlobalBlending = pixf;
	globalAlpha = 104;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlendOp, TestBlendOp_hasFmtConstraints)
{
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsNoGlobalBlending = pixf;
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	globalAlpha = 255;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 3;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlendOp, TestBlendOp_DesthasFmtConstraints)
{
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsNoGlobalBlending = pixf;
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	globalAlpha = 255;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 4;
	f_davinciBlit->caps.v1.formatconstraints [1].yAlignment = 4;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlendOp, TestBlendOp_NOGlobalFormatsBlendingAndBlendingReq_BlendV1Not)
{
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsNoGlobalBlending = 0;
	globalAlpha = 104;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

/*case for Negative pixel format then output ERR_DAVINCI_NOT_SUPPORTED from HW*/
BMOCK_TEST(BlendOp, TestBlendOp_pixelFormatNegative)
{
	/*blitExecuteList.operationListLength = 0*/
	pixf = f_davinciOSDPixelFormat = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, ERR_DAVINCI_INVALID_PIXEL_FORMAT);
	BMOCK_VERIFY;
}

/* NO batchBlit started*/
BMOCK_TEST(BlendOp, TestBlendOp_NBB)
{
	f_blitterList[0].isBatchBlitStarted = FALSE;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlendOp, TestBlendOp_NBB_diffTask)
{
	f_blitterList[0].taskID = -11;

	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

/*NO blitter suppport for capsVersion V1*/
BMOCK_TEST(BlendOp, TestBlendOp_NV1_BB)
{
	f_davinciBlit->capsVersion = 0;
	f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlendOp, TestBlendOp_NV1_NBB)
{
	f_davinciBlit->capsVersion = 0;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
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
BMOCK_TEST(BlendOp, TestBlendOp_NB)
{
	f_davinciBlit->fd = -1;

	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}


BMOCK_TEST(BlendOp, TestBlendOp_NB_NBB)
{
	f_davinciBlit->fd = -1;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}
#endif

BMOCK_TEST(BlendOp, TestBlendOp_InvalidRule)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,-1,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus,0);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlendOp, TestBlendOp_InvalidRuleBig100)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,100,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus,0);
	BMOCK_VERIFY;
}

