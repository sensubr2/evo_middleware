#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct GetFormatConstraints:BaseBlitterStruct
{
	GetFormatConstraints():status(-1),davincipixelFormat(2),XAlignment(0),YAlignment(0),baseAlignment(0),bytesPerLine(0),pixf(2)
	{
		f_davinciBlit->capsVersion = BLITTER_CAP_V1;
	}
	int32_t status;
	int32_t pixf;
	davinci_PixelFormat davincipixelFormat;
	uint32_t XAlignment,YAlignment,baseAlignment,bytesPerLine;
};

BMOCK_TEST(GetFormatConstraints, TestGetFormatConstraints)
{   
	f_davinciBlit->capsVersion = BLITTER_CAP_V1;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(pixf));
	BMOCK_REPLAY; 
	BOOST_CHECK_NO_THROW(status = Blitter_GetFormatConstraints(davincipixelFormat,
                                      &XAlignment,
                                      &YAlignment,
                                     &baseAlignment,
                                     &bytesPerLine));

	BOOST_CHECK_EQUAL(status, 0);
	BMOCK_VERIFY;
}

BMOCK_TEST(GetFormatConstraints, TestGetFormatConstraints_fmt0)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_GetFormatConstraints(0,
                                      &XAlignment,
                                      &YAlignment,
                                     &baseAlignment,
                                     &bytesPerLine));

	BOOST_CHECK_EQUAL(status,ERR_DAVINCI_NOT_SUPPORTED);
	BMOCK_VERIFY;
}

BMOCK_TEST(GetFormatConstraints, TestGetFormatConstraints_fmtNeg)
{   
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_GetFormatConstraints(-1,
                                      &XAlignment,
                                      &YAlignment,
                                     &baseAlignment,
                                     &bytesPerLine));

	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_NOT_SUPPORTED);
	BMOCK_VERIFY;
}

BMOCK_TEST(GetFormatConstraints, TestGetFormatConstraints_NoV1Sup)
{   pixf = 4;
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(4));
	BMOCK_REPLAY;
	f_davinciBlit->capsVersion = 0; 
	BOOST_CHECK_NO_THROW(status = Blitter_GetFormatConstraints(4,
                                      &XAlignment,
                                      &YAlignment,
                                     &baseAlignment,
                                     &bytesPerLine));

	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_UNIMPLEMENTED);
	BMOCK_VERIFY;
	f_davinciBlit->capsVersion = BLITTER_CAP_V1; 
}
