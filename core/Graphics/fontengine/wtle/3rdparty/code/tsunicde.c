/*****************************************************************************
 *
 *  tsunicde.c - Implemements Unicode general properties methods
 *
 *  Copyright (C) 2002-2005, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tsunicde.h"
#include "tsuniprp.h"
#include "tsdpsdat.h"
#include "tsscrdat.h"

#define _Zs  (1UL<<TS_GC_SEPARATOR_SPACE)
#define _Zl  (1UL<<TS_GC_SEPARATOR_LINE)
#define _Zp  (1UL<<TS_GC_SEPARATOR_PARAGRAPH)
#define _Cc  (1UL<<TS_GC_OTHER_CONTROL)
#define _Cf  (1UL<<TS_GC_OTHER_FORMAT)
#define _Cs  (1UL<<TS_GC_OTHER_SURROGATE)


/* Utility macros */
#define TS_GET_GENERAL_CATEGORY(p)      ((TsGeneralCategory)(((p) & TS_GENERAL_CATEGORY_MASK) >> TS_GENERAL_CATEGORY_SHIFT))
#define TS_GET_LINE_BREAK(p)            ((TsLineBreakType)  (((p) & TS_LINE_BREAK_MASK) >> TS_LINE_BREAK_SHIFT))
#define TS_GET_WORD_BREAK(p)            ((TsWordBreakType)  (((p) & TS_WORD_BREAK_MASK) >> TS_WORD_BREAK_SHIFT))
#define TS_GET_GRAPHEME(p)              ((TsGraphemeType)   (((p) & TS_GRAPHEME_BREAK_MASK) >> TS_GRAPHEME_BREAK_SHIFT))

#define GET_GENERAL_PROPS(c)  ((c) <= 0xFF ? tsGeneralPropsArray[tsGeneralPropsLut[c]] : getGeneralProps(c))
#define GET_GENERAL_CATEGORY(c)(TS_GET_GENERAL_CATEGORY(GET_GENERAL_PROPS(c)))
#define GET_LINE_BREAK_TYPE(c)(TS_GET_LINE_BREAK(GET_GENERAL_PROPS(c)))

#define GET_DPS_DATA(c)  ((c) <= 0xFF ? tsDPSDataArray[tsDPSDataLut[c]] : getDPSData(c))

#define CHECK_GENERAL_CATEGORY_FLAG(category, flags) ((TsBool)(((1UL<<category) & flags) != 0))
#define CHECK_GENERAL_CATEGORY(c, check) ((TsBool)(GET_GENERAL_CATEGORY(c) == check))
#define CHECK_LINE_BREAK_TYPE(c, check) ((TsBool)(GET_LINE_BREAK_TYPE(c) == check))


static TsUInt32
getGeneralProps(TsUInt32 c)
{
    TsUInt32 A, B, C, D;

    if (c > TS_UNICODE_MAX_VALUE)
        c = 0xFFFF;

    A = (c & TS_GENERAL_PROPS_INDEX_MASK_A) >> TS_GENERAL_PROPS_INDEX_SHIFT_A;
    B = (c & TS_GENERAL_PROPS_INDEX_MASK_B) >> TS_GENERAL_PROPS_INDEX_SHIFT_B;
    C = (c & TS_GENERAL_PROPS_INDEX_MASK_C) >> TS_GENERAL_PROPS_INDEX_SHIFT_C;
    D = (c & TS_GENERAL_PROPS_INDEX_MASK_D) >> TS_GENERAL_PROPS_INDEX_SHIFT_D;

    return tsGeneralPropsArray[tsGeneralPropsLut[tsGeneralPropsIndex[tsGeneralPropsIndex[tsGeneralPropsIndex[A] + B] + C] + D]];
}

static TsUInt32
getDPSData(TsUInt32 c)
{
    TsUInt32 A, B, C, D;

    if (c > TS_UNICODE_MAX_VALUE)
        c = 0xFFFF;

    A = (c & TS_DPS_DATA_INDEX_MASK_A) >> TS_DPS_DATA_INDEX_SHIFT_A;
    B = (c & TS_DPS_DATA_INDEX_MASK_B) >> TS_DPS_DATA_INDEX_SHIFT_B;
    C = (c & TS_DPS_DATA_INDEX_MASK_C) >> TS_DPS_DATA_INDEX_SHIFT_C;
    D = (c & TS_DPS_DATA_INDEX_MASK_D) >> TS_DPS_DATA_INDEX_SHIFT_D;

    return tsDPSDataArray[tsDPSDataLut[tsDPSDataIndex[tsDPSDataIndex[tsDPSDataIndex[A] + B] + C] + D]];
}


TsMarkOrientation
TsUnicode_getMarkOrientation(TsUInt32 c)
{
    return((TsMarkOrientation)(((GET_DPS_DATA(c)) & TS_MARK_ORIENTATION_MASK) >> TS_MARK_ORIENTATION_SHIFT));
}


void
TsUnicode_getDPSInfo(TsUInt32 c, TsBool *isNonSpacing, TsBool *isPrint, TsBool *isEnclosingMark)
{
    TsGeneralCategory category;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(isNonSpacing);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(isPrint);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(isEnclosingMark);

    category = GET_GENERAL_CATEGORY(c);

    if(((c >= 0xF701) && (c <= 0xF70E)) || ((c >= 0xF710) && (c <= 0xF71A)))
    {
        /* Thai Private use nonspacing marks */
        *isNonSpacing = TRUE;
    }
    else
    {
        if (category == TS_GC_MARK_NON_SPACING)
            *isNonSpacing = TRUE;
        else
            *isNonSpacing = FALSE;
    }

    *isPrint = !(CHECK_GENERAL_CATEGORY_FLAG(category, (_Cc|_Cf|_Cs)));

    *isEnclosingMark = TsUnicode_isEnclosingMark(c);
}



/*lint +fpn  */ /* be sure to check for NULL pointer issues in exported functions */


TsGeneralCategory
TsUnicode_getGeneralCategory(TsUInt32 c)
{
    return(TS_GET_GENERAL_CATEGORY(GET_GENERAL_PROPS(c)));
}


TsLineBreakType
TsUnicode_getLineBreakType(TsUInt32 c)
{
    return(TS_GET_LINE_BREAK(GET_GENERAL_PROPS(c)));
}


TsWordBreakType
TsUnicode_getWordBreakType(TsUInt32 c)
{
    return(TS_GET_WORD_BREAK(GET_GENERAL_PROPS(c)));
}


TsGraphemeType
TsUnicode_getGraphemeType(TsUInt32 c)
{
    return(TS_GET_GRAPHEME(GET_GENERAL_PROPS(c)));
}


TsBool
TsUnicode_isCombiningMark(TsUInt32 c)
{
    return(CHECK_LINE_BREAK_TYPE(c, TS_LB_CM));
}


TsBool
TsUnicode_isNonSpacing(TsUInt32 c)
{
    if(((c >= 0xF701) && (c <= 0xF70E)) || ((c >= 0xF710) && (c <= 0xF71A)))
    {
        /* Thai Private use nonspacing marks */
        return(TRUE);
    }

    return(CHECK_GENERAL_CATEGORY(c, TS_GC_MARK_NON_SPACING));
}


TsBool
TsUnicode_isEnclosingMark(TsUInt32 c)
{
    return(CHECK_GENERAL_CATEGORY(c, TS_GC_MARK_ENCLOSING));
}


TsBool
TsUnicode_isPrint(TsUInt32 c)
{
    TsGeneralCategory category;
    category = GET_GENERAL_CATEGORY(c);
    return( !(CHECK_GENERAL_CATEGORY_FLAG(category, (_Cc|_Cf|_Cs))));
}


TsBool
TsUnicode_isRequiredLineEndChar(TsUInt32 c, TsBool isOnGraphemeBoundary)
{
    TsLineBreakType i;
    TsBool isRequired;

    i = TsUnicode_getLineBreakType(c);

    if((i == TS_LB_CR) && isOnGraphemeBoundary)
    {
        /* if the current char is a CR and it has a grapheme boundary flag,
           then it is not followed by an LF                                 */
        isRequired = TRUE;
    } else
    {
        isRequired = (TsBool)
        (
            (i == TS_LB_BK) ||
            (i == TS_LB_LF) ||
            (i == TS_LB_NL)
        );
    }
    return isRequired;
}

TsBool
TsUnicode_isWhitespace(TsUInt32 c)
{
    /* The comparisons in the expression below are ordered such that the more likey
       cases are evaluated earlier.

       If the character does not have general category of _Zs (separator, space), _Zl (separator, line),
       _Zp (separator, paragraph), or _Cc (other, control), then it is definitely not whitespace
       and we can return (FALSE) right away. Otherwise we check for space a character first. */

    return (TsBool)((((1UL<<GET_GENERAL_CATEGORY(c))&(_Zs|_Zl|_Zp|_Cc))==0) ? FALSE  :               /* not whitespace */
                    (   (c==0x20)                                                                    /* space character */
                     || (c>=0x09 && c<=0x0d)                                                         /* tab, linefeed, line tab, form feed, carriage return */
                     || (((1UL<<GET_GENERAL_CATEGORY(c))&(_Zs|_Zl|_Zp))!=0 && c!=0xa0 && c!=0x202f ) /* any other separator except no break space (NBSP) or narrow NBSP */
                     || (c>=0x1c && c<=0x1f)                                                         /* information separators */
                     || (c==0x85)  ) );                                                              /* next line */
}


TsBool
TsUnicode_isDigit(TsUInt32 c)
{
    TsGeneralCategory GC = TsUnicode_getGeneralCategory(c);

    return (TsBool) ((GC == TS_GC_NUMBER_DECIMAL_DIGIT)
             || (GC == TS_GC_NUMBER_LETTER)
             || (GC == TS_GC_NUMBER_OTHER));

}

TsBool
TsUnicode_isLetter(TsUInt32 c)
{
    TsGeneralCategory GC = TsUnicode_getGeneralCategory(c);

    return (TsBool) ((GC == TS_GC_LETTER_TITLECASE)
             || (GC == TS_GC_LETTER_UPPERCASE)
             || (GC == TS_GC_LETTER_LOWERCASE)
             || (GC == TS_GC_LETTER_MODIFIER)
             || (GC == TS_GC_LETTER_OTHER));
}

TsBool
TsUnicode_isPunctuationMark(TsUInt32 c)
{
    TsGeneralCategory GC = TsUnicode_getGeneralCategory(c);

    return (TsBool) ((GC == TS_GC_PUNCTUATION_CLOSE)
        || (GC == TS_GC_PUNCTUATION_CONNECTOR)
        || (GC == TS_GC_PUNCTUATION_DASH)
        || (GC == TS_GC_PUNCTUATION_FINAL_QUOTE)
        || (GC == TS_GC_PUNCTUATION_INITIAL_QUOTE)
        || (GC == TS_GC_PUNCTUATION_OPEN)
        || (GC == TS_GC_PUNCTUATION_OTHER));
}

TsTag
determineScript(TsUInt32 character, TS_CONST TsScriptRangesTableEntry ** cachedScript)
{
    TsTag script;

    if(character < 0x000041) /* everything below U+0041 is "common" */
    {
        script = TsTag_Zyyy; /* TsTag_Zyyy is "Common" */
    }
    else if (cachedScript != NULL && ((character >= (*cachedScript)->lowerLimit) &&
            (character < ((*cachedScript)+1)->lowerLimit)))
    {
        /* if it is in the range of the cached script, keep the cached script */
        script = (*cachedScript)->scriptTag;
    }
    else
    {
        TsUInt32 index;

        /* unrolled binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
        index = 0;

        /* Test code -- Do Not Erase!
        TS_ASSERT((NUMBER_OF_SCRIPT_RANGE_TABLE_ENTRIES - 256) <= 255);
        */

        if(TsScriptRangesTable[        255].lowerLimit <= character) index = NUMBER_OF_SCRIPT_RANGE_TABLE_ENTRIES - 256;
        if(TsScriptRangesTable[index + 128].lowerLimit <= character) index += 128;
        if(TsScriptRangesTable[index +  64].lowerLimit <= character) index +=  64;
        if(TsScriptRangesTable[index +  32].lowerLimit <= character) index +=  32;
        if(TsScriptRangesTable[index +  16].lowerLimit <= character) index +=  16;
        if(TsScriptRangesTable[index +   8].lowerLimit <= character) index +=   8;
        if(TsScriptRangesTable[index +   4].lowerLimit <= character) index +=   4;
        if(TsScriptRangesTable[index +   2].lowerLimit <= character) index +=   2;
        if(TsScriptRangesTable[index +   1].lowerLimit <= character) index +=   1;

        /* Test code -- Do Not Erase!
        TS_ASSERT(TsScriptRangesTable[index].lowerLimit <= character);
        TS_ASSERT(TsScriptRangesTable[index +  1].lowerLimit > character);
        */

        script = TsScriptRangesTable[index].scriptTag;
        if(cachedScript != NULL)
            *cachedScript = &TsScriptRangesTable[index];
    }
    return script;
}

TsTag
TsUnicode_getScript(TsUInt32 c)
{
    return determineScript(c, NULL);
}
/*lint -fpn */ /* turn off checking for NULL pointer issues */
