#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct ShadeOP:BaseBlitterStruct
{

	ShadeOP()
		:
	    driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData, &driver),ShadeOpStatus(-1),Opmem(NULL),blitOp(NULL),blitOp1(NULL),davinciPixelFormat(0),pixf(2),rule(DAVINCI_ALPHA_BLEND_SRC_OVER),sx(10),sy(10),sw(60),sh(60),color(0xFFFF0000)
	{
		f_davinciBlit->fd = 1;
		f_davinciBlit->caps.v1.shadeAreaCaps [1].dstFormats = 2;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
		f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
		f_davinciOSDPixelFormat = pixf;
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
		f_blitterList->noOfOperation = 0;
		f_davinciBlit->caps.v1.capsV1.operationListMax = 0;
	}
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	int32_t ShadeOpStatus;
	void *Opmem;
	BlitterOperation *blitOp;
	BlitterOperationList operationList ;
	BlitterOperation *blitOp1;
	int davinciPixelFormat;
	int pixf;
	davinci_AlphaBlendRule rule;
	int sx,sy,sw,sh,color;
	BlitterOperationList blitExecuteList;
	BatchBlit *toBlitExecuteList;
	int f_davinciOSDPixelFormat;

};

BMOCK_TEST(ShadeOP, TestShadeOp)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ShadeOP, TestShadeOp_NoV1)
{
	f_davinciBlit->caps.v1.shadeAreaCaps [1].dstFormats = 0;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ShadeOP, TestShadeOp_HsFmtConstraints)
{
	f_davinciBlit->caps.v1.has_xy_constraints [1] = TRUE;
	f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 3;
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,70,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

/*Negative pixel format*/
BMOCK_TEST(ShadeOP, TestShadeOp_pixelformat_Negative)
{
	pixf = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, ERR_DAVINCI_INVALID_PIXEL_FORMAT);
	BMOCK_VERIFY;
}

/* NO batchBlit started*/
BMOCK_TEST(ShadeOP, TestShadeOp_BB_NBB)
{
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat()); 
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ShadeOP, TestShadeOp_BB_NBB_diffTask)
{
	f_blitterList[0].taskID = -12;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(f_davinciOSDPixelFormat));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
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
BMOCK_TEST(ShadeOP,TestShadeOp_blitterNotsupported)
{
	f_davinciBlit->fd = -1;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ShadeOP,TestShadeOp_blitterNotsupported_batchblitNotstarted)
{
	f_davinciBlit->fd = -1;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}
#endif
/*NO blitter suppport for capsVersion V1*/
BMOCK_TEST(ShadeOP,TestShadeOp_blitterNotsupported_NOV1)
{
	f_davinciBlit->caps.v1.shadeAreaCaps [0].dstFormats = 0;
	f_davinciBlit->capsVersion = 0;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(ShadeOP,TestShadeOp_NO_SUP_V1)
{
	f_davinciBlit->caps.v1.shadeAreaCaps [0].dstFormats = 0;
	f_davinciBlit->capsVersion = 0;
	f_blitterList[0].isBatchBlitStarted = FALSE;
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,rule));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

/*rule is negetive*/
BMOCK_TEST(ShadeOP,TestShadeOp_InvalidRule1)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,-1));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

/*rule is positive and big value*/
BMOCK_TEST(ShadeOP,TestShadeOp_InvalidRule2)
{
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(ShadeOpStatus = Blitter_ShadeOperation (&srcCanvas,sx,sy,sw,sh,color,100));
	BOOST_CHECK_EQUAL(ShadeOpStatus, 0);
	BMOCK_VERIFY;
}

