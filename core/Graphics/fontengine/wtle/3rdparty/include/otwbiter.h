/*****************************************************************************
 *
 *  otwbiter.h - WTLE OpenType internal Word Block Iterator interface.
 *
 *  Copyright (C) 2002-2005, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTWBITER_H
#define OTWBITER_H

#include "otclassd.h"
#include "otfont.h"
#include "otgdef.h"
#include "otwrdblk.h"

TS_BEGIN_HEADER

struct TsOtWordBlockIter_
{
    TsOtWordBlock *word;
    TsOtScaledFont scaledFont;
    TsOtTable(TsOtGDEFHeader) *gdef;

    TsUInt16 lookupFlags;

    TsIndex index;
    TsOtGlyphID currGID;

#ifdef TS_OT_DEBUG
    TsUInt16 tabCount;
    TsUInt16 theClass;
#endif
};

/******************************************************************************
 *
 *  Summary:
 *      OpenType iterator object for TsWordBlock object.
 *
 *  Description:
 *      This iterator handles navigating a TsWordBlock using OpenType rules
 *      and options to skip certain glyph IDs, back up, move forward, etc.
 *
 *  <GROUP opentype>
 *
 */
typedef struct TsOtWordBlockIter_ TsOtWordBlockIter;

/******************************************************************************
 *
 *  Initializes a TsOtWordBlockIter object.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsWordBlock *       - [in] the word block to navigate/iterate
 *      TsUInt16 flags      - [in] the currently active OT feature lookup flags
 *      TsOtGDEFHeader *    - [in] the OT GDEF table handler for glyph ID info
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_init(TsOtWordBlockIter *, TsOtWordBlock *, TsUInt16 flags,
                       TsOtTable(TsOtGDEFHeader) *, TsOtScaledFont);

/******************************************************************************
 *
 *  Resets the iterator to a state in which the "next" glyph ID is the
 *  TsWordBlock's first glyph ID.  This is the same state as immediately
 *  following object initialization using TsOtWordBlockIter_init().
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_reset(TsOtWordBlockIter *);

/******************************************************************************
 *
 *  Moves the internal pointer of the iterator backwards to a previous
 *  valid glyph ID, if available, or runs off the beginning of the TsWordBlock.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *
 *  Return value:
 *      TsBool - TRUE or FALSE depending on if the iterator found a valid
 *      previous glyph ID.  If FALSE, the beginning of the TsWordBlock has
 *      been overstepped.
 *
 *  <GROUP opentype>
 */
TsBool
TsOtWordBlockIter_prev(TsOtWordBlockIter *);

TsBool
TsOtWordBlockIter_prev_CountNOPs(TsOtWordBlockIter *, TsUInt16 *numNOPs);

/******************************************************************************
 *
 *  Moves the internal pointer of the iterator forwards to a next
 *  valid glyph ID, if available, or runs off the end of the TsWordBlock.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *
 *  Return value:
 *      TsBool - TRUE or FALSE depending on if the iterator found a valid
 *      next glyph ID.  If FALSE, the end of the TsWordBlock has been
 *      overstepped.
 *
 *  <GROUP opentype>
 */
TsBool
TsOtWordBlockIter_next(TsOtWordBlockIter *);

typedef struct
{
    TsIndex i;
    /*
       This used to also save currGID which was found to be flawed logic.
       After saving state, the GID at index "i" can be replaced legitimately.
       Restoring state with the previous GID caused trouble.
    */
} TsOtWordBlockIterState;

/******************************************************************************
 *
 *  Gets the iterator's current internal index state for purposes of
 *  saving the state and later restoring with TsOtWordBlockIter_setIndex().
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *
 *  Return value:
 *      TsIndex value of internal index state.
 *
 *  <GROUP opentype>
 */
TsOtWordBlockIterState
TsOtWordBlockIter_getState(TS_CONST TsOtWordBlockIter *);

/******************************************************************************
 *
 *  Sets the iterator's current internal index state.  Used for restoring
 *  the state from one previously saved using TsOtWordBlockIter_getIndex().
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsIndex index       - [in] index from TsOtWordBlockIter_getIndex()
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setState(TsOtWordBlockIter *, TsOtWordBlockIterState state);

/******************************************************************************
 *
 *  Gets the iterator's current internal flag state for purposes of
 *  saving the state and later restoring with TsOtWordBlockIter_setFlags().
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *
 *  Return value:
 *      TsUInt16 value of internal flag state.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtWordBlockIter_getFlags(TS_CONST TsOtWordBlockIter *);

/******************************************************************************
 *
 *  Sets the iterator's current internal flag state.  Used for restoring
 *  the state from one previously saved using TsOtWordBlockIter_getFlags().
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsUInt16 flags      - [in] flags from TsOtWordBlockIter_getFlags()
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setFlags(TsOtWordBlockIter *, TsUInt16 flags);

/******************************************************************************
 *
 *  Compares a passed in glyph ID array with the same number of glyph IDs
 *  in the iterator's TsWordBlock, starting at the iterator's next().
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsOtGlyphID *       - [in] array of glyph IDs to compare
 *      TsUInt16 len        - [in] length of provided glyph ID array
 *
 *  Return value:
 *      TsBool - TRUE or FALSE whether the provided glyph ID array is equal
 *      to "len" valid glyph IDs in TsWordBlock, starting at iterator's
 *      next().
 *
 *  <GROUP opentype>
 */
TsBool
TsOtWordBlockIter_matchNext(TsOtWordBlockIter *, TS_CONST TsOtTable(TsOtGlyphID) *, TsUInt16 len);

/******************************************************************************
 *
 *  Compares a passed in class value array with the same number of glyph ID
 *  classes associated with the glyph IDs in the iterator's TsWordBlock,
 *  starting at the iterator's next().  The TsWordBlock glyph ID
 *  classes are each retrieved from the TsOtClassDef object pointed to by
 *  the provided TsOtClassDef pointer.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsUInt16 *          - [in] array of class values to compare
 *      TsUInt16 len        - [in] length of provided class value array
 *      TsOtClassDef *      - [in] class definition object for glyph IDs
 *
 *  Return value:
 *      TsBool - TRUE or FALSE whether the provided class value array is equal
 *      to "len" class values looked up from "len" valid glyph IDs in
 *      TsWordBlock, starting at iterator's next().
 *
 *  <GROUP opentype>
 */
TsBool
TsOtWordBlockIter_classMatchNext(TsOtWordBlockIter *, TS_CONST TsOtTable(TsUInt16) *, TsUInt16 len, TsOtTable(TsOtClassDef) *);

/******************************************************************************
 *
 *  Compares a passed in glyph ID array with the same number of glyph IDs
 *  in the iterator's TsWordBlock, starting at the iterator's prev().
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsOtGlyphID *       - [in] array of glyph IDs to compare
 *      TsUInt16 len        - [in] length of provided glyph ID array
 *
 *  Return value:
 *      TsBool - TRUE or FALSE whether the provided glyph ID array is equal
 *      to "len" valid glyph IDs in TsWordBlock, starting at iterator's
 *      prev().
 *
 *  <GROUP opentype>
 */
TsBool
TsOtWordBlockIter_matchPrev(TsOtWordBlockIter *, TS_CONST TsOtTable(TsOtGlyphID) *, TsUInt16 len);

/******************************************************************************
 *
 *  Compares a passed in class value array with the same number of glyph ID
 *  classes associated with the glyph IDs in the iterator's TsWordBlock,
 *  starting at the iterator's prev().  The TsWordBlock glyph ID
 *  classes are each retrieved from the TsOtClassDef object pointed to by
 *  the provided TsOtClassDef pointer.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsUInt16 *          - [in] array of class values to compare
 *      TsUInt16 len        - [in] length of provided class value array
 *      TsOtClassDef *      - [in] class definition object for glyph IDs
 *
 *  Return value:
 *      TsBool - TRUE or FALSE whether the provided class value array is equal
 *      to "len" class values looked up from "len" valid glyph IDs in
 *      TsWordBlock, starting at iterator's prev().
 *
 *  <GROUP opentype>
 */
TsBool
TsOtWordBlockIter_classMatchPrev(TsOtWordBlockIter *, TS_CONST TsOtTable(TsUInt16) *, TsUInt16 len, TsOtTable(TsOtClassDef) *);

/******************************************************************************
 *
 *  Gets the glyph ID at the iterator's current internal index.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *
 *  Return value:
 *      TsOtGlyphID glyph ID
 *
 *  <GROUP opentype>
 */
/*
TsOtGlyphID
TsOtWordBlockIter_getGlyphID(TsOtWordBlockIter *);
*/
#define TsOtWordBlockIter_getGlyphID(h) h->currGID

TsLength
TsOtWordBlockIter_length(TS_CONST TsOtWordBlockIter *);

/******************************************************************************
 *
 *  Sets the glyph ID at the iterator's current internal index.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsOtGlyphID         - [in] new glyph ID
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setGlyphID(TsOtWordBlockIter *, TsOtGlyphID);

/******************************************************************************
 *
 *  Appends an array of glyph IDs following the iterator's current index.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *      TsUInt16            - [in] count of glyphs in array
 *      TsOtGlyphID *       - [in] new glyph ID array
 *
 *  Return value:
 *      TsResult TS_OK or TS_ERR
 *
 *  <GROUP opentype>
 */
TsResult
TsOtWordBlockIter_append(TsOtWordBlockIter *, TsUInt16, TS_CONST TsOtTable(TsOtGlyphID) *);

/******************************************************************************
 *
 *  Gets the TsContexPosition at the iterator's current internal index.
 *
 *  Parameters:
 *      TsOtWordBlockIter * - [in] this
 *
 *  Return value:
 *      TsContextPosition context enumerator.
 *
 *  <GROUP opentype>
 */
TsContextPosition
TsOtWordBlockIter_getContext(TS_CONST TsOtWordBlockIter *);

/******************************************************************************
 *
 *  Sets the glyph "combining" flags at the iterator's current internal index.
 *  These flags indicate that the glyph position should be adjusted by
 *  subtracting the previous glyph's advance width from this glyph's position.
 *  This is used with GPOS Anchor Point values -- used by marks, for example.
 *
 *  Parameters:
 *      h           - [in] this
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setCombining(TS_CONST TsOtWordBlockIter *h, TsIndex relIndex);

/******************************************************************************
 *
 *  Sets the glyph "ligaCaret" flags at the iterator's current internal index.
 *  These flags indicate that the ligature contains multiple caret positions
 *  for the characters that combined to form the ligature.
 *  This is used with GDEF Ligature Caret Point values
 *
 *  Parameters:
 *      h           - [in] this
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setLigaCaret(TS_CONST TsOtWordBlockIter *h, TsIndex relIndex);

/******************************************************************************
 *
 *  Sets the glyph "connected" flags at the iterator's current internal index.
 *  These flags indicate that the glyph position should be adjusted by
 *  subtracting the previous glyph's advance width from this glyph's position.
 *  This is used with GPOS Cursive Connection feature.
 *
 *  Parameters:
 *      h           - [in] this
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setConnected(TS_CONST TsOtWordBlockIter *h, TsIndex relIndex);

/******************************************************************************
 *
 *  Sets the glyph position adjustment at the iterator's current internal index.
 *
 *  Parameters:
 *      h           - [in] this
 *      p           - [in] glyph position adjustment
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setPosition(TS_CONST TsOtWordBlockIter *h, TS_CONST TsPoint *p);

/******************************************************************************
 *
 *  Sets the glyph advance adjustment at the iterator's current internal index.
 *
 *  Parameters:
 *      h           - [in] this
 *      p           - [in] glyph advance adjustment
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setAdvance(TS_CONST TsOtWordBlockIter *h, TS_CONST TsPoint *p);

/******************************************************************************
 *
 *  Sets the caret position at the iterator's current internal index.
 *
 *  Parameters:
 *      h           - [in] this
 *      p           - [in] ligature glyph position for LTR text
 *      q           - [in] ligature glyph position for RTL text
 *
 *  Return value:
 *      None
 *
 *  <GROUP opentype>
 */
void
TsOtWordBlockIter_setCaret(TS_CONST TsOtWordBlockIter *h, TS_CONST TsPoint *p, TS_CONST TsPoint *q);

#ifdef TS_OT_DEBUG

void
print_word(TS_CONST TsOtWordBlockIter *iter);

#endif

TS_END_HEADER

#endif /* OTWBITER_H */
