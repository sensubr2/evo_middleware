/*****************************************************************************
 *
 *  otclassd.h - OpenType class definition table declarations.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#ifndef OTCLASSD_H
#define OTCLASSD_H

#include "ottypes.h"

TS_BEGIN_HEADER

struct TsOtClassRangeRecord_;
TsOtTypedef(TsOtClassRangeRecord);

typedef struct
{
    TsOtGlyphID startGlyph;
    TsUInt16 glyphCount;
    TsOtArrayOf(TsUInt16) classValues;
} TsOtClassDefFmt1;

typedef struct
{
    TsUInt16 classRangeCount;
    TsOtArrayOf(TsOtClassRangeRecord) classRangeRecords;
} TsOtClassDefFmt2;

struct TsOtClassDef_
{
    TsUInt16 classFormat;
    union
    {
        TsOtClassDefFmt1 f1;
        TsOtClassDefFmt2 f2;
    } u;
};

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout Class Definition table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtClassDef);

/******************************************************************************
 *
 *  Creates a new TsOtClassDef object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT table data.
 *
 *  Return value:
 *      TsOtClassDef * or NULL if error.
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
TsOtClassDef *
TsOtClassDef_new(TsUInt8 *);
#endif

TsUInt8 *
TsOtClassDef_init(TsOtClassDef *h, TsUInt8 *begin, TsUInt8 *b);

/******************************************************************************
 *
 *  Get the class value associated with a glyph ID.
 *
 *  Parameters:
 *      TsOtClassDef *      - [in] this
 *      TsOtGlyphID         - [in] glyph ID to look up for class value
 *
 *  Return value:
 *      TsUInt16 representing class value.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtClassDef_get(TsOtTableRef(TsOtClassDef), TsOtGlyphID);

#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtClassDef_done(TsOtClassDef *h);

void
TsOtClassDef_delete(TsOtClassDef *);
#endif

/******************************************************************************
 *
 *  Summary:
 *      Enumerated class values for TsOtGlyphClassDef class table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *      Representation of classes as one of ZERO, BASE, LIGATURE, MARK, or
 *      COMPONENT, with values, 0, 1, 2, 3, or 4, respectively, used for
 *      specific form of class definition table used by GDEF.
 *
 *  <GROUP opentype>
 *
 */
typedef enum
{
    TsOtGC_ZERO,
    TsOtGC_BASE,
    TsOtGC_LIGATURE,
    TsOtGC_MARK,
    TsOtGC_COMPONENT
} TsOtGlyphClass;

/******************************************************************************
 *
 *  Summary:
 *      Specific form of OT layout Class Definition table used in GDEF.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *      Always represents class as one of ZERO, BASE, LIGATURE, MARK, or
 *      COMPONENT, with values, 0, 1, 2, 3, or 4, respectively.
 *
 *  <GROUP opentype>
 *
 */
typedef TsOtClassDef TsOtGlyphClassDef;

/******************************************************************************
 *
 *  Creates a new TsOtGlyphClassDef object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT table data.
 *
 *  Return value:
 *      TsOtGlyphClassDef * or NULL if error.
 *
 *  <GROUP opentype>
 */
#define TsOtGlyphClassDef_new(x) TsOtClassDef_new(x)

/******************************************************************************
 *
 *  Get the glyph class value associated with a glyph ID.
 *
 *  Parameters:
 *      TsOtGlyphClassDef * - [in] this
 *      TsOtGlyphID         - [in] glyph ID to look up for glyph class value
 *
 *  Return value:
 *      TsOtGlyphClass enumeration value representing glyph class.
 *
 *  <GROUP opentype>
 */
#define TsOtGlyphClassDef_get(x, y) TsOtClassDef_get(x, y)

#define TsOtGlyphClassDef_delete(x) TsOtClassDef_delete(x)

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Dump/print all data known to the TsOtClassDef object.
 *
 *  Parameters:
 *      TsOtClassDef *      - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtClassDef_dump(TsOtTableRef(TsOtClassDef));

#define TsOtGlyphClassDef_dump(x) TsOtClassDef_dump(x)

#endif /* TS_OT_DUMP */

TS_END_HEADER

#endif /* OTCLASSD_H */
