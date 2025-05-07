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

#include "coregui.h" /* For InitGUI */




}
extern STATUS InitGUI(void);

#define TESTALL 1
//WINDOW_MANAGER_CLIENT_ID LGClientID=1;

static UBYTE string[] = "Hello";

    //const OSDOBJ_C *o = (OSDOBJ_C *)obj;
    //const OSDOBJSTRINGFONT_C *sfo;
    //const OSDOBJLISTSTRINGFONT_C *sflo;
    //const OSDOBJCHECKBOX_C *cbo;
    //const OSDOBJLANGFONT_C *lfo;
    //const OSDOBJINDIRBITMAP_C *ibmo;
    //const OSDOBJDIRBITMAP_C *bmo;

    //const OSDOBJ_TRUECOLOUR_C *otc = (OSDOBJ_TRUECOLOUR_C *)obj;
    //const OSDOBJSTRINGFONT_TRUECOLOUR_C *sfotc;
    //const OSDOBJLISTSTRINGFONT_TRUECOLOUR_C *sflotc;
    //const OSDOBJCHECKBOX_TRUECOLOUR_C *cbotc;
    //const OSDOBJLANGFONT_TRUECOLOUR_C *lfotc;
    //const OSDOBJINDIRBITMAP_TRUECOLOUR_C *ibmotc;
    //const OSDOBJDIRBITMAP_TRUECOLOUR_C *bmotc;

struct fixture_Object{
	fixture_Object(){
		otftc_c.format = & oof;
		otftc_c.height = 20;
		otftc_c.width	 = 40;
		otftc_c.object_type = OSDOBJ_TYPE_GENERIC;
		otftc_c.x = 10;
		otftc_c.y = 10;

		
		area_tag = &da[0];
		dummyval = 5;
		posdobj = &osdobj;
		posdobj->gen.type = otftc_c.object_type;
 /* TRUE COLOUR OBJECT INITIALISATION */
		ootftc_c.object_type = OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR;
		ootftc_c.font_format = & fftc;
		ootftc_c.format= &format_tc;




		InitGUI();
		
	}
	OSDOBJGENERIC_C otftc_c;
	OSDOBJSTRINGFONT_TRUECOLOUR_C ootftc_c;
	OSDOBJ_GENERIC oog;
	OSDOBJ_TEXTFONT ootftc;
	OSDOBJFORMAT oof;

	OSDOBJ osdobj;
	OSDOBJ *posdobj;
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
	TAG tag;
	int dummyval;
	


};

#if TESTALL
/* GENERIC TYPE */

BMOCK_TEST(fixture_Object, CreateObjectGeneric_RIGHT_Test) 
{

	//BMOCK_EXPECT_RETURN((OSDOBJ *) posdobj, LGGetObject(otftc_c.object_type));
	//BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(retactual[0] = APICreateObject( &otftc_c, &tag));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);
	//BMOCK_VERIFY;
}
BMOCK_TEST(fixture_Object, CreateObjectStringFont_RIGHT_Test) 
{

	//BMOCK_EXPECT_RETURN((OSDOBJ *) posdobj, LGGetObject(otftc_c.object_type));
	//BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(retactual[0] = APICreateObject( &ootftc_c, &tag));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);
	//BMOCK_VERIFY;
}

BMOCK_TEST(fixture_Object, CreateObjectGeneric_BADPARAM_OUTPUTPTR_NULL_Test) {

	BOOST_CHECK_NO_THROW(retactual[0] = APICreateObject( &otftc_c,  NULL));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);
}

BMOCK_TEST(fixture_Object, CreateObjectGeneric_BADPARAM_TAG_NULL_Test) {

	BOOST_CHECK_NO_THROW(retactual[0] = APICreateObject( NULL,  &tag));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);
}






BMOCK_TEST(fixture_Object, DeleteObjectGeneric_RIGHT_Test) {

	//BMOCK_EXPECT_RETURN((OSDOBJ *) posdobj, LGGetObject(otftc_c.object_type));
	//BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(retactual[0] = APIDeleteObject( posdobj));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_OK,retactual[0]);

 //BMOCK_VERIFY;
}

BMOCK_TEST(fixture_Object, DelObjectGeneric_TAGNULL_Test) {

	//BMOCK_EXPECT_RETURN((OSDOBJ *) posdobj, LGGetObject(otftc_c.object_type));
	//BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(retactual[0] = APIDeleteObject(NULL));
	BOOST_CHECK_EQUAL(NOT_OK,retactual[0]);

 //BMOCK_VERIFY;
}


BMOCK_TEST(fixture_Object, DelObjectGeneric_WRONGTYPE_Test) {
//
//	BMOCK_EXPECT_RETURN((OSDOBJ *) posdobj, LGGetObject(otftc_c.object_type));
//	BMOCK_REPLAY;
	posdobj->gen.type= 57656; // Wrong Type
	BOOST_CHECK_NO_THROW(retactual[0] = APIDeleteObject(posdobj));
	BOOST_CHECK_EQUAL(ERR_DAVINCI_BADPARAM,retactual[0]);
//
// BMOCK_VERIFY;
}


#endif