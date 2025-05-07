/*****************************************************************************
 *
 *  otcoverg.h - OpenType common coverage table format declaration.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#ifndef OTCOVERG_H
#define OTCOVERG_H

#include "ottypes.h"

TS_BEGIN_HEADER

struct TsOtRangeRecord_;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout coverage table's TsOtRangeRecord subtable.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 */
TsOtTypedef(TsOtRangeRecord);

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout coverage table's format 1-specific data.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 */
typedef struct
{
    TsUInt16 glyphCount;
    TsOtArrayOf(TsOtGlyphID) glyphArray;
} TsOtCoverageFmt1;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout coverage table's format 2-specific data.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 */
typedef struct
{
    TsUInt16 rangeCount;
    TsOtArrayOf(TsOtRangeRecord) rangeRecord;
} TsOtCoverageFmt2;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout coverage table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 */
struct TsOtCoverage_
{
    TsUInt16 coverageFormat;
    union
    {
        TsOtCoverageFmt1 f1;
        TsOtCoverageFmt2 f2;
    } u;
};

TsOtTypedef(TsOtCoverage);

/* ========================================================================= */

#ifdef OT_MALLOC_TABLE_MODEL
/******************************************************************************
 *
 *  Creates a new TsOtCoverage object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT coverage table data.
 *
 *  Return value:
 *      TsOtCoverage * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtCoverage *
TsOtCoverage_new(TsUInt8 *);
#endif

/******************************************************************************
 *
 *  Initializes an already allocated TsOtCoverage object.
 *
 *  Parameters:
 *      TsOtCoverage *      - [in] this
 *      TsUInt8 *begin      - [in] pointer into buffer where parent object begins.
 *      TsUInt8 *b          - [in] pointer to raw OT coverage table data buffer.
 *
 *  Return value:
 *      TsUInt8 * to raw OT data immediately following coverage table in buffer.
 *
 *  <GROUP opentype>
 */
TsUInt8 *
TsOtCoverage_init(TsOtCoverage *, TsUInt8 *begin, TsUInt8 *b);

/******************************************************************************
 *
 *  Determines if coverage table includes glyph ID and provides coverage index.
 *
 *  Parameters:
 *      TsOtCoverage *      - [in] this
 *      TsOtGlyphID         - [in] glyph ID of interest
 *      TsUInt16 *covIndex  - [out] pointer to storage for coverage index
 *
 *  Return value:
 *      TsBool, TRUE or FALSE.  If TRUE, the coverage index will be provided
 *      via the TsUInt16 pointer parameter.  If FALSE, the pointer is not used.
 *
 *  <GROUP opentype>
 */
TsBool
TsOtCoverage_contains(TsOtTableRef(TsOtCoverage), TsOtGlyphID, TsUInt16 *covIndex);

#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtCoverage_done(TsOtCoverage *);

void
TsOtCoverage_delete(TsOtCoverage *);
#endif

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Dumps/prints all information known to TsOtCoverage object.
 *
 *  Parameters:
 *      TsOtCoverage *      - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtCoverage_dump(TsOtTableRef(TsOtCoverage));

#endif /* TS_OT_DUMP */

TS_END_HEADER

#endif /* OTCOVERG_H */
