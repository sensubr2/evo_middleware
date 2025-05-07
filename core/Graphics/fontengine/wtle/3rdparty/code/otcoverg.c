/*****************************************************************************
 *
 *  otcoverg.c - OpenType layout coverage table implementation.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otcoverg.h"
#include "otutil.h"

struct TsOtRangeRecord_
{
    TsOtGlyphID start;
    TsOtGlyphID end;
    TsUInt16 startCoverageIndex;
};

#define TsOtRangeRecord_OTLsize 6

static TsUInt8 *
TsOtRangeRecord_init(TsOtRangeRecord *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtRangeRecord_done(TsOtRangeRecord *);
#endif

/* ========================================================================= */

#ifdef OT_MALLOC_TABLE_MODEL
TsOtCoverage *
TsOtCoverage_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtCoverage);

    return(h);
}

void
TsOtCoverage_delete(TsOtCoverage *h)
{
    TsOtCoverage_done(h);

    TS_SET_MEMSTR(NULL, "TsOtCoverage_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}

void
TsOtCoverage_done(TsOtCoverage *h)
{
    switch (h->coverageFormat)
    {
    case 1:
        TsOtDeleteArray(h->u.f1.glyphArray, TsOtGlyphID,
                        h->u.f1.glyphCount);
        break;
    case 2:
        TsOtDeleteArray(h->u.f2.rangeRecord, TsOtRangeRecord,
                        h->u.f2.rangeCount);
        break;
    default:
        break;
    }
}
#endif

TsUInt8 *
TsOtCoverage_init(TsOtCoverage *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->coverageFormat = TS_COPYW(b);

    switch (h->coverageFormat)
    {
    case 1:
        {
            h->u.f1.glyphCount = TS_COPYW(b);
            h->u.f1.glyphArray = TsOtNewArray(TsOtGlyphID, begin,
                                          b, h->u.f1.glyphCount);
            break;
        }
    case 2:
        {
            h->u.f2.rangeCount = TS_COPYW(b);
            h->u.f2.rangeRecord = TsOtNewArray(TsOtRangeRecord, begin,
                                           b, h->u.f2.rangeCount);
            break;
        }
    default:
        TS_OT_MALFORMED_TABLE("TsOtCoverage_init", "Unknown coverage format");
        break;
    }
    return(b);
}

static TsUInt8 *
TsOtRangeRecord_init(TsOtRangeRecord *h, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
    h->start = TS_COPYW(b);
    h->end = TS_COPYW(b);
    h->startCoverageIndex = TS_COPYW(b);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtRangeRecord_done(TsOtRangeRecord *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
}
#endif

static TsBool
TsOtRangeRecord_contains(TsOtTableRef(TsOtRangeRecord), TsOtGlyphID g, TsUInt16 *ip)
{
    TsOtInitialize(TsOtRangeRecord);

    if ((h->start <= g) && (g <= h->end))
    {
        *ip = h->startCoverageIndex + g - h->start;
        return(TRUE);
    }
    else return(FALSE);
}

#ifdef OT_MALLOC_TABLE_MODEL
/*
static TsOtGlyphID
TsOtRangeRecord_getStart(TsOtRangeRecord *h)
{
    * expanding previous "call": TsOtInitialize(TsOtRangeRecord); *
    return(h->start);
}
*/
#define TsOtRangeRecord_getStart(h) (h)->start
#else
/*
static TsOtGlyphID
TsOtRangeRecord_getStart(TsByte *b)
{
    * expanding previous "call": TsOtInitialize(TsOtRangeRecord); *
    return(TS_GETW(b));
}
*/
#define TsOtRangeRecord_getStart(b) TS_GETW(b)
#endif

static TsUInt32
GIDbinarySearch(TsOtGlyphID glyph, TS_CONST TsOtTable(TsOtGlyphID) *array, TsUInt16 count)
{
    TsUInt32 high, mid, low;

    low = 0;
    high = count;
    while ((low + 1) != high)
    {
        mid = (high + low) >> 1;

        if (glyph < TsOtArrayOfVal(array, mid, TsOtSizeOf(TsOtGlyphID)))
            high = mid;
        else
            low  = mid;
    }
    return (low);
}

static TsUInt32
coverageBinarySearch(TsOtGlyphID glyph,
             TS_CONST TsOtTable(TsOtRangeRecord) *array, TsUInt16 count)
{
    TsUInt32 low, mid, high;

    low = 0;
    high = count;
    while ((low + 1) != high)
    {
        mid = (low + high) >> 1;
        {
            if(glyph < TsOtRangeRecord_getStart(
                            TsOtArrayOfRef(array,
                                           mid,
                                           TsOtSizeOf(TsOtRangeRecord))))
                high = mid;
            else
                low = mid;
        }
    }
    return(low);
}

TsBool
TsOtCoverage_contains(TsOtTableRef(TsOtCoverage), TsOtGlyphID g, TsUInt16 *ip)
{
    TsOtInitialize(TsOtCoverage);

    switch (h->coverageFormat)
    {
    case 1:
        {
            if(h->u.f1.glyphCount != 0)
            {
                TsUInt32 ind;
                ind = GIDbinarySearch(g, h->u.f1.glyphArray, h->u.f1.glyphCount);
                if(g == TsOtArrayOfVal(h->u.f1.glyphArray, ind, TsOtSizeOf(TsOtGlyphID)))
                {
                    *ip = (TsUInt16)ind;
                    return(TRUE);
                }
            }
            break;
        }
    case 2:
        {
            if(h->u.f2.rangeCount != 0)
            {
                TsUInt32 i;

                i = coverageBinarySearch(g,
                                         h->u.f2.rangeRecord,
                                         h->u.f2.rangeCount);
                if (TsOtRangeRecord_contains(
                           TsOtArrayOfRef(h->u.f2.rangeRecord,
                                          i, TsOtSizeOf(TsOtRangeRecord)),
                                                      g, ip))
                    {
                        return(TRUE);
                    }
            }
            break;
        }
    default:
        break;
    }
    return(FALSE);
}

#ifdef TS_OT_DUMP

static void
TsOtRangeRecord_dump(TsOtTableRef(TsOtRangeRecord))
{
    TsOtInitialize(TsOtRangeRecord);

    TS_OT_PRINT(("\t\t\tstart, end, startCoverageIndex = %u, %u, %u\n", h->start, h->end, h->startCoverageIndex));
}

void
TsOtCoverage_dump(TsOtTableRef(TsOtCoverage))
{
    TsIndex i;

    TsOtInitialize(TsOtCoverage);

    TS_OT_PRINT(("\tCoverage format %u\n", h->coverageFormat));
    switch (h->coverageFormat)
    {
    case 1:
        {
            TS_OT_PRINT(("\t\tglyph count %u : ", h->u.f1.glyphCount));
            for (i = 0; i < h->u.f1.glyphCount; i++)
            {
                TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->u.f1.glyphArray, i,
                                                   TsOtSizeOf(TsOtGlyphID))));
            }
            TS_OT_PRINT(("\n"));
            break;
        }
    case 2:
        {
            TS_OT_PRINT(("\t\tRange count %u\n", h->u.f2.rangeCount));
            for (i = 0; i < h->u.f2.rangeCount; i++)
            {
                TsOtRangeRecord_dump(TsOtArrayOfRef(h->u.f2.rangeRecord, i, TsOtSizeOf(TsOtRangeRecord)));
            }
            break;
        }
    default:
        TS_OT_MALFORMED_TABLE("TsOtCoverage_dump", "Unknown coverage format");
        break;
    }
}

#endif /* TS_OT_DUMP */
