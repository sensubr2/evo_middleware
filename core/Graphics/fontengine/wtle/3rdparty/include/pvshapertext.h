/*****************************************************************************
 *
 *  tsshapertext.h  - Defines private interface to the TsShaperText class.
 *
 *  Copyright (C) 2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVSHAPERTEXT_H
#define PVSHAPERTEXT_H


/******************************************************************************
 *
 *  Split one character into two new characters
 *
 *  Parameters:
 *      shaperText - [in] shaper text information
 *      index      - [in] the index of the original character
 *      newChar1   - [in] the first character of the new pair, stored at index
 *      newChar2   - [in] the second character of the new pair, inserted after index
 *
 *  Return value:
 *      TS_OK on success, else error code.
 *
 *  <GROUP shapertext>
 */
TsResult
TsShaperText_splitCharacter(TsShaperText *shaperText, TsInt32 index, TsUInt32 newChar1, TsUInt32 newChar2);


/******************************************************************************
 *
 *  Trisect one character into three new characters
 *
 *  Parameters:
 *      shaperText - [in] shaper text information
 *      index      - [in] the index of the original character
 *      newChar1   - [in] the first character of the new set, stored at index
 *      newChar2   - [in] the second character of the new set, inserted after index
 *      newChar3   - [in] the third character of the new set, inserted after index
 *
 *  Return value:
 *      TS_OK on success, else error code.
 *
 *  <GROUP shapertext>
 */
TsResult
TsShaperText_trisectCharacter(TsShaperText *shaperText, TsInt32 index, TsUInt32 newChar1, TsUInt32 newChar2, TsUInt32 newChar3);


/******************************************************************************
 *
 *  Swap two characters, but not their source indices nor their boundary flags
 *
 *  This code does NOT swap the source indices and it does NOT swap the
 *  boundary flags. This is intentional. If the boundary flags were swapped, it
 *  would adversely affect line breaking and caret positioning. If the source
 *  indices were swapped, it would adversely affect backspacing over a reordered
 *  grapheme.
 *
 *  For example, "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered
 *  to "ist". The caret should only go before the "i" and after the "t",
 *  backspacing from after the "t" should remove the "i", then the "t", (then
 *  the halant mark,) then the "s" in that order.
 *
 *  Parameters:
 *      shaperText - [in] shaper text information
 *      index1     - [in] the index of the first character to swap
 *      index2     - [in] the index of the second character to swap
 *
 *  Return value:
 *      N/A
 *
 *  <GROUP shapertext>
 */
void
TsShaperText_swapCharacters(TS_CONST TsShaperText *shaperText, TsInt32 index1, TsInt32 index2);


TsResult
TsShaperText_append(void *derived, TsIndex index, TsLength count);


TsResult
TsShaperText_insert(void *derived, TsIndex index, TsLength count);

#endif /* PVSHAPERTEXT_H */
