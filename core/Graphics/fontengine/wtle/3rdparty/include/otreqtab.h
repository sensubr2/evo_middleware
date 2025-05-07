/*****************************************************************************
 *
 *  otreqtab.h - OpenType "required table" declaration.
 *
 *  Copyright (C) 2004, 2008 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTREQTAB_H
#define OTREQTAB_H

#include "tstypes.h"
#include "tsfixed.h"

TS_BEGIN_HEADER


/* ========================================================================= */

#define TsTag_head TsMakeTag('h','e','a','d')

struct TsOthead_
{
    TsFixed     version;             /* for this table, set to 1.0 */
    TsFixed     fontRevision;        /* For Font Manufacturer */
    TsUInt32    checkSumAdjustment;
    TsUInt32    magicNumber;         /* signature, should always be 0x5F0F3CF5  == MAGIC */
    TsUInt16    flags;
    TsUInt16    unitsPerEm;          /* Specifies how many in Font Units we have per EM */
    TsUInt32    created[2];
    TsUInt32    modified[2];
    TsInt16     xMin;                /* fontwide bbox */
    TsInt16     yMin;
    TsInt16     xMax;
    TsInt16     yMax;
    TsUInt16    macStyle;            /* macintosh style word */
    TsUInt16    lowestRecPPEM;       /* lowest recommended pixels per Em */
    TsInt16     fontDirectionHint;   /* 0==mixed, 1==L-R or T-B, -1==R-L or B-T , 2==like 1 + neutrals, -2 like (-1) + neutrals */
    TsInt16     indexToLocFormat;    /* 0== short, 1==long */
    TsInt16     glyphDataFormat;     /* 0 for uncompressed TT outlines, other for stroke and compressed */
};


typedef struct TsOthead_ TsOthead;

TsUInt8 *
TsOthead_init(TsOthead *head, TsUInt8 *begin, TsUInt8 *b);


/* ========================================================================= */


#define TsTag_OS_2 TsMakeTag('O','S','/','2')

struct TsOtOS_2_
{
    TsUInt16 version;
    TsInt16  xAvgCharWidth;
    TsUInt16 usWeightClass;
    TsUInt16 usWidthClass;
    TsUInt16 fsType;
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
    TsInt16  sFamilyClass;
    TsByte   panose[10];
    TsUInt32 ulUnicodeRange1;        /* Bits 0-31 */
    TsUInt32 ulUnicodeRange2;        /* Bits 32-63 */
    TsUInt32 ulUnicodeRange3;        /* Bits 64-95 */
    TsUInt32 ulUnicodeRange4;        /* Bits 96-127 */
    TsChar   achVendID[4];
    TsUInt16 fsSelection;
    TsUInt16 usFirstCharIndex;
    TsUInt16 usLastCharIndex;
    TsInt16  sTypoAscender;
    TsInt16  sTypoDescender;
    TsInt16  sTypoLineGap;
    TsUInt16 usWinAscent;
    TsUInt16 usWinDescent;
             /* version 1 additions */
    TsUInt32 ulCodePageRange1;       /* Bits 0-31 */
    TsUInt32 ulCodePageRange2;       /* Bits 32-63 */
             /* version 2 additions */
    TsInt16  sxHeight;
    TsInt16  sCapHeight;
    TsUInt16 usDefaultChar;
    TsUInt16 usBreakChar;
    TsUInt16 usMaxContext;
};

typedef struct TsOtOS_2_ TsOtOS_2;

TsUInt8 *
TsOtOS_2_init(TsOtOS_2 *os2, TsUInt8 *begin, TsUInt8 *b);

/* ========================================================================= */

#define TsTag_hhea TsMakeTag('h','h','e','a')

struct TsOtHhea_
{
    TsFixed  version;
    TsInt16  ascender;              /* FUnits */
    TsInt16  descender;             /* FUnits */
    TsInt16  lineGap;               /* FUnits */
    TsUInt16 advanceWidthMax;       /* FUnits (unsigned) */
    TsInt16  minLeftSideBearing;    /* FUnits */
    TsInt16  minRightSideBearing;   /* FUnits */
    TsInt16  xMaxExtent;            /* FUnits */
    TsInt16  caretSlopeRise;
    TsInt16  caretSlopeRun;
    TsInt16  caretOffset;
    TsUInt16 reserved1;
    TsUInt16 reserved2;
    TsUInt16 reserved3;
    TsUInt16 reserved4;
    TsInt16  metricDataFormat;
    TsUInt16 numberOfHMetrics;
};

typedef struct TsOtHhea_ TsOtHhea;

TsUInt8 *
TsOtHhea_init(TsOtHhea *hhea, TsUInt8 *begin, TsUInt8 *b);

/* ========================================================================= */

#define TsTag_post TsMakeTag('p','o','s','t')

struct TsOt_post_
{
    TsFixed version;
    TsFixed italicAngle;
    TsInt16 underlinePosition;     /* in design units */
    TsInt16 underlineThickness;    /* in design units */
    TsUInt32 isFixedPitch;
};

typedef struct TsOt_post_ TsOt_post;


TsUInt8 *
TsOt_post_init(TsOt_post *post, TsUInt8 *begin, TsUInt8 *b);


TS_END_HEADER

#endif /* OTREQTAB_H */
