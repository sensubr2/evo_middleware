#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BlitterCheckResize:BaseBlitterStruct
{
	BlitterCheckResize():
	driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData, &driver),davinciPixelFormat(0),pixf(2),dstCanvas(&drvData,&driver),isSupported(FALSE)
	{
		f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending = TRUE;
		f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.horizontalUpScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.horizontalDownScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.verticalUpScaleFactorMax = 8;
		f_davinciBlit->caps.v1.resizeAreaCaps [1].scalingCaps.verticalDownScaleFactorMax = 8;
	}
	BOOLEAN isSupported;
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	int davinciPixelFormat;
	int pixf;
	TestDavinciCanvas dstCanvas;
};

BMOCK_TEST(BlitterCheckResize, TestBlitterCheckResize)
{
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending =0;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsNoGlobalBlending = 2;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_CheckResizeAreaOperationV1(&srcCanvas, 10, 10, 60, 60, &dstCanvas,10,10,30,30,0xF1));
	BOOST_CHECK_EQUAL(isSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(BlitterCheckResize, TestBlitterCheckResize_FULLALPHA)
{
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsGlobalBlending =0;
	f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsNoGlobalBlending = 2;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_CheckResizeAreaOperationV1(&srcCanvas, 10, 10, 60, 60, &dstCanvas,10,10,30,30,0xFF));
	BOOST_CHECK_EQUAL(isSupported, TRUE);
	BMOCK_VERIFY;
}

