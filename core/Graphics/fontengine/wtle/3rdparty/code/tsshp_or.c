/*****************************************************************************
 *
 *  tsshp_or.c - WTLE Shaping Interface -- Oriya shaping
 *
 *  Copyright (C) 2005-2010, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"


#define TS_ORIYA_VOWEL_SIGN_AI  0x0B48uL /* AI = E + AI_length_mark */
#define TS_ORIYA_VOWEL_SIGN_O   0x0B4BuL /* O  = E + AA             */
#define TS_ORIYA_VOWEL_SIGN_AU  0x0B4CuL /* AU = E + AU_length_mark */

#define TS_ORIYA_VOWEL_SIGN_AA  0x0B3EuL /* AA             */
#define TS_ORIYA_VOWEL_SIGN_E   0x0B47uL /* E              */
#define TS_ORIYA_AI_LENGTH_MARK 0x0B56uL /* AI_length_mark */
#define TS_ORIYA_AU_LENGTH_MARK 0x0B57uL /* AU_length_mark */


static TsUInt8
oriyaGetSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    /*
    For info on reordering Oriya glyphs, see "Shaping: Oriya OpenType Specification" from Microsoft:
    http://www.microsoft.com/typography/otfntdev/oriyaot/shaping.aspx
    */

    order = 0;

    switch(context)
    {
        case TS_INDIC_CONTEXT_M_PRE:          order =  1; break;

        case TS_INDIC_CONTEXT_C_PRE:          order =  2; break;

        case TS_INDIC_CONTEXT_C_BASE:         order =  3; break;

        case TS_INDIC_CONTEXT_VO:             order =  4; break;

        case TS_INDIC_CONTEXT_M_ABOVE:        order =  5; break;

        case TS_INDIC_CONTEXT_C_REPH:         order =  6; break;


        case TS_INDIC_CONTEXT_LM_ABOVE:
        case TS_INDIC_CONTEXT_VM_ABOVE:       order =  7; break;

        
        case TS_INDIC_CONTEXT_C_VATTU:
        case TS_INDIC_CONTEXT_C_BELOW:        order =  8; break;
        case TS_INDIC_CONTEXT_C_BELOW_HALANT: order =  9; break;

        case TS_INDIC_CONTEXT_M_BELOW:        order = 10; break;

        case TS_INDIC_CONTEXT_VM_BELOW:       order = 11; break;

        case TS_INDIC_CONTEXT_SM_BELOW:       order = 12; break;


        case TS_INDIC_CONTEXT_SM_ABOVE:       order = 13; break;

        case TS_INDIC_CONTEXT_C_POST:         order = 14; break;

        case TS_INDIC_CONTEXT_C_POST_HALANT:  order = 15; break;

        case TS_INDIC_CONTEXT_M_POST:         order = 16; break;

        case TS_INDIC_CONTEXT_LM_POST:
        case TS_INDIC_CONTEXT_VM_POST:        order = 17; break;
        case TS_INDIC_CONTEXT_M_OTHER:        order = 18; break; /* [MOther] */

        default:
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Oriya shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}

static TsUInt8
oriyaGetPostOTSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    /* sort order to use after OpenType processing */

    switch(context)
    {
        case TS_INDIC_CONTEXT_C_PRE:                order =  1; break;
        case TS_INDIC_CONTEXT_M_PRE:                order =  2; break;
        default:                                    order =  3; break;
    }
    return order;
}

static TsResult
oriyaSplitDualVowels(TS_CONST TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsInt32 index;
    TsUInt32 currChar;
    TsUInt32 newChar1, newChar2;
    TsResult result;

    /* This code checks for two-part vowels and splits them. */
    result = TS_OK;
    for (index = indicObj->textStart; index <= (indicObj->textEnd + *arrayGrowth); index++)
    {
        currChar = indicObj->shaperText->textInfoArray[index].character;
        switch(currChar)
        {
            case TS_ORIYA_VOWEL_SIGN_AI:
                newChar1 = TS_ORIYA_VOWEL_SIGN_E;
                newChar2 = TS_ORIYA_AI_LENGTH_MARK;
                break;
            case TS_ORIYA_VOWEL_SIGN_O:
                newChar1 = TS_ORIYA_VOWEL_SIGN_E;
                newChar2 = TS_ORIYA_VOWEL_SIGN_AA;
                break;
            case TS_ORIYA_VOWEL_SIGN_AU:
                newChar1 = TS_ORIYA_VOWEL_SIGN_E;
                newChar2 = TS_ORIYA_AU_LENGTH_MARK;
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
oriyaHasRephForm(TsIndicControl *indicObj)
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
oriyaHasBelowBaseForm(TsIndicControl *indicObj)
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
oriyaHasVattuForm(TsIndicControl *indicObj)
{
    TsBool result;

    result = FALSE;
    if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj)) == TS_INDIC_CLASS_C_RA) &&
       (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H))
    {
        indicObj->charsToConsume = 2; /* consume H + C */
        result = TRUE;
    }

    return result;
}

static TsBool
oriyaHasPostBaseForm(TsIndicControl *indicObj)
{
    TsBool result;
    
    result = FALSE;
    if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj))  == TS_INDIC_CLASS_C_POST) &&
       (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H))
    {
        indicObj->charsToConsume = 2; /* consume H + C */
        result = TRUE;
    }
    return result;
}




TsResult
TsShaper_shapeOriya(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;

    *arrayGrowth = 0;
    result = oriyaSplitDualVowels(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);
    indicObj->textEnd += *arrayGrowth;

    indicObj->getCharClass       = TsShaper_getIndicCharClass;
    indicObj->hasRephForm        = oriyaHasRephForm;
    indicObj->hasBelowBaseForm   = oriyaHasBelowBaseForm;
    indicObj->hasPostBaseForm    = oriyaHasPostBaseForm;
    indicObj->hasVattuForm       = oriyaHasVattuForm;
    indicObj->hasRakarForm       = NULL;
    indicObj->getPreOTSortOrder  = oriyaGetSortOrder;
    indicObj->getPostOTSortOrder = oriyaGetPostOTSortOrder;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);

    return result;
}


#endif /* TS_NO_INDIC */
