#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

using namespace bmock;

struct IsResizeSup:BaseBlitterStruct
{
	IsResizeSup():isOpSupported(FALSE),isGlobalBlendingSupported(FALSE),srcPixelFormat(2),dstPixelFormat(2),ret(-1),pixf(2)
	{
		f_davinciBlit->caps.v1.resizeAreaCaps [1].dstFormatsNoGlobalBlending = 2;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
	}
	davinci_PixelFormat srcPixelFormat;
	davinci_PixelFormat dstPixelFormat;
	BOOLEAN isOpSupported;
	BOOLEAN isGlobalBlendingSupported;
	int32_t ret;
	int32_t pixf;
};

BMOCK_TEST(IsResizeSup, TestIsResizeSup)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported =Blitter_IsResizeOpSupported ( srcPixelFormat, dstPixelFormat, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, TRUE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeSup, TestIsResizeSup_InValidsrcFMT)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeOpSupported ( 200, dstPixelFormat, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeSup, TestIsResizeSup_DstFMTInvalid)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeOpSupported( srcPixelFormat, 300, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeSup, TestIsResizeSup_SRc_DST_INVALID)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported =Blitter_IsResizeOpSupported ( -11,200, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeSup, TestIsResizeSup_NoV1)
{   
	f_davinciBlit->capsVersion = 0; 
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeOpSupported ( srcPixelFormat, dstPixelFormat, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeSup, TestIsResizeSup6)
{   
	pixf = 8;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(8));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeOpSupported(6, 8,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeSup, TestIsResizeSupsrc6_dst2)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeOpSupported(6,2, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeSup, TestIsResizeSupsrc2_dst6)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeOpSupported(2, 6,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsResizeSup, TestIsResizeSup6src_dst2)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	pixf = 6;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsResizeOpSupported(6,2,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, FALSE);
	BMOCK_VERIFY;
}

