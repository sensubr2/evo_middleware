/*****************************************************************************
 *
 *  pvshaper_aat.h - Shaping Engine private interface
 *
 *  Copyright (C) 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#if !defined(TS_NO_MORX) || !defined(TS_NO_KERX)

#include "tsshaperapi.h"

#ifdef TS_ENABLE_AAT_BOUNDS_CHECKING
static TsUInt32 range_beg = 0;
static TsUInt32 range_end = 0;

#define DEFINE_BOUNDS_CHECKING_LOCAL_VAR()    \
    TsUInt32 range_beg = 0;                   \
    TsUInt32 range_end = 0xFFFFFFFF;

static TsUInt32 setErr(TsResult *result) { *result=TS_ERR_AAT_OUT_OF_BOUNDS; return 0; }

#define SET_AAT_RANGE(_beg, _len) \
    range_beg = _beg;         \
    range_end = _beg + _len;

#define AAT_UINT16(x) (TsUInt16)((((TsUInt32)(x) >= range_beg) && ((TsUInt32)(x) < range_end)) ? ((bytes[(x)] << 8) | (bytes[(x)+1])) : setErr(&result))
#define AAT_UINT32(x) ((((TsUInt32)(x) >= range_beg) && ((TsUInt32)(x) < range_end)) ? (((TsUInt32)bytes[(x)] << 24) | (bytes[(x)+1] << 16) | (bytes[(x) + 2] << 8) | (bytes[(x)+3])) : (TsUInt32)setErr(&result))
#define AAT_INT16(x) (TsInt16)((((TsUInt32)(x) >= range_beg) && ((TsUInt32)(x) < range_end)) ? ((bytes[(x)] << 8) | (bytes[(x)+1])) : setErr(&result))
#define TS_CHECK_AAT_RESULT(result) TS_CHECK_RESULT(result)
#else
#define DEFINE_BOUNDS_CHECKING_LOCAL_VAR()
#define TS_CHECK_AAT_RESULT(result) TS_UNUSED_PARAMETER(result);
#define SET_AAT_RANGE(_beg, _len) TS_UNUSED_PARAMETER(_len);
#define AAT_UINT32(x) (((TsUInt32)bytes[(x)] << 24) | (bytes[(x)+1] << 16) | (bytes[(x) + 2] << 8) | (bytes[(x)+3]))
#define AAT_UINT16(x) ((bytes[(x)] << 8) | (bytes[(x)+1]))
#define AAT_INT16(x) (TsInt16)((bytes[(x)] << 8) | (bytes[(x)+1]))
#endif

#define TS_AAT_LOOKUP_TABLE_FORMAT_0_SIMPLE_ARRAY   0x00 /* Simple array format. The lookup data is an array of lookup values, indexed by glyph index. */
#define TS_AAT_LOOKUP_TABLE_FORMAT_2_SEGMENT_SINGLE 0x02 /* Segment single format. Each non-overlapping segment has a single lookup value that applies to all glyphs in the segment. A segment is defined as a contiguous range of glyph indexes. */
#define TS_AAT_LOOKUP_TABLE_FORMAT_4_SEGMENT_ARRAY  0x04 /* Segment array format. A segment mapping is performed (as with Format 2), but instead of a single lookup value for all the glyphs in the segment, each glyph in the segment gets its own separate lookup value. */
#define TS_AAT_LOOKUP_TABLE_FORMAT_6_SINGLE_TABLE   0x06 /* Single table format. The lookup data is a sorted list of <glyph index,lookup value> pairs. */
#define TS_AAT_LOOKUP_TABLE_FORMAT_8_TRIMMED_ARRAY  0x08 /* Trimmed array format. The lookup data is a simple trimmed array indexed by glyph index. */

#define TS_AAT_CLASS_END_OF_TEXT   0   /* End of text.   -- This class should not appear in the class array. */
#define TS_AAT_CLASS_OUT_OF_BOUNDS 1   /* Out of bounds. -- All glyph indexes that are less than firstGlyph, or greater than or equal to firstGlyph plus nGlyphs will automatically be assigned class code 1. Class code 1 may also appear in the class array. */
#define TS_AAT_CLASS_DELETED_GLYPH 2   /* Deleted glyph. -- Sometimes contextual processing removes a glyph from the glyph array by changing its glyph index to the deleted glyph index, 0xFFFF. This glyph code is automatically assigned class "deleted," which should not appear in the class array. */
/* As WTLE do shaping prior to bidi reordering, hence in bidi cases we cannot predict the Start and End of Lines. Hence we cannot process end of line class.*/
/* #define TS_AAT_CLASS_END_OF_LINE   3   *//* End of line.   -- This class should not appear in the class array. */

typedef TsResult (*Ts_AAT_Lookup)(void *aat, TsUInt16 lookupIndex, TsUInt32 offsetToTable, TsUInt32 tableLength, TsUInt16 *lookupValue);

TsResult Ts_getAATLookupFunc(TsUInt16 lookupFormat, Ts_AAT_Lookup *lookupFunc);

#endif

