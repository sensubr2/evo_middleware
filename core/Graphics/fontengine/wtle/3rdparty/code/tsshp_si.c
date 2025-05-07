/*****************************************************************************
 *
 *  tsshp_si.c - WTLE Shaping Interface -- Sinhala shaping
 *  Sinhala/Singhala/Sinhalese/Singhalese
 *
 *  Copyright (C) 2005-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"


#define TS_SINHALA_VOWEL_SIGN_EE        0x0DDAuL /* EE -> E + halant                    */
#define TS_SINHALA_VOWEL_SIGN_O         0x0DDCuL /* O  -> E + AA                        */
#define TS_SINHALA_VOWEL_SIGN_OO        0x0DDDuL /* OO -> O + halant -> E + AA + halant */
#define TS_SINHALA_VOWEL_SIGN_AU        0x0DDEuL /* AU -> E + vocalic_L                 */

#define TS_SINHALA_VOWEL_SIGN_E         0x0DD9uL /* E         */
#define TS_SINHALA_HALANT               0x0DCAuL /* halant    */
#define TS_SINHALA_VOWEL_SIGN_AA        0x0DCFuL /* AA        */
#define TS_SINHALA_VOWEL_SIGN_VOCALIC_L 0x0DDFuL /* vocalic_L */

#define TS_SINHALA_SIGN_AL_LAKUNA       0x0DCAuL /* SINHALA SIGN AL-LAKUNA */

/* C + H + ZWJ + Ya = C + Yansaya        */
/* \u0DCA\u200D\u0DBB ligates to Yansaya */

/* Ra + H + ZWJ + C = Repaya [reph] + C         */
/* \u0DBB\u0DCA\u200D ligates to Repaya         */
/* C + H + ZWJ + Ra = C + Rakaaraansaya [rakar] */
/* \u0DCA\u200D\u0DBB ligates to Rakaaraansaya, needs to be reordered after base char */


static TsUInt8
sinhalaGetPreOTSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;

    /* sort order to use before OpenType processing */

    /*

    MS Typography does not specify a sort order for Sinhala,
    but here's what they specify for Tamil:

    {Cpre + H} + [Mpre]* + Cbase + [Mabove] + [Mpost] + [VMpost]
    (Out of Mpre, Mabove and Mpost different combinations can be present)
    * Will be reordered at syllable start for shaping.

    */

    switch(context)
    {
        case TS_INDIC_CONTEXT_M_PRE:                order =  1; break; /* [Mpre] */

        case TS_INDIC_CONTEXT_C_PRE:
        case TS_INDIC_CONTEXT_C_BASE:
        case TS_INDIC_CONTEXT_C_VATTU:
        case TS_INDIC_CONTEXT_C_BELOW:
        case TS_INDIC_CONTEXT_C_POST:               order =  5; break; /* {Cpre + H} + Cbase */

        case TS_INDIC_CONTEXT_C_BELOW_HALANT:
        case TS_INDIC_CONTEXT_C_POST_HALANT:        order =  6; break;

        case TS_INDIC_CONTEXT_VO:                   order =  7; break;

        case TS_INDIC_CONTEXT_C_REPH:               order =  8; break;

        case TS_INDIC_CONTEXT_M_BELOW:              order =  9; break;
        case TS_INDIC_CONTEXT_VM_BELOW:             order = 10; break;
        case TS_INDIC_CONTEXT_SM_BELOW:             order = 11; break;
        case TS_INDIC_CONTEXT_M_ABOVE:              order = 12; break; /* [Mabove] */

        case TS_INDIC_CONTEXT_M_POST:
        case TS_INDIC_CONTEXT_LM_POST:              order = 13; break; /* [Mpost] */

        case TS_INDIC_CONTEXT_VM_ABOVE:             order = 14; break;
        case TS_INDIC_CONTEXT_SM_ABOVE:             order = 15; break;
        case TS_INDIC_CONTEXT_VM_POST:              order = 16; break; /* [VMpost] */
        case TS_INDIC_CONTEXT_M_OTHER:              order = 17; break; /* [MOther] */
        default:
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Sinhala shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}


static TsResult
sinhalaSplitMultiPartVowels(TS_CONST TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsInt32 index;
    TsUInt32 currChar;
    TsUInt32 newChar1, newChar2, newChar3;
    TsResult result;

    /* This code checks for multi-part vowels and splits them. */
    result = TS_OK;
    for (index = indicObj->textStart; index <= (indicObj->textEnd + *arrayGrowth); index++)
    {
        currChar = indicObj->shaperText->textInfoArray[index].character;
        switch(currChar)
        {
            case TS_SINHALA_VOWEL_SIGN_EE:
                newChar1 = TS_SINHALA_VOWEL_SIGN_E;
                newChar2 = TS_SINHALA_HALANT;
                newChar3 = 0;
                break;
            case TS_SINHALA_VOWEL_SIGN_O:
                newChar1 = TS_SINHALA_VOWEL_SIGN_E;
                newChar2 = TS_SINHALA_VOWEL_SIGN_AA;
                newChar3 = 0;
                break;
            case TS_SINHALA_VOWEL_SIGN_OO:
                newChar1 = TS_SINHALA_VOWEL_SIGN_E;
                newChar2 = TS_SINHALA_VOWEL_SIGN_AA;
                newChar3 = TS_SINHALA_HALANT;
                break;
            case TS_SINHALA_VOWEL_SIGN_AU:
                newChar1 = TS_SINHALA_VOWEL_SIGN_E;
                newChar2 = TS_SINHALA_VOWEL_SIGN_VOCALIC_L;
                newChar3 = 0;
                break;

            default: /* don't split */
                newChar1 = 0;
                newChar2 = 0;
                newChar3 = 0;
                break;
        }
        if(newChar1 != 0)
        {
            if(newChar3 == 0)
            {
                result = TsShaperText_splitCharacter(indicObj->shaperText, index, newChar1, newChar2);
                TS_CHECK_RESULT(result);
                *arrayGrowth += 1;
            } else
            {
                result = TsShaperText_trisectCharacter(indicObj->shaperText, index, newChar1, newChar2, newChar3);
                TS_CHECK_RESULT(result);
                *arrayGrowth += 2;
            }
        }
    }
    return result;
}


static TsBool
sinhalaHasRephForm(TsIndicControl *indicObj)
{
    TsBool result;

    result = FALSE;
    if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj))  == TS_INDIC_CLASS_C_RA )
    && (TsShaper_getIndicCharClass(TS_INDIC_NEXT_CHAR(indicObj))  == TS_INDIC_CLASS_H    )
    && (TsShaper_getIndicCharClass(TS_INDIC_NEXT2_CHAR(indicObj)) == TS_INDIC_CLASS_ZWJ  )
    && (TsShaper_getIndicCharClass(TS_INDIC_NEXT3_CHAR(indicObj)) != TS_INDIC_CLASS_C_RA ))
    {
        indicObj->rephSize = 3; /* Ra + H + ZWJ */
        result = TRUE;
    }
    return result;
}

static TsBool
sinhalaHasVattuForm(TsIndicControl *indicObj)
{
    TsBool result;

    result = FALSE;
    if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj))  == TS_INDIC_CLASS_C_RA) &&
       (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj))  == TS_INDIC_CLASS_ZWJ)    &&
       (TsShaper_getIndicCharClass(TS_INDIC_PREV2_CHAR(indicObj)) == TS_INDIC_CLASS_H))
    {
        indicObj->charsToConsume = 3; /* consume H + ZWJ + Ra */
        result = TRUE;
    }
    return result;
}

static TsBool
sinhalaHasPostBaseForm(TsIndicControl *indicObj)
{
    TsBool result;
    
    result = FALSE;
    if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj))  == TS_INDIC_CLASS_C_POST) &&
       (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj))  == TS_INDIC_CLASS_ZWJ)    &&
       (TsShaper_getIndicCharClass(TS_INDIC_PREV2_CHAR(indicObj)) == TS_INDIC_CLASS_H))
    {
        indicObj->charsToConsume = 3; /* consume H + ZWJ + C */
        result = TRUE;
    }
    return result;
}

static void
sinhalaBreakUpGraphemes(TS_CONST TsIndicControl *indicObj)
{
    TsInt32 index;

    /* break up Sinhala graphemes, e.g. "KA + VIRAMA + KA + AA" -> "KA + VIRAMA" and "KA + AA" */

    for (index = indicObj->textStart + 2; index <= indicObj->textEnd; index++)
    {
        if( (indicObj->shaperText->textInfoArray[index - 1].character == TS_SINHALA_SIGN_AL_LAKUNA) &&
            (indicObj->shaperText->textInfoArray[index].glyphID != TsGlyphID_NOP) &&
           ((indicObj->shaperText->textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) == 0))
        {
            indicObj->shaperText->textInfoArray[index - 1].boundaryFlags |= TS_GRAPHEME_END;
            indicObj->shaperText->textInfoArray[index].boundaryFlags |= TS_GRAPHEME_START;
        }
    }
}


TsResult
TsShaper_shapeSinhala(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;
    
    *arrayGrowth = 0;
    result = sinhalaSplitMultiPartVowels(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);
    indicObj->textEnd += *arrayGrowth;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = sinhalaHasRephForm;
    indicObj->hasBelowBaseForm      = NULL;
    indicObj->hasPostBaseForm       = sinhalaHasPostBaseForm;
    indicObj->hasVattuForm          = sinhalaHasVattuForm;
    indicObj->hasRakarForm          = NULL;
    indicObj->getPreOTSortOrder     = sinhalaGetPreOTSortOrder;
    indicObj->getPostOTSortOrder    = NULL;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);

    sinhalaBreakUpGraphemes(indicObj);

    return result;
}

#endif /* TS_NO_INDIC */
