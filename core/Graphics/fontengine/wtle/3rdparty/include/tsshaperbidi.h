/*****************************************************************************
 *
 *  tsshaperbidi.h - Interface to TsShaperBidi class for bidirectional handling.
 *
 *  Copyright (C) 2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSSHAPERBIDI_H
#define TSSHAPERBIDI_H

#include "tsproj.h"
#include "tsbidi.h"

#ifndef TS_NO_BIDIRECTIONAL

TS_BEGIN_HEADER

/*****************************************************************************
 *
 *  Summary:
 *      Creates a new empty TsShaperBidi object.
 *
 *  Description:
 *      This object processes text according to the Unicode
 *      BiDi algorithm and maintains a temporary buffer in which the text can
 *      be reordered after shaping and line breaking.
 *
 *  Parameters:
 *      memMgr  - [in] pointer to a memory manager object or NULL
 *
 *  Return value:
 *      TsShaperBidi
 */
TsShaperBidi *
TsShaperBidi_new(TsMemMgr *memMgr);


/*****************************************************************************
 *
 *  Destroys a TsShaperBidi object.
 *
 *  Parameters:
 *      bidi         - [in/out] pointer to handle to this TsShaperBidi object
 *
 *  Return value:
 *      void
 */
void
TsShaperBidi_delete(TsShaperBidi *bidi);


/*****************************************************************************
 *
 *  Initializes a TsShaperBidi object.
 *
 *  Parameters:
 *      bidi     - handle to TsShaperBidi object
 *
 *  Return value:
 *      result - none
 */
void
TsShaperBidi_init(TsShaperBidi *bidi);

/*****************************************************************************
 *
 *  Summary:
 *      Sets the bidi levels for a paragraph of text
 *
 *  Description:
 *      This function analyzes the text in the TsShaperText object so that it
 *      can be reordered later.
 *
 *  Parameters:
 *      bidi            - [in] this
 *      shaperText      - [in/out] pointer to TsShaperText object
 *      startIndex      - [in] the index at which to start processing
 *      endIndex        - [in] the index at which to stop processing
 *      baseLevel       - [out] the bidi base level of the paragraph
 *      bidiNeeded      - [out] TRUE if bidi reordering is needed
 *      direction       - [in] explicit direction (TS_LTR_DIRECTION or TS_RTL_DIRECTION); TS_NEUTRAL_DIRECTION if not explicit
 *
 *  Return value:
 *      result - TS_OK if all went well, error code otherwise
 */
TsResult
TsShaperBidi_setLevels(TsShaperBidi *bidi, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsUInt8 *baseLevel, TsBool *bidiNeeded, TsTextDirection direction);


/*****************************************************************************
 *
 *  Reorders the text in a line based on bidi levels.
 *
 *  Parameters:
 *      bidi            - [in] this
 *      shaperText      - [in/out] pointer to TsShaperText object
 *      startIndex      - [in] the index at which to start processing
 *      endIndex        - [in] the index at which to stop processing
 *      baseLevel       - [in] the bidi base level of the line
 *
 *  Return value:
 *      void
 */
TsResult
TsShaperBidi_reorder(TsShaperBidi *bidi, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsUInt8 baseLevel);


/*****************************************************************************
 *
 *  Mirrors any glyphs that are required to be mirrored per Bidi rule L4.
 *
 *  Parameters:
 *      bidi            - [in] this
 *      shaperText      - [in/out] pointer to TsShaperText object
 *      startIndex      - [in] the index at which to start processing
 *      endIndex        - [in] the index at which to stop processing
 *
 *  Return value:
 *      result - TS_OK if all went well, error code otherwise
 *
 */
TsResult
TsShaperBidi_mirrorChars(TsShaperBidi *bidi, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex);


/*****************************************************************************
 *
 *  Set the getOverride callback function and associated data
 *
 *  Parameters:
 *      bidi            - [in] this
 *      getOverride     - [in] callback function for getting overrides
 *      data            - [in] data associated with getOverride
 *
 *  Return value:
 *      result - TS_OK if all went well, error code otherwise
 *
 */
TsResult
TsShaperBidi_setOverride(TsShaperBidi *bidi, TsTextDirection (*getOverride)(TS_CONST struct TsBidiTextObj_ *textObj, TsInt32 index), void *data);

TS_END_HEADER

#endif /* TS_NO_BIDIRECTIONAL */

#endif /* TSSHAPERBIDI_H */
