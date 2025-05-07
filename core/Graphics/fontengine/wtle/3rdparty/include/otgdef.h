/*****************************************************************************
 *
 *  otgdef.h - OpenType layout GDEF table header declarations.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#ifndef OTGDEF_H
#define OTGDEF_H

#include "otclassd.h"
#include "otfont.h"
#include "ottypes.h"

TS_BEGIN_HEADER

struct TsOtGDEFHeader_;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout GDEF table header.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
typedef struct TsOtGDEFHeader_ TsOtGDEFHeader;

#ifdef OT_MALLOC_TABLE_MODEL
/******************************************************************************
 *
 *  Creates a new TsOtGDEFHeader object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT GDEF table data.
 *
 *  Return value:
 *      TsOtGDEFHeader * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtGDEFHeader *
TsOtGDEFHeader_new(TsOtGDEFTable *);
#endif

/******************************************************************************
 *
 *  Get enumerated glyph class to which the given glyph ID is assigned.
 *
 *  Parameters:
 *      TsOtGDEFHeader *    - [in] this
 *      TsOtGlyphID         - [in] glyph ID to look up for glyph classification.
 *
 *  Return value:
 *      TsOtGlyphClass enumeration value.
 *
 *  <GROUP opentype>
 */
TsOtGlyphClass
TsOtGDEFHeader_getGlyphClass(TsOtTableRef(TsOtGDEFHeader), TsOtGlyphID);

/******************************************************************************
 *
 *  Get caret points for glyph ID.
 *
 *  Parameters:
 *      TsOtGDEFHeader *    - [in] this
 *      TsOtGlyphID         - [in] glyph ID to look up for caret points.
 *      aLen                - [in] length of buffer provided
 *      array               - [in/out] buffer into which to store caret points
 *
 *  Return value:
 *      Number of caret points stored.  If value is negative, no caret points
 *      were stored and absolute value is number of caret points available.
 *      Negative indicates that the array is not long enough.
 *
 *  <GROUP opentype>
 */
TsInt32
TsOtGDEFHeader_getLigCaretPoints(TsOtTableRef(TsOtGDEFHeader),
                                 TsOtGlyphID,
                                 TS_CONST TsOtScaledFont *scaledFont,
                                 TsUInt16 aLen, TsPoint *array);

/******************************************************************************
 *
 *  Get mark attachment class definition for given glyph ID.
 *
 *  Parameters:
 *      TsOtGDEFHeader *    - [in] this
 *      TsOtGlyphID         - [in] glyph ID (of mark) to look up for attachment class.
 *
 *  Return value:
 *      TsUInt16 class (integral) value.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtGDEFHeader_getMarkAttachClass(TsOtTableRef(TsOtGDEFHeader), TsOtGlyphID);

#ifdef OT_MALLOC_TABLE_MODEL
/******************************************************************************
 *
 *  Delete/free all memory associated with the TsOtGDEFHeader object, and
 *  delete the object itself.  Destructor.
 *
 *  Parameters:
 *      TsOtGDEFHeader *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtGDEFHeader_delete(TsOtGDEFHeader *);
#endif

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Dump/print all data known to the TsOtGDEFHeader object.
 *
 *  Parameters:
 *      TsOtGDEFHeader *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtGDEFHeader_dump(TsOtTableRef(TsOtGDEFHeader));

#endif /* TS_OT_DUMP */

TS_END_HEADER

#endif /* OTGDEF_H */
