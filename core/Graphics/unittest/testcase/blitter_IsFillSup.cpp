#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct IsFillSup:BaseBlitterStruct
{
	IsFillSup():isOpSupported(FALSE),davinciPixelFormat(2),ret(-1),pixf(2)
	{
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
		f_davinciBlit->caps.v1.fillAreaCaps.dstFormats = 2;
	}
	davinci_PixelFormat davinciPixelFormat;
	BOOLEAN isOpSupported;
	int32_t ret;
	int32_t pixf;
};

BMOCK_TEST(IsFillSup, TestIsFillSup)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsFillOpSupported(davinciPixelFormat));
	BOOST_CHECK_EQUAL(isOpSupported, TRUE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsFillSup, TestIsFillSup_InValidsrcFMT)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsFillOpSupported(300));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsFillSup, TestIsFillSup_NoV1)
{   
	f_davinciBlit->capsVersion = 0; 
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsFillOpSupported(davinciPixelFormat));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsFillSup, TestIsFillSup6)
{   
	pixf = 8;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(8));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsFillOpSupported(8));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

