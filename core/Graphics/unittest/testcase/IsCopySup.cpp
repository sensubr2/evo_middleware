#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct IsCopySup:BaseBlitterStruct
{
	IsCopySup():isOpSupported(FALSE),isGlobalBlendingSupported(FALSE),srcPixelFormat(2),dstPixelFormat(2),pixf(2)
	{
		f_davinciBlit->capsVersion = BLITTER_CAP_V1; 
		f_davinciBlit->caps.v1.copyAreaCaps [1].dstFormatsGlobalBlending = 2;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
	}
	davinci_PixelFormat srcPixelFormat;
	davinci_PixelFormat dstPixelFormat;
	BOOLEAN isOpSupported;
	BOOLEAN isGlobalBlendingSupported;
	int32_t pixf;
};

BMOCK_TEST(IsCopySup, TestIsCopySup)
{   
	  
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(srcPixelFormat,
                                    dstPixelFormat, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported,TRUE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsCopySup, TestIsCopySup_InValidsrcFMT)
{   
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(200,
                                    dstPixelFormat, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported,FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsCopySup, TestIsCopySup_DstFMTInvalid)
{   
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(srcPixelFormat,
                                    200,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported,FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsCopySup, TestIsCopySup_SRc_DST_INVALID)
{   
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(-11,
                                    -11,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported,FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsCopySup, TestIsCopySup_NoV1)
{   
	
	f_davinciBlit->capsVersion = 0; 
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(srcPixelFormat,
                                    dstPixelFormat, &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported,FALSE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsCopySup, TestIsCopySup6)
{   
	f_davinciBlit->capsVersion = BLITTER_CAP_V1;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(8));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(6,
                                    8,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, TRUE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsCopySup, TestIsCopySupsrc6_dst2)
{   
	
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(6,
                                    2,&isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, TRUE);
	BMOCK_VERIFY;
}

BMOCK_TEST(IsCopySup, TestIsCopySupsrc2_dst6)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(2,
                                    6,
                                    &isGlobalBlendingSupported));
	BOOST_CHECK_EQUAL(isOpSupported, TRUE);
	BMOCK_VERIFY;
}


BMOCK_TEST(IsCopySup, TestIsCopySup6src_dst2)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(6));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_IsCopyOpSupported(6,
                                    2,
                                    &isGlobalBlendingSupported));

	
	BOOST_CHECK_EQUAL(isOpSupported, TRUE);
	BMOCK_VERIFY;
}

