#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct Blitter2SrcShadeResizeAndBlendOpSupported:BaseBlitterStruct
{
	Blitter2SrcShadeResizeAndBlendOpSupported():src1PixelFormat(2),src2PixelFormat(2),rule(2),dstPixelFormat(2),isGlobalBlendingSupported(FALSE),isOpSupported(FALSE)
	{
		
	}
	davinci_PixelFormat src1PixelFormat;
	uint32_t src1ClutPixelFormat;
	davinci_PixelFormat src2PixelFormat;
	uint32_t src2ClutPixelFormat;
	davinci_AlphaBlendRule rule;
	davinci_PixelFormat dstPixelFormat;
	BOOLEAN isGlobalBlendingSupported;
	BOOLEAN isOpSupported;
};
	  
BMOCK_TEST(Blitter2SrcShadeResizeAndBlendOpSupported, TestIsBlendSup)
{   
	 
	BOOST_CHECK_NO_THROW(isOpSupported = Blitter_Is2SrcShadeResizeAndBlendOpSupported (src1PixelFormat,
                                                       src1ClutPixelFormat,
                                                        src2PixelFormat,
                                                        src2ClutPixelFormat,
                                                        rule,
                                                        dstPixelFormat,
                                                   &isGlobalBlendingSupported));
	
	

 	BOOST_CHECK_EQUAL(isOpSupported, FALSE);

}

