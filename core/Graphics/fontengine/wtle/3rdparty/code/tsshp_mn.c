/*****************************************************************************
 *
 *  tsshp_mn.c - WTLE Shaping Interface -- Mongolian
 *
 *  Copyright (C) 2009-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_OPENTYPE

#include "tsshaper.h"
#include "pvshaper.h"

#define TS_IS_MONGOLIAN_DUAL_JOINING(c)  \
    (((c >= 0x1820) && (c <= 0x1877)) || \
     ((c >= 0x1887) && (c <= 0x18A8)) || \
      (c == 0x1807)                   || \
      (c == 0x180A))

#define TS_IS_MONGOLIAN_TRANSPARENT(c)    \
     (((c >= 0x180B) && (c <= 0x180D)) || \
       (c == 0x18A9))



/*******************************************************************************
 * The following two tables (mongolianStateTable and mongolianStateActionTable)
 * are based on Kamal Mansour's paper:
 *    "A Finite-State Approach for the Analysis of Arabic Text".
 *
 * The rows in these tables correspond to the three states in Kamal's
 * state diagram.  The columns in these tables correspond to Kamal's
 * "character classes", which in turn correspond to our "joining types".
 *
 * Note that there are two more "joining types" in our code than there are
 * "character classes" in Kamal's paper.
 *
 * C0-C3 = Kamal's "character classes"
 * T0-T5 = Our "joining types"
 *
 * Note also that since Kamal's algorithm assumes there is a terminating space
 * [or equivalent] in the "word", and since WTLE "words" presently end in
 * letters, I have added three states to encode the information that the current
 * character is final while still retaining the state knowledge of the previous
 * character and keeping the structure of the state machine otherwise the same.
 * -- CJC
 *
 * Kamal's  Joining
 * "Class"  Type  Enum                  Description
 * -------  ----  --------------------  ----------------------------------
 * C3       T0    TS_JT_NON_JOINING     Does not have a joining form
 * (N/A)    T1    TS_JT_JOIN_CAUSING    ZWJ and tatweel (kashida)
 * C2       T2    TS_JT_DUAL_JOINING    Joins on either side
 * (N/A)    T3    TS_JT_LEFT_JOINING    Joins to the following character
 * C1       T4    TS_JT_RIGHT_JOINING   Joins to the preceeding character
 * C0       T5    TS_JT_TRANSPARENT     Has no effect on joining
 *
 * Kamal's  WTLE
 * State    State     Description
 * -----    -------   -----------
 *  S1      State_0   previous character was *not* left-joining
 *  S2      State_1   previous character was initial & left-joining
 *  S3      State_2   previous character was medial & left-joining
 * (N/A)    State_3   prev. char not L-joining, curr. character is final
 * (N/A)    State_4   prev. char. init. L-joining, curr. character is final
 * (N/A)    State_5   prev. char. medi. L-joining, curr. character is final
 *
 * Note: States 3..5 = States 0..2 + 3 by design,
 *       if you change this, then change FINAL_CHAR_STATE_OFFSET!
 *
 ******************************************************************************/
#define FINAL_CHAR_STATE_OFFSET 3

/* The contents of mongolianStateTable[][] are "next states". */
static TS_CONST TsUInt8 mongolianStateTable[6][6] =
{
    /* Note that this table matches Kamal's
      (though there are extra columns which are effectively NOP's) */

    /* C3 xx C2 xx C1 C0 <- Kamal's "class"        */
    /* T0 T1 T2 T3 T4 T5 <- Our "joining type"     */
    {   0, 1, 1, 0, 0, 0 }, /* State 0 = Kamal's S1 */
    {   0, 2, 2, 0, 0, 1 }, /* State 1 = Kamal's S2 */
    {   0, 2, 2, 0, 0, 2 }, /* State 2 = Kamal's S3 */
    {   0, 0, 0, 0, 0, 0 }, /* State 3 [not in Kamal's paper] */
    {   0, 0, 0, 0, 0, 0 }, /* State 4 [not in Kamal's paper] */
    {   0, 0, 0, 0, 0, 0 }, /* State 5 [not in Kamal's paper] */
};

/*******************************************************************************
 * The contents of mongolianStateActionTable[][] are "actions":
 *    Action-0: output current character as is
 *    Action-1: output isolated form
 *    Action-2: output initial form
 *    Action-3: output medial form
 *    Action-4: change previous to final and output current as is
 *    Action-5: change previous to isolated and output current as is
 *    Action-6: output current character as final [not in Kamal's paper]
 *
 * See also the state information described above mongolianStateTable[].
 *
 ******************************************************************************/
static TS_CONST TsUInt8 mongolianStateActionTable[6][6] =
{
    /* Note that column T4 is different from Kamal's C1 column in his paper, */
    /* but is described in an email from Kamal to Phil & Rich on 15 Oct 2003. */

    /* C3 xx C2 xx C1 C0 <- Kamal's "class"        */
    /* T0 T1 T2 T3 T4 T5 <- Our "joining type"     */
    {   0, 0, 2, 0, 1, 0 }, /* State 0 = Kamal's S1 */
    {   5, 0, 3, 0, 6, 0 }, /* State 1 = Kamal's S2 */
    {   4, 0, 3, 0, 6, 0 }, /* State 2 = Kamal's S3 */
    {   0, 0, 1, 0, 1, 0 }, /* State 3 [not in Kamal's paper] */
    {   5, 0, 6, 0, 6, 5 }, /* State 4 [not in Kamal's paper] */
    {   4, 0, 6, 0, 6, 4 }, /* State 5 [not in Kamal's paper] */
};

TsResult
TsShaper_shapeMongolian(TsShaperText *shaperText,
    TS_CONST TsOtLayout *openTypeTables,
    TsInt32 start, TsInt32 end,
    TsShaperFont *shaperFont, TsInt32 *arrayGrowth)
{
    TsUInt8 state, action;
    TsInt32 index, glyphDescIndex;
    TsJoiningType joinType;
    TsInt32 startIndex, endIndex, indexIncrement;
    TsInt32 prevNonMarkIndex;
    TsUInt8 bidiLevel;
    TsUInt32 c;
    TsResult result;

    /*lint -e1776 Info -- Converting a string literal to void * is not const safe */
    TS_ASSERT(end >= start);
    /*lint +e1776 */

    state = 0;
    *arrayGrowth = 0;

    /* If the run starts with a ZWJ, the ZWJ may have the previous run's bidi
       level, so check the next character's bidi level (or the last character's,
       whichever comes first) */
    if(shaperText->textInfoArray[start].character != TS_CHAR_ZWJ)
        bidiLevel = shaperText->textInfoArray[start].bidiLevel;
    else
        bidiLevel = shaperText->textInfoArray[MIN(start+1,end)].bidiLevel;

    /* determine direction based on level, even = LTR, odd = RTL */
    if(TS_IS_ODD(bidiLevel))
    {
        /* odd means forced RTL so we go in reverse order */
        startIndex = end;
        endIndex = start;
        indexIncrement = -1;
    } else
    {
        /* even means LTR (which is normal) so we go in logical order */
        startIndex = start;
        endIndex = end;
        indexIncrement = 1;
    }

    prevNonMarkIndex = startIndex;

    for (index = startIndex; index != (endIndex + indexIncrement); index += indexIncrement)
    {
        c = shaperText->textInfoArray[index].character;
        if(TS_IS_MONGOLIAN_DUAL_JOINING(c))
            joinType = TS_JT_DUAL_JOINING;
        else if(TS_IS_MONGOLIAN_TRANSPARENT(c))
            joinType = TS_JT_TRANSPARENT;
        else if(c == TS_CHAR_ZWJ)
            joinType = TS_JT_JOIN_CAUSING;
        else
            joinType = TS_JT_NON_JOINING;

        /* Note: see notes above mongolianStateTable[] regarding the addition of
                 three "final character" states to the state table which
                 correspond directly to the original three states */
        if (index == endIndex)
        {
            state += FINAL_CHAR_STATE_OFFSET;
        }

        if (state > 5)
            return TS_ERR; /* array bound out of range */

        action = mongolianStateActionTable[state][joinType];
        state = mongolianStateTable[state][joinType];

        /* we fill in the presentation forms glyphs - these will be overwritten if OT layout is present */

        /* starting assumptions to simplify cases: */
        shaperText->textInfoArray[index].context = TS_ISOLATED;
        glyphDescIndex = index;

        switch(action)
        {
        case 0: /* output current character as is */
            break;

        case 1: /* output isolated form */
            break;

        case 2: /* output initial form */
            shaperText->textInfoArray[glyphDescIndex].context = TS_INITIAL;
            break;

        case 3: /* output medial form */
            shaperText->textInfoArray[glyphDescIndex].context = TS_MEDIAL;
            break;

        case 4: /* change previous to final and output current as is */
            glyphDescIndex = prevNonMarkIndex;
            shaperText->textInfoArray[glyphDescIndex].context = TS_FINAL;
            break;

        case 5: /* change previous to separate and output current as is */
            glyphDescIndex = prevNonMarkIndex;
            shaperText->textInfoArray[glyphDescIndex].context = TS_ISOLATED;
            break;

        case 6: /* output current character as final */
            shaperText->textInfoArray[glyphDescIndex].context = TS_FINAL;
            break;

        default: /* output current character as is */
            break;
        }

        if(!TsUnicode_isNonSpacing(c))
        {
            prevNonMarkIndex = index;
        }
    }

    result = TsShaperFont_mapChars(shaperFont, shaperText, start, end, FALSE, arrayGrowth);
    TS_CHECK_RESULT(result);

#ifndef TS_NO_OPENTYPE
    if (openTypeTables != NULL)
    {
        result= TsShaper_doOpenTypeProcessing(shaperText, start, end + *arrayGrowth, openTypeTables, shaperFont, arrayGrowth);
    }
#endif
    return result;
}

#endif /* TS_NO_OPENTYPE */

