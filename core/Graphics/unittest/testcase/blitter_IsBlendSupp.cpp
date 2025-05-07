#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

using namespace bmock;

struct IsBlendSup:BaseBlitterStruct
{
	IsBlendSup():isOpSupported(FALSE),isGlobalBlendingSupported(FALSE),srcPixelFormat(2),dstPixelFormat(2),ret(-1),pixf(2),rule(1)
	{
		f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = pixf;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
		f_davinciBlit->caps.v1.capsV1.blendingRules = 1;
	}
	davinci_PixelFormat srcPixelFormat;
	davinci_PixelFormat dstPixelFormat;
	BOOLEAN isOpSupported;
	BOOLEAN isGlobalBlendingSupported;
	int32_t ret;
	int32_t pixf;
	int32_t rule;
};

BMOCK_TEST(IsBlendSup, TestIsBlendSup)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported =Blitter_IsBlendOpSupported (srcPixelFormat,dstPixelFormat,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, TRUE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsBlendSup, TestIsBlendSup_InValidsrcFMT)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsBlendOpSupported (200,dstPixelFormat,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsBlendSup, TestIsBlendSup_DstFMTInvalid)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsBlendOpSupported (srcPixelFormat,300,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}
BMOCK_TEST(IsBlendSup, TestIsBlendSup_SRc_DST_INVALID)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported =Blitter_IsBlendOpSupported (300,500,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsBlendSup, TestIsBlendSup_NoV1)
{   
	f_davinciBlit->capsVersion = 0; 

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsBlendOpSupported (srcPixelFormat,dstPixelFormat,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsBlendSup, TestIsBlendSup6)
{   
	pixf = 8;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(8));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsBlendOpSupported (6,8,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsBlendSup, TestIsBlendSupsrc6_dst2)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsBlendOpSupported (6,2,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsBlendSup, TestIsBlendSupsrc2_dst6)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsBlendOpSupported (2,6,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsBlendSup, TestIsBlendSup6src_dst2)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsBlendOpSupported (6,2,rule,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsBlendSup, TestIsBlendSup_InvalidRule)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported =Blitter_IsBlendOpSupported (srcPixelFormat,dstPixelFormat,70,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

