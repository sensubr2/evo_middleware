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
#include "legacygraphics.h"
}
#define TESTALL 1
//WINDOW_MANAGER_CLIENT_ID LGClientID=1;

struct davinci_drawtext{
	davinci_drawtext(){
		pda[0]	= &da[0];
		pda[1]	= NULL;
		pda[2]	= &da[2];
		clientID[0]	= 0;
		clientID[1]	= 1;
		clientID[2]	= 2;
		da[0].canvas	=(hDavinciCanvas)&x;
		da[1].canvas	=(hDavinciCanvas)&y;
		da[2].canvas	=(hDavinciCanvas)&y;
		da[0].w=30;
		da[0].h = 40;
		rgba[0]		=0x00000000;
		rgba[1]		=0x0;
		rgba[2]		=0xeeffff00;
		ret[0]		= OK ; 
		ret[1]		= ERROR;
		ret[2]		= OK;
		style.line_width = 1;
		style.ls = (LINE_STYLE)0;
		x1 = x; y1 = y; x2 = x1+da[0].w; y2 = y1+da[0].h;
		area_tag = &da[0];
		fftc.bg_colour = 1100;
		fftc.fg_colour = 9900;
		fftc.font_style = fontstyle;
		fftc.emphasis_bg = fftc.emphasis_fg = 23;
		fftc.justification = 23;
		fftc.line_spacing = 2;
		fftc.point_size = 12;
	//	string = (UBYTE *)malloc(sizeof (strlen("Hello World!!")));
	//	strcpy(string,"Hello World");

	}
	LGDavinciArea da[3];
//	int32_t status[] = { 0, 1, 0};
	LGDavinciArea *pda[3];
	WINDOW_MANAGER_CLIENT_ID clientID[3] ;
	hDavinciCanvas canvas[3]; //={1,2,3}
	int32_t rgba[3] ;//={0x00000000, 0x11223344,0xeeffff00}
	static const unsigned int x = 0, y=0, width= 60, height = 30;
	int32_t ret[3]; // = {0,1,2};
	int32_t retactual[3] ;
	static const UBYTE bg= 0x55;
	LINE_FORMAT style;
	enum FONT_STYLE fontstyle;
	OSDOBJFORMAT_TRUECOLOUR format_tc;
	OSDOBJFORMAT format;
	FONT_FORMAT_TRUECOLOUR fftc;
	USHORT x1, x2, y1, y2;
	VOID * area_tag;
};

extern WINDOW_MANAGER_CLIENT_ID LGClientID;
static UBYTE string[] = "Hello";
/*	APIClearAreaTrueColour(&da[0],0)*/


/*
STATUS APIDrawTextFontTrueColour(TAG area_tag, USHORT x, USHORT y, USHORT width,
                       USHORT height, const UBYTE *string,
                       const FONT_FORMAT_TRUECOLOUR *format) */
BMOCK_TEST(davinci_drawtext, APIDrawTextFontTCr_Test) {

	//BMOCK_EXPECT_RETURN((uint16_t*) string, \
	//	LGExpandText(  string));
	//BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawTextFontTrueColour( 
			area_tag, x, y, width, height, string,&fftc));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawTextFontTrueColour( 
			area_tag, x, y, width, height, string,NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawTextFontTrueColour( 
			NULL, x, y, width, height, string,&fftc));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

  //BMOCK_VERIFY;
}



/*
STATUS APIDrawTextFont(TAG area_tag, USHORT x, USHORT y, USHORT width,
                       USHORT height, const UBYTE *string,
                       const FONT_FORMAT_TRUECOLOUR *format) */
BMOCK_TEST(davinci_drawtext, APIDrawTextFont_Test) {

	//BMOCK_EXPECT_RETURN((uint16_t*) string, \
	//	LGExpandText(  string));
	//BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawTextFont( 
			area_tag, x, y, width, height, string,(FONT_FORMAT *)&fftc));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawTextFont( 
			area_tag, x, y, width, height, string,NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawTextFont( 
			NULL, x, y, width, height, string,(FONT_FORMAT *)&fftc));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

  //BMOCK_VERIFY;
}
