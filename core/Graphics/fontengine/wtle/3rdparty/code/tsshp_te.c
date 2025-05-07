/*****************************************************************************
 *
 *  tsshp_te.c - WTLE Shaping Interface -- Telugu shaping
 *
 *  Copyright (C) 2005-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"


#define TS_TELUGU_VOWEL_SIGN_E   0x0C46uL /* TELUGU VOWEL SIGN E   -- first half of AI */
#define TS_TELUGU_VOWEL_SIGN_AI  0x0C48uL /* TELUGU VOWEL SIGN AI  -- dual = pre+post-base matra = E + AI LENGTH MARK */
#define TS_TELUGU_AI_LENGTH_MARK 0x0C56uL /* TELUGU AI LENGTH MARK -- second half of AI */


static TsUInt8
teluguGetSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;
    
    /*
    Order according to MS Typography:
    
    {Cpre + H} + Cbase + [Mabove] + [Mbelow] + [Mpost] + {Cbelow + H} + {Cpost + H} + [VMpost]
    (Out of Mabove, Mbelow, Mpost and VMpost different combinations can be present)
    */

    switch(context)
    {
        case TS_INDIC_CONTEXT_M_PRE:                order =  1; break;

        case TS_INDIC_CONTEXT_C_PRE:
        case TS_INDIC_CONTEXT_C_BASE:               order =  2; break; /* {Cpre + H} + Cbase */

        case TS_INDIC_CONTEXT_M_ABOVE:              order =  3; break; /* [Mabove] */
        case TS_INDIC_CONTEXT_M_POST:               order =  4; break; /* [Mpost]  */
        case TS_INDIC_CONTEXT_LM_BELOW:             order =  5; break;

        case TS_INDIC_CONTEXT_C_VATTU:
        case TS_INDIC_CONTEXT_C_BELOW:              order =  6; break; /* {Cbelow + H} */
        case TS_INDIC_CONTEXT_C_BELOW_HALANT:       order =  7; break;

        case TS_INDIC_CONTEXT_C_POST:               order =  8; break; /* {Cpost + H} */
        case TS_INDIC_CONTEXT_C_POST_HALANT:        order =  9; break;

        case TS_INDIC_CONTEXT_VO:                   order = 10; break;
                                                    
        case TS_INDIC_CONTEXT_VM_BELOW:             order = 11; break;
        case TS_INDIC_CONTEXT_SM_BELOW:             order = 12; break;
        case TS_INDIC_CONTEXT_C_REPH:               order = 13; break;

        case TS_INDIC_CONTEXT_M_BELOW:              order = 14; break; /* [Mbelow] */

        case TS_INDIC_CONTEXT_VM_ABOVE:             order = 15; break;
        case TS_INDIC_CONTEXT_SM_ABOVE:             order = 16; break;
                                                             
        case TS_INDIC_CONTEXT_LM_ABOVE:             order = 17; break;
        case TS_INDIC_CONTEXT_LM_POST:              order = 18; break;
                                                             
        case TS_INDIC_CONTEXT_VM_POST:              order = 19; break; /* [VMpost] */
        case TS_INDIC_CONTEXT_M_OTHER:              order = 20; break; /* [MOther] */
        default:
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Telugu shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}

static TsResult
teluguSplitDualVowels(TS_CONST TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsInt32 index;
    TsResult result;

    /* This code checks for dual-side vowels and splits. */
    result = TS_OK;
    for (index = indicObj->textStart; index <= (indicObj->textEnd + *arrayGrowth); index++)
    {
        if(indicObj->shaperText->textInfoArray[index].character == TS_TELUGU_VOWEL_SIGN_AI)
        {
            result = TsShaperText_splitCharacter(indicObj->shaperText, index, TS_TELUGU_VOWEL_SIGN_E, TS_TELUGU_AI_LENGTH_MARK);
            TS_CHECK_RESULT(result);
            *arrayGrowth += 1;
        }
    }
    return result;
}


static TsBool
teluguHasBelowBaseForm(TsIndicControl *indicObj)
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
teluguHasVattuForm(TsIndicControl *indicObj)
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

TsResult
TsShaper_shapeTelugu(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;

    *arrayGrowth = 0;    

    result = teluguSplitDualVowels(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);

    indicObj->textEnd += *arrayGrowth;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = NULL;
    indicObj->hasBelowBaseForm      = teluguHasBelowBaseForm;
    indicObj->hasPostBaseForm       = NULL;
    indicObj->hasVattuForm          = teluguHasVattuForm;
    indicObj->hasRakarForm          = NULL;
    indicObj->getPreOTSortOrder     = teluguGetSortOrder;
    indicObj->getPostOTSortOrder    = NULL;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);

    return result;
}

#endif /* TS_NO_INDIC */
