#include "stdafx.h"
extern "C" {

#undef  ERROR
#undef NO_ERROR

#define __wtypes_h__



#include "type.h"

#include "apitype.h" 
#include "hditype.h"
#include "hdiosd.h"

#include "apigui.h"
#include "apigui32.h"

#include "daVinciAPI.h"
#include "osdobj.h"
#include "api_cmm.h"
#include "apigfx.h"
#include "legacygraphics.h"
#include "daVinciAPI.h"



#include "api_dvci.h"
}
#define TESTALL 1
extern WINDOW_MANAGER_CLIENT_ID LGClientID ;

#if  TESTALL
struct fixture_drawPNG{
	fixture_drawPNG(){


		area_tag = &da[0];
		da[0].canvas = &ca;
		length = 100;
		x = 10;
		y = 20;
		w = 30;
		h = 40;

		
	}

	LGDavinciArea da[3], *area_tag;
	DavinciCanvas ca;
	int32_t retactual[3];
	UBYTE png_data[100];
	uint32_t length;
	uint32_t x, y, w, h;
};

BMOCK_TEST(fixture_drawPNG, DrawPng1_Test) {
	
//	LGClientID = 1;

	//BMOCK_EXPECT_RETURN((int32_t) retactual[0], daVinci3_DrawImage(LGClientID, da[0].canvas, png_data, length,
 //                              x, y, 0, 0, BLITMODE_NO_TRANSPARENT));

	//BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBitmapPng(&da[0], x, y, png_data, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);

	//BMOCK_VERIFY;
}

BMOCK_TEST(fixture_drawPNG, DrawPng_NULLPARAM_Test) {
	
	LGClientID = 1;

	//BMOCK_EXPECT_RETURN((int32_t) retactual[0], daVinci3_DrawImage(LGClientID, da[0].canvas, png_data, length,
 //                              x, y, 0, 0, BLITMODE_NO_TRANSPARENT));

	//BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBitmapPng(&da[0], x, y, NULL, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

	//BMOCK_VERIFY;
}

BMOCK_TEST(fixture_drawPNG, DrawPng_AreaNULL_Test) {
	
	LGClientID = 1;

	//BMOCK_EXPECT_RETURN((int32_t) retactual[0], daVinci3_DrawImage(LGClientID, da[0].canvas, png_data, length,
 //                              x, y, 0, 0, BLITMODE_NO_TRANSPARENT));

	//BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBitmapPng(NULL, x, y, png_data, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

	//BMOCK_VERIFY;
}



#endif