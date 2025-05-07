/*****************************************************************************
 *
 *  tsshp_ta.c - WTLE Shaping Interface -- Tamil shaping
 *
 *  Copyright (C) 2005-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"


#define TS_TAMIL_VOWEL_SIGN_O  0x0BCAuL /* TAMIL VOWEL SIGN O  -- dual vowel -> E  + AA             */
#define TS_TAMIL_VOWEL_SIGN_OO 0x0BCBuL /* TAMIL VOWEL SIGN OO -- dual vowel -> EE + AA             */
#define TS_TAMIL_VOWEL_SIGN_AU 0x0BCCuL /* TAMIL VOWEL SIGN AU -- dual vowel -> E  + AU_length_mark */

#define TS_TAMIL_VOWEL_SIGN_AA  0x0BBEuL /* TAMIL VOWEL SIGN AA  -- 2nd half of O & OO */
#define TS_TAMIL_VOWEL_SIGN_E   0x0BC6uL /* TAMIL VOWEL SIGN E   -- 1st half of O & AU */
#define TS_TAMIL_VOWEL_SIGN_EE  0x0BC7uL /* TAMIL VOWEL SIGN EE  -- 1st half of OO     */
#define TS_TAMIL_AU_LENGTH_MARK 0x0BD7uL /* TAMIL AU LENGTH MARK -- 2nd half of AU     */

#define TS_CHAR_TAMIL_SIGN_VIRAMA 0x0BCDuL /* TAMIL SIGN VIRAMA */


static TsUInt8
tamilGetPreOTSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;

    /* sort order to use before OpenType processing */

    /*

    Sort order according to MS Typography:

    {Cpre + H} + [Mpre]* + Cbase + [Mabove] + [Mpost] + [VMpost]
    (Out of Mpre, Mabove and Mpost different combinations can be present)
    * Will be reordered at syllable start for shaping.

    */

    switch(context)
    {

        case TS_INDIC_CONTEXT_C_PRE:                order =  1; break;

        case TS_INDIC_CONTEXT_M_PRE:                order =  2; break;

        case TS_INDIC_CONTEXT_C_BASE:
        case TS_INDIC_CONTEXT_C_VATTU:
        case TS_INDIC_CONTEXT_C_BELOW:
        case TS_INDIC_CONTEXT_C_POST:               order =  5; break;

        case TS_INDIC_CONTEXT_C_BELOW_HALANT:
        case TS_INDIC_CONTEXT_C_POST_HALANT:        order =  6; break;

        case TS_INDIC_CONTEXT_VO:                   order =  7; break;

        case TS_INDIC_CONTEXT_M_BELOW:              order =  8; break;
        case TS_INDIC_CONTEXT_VM_BELOW:             order =  9; break;
        case TS_INDIC_CONTEXT_SM_BELOW:             order = 10; break;
        case TS_INDIC_CONTEXT_M_ABOVE:              order = 11; break;

        case TS_INDIC_CONTEXT_M_POST:
        case TS_INDIC_CONTEXT_LM_POST:              order = 12; break;

        case TS_INDIC_CONTEXT_C_REPH:               order = 13; break;
        case TS_INDIC_CONTEXT_VM_ABOVE:             order = 14; break;
        case TS_INDIC_CONTEXT_SM_ABOVE:             order = 15; break;
        case TS_INDIC_CONTEXT_VM_POST:              order = 16; break;
        case TS_INDIC_CONTEXT_M_OTHER:              order = 17; break; /* [MOther] */
        default:
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Tamil shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}

static TsResult
tamilSplitDualVowels(TS_CONST TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsInt32 index;
    TsUInt32 currChar;
    TsUInt32 newChar1, newChar2;
    TsResult result;

    /* This code checks for dual-side vowels and splits. */

    result = TS_OK;

    for (index = indicObj->textStart; index <= (indicObj->textEnd + *arrayGrowth); index++)
    {
        currChar = indicObj->shaperText->textInfoArray[index].character;
        switch(currChar)
        {
            case TS_TAMIL_VOWEL_SIGN_O:
                newChar1 = TS_TAMIL_VOWEL_SIGN_E;
                newChar2 = TS_TAMIL_VOWEL_SIGN_AA;
                break;
            case TS_TAMIL_VOWEL_SIGN_OO:
                newChar1 = TS_TAMIL_VOWEL_SIGN_EE;
                newChar2 = TS_TAMIL_VOWEL_SIGN_AA;
                break;
            case TS_TAMIL_VOWEL_SIGN_AU:
                newChar1 = TS_TAMIL_VOWEL_SIGN_E;
                newChar2 = TS_TAMIL_AU_LENGTH_MARK;
                break;
            default: /* don't split */
                newChar1 = 0;
                newChar2 = 0;
                break;
        }
        if(newChar1 != 0)
        {
            result = TsShaperText_splitCharacter(indicObj->shaperText, index, newChar1, newChar2);
            TS_CHECK_RESULT(result);
            *arrayGrowth += 1;
        }
    }
    return result;
}

static void
tamilBreakUpGraphemes(TS_CONST TsIndicControl *indicObj)
{
    TsInt32 index;

    /* break up Tamil graphemes, e.g. "KA + VIRAMA + KA + AA" -> "KA + VIRAMA" and "KA + AA" */

    for (index = indicObj->textStart + 2; index <= indicObj->textEnd; index++)
    {
        if( (indicObj->shaperText->textInfoArray[index - 1].character == TS_CHAR_TAMIL_SIGN_VIRAMA) &&
            (indicObj->shaperText->textInfoArray[index].glyphID != TsGlyphID_NOP) &&
           ((indicObj->shaperText->textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) == 0))
        {
            indicObj->shaperText->textInfoArray[index - 1].boundaryFlags |= TS_GRAPHEME_END;
            indicObj->shaperText->textInfoArray[index].boundaryFlags |= TS_GRAPHEME_START;
        }
    }
}

TsResult
TsShaper_shapeTamil(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;

    *arrayGrowth = 0;
    result = tamilSplitDualVowels(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);
    
    indicObj->textEnd += *arrayGrowth;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = NULL;
    indicObj->hasBelowBaseForm      = NULL;
    indicObj->hasPostBaseForm       = NULL;
    indicObj->hasVattuForm          = NULL;
    indicObj->hasRakarForm          = NULL;
    indicObj->getPreOTSortOrder     = tamilGetPreOTSortOrder;
    indicObj->getPostOTSortOrder    = NULL;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);

    tamilBreakUpGraphemes(indicObj);
    
    return result;
}

#endif /* TS_NO_INDIC */
