/*****************************************************************************
 *
 *  otgpos.c - OpenType layout GPOS table header implementation.
 *
 *  Copyright (C) 2002, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otclassd.h"
#include "otcommon.h"
#include "otcoverg.h"
#include "otgpos.h"
#include "otutil.h"

/* ========================================================================= */

struct TsOtValueRecord_
{
    TsInt16 xPlacement;
    TsInt16 yPlacement;
    TsInt16 xAdvance;
    TsInt16 yAdvance;
    TsOtOffsetV(TsOtDeviceTable) xPlaDevice;
    TsOtOffsetV(TsOtDeviceTable) yPlaDevice;
    TsOtOffsetV(TsOtDeviceTable) xAdvDevice;
    TsOtOffsetV(TsOtDeviceTable) yAdvDevice;
};

TsOtTypedef(TsOtValueRecord);

/* ========================================================================= */

typedef struct
{
    TsOtValueRecord value;
} TsOtGPOSSingleFmt1;

typedef struct
{
    TsUInt16 valueCount;
    TsOtArrayOf(TsOtValueRecord) value;
} TsOtGPOSSingleFmt2;

struct TsOtGPOSSingle_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 valueFormat;
    union
    {
        TsOtGPOSSingleFmt1 f1;
        TsOtGPOSSingleFmt2 f2;
    } u;
};

TsOtTypedef(TsOtGPOSSingle);

TsOtSubTableDescDecl(TsOtGPOSSingle);

/* ========================================================================= */

struct TsOtPairValueRecord_
{
    TsOtGlyphID secondGlyph;
    TsOtValueRecord value1;
    TsOtValueRecord value2;
};

TsOtTypedef(TsOtPairValueRecord);

/* ========================================================================= */

struct TsOtPairSet_
{
    TsUInt16 pairValueCount;
    TsOtArrayOf(TsOtPairValueRecord) pairValueRecord;
};

TsOtTypedef(TsOtPairSet);

/* ========================================================================= */

struct TsOtClass2Record_
{
    TsOtValueRecord value1;
    TsOtValueRecord value2;
};

TsOtTypedef(TsOtClass2Record);

/* ========================================================================= */

struct TsOtClass1Record_
{
    TsOtArrayOf(TsOtClass2Record) class2Record;
};

TsOtTypedef(TsOtClass1Record);

/* ========================================================================= */

typedef struct
{
    TsUInt16 pairSetCount;
    TsOtOffsetP(TsOtPairSet) pairSet;
} TsOtGPOSPairFmt1;

typedef struct
{
    TsOtOffsetS(TsOtClassDef) classDef1;
    TsOtOffsetS(TsOtClassDef) classDef2;
    TsUInt16 class1Count;
    TsUInt16 class2Count;
    TsOtArrayOf(TsOtClass1Record) class1Record;
} TsOtGPOSPairFmt2;

struct TsOtGPOSPair_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 valueFormat1;
    TsUInt16 valueFormat2;
    union
    {
        TsOtGPOSPairFmt1 f1;
        TsOtGPOSPairFmt2 f2;
    } u;
};

TsOtTypedef(TsOtGPOSPair);

TsOtSubTableDescDecl(TsOtGPOSPair);

/* ========================================================================= */

/*lint -esym(754, TsOtAnchorFmt1_::filler) */

typedef struct TsOtAnchorFmt1_
{
    TsUInt16 filler;    /* junk not part of spec.  no fmt-specific data */
} TsOtAnchorFmt1;

typedef struct
{
    TsUInt16 anchorPoint;
} TsOtAnchorFmt2;

typedef struct
{
    TsOtOffsetV(TsOtDeviceTable) xDeviceTable;
    TsOtOffsetV(TsOtDeviceTable) yDeviceTable;
} TsOtAnchorFmt3;

/*lint -esym(754, TsOtAnchor_::TsOtAnchorFmtU_::f1) */

struct TsOtAnchor_
{
    TsUInt16 format;
    TsInt16 xCoordinate;
    TsInt16 yCoordinate;
    union TsOtAnchorFmtU_
    {
        TsOtAnchorFmt1 f1;
        TsOtAnchorFmt2 f2;
        TsOtAnchorFmt3 f3;
    } u;
};

TsOtTypedef(TsOtAnchor);

static TsUInt8 *
TsOtAnchor_init(TsOtAnchor *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtAnchor_done(TsOtAnchor *);
#endif

/* ========================================================================= */

struct TsOtEntryExitRecord_
{
    TsOtOffsetV(TsOtAnchor) entryAnchor;
    TsOtOffsetV(TsOtAnchor) exitAnchor;
};

TsOtTypedef(TsOtEntryExitRecord);

#define TsOtEntryExitRecord_OTLsize 4

/* ========================================================================= */

struct TsOtGPOSCursive_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 entryExitCount;
    TsOtArrayOf(TsOtEntryExitRecord) entryExitRecord;
};

TsOtTypedef(TsOtGPOSCursive);

TsOtSubTableDescDecl(TsOtGPOSCursive);

/* ========================================================================= */

struct TsOtMarkRecord_
{
    TsUInt16 theClass;
    TsOtOffsetS(TsOtAnchor) markAnchor;
};

TsOtTypedef(TsOtMarkRecord);

#define TsOtMarkRecord_OTLsize 4

struct TsOtMarkArray_
{
    TsUInt16 markCount;
    TsOtArrayOf(TsOtMarkRecord) markRecord;
};

TsOtTypedef(TsOtMarkArray);

/* ========================================================================= */

struct TsOtBaseRecord_
{
    TsOtOffsetP(TsOtAnchor) baseAnchor;
};

TsOtTypedef(TsOtBaseRecord);

/* ========================================================================= */

struct TsOtBaseArray_
{
    TsUInt16 baseCount;
    TsOtArrayOf(TsOtBaseRecord) baseRecord;
};

TsOtTypedef(TsOtBaseArray);

/* ========================================================================= */

struct TsOtGPOSMarkBase_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) markCoverage;
    TsOtOffsetS(TsOtCoverage) baseCoverage;
    TsUInt16 classCount;
    TsOtOffsetS(TsOtMarkArray) markArray;
    TsOtOffsetS(TsOtBaseArray) baseArray;
};

TsOtTypedef(TsOtGPOSMarkBase);

TsOtSubTableDescDecl(TsOtGPOSMarkBase);

/* ========================================================================= */

struct TsOtComponentRecord_
{
    TsOtOffsetM(TsOtAnchor) ligatureAnchor; /* offsets may be NULL */
};

TsOtTypedef(TsOtComponentRecord);

struct TsOtLigatureAttach_
{
    TsUInt16 componentCount;
    TsOtArrayOf(TsOtComponentRecord) componentRecord;
};

TsOtTypedef(TsOtLigatureAttach);

struct TsOtLigatureArray_
{
    TsUInt16 ligatureCount;
    TsOtOffsetP(TsOtLigatureAttach) ligatureAttach;
};

TsOtTypedef(TsOtLigatureArray);

/* ========================================================================= */

struct TsOtGPOSMarkLig_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) markCoverage;
    TsOtOffsetS(TsOtCoverage) ligatureCoverage;
    TsUInt16 classCount;
    TsOtOffsetS(TsOtMarkArray) markArray;
    TsOtOffsetS(TsOtLigatureArray) ligatureArray;
};

TsOtTypedef(TsOtGPOSMarkLig);

TsOtSubTableDescDecl(TsOtGPOSMarkLig);

/* ========================================================================= */

struct TsOtMark2Record_
{
    TsOtOffsetP(TsOtAnchor) mark2Anchor;
};

TsOtTypedef(TsOtMark2Record);

struct TsOtMark2Array_
{
    TsUInt16 mark2Count;
    TsOtArrayOf(TsOtMark2Record) mark2Record;
};

TsOtTypedef(TsOtMark2Array);

/* ========================================================================= */

struct TsOtGPOSMarkMark_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) mark1Coverage;
    TsOtOffsetS(TsOtCoverage) mark2Coverage;
    TsUInt16 classCount;
    TsOtOffsetS(TsOtMarkArray) mark1Array;
    TsOtOffsetS(TsOtMark2Array) mark2Array;
};

TsOtTypedef(TsOtGPOSMarkMark);

TsOtSubTableDescDecl(TsOtGPOSMarkMark);

/* ========================================================================= */

struct TsOtPosLookupRecord_
{
    TsUInt16 sequenceIndex;
    TsUInt16 lookupListIndex;
};

TsOtTypedef(TsOtPosLookupRecord);

#define TsOtPosLookupRecord_OTLsize 4

/* ========================================================================= */

struct TsOtPosRule_
{
    TsUInt16 glyphCount;
    TsUInt16 posCount;
    TsOtArrayOf(TsOtGlyphID) input;
    TsOtArrayOf(TsOtPosLookupRecord) posLookupRecord;
};

TsOtTypedef(TsOtPosRule);

/* ========================================================================= */

struct TsOtPosRuleSet_
{
    TsUInt16 posRuleCount;
    TsOtOffsetP(TsOtPosRule) posRule;
};

TsOtTypedef(TsOtPosRuleSet);

/* ========================================================================= */

struct TsOtPosClassRule_
{
    TsUInt16 glyphCount;
    TsUInt16 posCount;
    TsOtArrayOf(TsUInt16) theClass;
    TsOtArrayOf(TsOtPosLookupRecord) posLookupRecord;
};

TsOtTypedef(TsOtPosClassRule);

/* ========================================================================= */

struct TsOtPosClassSet_
{
    TsUInt16 posClassRuleCnt;
    TsOtOffsetP(TsOtPosClassRule) posClassRule;
};

TsOtTypedef(TsOtPosClassSet);

/* ========================================================================= */

typedef struct
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 posRuleSetCount;
    TsOtOffsetP(TsOtPosRuleSet) posRuleSet;
} TsOtGPOSContextFmt1;

typedef struct
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsOtOffsetS(TsOtClassDef) classDef;
    TsUInt16 posClassSetCnt;
    TsOtOffsetM(TsOtPosClassSet) posClassSet;   /* offsets may be NULL */
} TsOtGPOSContextFmt2;

typedef struct
{
    TsUInt16 glyphCount;
    TsUInt16 posCount;
    TsOtOffsetP(TsOtCoverage) coverage;
    TsOtArrayOf(TsOtPosLookupRecord) posLookupRecord;
} TsOtGPOSContextFmt3;

struct TsOtGPOSContext_
{
    TsUInt16 format;
    union
    {
        TsOtGPOSContextFmt1 f1;
        TsOtGPOSContextFmt2 f2;
        TsOtGPOSContextFmt3 f3;
    } u;
};

TsOtTypedef(TsOtGPOSContext);

TsOtSubTableDescDecl(TsOtGPOSContext);

/* ========================================================================= */

struct TsOtChainPosRule_
{
    TsUInt16 backtrackGlyphCount;
    TsOtArrayOf(TsOtGlyphID) backtrack;
    TsUInt16 inputGlyphCount;
    TsOtArrayOf(TsOtGlyphID) input;
    TsUInt16 lookaheadGlyphCount;
    TsOtArrayOf(TsOtGlyphID) lookAhead;
    TsUInt16 posCount;
    TsOtArrayOf(TsOtPosLookupRecord) posLookupRecord;
};

TsOtTypedef(TsOtChainPosRule);

struct TsOtChainPosRuleSet_
{
    TsUInt16 chainPosRuleCount;
    TsOtOffsetP(TsOtChainPosRule) chainPosRule;
};

TsOtTypedef(TsOtChainPosRuleSet);

struct TsOtChainPosClassRule_
{
    TsUInt16 backtrackGlyphCount;
    TsOtArrayOf(TsUInt16) backtrack;
    TsUInt16 inputGlyphCount;
    TsOtArrayOf(TsUInt16) input;
    TsUInt16 lookaheadGlyphCount;
    TsOtArrayOf(TsUInt16) lookAhead;
    TsUInt16 posCount;
    TsOtArrayOf(TsOtPosLookupRecord) posLookupRecord;
};

TsOtTypedef(TsOtChainPosClassRule);

struct TsOtChainPosClassSet_
{
    TsUInt16 chainPosClassRuleCnt;
    TsOtOffsetP(TsOtChainPosClassRule) chainPosClassRule;
};

TsOtTypedef(TsOtChainPosClassSet);

/* ========================================================================= */

typedef struct
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 chainPosRuleSetCount;
    TsOtOffsetP(TsOtChainPosRuleSet) chainPosRuleSet;
} TsOtGPOSChainingFmt1;

typedef struct
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsOtOffsetS(TsOtClassDef) backtrackClassDef;
    TsOtOffsetS(TsOtClassDef) inputClassDef;
    TsOtOffsetS(TsOtClassDef) lookaheadClassDef;
    TsUInt16 chainPosClassSetCnt;
    TsOtOffsetM(TsOtChainPosClassSet) chainPosClassSet; /* offset mayBe NULL */
} TsOtGPOSChainingFmt2;

typedef struct
{
    TsUInt16 backtrackGlyphCount;
    TsOtOffsetP(TsOtCoverage) backtrackCoverage;
    TsUInt16 inputGlyphCount;
    TsOtOffsetP(TsOtCoverage) inputCoverage;
    TsUInt16 lookaheadGlyphCount;
    TsOtOffsetP(TsOtCoverage) lookaheadCoverage;
    TsUInt16 posCount;
    TsOtArrayOf(TsOtPosLookupRecord) posLookupRecord;
} TsOtGPOSChainingFmt3;

struct TsOtGPOSChaining_
{
    TsUInt16 format;
    union
    {
        TsOtGPOSChainingFmt1 f1;
        TsOtGPOSChainingFmt2 f2;
        TsOtGPOSChainingFmt3 f3;
    } u;
};

TsOtTypedef(TsOtGPOSChaining);

TsOtSubTableDescDecl(TsOtGPOSChaining);

/* ========================================================================= */

struct TsOtGPOSExtension_
{
    TsUInt16 format;                        /* documented as a USHORT */
    TsUInt16 extensionLookupType;           /* documented as a USHORT */
#ifdef OT_MALLOC_TABLE_MODEL
    void *extensionOffset;                /* documented as a ULONG  */
#else
    TsUInt32 extensionOffset;
#endif
};

TsOtTypedef(TsOtGPOSExtension);

TsOtSubTableDescDecl(TsOtGPOSExtension);

/* ========================================================================= */

/* TS_CONST TsOtSubTableDesc gposSTDmap[10]; */

static TsOtSubTableDesc *
TsOtGPOS_initGPOSstd(TsOtSubTableDesc *gposSTDmap, int index)
{
    switch (index)
    {
    default:
    case 0:
        TsOtSubTableDescInitNull(gposSTDmap);
        break;
    case 1:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSSingle);
        break;
    case 2:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSPair);
        break;
    case 3:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSCursive);
        break;
    case 4:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSMarkBase);
        break;
    case 5:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSMarkLig);
        break;
    case 6:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSMarkMark);
        break;
    case 7:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSContext);
        break;
    case 8:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSChaining);
        break;
    case 9:
        TsOtSubTableDescInit(gposSTDmap,TsOtGPOSExtension);
        break;
    }
    return gposSTDmap;
}

static TsOtSubTableDesc *
TsOtGPOS_initGPOSstdMap(TsOtSubTableDesc gposSTDmap[])
{
    TsOtSubTableDescInitNull((&gposSTDmap[0]));

    TsOtSubTableDescInit((&gposSTDmap[1]),TsOtGPOSSingle);
    TsOtSubTableDescInit((&gposSTDmap[2]),TsOtGPOSPair);
    TsOtSubTableDescInit((&gposSTDmap[3]),TsOtGPOSCursive);
    TsOtSubTableDescInit((&gposSTDmap[4]),TsOtGPOSMarkBase);
    TsOtSubTableDescInit((&gposSTDmap[5]),TsOtGPOSMarkLig);
    TsOtSubTableDescInit((&gposSTDmap[6]),TsOtGPOSMarkMark);
    TsOtSubTableDescInit((&gposSTDmap[7]),TsOtGPOSContext);
    TsOtSubTableDescInit((&gposSTDmap[8]),TsOtGPOSChaining);
    TsOtSubTableDescInit((&gposSTDmap[9]),TsOtGPOSExtension);

    return gposSTDmap;
}

/* ========================================================================= */

TsOtHeader(TsOtGPOSHeader) *
TsOtGPOSHeader_new(TsOtGPOSTable *b, TsMemMgr *memMgr)
{
    TsOtSubTableDesc gposSTDmap[10];

    return(TsOtGTYPHeader_new(b, memMgr, TsOtGPOS_initGPOSstdMap(gposSTDmap), 10));
}

/*lint -esym(749, TsOtVF_VALFMTMASK) */
/*lint -esym(749, TsOtVF_RESERVED) */
typedef enum
{
    TsOtVF_XPLACEMENT = 0x0001,
    TsOtVF_YPLACEMENT = 0x0002,
    TsOtVF_XADVANCE   = 0x0004,
    TsOtVF_YADVANCE   = 0x0008,
    TsOtVF_XPLADEVICE = 0x0010,
    TsOtVF_YPLADEVICE = 0x0020,
    TsOtVF_XADVDEVICE = 0x0040,
    TsOtVF_YADVDEVICE = 0x0080,
    TsOtVF_VALFMTMASK = 0x00FF,
    TsOtVF_RESERVED   = 0xF000
} TsOtValueFormat;

/*lint -e{655} suppress "bit-wise operation uses (compatible) enum's" */
static TsUInt8 *
TsOtValueRecord_init(TsOtValueRecord *h,
                     TsUInt8 *begin, TsUInt8 *b, TS_CONST TsUInt16 *valueFormat)
{
    TsOtValueFormat format;
    format = (TsOtValueFormat)*valueFormat;
    if ((format & TsOtVF_XPLACEMENT) != 0)
    {
        h->xPlacement = (TsInt16)TS_COPYW(b);
    }
    else h->xPlacement = 0;

    if ((format & TsOtVF_YPLACEMENT) != 0)
    {
        h->yPlacement = (TsInt16)TS_COPYW(b);
    }
    else h->yPlacement = 0;

    if ((format & TsOtVF_XADVANCE) != 0)
    {
        h->xAdvance = (TsInt16)TS_COPYW(b);
    }
    else h->xAdvance = 0;

    if ((format & TsOtVF_YADVANCE) != 0)
    {
        h->yAdvance = (TsInt16)TS_COPYW(b);
    }
    else h->yAdvance = 0;

    h->xPlaDevice = TsOtOffsetVNULL;
    if ((format & TsOtVF_XPLADEVICE) != 0)
    {
        TsOtOffset xPlaDevice;
        xPlaDevice = TS_COPYW(b);
        h->xPlaDevice = TsOtNewOffsetObject(TsOtDeviceTable, begin, xPlaDevice);
    }
    h->yPlaDevice = TsOtOffsetVNULL;
    if ((format & TsOtVF_YPLADEVICE) != 0)
    {
        TsOtOffset yPlaDevice;
        yPlaDevice = TS_COPYW(b);
        h->yPlaDevice = TsOtNewOffsetObject(TsOtDeviceTable, begin, yPlaDevice);
    }
    h->xAdvDevice = TsOtOffsetVNULL;
    if ((format & TsOtVF_XADVDEVICE) != 0)
    {
        TsOtOffset xAdvDevice;
        xAdvDevice = TS_COPYW(b);
        h->xAdvDevice = TsOtNewOffsetObject(TsOtDeviceTable, begin, xAdvDevice);
    }
    h->yAdvDevice = TsOtOffsetVNULL;
    if ((format & TsOtVF_YADVDEVICE) != 0)
    {
        TsOtOffset yAdvDevice;
        yAdvDevice = TS_COPYW(b);
        h->yAdvDevice = TsOtNewOffsetObject(TsOtDeviceTable, begin, yAdvDevice);
    }
    return(b);
}

struct TsOtValueRecordInfo_
{
    TsInt16 xPlacement;     /* design units */
    TsInt16 yPlacement;     /* design units */
    TsInt16 xAdvance;       /* design units */
    TsInt16 yAdvance;       /* design units */

    TsInt32 xPlaPix;        /* pixels */
    TsInt32 yPlaPix;        /* pixels */
    TsInt32 xAdvPix;        /* pixels */
    TsInt32 yAdvPix;        /* pixels */
};

typedef struct TsOtValueRecordInfo_ TsOtValueRecordInfo;

/*lint -e{655} suppress "bit-wise operation uses (compatible) enum's" */
static void
TsOtValueRecord_getObj(TS_CONST TsOtValueRecord *h TsOtOptArg(TsUInt8 *begin),
                       TsUInt16 valueFormat, TsOtValueRecordInfo *info,
                       TS_CONST TsOtScaledFont *scaledFont, TsUInt16 gid)
{
    TsOtValueFormat format;
    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;

    format = (TsOtValueFormat)valueFormat;

    info->xPlacement = ((format & TsOtVF_XPLACEMENT) != 0) ? h->xPlacement : 0;
    info->yPlacement = ((format & TsOtVF_YPLACEMENT) != 0) ? h->yPlacement : 0;

    info->xAdvance = ((format & TsOtVF_XADVANCE) != 0) ? h->xAdvance : 0;
    info->yAdvance = ((format & TsOtVF_YADVANCE) != 0) ? h->yAdvance : 0;

    if (!TsOtScaledFont_getGPOSscale(scaledFont, gid, &du, &matrix, &xppm, &yppm))
    {
        return;
    }
    {
        TsFixed xp, yp;

        TsOtScaledFont_designUnits2pixels(scaledFont,
                                       ((TsUInt32)(du)<<16), &matrix,
                                       info->xPlacement, info->yPlacement,
                                       &xp, &yp);
        info->xPlaPix = TsFixed_round(xp);
        info->yPlaPix = TsFixed_round(yp);

        TsOtScaledFont_designUnits2pixels(scaledFont,
                                       ((TsUInt32)(du)<<16), &matrix,
                                       info->xAdvance, info->yAdvance,
                                       &xp, &yp);
        info->xAdvPix = TsFixed_round(xp);
        info->yAdvPix = TsFixed_round(yp);
    }

    {
        TsFixed xsize, ysize;
        TsUInt16 xppem, yppem;

        xsize = xppm;
        ysize = yppm;

        xppem = (TsUInt16)TsFixed_round(xsize);
        yppem = (TsUInt16)TsFixed_round(ysize);

        if (((format & TsOtVF_XPLADEVICE) != 0) && (h->xPlaDevice != 0))
        {
            TsInt16 adjust;    /* pixels */
            adjust = TsOtDeviceTable_get(TsOtOffsetVRef(h->xPlaDevice), xppem);
            info->xPlaPix += adjust;
        }
        if (((format & TsOtVF_YPLADEVICE) != 0) && (h->yPlaDevice != 0))
        {
            TsInt16 adjust;    /* pixels */
            adjust = TsOtDeviceTable_get(TsOtOffsetVRef(h->yPlaDevice), yppem);
            info->yPlaPix += adjust;
        }
        if (((format & TsOtVF_XADVDEVICE) != 0) && (h->xAdvDevice != 0))
        {
            TsInt16 adjust;    /* pixels */
            adjust = TsOtDeviceTable_get(TsOtOffsetVRef(h->xAdvDevice), xppem);
            info->xAdvPix += adjust;
        }
        if (((format & TsOtVF_YADVDEVICE) != 0) && (h->yAdvDevice != 0))
        {
            TsInt16 adjust;    /* pixels */
            adjust = TsOtDeviceTable_get(TsOtOffsetVRef(h->yAdvDevice), yppem);
            info->yAdvPix += adjust;
        }
    }
}

static void
TsOtValueRecord_applyObj(TS_CONST TsOtValueRecord *h TsOtOptArg(TsUInt8 *begin),
                         TsUInt16 valueFormat, TS_CONST TsOtWordBlockIter *iter)
{
    TsOtValueRecordInfo info;

    TsOtValueRecord_getObj(h TsOtOptArg(begin),
                           valueFormat, &info, &iter->scaledFont, TsOtWordBlockIter_getGlyphID(iter));

#ifdef TS_OT_DEBUG
    if((valueFormat & 0x0001) != 0)
    {
        TS_OT_TRACE(("xPlac: %d ",info.xPlacement));
    }
    else if((valueFormat & 0x0002) != 0)
    {
        TS_OT_TRACE(("yPlac: %d ",info.yPlacement));
    }
    else if((valueFormat & 0x0004) != 0)
    {
        TS_OT_TRACE(("xAdv: %d ",info.xAdvance));
    }
    else if((valueFormat & 0x0008) != 0)
    {
        TS_OT_TRACE(("yAdv: %d ",info.yAdvance));
    }
#endif

    if ((info.xPlaPix != 0) || (info.yPlaPix != 0))
    {
        TsPoint point;
        point.x = info.xPlaPix;
        point.y = info.yPlaPix;
        TsOtWordBlockIter_setPosition(iter, &point);
    }
    if ((info.xAdvPix != 0) || (info.yAdvPix != 0))
    {
        TsPoint point;
        point.x = info.xAdvPix;
        point.y = info.yAdvPix;
        TsOtWordBlockIter_setAdvance(iter, &point);
    }
}

static void
TsOtValueRecord_apply(TsOtBTableRef(TsOtValueRecord),
                      TsUInt16 valueFormat, TS_CONST TsOtWordBlockIter *iter)
{
    TsOtInitialize1(TsOtValueRecord, &valueFormat);

    TsOtValueRecord_applyObj(h TsOtOptArg(begin), valueFormat, iter);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtValueRecord_done(TsOtValueRecord *h, TsUInt16 *valueFormat)
{
    TsOtValueFormat format;
    format = *valueFormat;

    if ((format & TsOtVF_XPLADEVICE) != 0)
    {
        if (h->xPlaDevice != NULL)
        {
            TsOtDeviceTable_delete(h->xPlaDevice);
        }
    }
    if ((format & TsOtVF_YPLADEVICE) != 0)
    {
        if (h->yPlaDevice != NULL)
        {
            TsOtDeviceTable_delete(h->yPlaDevice);
        }
    }
    if ((format & TsOtVF_XADVDEVICE) != 0)
    {
        if (h->xAdvDevice != NULL)
        {
            TsOtDeviceTable_delete(h->xAdvDevice);
        }
    }
    if ((format & TsOtVF_YADVDEVICE) != 0)
    {
        if (h->yAdvDevice != NULL)
        {
            TsOtDeviceTable_delete(h->yAdvDevice);
        }
    }
}
#endif

#ifndef OT_MALLOC_TABLE_MODEL
/*lint -e{655} suppress "bit-wise operation uses (compatible) enum's" */
static TsLength
TsOtValueRecord_byteSize(TsUInt16 valueFormat)
{
    TsOtValueFormat format;
    TsLength size;
    format = (TsOtValueFormat)valueFormat;
    size = 0;

    if ((format & TsOtVF_XPLACEMENT) != 0) size += 2;
    if ((format & TsOtVF_YPLACEMENT) != 0) size += 2;
    if ((format & TsOtVF_XADVANCE)   != 0) size += 2;
    if ((format & TsOtVF_YADVANCE)   != 0) size += 2;
    if ((format & TsOtVF_XPLADEVICE) != 0) size += 2;
    if ((format & TsOtVF_YPLADEVICE) != 0) size += 2;
    if ((format & TsOtVF_XADVDEVICE) != 0) size += 2;
    if ((format & TsOtVF_YADVDEVICE) != 0) size += 2;
    return(size);
}
#endif

static TsUInt8 *
TsOtGPOSSingle_init(TsOtGPOSSingle *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;

    begin = b;

    h->format = TS_COPYW(b);
    coverage = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, coverage);
    h->valueFormat = TS_COPYW(b);
    switch(h->format)
    {
    case 1:
        b = TsOtValueRecord_init(&h->u.f1.value, begin, b, &h->valueFormat);
        break;
    case 2:
        h->u.f2.valueCount = TS_COPYW(b);
        h->u.f2.value = TsOtBNewArray1(TsOtValueRecord, begin, b,
                                      h->u.f2.valueCount,
                                      TsOtValueRecord_byteSize(h->valueFormat),
                                      &h->valueFormat);
        break;
    default:
        TS_OT_MALFORMED_TABLE("TsOtGPOSSingle_init", "Unknown GPOS single format");
        break;
    }
    return(b);
}

/*lint -e{818} suppress "Pointer parameter 'Symbol' (Location) could be declared ptr to const" */
static TsOtSubTableResult
TsOtGPOSSingle_apply(TsOtTableRef(TsOtGPOSSingle), TsOtWordBlockIter *iter,
                     TsOtTable(TsOtLookupList) *llist)
{
    TsOtSubTableResult res;
    TsOtGlyphID gid;
    TsUInt16 covIndex;

    TsOtBeInitialize(TsOtGPOSSingle);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */

    gid = TsOtWordBlockIter_getGlyphID(iter);

    if (!TsOtCoverage_contains(TsOtOffsetSRef(h->coverage), gid, &covIndex))
    {
        return(TsOtSTR_NOMATCH);
    }
    res = TsOtSTR_LOCATED;

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
#endif

    switch(h->format)
    {
    case 1:
        if (h->valueFormat != 0)
        {
            TS_OT_TRACE(("Rule matched: (Glyph-Based)  GID: %d -> ",gid ));
            TsOtValueRecord_applyObj(TsOtObjectARef(h->u.f1.value)
                                     TsOtOptArg(begin),
                                     h->valueFormat, iter);
            TS_OT_TRACE(("\n"));
        }
        break;
    case 2:
        if (h->valueFormat != 0)
        {
            TS_OT_TRACE(("Rule matched: (Glyph-Based) GID: %d -> ",gid));
            TsOtValueRecord_apply(
                   TsOtArrayOfRef(h->u.f2.value, covIndex,
                                  TsOtValueRecord_byteSize(h->valueFormat))
                                  TsOtOptArg(begin),
                                  h->valueFormat, iter);
            TS_OT_TRACE(("\n"));
        }
        break;
    default:
        break;
    }
    return(res);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSSingle_done(TsOtGPOSSingle *h)
{
    TsOtCoverage_done(&h->coverage);
    switch(h->format)
    {
    case 1:
        TsOtValueRecord_done(&h->u.f1.value, &h->valueFormat);
        break;
    case 2:
        TsOtDeleteArray1(h->u.f2.value, TsOtValueRecord,
                         h->u.f2.valueCount,
                         &h->valueFormat);
        break;
    default:
        break;
    }
}
#endif

#ifndef OT_MALLOC_TABLE_MODEL
static TsLength
TsOtPairValueRecord_byteSize(TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsLength size;
    size  = 2;
    size += TsOtValueRecord_byteSize(valueFormat1);
    size += TsOtValueRecord_byteSize(valueFormat2);
    return(size);
}
#endif

static TsUInt8 *
TsOtPairValueRecord_init(TsOtPairValueRecord *h, TsUInt8 *begin, TsUInt8 *b,
                         TS_CONST TsUInt16 *valueFormat1, TS_CONST TsUInt16 *valueFormat2)
{
    h->secondGlyph = TS_COPYW(b);
    b = TsOtValueRecord_init(&h->value1, begin, b, valueFormat1);
    b = TsOtValueRecord_init(&h->value2, begin, b, valueFormat2);
    return(b);
}

static TsBool
TsOtPairValueRecord_isGlyphID(TsOtBTableRef(TsOtPairValueRecord),
                              TsUInt16 valueFormat1, TsUInt16 valueFormat2,
                              TsOtGlyphID gid2)
{
    TsOtInitialize2(TsOtPairValueRecord, &valueFormat1, &valueFormat2);

    TsOtUnusedBeginParam;

    return((TsBool)(h->secondGlyph == gid2));
}

static void
TsOtPairValueRecord_apply(TsOtBTableRef(TsOtPairValueRecord),
                          TsOtWordBlockIter *iter,
                          TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsOtInitialize2(TsOtPairValueRecord, &valueFormat1, &valueFormat2);

    if (valueFormat1 != 0)
    {
        TS_OT_TRACE(("GID: %d  ",iter->currGID));
        TsOtValueRecord_applyObj(TsOtObjectARef(h->value1) TsOtOptArg(begin),
                                 valueFormat1, iter);
    }
    if (valueFormat2 != 0)
    {
        TsOtWordBlockIter_next(iter);
        TS_OT_TRACE(("GID: %d  ",iter->currGID));

        TsOtValueRecord_applyObj(TsOtObjectARef(h->value2) TsOtOptArg(begin),
                                 valueFormat2, iter);
    }
#ifdef TS_OT_DEBUG
    if(valueFormat1 == 0 && valueFormat2 == 0)
    {
        TS_OT_TRACE(("Both Value Format 0"));
    }
#endif
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtPairValueRecord_done(TsOtPairValueRecord *h,
                         TsUInt16 *valueFormat1, TsUInt16 *valueFormat2)
{
    TsOtValueRecord_done(&h->value1, valueFormat1);
    TsOtValueRecord_done(&h->value2, valueFormat2);
}
#endif

static TsUInt8 *
TsOtPairSet_init(TsOtPairSet *h, TsUInt8 *begin, TsUInt8 *b,
                 TS_CONST TsUInt16 *valueFormat1, TS_CONST TsUInt16 *valueFormat2)
{
    h->pairValueCount = TS_COPYW(b);
    h->pairValueRecord = TsOtBNewArray2(TsOtPairValueRecord, begin, b,
                                       h->pairValueCount,
                                       TsOtPairValueRecord_byteSize(*valueFormat1, *valueFormat2),
                                       valueFormat1, valueFormat2);
    return(b);
}

static TsOtSubTableResult
TsOtPairSet_apply(TsOtBTableRef(TsOtPairSet),
                  TsOtWordBlockIter *iter, TsOtGlyphID gid2,
                  TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsIndex i;

    TsOtInitialize2(TsOtPairSet, &valueFormat1, &valueFormat2);

    for (i = 0; i < h->pairValueCount; i++)
    {
        if (TsOtPairValueRecord_isGlyphID(
            TsOtArrayOfRef(h->pairValueRecord, i,
                      TsOtPairValueRecord_byteSize(valueFormat1, valueFormat2))
                                          TsOtOptArg(begin),
                                          valueFormat1, valueFormat2,
                                          gid2))
        {
#ifdef TS_OT_DEBUG
            if(iter->tabCount == 0)
                print_word(iter);
            print_tabs(iter->tabCount);
            TS_OT_TRACE(("Rule matched: (Glyph-Based) Pair(%d,%d) ",iter->currGID,gid2));
#endif
            TsOtPairValueRecord_apply(
                 TsOtArrayOfRef(h->pairValueRecord, i,
                      TsOtPairValueRecord_byteSize(valueFormat1, valueFormat2))
                                      TsOtOptArg(begin), iter,
                                      valueFormat1, valueFormat2);
            TS_OT_TRACE(("\n"));
            return(TsOtSTR_LOCATED);
        }
    }
    return(TsOtSTR_NOMATCH);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtPairSet_done(TsOtPairSet *h,
                 TsUInt16 *valueFormat1, TsUInt16 *valueFormat2)
{
    TsOtDeleteArray2(h->pairValueRecord, TsOtPairValueRecord,
                     h->pairValueCount,
                     valueFormat1, valueFormat2);
}
#endif

#ifndef OT_MALLOC_TABLE_MODEL
static TsLength
TsOtClass2Record_byteSize(TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsLength size;
    size = 0;
    size += TsOtValueRecord_byteSize(valueFormat1);
    size += TsOtValueRecord_byteSize(valueFormat2);
    return(size);
}
#endif

static TsUInt8 *
TsOtClass2Record_init(TsOtClass2Record *h, TsUInt8 *begin, TsUInt8 *b,
                      TS_CONST TsUInt16 *valueFormat1, TS_CONST TsUInt16 *valueFormat2)
{
    b = TsOtValueRecord_init(&h->value1, begin, b, valueFormat1);
    b = TsOtValueRecord_init(&h->value2, begin, b, valueFormat2);
    return(b);
}

static void
TsOtClass2Record_apply(TsOtBTableRef(TsOtClass2Record),
                       TsOtWordBlockIter *iter,
                       TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsOtInitialize2(TsOtClass2Record, &valueFormat1, &valueFormat2);

    if (valueFormat1 != 0)
    {
        TS_OT_TRACE(("GID: %d  ",iter->currGID));
        TsOtValueRecord_applyObj(TsOtObjectARef(h->value1) TsOtOptArg(begin),
                                 valueFormat1, iter);
    }
    if (valueFormat2 != 0)
    {
        TsOtWordBlockIter_next(iter);

        TS_OT_TRACE(("GID: %d  ",iter->currGID));
        TsOtValueRecord_applyObj(TsOtObjectARef(h->value2) TsOtOptArg(begin),
                                 valueFormat2, iter);
    }
#ifdef TS_OT_DEBUG
    if((valueFormat1 == 0) && (valueFormat2 == 0))
    {
        TS_OT_TRACE(("Both Value Formats 0"));
    }
#endif
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtClass2Record_done(TsOtClass2Record *h,
                      TsUInt16 *valueFormat1, TsUInt16 *valueFormat2)
{
    TsOtValueRecord_done(&h->value1, valueFormat1);
    TsOtValueRecord_done(&h->value2, valueFormat2);
}
#endif

#ifndef OT_MALLOC_TABLE_MODEL
static TsLength
TsOtClass1Record_byteSize(TsUInt16 class2Count,
                          TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsLength size;
    size = class2Count * TsOtClass2Record_byteSize(valueFormat1, valueFormat2);
    return(size);
}
#endif

static TsUInt8 *
TsOtClass1Record_init(TsOtClass1Record *h, TsUInt8 *begin, TsUInt8 *b,
                      TS_CONST TsUInt16 *class2Count,
                      TS_CONST TsUInt16 *valueFormat1, TS_CONST TsUInt16 *valueFormat2)
{
    h->class2Record = TsOtBNewArray2(TsOtClass2Record, begin, b, *class2Count,
                                    TsOtClass2Record_byteSize(*valueFormat1, *valueFormat2),
                                    valueFormat1, valueFormat2);
    return(b);
}

static TsOtSubTableResult
TsOtClass1Record_apply(TsOtBTableRef(TsOtClass1Record),
                       TsOtWordBlockIter *iter, TsUInt16 theClass,
                       TsUInt16 class2Count,
                       TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsOtInitialize3(TsOtClass1Record, &class2Count,
                    &valueFormat1, &valueFormat2);

    TsOtClass2Record_apply(
         TsOtArrayOfRef(h->class2Record, theClass,
                        TsOtClass2Record_byteSize(valueFormat1, valueFormat2))
                           TsOtOptArg(begin),
                           iter,
                           valueFormat1, valueFormat2);

    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtClass1Record_done(TsOtClass1Record *h, TsUInt16 *class2Count,
                      TsUInt16 *valueFormat1, TsUInt16 *valueFormat2)
{
    TsOtDeleteArray2(h->class2Record, TsOtClass2Record, *class2Count,
                     valueFormat1, valueFormat2);
}

static TsOtAnchor *
TsOtAnchor_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtAnchor);

    return(h);
}

static void
TsOtAnchor_delete(TsOtAnchor *h)
{
    TsOtAnchor_done(h);

    TS_SET_MEMSTR(NULL, "TsOtAnchor_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

static TsUInt8 *
TsOtAnchor_init(TsOtAnchor *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    h->xCoordinate = (TsInt16)TS_COPYW(b);
    h->yCoordinate = (TsInt16)TS_COPYW(b);
    switch (h->format)
    {
    case 1:
        break;
    case 2:
        h->u.f2.anchorPoint = TS_COPYW(b);
        break;
    case 3:
        offset = TS_COPYW(b);
        h->u.f3.xDeviceTable = TsOtNewOffsetObject(TsOtDeviceTable, begin, offset);
        offset = TS_COPYW(b);
        h->u.f3.yDeviceTable = TsOtNewOffsetObject(TsOtDeviceTable, begin, offset);
        break;
    default:
        TS_OT_MALFORMED_TABLE("TsOtAnchor_init", "Unknown anchor format");
        break;
    }
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtAnchor_done(TsOtAnchor *h)
{
    switch (h->format)
    {
    case 1:
        break;
    case 2:
        break;
    case 3:
        if (h->u.f3.xDeviceTable != NULL)
        {
            TsOtDeviceTable_delete(h->u.f3.xDeviceTable);
        }
        if (h->u.f3.yDeviceTable != NULL)
        {
            TsOtDeviceTable_delete(h->u.f3.yDeviceTable);
        }
        break;
    default:
        break;
    }
}
#endif

struct TsOtAnchorPoint_
{
    TsInt16 XCoordinate;    /* design units */
    TsInt16 YCoordinate;    /* design units */

    TsInt32 XPixels;    /* pixels */
    TsInt32 YPixels;    /* pixels */
};

TsOtTypedef(TsOtAnchorPoint);

static void
TsOtAnchor_get(TsOtTableRef(TsOtAnchor), TsOtAnchorPoint *info,
               TS_CONST TsOtScaledFont *scaledFont, TsOtGlyphID gid)
{
    /*
        Converting FUnits to pixels
        Values in the em square are converted to values in the pixel
        coordinate system by multiplying them by a scale. This scale is:
            pointSize * resolution / (72 points per inch * units_per_em).
        where pointSize is the size at which the glyph is to be displayed,
        and resolution is the resolution of the output device. The 72 in
        the denominator reflects the number of points per inch.
        For example, assume that a glyph feature is 550 FUnits in length
        on a 72 dpi screen at 18 point. There are 2048 units per em.
        The following calculation reveals that the feature is 4.83 pixels long.
            550 * (18 * 72) / (72 * 2048) = 4.83
     */
    /*
        Displaying type on a particular device at a specific point size
        yields an effective resolution measured in pixels per em (ppem).
        The formula for calculating pixels per em is:
            ppem    = pointSize * dpi / 72
                    = (pixels per inch) * (inches per pica point) * (pica points per em)
                    = dpi * (1/72) * pointSize
        On a 300 dpi laser printer, a 12 point glyph would have 12*300/72 or
        50 ppem. On a typesetter with 2400 dpi, it would have 12*2400/72 or
        400 ppem. On a VGA, a 12 point glyph would have 12*96/72 or 16 ppem.
        Similarly, the ppem for a 12 point character on a 72 dpi device would
        be 12*72/72, or 12. This last calculation points to a useful rule of
        thumb: on any 72 dpi device, points and pixels per em are equal.
        Note, however, that in traditional typography an inch contains
        72.2752 points (rather than 72); that is, one point equals .013836
        inches.
        If you know the ppem, the formula to convert between FUnits and pixel
        space coordinates is:
            pixel_coordinate = em_coordinate * ppem / upem
        An em_coordinate position of (1024, 0) would yield a device_pixels
        coordinate of (6, 0), given  2048 units per em and 12 pixels per em.
     */
    /*
        ICU:
            deviceScale = (display_resolution_dpi / 72 [points_per_inch])
                        = pixels_per_point
            format 1:
                ((((XCoord * pointsize) / UnitsPerEm) * deviceScaleX) * UnitsPerEm) / pointsize
                ((((YCoord * pointsize) / UnitsPerEm) * deviceScaleY) * UnitsPerEm) / pointsize
              same as:
                return(XCoord * deviceScaleX)   [ Funits * pixels_per_point ]
                return(YCoord * deviceScaleY)

            format 2:
                if cannot get glyph point -- same as "format 1"
                else assuming point is returned in display pixels then
                    return is same units as "format 1", Funit-pixels/point

            format 3:
                device table returns adjustment in pixels
                return(toFUnit_pixels_per_point(toPixels(XCoord) + adjustment))
                return(toFUnit_pixels_per_point(toPixels(YCoord) + adjustment))

            ultimate return is array of pixel advance and position adjustments.
     */
    TsFixed xp, yp;
    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;

    TsOtBeInitialize(TsOtAnchor);

    info->XCoordinate = h->xCoordinate;     /* design units */
    info->YCoordinate = h->yCoordinate;     /* design units */

    if (!TsOtScaledFont_getGPOSscale(scaledFont, gid, &du, &matrix, &xppm, &yppm))
    {
        return;
    }
    TsOtScaledFont_designUnits2pixels(scaledFont,
                                      ((TsUInt32)(du)<<16), &matrix,
                                      h->xCoordinate, h->yCoordinate,
                                      &xp, &yp);
    info->XPixels = TsFixed_round(xp);
    info->YPixels = TsFixed_round(yp);
    TS_OT_TRACE(("AnchorFormat: %d  ",h->format));
    switch (h->format)
    {
    case 1:
        break;
    case 2:
        {
            TsFixed26_6 x, y;

            if (!TsOtScaledFont_getGPOSpoint(scaledFont, gid,
                                             h->u.f2.anchorPoint, &x, &y))
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("ERROR -- CAN'T getGPOSpoint!\n"));
#endif
            }
            else
            {
                info->XPixels = TS_OT_FIXED26_6_ASYMMETRIC_ROUND_HALF_UP(x);
                info->YPixels = TS_OT_FIXED26_6_ASYMMETRIC_ROUND_HALF_UP(y);
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("getGPOSpoint x, y %d, %d\n", info->XPixels, info->YPixels));
#endif
            }
        }
        TS_OT_TRACE(("AnchorPoint: %d ", h->u.f2.anchorPoint));
        break;
    case 3:
        {
            if (h->u.f3.xDeviceTable != 0)
            {
                TsFixed xsize;
                TsUInt16 xppem;
                TsInt16 xAdjust;    /* pixels */
                xsize = xppm;
                xppem = (TsUInt16)TsFixed_round(xsize);
                xAdjust = TsOtDeviceTable_get(TsOtOffsetVRef(h->u.f3.xDeviceTable), xppem);
                info->XPixels = info->XPixels + xAdjust;
            }
            if (h->u.f3.yDeviceTable != 0)
            {
                TsFixed ysize;
                TsUInt16 yppem;
                TsInt16 yAdjust;    /* pixels */
                ysize = yppm;
                yppem = (TsUInt16)TsFixed_round(ysize);
                yAdjust = TsOtDeviceTable_get(TsOtOffsetVRef(h->u.f3.yDeviceTable), yppem);
                info->YPixels = info->YPixels + yAdjust;
            }
        }
        break;
    default:
        break;
    }
}

static TsUInt8 *
TsOtGPOSPair_init(TsOtGPOSPair *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, offset);
    h->valueFormat1 = TS_COPYW(b);
    h->valueFormat2 = TS_COPYW(b);
    switch (h->format)
    {
    case 1:
        h->u.f1.pairSetCount = TS_COPYW(b);
        h->u.f1.pairSet = TsOtNewOffsetArray2(TsOtPairSet, begin, b,
                                          h->u.f1.pairSetCount,
                                          &h->valueFormat1, &h->valueFormat2);
        break;
    case 2:
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.classDef1, begin, offset);
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.classDef2, begin, offset);
        h->u.f2.class1Count = TS_COPYW(b);
        h->u.f2.class2Count = TS_COPYW(b);
        h->u.f2.class1Record = TsOtBNewArray3(TsOtClass1Record, begin, b,
                                         h->u.f2.class1Count,
                                         TsOtClass1Record_byteSize(h->u.f2.class2Count,
                                         h->valueFormat1, h->valueFormat2),
                                         &h->u.f2.class2Count,
                                         &h->valueFormat1, &h->valueFormat2);
        break;
    default:
        TS_OT_MALFORMED_TABLE("TsOtGPOSPair_init", "GPOS pair unknown format");
        break;
    }
    return(b);
}

static TsOtSubTableResult
TsOtGPOSPair_apply(TsOtTableRef(TsOtGPOSPair),
                   TsOtWordBlockIter *iter, TsOtTable(TsOtLookupList) *llist)
{
    TsOtSubTableResult res;
    TsOtGlyphID gid1, gid2;
    TsUInt16 covIndex;

    TsOtBeInitialize(TsOtGPOSPair);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */

    res = TsOtSTR_NOMATCH;

    gid1 = TsOtWordBlockIter_getGlyphID(iter);

    if (!TsOtCoverage_contains(TsOtOffsetSRef(h->coverage), gid1, &covIndex))
    {
        return(TsOtSTR_NOMATCH);
    }
    if (!TsOtWordBlockIter_next(iter))
    {
        return(TsOtSTR_NOMATCH);
    }
    gid2 = TsOtWordBlockIter_getGlyphID(iter);
    if (!TsOtWordBlockIter_prev(iter))
    {
        return(TsOtSTR_NOMATCH);
    }

    switch (h->format)
    {
    case 1:
        res = TsOtPairSet_apply(TsOtOffsetPRef(h->u.f1.pairSet, covIndex)
                                TsOtOptArg(begin), iter, gid2,
                                h->valueFormat1, h->valueFormat2);
        break;
    case 2:
        {
            TsUInt16 theClass1, theClass2;

            theClass1 = TsOtClassDef_get(TsOtOffsetSRef(h->u.f2.classDef1),
                                         gid1);
            theClass2 = TsOtClassDef_get(TsOtOffsetSRef(h->u.f2.classDef2),
                                         gid2);

#ifdef TS_OT_DEBUG
            if(iter->tabCount == 0)
                print_word(iter);
            print_tabs(iter->tabCount);
            TS_OT_TRACE(("Rule matched: (Class-Based) Pair(%d,%d) Class1: c%d Class2: c%d ",gid1, gid2, theClass1, theClass2));
#endif
            res = TsOtClass1Record_apply(
                         TsOtArrayOfRef(h->u.f2.class1Record, theClass1,
                                 TsOtClass1Record_byteSize(h->u.f2.class2Count,
                                                           h->valueFormat1,
                                                           h->valueFormat2))
                                         TsOtOptArg(begin),
                                         iter, theClass2,
                                         h->u.f2.class2Count,
                                         h->valueFormat1, h->valueFormat2);
#ifdef TS_OT_DEBUG
            TS_OT_TRACE(("\n"));
#endif
         }
        break;
    default:
        break;
    }
    return(res);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSPair_done(TsOtGPOSPair *h)
{
    TsOtCoverage_done(&h->coverage);
    switch (h->format)
    {
    case 1:
        TsOtDeleteArray2(h->u.f1.pairSet, TsOtPairSet, h->u.f1.pairSetCount,
                         &h->valueFormat1, &h->valueFormat2);
        break;
    case 2:
        TsOtClassDef_done(&h->u.f2.classDef1);
        TsOtClassDef_done(&h->u.f2.classDef2);
        TsOtDeleteArray3(h->u.f2.class1Record, TsOtClass1Record,
                         h->u.f2.class1Count, &h->u.f2.class2Count,
                         &h->valueFormat1, &h->valueFormat2);
        break;
    default:
        break;
    }
}
#endif

static TsUInt8 *
TsOtEntryExitRecord_init(TsOtEntryExitRecord *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    offset = TS_COPYW(b);
    h->entryAnchor = TsOtNewOffsetObject(TsOtAnchor, begin, offset);
    offset = TS_COPYW(b);
    h->exitAnchor = TsOtNewOffsetObject(TsOtAnchor, begin, offset);
    return(b);
}

static TsOtTable(TsOtAnchor) *
TsOtEntryExitRecord_getEntry(TsOtBTableRef(TsOtEntryExitRecord))
{
    TsOtInitialize(TsOtEntryExitRecord);

    if (h->entryAnchor != 0)
    {
        return(TsOtOffsetVRef(h->entryAnchor));
    }
    else return(NULL);
}

static TsOtTable(TsOtAnchor) *
TsOtEntryExitRecord_getExit(TsOtBTableRef(TsOtEntryExitRecord))
{
    TsOtInitialize(TsOtEntryExitRecord);

    if (h->exitAnchor != 0)
    {
        return(TsOtOffsetVRef(h->exitAnchor));
    }
    else return(NULL);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtEntryExitRecord_done(TsOtEntryExitRecord *h)
{
    if (h->entryAnchor != NULL)
    {
        TsOtAnchor_delete(h->entryAnchor);
    }
    if (h->exitAnchor != NULL)
    {
        TsOtAnchor_delete(h->exitAnchor);
    }
}
#endif

static TsUInt8 *
TsOtGPOSCursive_init(TsOtGPOSCursive *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, offset);
    h->entryExitCount = TS_COPYW(b);
    h->entryExitRecord = TsOtNewArray(TsOtEntryExitRecord,
                                      begin, b, h->entryExitCount);
    return(b);
}

static TsOtSubTableResult
TsOtGPOSCursive_apply(TsOtTableRef(TsOtGPOSCursive), TsOtWordBlockIter *iter,
                      TsOtTable(TsOtLookupList) *llist)
{
    TsOtGlyphID gidCurrent, gidAdjacent;
    TsUInt16 covIndexCurrent, covIndexAdjacent;
    TsOtWordBlockIterState saveState;
    TsBool isR2L, gotAdjacent;

    TsOtBeInitialize(TsOtGPOSCursive);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */

    gidCurrent = TsOtWordBlockIter_getGlyphID(iter);

    if (!TsOtCoverage_contains(TsOtOffsetSRef(h->coverage),
                               gidCurrent, &covIndexCurrent))
    {
        return(TsOtSTR_NOMATCH);
    }
    saveState = TsOtWordBlockIter_getState(iter);

/*
  ----------------------
  | Cursive attachment |
  ----------------------

  r2lFlag willBidi relative process
  ------- -------- ----------------
     0        0      curr-2-prev
     0        1                 (tough -- display order pos relative to next)
     1        0                 (tough -- display order pos relative to next)
     1        1      curr-2-next
*/

    isR2L = ((iter->lookupFlags & TsOtLF_RIGHTTOLEFT) != 0) ? TRUE : FALSE;

    if (isR2L)
    {
        gotAdjacent = TsOtWordBlockIter_next(iter);
    }
    else
    {
        gotAdjacent = TsOtWordBlockIter_prev(iter);
    }
    if (gotAdjacent)
    {
        TsIndex indexDiff;
#ifdef TS_OT_DEBUG
        TsBool entryExitFlag = 0;
#endif
        TS_CONST TsOtScaledFont *scaledFontAdjacent;

        gidAdjacent = TsOtWordBlockIter_getGlyphID(iter);
        scaledFontAdjacent = &iter->scaledFont;

        indexDiff = TsOtWordBlockIter_getState(iter).i - saveState.i;

        TsOtWordBlockIter_setState(iter, saveState);

        if (TsOtCoverage_contains(TsOtOffsetSRef(h->coverage),
                                  gidAdjacent, &covIndexAdjacent))
        {
            TsOtTable(TsOtAnchor) *anchorAdjacent;
            TsOtTable(TsOtAnchor) *anchorCurrent;

            switch(h->format)
            {
            case 1:
                if (isR2L)
                {
                    anchorAdjacent =
                    TsOtEntryExitRecord_getEntry(TsOtArrayOfRef(h->entryExitRecord,
                                                                covIndexAdjacent,
                                                                TsOtSizeOf(TsOtEntryExitRecord))
                                                 TsOtOptArg(begin));

                    anchorCurrent =
                    TsOtEntryExitRecord_getExit(TsOtArrayOfRef(h->entryExitRecord,
                                                               covIndexCurrent,
                                                               TsOtSizeOf(TsOtEntryExitRecord))
                                                TsOtOptArg(begin));
#ifdef TS_OT_DEBUG
                    entryExitFlag=1;
#endif
                }
                else
                {
                    anchorAdjacent =
                    TsOtEntryExitRecord_getExit(TsOtArrayOfRef(h->entryExitRecord,
                                                               covIndexAdjacent,
                                                               TsOtSizeOf(TsOtEntryExitRecord))
                                                TsOtOptArg(begin));

                    anchorCurrent =
                    TsOtEntryExitRecord_getEntry(TsOtArrayOfRef(h->entryExitRecord,
                                                                covIndexCurrent,
                                                                TsOtSizeOf(TsOtEntryExitRecord))
                                                 TsOtOptArg(begin));
                }
                if ((anchorAdjacent != NULL) && (anchorCurrent != NULL))
                {
                    TsOtAnchorPoint anchorPointAdjacent;
                    TsOtAnchorPoint anchorPointCurrent;
#ifdef TS_OT_DEBUG
                    if(iter->tabCount == 0)
                        print_word(iter);
                    print_tabs(iter->tabCount);
                    TS_OT_TRACE(("Rule Matched:\tAdjacent GID: %d ",gidAdjacent));
#endif

                    TsOtAnchor_get(anchorAdjacent, &anchorPointAdjacent,
                                   scaledFontAdjacent, gidAdjacent);

#ifdef TS_OT_DEBUG
                    if(entryExitFlag == 1)
                    {
                        TS_OT_TRACE(("EntryAnchor: (%d,%d)\n",anchorPointAdjacent.XCoordinate, anchorPointAdjacent.YCoordinate));
                    }
                    else
                    {
                        TS_OT_TRACE(("ExitAnchor: (%d,%d)\n",anchorPointAdjacent.XCoordinate, anchorPointAdjacent.YCoordinate));
                    }
                    print_tabs(iter->tabCount);
                    TS_OT_TRACE(("\t\tCurrent  GID: %d ",gidCurrent));
#endif

                    TsOtAnchor_get(anchorCurrent, &anchorPointCurrent,
                                   &iter->scaledFont, gidCurrent);

#ifdef TS_OT_DEBUG
                    if(entryExitFlag == 1)
                    {
                        TS_OT_TRACE(("ExitAnchor: (%d,%d)\n",anchorPointCurrent.XCoordinate, anchorPointCurrent.YCoordinate));
                    }
                    else
                    {
                        TS_OT_TRACE(("EntryAnchor: (%d,%d)\n",anchorPointCurrent.XCoordinate, anchorPointCurrent.YCoordinate));
                    }
#endif

                    {
                        TsPoint point;
#ifdef TS_OT_DEBUG_VERBOSE
                        TS_OT_TRACE(("connected index %d\n", indexDiff));
                        TS_OT_TRACE(("anchorPointAdjacent xcoord, ycoord, xpix, ypix %d, %d, %d, %d\n", anchorPointAdjacent.XCoordinate, anchorPointAdjacent.YCoordinate, anchorPointAdjacent.XPixels, anchorPointAdjacent.YPixels));
                        TS_OT_TRACE(("anchorPointCurrent xcoord, ycoord, xpix, ypix %d, %d, %d, %d\n", anchorPointCurrent.XCoordinate, anchorPointCurrent.YCoordinate, anchorPointCurrent.XPixels, anchorPointCurrent.YPixels));
#endif
                        point.x = anchorPointAdjacent.XPixels - anchorPointCurrent.XPixels;
                        point.y = anchorPointAdjacent.YPixels - anchorPointCurrent.YPixels;

                        TsOtWordBlockIter_setConnected(iter, indexDiff);
#ifdef TS_OT_DEBUG_VERBOSE
                        TS_OT_TRACE(("set position %d, %d\n\n", point.x, point.y));
#endif
                        TsOtWordBlockIter_setPosition(iter, &point);
                    }
                }
                break;
            default:
                break;
            }
        }
    }
    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSCursive_done(TsOtGPOSCursive *h)
{
    TsOtCoverage_done(&h->coverage);
    switch(h->format)
    {
    case 1:
        TsOtDeleteArray(h->entryExitRecord, TsOtEntryExitRecord,
                        h->entryExitCount);
        break;
    default:
        break;
    }
}
#endif

static TsUInt8 *
TsOtMarkRecord_init(TsOtMarkRecord *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    h->theClass = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtAnchor, h->markAnchor, begin, offset);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtMarkRecord_done(TsOtMarkRecord *h)
{
    TsOtAnchor_done(&h->markAnchor);
}
#endif

static TsUInt16
TsOtMarkRecord_getClass(TsOtTableRef(TsOtMarkRecord))
{
    TsOtInitialize(TsOtMarkRecord);
    return(h->theClass);
}

static TsOtTable(TsOtAnchor) *
TsOtMarkRecord_getAnchor(TsOtBTableRef(TsOtMarkRecord))
{
    TsOtInitialize(TsOtMarkRecord);
    return(TsOtOffsetSRef(h->markAnchor));
}

static TsUInt8 *
TsOtMarkArray_init(TsOtMarkArray *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->markCount = TS_COPYW(b);
    h->markRecord = TsOtNewArray(TsOtMarkRecord, begin, b, h->markCount);

    return(b);
}

#ifdef OT_NOT_USED
static TsOtMarkArray *
TsOtMarkArray_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtMarkArray);

    return(h);
}
#endif

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtMarkArray_done(TsOtMarkArray *h)
{
    TsOtDeleteArray(h->markRecord, TsOtMarkRecord, h->markCount);
}
#endif

#ifdef OT_NOT_USED
static void
TsOtMarkArray_delete(TsOtMarkArray *h)
{
    TsOtMarkArray_done(h);
    TS_SET_MEMSTR(NULL, "TsOtMarkArray_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

static TsOtTable(TsOtMarkRecord) *
TsOtMarkArray_get(TsOtTableRef(TsOtMarkArray), TsUInt16 index)
{
    TsOtInitialize(TsOtMarkArray);
    if (index < h->markCount)
    {
        return(TsOtArrayOfRef(h->markRecord, index, TsOtSizeOf(TsOtMarkRecord)));
    }
    else return(NULL);
}

#ifndef OT_MALLOC_TABLE_MODEL
static TsLength
TsOtBaseRecord_byteSize(TsUInt16 classCount)
{
    return(classCount * 2);
}
#endif

static TsUInt8 *
TsOtBaseRecord_init(TsOtBaseRecord *h,
                    TsUInt8 *begin, TsUInt8 *b, TS_CONST TsUInt16 *classCountp)
{
    h->baseAnchor = TsOtNewOffsetArray(TsOtAnchor, begin, b, *classCountp);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtBaseRecord_done(TsOtBaseRecord *h, TsUInt16 *classCountp)
{
    TsOtDeleteArray(h->baseAnchor, TsOtAnchor, *classCountp);
}
#endif

static TsOtTable(TsOtAnchor) *
TsOtBaseRecord_get(TsOtBTableRef(TsOtBaseRecord), TsUInt16 index
                   TsOtOptArg(TsUInt16 classCount))
{
    TsOtInitialize1(TsOtBaseRecord, &classCount);
    return(TsOtOffsetPRef(h->baseAnchor, index));
}

static TsUInt8 *
TsOtBaseArray_init(TsOtBaseArray *h, TsUInt8 *begin, TsUInt8 *b,
                   TS_CONST TsUInt16 *classCountp)
{
    h->baseCount = TS_COPYW(b);
    h->baseRecord = TsOtBNewArray1(TsOtBaseRecord,
                                  begin, b, h->baseCount,
                                  TsOtBaseRecord_byteSize(*classCountp),
                                  classCountp);
    return(b);
}

#ifdef OT_NOT_USED
static TsOtBaseArray *
TsOtBaseArray_new(TsUInt8 *b, TsUInt16 *classCountp)
{
    TsOtBeginNew1(TsOtBaseArray, classCountp);

    return(h);
}
#endif

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtBaseArray_done(TsOtBaseArray *h, TsUInt16 *classCountp)
{
    TsOtDeleteArray1(h->baseRecord, TsOtBaseRecord,
                     h->baseCount, classCountp);
}
#endif

#ifdef OT_NOT_USED
static void
TsOtBaseArray_delete(TsOtBaseArray *h, TsUInt16 *classCountp)
{
    TsOtBaseArray_done(h, classCountp);
    TS_SET_MEMSTR(NULL, "TsOtBaseArray_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

static TsOtTable(TsOtBaseRecord) *
TsOtBaseArray_get(TsOtTableRef(TsOtBaseArray),
                  TsUInt16 index TsOtOptArg(TsUInt16 classCount))
{
    TsOtBeInitialize1(TsOtBaseArray, &classCount);
#ifndef OT_MALLOC_TABLE_MODEL
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
#endif
    if (index < h->baseCount)
    {
        return(TsOtArrayOfRef(h->baseRecord, index,
                              TsOtBaseRecord_byteSize(classCount)));
    }
    else return(NULL);
}

static TsUInt8 *
TsOtGPOSMarkBase_init(TsOtGPOSMarkBase *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->markCoverage, begin, offset);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->baseCoverage, begin, offset);
    h->classCount = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtMarkArray, h->markArray, begin, offset);
    offset = TS_COPYW(b);
    TsOtOffsetObject1(TsOtBaseArray, h->baseArray,
                      begin, offset, &h->classCount);
    return(b);
}

static TsBool
Ts_GetPrevBaseGlyphID(TsOtWordBlockIter *iter,
                      TsOtGlyphID *baseGid,
                      TsUInt16 flags,
                      TsUInt16 *compIndex, TsIndex *indexDiff)
{
    TsBool gotPrev;
    TsOtWordBlockIterState saveState;
    TsUInt16 saveFlags;

    saveState = TsOtWordBlockIter_getState(iter);
    saveFlags = TsOtWordBlockIter_getFlags(iter);

    TsOtWordBlockIter_setFlags(iter, flags);

    gotPrev = TsOtWordBlockIter_prev_CountNOPs(iter, compIndex);
    if (gotPrev)
    {
        *baseGid = TsOtWordBlockIter_getGlyphID(iter);

        if (indexDiff != NULL)
        {
            *indexDiff = TsOtWordBlockIter_getState(iter).i - saveState.i;
        }
    }
    TsOtWordBlockIter_setState(iter, saveState);
    TsOtWordBlockIter_setFlags(iter, saveFlags);

    return(gotPrev);
}

static TsOtSubTableResult
TsOtGPOSMarkBase_apply(TsOtTableRef(TsOtGPOSMarkBase),
                       TsOtWordBlockIter *iter,
                       TsOtTable(TsOtLookupList) *llist)
{
    TsOtSubTableResult res;
    TsOtGlyphID markGid;
    TsUInt16 markCovInd;

    TsOtBeInitialize(TsOtGPOSMarkBase);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */

    res = TsOtSTR_NOMATCH;

    markGid = TsOtWordBlockIter_getGlyphID(iter);
#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("TsOtGPOSMarkBase_apply (mark gid %5d)\n", markGid));
#endif
    if (TsOtCoverage_contains(TsOtOffsetSRef(h->markCoverage), markGid, &markCovInd))
    {
        TsOtGlyphID baseGid;
        TsIndex indexDiff;

                /* preceeding base glyph ? */
        if (Ts_GetPrevBaseGlyphID(iter, &baseGid,
                                  (TsOtLF_IGNOREMARKS),
                                  NULL, &indexDiff))
        {
            TsUInt16 baseCovInd;
#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGPOSMarkBase_apply (base gid %5d)\n", baseGid));
#endif
            if (TsOtCoverage_contains(TsOtOffsetSRef(h->baseCoverage), baseGid, &baseCovInd))
            {
                TsOtTable(TsOtMarkRecord) *markRecord;
                TsOtTable(TsOtBaseRecord) *baseRecord;

                markRecord = TsOtMarkArray_get(TsOtOffsetSRef(h->markArray), markCovInd);
                baseRecord = TsOtBaseArray_get(TsOtOffsetSRef(h->baseArray), baseCovInd TsOtOptArg(h->classCount));

                if ((markRecord != NULL) && (baseRecord != NULL))   /* properly formed tables ? */
                {
                    TsUInt16 markClass;

                    markClass = TsOtMarkRecord_getClass(markRecord);

                    if (markClass < h->classCount) /* proper tables ? */
                    {
                        TsOtTable(TsOtAnchor) *markAnchor;
                        TsOtTable(TsOtAnchor) *baseAnchor;

                        markAnchor = TsOtMarkRecord_getAnchor(markRecord TsOtOptArg(TsOtOffsetSRef(h->markArray)));
                        baseAnchor = TsOtBaseRecord_get(baseRecord TsOtOptArg(TsOtOffsetSRef(h->baseArray)), markClass TsOtOptArg(h->classCount));
                        {
                            TsOtAnchorPoint markInfo;
                            TsOtAnchorPoint baseInfo;
#ifdef TS_OT_DEBUG
                            if(iter->tabCount == 0)
                                print_word(iter);
                            print_tabs(iter->tabCount);
                            TS_OT_TRACE(("Rule Matched:\t(Glyph Based) Mark GID: %d Mark Class: %d ", markGid, markClass));
#endif
                            TsOtAnchor_get(markAnchor, &markInfo,
                                           &iter->scaledFont, markGid);
#ifdef TS_OT_DEBUG
                            TS_OT_TRACE(("Mark Anchor Point: (%d, %d)\n", markInfo.XCoordinate, markInfo.YCoordinate));
                            print_tabs(iter->tabCount);
                            TS_OT_TRACE(("\t\tBase GID: %d ", baseGid));
#endif
                            TsOtAnchor_get(baseAnchor, &baseInfo,
                                           &iter->scaledFont, baseGid);
#ifdef TS_OT_DEBUG
                            TS_OT_TRACE(("Base Anchor Point: (%d, %d)\n", baseInfo.XCoordinate, baseInfo.YCoordinate));
#endif
                            {
                                TsPoint point;
#ifdef TS_OT_DEBUG_VERBOSE
                                TS_OT_TRACE(("baseInfo xcoord, ycoord, xpix, ypix %d, %d, %d, %d\n", baseInfo.XCoordinate, baseInfo.YCoordinate, baseInfo.XPixels, baseInfo.YPixels));
                                TS_OT_TRACE(("markInfo xcoord, ycoord, xpix, ypix %d, %d, %d, %d\n", markInfo.XCoordinate, markInfo.YCoordinate, markInfo.XPixels, markInfo.YPixels));
#endif
                                point.x = baseInfo.XPixels - markInfo.XPixels;
                                point.y = baseInfo.YPixels - markInfo.YPixels;

                                TsOtWordBlockIter_setCombining(iter,
                                                               indexDiff);
                                TsOtWordBlockIter_setPosition(iter, &point);
                            }
                        }

                        res = TsOtSTR_LOCATED;
                    }
                }
            }
        }
    }
    return(res);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSMarkBase_done(TsOtGPOSMarkBase *h)
{
    TsOtCoverage_done(&h->markCoverage);
    TsOtCoverage_done(&h->baseCoverage);
    TsOtMarkArray_done(&h->markArray);
    TsOtBaseArray_done(&h->baseArray, &h->classCount);
}
#endif

#ifndef OT_MALLOC_TABLE_MODEL
static TsLength
TsOtComponentRecord_byteSize(TsUInt16 classCount)
{
    return(classCount * 2);
}
#endif

static TsUInt8 *
TsOtComponentRecord_init(TsOtComponentRecord *h,
                       TsUInt8 *begin, TsUInt8 *b, TS_CONST TsUInt16 *classCountp)
{
    h->ligatureAnchor = TsOtNewOffsetVector(TsOtAnchor,
                                            begin, b, *classCountp);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtComponentRecord_done(TsOtComponentRecord *h, TsUInt16 *classCountp)
{
    TsOtDeleteVector(h->ligatureAnchor, TsOtAnchor, *classCountp);
}
#endif

static TsOtTable(TsOtAnchor) *
TsOtComponentRecord_get(TsOtBTableRef(TsOtComponentRecord), TsUInt16 index
                        TsOtOptArg(TsUInt16 classCount))
{
    TsOtInitialize1(TsOtComponentRecord, &classCount);
    TsOtCheckInitPtr
    if (TsOtOffsetMVal(h->ligatureAnchor, index) != 0)
        return(TsOtOffsetMRef(h->ligatureAnchor, index));
    else return(NULL);
}

static TsUInt8 *
TsOtLigatureAttach_init(TsOtLigatureAttach *h,
                        TsUInt8 *begin, TsUInt8 *b, TS_CONST TsUInt16 *classCountp)
{
    begin = b;
    h->componentCount = TS_COPYW(b);
    h->componentRecord = TsOtBNewArray1(TsOtComponentRecord, begin, b,
                                       h->componentCount,
                                       TsOtComponentRecord_byteSize(*classCountp),
                                       classCountp);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLigatureAttach_done(TsOtLigatureAttach *h, TsUInt16 *classCountp)
{
    TsOtDeleteArray1(h->componentRecord, TsOtComponentRecord,
                     h->componentCount, classCountp);
}
#endif

static TsOtTable(TsOtComponentRecord) *
TsOtLigatureAttach_get(TsOtTableRef(TsOtLigatureAttach),
                       TsUInt16 index TsOtOptArg(TsUInt16 classCount))
{
    TsOtBeInitialize1(TsOtLigatureAttach, &classCount);

#ifndef OT_MALLOC_TABLE_MODEL
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
#endif
    if (index < h->componentCount)
    {
        return(TsOtArrayOfRef(h->componentRecord, index,
                              TsOtComponentRecord_byteSize(classCount)));
    }
    return(NULL);
}

/*lint -esym(715, classCountp) */
static TsUInt8 *
TsOtLigatureArray_init(TsOtLigatureArray *h, TsUInt8 *begin, TsUInt8 *b,
                       TsUInt16 *classCountp)
{
    h->ligatureCount = TS_COPYW(b);
    h->ligatureAttach = TsOtNewOffsetArray1(TsOtLigatureAttach, begin, b,
                                            h->ligatureCount, classCountp);
    return(b);
}
/*lint +esym(715, classCountp) */

#ifdef OT_NOT_USED
static TsOtLigatureArray *
TsOtLigatureArray_new(TsUInt8 *b, TsUInt16 *classCountp)
{
    TsOtBeginNew1(TsOtLigatureArray, classCountp);

    return(h);
}
#endif

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLigatureArray_done(TsOtLigatureArray *h, TsUInt16 *classCountp)
{
    TsOtDeleteArray1(h->ligatureAttach, TsOtLigatureAttach,
                     h->ligatureCount, classCountp);
}
#endif

static TsOtTable(TsOtLigatureAttach) *
TsOtLigatureArray_get(TsOtTableRef(TsOtLigatureArray), TsUInt16 index
                      TsOtOptArg(TsUInt16 classCount))
{
    TsOtBeInitialize1(TsOtLigatureArray, &classCount);

    if (index < h->ligatureCount)
    {
        return(TsOtOffsetPRef(h->ligatureAttach, index));
    }
    else return(NULL);
}

static TsUInt8 *
TsOtGPOSMarkLig_init(TsOtGPOSMarkLig *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->markCoverage, begin, offset);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->ligatureCoverage, begin, offset);
    h->classCount = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtMarkArray, h->markArray, begin, offset);
    offset = TS_COPYW(b);
    TsOtOffsetObject1(TsOtLigatureArray, h->ligatureArray,
                      begin, offset, &h->classCount);
    return(b);
}

static TsOtSubTableResult
TsOtGPOSMarkLig_apply(TsOtTableRef(TsOtGPOSMarkLig),
                      TsOtWordBlockIter *iter,
                      TsOtTable(TsOtLookupList) *llist)
{
    TsOtSubTableResult res;
    TsOtGlyphID markGid;
    TsUInt16 markCovInd;

    TsOtBeInitialize(TsOtGPOSMarkLig);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */

    res = TsOtSTR_NOMATCH;

    markGid = TsOtWordBlockIter_getGlyphID(iter);

    if (TsOtCoverage_contains(TsOtOffsetSRef(h->markCoverage), markGid, &markCovInd))
    {
        TsOtGlyphID ligGid;
        TsUInt16 componentIndex;
        TsIndex indexDiff;

                /* preceeding lig glyph ? */
        if (Ts_GetPrevBaseGlyphID(iter, &ligGid,
                                  (TsOtLF_IGNOREMARKS),
                                  &componentIndex, &indexDiff))
        {
            TsUInt16 ligCovInd;

            if (TsOtCoverage_contains(TsOtOffsetSRef(h->ligatureCoverage), ligGid, &ligCovInd))
            {
                TsOtTable(TsOtMarkRecord) *markRecord;
                TsOtTable(TsOtLigatureAttach) *ligAttach;
                TsOtTable(TsOtComponentRecord) *compRecord;

                markRecord = TsOtMarkArray_get(TsOtOffsetSRef(h->markArray),
                                               markCovInd);
                ligAttach = TsOtLigatureArray_get(TsOtOffsetSRef(h->ligatureArray),
                                                  ligCovInd
                                                  TsOtOptArg(h->classCount));
                compRecord = NULL;
                if (ligAttach != NULL)
                {
                    compRecord = TsOtLigatureAttach_get(ligAttach,
                                                        componentIndex
                                                        TsOtOptArg(h->classCount));
                }
                if ((markRecord != NULL) && (compRecord != NULL))   /* properly formed tables ? */
                {
                    TsUInt16 markClass;

                    markClass = TsOtMarkRecord_getClass(markRecord);

                    if (markClass < h->classCount) /* proper tables ? */
                    {
                        TsOtTable(TsOtAnchor) *markAnchor;
                        TsOtTable(TsOtAnchor) *ligAnchor;

                        markAnchor = TsOtMarkRecord_getAnchor(markRecord
                                                              TsOtOptArg(TsOtOffsetSRef(h->markArray)));
                        ligAnchor = TsOtComponentRecord_get(compRecord
                                                            TsOtOptArg(ligAttach),
                                                            markClass
                                                            TsOtOptArg(h->classCount));
                        if (ligAnchor != NULL)
                        {
                            TsOtAnchorPoint markInfo;
                            TsOtAnchorPoint ligInfo;
#ifdef TS_OT_DEBUG
                            if(iter->tabCount == 0)
                                print_word(iter);
                            print_tabs(iter->tabCount);
                            TS_OT_TRACE(("Rule Matched:\t(Glyph Based)  Mark GID: %d Mark Class: %d ",markGid, markClass));
#endif
                            TsOtAnchor_get(markAnchor, &markInfo,
                                           &iter->scaledFont, markGid);
#ifdef TS_OT_DEBUG
                            TS_OT_TRACE(("Mark Anchor Point: (%d, %d)\n", markInfo.XCoordinate, markInfo.YCoordinate));
                            print_tabs(iter->tabCount);
                            TS_OT_TRACE(("\t\tLigature GID: %d ComponentIndex: %d ", ligGid, componentIndex));
#endif
                            TsOtAnchor_get(ligAnchor, &ligInfo,
                                           &iter->scaledFont, ligGid);
#ifdef TS_OT_DEBUG
                            TS_OT_TRACE(("Ligature Anchor Point: (%d, %d)\n",ligInfo.XCoordinate, ligInfo.YCoordinate));
#endif
                            {
                                TsPoint point;
#ifdef TS_OT_DEBUG_VERBOSE
                                TS_OT_TRACE(("ligInfo xcoord, ycoord, xpix, ypix %d, %d, %d, %d\n", ligInfo.XCoordinate, ligInfo.YCoordinate, ligInfo.XPixels, ligInfo.YPixels));
                                TS_OT_TRACE(("markInfo xcoord, ycoord, xpix, ypix %d, %d, %d, %d\n", markInfo.XCoordinate, markInfo.YCoordinate, markInfo.XPixels, markInfo.YPixels));
#endif
                                point.x = ligInfo.XPixels - markInfo.XPixels;
                                point.y = ligInfo.YPixels - markInfo.YPixels;

                                TsOtWordBlockIter_setCombining(iter,
                                                               indexDiff);
                                TsOtWordBlockIter_setPosition(iter, &point);
                            }
                        }

                        res = TsOtSTR_LOCATED;
                    }
                }
            }
        }
    }
    return(res);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSMarkLig_done(TsOtGPOSMarkLig *h)
{
    TsOtCoverage_done(&h->markCoverage);
    TsOtCoverage_done(&h->ligatureCoverage);
    TsOtMarkArray_done(&h->markArray);
    TsOtLigatureArray_done(&h->ligatureArray, &h->classCount);
}
#endif

#ifndef OT_MALLOC_TABLE_MODEL
static TsLength
TsOtMark2Record_byteSize(TsUInt16 classCount)
{
    return(classCount * 2);
}
#endif

static TsUInt8 *
TsOtMark2Record_init(TsOtMark2Record *h,
                     TsUInt8 *begin, TsUInt8 *b, TS_CONST TsUInt16 *classCountp)
{
    h->mark2Anchor = TsOtNewOffsetArray(TsOtAnchor, begin, b, *classCountp);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtMark2Record_done(TsOtMark2Record *h, TsUInt16 *classCountp)
{
    TsOtDeleteArray(h->mark2Anchor, TsOtAnchor, *classCountp);
}
#endif

static TsOtTable(TsOtAnchor) *
TsOtMark2Record_get(TsOtBTableRef(TsOtMark2Record), TsUInt16 index
                   TsOtOptArg(TsUInt16 classCount))
{
    TsOtInitialize1(TsOtMark2Record, &classCount);
    return(TsOtOffsetPRef(h->mark2Anchor, index));
}

static TsUInt8 *
TsOtMark2Array_init(TsOtMark2Array *h, TsUInt8 *begin, TsUInt8 *b,
                    TS_CONST TsUInt16 *classCountp)
{
    h->mark2Count = TS_COPYW(b);
    h->mark2Record = TsOtBNewArray1(TsOtMark2Record,
                                   begin, b, h->mark2Count,
                                   TsOtMark2Record_byteSize(*classCountp),
                                   classCountp);
    return(b);
}

#ifdef OT_NOT_USED
static TsOtMark2Array *
TsOtMark2Array_new(TsUInt8 *b, TsUInt16 *classCountp)
{
    TsOtBeginNew1(TsOtMark2Array, classCountp);

    return(h);
}
#endif

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtMark2Array_done(TsOtMark2Array *h, TsUInt16 *classCountp)
{
    TsOtDeleteArray1(h->mark2Record, TsOtMark2Record,
                     h->mark2Count, classCountp);
}
#endif

#ifdef OT_NOT_USED
static void
TsOtMark2Array_delete(TsOtMark2Array *h, TsUInt16 *classCountp)
{
    TsOtMark2Array_done(h, classCountp);
    TS_SET_MEMSTR(NULL, "TsOtMark2Array_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

static TsOtTable(TsOtMark2Record) *
TsOtMark2Array_get(TsOtTableRef(TsOtMark2Array),
                  TsUInt16 index TsOtOptArg(TsUInt16 classCount))
{
    TsOtBeInitialize1(TsOtMark2Array, &classCount);
#ifndef OT_MALLOC_TABLE_MODEL
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
#endif
    if (index < h->mark2Count)
    {
        return(TsOtArrayOfRef(h->mark2Record, index,
                              TsOtMark2Record_byteSize(classCount)));
    }
    else return(NULL);
}

static TsUInt8 *
TsOtGPOSMarkMark_init(TsOtGPOSMarkMark *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->mark1Coverage, begin, offset);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->mark2Coverage, begin, offset);
    h->classCount = TS_COPYW(b);
    offset = TS_COPYW(b);
    TsOtOffsetObject(TsOtMarkArray, h->mark1Array, begin, offset);
    offset = TS_COPYW(b);
    TsOtOffsetObject1(TsOtMark2Array, h->mark2Array,
                      begin, offset, &h->classCount);
    return(b);
}

static TsOtSubTableResult
TsOtGPOSMarkMark_apply(TsOtTableRef(TsOtGPOSMarkMark),
                       TsOtWordBlockIter *iter,
                       TsOtTable(TsOtLookupList) *llist)
{
    TsOtSubTableResult res;
    TsOtGlyphID mark1Gid;
    TsUInt16 mark1CovInd;

    TsOtBeInitialize(TsOtGPOSMarkMark);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */

    res = TsOtSTR_NOMATCH;

    mark1Gid = TsOtWordBlockIter_getGlyphID(iter);
#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("TsOtGPOSMarkMark_apply (mark1 gid %5d)\n", mark1Gid));
#endif
    if (TsOtCoverage_contains(TsOtOffsetSRef(h->mark1Coverage), mark1Gid, &mark1CovInd))
    {
        TsOtGlyphID mark2Gid;
        TsIndex indexDiff;

        /* preceeding mark2 glyph ? */
        TsBool goodToGo;
        {
            TsBool gotPrev;
            TsOtWordBlockIterState saveState;
            saveState = TsOtWordBlockIter_getState(iter);
            gotPrev = TsOtWordBlockIter_prev(iter);
            if (gotPrev)
            {
                mark2Gid = TsOtWordBlockIter_getGlyphID(iter);
                indexDiff = TsOtWordBlockIter_getState(iter).i - saveState.i;
            }
            else
            {
                /* eliminate warning */
                mark2Gid = 0;
                indexDiff = 0;
            }
            TsOtWordBlockIter_setState(iter, saveState);
            goodToGo = gotPrev /* && Is_It_A_Mark ??? */;
        }
        if (goodToGo)
        {
            TsUInt16 mark2CovInd;
#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGPOSMarkMark_apply (mark2 gid %5d)\n", mark2Gid));
#endif
            if (TsOtCoverage_contains(TsOtOffsetSRef(h->mark2Coverage), mark2Gid, &mark2CovInd))
            {
                TsOtTable(TsOtMarkRecord) *mark1Record;
                TsOtTable(TsOtMark2Record) *mark2Record;

                mark1Record = TsOtMarkArray_get(TsOtOffsetSRef(h->mark1Array), mark1CovInd);
                mark2Record = TsOtMark2Array_get(TsOtOffsetSRef(h->mark2Array), mark2CovInd TsOtOptArg(h->classCount));

                if ((mark1Record != NULL) && (mark2Record != NULL))   /* properly formed tables ? */
                {
                    TsUInt16 mark1Class;

                    mark1Class = TsOtMarkRecord_getClass(mark1Record);

                    if (mark1Class < h->classCount) /* proper tables ? */
                    {
                        TsOtTable(TsOtAnchor) *mark1Anchor;
                        TsOtTable(TsOtAnchor) *mark2Anchor;

                        mark1Anchor = TsOtMarkRecord_getAnchor(mark1Record TsOtOptArg(TsOtOffsetSRef(h->mark1Array)));
                        mark2Anchor = TsOtMark2Record_get(mark2Record TsOtOptArg(TsOtOffsetSRef(h->mark2Array)), mark1Class TsOtOptArg(h->classCount));
                        {
                            TsOtAnchorPoint mark1Info;
                            TsOtAnchorPoint mark2Info;
#ifdef TS_OT_DEBUG
                            if(iter->tabCount == 0)
                                print_word(iter);
                            print_tabs(iter->tabCount);
                            TS_OT_TRACE(("Rule Matched:\t(Glyph Based)  Mark1 GID: %d Mark1 Class: %d ",mark1Gid, mark1Class));
#endif
                            TsOtAnchor_get(mark1Anchor, &mark1Info,
                                           &iter->scaledFont, mark1Gid);
#ifdef TS_OT_DEBUG
                            TS_OT_TRACE(("Mark1 Anchor Point: (%d, %d)\n", mark1Info.XCoordinate, mark1Info.YCoordinate));
                            print_tabs(iter->tabCount);
                            TS_OT_TRACE(("\t\tMark2 GID: %d ", mark2Gid));
#endif
                            TsOtAnchor_get(mark2Anchor, &mark2Info,
                                           &iter->scaledFont, mark2Gid);
#ifdef TS_OT_DEBUG
                            TS_OT_TRACE(("Mark2 Anchor Point: (%d, %d)\n",mark2Info.XCoordinate, mark2Info.YCoordinate));
#endif
                            {
                                TsPoint point;
#ifdef TS_OT_DEBUG_VERBOSE
                                TS_OT_TRACE(("mark2Info xcoord, ycoord, xpix, ypix %d, %d, %d, %d\n", mark2Info.XCoordinate, mark2Info.YCoordinate, mark2Info.XPixels, mark2Info.YPixels));
                                TS_OT_TRACE(("mark1Info xcoord, ycoord, xpix, ypix %d, %d, %d, %d\n", mark1Info.XCoordinate, mark1Info.YCoordinate, mark1Info.XPixels, mark1Info.YPixels));
#endif
                                point.x = mark2Info.XPixels - mark1Info.XPixels;
                                point.y = mark2Info.YPixels - mark1Info.YPixels;

                                TsOtWordBlockIter_setCombining(iter,
                                                               indexDiff);
                                TsOtWordBlockIter_setPosition(iter, &point);
                            }
                        }

                        res = TsOtSTR_LOCATED;
                    }
                }
            }
        }
    }
    return(res);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSMarkMark_done(TsOtGPOSMarkMark *h)
{
    TsOtCoverage_done(&h->mark1Coverage);
    TsOtCoverage_done(&h->mark2Coverage);
    TsOtMarkArray_done(&h->mark1Array);
    TsOtMark2Array_done(&h->mark2Array, &h->classCount);
}
#endif

static TsUInt8 *
TsOtPosLookupRecord_init(TsOtPosLookupRecord *h, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
    h->sequenceIndex = TS_COPYW(b);
    h->lookupListIndex = TS_COPYW(b);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtPosLookupRecord_done(TsOtPosLookupRecord *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
}
#endif

static TsResult
TsOtPosLookupRecord_apply(TsOtTableRef(TsOtPosLookupRecord),
                            TsOtWordBlockIter *iter,
                            TsOtTable(TsOtLookupList) *llist)
{
    TsOtTable(TsOtLookup) *lookup;
    TsOtWordBlockIterState saveState;
    TsIndex i;
    TsUInt16 saveFlags;
    TsResult res;
#ifndef OT_MALLOC_TABLE_MODEL
    TsOtSubTableDesc gposSTDmap[10];
#endif

#ifdef TS_OT_DEBUG
    TS_CONST TsChar *lookupTypeNames[] = { "Single Adjustment Positioning", "Pair Adjustment Positioning", "Cursive Attachment Positioning", "MarkToBase Attachment Positioning", "MarkToLigature Attachment Positioning", "MarkToMark Attachment Positioning", "Context Positioning", "Chained Context Positioning", "Extension Positioning" };
#endif

    TsOtInitialize(TsOtPosLookupRecord);
#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("PosLookupRecord_apply\n"));
#endif

#ifdef TS_OT_DEBUG
    iter->tabCount++;
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Applying lookup %d at SequenceIndex: %d\n",h->lookupListIndex,h->sequenceIndex));
#endif

    lookup = TsOtLookupList_get(llist, h->lookupListIndex);
    if (lookup == NULL) return(TS_ERR);

    saveState = TsOtWordBlockIter_getState(iter);
    for (i = 0; i < h->sequenceIndex; i++)
    {
        TsOtWordBlockIter_next(iter);
    }

    saveFlags = TsOtWordBlockIter_getFlags(iter);
    TsOtWordBlockIter_setFlags(iter, TsOtLookup_flags(lookup));

#ifdef TS_OT_DEBUG
    print_tabs(iter->tabCount);
    if(TsOtLookup_type(lookup) == 9)
    {
        TS_OT_TRACE(("Lookup %d (%s) ", h->lookupListIndex, lookupTypeNames[TsOtLookup_type(lookup)-1]));
    }
    else
    {
        TS_OT_TRACE(("Lookup %d (%s) entry\n", h->lookupListIndex, lookupTypeNames[TsOtLookup_type(lookup)-1]));
    }
#endif

    res = TsOtLookup_apply(lookup, iter, llist
                           TsOtOptArg(TsOtGPOS_initGPOSstdMap(gposSTDmap)));
#ifdef TS_OT_DEBUG
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Lookup %d exit\n",h->lookupListIndex));
    iter->tabCount--;
#endif

    TsOtWordBlockIter_setState(iter, saveState);
    TsOtWordBlockIter_setFlags(iter, saveFlags);

    return(res);
}

static TsUInt8 *
TsOtPosRule_init(TsOtPosRule *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->glyphCount = TS_COPYW(b);
    h->posCount = TS_COPYW(b);
    h->input = TsOtNewArray(TsOtGlyphID, begin, b, (h->glyphCount - 1));
    h->posLookupRecord = TsOtNewArray(TsOtPosLookupRecord,
                                      begin, b, h->posCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtPosRule_done(TsOtPosRule *h)
{
    TsOtDeleteArray(h->input, TsOtGlyphID, (h->glyphCount - 1));
    TsOtDeleteArray(h->posLookupRecord, TsOtPosLookupRecord,
                    h->posCount);
}
#endif

static TsBool
TsOtPosRule_match(TsOtTableRef(TsOtPosRule), TsOtWordBlockIter *iter)
{
    TsOtInitialize(TsOtPosRule);

    return(TsOtWordBlockIter_matchNext(iter, h->input,
                                       (TsUInt16)(h->glyphCount - 1)));
}

static void
TsOtPosRule_substitute(TsOtTableRef(TsOtPosRule), TsOtWordBlockIter *iter,
                       TsOtTable(TsOtLookupList) *llist)
{
    TsIndex i;

    TsOtInitialize(TsOtPosRule);
#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Rule matched: (glyph-based) LookupCount: %d Context: %d",h->posCount, iter->currGID));
    for(i=0; i < h->glyphCount-1; i++)
    {
        TS_OT_TRACE((", %d",TsOtArrayOfVal(h->input, i, TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_TRACE(("\n"));
#endif

    for (i = 0; i < h->posCount; i++)
    {
        TsOtPosLookupRecord_apply(
                             TsOtArrayOfRef(h->posLookupRecord, i,
                                            TsOtSizeOf(TsOtPosLookupRecord)),
                                    iter, llist);
    }
}

static TsUInt8 *
TsOtPosRuleSet_init(TsOtPosRuleSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->posRuleCount = TS_COPYW(b);
    h->posRule = TsOtNewOffsetArray(TsOtPosRule, begin, b, h->posRuleCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtPosRuleSet_done(TsOtPosRuleSet *h)
{
    TsOtDeleteArray(h->posRule, TsOtPosRule, h->posRuleCount);
}
#endif

static TsOtTable(TsOtPosRule) *
TsOtPosRuleSet_getPosRule(TsOtTableRef(TsOtPosRuleSet),
                          TsOtWordBlockIter *iter)
{
    TsIndex i;
    TsOtWordBlockIterState saveState;

    TsOtBeInitialize(TsOtPosRuleSet);

    saveState = TsOtWordBlockIter_getState(iter);

    for (i = 0; i < h->posRuleCount; i++)
    {
        if (TsOtPosRule_match(TsOtOffsetPRef(h->posRule, i), iter))
        {
            return(TsOtOffsetPRef(h->posRule, i));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    return(NULL);
}

static TsUInt8 *
TsOtPosClassRule_init(TsOtPosClassRule *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->glyphCount = TS_COPYW(b);
    h->posCount = TS_COPYW(b);
    h->theClass = TsOtNewArray(TsUInt16, begin, b, (h->glyphCount - 1));
    h->posLookupRecord = TsOtNewArray(TsOtPosLookupRecord, begin, b, h->posCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtPosClassRule_done(TsOtPosClassRule *h)
{
    TsOtDeleteArray(h->theClass, TsUInt16, (h->glyphCount - 1));
    TsOtDeleteArray(h->posLookupRecord, TsOtPosLookupRecord,
                    h->posCount);
}
#endif

static TsBool
TsOtPosClassRule_match(TsOtTableRef(TsOtPosClassRule),
                       TsOtTable(TsOtClassDef) *classDef,
                       TsOtWordBlockIter *iter)
{
    TsOtInitialize(TsOtPosClassRule);

    return(TsOtWordBlockIter_classMatchNext(iter, h->theClass,
                                            (TsUInt16)(h->glyphCount - 1),
                                            classDef));
}

static void
TsOtPosClassRule_substitute(TsOtTableRef(TsOtPosClassRule),
                            TsOtWordBlockIter *iter,
                            TsOtTable(TsOtLookupList) *llist)
{
    TsIndex i;
#ifdef TS_OT_DEBUG
    TsOtWordBlockIterState saveState;
#endif
    TsOtInitialize(TsOtPosClassRule);

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    saveState = TsOtWordBlockIter_getState(iter);
    TS_OT_TRACE(("Rule matched: (class-based) LookupCount: %d Context: c%d(g%d)",h->posCount, iter->theClass, iter->currGID)); 
    for(i=0; i<h->glyphCount-1; i++)
    {
        TsOtWordBlockIter_next(iter);
        TS_OT_TRACE((", c%d(g%d)",TsOtArrayOfVal(h->theClass, i, TsOtSizeOf(TsUInt16)),iter->currGID));
    }
    TsOtWordBlockIter_setState(iter, saveState);
    TS_OT_TRACE(("\n")); 
#endif

    for (i = 0; i < h->posCount; i++)
    {
        TsOtPosLookupRecord_apply(
                             TsOtArrayOfRef(h->posLookupRecord, i,
                                            TsOtSizeOf(TsOtPosLookupRecord)),
                                    iter, llist);
    }
}

static TsUInt8 *
TsOtPosClassSet_init(TsOtPosClassSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->posClassRuleCnt = TS_COPYW(b);
    h->posClassRule = TsOtNewOffsetArray(TsOtPosClassRule, begin, b,
                                       h->posClassRuleCnt);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtPosClassSet_done(TsOtPosClassSet *h)
{
    TsOtDeleteArray(h->posClassRule, TsOtPosClassRule, h->posClassRuleCnt);
}
#endif

static TsOtTable(TsOtPosClassRule) *
TsOtPosClassSet_getPosClassRule(TsOtTableRef(TsOtPosClassSet),
                                TsOtTable(TsOtClassDef) *classDef,
                                TsOtWordBlockIter *iter)
{
    TsIndex i;
    TsOtWordBlockIterState saveState;

    TsOtBeInitialize(TsOtPosClassSet);

    saveState = TsOtWordBlockIter_getState(iter);

    for (i = 0; i < h->posClassRuleCnt; i++)
    {
        if (TsOtPosClassRule_match(TsOtOffsetPRef(h->posClassRule, i),
                                   classDef, iter))
        {
            return(TsOtOffsetPRef(h->posClassRule, i));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    return(NULL);
}

static TsUInt8 *
TsOtGPOSContext_init(TsOtGPOSContext *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    switch (h->format)
    {
    case 1:
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtCoverage, h->u.f1.coverage, begin, offset);
        h->u.f1.posRuleSetCount = TS_COPYW(b);
        h->u.f1.posRuleSet = TsOtNewOffsetArray(TsOtPosRuleSet, begin, b,
                                            h->u.f1.posRuleSetCount);
        break;
    case 2:
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtCoverage, h->u.f2.coverage, begin, offset);
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.classDef, begin, offset);
        h->u.f2.posClassSetCnt = TS_COPYW(b);
        h->u.f2.posClassSet = TsOtNewOffsetVector(TsOtPosClassSet, begin, b,
                                              h->u.f2.posClassSetCnt);
        break;
    case 3:
        h->u.f3.glyphCount = TS_COPYW(b);
        h->u.f3.posCount = TS_COPYW(b);
        h->u.f3.coverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                          h->u.f3.glyphCount);
        h->u.f3.posLookupRecord = TsOtNewArray(TsOtPosLookupRecord, begin, b,
                                           h->u.f3.posCount);
        break;
    default:
        TS_MEMSET(&h->u, 0,
                  sizeof(TsOtGPOSContext) - offsetof(TsOtGPOSContext, u));
        break;
    }
    return(b);
}

static TsOtSubTableResult
TsOtGPOSContext_apply(TsOtTableRef(TsOtGPOSContext),
                      TsOtWordBlockIter *iter,
                      TsOtTable(TsOtLookupList) *llist)
{
    TsOtBeInitialize(TsOtGPOSContext);

    switch (h->format)
    {
    case 1:
        {
            TsUInt16 covIndex;
            TsOtGlyphID gid;
            TsOtTable(TsOtPosRule) *sr;
            TsOtWordBlockIterState saveState;

            gid = TsOtWordBlockIter_getGlyphID(iter);
#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGPOSContext_apply fmt 1 (gid %5d)\n", gid));
#endif
            if (!TsOtCoverage_contains(TsOtOffsetSRef(h->u.f1.coverage),
                                       gid, &covIndex))
            {
                return(TsOtSTR_NOMATCH);
            }
            saveState = TsOtWordBlockIter_getState(iter);

            sr = TsOtPosRuleSet_getPosRule(TsOtOffsetPRef(h->u.f1.posRuleSet,
                                                          covIndex),
                                           iter);
            if (sr != NULL)
            {
                TsOtWordBlockIterState nextState;
                TsLength len;

                len = TsOtWordBlockIter_length(iter);

                nextState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setState(iter, saveState);

                TsOtPosRule_substitute(sr, iter, llist);

                nextState.i += (TsOtWordBlockIter_length(iter) - len);

                TsOtWordBlockIter_setState(iter, nextState);
            }
            else
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no subRule\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
        }
        break;
    case 2:
        {
            TsUInt16 covIndex;
            TsOtGlyphID gid;
            TsUInt16 theClass;
            TsOtTable(TsOtPosClassRule) *sr;
            TsOtWordBlockIterState saveState;

            gid = TsOtWordBlockIter_getGlyphID(iter);
#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGPOSContext_apply fmt 2 (gid %5d)\n", gid));
#endif

            if (!TsOtCoverage_contains(TsOtOffsetSRef(h->u.f2.coverage),
                                       gid, &covIndex))
            {
                return(TsOtSTR_NOMATCH);
            }
            theClass = TsOtClassDef_get(TsOtOffsetSRef(h->u.f2.classDef), gid);

            if (TsOtOffsetMVal(h->u.f2.posClassSet, theClass) == 0)
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no posClassSet\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
            saveState = TsOtWordBlockIter_getState(iter);

            sr = TsOtPosClassSet_getPosClassRule(
                                 TsOtOffsetMRef(h->u.f2.posClassSet, theClass),
                                              TsOtOffsetSRef(h->u.f2.classDef),
                                                 iter);
            if (sr != NULL)
            {
                TsOtWordBlockIterState nextState;
                TsLength len;

                len = TsOtWordBlockIter_length(iter);

                nextState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setState(iter, saveState);
#ifdef TS_OT_DEBUG
                iter->theClass = theClass;
#endif
                TsOtPosClassRule_substitute(sr, iter, llist);

                nextState.i += (TsOtWordBlockIter_length(iter) - len);

                TsOtWordBlockIter_setState(iter, nextState);
            }
            else
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no posClassRule\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
        }
        break;
    case 3:
        {
            TsOtWordBlockIterState saveState;
#ifdef TS_OT_DEBUG
            TsOtWordBlockIterState saveState_2;
#endif
            TsIndex i;
            TsBool isAnext;
#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGPOSContext_apply fmt 3\n"));
#endif

            saveState = TsOtWordBlockIter_getState(iter);
            isAnext = TRUE;
            for (i = 0; i < h->u.f3.glyphCount; i++)
            {
                TsOtGlyphID  gid;
                TsUInt16 covInd;
                gid = TsOtWordBlockIter_getGlyphID(iter);
                if (!isAnext ||
                    !TsOtCoverage_contains(TsOtOffsetPRef(h->u.f3.coverage, i),
                                           gid, &covInd))
                {
                    TsOtWordBlockIter_setState(iter, saveState);
                    return(TsOtSTR_NOMATCH);
                }
                isAnext = TsOtWordBlockIter_next(iter);
            }
            TsOtWordBlockIter_setState(iter, saveState);
            
#ifdef TS_OT_DEBUG
            if(iter->tabCount == 0)
                print_word(iter);
            print_tabs(iter->tabCount);
            saveState_2 = TsOtWordBlockIter_getState(iter);
            TS_OT_TRACE(("Rule matched: (coverage-based) LookupCount: %d Context: %d",h->u.f3.posCount, iter->currGID));
            for(i=1; i<h->u.f3.glyphCount; i++)
            {
                TsOtWordBlockIter_next(iter);
                TS_OT_TRACE((", %d",iter->currGID));
            }
            TS_OT_TRACE(("\n"));
            TsOtWordBlockIter_setState(iter, saveState_2);
#endif

            for (i = 0; i < h->u.f3.posCount; i++)
            {
                TsOtPosLookupRecord_apply(
                             TsOtArrayOfRef(h->u.f3.posLookupRecord,
                                            i,
                                            TsOtSizeOf(TsOtPosLookupRecord)),
                                            iter, llist);
            }
        }
        break;
    default:
        break;
    }
    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSContext_done(TsOtGPOSContext *h)
{
    switch (h->format)
    {
    case 1:
        TsOtCoverage_done(&h->u.f1.coverage);
        TsOtDeleteArray(h->u.f1.posRuleSet, TsOtPosRuleSet,
                        h->u.f1.posRuleSetCount);
        break;
    case 2:
        TsOtCoverage_done(&h->u.f2.coverage);
        TsOtClassDef_done(&h->u.f2.classDef);
        TsOtDeleteVector(h->u.f2.posClassSet, TsOtPosClassSet,
                         h->u.f2.posClassSetCnt);
        break;
    case 3:
        TsOtDeleteArray(h->u.f3.coverage, TsOtCoverage,
                        h->u.f3.glyphCount);
        TsOtDeleteArray(h->u.f3.posLookupRecord, TsOtPosLookupRecord,
                        h->u.f3.posCount);
        break;
    default:
        break;
    }
}
#endif

static TsUInt8 *
TsOtChainPosRule_init(TsOtChainPosRule *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->backtrackGlyphCount = TS_COPYW(b);
    h->backtrack = TsOtNewArray(TsOtGlyphID, begin, b, h->backtrackGlyphCount);
    h->inputGlyphCount = TS_COPYW(b);
    h->input = TsOtNewArray(TsOtGlyphID, begin, b, (h->inputGlyphCount -  1));
    h->lookaheadGlyphCount = TS_COPYW(b);
    h->lookAhead = TsOtNewArray(TsOtGlyphID, begin, b, h->lookaheadGlyphCount);
    h->posCount = TS_COPYW(b);
    h->posLookupRecord = TsOtNewArray(TsOtPosLookupRecord, begin, b, h->posCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtChainPosRule_done(TsOtChainPosRule *h)
{
    TsOtDeleteArray(h->backtrack, TsOtGlyphID, h->backtrackGlyphCount);
    TsOtDeleteArray(h->input, TsOtGlyphID, (h->inputGlyphCount - 1));
    TsOtDeleteArray(h->lookAhead, TsOtGlyphID, h->lookaheadGlyphCount);
    TsOtDeleteArray(h->posLookupRecord, TsOtPosLookupRecord,
                    h->posCount);
}
#endif

static TsBool
TsOtChainPosRule_match(TsOtTableRef(TsOtChainPosRule), TsOtWordBlockIter *iter)
{
    TsOtWordBlockIterState saveState, nextState;
    TsBool retVal;

    TsOtInitialize(TsOtChainPosRule);

    saveState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_matchNext(iter, h->input,
                                         (TsUInt16)(h->inputGlyphCount - 1));
    if (!retVal) return(FALSE);

    nextState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_matchNext(iter, h->lookAhead,
                                         (TsUInt16)(h->lookaheadGlyphCount));
    if (!retVal) return(FALSE);

    TsOtWordBlockIter_setState(iter, saveState);

    retVal = TsOtWordBlockIter_matchPrev(iter, h->backtrack,
                                         (TsUInt16)(h->backtrackGlyphCount));

    if (retVal) TsOtWordBlockIter_setState(iter, nextState);

    return(retVal);
}

static void
TsOtChainPosRule_substitute(TsOtTableRef(TsOtChainPosRule),
                            TsOtWordBlockIter *iter,
                            TsOtTable(TsOtLookupList) *llist)
{
    TsIndex i;

    TsOtInitialize(TsOtChainPosRule);

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Rule matched: (glyph based) LookupCount: %d",h->posCount));
    if( h->backtrackGlyphCount > 0)
    {
        TS_OT_TRACE((" Back track: %d",TsOtArrayOfVal(h->backtrack, h->backtrackGlyphCount-1,TsOtSizeOf(TsOtGlyphID))));
        for( i=h->backtrackGlyphCount-2; i>=0 ; i--)
        {
            TS_OT_TRACE((", %d",TsOtArrayOfVal(h->backtrack,i,TsOtSizeOf(TsOtGlyphID))));
        }
    }
    if( h->inputGlyphCount > 0)
    {
        TS_OT_TRACE((" Input: %d",iter->currGID));
        for(i=0; i< (h->inputGlyphCount-1); i++)
        {
            TS_OT_TRACE((", %d",TsOtArrayOfVal(h->input,i,TsOtSizeOf(TsOtGlyphID))));
        }
    }
    if( h->lookaheadGlyphCount > 0)
    {
        TS_OT_TRACE((" Look ahead: %d",TsOtArrayOfVal(h->lookAhead,0,TsOtSizeOf(TsOtGlyphID))));
        for(i=1; i< h->lookaheadGlyphCount; i++)
        {
            TS_OT_TRACE((", %d",TsOtArrayOfVal(h->lookAhead,i,TsOtSizeOf(TsOtGlyphID))));
        }
    }
    TS_OT_TRACE(("\n"));
#endif

    for (i = 0; i < h->posCount; i++)
    {
        TsOtPosLookupRecord_apply(
                             TsOtArrayOfRef(h->posLookupRecord, i,
                                            TsOtSizeOf(TsOtPosLookupRecord)),
                                    iter, llist);
    }
}

static TsUInt8 *
TsOtChainPosRuleSet_init(TsOtChainPosRuleSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->chainPosRuleCount = TS_COPYW(b);
    h->chainPosRule = TsOtNewOffsetArray(TsOtChainPosRule, begin, b,
                                       h->chainPosRuleCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtChainPosRuleSet_done(TsOtChainPosRuleSet *h)
{
    TsOtDeleteArray(h->chainPosRule, TsOtChainPosRule,
                    h->chainPosRuleCount);
}
#endif

static TsOtTable(TsOtChainPosRule) *
TsOtChainPosRuleSet_getChainPosRule(TsOtTableRef(TsOtChainPosRuleSet),
                                    TsOtWordBlockIter *iter)
{
    TsIndex i;
    TsOtWordBlockIterState saveState;

    TsOtBeInitialize(TsOtChainPosRuleSet);

    saveState = TsOtWordBlockIter_getState(iter);

    for (i = 0; i < h->chainPosRuleCount; i++)
    {
        if (TsOtChainPosRule_match(TsOtOffsetPRef(h->chainPosRule, i), iter))
        {
            return(TsOtOffsetPRef(h->chainPosRule, i));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    return(NULL);
}

static TsUInt8 *
TsOtChainPosClassRule_init(TsOtChainPosClassRule *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->backtrackGlyphCount = TS_COPYW(b);
    h->backtrack = TsOtNewArray(TsUInt16, begin, b, h->backtrackGlyphCount);
    h->inputGlyphCount = TS_COPYW(b);
    h->input = TsOtNewArray(TsUInt16, begin, b, (h->inputGlyphCount -  1));
    h->lookaheadGlyphCount = TS_COPYW(b);
    h->lookAhead = TsOtNewArray(TsUInt16, begin, b, h->lookaheadGlyphCount);
    h->posCount = TS_COPYW(b);
    h->posLookupRecord = TsOtNewArray(TsOtPosLookupRecord, begin, b, h->posCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtChainPosClassRule_done(TsOtChainPosClassRule *h)
{
    TsOtDeleteArray(h->backtrack, TsUInt16, h->backtrackGlyphCount);
    TsOtDeleteArray(h->input, TsUInt16, (h->inputGlyphCount - 1));
    TsOtDeleteArray(h->lookAhead, TsUInt16, h->lookaheadGlyphCount);
    TsOtDeleteArray(h->posLookupRecord, TsOtPosLookupRecord,
                    h->posCount);
}
#endif

static TsBool
TsOtChainPosClassRule_match(TsOtTableRef(TsOtChainPosClassRule),
                            TsOtTable(TsOtClassDef) *backtrackClassDef,
                            TsOtTable(TsOtClassDef) *inputClassDef,
                            TsOtTable(TsOtClassDef) *lookaheadClassDef,
                            TsOtWordBlockIter *iter)
{
    TsOtWordBlockIterState saveState, nextState;
    TsBool retVal;

    TsOtInitialize(TsOtChainPosClassRule);

    saveState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_classMatchNext(iter, h->input,
                                              (TsUInt16)(h->inputGlyphCount - 1),
                                              inputClassDef);
    if (!retVal) return(FALSE);

    nextState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_classMatchNext(iter, h->lookAhead,
                                              (TsUInt16)(h->lookaheadGlyphCount),
                                              lookaheadClassDef);
    if (!retVal) return(FALSE);

    TsOtWordBlockIter_setState(iter, saveState);

    retVal = TsOtWordBlockIter_classMatchPrev(iter, h->backtrack,
                                              (TsUInt16)(h->backtrackGlyphCount),
                                              backtrackClassDef);

    if (retVal) TsOtWordBlockIter_setState(iter, nextState);

    return(retVal);
}

static void
TsOtChainPosClassRule_substitute(TsOtTableRef(TsOtChainPosClassRule),
                                 TsOtWordBlockIter *iter,
                                 TsOtTable(TsOtLookupList) *llist)
{
    TsIndex i;
#ifdef TS_OT_DEBUG
    TsOtWordBlockIterState saveState;
#endif
    TsOtInitialize(TsOtChainPosClassRule);

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Rule matched: (class-based) LookupCount: %d",h->posCount));
    if( h->backtrackGlyphCount > 0)
    {
        TS_OT_TRACE((" Back track: c%d",TsOtArrayOfVal(h->backtrack, h->backtrackGlyphCount-1,TsOtSizeOf(TsOtGlyphID))));
        for( i=h->backtrackGlyphCount-2; i>=0 ; i--)
        {
            TS_OT_TRACE((", c%d",TsOtArrayOfVal(h->backtrack,i,TsOtSizeOf(TsOtGlyphID))));
        }
    }
    if( h->inputGlyphCount > 0)
    {
        saveState = TsOtWordBlockIter_getState(iter);
        TS_OT_TRACE((" Input: c%d(g%d)",iter->theClass, iter->currGID));
        for(i=0; i< (h->inputGlyphCount-1); i++)
        {
            TsOtWordBlockIter_next(iter);
            TS_OT_TRACE((", c%d(g%d)",TsOtArrayOfVal(h->input,i,TsOtSizeOf(TsOtGlyphID)),iter->currGID));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    if( h->lookaheadGlyphCount > 0)
    {
        TS_OT_TRACE((" Look ahead: c%d",TsOtArrayOfVal(h->lookAhead,0,TsOtSizeOf(TsOtGlyphID))));
        for(i=1; i< h->lookaheadGlyphCount; i++)
        {
            TS_OT_TRACE((", c%d",TsOtArrayOfVal(h->lookAhead,i,TsOtSizeOf(TsOtGlyphID))));
        }
    }
    TS_OT_TRACE(("\n"));
#endif

    for (i = 0; i < h->posCount; i++)
    {
        TsOtPosLookupRecord_apply(
                             TsOtArrayOfRef(h->posLookupRecord, i,
                                            TsOtSizeOf(TsOtPosLookupRecord)),
                                    iter, llist);
    }
}

static TsUInt8 *
TsOtChainPosClassSet_init(TsOtChainPosClassSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->chainPosClassRuleCnt = TS_COPYW(b);
    h->chainPosClassRule = TsOtNewOffsetArray(TsOtChainPosClassRule, begin, b,
                                            h->chainPosClassRuleCnt);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtChainPosClassSet_done(TsOtChainPosClassSet *h)
{
    TsOtDeleteArray(h->chainPosClassRule, TsOtChainPosClassRule,
                    h->chainPosClassRuleCnt);
}
#endif

static TsOtTable(TsOtChainPosClassRule) *
TsOtChainPosClassSet_getChainPosClassRule(TsOtTableRef(TsOtChainPosClassSet),
                                          TsOtTable(TsOtClassDef) *backtrackClassDef,
                                          TsOtTable(TsOtClassDef) *inputClassDef,
                                          TsOtTable(TsOtClassDef) *lookaheadClassDef,
                                          TsOtWordBlockIter *iter)
{
    TsIndex i;
    TsOtWordBlockIterState saveState;

    TsOtBeInitialize(TsOtChainPosClassSet);

    saveState = TsOtWordBlockIter_getState(iter);

    for (i = 0; i < h->chainPosClassRuleCnt; i++)
    {
        if (TsOtChainPosClassRule_match(TsOtOffsetPRef(h->chainPosClassRule,
                                                       i),
                                        backtrackClassDef,
                                        inputClassDef,
                                        lookaheadClassDef, iter))
        {
            return(TsOtOffsetPRef(h->chainPosClassRule, i));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    return(NULL);
}

static TsUInt8 *
TsOtGPOSChaining_init(TsOtGPOSChaining *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    switch (h->format)
    {
    case 1:
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtCoverage, h->u.f1.coverage, begin, offset);
        h->u.f1.chainPosRuleSetCount = TS_COPYW(b);
        h->u.f1.chainPosRuleSet = TsOtNewOffsetArray(TsOtChainPosRuleSet, begin, b,
                                                 h->u.f1.chainPosRuleSetCount);
        break;
    case 2:
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtCoverage, h->u.f2.coverage, begin, offset);
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.backtrackClassDef, begin, offset);
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.inputClassDef, begin, offset);
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.lookaheadClassDef, begin, offset);
        h->u.f2.chainPosClassSetCnt = TS_COPYW(b);
        h->u.f2.chainPosClassSet = TsOtNewOffsetVector(TsOtChainPosClassSet,
                                                   begin, b,
                                                   h->u.f2.chainPosClassSetCnt);
        break;
    case 3:
        h->u.f3.backtrackGlyphCount = TS_COPYW(b);
        h->u.f3.backtrackCoverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                                   h->u.f3.backtrackGlyphCount);
        h->u.f3.inputGlyphCount = TS_COPYW(b);
        h->u.f3.inputCoverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                               h->u.f3.inputGlyphCount);
        h->u.f3.lookaheadGlyphCount = TS_COPYW(b);
        h->u.f3.lookaheadCoverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                                   h->u.f3.lookaheadGlyphCount);
        h->u.f3.posCount = TS_COPYW(b);
        h->u.f3.posLookupRecord = TsOtNewArray(TsOtPosLookupRecord, begin, b,
                                           h->u.f3.posCount);
        break;
    default:
        break;
    }
    return(b);
}

static TsOtSubTableResult
TsOtGPOSChaining_apply(TsOtTableRef(TsOtGPOSChaining),
                       TsOtWordBlockIter *iter,
                       TsOtTable(TsOtLookupList) *llist)
{
    TsOtBeInitialize(TsOtGPOSChaining);

    switch (h->format)
    {
    case 1:
        {
            TsUInt16 covIndex;
            TsOtGlyphID gid;
            TsOtTable(TsOtChainPosRule) *sr;
            TsOtWordBlockIterState saveState;

            gid = TsOtWordBlockIter_getGlyphID(iter);
#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGPOSChaining_apply fmt 1 (gid %5d)\n", gid));
#endif
            if (!TsOtCoverage_contains(TsOtOffsetSRef(h->u.f1.coverage),
                                       gid, &covIndex))
            {
                return(TsOtSTR_NOMATCH);
            }
            saveState = TsOtWordBlockIter_getState(iter);

            sr = TsOtChainPosRuleSet_getChainPosRule(
                                        TsOtOffsetPRef(h->u.f1.chainPosRuleSet,
                                                       covIndex),
                                                     iter);
            if (sr != NULL)
            {
                TsOtWordBlockIterState nextState;
                TsLength len;

                len = TsOtWordBlockIter_length(iter);

                nextState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setState(iter, saveState);

                TsOtChainPosRule_substitute(sr, iter, llist);

                nextState.i += (TsOtWordBlockIter_length(iter) - len);

                TsOtWordBlockIter_setState(iter, nextState);
            }
            else
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no chainPosRule\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
        }
        break;
    case 2:
        {
            TsUInt16 covIndex;
            TsOtGlyphID gid;
            TsUInt16 theClass;
            TsOtTable(TsOtChainPosClassRule) *sr;
            TsOtWordBlockIterState saveState;

            gid = TsOtWordBlockIter_getGlyphID(iter);
#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGPOSChaining_apply fmt 2 (gid %5d)\n", gid));
#endif
            if (!TsOtCoverage_contains(TsOtOffsetSRef(h->u.f2.coverage),
                                       gid, &covIndex))
            {
                return(TsOtSTR_NOMATCH);
            }
            theClass = TsOtClassDef_get(TsOtOffsetSRef(h->u.f2.inputClassDef),
                                        gid);
            if (TsOtOffsetMVal(h->u.f2.chainPosClassSet, theClass) == 0)
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no chainPosClassSet\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
            saveState = TsOtWordBlockIter_getState(iter);

            sr = TsOtChainPosClassSet_getChainPosClassRule(
                            TsOtOffsetMRef(h->u.f2.chainPosClassSet, theClass),
                                     TsOtOffsetSRef(h->u.f2.backtrackClassDef),
                                     TsOtOffsetSRef(h->u.f2.inputClassDef),
                                     TsOtOffsetSRef(h->u.f2.lookaheadClassDef),
                                                           iter);
            if (sr != NULL)
            {
                TsOtWordBlockIterState nextState;
                TsLength len;

                len = TsOtWordBlockIter_length(iter);

                nextState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setState(iter, saveState);
#ifdef TS_OT_DEBUG
                iter->theClass = theClass;
#endif
                TsOtChainPosClassRule_substitute(sr, iter, llist);

                nextState.i += (TsOtWordBlockIter_length(iter) - len);

                TsOtWordBlockIter_setState(iter, nextState);
            }
            else
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no chainPosClassRule\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
        }
        break;
    case 3:
        {
            TsOtWordBlockIterState saveState;
            TsIndex i;
            TsBool isAnext;
#ifdef TS_OT_DEBUG
            TsOtWordBlockIterState saveState_2;
#endif

#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGPOSChaining_apply fmt 3\n"));
#endif
            saveState = TsOtWordBlockIter_getState(iter);
            isAnext = TRUE;
            for (i = 0; i < h->u.f3.inputGlyphCount; i++)
            {
                TsOtGlyphID  gid;
                TsUInt16 covInd;
                gid = TsOtWordBlockIter_getGlyphID(iter);
                if (!isAnext ||
                    !TsOtCoverage_contains(
                                          TsOtOffsetPRef(h->u.f3.inputCoverage,
                                                         i),
                                           gid, &covInd))
                {
                    TsOtWordBlockIter_setState(iter, saveState);
                    return(TsOtSTR_NOMATCH);
                }
                isAnext = TsOtWordBlockIter_next(iter);
            }
            for (i = 0; i < h->u.f3.lookaheadGlyphCount; i++)
            {
                TsOtGlyphID  gid;
                TsUInt16 covInd;
                gid = TsOtWordBlockIter_getGlyphID(iter);
                if (!isAnext ||
                    !TsOtCoverage_contains(
                                      TsOtOffsetPRef(h->u.f3.lookaheadCoverage,
                                                     i),
                                           gid, &covInd))
                {
                    TsOtWordBlockIter_setState(iter, saveState);
                    return(TsOtSTR_NOMATCH);
                }
                isAnext = TsOtWordBlockIter_next(iter);
            }
            TsOtWordBlockIter_setState(iter, saveState);
            isAnext = TsOtWordBlockIter_prev(iter);
            for (i = 0; i < h->u.f3.backtrackGlyphCount; i++)
            {
                TsOtGlyphID  gid;
                TsUInt16 covInd;
                gid = TsOtWordBlockIter_getGlyphID(iter);
                if (!isAnext ||
                    !TsOtCoverage_contains(
                                      TsOtOffsetPRef(h->u.f3.backtrackCoverage,
                                                     i),
                                           gid, &covInd))
                {
                    TsOtWordBlockIter_setState(iter, saveState);
                    return(TsOtSTR_NOMATCH);
                }
                isAnext = TsOtWordBlockIter_prev(iter);
            }
            TsOtWordBlockIter_setState(iter, saveState);

#ifdef TS_OT_DEBUG
            if(iter->tabCount == 0)
                print_word(iter);
            print_tabs(iter->tabCount);
            TS_OT_TRACE(("Rule matched: (coverage based) LookupCount: %d",h->u.f3.posCount));
            saveState_2 = TsOtWordBlockIter_getState(iter);
            if(h->u.f3.backtrackGlyphCount>0)
            {
                for(i=0; i < h->u.f3.backtrackGlyphCount;i++)
                {
                    TsOtWordBlockIter_prev(iter);
                }
                TS_OT_TRACE((" Back track: %d",iter->currGID));
                for( i = 1 ; i < h->u.f3.backtrackGlyphCount; i++)
                {
                    TsOtWordBlockIter_next(iter);
                    TS_OT_TRACE((", %d",iter->currGID));
                }
                TsOtWordBlockIter_next(iter);
            }
            if(h->u.f3.inputGlyphCount>0)
            {
                TS_OT_TRACE((" Input: %d",iter->currGID));
                for(i=1; i< h->u.f3.inputGlyphCount; i++)
                {
                    TsOtWordBlockIter_next(iter);
                    TS_OT_TRACE((", %d",iter->currGID));
                }
            }
            if( h->u.f3.lookaheadGlyphCount > 0)
            {
                TsOtWordBlockIter_next(iter);
                TS_OT_TRACE((" Look ahead: %d",iter->currGID));
                for(i=1; i < h->u.f3.lookaheadGlyphCount; i++ )
                {
                    TsOtWordBlockIter_next(iter);
                    TS_OT_TRACE((", %d",iter->currGID));
                }
            }
            TS_OT_TRACE(("\n"));
            TsOtWordBlockIter_setState(iter, saveState_2);
#endif

            for (i = 0; i < h->u.f3.posCount; i++)
            {
                TsOtPosLookupRecord_apply(
                             TsOtArrayOfRef(h->u.f3.posLookupRecord,
                                            i,
                                            TsOtSizeOf(TsOtPosLookupRecord)),
                                            iter, llist);
            }
        }
        break;
    default:
        break;
    }
    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSChaining_done(TsOtGPOSChaining *h)
{
    switch (h->format)
    {
    case 1:
        TsOtCoverage_done(&h->u.f1.coverage);
        TsOtDeleteArray(h->u.f1.chainPosRuleSet, TsOtChainPosRuleSet,
                        h->u.f1.chainPosRuleSetCount);
        break;
    case 2:
        TsOtCoverage_done(&h->u.f2.coverage);
        TsOtClassDef_done(&h->u.f2.backtrackClassDef);
        TsOtClassDef_done(&h->u.f2.inputClassDef);
        TsOtClassDef_done(&h->u.f2.lookaheadClassDef);
        TsOtDeleteVector(h->u.f2.chainPosClassSet, TsOtChainPosClassSet,
                         h->u.f2.chainPosClassSetCnt);
        break;
    case 3:
        TsOtDeleteArray(h->u.f3.backtrackCoverage, TsOtCoverage,
                        h->u.f3.backtrackGlyphCount);
        TsOtDeleteArray(h->u.f3.inputCoverage, TsOtCoverage,
                        h->u.f3.inputGlyphCount);
        TsOtDeleteArray(h->u.f3.lookaheadCoverage, TsOtCoverage,
                        h->u.f3.lookaheadGlyphCount);
        TsOtDeleteArray(h->u.f3.posLookupRecord, TsOtPosLookupRecord,
                        h->u.f3.posCount);
        break;
    default:
        break;
    }
}
#endif

static TsUInt8 *
TsOtGPOSExtension_init(TsOtGPOSExtension *h, TsUInt8 *begin, TsUInt8 *b)
{
#ifdef OT_MALLOC_TABLE_MODEL
    TsOtSubTableDesc subTableDesc;
#endif
    TsUInt32 offset;

    TsOtUnusedBeginParam;

#ifdef OT_MALLOC_TABLE_MODEL
    begin = b;
#endif


    h->format = TS_COPYW(b);
    h->extensionLookupType = TS_COPYW(b);

#ifdef OT_MALLOC_TABLE_MODEL
    if ((h->extensionLookupType < 1) || (h->extensionLookupType > 9))
        return(b);
    TsOtGPOS_initGPOSstd(&subTableDesc, h->extensionLookupType);
#endif

    offset = TS_COPYL(b);

#ifdef OT_MALLOC_TABLE_MODEL
    TS_SET_MEMSTR(NULL, "TsOtGPOSExtension_init");
    h->extensionOffset = TsMemMgr_malloc(NULL, subTableDesc.classSize);
    TS_CLEAR_MEMSTR(NULL);
    if (h->extensionOffset != NULL)
    {
        subTableDesc.initFunc(h->extensionOffset,
                              begin + offset, begin + offset);
    }
#else
    h->extensionOffset = offset;
#endif
    return(b);
}

static TsOtSubTableResult
TsOtGPOSExtension_apply(TsOtTableRef(TsOtGPOSExtension),
                        TsOtWordBlockIter *iter,
                        TsOtTable(TsOtLookupList) *llist)
{
    TsOtSubTableDesc subTableDesc;
    TsOtSubTableDesc *subTableDescPtr;

#ifdef TS_OT_DEBUG
    TS_CONST TsChar *lookupTypeNames[] = { "Single Adjustment Positioning", "Pair Adjustment Positioning", "Cursive Attachment Positioning", "MarkToBase Attachment Positioning", "MarkToLigature Attachment Positioning", "MarkToMark Attachment Positioning", "Context Positioning", "Chained Context Positioning", "Extension Positioning" };
#endif

    TsOtBeInitialize(TsOtGPOSExtension);

    if ((h->extensionLookupType < 1) || (h->extensionLookupType > 9))
    {
#ifdef TS_OT_DEBUG
        TS_OT_TRACE(("entry\n"));
#endif
        return(TsOtSTR_NOMATCH);
    }
#ifdef TS_OT_DEBUG
    if(iter->index == 0 || iter->tabCount > 0)
    {
        TS_OT_TRACE(("(%s) entry\n", lookupTypeNames[h->extensionLookupType-1]));
    }
#endif

    subTableDescPtr = TsOtGPOS_initGPOSstd(&subTableDesc, h->extensionLookupType);

#ifdef OT_MALLOC_TABLE_MODEL
    return(subTableDescPtr->applyFunc(h->extensionOffset, iter, llist));
#else
    return(subTableDescPtr->applyFunc(begin + h->extensionOffset, iter, llist));
#endif
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGPOSExtension_done(TsOtGPOSExtension *h)
{
    TsOtSubTableDesc subTableDesc;

    TsOtGPOS_initGPOSstd(&subTableDesc, h->extensionLookupType);

    subTableDesc.doneFunc(h->extensionOffset);

    TS_SET_MEMSTR(NULL, "TsOtGPOSExtension_done");
    TsMemMgr_free(NULL, h->extensionOffset);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

#ifdef TS_OT_DUMP

/*lint -e{655} suppress "bit-wise operation uses (compatible) enum's" */
static void
TsOtValueRecord_dumpObj(TsOtValueRecord *h TsOtOptArg(TsUInt8 *begin),
                        TsUInt16 valueFormat)
{
    TsOtValueFormat format;

    format = (TsOtValueFormat)valueFormat;
    if ((format & TsOtVF_XPLACEMENT) != 0)
    {
        TS_OT_PRINT(("X Placement %d\n", h->xPlacement));
    }
    if ((format & TsOtVF_YPLACEMENT) != 0)
    {
        TS_OT_PRINT(("Y Placement %d\n", h->yPlacement));
    }
    if ((format & TsOtVF_XADVANCE) != 0)
    {
        TS_OT_PRINT(("X Advance %d\n", h->xAdvance));
    }
    if ((format & TsOtVF_YADVANCE) != 0)
    {
        TS_OT_PRINT(("Y Advance %d\n", h->yAdvance));
    }
    if ((format & TsOtVF_XPLADEVICE) != 0)
    {
        if ((h->xPlaDevice) != 0) TsOtDeviceTable_dump(TsOtOffsetVRef(h->xPlaDevice));
        else TS_OT_PRINT(("NULL Device Table\n"));
    }
    if ((format & TsOtVF_YPLADEVICE) != 0)
    {
        if (h->yPlaDevice != 0) TsOtDeviceTable_dump(TsOtOffsetVRef(h->yPlaDevice));
        else TS_OT_PRINT(("NULL Device Table\n"));
    }
    if ((format & TsOtVF_XADVDEVICE) != 0)
    {
        if (h->xAdvDevice != 0) TsOtDeviceTable_dump(TsOtOffsetVRef(h->xAdvDevice));
        else TS_OT_PRINT(("NULL Device Table\n"));
    }
    if ((format & TsOtVF_YADVDEVICE) != 0)
    {
        if (h->yAdvDevice != 0) TsOtDeviceTable_dump(TsOtOffsetVRef(h->yAdvDevice));
        else TS_OT_PRINT(("NULL Device Table\n"));
    }
}

static void
TsOtValueRecord_dump(TsOtBTableRef(TsOtValueRecord), TsUInt16 valueFormat)
{
    TsOtInitialize1(TsOtValueRecord, &valueFormat);

    TsOtValueRecord_dumpObj(h TsOtOptArg(begin), valueFormat);
}

static void
TsOtGPOSSingle_dump(TsOtTableRef(TsOtGPOSSingle))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGPOSSingle);

    TS_OT_PRINT(("GPOS Single Fmt %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    TS_OT_PRINT(("Value Format %u\n", h->valueFormat));
    switch(h->format)
    {
    case 1:
        TsOtValueRecord_dumpObj(TsOtObjectARef(h->u.f1.value) TsOtOptArg(begin), h->valueFormat);
        break;
    case 2:
        TS_OT_PRINT(("Value Record count = %u\n", h->u.f2.valueCount));
        for (i = 0; i < h->u.f2.valueCount; i++)
        {
            TsOtValueRecord_dump(
                       TsOtArrayOfRef(h->u.f2.value, i,
                                      TsOtValueRecord_byteSize(h->valueFormat))
                                 TsOtOptArg(begin), h->valueFormat);
        }
        break;
    default:
        break;
    }
}

static void
TsOtPairValueRecord_dump(TsOtBTableRef(TsOtPairValueRecord),
                         TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsOtInitialize2(TsOtPairValueRecord, &valueFormat1, &valueFormat2);

    TS_OT_PRINT(("Second glyph %u\n", h->secondGlyph));
    TsOtValueRecord_dumpObj(TsOtObjectARef(h->value1) TsOtOptArg(begin), valueFormat1);
    TsOtValueRecord_dumpObj(TsOtObjectARef(h->value2) TsOtOptArg(begin), valueFormat2);
}

static void
TsOtPairSet_dump(TsOtBTableRef(TsOtPairSet),
                 TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsIndex i;

    TsOtInitialize2(TsOtPairSet, &valueFormat1, &valueFormat2);

    TS_OT_PRINT(("Pair Set, pair value count = %u\n", h->pairValueCount));
    for (i = 0; i < h->pairValueCount; i++)
    {
        TsOtPairValueRecord_dump(
              TsOtArrayOfRef(h->pairValueRecord, i,
                      TsOtPairValueRecord_byteSize(valueFormat1, valueFormat2))
                                 TsOtOptArg(begin),
                                 valueFormat1, valueFormat2);
    }
}

static void
TsOtClass2Record_dump(TsOtBTableRef(TsOtClass2Record),
                      TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsOtInitialize2(TsOtClass2Record, &valueFormat1, &valueFormat2);

    TsOtValueRecord_dumpObj(TsOtObjectARef(h->value1) TsOtOptArg(begin), valueFormat1);
    TsOtValueRecord_dumpObj(TsOtObjectARef(h->value2) TsOtOptArg(begin), valueFormat2);
}

static void
TsOtClass1Record_dump(TsOtBTableRef(TsOtClass1Record), TsUInt16 class2Count,
                    TsUInt16 valueFormat1, TsUInt16 valueFormat2)
{
    TsIndex i;

    TsOtInitialize3(TsOtClass1Record, &class2Count,
                    &valueFormat1, &valueFormat2);

    for (i = 0; i < class2Count; i++)
    {
        TsOtClass2Record_dump(
          TsOtArrayOfRef(h->class2Record, i,
                         TsOtClass2Record_byteSize(valueFormat1, valueFormat2))
                              TsOtOptArg(begin),
                              valueFormat1, valueFormat2);
    }
}

static void
TsOtAnchor_dump(TsOtTableRef(TsOtAnchor))
{
    TsOtBeInitialize(TsOtAnchor);

    TS_OT_PRINT(("Anchor, format %u\n", h->format));
    TS_OT_PRINT(("X Coordinate = %d\n", h->xCoordinate));
    TS_OT_PRINT(("Y Coordinate = %d\n", h->yCoordinate));
    switch (h->format)
    {
    case 1:
        break;
    case 2:
        TS_OT_PRINT(("Anchor point index = %u\n", h->u.f2.anchorPoint));
        break;
    case 3:
        if (h->u.f3.xDeviceTable != 0)
        {
            TsOtDeviceTable_dump(TsOtOffsetVRef(h->u.f3.xDeviceTable));
        }
        else TS_OT_PRINT(("No X device table\n"));
        if (h->u.f3.yDeviceTable != 0)
        {
            TsOtDeviceTable_dump(TsOtOffsetVRef(h->u.f3.yDeviceTable));
        }
        else TS_OT_PRINT(("No Y device table\n"));
        break;
    default:
        break;
    }
}

static void
TsOtGPOSPair_dump(TsOtTableRef(TsOtGPOSPair))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGPOSPair);

    TS_OT_PRINT(("GPOS pair format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    TS_OT_PRINT(("Value format 1 = %u\n", h->valueFormat1));
    TS_OT_PRINT(("Value format 2 = %u\n", h->valueFormat2));
    switch(h->format)
    {
    case 1:
        TS_OT_PRINT(("Pair Set count = %u\n", h->u.f1.pairSetCount));
        for (i = 0; i < h->u.f1.pairSetCount; i++)
        {
            TsOtPairSet_dump(TsOtOffsetPRef(h->u.f1.pairSet, i)
                             TsOtOptArg(begin),
                             h->valueFormat1, h->valueFormat2);
        }
        break;
    case 2:
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.classDef1));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.classDef2));
        TS_OT_PRINT(("Class 1 count = %u\n", h->u.f2.class1Count));
        TS_OT_PRINT(("Class 2 count = %u\n", h->u.f2.class2Count));
        for (i = 0; i < h->u.f2.class1Count; i++)
        {
            TsOtClass1Record_dump(
                  TsOtArrayOfRef(h->u.f2.class1Record, i,
                                 TsOtClass1Record_byteSize(h->u.f2.class2Count,
                                                           h->valueFormat1,
                                                           h->valueFormat2))
                                  TsOtOptArg(begin),
                                  h->u.f2.class2Count,
                                  h->valueFormat1, h->valueFormat2);
        }
        break;
    default:
        break;
    }
}

static void
TsOtEntryExitRecord_dump(TsOtBTableRef(TsOtEntryExitRecord))
{
    TsOtInitialize(TsOtEntryExitRecord);

    if (h->entryAnchor != 0)
    {
        TsOtAnchor_dump(TsOtOffsetVRef(h->entryAnchor));
    }
    else TS_OT_PRINT(("No Entry Anchor\n"));
    if (h->exitAnchor != 0)
    {
        TsOtAnchor_dump(TsOtOffsetVRef(h->exitAnchor));
    }
    else TS_OT_PRINT(("No Exit Anchor\n"));
}

static void
TsOtGPOSCursive_dump(TsOtTableRef(TsOtGPOSCursive))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGPOSCursive);

    TS_OT_PRINT(("Cursive format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    TS_OT_PRINT(("EntryExit Records, count = %u\n", h->entryExitCount));
    for (i = 0; i < h->entryExitCount; i++)
    {
        TsOtEntryExitRecord_dump(TsOtArrayOfRef(h->entryExitRecord, i, TsOtSizeOf(TsOtEntryExitRecord)) TsOtOptArg(begin));
    }
}

static void
TsOtMarkRecord_dump(TsOtBTableRef(TsOtMarkRecord))
{
    TsOtInitialize(TsOtMarkRecord);

    TS_OT_PRINT(("Mark record class = %u\n", h->theClass));
    TsOtAnchor_dump(TsOtOffsetSRef(h->markAnchor));
}

static void
TsOtMarkArray_dump(TsOtTableRef(TsOtMarkArray))
{
    TsIndex i;

    TsOtBeInitialize(TsOtMarkArray);

    TS_OT_PRINT(("Mark array records, count = %u\n", h->markCount));
    for (i = 0; i < h->markCount; i++)
    {
        TsOtMarkRecord_dump(TsOtArrayOfRef(h->markRecord, i, TsOtSizeOf(TsOtMarkRecord)) TsOtOptArg(begin));
    }
}

static void
TsOtBaseRecord_dump(TsOtBTableRef(TsOtBaseRecord), TsUInt16 classCount)
{
    TsIndex i;

    TsOtInitialize1(TsOtBaseRecord, &classCount);

    for (i = 0; i < classCount; i++)
    {
        TsOtAnchor_dump(TsOtOffsetPRef(h->baseAnchor, i));
    }
}

static void
TsOtBaseArray_dump(TsOtTableRef(TsOtBaseArray), TsUInt16 classCount)
{
    TsIndex i;

    TsOtBeInitialize1(TsOtBaseArray, &classCount);

    TS_OT_PRINT(("Base array records, count = %u\n", h->baseCount));
    for (i = 0; i < h->baseCount; i++)
    {
        TsOtBaseRecord_dump(TsOtArrayOfRef(h->baseRecord, i,
                                           TsOtBaseRecord_byteSize(classCount))
                            TsOtOptArg(begin), classCount);
    }
}

static void
TsOtGPOSMarkBase_dump(TsOtTableRef(TsOtGPOSMarkBase))
{
    TsOtBeInitialize(TsOtGPOSMarkBase);

    TS_OT_PRINT(("MarkBase format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->markCoverage));
    TsOtCoverage_dump(TsOtOffsetSRef(h->baseCoverage));
    TS_OT_PRINT(("Class count = %u\n", h->classCount));
    TsOtMarkArray_dump(TsOtOffsetSRef(h->markArray));
    TsOtBaseArray_dump(TsOtOffsetSRef(h->baseArray), h->classCount);
}

static void
TsOtComponentRecord_dump(TsOtBTableRef(TsOtComponentRecord),
                         TsUInt16 classCount)
{
    TsIndex i;

    TsOtInitialize1(TsOtComponentRecord, &classCount);

    for (i = 0; i < classCount; i++)
    {
        if (TsOtOffsetMVal(h->ligatureAnchor, i) != 0)
        {
            TsOtAnchor_dump(TsOtOffsetMRef(h->ligatureAnchor, i));
        }
        else TS_OT_PRINT(("Ligature Anchor NULL\n"));
    }
}

static void
TsOtLigatureAttach_dump(TsOtTableRef(TsOtLigatureAttach), TsUInt16 classCount)
{
    TsIndex i;

    TsOtBeInitialize1(TsOtLigatureAttach, &classCount);

    TS_OT_PRINT(("LigatureAttach count = %u\n", h->componentCount));
    for (i = 0; i < h->componentCount; i++)
    {
        TsOtComponentRecord_dump(
                   TsOtArrayOfRef(h->componentRecord, i,
                                  TsOtComponentRecord_byteSize(classCount))
                                 TsOtOptArg(begin),
                                 classCount);
    }
}

static void
TsOtLigatureArray_dump(TsOtTableRef(TsOtLigatureArray), TsUInt16 classCount)
{
    TsIndex i;

    TsOtBeInitialize1(TsOtLigatureArray, &classCount);

    TS_OT_PRINT(("Ligature Array count = %u\n", h->ligatureCount));
    for (i = 0; i < h->ligatureCount; i++)
    {
        TsOtLigatureAttach_dump(TsOtOffsetPRef(h->ligatureAttach, i),
                                classCount);
    }
}

static void
TsOtGPOSMarkLig_dump(TsOtTableRef(TsOtGPOSMarkLig))
{
    TsOtBeInitialize(TsOtGPOSMarkLig);

    TS_OT_PRINT(("MarkLig format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->markCoverage));
    TsOtCoverage_dump(TsOtOffsetSRef(h->ligatureCoverage));
    TS_OT_PRINT(("Class count = %u\n", h->classCount));
    TsOtMarkArray_dump(TsOtOffsetSRef(h->markArray));
    TsOtLigatureArray_dump(TsOtOffsetSRef(h->ligatureArray), h->classCount);
}

static void
TsOtMark2Record_dump(TsOtBTableRef(TsOtMark2Record), TsUInt16 classCount)
{
    TsIndex i;

    TsOtInitialize1(TsOtMark2Record, &classCount);

    for (i = 0; i < classCount; i++)
    {
        TsOtAnchor_dump(TsOtOffsetPRef(h->mark2Anchor, i));
    }
}

static void
TsOtMark2Array_dump(TsOtTableRef(TsOtMark2Array), TsUInt16 classCount)
{
    TsIndex i;

    TsOtBeInitialize1(TsOtMark2Array, &classCount);

    TS_OT_PRINT(("Mark2Array count = %u\n", h->mark2Count));
    for (i = 0; i < h->mark2Count; i++)
    {
        TsOtMark2Record_dump(
                     TsOtArrayOfRef(h->mark2Record, i,
                                    TsOtMark2Record_byteSize(classCount))
                             TsOtOptArg(begin), classCount);
    }
}

static void
TsOtGPOSMarkMark_dump(TsOtTableRef(TsOtGPOSMarkMark))
{
    TsOtBeInitialize(TsOtGPOSMarkMark);

    TS_OT_PRINT(("MarkMark format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->mark1Coverage));
    TsOtCoverage_dump(TsOtOffsetSRef(h->mark2Coverage));
    TS_OT_PRINT(("Class count = %u\n", h->classCount));
    TsOtMarkArray_dump(TsOtOffsetSRef(h->mark1Array));
    TsOtMark2Array_dump(TsOtOffsetSRef(h->mark2Array), h->classCount);
}

static void
TsOtPosLookupRecord_dump(TsOtTableRef(TsOtPosLookupRecord))
{
    TsOtInitialize(TsOtPosLookupRecord);

    TS_OT_PRINT(("PosLookupRecord sequenceIndex %u\n", h->sequenceIndex));
    TS_OT_PRINT(("PosLookupRecord lookupListIndex %u\n", h->lookupListIndex));
}

static void
TsOtPosRule_dump(TsOtTableRef(TsOtPosRule))
{
    TsIndex i;

    TsOtInitialize(TsOtPosRule);

    TS_OT_PRINT(("Second and subsequent input glyph ids, count = %u\n",
                 h->glyphCount - 1));
    TS_OT_PRINT(("GlyphsIDs: "));
    for (i = 0; i < h->glyphCount - 1; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->input, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("PosLookupRecords, count = %u\n", h->posCount));
    for (i = 0; i < h->posCount; i++)
    {
        TsOtPosLookupRecord_dump(TsOtArrayOfRef(h->posLookupRecord, i, TsOtSizeOf(TsOtPosLookupRecord)));
    }
}

static void
TsOtPosRuleSet_dump(TsOtTableRef(TsOtPosRuleSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtPosRuleSet);

    TS_OT_PRINT(("PosRuleSet, count = %u\n", h->posRuleCount));
    for (i = 0; i < h->posRuleCount; i++)
    {
        TsOtPosRule_dump(TsOtOffsetPRef(h->posRule, i));
    }
}

static void
TsOtPosClassRule_dump(TsOtTableRef(TsOtPosClassRule))
{
    TsIndex i;

    TsOtInitialize(TsOtPosClassRule);

    TS_OT_PRINT(("Second and subsequent glyph class ids, count = %u\n",
           (h->glyphCount - 1)));
    TS_OT_PRINT(("Classes: "));
    for (i = 0; i < h->glyphCount - 1; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->theClass, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("PosLookupRecords, count = %u\n", h->posCount));
    for (i = 0; i < h->posCount; i++)
    {
        TsOtPosLookupRecord_dump(TsOtArrayOfRef(h->posLookupRecord, i, TsOtSizeOf(TsOtPosLookupRecord)));
    }
}

static void
TsOtPosClassSet_dump(TsOtTableRef(TsOtPosClassSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtPosClassSet);

    TS_OT_PRINT(("PosClassRules, count = %u\n", h->posClassRuleCnt));
    for (i = 0; i < h->posClassRuleCnt; i++)
    {
        TsOtPosClassRule_dump(TsOtOffsetPRef(h->posClassRule, i));
    }
}

static void
TsOtGPOSContext_dump(TsOtTableRef(TsOtGPOSContext))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGPOSContext);

    TS_OT_PRINT(("Context format %u\n", h->format));
    switch (h->format)
    {
    case 1:
        TsOtCoverage_dump(TsOtOffsetSRef(h->u.f1.coverage));
        TS_OT_PRINT(("PosRuleSet count = %u\n", h->u.f1.posRuleSetCount));
        for (i = 0; i < h->u.f1.posRuleSetCount; i++)
        {
            TsOtPosRuleSet_dump(TsOtOffsetPRef(h->u.f1.posRuleSet, i));
        }
        break;
    case 2:
        TsOtCoverage_dump(TsOtOffsetSRef(h->u.f2.coverage));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.classDef));
        TS_OT_PRINT(("PosClassSet count = %u\n", h->u.f2.posClassSetCnt));
        for (i = 0; i < h->u.f2.posClassSetCnt; i++)
        {
            if (TsOtOffsetMVal(h->u.f2.posClassSet, i) != 0)
            {
                TsOtPosClassSet_dump(TsOtOffsetMRef(h->u.f2.posClassSet, i));
            }
            else TS_OT_PRINT(("PosClassSet is NULL\n"));
        }
        break;
    case 3:
        TS_OT_PRINT(("Glyphs in input sequence count %u\n", h->u.f3.glyphCount));
        for (i = 0; i < h->u.f3.glyphCount; i++)
        {
            TsOtCoverage_dump(TsOtOffsetPRef(h->u.f3.coverage, i));
        }
        TS_OT_PRINT(("PosLookupRecords count = %u\n", h->u.f3.posCount));
        for (i = 0; i < h->u.f3.posCount; i++)
        {
            TsOtPosLookupRecord_dump(TsOtArrayOfRef(h->u.f3.posLookupRecord, i, TsOtSizeOf(TsOtPosLookupRecord)));
        }
        break;
    default:
        break;
    }
}

static void
TsOtChainPosRule_dump(TsOtTableRef(TsOtChainPosRule))
{
    TsIndex i;

    TsOtInitialize(TsOtChainPosRule);

    TS_OT_PRINT(("Glyphs in backtrack sequence, count = %u\n", h->backtrackGlyphCount));
    for (i = 0; i < h->backtrackGlyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->backtrack, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("Second and subsequent input glyphs: %u\n", h->inputGlyphCount - 1));
    for (i = 0; i < h->inputGlyphCount - 1; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->input, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("Lookahead glyph count: %u\n", h->lookaheadGlyphCount));
    for (i = 0; i < h->lookaheadGlyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->lookAhead, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("PosLookupRecord count = %u\n", h->posCount));
    for (i = 0; i < h->posCount; i++)
    {
        TsOtPosLookupRecord_dump(TsOtArrayOfRef(h->posLookupRecord, i, TsOtSizeOf(TsOtPosLookupRecord)));
    }
}

static void
TsOtChainPosRuleSet_dump(TsOtTableRef(TsOtChainPosRuleSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtChainPosRuleSet);

    TS_OT_PRINT(("ChainPosRule count %u\n", h->chainPosRuleCount));
    for (i = 0; i < h->chainPosRuleCount; i++)
    {
        TsOtChainPosRule_dump(TsOtOffsetPRef(h->chainPosRule, i));
    }
}

static void
TsOtChainPosClassRule_dump(TsOtTableRef(TsOtChainPosClassRule))
{
    TsIndex i;

    TsOtInitialize(TsOtChainPosClassRule);

    TS_OT_PRINT(("Classes in backtrack sequence, count = %u\n", h->backtrackGlyphCount));
    for (i = 0; i < h->backtrackGlyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->backtrack, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("Second and subsequent input classes: %u\n", h->inputGlyphCount - 1));
    for (i = 0; i < h->inputGlyphCount - 1; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->input, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("Lookahead class count: %u\n", h->lookaheadGlyphCount));
    for (i = 0; i < h->lookaheadGlyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->lookAhead, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("PosLookupRecord count = %u\n", h->posCount));
    for (i = 0; i < h->posCount; i++)
    {
        TsOtPosLookupRecord_dump(TsOtArrayOfRef(h->posLookupRecord, i, TsOtSizeOf(TsOtPosLookupRecord)));
    }
}

static void
TsOtChainPosClassSet_dump(TsOtTableRef(TsOtChainPosClassSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtChainPosClassSet);

    TS_OT_PRINT(("ChainPosClassRule count %u\n", h->chainPosClassRuleCnt));
    for (i = 0; i < h->chainPosClassRuleCnt; i++)
    {
        TsOtChainPosClassRule_dump(TsOtOffsetPRef(h->chainPosClassRule, i));
    }
}

static void
TsOtGPOSChaining_dump(TsOtTableRef(TsOtGPOSChaining))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGPOSChaining);

    TS_OT_PRINT(("Chain format %u\n", h->format));
    switch (h->format)
    {
    case 1:
        TsOtCoverage_dump(TsOtOffsetSRef(h->u.f1.coverage));
        TS_OT_PRINT(("ChainPosRuleSet count = %u\n", h->u.f1.chainPosRuleSetCount));
        for (i = 0; i < h->u.f1.chainPosRuleSetCount; i++)
        {
            TsOtChainPosRuleSet_dump(TsOtOffsetPRef(h->u.f1.chainPosRuleSet, i));
        }
        break;
    case 2:
        TsOtCoverage_dump(TsOtOffsetSRef(h->u.f2.coverage));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.backtrackClassDef));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.inputClassDef));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.lookaheadClassDef));
        TS_OT_PRINT(("ChainPosClassSet count = %u\n", h->u.f2.chainPosClassSetCnt));
        for (i = 0; i < h->u.f2.chainPosClassSetCnt; i++)
        {
            if (TsOtOffsetMVal(h->u.f2.chainPosClassSet, i) != 0)
            {
                TsOtChainPosClassSet_dump(
                                  TsOtOffsetMRef(h->u.f2.chainPosClassSet, i));
            }
            else TS_OT_PRINT(("chainPosClassSet is NULL\n"));
        }
        break;
    case 3:
        TS_OT_PRINT(("BacktrackGlyphCoverage count = %u\n", h->u.f3.backtrackGlyphCount));
        for (i = 0; i < h->u.f3.backtrackGlyphCount; i++)
        {
            TsOtCoverage_dump(TsOtOffsetPRef(h->u.f3.backtrackCoverage, i));
        }
        TS_OT_PRINT(("InputGlyphCoverage count = %u\n", h->u.f3.inputGlyphCount));
        for (i = 0; i < h->u.f3.inputGlyphCount; i++)
        {
            TsOtCoverage_dump(TsOtOffsetPRef(h->u.f3.inputCoverage, i));
        }
        TS_OT_PRINT(("LookaheadGlyphCoverage count = %u\n", h->u.f3.lookaheadGlyphCount));
        for (i = 0; i < h->u.f3.lookaheadGlyphCount; i++)
        {
            TsOtCoverage_dump(TsOtOffsetPRef(h->u.f3.lookaheadCoverage, i));
        }
        TS_OT_PRINT(("PosLookupRecord count = %u\n", h->u.f3.posCount));
        for (i = 0; i < h->u.f3.posCount; i++)
        {
            TsOtPosLookupRecord_dump(TsOtArrayOfRef(h->u.f3.posLookupRecord, i, TsOtSizeOf(TsOtPosLookupRecord)));
        }
        break;
    default:
        break;
    }
}

static void
TsOtGPOSExtension_dump(TsOtTableRef(TsOtGPOSExtension))
{
    TsOtSubTableDesc subTableDesc;

    TsOtBeInitialize(TsOtGPOSExtension);

    TS_OT_PRINT(("GPOS Extension Fmt %u\n", h->format));
    TS_OT_PRINT(("Extension lookup type: %u\n", h->extensionLookupType));
    TsOtGPOS_initGPOSstd(&subTableDesc, h->extensionLookupType);
#ifdef OT_MALLOC_TABLE_MODEL
    subTableDesc.dumpFunc(h->extensionOffset);
#else
    subTableDesc.dumpFunc(begin + h->extensionOffset);
#endif
}

#endif /* TS_OT_DUMP */
