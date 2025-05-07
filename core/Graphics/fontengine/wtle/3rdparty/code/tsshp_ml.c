/*****************************************************************************
 *
 *  tsshp_ml.c - WTLE Shaping Interface -- Malayalam shaping
 *
 *  Copyright (C) 2005-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"


#define TS_MALAYALAM_VOWEL_SIGN_AA  0x0D3EuL /* MALAYALAM VOWEL SIGN AA  */
#define TS_MALAYALAM_VOWEL_SIGN_E   0x0D46uL /* MALAYALAM VOWEL SIGN E   */
#define TS_MALAYALAM_VOWEL_SIGN_EE  0x0D47uL /* MALAYALAM VOWEL SIGN EE  */
#define TS_MALAYALAM_AU_LENGTH_MARK 0x0D57uL /* MALAYALAM AU LENGTH MARK */

#define TS_MALAYALAM_VOWEL_SIGN_O  0x0D4AuL  /* MALAYALAM VOWEL SIGN O  -> E + AA             */
#define TS_MALAYALAM_VOWEL_SIGN_OO 0x0D4BuL  /* MALAYALAM VOWEL SIGN OO -> EE + AA            */
#define TS_MALAYALAM_VOWEL_SIGN_AU 0x0D4CuL  /* MALAYALAM VOWEL SIGN AU -> E + AU length mark */

#define TS_MALAYALAM_LETTER_RA   0x0D30uL /* MALAYALAM LETTER RA   */
#define TS_MALAYALAM_LETTER_RRA  0x0D31uL /* MALAYALAM LETTER RRA  */

#define TS_MALAYALAM_SIGN_VIRAMA 0x0D4DuL /* MALAYALAM SIGN VIRAMA */


static TsUInt8
malayalamGetPreOTSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;

    /* sort order to use before OpenType processing */

    /*

    Order according to MS Typography:

    For Reformed Malayalam:
    {Kh} + [Mpre1]* + [Mpre2]* + [Rh]* + Kf + {Ks} + [Mbelow] + [Kp] + [Mpost] + [VMpost]
    (Out of Mpre1, Mpre2, Mbelow or Mpost different combinations can be present)


    For Traditional Malayalam:
    {Kh} + [Mpre1]* + [Mpre2]* + [Rh]* + Kf + {Ks} + [Mbelow] + [Reph] + [Kp] + [Mpost] + [VMpost]
    (Out of Mpre1, Mpre2, Mbelow or Mpost different combinations can be present)

    * Will be reordered at syllable start for shaping.

    */

    switch(context)
    {
        case TS_INDIC_CONTEXT_M_PRE:                order =  1; break;

        case TS_INDIC_CONTEXT_C_PRE:
        case TS_INDIC_CONTEXT_C_BASE:
        case TS_INDIC_CONTEXT_C_VATTU:
        case TS_INDIC_CONTEXT_C_BELOW:
        case TS_INDIC_CONTEXT_C_RAKAR:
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
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Malayalam shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}

static TsUInt8
malayalamGetPostOTSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    /* sort order to use after OpenType processing */

    switch(context)
    {
        case TS_INDIC_CONTEXT_C_PRE:                order =  1; break;
        case TS_INDIC_CONTEXT_M_PRE:                order =  2; break;
        case TS_INDIC_CONTEXT_C_RAKAR:              order =  3; break;
        default:                                    order =  4; break;
    }
    return order;
}

static TsResult
malayalamSplitDualVowels(TS_CONST TsIndicControl *indicObj, TsInt32 *arrayGrowth)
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
            case TS_MALAYALAM_VOWEL_SIGN_O:
                newChar1 = TS_MALAYALAM_VOWEL_SIGN_E;
                newChar2 = TS_MALAYALAM_VOWEL_SIGN_AA;
                break;
            case TS_MALAYALAM_VOWEL_SIGN_OO:
                newChar1 = TS_MALAYALAM_VOWEL_SIGN_EE;
                newChar2 = TS_MALAYALAM_VOWEL_SIGN_AA;
                break;
            case TS_MALAYALAM_VOWEL_SIGN_AU:
                newChar1 = TS_MALAYALAM_VOWEL_SIGN_E;
                newChar2 = TS_MALAYALAM_AU_LENGTH_MARK;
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


static TsBool
malayalamHasBelowBaseForm(TsIndicControl *indicObj)
{
    TsBool result;

    result = FALSE;
    if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj)) == TS_INDIC_CLASS_C_BELOW) && 
       (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H))
    {
        indicObj->charsToConsume = 2; /* consume H + C */
        result = TRUE;
    }

    return result;
}

static TsBool
malayalamHasPostBaseForm(TsIndicControl *indicObj)
{
    TsBool result;
    
    result = FALSE;
    if((indicObj->numBelowBaseConsonantsFound == 0)
    && (TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj))  == TS_INDIC_CLASS_C_POST)
    && (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H))
    {
        indicObj->charsToConsume = 2; /* consume H + C */
        result = TRUE;
    }
    return result;
}

static TsBool
malayalamHasRakarForm(TsIndicControl *indicObj)
{
    TsBool result;

    result = FALSE;
    if((indicObj->numBelowBaseConsonantsFound == 0)
    && (TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj)) == TS_INDIC_CLASS_C_RA)
    && (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H))
    {
        indicObj->charsToConsume = 2; /* consume H + C */
        result = TRUE;
    }

    return result;
}


static TsBool
isConsonant(indicCharClass charClass)
{
    TsBool isNonRraC;

    switch(charClass)
    {
        case TS_INDIC_CLASS_C:
        case TS_INDIC_CLASS_C_BELOW:
        case TS_INDIC_CLASS_C_POST:
        case TS_INDIC_CLASS_C_RA:
            isNonRraC = TRUE;
            break;
        default:
            isNonRraC = FALSE;
            break;
    }

    return isNonRraC;
}

static void
malayalamRraRakarWorkaround(TS_CONST TsIndicControl *indicObj)
{
    TsInt32 index;
    TsBool replaceRraWithRa;
    indicCharClass charClass;
    TsUInt32 character;

    /* NOTE: need this because most fonts seem to be missing the Rakar form of RRA,
       but have it for RA: */

    for (index = indicObj->textStart; index <= indicObj->textEnd; index++)
    {
        if (indicObj->shaperText->textInfoArray[index].character == TS_MALAYALAM_LETTER_RRA)
        {
            if((index - indicObj->textStart) >= 2)
            {
                character = indicObj->shaperText->textInfoArray[index - 2].character;
                charClass = TsShaper_getIndicCharClass(character);
                if ((indicObj->shaperText->textInfoArray[index - 1].character == TS_MALAYALAM_SIGN_VIRAMA) &&
                    (isConsonant(charClass) && (character != TS_MALAYALAM_LETTER_RRA)))
                {
                    replaceRraWithRa = FALSE;
                    if((indicObj->textEnd - index) < 2)
                    {
                        /* C + H + RRA  */
                        replaceRraWithRa = TRUE;
                    } else
                    {
                        if (indicObj->shaperText->textInfoArray[index + 1].character == TS_MALAYALAM_SIGN_VIRAMA)
                        {
                            charClass = TsShaper_getIndicCharClass(indicObj->shaperText->textInfoArray[index + 2].character);
                            if (!isConsonant(charClass))
                            {
                                /* C + H + RRA + H + not(C) */
                                replaceRraWithRa = TRUE;
                            }
                        } else
                        {
                            /* C + H + RAA + not(H) */
                            replaceRraWithRa = TRUE;
                        }
                    }
                    if(replaceRraWithRa)
                    {
                        indicObj->shaperText->textInfoArray[index].character = TS_MALAYALAM_LETTER_RA;
                    }
                }
            }
        }
    }
}

TsResult
TsShaper_shapeMalayalam(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;

    *arrayGrowth = 0;

    result = malayalamSplitDualVowels(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);
    
    malayalamRraRakarWorkaround(indicObj);
    indicObj->textEnd += *arrayGrowth;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = NULL;
    indicObj->hasBelowBaseForm      = malayalamHasBelowBaseForm;
    indicObj->hasPostBaseForm       = malayalamHasPostBaseForm;
    indicObj->hasVattuForm          = NULL;
    indicObj->hasRakarForm          = malayalamHasRakarForm;
    indicObj->getPreOTSortOrder     = malayalamGetPreOTSortOrder;
    indicObj->getPostOTSortOrder    = malayalamGetPostOTSortOrder;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);

    return result;
}

#endif /* TS_NO_INDIC */
