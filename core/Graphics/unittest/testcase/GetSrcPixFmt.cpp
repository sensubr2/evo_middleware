#include "stdafx.h"
#include "BaseBlitterStruct.cpp" 

struct GetSrcPixFmt:BaseBlitterStruct
{
	GetSrcPixFmt():status(0)
	{
		f_davinciBlit->capsVersion = 2;	
		f_davinciBlit->caps.v1.capsV1.srcFormats = 2;
		
	}
	uint32_t status;
};

BMOCK_TEST(GetSrcPixFmt, TestGetSrcPixFm)
{
	BOOST_CHECK_NO_THROW(status = Blitter_GetSourcePixelFormat());
	BOOST_CHECK_EQUAL(status,2);
}

BMOCK_TEST(GetSrcPixFmt, TestGetSrcPixFm_Failed)
{
	f_davinciBlit->capsVersion = 0;
	BOOST_CHECK_NO_THROW(status = Blitter_GetSourcePixelFormat());
	BOOST_CHECK_EQUAL(status, 0);
}

