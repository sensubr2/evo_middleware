#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BlitterFormatSupported:BaseBlitterStruct
{
	BlitterFormatSupported():pixelFormat(2),isSupported(FALSE),pixf(2)
	{
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
		f_davinciBlit->caps.v1.capsV1.srcFormats = pixelFormat;
	}
	int32_t pixf;
	davinci_PixelFormat pixelFormat;
	BOOLEAN isSupported;
};

/*Valid PixelFormat */
BMOCK_TEST(BlitterFormatSupported, TestBlitterFormatSupported)
{   
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(pixelFormat));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_IsFormatSupported(pixelFormat));
	BOOST_CHECK_EQUAL(isSupported,TRUE);
	BMOCK_VERIFY;
}

/*Pixel format not supported*/
BMOCK_TEST(BlitterFormatSupported, TestBlitterFormatSupported_PixFmtNotSupported)
{   
	pixf = 10;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(pixelFormat));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_IsFormatSupported(pixelFormat));
	BOOST_CHECK_EQUAL(isSupported,FALSE);
	BMOCK_VERIFY;
}

/*InValid PixelFormat */
BMOCK_TEST(BlitterFormatSupported, TestBlitterFormatSupportedInvalid_pixelFmt2)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_IsFormatSupported(-11));
	BOOST_CHECK_EQUAL(isSupported,FALSE);
	BMOCK_VERIFY;
}

/*InValid PixelFormat */
BMOCK_TEST(BlitterFormatSupported, TestBlitterFormatSupportedInvalid_pixelFmtAsOne)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_IsFormatSupported(0));
	BOOST_CHECK_EQUAL(isSupported,FALSE);
	BMOCK_VERIFY;
}

/*InValid PixelFormat */
BMOCK_TEST(BlitterFormatSupported, TestBlitterFormatSupportedInvalid_pixelFmtGreaterThanBounds)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_IsFormatSupported(19));
	BOOST_CHECK_EQUAL(isSupported,FALSE);
	BMOCK_VERIFY;
}

/*Blitter.CAPS.V1 not supported*/
BMOCK_TEST(BlitterFormatSupported, TestBlitterFormatSupported_V1NotSupported)
{   
	f_davinciBlit->capsVersion = 0;
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_IsFormatSupported(pixelFormat));
	BOOST_CHECK_EQUAL(isSupported,FALSE);
	BMOCK_VERIFY;
}

/*Blitter srcFMT not set*/
BMOCK_TEST(BlitterFormatSupported, TestBlitterFormatSupported_srcFmt)
{   
	f_davinciBlit->caps.v1.capsV1.srcFormats = 0;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(pixelFormat));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(isSupported = Blitter_IsFormatSupported(pixelFormat));
	BOOST_CHECK_EQUAL(isSupported,FALSE);
	BMOCK_VERIFY;
}

