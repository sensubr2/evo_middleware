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

struct davinci_draw{
	davinci_draw(){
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
		colour1 = 12;
		colour2 = 23;
	//	string = (UBYTE *)malloc(sizeof (strlen("Hello World!!")));
	//	strcpy(string,"Hello World");
		 rgba[1]= argb_palette[colour1] = 0x11223344;
		 rgba[2]= argb_palette[colour2] = 0x55667788;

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
	UBYTE colour1, colour2;
};

extern WINDOW_MANAGER_CLIENT_ID LGClientID;
static UBYTE string[] = "Hello";
/*	APIClearAreaTrueColour(&da[0],0)*/

#if TESTALL
BMOCK_TEST(davinci_draw, clearAreaTrueColour_pass_Test) 
{

	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetBrushColorARGB(LGClientID,da[0].canvas,rgba[0]));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_FillRect(  LGClientID, da[0].canvas, x, y, da[0].w, da[0].h ));

  BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIClearAreaTrueColour(&da[0],0));
	BOOST_CHECK_EQUAL(0,retactual[0]);
	BMOCK_VERIFY;
}

BMOCK_TEST(davinci_draw, clearAreaTrueColourFAIL_Test) {


	BOOST_CHECK_NO_THROW(retactual[1] = APIClearAreaTrueColour(NULL,0));

	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]);

}

BMOCK_TEST(davinci_draw, clearAreaColour_pass_Test) 
{

	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetBrushColorARGB(LGClientID,da[0].canvas,rgba[2]));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_FillRect(  LGClientID, da[0].canvas, x, y, da[0].w, da[0].h ));

  BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIClearArea(&da[0],colour2));
	BOOST_CHECK_EQUAL(0,retactual[0]);
	BMOCK_VERIFY;
}

BMOCK_TEST(davinci_draw, clearArea_FAIL_Test) {


	BOOST_CHECK_NO_THROW(retactual[1] = APIClearAreaTrueColour(NULL,0));

	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]);

}
/*
//rjr: TO BE BROKEN DOWN FURTHER
BMOCK_TEST(davinci_draw, DrawFrame_MASTER_Test) {
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetLineWidth(LGClientID,da[0].canvas,1));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_DrawRect(  LGClientID, da->canvas, x, y, da[0].w, da[0].h ));
	//SET 2
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetLineWidth(LGClientID,da[0].canvas,1));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_DrawRect(  LGClientID, da->canvas, x, y, da[0].w, da[0].h ));
	
  BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawFrameTrueColour(&da[0], x, x+da[0].w, y,  y+da[0].h, rgba[0],&style));
	BOOST_CHECK_EQUAL(0,retactual[0]);
	
	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawFrameTrueColour(NULL, x, x+da[0].w, y,  y+da[0].h, rgba[0],&style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]);
	
	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawFrame(&da[0], x, x+da[0].w, y,  y+da[0].h, rgba[0],&style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[1]);

	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawFrame(NULL, x, x+da[0].w, y,  y+da[0].h, rgba[0],&style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]);

  BMOCK_VERIFY;
}

*/
BMOCK_TEST(davinci_draw, DrawFrameTrueColour_Pass_Test) {
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetLineWidth(LGClientID,da[0].canvas,1));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_DrawRect(  LGClientID, da->canvas, x, y, da[0].w, da[0].h ));

  BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawFrameTrueColour(&da[0], x, x+da[0].w, y,  y+da[0].h, rgba[0],&style));
	BOOST_CHECK_EQUAL(0,retactual[0]);
	
  BMOCK_VERIFY;
}

BMOCK_TEST(davinci_draw, DrawFrame_pass_Test) {
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetLineWidth(LGClientID,da[0].canvas,1));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[2] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_DrawRect(  LGClientID, da->canvas, x, y, da[0].w, da[0].h ));

  BMOCK_REPLAY;


	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawFrame(&da[0], x, x+da[0].w, y,  y+da[0].h, colour2,&style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[1]);

  BMOCK_VERIFY;
}

BMOCK_TEST(davinci_draw, DrawFrameTruecolour_Fail_Test) {
	
	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawFrameTrueColour(NULL, x, x+da[0].w, y,  y+da[0].h, rgba[0],&style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]);

}

BMOCK_TEST(davinci_draw, DrawFrame_Fail_Test) {
	
	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawFrame(NULL, x, x+da[0].w, y,  y+da[0].h, colour2,&style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]);

}


	/*STATUS APIDrawBorderTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, const OSDOBJFORMAT_TRUECOLOUR *format)
	*/
BMOCK_TEST(davinci_draw, DrawBorderTrueColour_pass_Test) {

   	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));

	BMOCK_REPLAY;

	format_tc.border = BDR_DROP_SDW1;
	format_tc.border_width = 0;
	format_tc.border_colour1 = rgba[0];
	format_tc.border_colour2 = rgba[0];

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBorderTrueColour(area_tag, x1, x2, y1, y2, &format_tc));
	BOOST_CHECK_EQUAL(0,retactual[0]);

  BMOCK_VERIFY; 
}
/*
BMOCK_TEST(davinci_draw, DrawBorderTrueColourMaster_Test) {

   	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));

	BMOCK_REPLAY;

	format_tc.border = BDR_DROP_SDW1;
	format_tc.border_width = 0;
	format_tc.border_colour1 = rgba[0];
	format_tc.border_colour2 = rgba[0];

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBorderTrueColour(area_tag, x1, x2, y1, y2, &format_tc));
	BOOST_CHECK_EQUAL(0,retactual[0]);

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBorderTrueColour(NULL, x1, x2, y1, y2, &format_tc));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);
	
	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawBorderTrueColour(area_tag, x1, x2, y1, y2, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]); 

	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawBorderTrueColour(NULL, x1, x2, y1, y2, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]); 

  BMOCK_VERIFY; 
}
*/

BMOCK_TEST(davinci_draw, DrawBorderTrueColour_Fail_Test) {

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBorderTrueColour(NULL, x1, x2, y1, y2, &format_tc));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);
	
	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawBorderTrueColour(area_tag, x1, x2, y1, y2, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]); 

	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawBorderTrueColour(NULL, x1, x2, y1, y2, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]); 

}


	/*STATUS APIDrawBorder(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, const OSDOBJFORMAT_TRUECOLOUR *format)
	*/
BMOCK_TEST(davinci_draw, DrawBorder_Test) {

   	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(  LGClientID, da[0].canvas, rgba[0] ));

	BMOCK_REPLAY;

	format.border = BDR_DROP_SDW1;
	format.border_width = 0;
	format.border_colour1 = rgba[0];
	format.border_colour2 = rgba[0];

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBorder(area_tag, x1, x2, y1, y2, &format));
	BOOST_CHECK_EQUAL(0,retactual[0]);

  BMOCK_VERIFY;
}


	/*STATUS APIDrawBorder(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, const OSDOBJFORMAT_TRUECOLOUR *format)
	*/
BMOCK_TEST(davinci_draw, DrawBorder_Fail_Test) {

 

	format.border = BDR_DROP_SDW1;
	format.border_width = 0;
	format.border_colour1 = rgba[0];
	format.border_colour2 = rgba[0];


	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawBorder(NULL, x1, x2, y1, y2, &format));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);
	
	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawBorder(area_tag, x1, x2, y1, y2, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]); 

	BOOST_CHECK_NO_THROW(retactual[1] = APIDrawBorder(NULL, x1, x2, y1, y2, NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[1]); 


}

// STATUS APIDrawRectangleTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG true_colour)
BMOCK_TEST(davinci_draw, DrawRectangleTrueColour_pass_Test) {

   	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetBrushColorARGB(  LGClientID, da[0].canvas, rgba[0] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_FillRect(  LGClientID, da[0].canvas, x1,y1, x2-x1, y2-y1));

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawRectangleTrueColour(area_tag, x1, x2, y1, y2, rgba[0]));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);

  BMOCK_VERIFY;
}

// STATUS APIDrawRectangle(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour)
BMOCK_TEST(davinci_draw, DrawRectangle_Pass_Test) {

   	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetBrushColorARGB(  LGClientID, da[0].canvas, rgba[2] ));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_FillRect(  LGClientID, da[0].canvas, x1,y1, x2-x1, y2-y1));

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawRectangle(area_tag, x1, x2, y1, y2, colour2));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);

  BMOCK_VERIFY;
}

// STATUS APIDrawRectangleTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG true_colour)
BMOCK_TEST(davinci_draw, DrawRectangleTrueColour_fail_Test) {

 //  	BMOCK_EXPECT_RETURN((int32_t)OK, \
	//	daVinci3_SetBrushColorARGB(  LGClientID, da[0].canvas, rgba[0] ));
	//BMOCK_EXPECT_RETURN((int32_t)OK, \
	//	daVinci3_FillRect(  LGClientID, da[0].canvas, x1,y1, x2-x1, y2-y1));

	//BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawRectangleTrueColour(NULL, x1, x2, y1, y2, rgba[0]));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

  //BMOCK_VERIFY;
}

// STATUS APIDrawRectangle(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour)
BMOCK_TEST(davinci_draw, DrawRectangle_fail_Test) {

 //  	BMOCK_EXPECT_RETURN((int32_t)OK, \
	//	daVinci3_SetBrushColorARGB(  LGClientID, da[0].canvas, rgba[2] ));
	//BMOCK_EXPECT_RETURN((int32_t)OK, \
	//	daVinci3_FillRect(  LGClientID, da[0].canvas, x1,y1, x2-x1, y2-y1));

	//BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawRectangle(NULL, x1, x2, y1, y2, colour2));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

  //BMOCK_VERIFY;
}


	/* 
	STATUS APIDrawLineTrueColour(TAG area_tag, USHORT x1, USHORT x2, 
	USHORT y1, USHORT y2, ULONG argb, const LINE_FORMAT *style)
	{
	DAVINCI(daVinci3_SetLineWidth(LGClientID, da->canvas, style->line_width));
    DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, da->canvas, argb));
   // DAVINCI(daVinci3_DrawLine(LGClientID, da->canvas, x1, y1, x2, y2));
	}
	*/
BMOCK_TEST(davinci_draw, DrawLineTrueColour_pass_Test) {
	style.line_width = 20;
   	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetLineWidth(LGClientID, da[0].canvas, style.line_width));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(LGClientID, da->canvas, rgba[0]));

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawLineTrueColour(area_tag, x1, x2, 
		y1, y2, rgba[0], &style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);

  BMOCK_VERIFY;
}

	/* 
	STATUS APIDrawLine(TAG area_tag, USHORT x1, USHORT x2, 
	USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
	{
	DAVINCI(daVinci3_SetLineWidth(LGClientID, da->canvas, style->line_width));
    DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, da->canvas, argb));
   // DAVINCI(daVinci3_DrawLine(LGClientID, da->canvas, x1, y1, x2, y2));
	}
	*/
BMOCK_TEST(davinci_draw, DrawLineTrue_pass_Test) {
	style.line_width = 20;
   	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetLineWidth(LGClientID, da[0].canvas, style.line_width));
	BMOCK_EXPECT_RETURN((int32_t)OK, \
		daVinci3_SetGraphicColorARGB(LGClientID, da->canvas, rgba[1]));
    // We have an intelligent stub for daVinci3_DrawLine(...) in stubs.c
	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawLine(area_tag, x1, x2, 
		y1, y2, colour1, &style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);

  BMOCK_VERIFY;
}

/* 
	STATUS APIDrawLineTrueColour(TAG area_tag, USHORT x1, USHORT x2, 
	USHORT y1, USHORT y2, ULONG argb, const LINE_FORMAT *style)
	{
	DAVINCI(daVinci3_SetLineWidth(LGClientID, da->canvas, style->line_width));
    DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, da->canvas, argb));
   // DAVINCI(daVinci3_DrawLine(LGClientID, da->canvas, x1, y1, x2, y2));
	}
	*/
BMOCK_TEST(davinci_draw, DrawLineTrueColour_fail_Test) {
	style.line_width = 20;
 

	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawLineTrueColour(NULL, x1, x2, 
		y1, y2, rgba[0], &style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);

}

	/* 
	STATUS APIDrawLine(TAG area_tag, USHORT x1, USHORT x2, 
	USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
	{
	DAVINCI(daVinci3_SetLineWidth(LGClientID, da->canvas, style->line_width));
    DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, da->canvas, argb));
   // DAVINCI(daVinci3_DrawLine(LGClientID, da->canvas, x1, y1, x2, y2)); 
	}
	*/
BMOCK_TEST(davinci_draw, DrawLineTrue_fail_Test) {
	style.line_width = 20;


	BOOST_CHECK_NO_THROW(retactual[0] = APIDrawLine(NULL, x1, x2, 
		y1, y2, colour1, &style));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);


}

#endif