/*****************************************************************************
 *
 *  tsshp_kn.c - WTLE Shaping Interface -- Kannada shaping
 *
 *  Copyright (C) 2005-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"


#define TS_KANNADA_VOWEL_SIGN_II 0x0CC0uL /* KANNADA VOWEL SIGN II -> I + length_mark    */
#define TS_KANNADA_VOWEL_SIGN_EE 0x0CC7uL /* KANNADA VOWEL SIGN EE -> E + length_mark    */
#define TS_KANNADA_VOWEL_SIGN_AI 0x0CC8uL /* KANNADA VOWEL SIGN AI -> E + AI_length_mark */
#define TS_KANNADA_VOWEL_SIGN_O  0x0CCAuL /* KANNADA VOWEL SIGN O  -> E + UU             */
#define TS_KANNADA_VOWEL_SIGN_OO 0x0CCBuL /* KANNADA VOWEL SIGN OO -> O + length_mark -> E + UU + length_mark */

#define TS_KANNADA_VOWEL_SIGN_I   0x0CBFuL /* KANNADA VOWEL SIGN I  */
#define TS_KANNADA_VOWEL_SIGN_UU  0x0CC2uL /* KANNADA VOWEL SIGN UU */
#define TS_KANNADA_VOWEL_SIGN_E   0x0CC6uL /* KANNADA VOWEL SIGN E  */
#define TS_KANNADA_LENGTH_MARK    0x0CD5uL /* KANNADA LENGTH MARK   */
#define TS_KANNADA_AI_LENGTH_MARK 0x0CD6uL /* KANNADA AI LENGTH MARK */


static TsUInt8
kannadaGetPreOTSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;

    /* sort order to use before OpenType processing */

    /* From MS Typography site:
    For Kannada:
    {Cpre + H} + Cbase + [Mabove] + [Mpost] + {Cbelow + H} + {Cpost + H} + [LMpost] + [Ra + H]reph + [VMpost]
    (Out of Mabove, Mbelow, Mpost and LMpost different combinations can be present)

    In the absence of a vowel, we'll have
    {Cpre + [Nukta] + H + [Ra + H]vattu} + Cbase + [Ra + H]vattu + H

    Finally, a syllable with independent vowel will look like
    VO + [VM1] + [VM2]
    */

    switch(context)
    {
        case TS_INDIC_CONTEXT_M_PRE:                order =  1; break;

        case TS_INDIC_CONTEXT_C_PRE:
        case TS_INDIC_CONTEXT_C_BASE:               order =  2; break;

        case TS_INDIC_CONTEXT_M_ABOVE:              order =  3; break;
        case TS_INDIC_CONTEXT_M_POST:               order =  4; break;

        case TS_INDIC_CONTEXT_C_VATTU:
        case TS_INDIC_CONTEXT_C_BELOW:              order =  5; break;
        case TS_INDIC_CONTEXT_C_BELOW_HALANT:       order =  6; break;

        case TS_INDIC_CONTEXT_VO:                   order =  7; break;

        case TS_INDIC_CONTEXT_C_POST:               order =  8; break;
        case TS_INDIC_CONTEXT_C_POST_HALANT:        order =  9; break;


        case TS_INDIC_CONTEXT_LM_ABOVE:
        case TS_INDIC_CONTEXT_LM_BELOW:
        case TS_INDIC_CONTEXT_LM_POST:              order = 10; break;

        case TS_INDIC_CONTEXT_C_REPH:               order = 11; break;


        case TS_INDIC_CONTEXT_M_BELOW:              order = 12; break;
        case TS_INDIC_CONTEXT_VM_BELOW:             order = 13; break;
        case TS_INDIC_CONTEXT_SM_BELOW:             order = 14; break;
        case TS_INDIC_CONTEXT_VM_ABOVE:             order = 15; break;
        case TS_INDIC_CONTEXT_SM_ABOVE:             order = 16; break;
        case TS_INDIC_CONTEXT_VM_POST:              order = 17; break;
        case TS_INDIC_CONTEXT_M_OTHER:              order = 18; break; /* [MOther] */
        default:
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Kannada shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}


static TsResult
kannadaSplitMultiPartVowels(TS_CONST TsIndicControl *indicObj, TsInt32 *arrayGrowth)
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
            case TS_KANNADA_VOWEL_SIGN_II:
                newChar1 = TS_KANNADA_VOWEL_SIGN_I;
                newChar2 = TS_KANNADA_LENGTH_MARK;
                newChar3 = 0;
                break;
            case TS_KANNADA_VOWEL_SIGN_EE:
                newChar1 = TS_KANNADA_VOWEL_SIGN_E;
                newChar2 = TS_KANNADA_LENGTH_MARK;
                newChar3 = 0;
                break;
            case TS_KANNADA_VOWEL_SIGN_AI:
                newChar1 = TS_KANNADA_VOWEL_SIGN_E;
                newChar2 = TS_KANNADA_AI_LENGTH_MARK;
                newChar3 = 0;
                break;
            case TS_KANNADA_VOWEL_SIGN_O:
                newChar1 = TS_KANNADA_VOWEL_SIGN_E;
                newChar2 = TS_KANNADA_VOWEL_SIGN_UU;
                newChar3 = 0;
                break;
            case TS_KANNADA_VOWEL_SIGN_OO:
                newChar1 = TS_KANNADA_VOWEL_SIGN_E;
                newChar2 = TS_KANNADA_VOWEL_SIGN_UU;
                newChar3 = TS_KANNADA_LENGTH_MARK;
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
kannadaHasRephForm(TsIndicControl *indicObj)
{
    TsBool result;

    result = FALSE;
    if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj))  == TS_INDIC_CLASS_C_RA ) &&
       (TsShaper_getIndicCharClass(TS_INDIC_NEXT_CHAR(indicObj))  == TS_INDIC_CLASS_H    ))
    {
        indicObj->rephSize = 2; /* Ra + H */
        result = TRUE;
    }
    return result;
}


static TsBool
kannadaHasBelowBaseForm(TsIndicControl *indicObj)
{
    TsBool result;

    /*
    According to MS Typography:
        In Kannada the base consonant cannot be farther than 3 consonants from
        the end of the syllable.
    */
    result = FALSE;
    if(indicObj->numConsonantsFound <= 3)
    {
        if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj))  == TS_INDIC_CLASS_C_BELOW) &&
           (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H))
        {
            indicObj->charsToConsume = 2; /* consume H + C */
            result = TRUE;
        }
    }
    return result;
}

static TsBool
kannadaHasVattuForm(TsIndicControl *indicObj)
{
    TsBool result;

    /*
    According to MS Typography:
        In Kannada the base consonant cannot be farther than 3 consonants from
        the end of the syllable.
    */
    result = FALSE;
    if(indicObj->numConsonantsFound <= 3)
    {
        if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj)) == TS_INDIC_CLASS_C_RA) && /* i.e. RA's vattu form = below base form */
           (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H))
        {
            indicObj->charsToConsume = 2; /* consume H + C */
            result = TRUE;
        }
    }
    return result;
}


TsResult
TsShaper_shapeKannada(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;

    *arrayGrowth = 0;
    result = kannadaSplitMultiPartVowels(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);
    indicObj->textEnd += *arrayGrowth;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = kannadaHasRephForm;
    indicObj->hasBelowBaseForm      = kannadaHasBelowBaseForm;
    indicObj->hasPostBaseForm       = NULL;
    indicObj->hasVattuForm          = kannadaHasVattuForm;
    indicObj->hasRakarForm          = NULL;
    indicObj->getPreOTSortOrder     = kannadaGetPreOTSortOrder;
    indicObj->getPostOTSortOrder    = NULL;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);

    return result;
}

#endif /* TS_NO_INDIC */
