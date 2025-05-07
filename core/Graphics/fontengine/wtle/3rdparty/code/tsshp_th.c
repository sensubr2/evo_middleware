/*****************************************************************************
 *
 *  tsshp_th.c - WTLE Shaping Interface -- Thai
 *
 *  Copyright (C) 2004-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/


#include "pvshaper.h"

/*
    Thai Diacritics Order: [VowelBelow][Nikhahit][VowelAbove][ToneMark][Sign]
    Basic test cases:
        \u0E17\u0E38\u0E4D\u0E31\u0E49\u0E4C
        \u0E17\u0E4C\u0E49\u0E31\u0E4D\u0E38
*/

#define THAI_DIACRITICS_START 0x0E31
#define THAI_DIACRITICS_END   0x0E4E
#define THAI_DIACRITICS_ENTRIES (1 + THAI_DIACRITICS_END - THAI_DIACRITICS_START)

#define TS_GET_THAI_DIACRITIC_SORT_ORDER(c)                       \
    (((c < THAI_DIACRITICS_START) || (c > THAI_DIACRITICS_END)) ? \
    0 :                                                           \
    thaiDiacriticsSortOrderTable[c - THAI_DIACRITICS_START])

TS_CONST TsUInt8 thaiDiacriticsSortOrderTable[THAI_DIACRITICS_ENTRIES] =
{
    3, /* VowelAbove - 0x0E31 THAI CHARACTER MAI HAN-AKAT */
    0, /*              0x0E32                             */
    0, /*              0x0E33                             */
    3, /* VowelAbove - 0x0E34 THAI CHARACTER SARA I       */
    3, /* VowelAbove - 0x0E35 THAI CHARACTER SARA II      */
    3, /* VowelAbove - 0x0E36 THAI CHARACTER SARA UE      */
    3, /* VowelAbove - 0x0E37 THAI CHARACTER SARA UEE     */
    1, /* VowelBelow - 0x0E38 THAI CHARACTER SARA U       */
    1, /* VowelBelow - 0x0E39 THAI CHARACTER SARA UU      */
    1, /* VowelBelow - 0x0E3A THAI CHARACTER PHINTHU      */
    0, /*              0x0E3B                             */
    0, /*              0x0E3C                             */
    0, /*              0x0E3D                             */
    0, /*              0x0E3E                             */
    0, /*              0x0E3F                             */
    0, /*              0x0E40                             */
    0, /*              0x0E41                             */
    0, /*              0x0E42                             */
    0, /*              0x0E43                             */
    0, /*              0x0E44                             */
    0, /*              0x0E45                             */
    0, /*              0x0E46                             */
    3, /* VowelAbove - 0x0E47 THAI CHARACTER MAITAIKHU    */
    4, /* ToneMark   - 0x0E48 THAI CHARACTER MAI EK       */
    4, /* ToneMark   - 0x0E49 THAI CHARACTER MAI THO      */
    4, /* ToneMark   - 0x0E4A THAI CHARACTER MAI TRI      */
    4, /* ToneMark   - 0x0E4B THAI CHARACTER MAI CHATTAWA */
    5, /* Sign       - 0x0E4C THAI CHARACTER THANTHAKHAT  */
    2, /* Nikhahit   - 0x0E4D THAI CHARACTER NIKHAHIT     */
    5, /* Sign       - 0x0E4E THAI CHARACTER YAMAKKAN     */
};


/* ------------------------------------------------------------------------- */
/*                     Combining mark processing                             */
/* ------------------------------------------------------------------------- */

static TsUInt32
getWideVersion(TsUInt32 ch)
{
    switch (ch)
    {
    case 0x0e31:    return 0xf710;
    case 0x0e34:    return 0xf701;
    case 0x0e35:    return 0xf702;
    case 0x0e36:    return 0xf703;
    case 0x0e37:    return 0xf704;
    case 0x0e47:    return 0xf712;
    case 0x0e4d:    return 0xf711;
    case 0xf70a:    return 0xf705;
    case 0xf70b:    return 0xf706;
    case 0xf70c:    return 0xf707;
    case 0xf70d:    return 0xf708;
    case 0xf70e:    return 0xf709;
    case 0x0e48:    return 0xf713;
    case 0x0e49:    return 0xf714;
    case 0x0e4a:    return 0xf715;
    case 0x0e4b:    return 0xf716;
    case 0x0e4c:    return 0xf717;
    default:        return ch;
    }
}

static TsUInt32
getLowerMark(TsUInt32 ch)
{
    switch (ch)
    {
    case 0x0e38:    return 0xf718;
    case 0x0e39:    return 0xf719;
    case 0x0e3a:    return 0xf71a;
    case 0x0e48:    return 0xf70a;
    case 0x0e49:    return 0xf70b;
    case 0x0e4a:    return 0xf70c;
    case 0x0e4b:    return 0xf70d;
    case 0x0e4c:    return 0xf70e;
    default:        return ch;
    }
}

static TsBool
isThaiLowDiacritic(TsUInt32 ch)
{
    if ((ch >= 0x0e38) && (ch <= 0x0e3a))       return TRUE;
    else if ((ch >= 0xf718) && (ch <= 0xf71a))  return TRUE;
    else                                        return FALSE;
}

static TsBool
isThaiDeepConsonant(TsUInt32 ch)
{
    switch (ch)
    {
    case 0x0e0e:
    case 0x0e0f:    return TRUE;
    default:        return FALSE;
    }
}

static TsBool
isThaiToneMark(TsUInt32 ch)
{
    if ((ch >= 0x0e48) && (ch <= 0x0e4c))       return TRUE;
    else if ((ch >= 0xf70a) && (ch <= 0xf70e))  return TRUE;
    else                                        return FALSE;
}

static TsBool
isThaiConsonant(TsUInt32 ch)
{
    if ((ch >= 0x0e01) && (ch <= 0x0e2e))       return TRUE;
    else if ((ch == 0xf700) || (ch == 0xf70f))  return TRUE;
    else                                        return FALSE;
}

static TsBool
isThaiWideConsonant(TsUInt32 ch)
{
    switch (ch)
    {
    case 0x0e1b:
    case 0x0e1d:
    case 0x0e1f:
    case 0x0e28:
    case 0x0e2c:    return TRUE;
    default:        return FALSE;
    }
}

/*
 *  NOTE:
 *
 *  PUA codes for the wide variants of vowels and tone marks are not tested
 *  within isThaiVowelOrToneMark or isThaiToneMark functions.  This saves a
 *  little time and is allowable because these functions are called before
 *  the wide variant subsitutions occur.  But keep that in mind in case the
 *  functions are used late for some other purpose.
 */
static TsBool
isThaiVowelOrToneMark(TsUInt32 ch)
{
    if ((ch >= 0x0e30) && (ch <= 0x0e3a))
    {
        return TRUE;
    }
    /* next line true for Maitaikhu vowel, Thanthakhat and Nikhahit,
       also Thai block tone marks */
    else if ((ch >= 0x0e47) && (ch <= 0x0e4d))
    {
        return TRUE;
    }
    /* still need to call this function to get PUA tone marks */
    else if (isThaiToneMark(ch))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}


static void
TsSubstituteThaiMarks(TsTextProcessInfo *info, TsLength start, TsLength end)
{
    TsIndex i;

    for (i = start; i <= end; i++)
    {
        /* is there another character following ? */
        if (i < end)
        {
            TsUInt32 curr, next, another;
            TsBool yetAnother;

            curr = info[i].character;
            next = info[i + 1].character;

            if ((i + 1) < end)
            {
                yetAnother = TRUE;
                another = info[i + 2].character;
            }
            else
            {
                yetAnother = FALSE;
                another = 0;
            }

            /* 0x0e0d & 0x0e10 followed by low diacritic - remove diacritic */
            if ((curr == 0x0e0d) && isThaiLowDiacritic(next))
            {
                curr = info[i].character = 0xf70f;
            }
            else if ((curr == 0x0e10) && isThaiLowDiacritic(next))
            {
                curr = info[i].character = 0xf700;
            }

            /* deep consonant followed by low vowel - drop vowel lower */
            if (isThaiDeepConsonant(curr) && isThaiLowDiacritic(next))
            {
                next = info[i + 1].character = getLowerMark(next);
            }

            /* consonant followed by tone (and not Sara Am), or, */
            /* consonant followed by lower vowel and tone - drop tone lower */
            if (isThaiConsonant(curr))
            {
                if (isThaiToneMark(next))
                {
                    /* this is an exception by customer request */
                    /* don't drop tone if followed by Sara Am vowel */
                    if (!yetAnother || (another != 0x0e33))
                    {
                        next = info[i + 1].character = getLowerMark(next);
                    }
                }
                else if (isThaiLowDiacritic(next) &&
                         yetAnother && isThaiToneMark(another))
                {
                    another = info[i + 2].character = getLowerMark(another);
                }
            }

            /* wide consonant followed by vowel or mark - use wide version */
            if (isThaiWideConsonant(curr) && isThaiVowelOrToneMark(next))
            {
                /* next = info[i + 1].character = getWideVersion(next); */
                info[i + 1].character = getWideVersion(next);

                if (yetAnother && isThaiToneMark(another))
                {
                    /* another = info[i + 2].character = getWideVersion(another); */
                    info[i + 2].character = getWideVersion(another);
                }
            }
        }
    }
}


static TsResult
normalizeThaiSaraAm(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *arrayGrowth)
{
    TsInt32 index;
    TsResult result;
    TsInt32 originalEndIndex;

    /* Notes:
        Prior to WTLE Bigelow, the Thai shaper converted from:
            NIKHAHIT [marks] SARA_AA
        to:
            [marks] SARA_AM
        with the reasoning that one composed character was better that two
        uncomposed characters.

        Starting in WTLE Bigelow, the Thai shaper converts from:
            [marks] SARA_AM
        to:
            NIKHAHIT [marks] SARA_AA
        with the reasoning that it is easier for OpenType layout tables
        (or the WTLE Diacritics Positioning System) to correctly position
        the NIKHAHIT and any other marks relative to each other when the
        NIKHAHIT is a separate character than it is when the NIKHAHIT is
        composed into a SARA_AM.

        TsNormalizeThaiSaraAm() does the conversion:
            [marks] SARA_AM -> [marks] NIKHAHIT SARA_AA

        reorderThaiDiacritics() does the reordering:
            [marks] NIKHAHIT SARA_AA -> NIKHAHIT [marks] SARA_AA
    */
    result = TS_OK;
    originalEndIndex = endIndex;
    for (index = startIndex; index <= endIndex; index++)
    {
        if (shaperText->textInfoArray[index].character == TS_CHAR_THAI_VOWEL_SIGN_SARA_AM)
        {
            result = TsShaperText_splitCharacter(shaperText, index, TS_CHAR_THAI_NIKKHAHIT, TS_CHAR_THAI_VOWEL_SIGN_SARA_AA);
            TS_CHECK_RESULT(result);
            endIndex += 1;
        }
    }
    *arrayGrowth += (endIndex - originalEndIndex); 
    return result;
}


static void
sortRunOfThaiDiacritics(TS_CONST TsShaperText *shaperText, TsInt32 runStartIndex, TsInt32 runEndIndex)
{
    TsInt32 i, j;
    TsUInt8 sortOrder1, sortOrder2;

    for(i=runEndIndex; i != runStartIndex; i -= 1)
    {
        for (j=runStartIndex; j != i; j += 1)
        {
            sortOrder1 = TS_GET_THAI_DIACRITIC_SORT_ORDER(shaperText->textInfoArray[j].character);
            sortOrder2 = TS_GET_THAI_DIACRITIC_SORT_ORDER(shaperText->textInfoArray[j + 1].character);
            if (sortOrder1 > sortOrder2)
            {
                TsShaperText_swapCharacters(shaperText, j, (j+1));
            }
        }
    }
}


static void
reorderThaiDiacritics(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 index;
    TsInt32 runStartIndex, runEndIndex;

    index = startIndex;
    while (index != (endIndex + 1))
    {
        if(TS_GET_THAI_DIACRITIC_SORT_ORDER(shaperText->textInfoArray[index].character) != 0)
        {
            runStartIndex = index;
            /* find end of run of diacritics */
            while((index != (endIndex + 1)) && (TS_GET_THAI_DIACRITIC_SORT_ORDER(shaperText->textInfoArray[index].character) != 0))
            {
                index += 1;
            }
            index -= 1;
            runEndIndex = index;
            sortRunOfThaiDiacritics(shaperText, runStartIndex, runEndIndex);
        }
        index += 1;
    }
}


TsResult
TsShaper_normalizeThaiText(TsShaperText *shaperText, TsInt32 start, TsInt32 end, TsInt32 *arrayGrowth)
{
    TsResult result;

    *arrayGrowth = 0;
    result = normalizeThaiSaraAm(shaperText, start, end, arrayGrowth);
    TS_CHECK_RESULT(result);

    end += *arrayGrowth;

    reorderThaiDiacritics(shaperText, start, end);

    return result;
}


#ifndef TS_NO_OPENTYPE
static TsResult
doThaiOpenTypeProcessessing(TS_CONST TsOtLayout *openTypeTables, TsShaperFont *shaperFont, TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *arrayGrowth)
{
    TsLength graphemeGrowth;
    TsInt32 graphemeStartIndex;
    TsInt32 index;
    TsResult result;

    result = TS_OK;    
    index = startIndex;
    graphemeStartIndex = startIndex;
    while(index <= endIndex)
    {
        if((shaperText->textInfoArray[index].boundaryFlags & TS_GRAPHEME_END) != 0)
        {
            graphemeGrowth = 0;
            result = TsShaper_doOpenTypeProcessing(shaperText, graphemeStartIndex, index, openTypeTables, shaperFont, &graphemeGrowth);
            TS_CHECK_RESULT(result);
            if(graphemeGrowth != 0)
            {
                index += graphemeGrowth;
                endIndex += graphemeGrowth;
                *arrayGrowth += graphemeGrowth;
            }
            graphemeStartIndex = index + 1;
        }
        index++;
    }
    return result;
}
#endif /* TS_NO_OPENTYPE */

static void
thaiBreakUpGraphemes(TS_CONST TsShaperText *shaperText, TsLength start, TsLength end)
{
    TsInt32 index;
    TsGeneralCategory category1,category2;

    /* break up Thai graphemes between any two characters of general category class 'Lo' (i.e. TS_GC_LETTER_OTHER) or 'Lm' (i.e. TS_GC_LETTER_MODIFIER) */

    for (index = start+1; index <= end; index++)
    {
        category1 = TsUnicode_getGeneralCategory(shaperText->textInfoArray[index - 1].character);
        category2 = TsUnicode_getGeneralCategory(shaperText->textInfoArray[index ].character);
        if ((((category1 == TS_GC_LETTER_OTHER) && (category2 == TS_GC_LETTER_OTHER )) || ((category1 == TS_GC_LETTER_MODIFIER) && (category2 == TS_GC_LETTER_MODIFIER ))) &&
            ((shaperText->textInfoArray[index-1].glyphID != TsGlyphID_NOP) && (shaperText->textInfoArray[index].glyphID != TsGlyphID_NOP)) &&
            (((shaperText->textInfoArray[index-1].boundaryFlags & TS_GRAPHEME_END) == 0) && ((shaperText->textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) == 0)))
        {
            shaperText->textInfoArray[index - 1].boundaryFlags |= TS_GRAPHEME_END;
            shaperText->textInfoArray[index].boundaryFlags |= TS_GRAPHEME_START;
        }
    }
}

TsResult
TsShaper_shapeThai(TsShaperText *shaperText,
#ifndef TS_NO_OPENTYPE
            TS_CONST TsOtLayout * openTypeTables,
#endif
    TsInt32 startIndex,
    TsInt32 endIndex, TsShaperFont *shaperFont, TsInt32 *arrayGrowth)
{
    TsInt32 glyphID;
    TsTextProcessInfo *currChar;
    TsUInt32 length;
    TsResult result;

    TS_ASSERT(endIndex >= startIndex);
    *arrayGrowth = 0;
    if (endIndex < startIndex) return TS_OK;

#ifndef TS_NO_OPENTYPE
    if (openTypeTables == NULL)
#endif
    {
        if (TsShaperFont_getBoolMetric(shaperFont, TS_SHAPER_FONT_IS_THAI_PRIVATE_USE_AREA_POPULATED))
        {
            TsSubstituteThaiMarks(shaperText->textInfoArray, startIndex, endIndex);
        }
    }

    /* Note: using a do-while loop with an unsigned loop counter that counts
    down to zero using a !=0 comparison for performance reasons per "ARM System
    Developer's Guide" by Sloss, et al., section 5.3 "C Looping Structures" */
    currChar = &shaperText->textInfoArray[startIndex];
    length = 1 + endIndex - startIndex;
    do
    {
        result = TsShaperFont_mapChar(shaperFont, currChar->character, &glyphID);
        TS_CHECK_RESULT(result);
        currChar->glyphID = (TsUInt16)glyphID;
        currChar->context = TS_CONTEXT_NONE;
        TsPositionAdjust_defaultPos(&currChar->posDelta);
        length--;
        currChar++;
    } while (length != 0);

#ifndef TS_NO_OPENTYPE
    if (openTypeTables != NULL)
    {
        result = doThaiOpenTypeProcessessing(openTypeTables, shaperFont, shaperText, startIndex, endIndex, arrayGrowth);
    }
#endif

    thaiBreakUpGraphemes(shaperText, startIndex, endIndex);

    return result;
}

