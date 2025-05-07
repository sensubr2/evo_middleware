/*****************************************************************************
 *
 *  itglyph.h - iType-specific class definitions.
 *
 *  Copyright (C) 2005, 2012, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef ITGLYPH_H
#define ITGLYPH_H

#include "tsglyph.h"
#include "tsfont.h"
#include "tsdynarr.h"
#ifndef TS_DISABLE_CFR
#include "fs_cfe.h"
#endif

#ifndef TS_ITYPE_SUPPORTS_GLYPHMAP

#define FS_MAP_BITMAP         0x0001
#define FS_MAP_GRAYMAP2       0x0002
#define FS_MAP_GRAYMAP4       0x0004
#define FS_MAP_GRAYMAP8       0x0008
#define FS_MAP_GRAYMAP        FS_MAP_GRAYMAP4
#define FS_MAP_EDGE_TECH      0x0010
#define FS_MAP_RASTER_ICON    0x0020
#define FS_MAP_VECTOR_ICON    0x0040
typedef FS_GRAYMAP FS_GLYPHMAP;

#endif


/* externals */
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
void ItypeInitGlyphFuncs(TsGlyphFuncs *pf);
#else
extern TS_CONST TsGlyphFuncs  itype_glyph_func;
#endif

typedef struct ItFontEngData_
{
    TsMemMgr    *memMgr;      /* memory manager object, or NULL */
    FS_STATE    *pstate;      /* this is a pointer to the client iType state */
    FS_STATE    state;        /* this is the iType state */
    TsBool      isAttached;   /* TRUE if this instance did not create iType, but instead attached to it */
    TsInt32     refCount;     /* reference counter on the font engine */

} ItFontEngData;

struct ItFontStyleData_;

typedef struct ItFontData_
{
    FS_STATE    *state;         /* iType state */

    TsUInt8     flags;
    FS_USHORT   platform;       /* cmap platform value */
    FS_USHORT   encoding;       /* cmap encoding value */

    /* TsFontMetrics metrics */
    TsInt16  unitsPerEm;
    TsInt16  ascender;
    TsInt16  descender;
    TsInt16  leading;

    /* from OS_2 table */
    TsInt16  ySubscriptXSize;
    TsInt16  ySubscriptYSize;
    TsInt16  ySubscriptXOffset;
    TsInt16  ySubscriptYOffset;
    TsInt16  ySuperscriptXSize;
    TsInt16  ySuperscriptYSize;
    TsInt16  ySuperscriptXOffset;
    TsInt16  ySuperscriptYOffset;
    TsInt16  yStrikeoutSize;
    TsInt16  yStrikeoutPosition;
    TsUInt16 fsSelection;
    TsInt16  typoAscender;
    TsInt16  typoDescender;
    TsInt16  typoLineGap;

    /* from head table */
    TsUInt16 glyphDataFormat;
    TsRect boundingBox;

    /* From 'post' table */
    TsInt16 underlinePosition;
    TsInt16 underlineThickness;
    TsFixed italicAngle;

    /* index of this font in CFR font */
    /* -1 in case of normal font */
    FS_USHORT componentIndex;

} ItFontData;

typedef struct Fontdata_
{
    TsChar          *name;
    TsChar          *familyName;
    TsUInt32        numFonts;

    ItFontEngData   *eng;

    /* Store current font style */
    struct ItFontStyleData_ *style;

    void            *fontdata;
    TsBool          isCFE;
    FS_STATE        *cfe_itype_state;    /* iType state for cfr fonts*/

#ifndef TS_DISABLE_CFR
    CFE *pCFE;
#endif

} Fontdata;

typedef struct TsGposScaleData_
{
    FS_USHORT idRangeStart, idRangeEnd;
    FS_USHORT du;
    TsMatrix  m;
    FS_FIXED  xppm, yppm;

} TsGposScaleData;

typedef TsDynamicArray TsGposScaleDataCache;

typedef struct ItFontStyleData_
{
    TsFixed xppem;              /* x-dimension em size of font */
    TsFixed yppem;              /* y-dimension em size of font */
    TsFixed orientation;        /* rotation angle of glyph from vertical */
    TsFixed italicAngle;        /* italic angle: either from font design or from skew */
    TsFixed ascender;           /* scaled ascender value */
    TsFixed descender;          /* scaled descender value */
    TsFixed leading;            /* scaled leading value */
    TsMatrix m;                 /* scaling matrix */
    TsFixed dupem;              /* design units per em, used when calculating vertical spacing values */

    TsFixed typoAscender;           /* scaled typographic ascender value */
    TsFixed typoDescender;          /* scaled typographic descender value */
    TsFixed typoLineGap;            /* scaled typographic line gap value */

    FS_FIXED stroke_pct;        /* same as iType stroke_pct */
    FS_FIXED bold_pct;          /* same as iType bold_pct */

    TsFixed xBaselineOffset;    /* signed x-direction offset for baseline adjustments */
    TsFixed yBaselineOffset;    /* signed y-direction offset for baseline adjustments */
    TsFixed outlineOpacity;     /* legal range is 0.0 to 10.0 */

    TsRect boundingBox;         /* union of all glyph bounding boxes - derived from head table values - scaled and modified for attributes */

    TsUInt16 edgeWidth;         /* used to control edge width */
    TsInt16 xEdgeOffset;        /* signed x-direction offset of shadow in pixels*/
    TsInt16 yEdgeOffset;        /* signed y-direction offset of shadow in pixels */
    TsFixed cursorAscender;     /* Height of cursor above the baseline in pixels */
    TsFixed cursorDescender;    /* Height of cursor below the baseline in pixels */

    FS_USHORT glyphType;        /* requested glyph type (binary, grayscale, etc.)*/
    TsRenderFlags renderFlags;  /* used to control rendering algorithms */
    TsEdgeStyle edge;           /* text edge style */
    TsUInt8 emphasis;           /* emphasis value - possibly modified based on font content */
    TsUInt8 flags;              /* used to store metrics info */
    TsBool useDefaultCSM;       /* useDefaultCSM is for use csm value of font or default value if not present */
    TsFixed insideCutoff;       /* maps ADF distances to density values has an inside cutoff above which densities are set to a maximum density value.*/
    TsFixed outsideCutoff;      /* maps ADF distances to density values has an outside cutoff below which densities are set to zero */
    TsFixed gamma;              /* gamma determines the shapes of the curve between the two cutoffs */

    TsFixed sharpnessOffset;    /* Sharpness offset.*/
    TsFixed sharpnessSlope;     /* Sharpness Slope */
    TsFixed thicknessOffset;    /* Thickness offset */
    TsFixed thicknessSlope;     /* Thickness Slope */

    TsGposScaleDataCache *gposScaleDataCache;

    ItFontData *fnt;            /* pointer to font object */
    Fontdata *fontdata;         /* pointer to Fontdata object */
} ItFontStyleData;

typedef struct ItGlyphData_
{
    TsInt32 layers;
    void *textLayer;
    void *edgeLayer;
    ItFontStyleData *style;
} ItGlyphData;

#endif /* ITGLYPH_H */
