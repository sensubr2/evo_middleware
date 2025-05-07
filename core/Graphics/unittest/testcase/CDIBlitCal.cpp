#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct CDIBlitOp:BaseBlitterStruct
{
	CDIBlitOp():driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),status(-1),sx(0),sy(0),sw(60),sh(60),dx(0),dy(0),dw(60),dh(60),blitparam(124),blitmode(0),
				 drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData, &driver),dstCanvas(&drvData,&driver),pixf(2)
	{
		f_davinciBlit->capsVersion = 0;
		f_blitterList[0].isBatchBlitStarted = FALSE;
	}
	int32_t status;
	int32_t pixf;
	int32_t sx,sy,sw,sh,dx,dy,dw,dh;
	int32_t blitparam,blitmode;
	TestDavinciCanvas dstCanvas;
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	
};

BMOCK_TEST(CDIBlitOp, TestCDIBlit_NOREsizeCopy)
{   
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = CDIBlit(&dstCanvas,  dx, dy,  dw ,  dh ,
                                    &srcCanvas,  sx,  sy,
                                    sw,sh,blitparam, blitmode));
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CDIBlitOp, TestCDIBlit_REsizeCopy)
{   
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = CDIBlit(&dstCanvas,  dx, dy,  dw ,  dh ,
                                    &srcCanvas,  sx,  sy,
                                    sw-30,sh-30,blitparam, blitmode));
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CDIBlitOp, TestCDIBlit_NOREsizeBlend)
{   
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = CDIBlit(&dstCanvas,  dx, dy,  dw ,  dh ,
                                    &srcCanvas,  sx,  sy,
                                    sw,sh,blitparam, 4));
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CDIBlitOp, TestCDIBlit_REsizeBlend)
{   
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = CDIBlit(&dstCanvas,  dx, dy,  dw ,  dh ,
                                    &srcCanvas,  sx,  sy,
                                    sw-30,sh-30,blitparam, 4));
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CDIBlitOp, TestCDIBlit_AdjustALPHA)
{   
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = CDIBlit(&dstCanvas,  dx, dy,  dw ,  dh ,
                                    &srcCanvas,  sx,  sy,
                                    sw,sh,blitparam, 5));
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CDIBlitOp, TestCDIBlit_REsizeAdjustALPHA)
{   
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = CDIBlit(&dstCanvas,  dx, dy,  dw ,  dh ,
                                    &srcCanvas,  sx,  sy,
                                    sw-30,sh-30,blitparam, 5));
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CDIBlitOp, TestCDIBlit_REsizeAdjustALPHA2)
{   
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = CDIBlit(&dstCanvas,  dx, dy,  dw ,  dh ,
                                    &srcCanvas,  sx,  sy,
                                    sw,sh-30,blitparam, 5));
	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(CDIBlitOp, TestCDIBlit_NotSupportedCase)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = CDIBlit(&dstCanvas,  dx, dy,  dw ,  dh ,
                                    &srcCanvas,  sx,  sy,
                                    sw-30,sh-30,blitparam, -1));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_NOT_SUPPORTED);
	BMOCK_VERIFY;
}

