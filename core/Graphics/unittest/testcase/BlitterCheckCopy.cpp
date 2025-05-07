#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BlitterCheckCopy:BaseBlitterStruct
{
	BlitterCheckCopy():
	driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData, &driver),davinciPixelFormat(0),pixf(2),dstCanvas(&drvData,&driver),isSupported(FALSE)
	{
		f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsGlobalBlending = FALSE;
		f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
	}

	BOOLEAN isSupported;
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	int davinciPixelFormat;
	int pixf;
	TestDavinciCanvas dstCanvas;
};

BMOCK_TEST(BlitterCheckCopy, TestBlitterCheckCopy)
{
	f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsGlobalBlending = 0;
	f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsNoGlobalBlending = 2;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_CheckCopyAreaOperationV1(&srcCanvas, 10, 10, 60, 60, &dstCanvas,10,10,/*globalblending*/0xF1));
	BOOST_CHECK_EQUAL(isSupported, FALSE);
	BMOCK_VERIFY;
}

