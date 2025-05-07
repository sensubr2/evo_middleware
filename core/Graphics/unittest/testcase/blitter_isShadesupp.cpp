#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct IsShadeSup:BaseBlitterStruct
{
	IsShadeSup():isOpSupported(FALSE),davinciPixelFormat(2),pixf(2),rule(1)
	{
		f_davinciBlit->caps.v1.shadeAreaCaps [1].dstFormats = 2;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
	}
	davinci_PixelFormat davinciPixelFormat;
	BOOLEAN isOpSupported;
	int32_t pixf;
	int32_t rule;
};

BMOCK_TEST(IsShadeSup, TestIsShadeSup)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsShadeOpSupported(davinciPixelFormat, 1));
	BOOST_CHECK_EQUAL(isOpSupported,TRUE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsShadeSup, TestIsShadeSup_InValidsrcFMT)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsShadeOpSupported(300,1));
	BOOST_CHECK_EQUAL(isOpSupported,FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsShadeSup, TestIsShadeSup_NoV1)
{   
	f_davinciBlit->capsVersion = 0; 
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsShadeOpSupported(davinciPixelFormat,1));
	BOOST_CHECK_EQUAL(isOpSupported,FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsShadeSup, TestIsShadeSup6)
{   
	pixf = 8;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(8));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsShadeOpSupported(8, 1));
	BOOST_CHECK_EQUAL(isOpSupported,FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsShadeSup, TestIsShadeSup_Invalidrule)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsShadeOpSupported(2,-100));
	BOOST_CHECK_EQUAL(isOpSupported,FALSE);
	BMOCK_VERIFY;
}
