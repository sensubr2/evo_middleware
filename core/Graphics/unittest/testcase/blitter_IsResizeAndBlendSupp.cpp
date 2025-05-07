#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct IsResizeAndBlendSup:BaseBlitterStruct
{
	IsResizeAndBlendSup():isOpSupported(FALSE),isGlobalBlendingSupported(FALSE),srcPixelFormat(2),dstPixelFormat(2),ret(-1),pixf(2),rule(1)
	{
		f_davinciBlit->caps.v1.resizeAndBlendAreaCaps [0][1].dstFormatsGlobalBlending = 2;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
		f_davinciBlit->caps.v1.capsV1.blendingRules = 1;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
	}
	davinci_PixelFormat srcPixelFormat;
	davinci_PixelFormat dstPixelFormat;
	BOOLEAN isOpSupported;
	BOOLEAN isGlobalBlendingSupported;
	int32_t ret;
	int32_t pixf;
	int32_t rule;
};

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSup)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (srcPixelFormat,dstPixelFormat,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, TRUE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSup_InValidsrcFMT)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (200,dstPixelFormat,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSup_DstFMTInvalid)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (srcPixelFormat,200,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSup_SRc_DST_INVALID)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported =Blitter_IsResizeAndBlendOpSupported (300,500,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSup_NoV1)
{   
	f_davinciBlit->capsVersion = 0; 
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (srcPixelFormat,dstPixelFormat,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSup6)
{   
	pixf = 8;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(8));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (6,8,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSupsrc6_dst2)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (6,2,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSupsrc2_dst6)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (2,6,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSup6src_dst2)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (6,2,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeAndBlendSup, TestIsResizeAndBlendSup_InvalidRule)
{   
	f_davinciBlit->caps.v1.capsV1.blendingRules = 90;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeAndBlendOpSupported (srcPixelFormat,dstPixelFormat,100,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

