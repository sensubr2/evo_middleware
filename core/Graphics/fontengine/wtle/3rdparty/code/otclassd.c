/*****************************************************************************
 *
 *  otclassd.c - OpenType layout class definition table implementation.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otclassd.h"
#include "otutil.h"

/* ========================================================================= */

struct TsOtClassRangeRecord_
{
    TsOtGlyphID start;
    TsOtGlyphID end;
    TsUInt16 theClass;
};

#define TsOtClassRangeRecord_OTLsize 6

static TsUInt8 *
TsOtClassRangeRecord_init(TsOtClassRangeRecord *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtClassRangeRecord_done(TsOtClassRangeRecord *);
#endif

/* ========================================================================= */

static TsUInt8 *
TsOtClassRangeRecord_init(TsOtClassRangeRecord *h, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
    h->start = TS_COPYW(b);
    h->end = TS_COPYW(b);
    h->theClass = TS_COPYW(b);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtClassRangeRecord_done(TsOtClassRangeRecord *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
}
#endif

static TsBool
TsOtClassRangeRecord_contains(TsOtTableRef(TsOtClassRangeRecord),
                              TsOtGlyphID g, TsUInt16 *cp)
{
    TsOtInitialize(TsOtClassRangeRecord);

    if ((h->start <= g) && (g <= h->end))
    {
        *cp = h->theClass;
        return(TRUE);
    }
    else return(FALSE);
}

#ifdef OT_MALLOC_TABLE_MODEL
/*
static TsOtGlyphID
TsOtClassRangeRecord_getStart(TsOtClassRangeRecord *h)
{
    * expanding previous "call": TsOtInitialize(TsOtClassRangeRecord); *
    return(h->start);
}
*/
#define TsOtClassRangeRecord_getStart(h) (h)->start
#else
/*
static TsOtGlyphID
TsOtClassRangeRecord_getStart(TsByte *b)
{
    * expanding previous "call": TsOtInitialize(TsOtClassRangeRecord); *
    return(TS_GETW(b));
}
*/
#define TsOtClassRangeRecord_getStart(b) TS_GETW(b)
#endif

TsUInt8 *
TsOtClassDef_init(TsOtClassDef *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->classFormat = TS_COPYW(b);

    switch (h->classFormat)
    {
    case 1:
        {
            h->u.f1.startGlyph = TS_COPYW(b);
            h->u.f1.glyphCount = TS_COPYW(b);
            h->u.f1.classValues = TsOtNewArray(TsUInt16, begin,
                                               b, h->u.f1.glyphCount);
            break;
        }
    case 2:
        {
            h->u.f2.classRangeCount = TS_COPYW(b);
            h->u.f2.classRangeRecords = TsOtNewArray(TsOtClassRangeRecord, begin,
                                                     b, h->u.f2.classRangeCount);
            break;
        }
    default:
        TS_OT_MALFORMED_TABLE("TsOtClassDef_new", "Unknown class format");
        break;
    }
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
TsOtClassDef *
TsOtClassDef_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtClassDef);

    return(h);
}

void
TsOtClassDef_done(TsOtClassDef *h)
{
    switch (h->classFormat)
    {
    case 1:
        TsOtDeleteArray(h->u.f1.classValues, TsUInt16,
                        h->u.f1.glyphCount);
        break;
    case 2:
        TsOtDeleteArray(h->u.f2.classRangeRecords, TsOtClassRangeRecord,
                        h->u.f2.classRangeCount);
        break;
    default:
        break;
    }
}

void
TsOtClassDef_delete(TsOtClassDef *h)
{
    TsOtClassDef_done(h);
    TS_SET_MEMSTR(NULL, "TsOtClassDef_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

static TsUInt32
classDefBinarySearch(TsOtGlyphID glyph,
             TS_CONST TsOtTable(TsOtClassRangeRecord) *array, TsUInt16 count)
{
    TsUInt32 low, mid, high;

    low = 0;
    high = count;
    while ((low + 1) != high)
    {
        mid = (low + high) >> 1;
        {
            if(glyph < TsOtClassRangeRecord_getStart(
                            TsOtArrayOfRef(array,
                                           mid,
                                           TsOtSizeOf(TsOtClassRangeRecord))))
                high = mid;
            else
                low = mid;
        }
    }
    return(low);
}

TsUInt16
TsOtClassDef_get(TsOtTableRef(TsOtClassDef), TsOtGlyphID g)
{
    TsOtInitialize(TsOtClassDef);

    switch (h->classFormat)
    {
    case 1:
        {
            if ((h->u.f1.startGlyph <= g) &&
                (g < (h->u.f1.startGlyph + h->u.f1.glyphCount)))
            {
                return(TsOtArrayOfVal(h->u.f1.classValues,
                                      g - h->u.f1.startGlyph,
                                      TsOtSizeOf(TsUInt16)));
            }
            break;
        }
    case 2:
        {
            if(h->u.f2.classRangeCount != 0)
            {
                TsUInt32 i;
                TsUInt16 theClass;

                i = classDefBinarySearch(g,
                                         h->u.f2.classRangeRecords,
                                         h->u.f2.classRangeCount);
                if (TsOtClassRangeRecord_contains(
                           TsOtArrayOfRef(h->u.f2.classRangeRecords,
                                          i, TsOtSizeOf(TsOtClassRangeRecord)),
                                                      g, &theClass))
                    {
                        return(theClass);
                    }
            }
            break;
        }
    default:
        break;
    }
    return(0);
}

#ifdef TS_OT_DUMP

static void
TsOtClassRangeRecord_dump(TsOtTableRef(TsOtClassRangeRecord))
{
    TsOtInitialize(TsOtClassRangeRecord);

    TS_OT_PRINT(("\t\tstart, end, class = %u, %u, %u\n", h->start, h->end, h->theClass));
}

void
TsOtClassDef_dump(TsOtTableRef(TsOtClassDef))
{
    TsIndex i;

    TsOtInitialize(TsOtClassDef);

    TS_OT_PRINT(("Class Definition format %u\n", h->classFormat));
    switch (h->classFormat)
    {
    case 1:
        {
            TS_OT_PRINT(("\tstart glyph %u\n", h->u.f1.startGlyph));
            TS_OT_PRINT(("\tglyph count %u : ", h->u.f1.glyphCount));
            for (i = 0; i < h->u.f1.glyphCount; i++)
            {
                TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->u.f1.classValues,
                                                   i,
                                                   TsOtSizeOf(TsUInt16))));
            }
            TS_OT_PRINT(("\n"));
            break;
        }
    case 2:
        {
            TS_OT_PRINT(("\tclass range count %u\n", h->u.f2.classRangeCount));
            for (i = 0; i < h->u.f2.classRangeCount; i++)
            {
                TsOtClassRangeRecord_dump(TsOtArrayOfRef(h->u.f2.classRangeRecords, i, TsOtSizeOf(TsOtClassRangeRecord)));
            }
            break;
        }
    default:
        TS_OT_MALFORMED_TABLE("TsOtClassDef_dump", "Unknown class format");
        break;
    }
}

#endif /* TS_OT_DUMP */
