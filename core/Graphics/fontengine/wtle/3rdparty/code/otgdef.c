/*****************************************************************************
 *
 *  otgdef.c - OpenType layout GDEF table header implementation.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otgdef.h"
#include "otclassd.h"
#include "otcommon.h"
#include "otcoverg.h"
#include "otutil.h"

/* ========================================================================= */



#if defined(TS_OT_DUMP) || defined(OT_MALLOC_TABLE_MODEL)

struct TsOtAttachPoint_
{
    TsUInt16 pointCount;
    TsOtArrayOf(TsUInt16) pointIndex;
};

TsOtTypedef(TsOtAttachPoint);

struct TsOtAttachList_
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 glyphCount;
    TsOtOffsetP(TsOtAttachPoint) attachPoint;
};

TsOtTypedef(TsOtAttachList);


static TsUInt8 *
TsOtAttachPoint_init(TsOtAttachPoint *, TsUInt8 *, TsUInt8 *);
#endif




#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtAttachPoint_done(TsOtAttachPoint *);
#endif

/* ========================================================================= */



#ifdef OT_MALLOC_TABLE_MODEL
static TsOtAttachList *
TsOtAttachList_new(TsUInt8 *);

static void
TsOtAttachList_delete(TsOtAttachList *);
#endif

/* ========================================================================= */

typedef struct
{
    TsInt16 coordinate;
} TsOtCaretValueFmt1;

/* ========================================================================= */

typedef struct
{
    TsUInt16 caretValuePoint;
} TsOtCaretValueFmt2;

/* ========================================================================= */

typedef struct
{
    TsInt16 coordinate;
    TsOtOffsetS(TsOtDeviceTable) deviceTable;
} TsOtCaretValueFmt3;

/* ========================================================================= */

struct TsOtCaretValue_
{
    TsUInt16 format;
    union
    {
        TsOtCaretValueFmt1 f1;
        TsOtCaretValueFmt2 f2;
        TsOtCaretValueFmt3 f3;
    } u;
};

TsOtTypedef(TsOtCaretValue);

static TsUInt8 *
TsOtCaretValue_init(TsOtCaretValue *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtCaretValue_done(TsOtCaretValue *);
#endif

/* ========================================================================= */

struct TsOtLigGlyph_
{
    TsUInt16 caretCount;
    TsOtOffsetP(TsOtCaretValue) caretValue;
};

TsOtTypedef(TsOtLigGlyph);

static TsUInt8 *
TsOtLigGlyph_init(TsOtLigGlyph *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLigGlyph_done(TsOtLigGlyph *);
#endif

/* ========================================================================= */

struct TsOtLigCaretList_
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 ligGlyphCount;
    TsOtOffsetP(TsOtLigGlyph) ligGlyph;
};

TsOtTypedef(TsOtLigCaretList);

static TsUInt8 *
TsOtLigCaretList_init(TsOtLigCaretList *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
static TsOtLigCaretList *
TsOtLigCaretList_new(TsUInt8 *);

static void
TsOtLigCaretList_delete(TsOtLigCaretList *);
#endif

/* ========================================================================= */

struct TsOtGDEFHeader_
{
    TsFixed version;
    TsOtOffsetV(TsOtGlyphClassDef) glyphClassDef;
    TsOtOffsetV(TsOtAttachList) attachList;
    TsOtOffsetV(TsOtLigCaretList) ligCaretList;
    TsOtOffsetV(TsOtClassDef) markAttachClassDef;
};

/* ========================================================================= */

static TsUInt8 *
TsOtGDEFHeader_init(TsOtGDEFHeader *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset glyphClassDef;
    TsOtOffset attachList;
    TsOtOffset ligCaretList;
    TsOtOffset markAttachClassDef;

    h->version = (TsFixed)TS_COPYL(b);
    glyphClassDef = TS_COPYW(b);
    attachList = TS_COPYW(b);
    ligCaretList = TS_COPYW(b);
    markAttachClassDef = TS_COPYW(b);

    h->glyphClassDef = TsOtNewOffsetObject(TsOtGlyphClassDef, begin, glyphClassDef);

    h->attachList = TsOtNewOffsetObject(TsOtAttachList, begin, attachList);

    h->ligCaretList = TsOtNewOffsetObject(TsOtLigCaretList, begin, ligCaretList);

    h->markAttachClassDef = TsOtNewOffsetObject(TsOtClassDef, begin, markAttachClassDef);

    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
TsOtGDEFHeader *
TsOtGDEFHeader_new(TsOtGDEFTable *b)
{
    TsOtBeginNew(TsOtGDEFHeader);

    return(h);
}
#endif

TsOtGlyphClass
TsOtGDEFHeader_getGlyphClass(TsOtTableRef(TsOtGDEFHeader), TsOtGlyphID gid)
{
    TsOtBeInitialize(TsOtGDEFHeader);

    if (h->glyphClassDef != 0)
    {
        return((TsOtGlyphClass)TsOtGlyphClassDef_get(TsOtOffsetVRef(h->glyphClassDef), gid));
    }
    else return(TsOtGC_ZERO);
}

static void
TsOtCaretValue_getPoint(TsOtTableRef(TsOtCaretValue),
                        TsOtGlyphID gid,
                        TS_CONST TsOtScaledFont *scaledFont,
                        TsPoint *point)
{
    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;

    TsOtBeInitialize(TsOtCaretValue);

    if (!TsOtScaledFont_getGPOSscale(scaledFont, gid, &du, &matrix, &xppm, &yppm))
    {
        return;
    }
    switch (h->format)
    {
    case 1:
        {
            TsFixed xp, yp;

            TsOtScaledFont_designUnits2pixels(scaledFont,
                                              ((TsUInt32)(du)<<16), &matrix,
                                              h->u.f1.coordinate,
                                              h->u.f1.coordinate,
                                              &xp, &yp);
            point->x = TsFixed_round(xp);
            point->y = TsFixed_round(yp);
            break;
        }
    case 2:
        {
            TsFixed26_6 x, y;

            if (!TsOtScaledFont_getGPOSpoint(scaledFont, gid,
                                             h->u.f2.caretValuePoint, &x, &y))
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("ERROR -- CAN'T getGPOSpoint!\n"));
#endif
            }
            else
            {
                point->x = TS_OT_FIXED26_6_ASYMMETRIC_ROUND_HALF_UP(x);
                point->y = TS_OT_FIXED26_6_ASYMMETRIC_ROUND_HALF_UP(y);
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("getGPOSpoint x, y %d, %d\n", point->x, point->y));
#endif
            }
            break;
        }
    case 3:
        {
            TsFixed xp, yp;

            TsOtScaledFont_designUnits2pixels(scaledFont,
                                              ((TsUInt32)(du)<<16), &matrix,
                                              h->u.f3.coordinate,
                                              h->u.f3.coordinate,
                                              &xp, &yp);
            point->x = TsFixed_round(xp);
            point->y = TsFixed_round(yp);
            {
                TsFixed xsize;
                TsUInt16 xppem;
                TsInt16 xAdjust;    /* pixels */
                xsize = xppm;
                xppem = (TsUInt16)TsFixed_round(xsize);
                xAdjust = TsOtDeviceTable_get(TsOtOffsetSRef(h->u.f3.deviceTable), xppem);
                point->x = point->x + xAdjust;
            }
            {
                TsFixed ysize;
                TsUInt16 yppem;
                TsInt16 yAdjust;    /* pixels */
                ysize = yppm;
                yppem = (TsUInt16)TsFixed_round(ysize);
                yAdjust = TsOtDeviceTable_get(TsOtOffsetSRef(h->u.f3.deviceTable), yppem);
                point->y = point->y + yAdjust;
            }
            break;
        }
    default:
        point->x = point->y = 0;
        break;
    }
}

static TsInt32
TsOtLigGlyph_getPoints(TsOtTableRef(TsOtLigGlyph),
                       TsOtGlyphID gid,
                       TS_CONST TsOtScaledFont *scaledFont,
                       TsUInt16 aLen, TsPoint *array)
{
    TsIndex i;

    TsOtBeInitialize(TsOtLigGlyph);

    if (h->caretCount > aLen) return(-(h->caretCount));

    for (i = 0; i < h->caretCount; i++)
    {
        TsOtCaretValue_getPoint(TsOtOffsetPRef(h->caretValue, i),
                                gid,
                                scaledFont,
                                array + i);
    }
    return(h->caretCount);
}

static TsInt32
TsOtLigCaretList_getPoints(TsOtTableRef(TsOtLigCaretList),
                           TsOtGlyphID gid,
                           TS_CONST TsOtScaledFont *scaledFont,
                           TsUInt16 aLen, TsPoint *array)
{
    TsUInt16 covInd;

    TsOtBeInitialize(TsOtLigCaretList);

    if (TsOtCoverage_contains(TsOtOffsetSRef(h->coverage), gid, &covInd))
    {
        return(TsOtLigGlyph_getPoints(TsOtOffsetPRef(h->ligGlyph, covInd),
                                      gid,
                                      scaledFont,
                                      aLen, array));
    }
    else return(0);
}

TsInt32
TsOtGDEFHeader_getLigCaretPoints(TsOtTableRef(TsOtGDEFHeader),
                                 TsOtGlyphID gid,
                                 TS_CONST TsOtScaledFont *scaledFont,
                                 TsUInt16 aLen, TsPoint *array)
{
    TsOtBeInitialize(TsOtGDEFHeader);

    if (h->ligCaretList != 0)
    {
        return(TsOtLigCaretList_getPoints(TsOtOffsetVRef(h->ligCaretList),
                                          gid,
                                          scaledFont,
                                          aLen, array));
    }
    else return(0);
}

TsUInt16
TsOtGDEFHeader_getMarkAttachClass(TsOtTableRef(TsOtGDEFHeader),
                                  TsOtGlyphID gid)
{
    TsOtBeInitialize(TsOtGDEFHeader);

    if (h->markAttachClassDef != 0)
    {
        return(TsOtClassDef_get(TsOtOffsetVRef(h->markAttachClassDef), gid));
    }
    else return(0);
}

#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtGDEFHeader_delete(TsOtGDEFHeader *h)
{
    if (h->glyphClassDef != NULL)
    {
        TsOtGlyphClassDef_delete(h->glyphClassDef);
    }
    if (h->attachList != NULL)
    {
        TsOtAttachList_delete(h->attachList);
    }
    if (h->ligCaretList != NULL)
    {
        TsOtLigCaretList_delete(h->ligCaretList);
    }
    if (h->markAttachClassDef != NULL)
    {
        TsOtClassDef_delete(h->markAttachClassDef);
    }
    TS_SET_MEMSTR(NULL, "TsOtGDEFHeader_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

#if defined(TS_OT_DUMP) || defined(OT_MALLOC_TABLE_MODEL)
static TsUInt8 *
TsOtAttachList_init(TsOtAttachList *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;

    coverage = TS_COPYW(b);

    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, coverage);

    h->glyphCount = TS_COPYW(b);

    h->attachPoint = TsOtNewOffsetArray(TsOtAttachPoint, begin, b, h->glyphCount);

    return(b);
}
#endif

#ifdef OT_MALLOC_TABLE_MODEL
static TsOtAttachList *
TsOtAttachList_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtAttachList);

    return(h);
}

static void
TsOtAttachList_delete(TsOtAttachList *h)
{
    TsOtCoverage_done(&h->coverage);

    TsOtDeleteArray(h->attachPoint, TsOtAttachPoint, h->glyphCount);

    TS_SET_MEMSTR(NULL, "TsOtAttachList_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

#if defined(TS_OT_DUMP) || defined(OT_MALLOC_TABLE_MODEL)
static TsUInt8 *
TsOtAttachPoint_init(TsOtAttachPoint *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->pointCount = TS_COPYW(b);
    h->pointIndex = TsOtNewArray(TsUInt16, begin, b, h->pointCount);
    return(b);
}
#endif

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtAttachPoint_done(TsOtAttachPoint *h)
{
    TsOtDeleteArray(h->pointIndex, TsUInt16, h->pointCount);
}
#endif

static TsUInt8 *
TsOtLigCaretList_init(TsOtLigCaretList *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;

    coverage = TS_COPYW(b);

    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, coverage);

    h->ligGlyphCount = TS_COPYW(b);

    h->ligGlyph = TsOtNewOffsetArray(TsOtLigGlyph, begin, b, h->ligGlyphCount);

    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static TsOtLigCaretList *
TsOtLigCaretList_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtLigCaretList);

    return(h);
}

static void
TsOtLigCaretList_delete(TsOtLigCaretList *h)
{
    TsOtCoverage_done(&h->coverage);

    TsOtDeleteArray(h->ligGlyph, TsOtLigGlyph, h->ligGlyphCount);

    TS_SET_MEMSTR(NULL, "TsOtLigCaretList_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

static TsUInt8 *
TsOtLigGlyph_init(TsOtLigGlyph *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->caretCount = TS_COPYW(b);
    h->caretValue = TsOtNewOffsetArray(TsOtCaretValue, begin, b, h->caretCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLigGlyph_done(TsOtLigGlyph *h)
{
    TsOtDeleteArray(h->caretValue, TsOtCaretValue, h->caretCount);
}
#endif

static TsUInt8 *
TsOtCaretValue_init(TsOtCaretValue *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->format = TS_COPYW(b);
    switch (h->format)
    {
    case 1:
        {
            h->u.f1.coordinate = (TsInt16)TS_COPYW(b);
            break;
        }
    case 2:
        {
            h->u.f2.caretValuePoint = TS_COPYW(b);
            break;
        }
    case 3:
        {
            TsOtOffset deviceTable;
            h->u.f3.coordinate = (TsInt16)TS_COPYW(b);
            deviceTable = TS_COPYW(b);
            TsOtOffsetObject(TsOtDeviceTable, h->u.f3.deviceTable, begin, deviceTable);
            break;
        }
    default:
        TS_MEMSET(&h->u, 0,
                  sizeof(TsOtCaretValue) - offsetof(TsOtCaretValue, u));
        TS_OT_MALFORMED_TABLE("TsOtCaretValue_init", "Unknown caret value format");
        break;
    }
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtCaretValue_done(TsOtCaretValue *h)
{
    switch (h->format)
    {
    case 1:
        break;
    case 2:
        break;
    case 3:
        TsOtDeviceTable_done(&h->u.f3.deviceTable);
        break;
    default:
        break;
    }
}
#endif

#ifdef TS_OT_DUMP

static void
TsOtAttachPoint_dump(TsOtTableRef(TsOtAttachPoint));

static void
TsOtAttachList_dump(TsOtTableRef(TsOtAttachList));

static void
TsOtCaretValue_dump(TsOtTableRef(TsOtCaretValue));

static void
TsOtLigGlyph_dump(TsOtTableRef(TsOtLigGlyph));

static void
TsOtLigCaretList_dump(TsOtTableRef(TsOtLigCaretList));

void
TsOtGDEFHeader_dump(TsOtTableRef(TsOtGDEFHeader))
{
    TsOtBeInitialize(TsOtGDEFHeader);

    TS_OT_PRINT_VERSION(h->version);

    if (h->glyphClassDef != 0)
        TsOtGlyphClassDef_dump(TsOtOffsetVRef(h->glyphClassDef));
    else TS_OT_PRINT(("NO Glyph Class Definition Table\n"));

    if (h->attachList != 0)
        TsOtAttachList_dump(TsOtOffsetVRef(h->attachList));
    else TS_OT_PRINT(("NO Attachment List Table\n"));

    if (h->ligCaretList != 0)
        TsOtLigCaretList_dump(TsOtOffsetVRef(h->ligCaretList));
    else TS_OT_PRINT(("NO Ligature Caret List Table\n"));

    if (h->markAttachClassDef != 0)
        TsOtClassDef_dump(TsOtOffsetVRef(h->markAttachClassDef));
    else TS_OT_PRINT(("NO Mark Attachment Class Definition Table\n"));
}

static void
TsOtAttachList_dump(TsOtTableRef(TsOtAttachList))
{
    TsIndex i;

    TsOtBeInitialize(TsOtAttachList);

    TS_OT_PRINT(("Attachment List Table\n"));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    for (i = 0; i < h->glyphCount; i++)
    {
        TsOtAttachPoint_dump(TsOtOffsetPRef(h->attachPoint, i));
    }
}

static void
TsOtAttachPoint_dump(TsOtTableRef(TsOtAttachPoint))
{
    TsIndex i;

    TsOtInitialize(TsOtAttachPoint);

    TS_OT_PRINT(("\tAttach Point point count %u : ", h->pointCount));
    for (i = 0; i < h->pointCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->pointIndex,
                                           i, TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
}

static void
TsOtLigCaretList_dump(TsOtTableRef(TsOtLigCaretList))
{
    TsIndex i;

    TsOtBeInitialize(TsOtLigCaretList);

    TS_OT_PRINT(("Ligature Caret List Table\n"));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    TS_OT_PRINT(("Ligature glyph count = %d\n", h->ligGlyphCount));
    for (i = 0; i < h->ligGlyphCount; i++)
    {
        TsOtLigGlyph_dump(TsOtOffsetPRef(h->ligGlyph, i));
    }
}

static void
TsOtLigGlyph_dump(TsOtTableRef(TsOtLigGlyph))
{
    TsIndex i;

    TsOtBeInitialize(TsOtLigGlyph);

    TS_OT_PRINT(("Caret value count = %d\n", h->caretCount));
    for (i = 0; i < h->caretCount; i++)
    {
        TsOtCaretValue_dump(TsOtOffsetPRef(h->caretValue, i));
    }
}

static void
TsOtCaretValue_dump(TsOtTableRef(TsOtCaretValue))
{
    TsOtBeInitialize(TsOtCaretValue);

    switch (h->format)
    {
    case 1:
        {
            TS_OT_PRINT(("Caret Value coordinate: %d\n", h->u.f1.coordinate));
            break;
        }
    case 2:
        {
            TS_OT_PRINT(("Caret Value point: %u\n", h->u.f2.caretValuePoint));
            break;
        }
    case 3:
        {
            TS_OT_PRINT(("Caret Value coordinate: %d with device table...\n", h->u.f3.coordinate));
            TsOtDeviceTable_dump(TsOtOffsetSRef(h->u.f3.deviceTable));
            break;
        }
    default:
        TS_OT_MALFORMED_TABLE("TsOtCaretValue_dump", "Unknown caret value format");
        break;
    }
}

#endif /* TS_OT_DUMP */
