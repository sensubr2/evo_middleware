/*****************************************************************************
 *
 *  tswtle.c  - .dll build seed file -- forced undefined references.
 *
 *  Copyright (C) 2003-2005, 2010 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsapi.h"
#if defined(_WIN32) && !defined(__MARM_ARMI__)
#include "win32dc.h"
#endif
#include "tsstubdc.h"
#if defined(TS_ENABLE_OPENVG)
#include "openvgdc.h"
#endif
#include "pvlayout.h"
#include "pvshaper.h"


/*
   this is used just to cause certain undefined references which will
   pull objects from archive libraries into dynamically linked library
*/
void
TsDontEverCallThisFunction(void)
{
    TsDynamicArray_init(NULL, 0, NULL, NULL, NULL, NULL);
    TsResource_initPath(NULL, NULL);
    TsResource_initMem(NULL, NULL, 0);
    TsTag_fromString(NULL);

    TsText_new();
    TsRichText_new(NULL);
    TsLayoutControl_new();
    TsLayout_new(NULL, NULL, NULL);
    TsLayout_compose(NULL, 0, NULL);
    TsLayout_display(NULL, NULL, 0, 0);
    TsLayout_getCaretInfo(NULL, 0, TS_LEADING_EDGE, TRUE, NULL);

    TsFontEngineMgr_new();
    TsFontMgr_new(NULL);
    TsFontStyleMgr_new();

    TsImageBuffer_init(NULL, 0, 0, 0);
    TsImageBufferDC_new(NULL, NULL);
    TsStubDC_new(NULL);
#if defined(_WIN32) && !defined(__MARM_ARMI__)
    Win32DC_delete(NULL);
#endif
#if defined(TS_ENABLE_OPENVG)
    OpenvgDC_delete(NULL);
#endif

    TsString_new();

    TsPolygon_appendRect(NULL, NULL);

    /* TODO review these to see if they are still needed after shape_this is done */

    TsThaiDict_new(NULL, NULL);
    TsShaperText_init(NULL, 0);

    TsShaper_new(NULL);
    TsShaper_delete(NULL);

    TsShaperFont_new(NULL, NULL, NULL);
    TsShaperFont_delete(NULL);
    TsShaperFont_setData(NULL, NULL);
}
