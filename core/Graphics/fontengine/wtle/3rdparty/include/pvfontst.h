/*****************************************************************************
 *
 *  pvfontst.h - private interface to the font style class.
 *
 *  Copyright (C) 2003-2005, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVFONTST_H
#define PVFONTST_H

#include "tsmem.h"
#include "tseudata.h"
#include "tsdynarr.h"
#include "tsfont.h"
#include "tsfontst.h"
#include "tsglyph.h"
#ifdef TS_ENABLE_OPENVG
#include <VG/openvg.h>
#endif


TS_BEGIN_HEADER

#ifdef TS_USE_GLYPH_METRICS_CACHE

#define TS_GLYPHID_MAX                      0x00010000
#define TS_GLYPHID_MASK                     0x000000FF
#define TS_GLYPH_METRICS_CACHE_LENGTH       (256)
#define TS_GLYPH_METRICS_ADVANCE            0x01
#define TS_GLYPH_METRICS_PIXEL_ADVANCE      0x02
#define TS_GLYPH_METRICS_BOUNDING_BOX       0x04


typedef struct TsGlyphMetricsEntry_
{
    TsUInt16 glyphID;
    TsUInt8 valid;      /* Bit field that indicates which elements are valid in this entry */
    TsInt8 xAdvance;
    TsInt8 x1;          /* Pixel values of bounding box....*/
    TsInt8 y1;
    TsInt8 x2;
    TsInt8 y2;
} TsGlyphMetricsEntry;

#endif  /* TS_USE_GLYPH_METRICS_CACHE */


struct TsFontStyle_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsMemMgr *memMgr;
    TsRefCount refCount;

    TS_CONST TsFontStyleFuncs *funcs;  /* pointer to functions that implement this font style */
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsFontStyleFuncs funcTable;     /* function pointer table */
#endif

    TsFont *baseFont;               /* pointer to base font object */
    TsFontParam fontParam;          /* these parameters were used to define the font style */

    /* cached items */
    TsGlyph *cachedGlyph;
    TsDynamicArray glyphPts;        /* glyph points used for GPOS processing */

#ifdef TS_USE_GLYPH_METRICS_CACHE
    TsGlyphMetricsEntry *glyphMetrics; /* glyph metrics cache */
#endif

#ifdef TS_USE_OPENTYPE_CACHE
    TsOtCache *openTypeCache;
#endif

    void *data;                     /* pointer to private data needed by this particular object */
};

TS_END_HEADER

#endif /* PVFONTST_H */
