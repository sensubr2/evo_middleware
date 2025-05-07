#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct blitterCheckResizeAreaOp:BaseBlitterStruct
{
	blitterCheckResizeAreaOp()
		:
	    driver(DRIVER_TYPE_ONSCREEN,Onscreen_Lock,Onscreen_UnLock,NULL,NULL,BytesPerPixel1),drvData(0, 0, 700, 500, ((void*)malloc(700*500*4))),srcCanvas(&drvData,&driver),dstCanvas(&drvData,&driver),BlendOpStatus(-1),Opmem(NULL),blitOp(NULL),blitOp1(NULL),davinciPixelFormat(0),pixf(2),rule(DAVINCI_ALPHA_BLEND_SRC_OVER),sx(4),sy(4),sw(40),sh(40),dx(30),dy(20)
			,globalAlpha(124)
	{
	    	f_davinciBlit->fd = 1;
    		f_davinciBlit->caps.v1.blendAreaCaps [0][1].dstFormatsGlobalBlending = pixf;
    		f_davinciBlit->caps.v1.capsV1.srcFormats = pixf;
	    	f_davinciBlit->caps.v1.capsV1.blendingRules = rule;
	    	f_davinciBlit->caps.v1.has_xy_constraints [1] = FALSE;
			f_davinciBlit->caps.v1.formatconstraints [1].xAlignment = 0;

    		f_davinciBlit->capsVersion = BLITTER_CAP_V1;

  			f_davinciOSDPixelFormat = pixf;
            f_blitterList[0].taskID = 100;
    		f_blitterList[0].isBatchBlitStarted = TRUE;
	    	f_blitterList->noOfOperation = 0;
	}
	TestDavinciDriverData drvData;
	TestDavinciCanvas srcCanvas;
	TestDavinciDriver driver;
	int32_t BlendOpStatus;
	void *Opmem;
	BlitterOperation *blitOp;
	BlitterOperationList operationList ;
	BlitterOperation *blitOp1;
	int davinciPixelFormat;
	int pixf;
	davinci_AlphaBlendRule rule;
	int sx,sy,sw,sh,dx,dy;
	uint8_t globalAlpha;
	TestDavinciCanvas dstCanvas;
	BlitterOperationList blitExecuteList;
	BatchBlit *toBlitExecuteList;
	int f_davinciOSDPixelFormat;
};

BMOCK_TEST(blitterCheckResizeAreaOp, TestblitterCheckResizeAreaOp)
{
	/*blitExecuteList.operationListLength = 0*/
	BMOCK_EXPECT_RETURN(pixf, GenUtil_GetSystemPixelFormat());
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));

	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));	
	
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	BMOCK_EXPECT_RETURN(pixf, getDALPixelFormat(2));
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(BlendOpStatus = Blitter_BlendOperation (&srcCanvas,sx,sy,sw,sh,&dstCanvas,dx,dy,rule,globalAlpha));
	BOOST_CHECK_EQUAL(BlendOpStatus, 0);
	BMOCK_VERIFY;
}
