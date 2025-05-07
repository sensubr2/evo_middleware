/*****************************************************************************
 *
 *  tsshp_bn.c - WTLE Shaping Interface -- Bengali shaping
 *  (supports Bengali, Assamese, Manipuri, and other languages that use the Bengali script)
 *
 *  Copyright (C) 2005-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"

#define TS_BENGALI_VOWEL_SIGN_O   0x09CBuL /* BENGALI VOWEL SIGN O   -- dual = pre+post-base matra  */
#define TS_BENGALI_VOWEL_SIGN_AU  0x09CCuL /* BENGALI VOWEL SIGN AU  -- dual = pre+post-base matra */
#define TS_BENGALI_VOWEL_SIGN_E   0x09C7uL /* BENGALI VOWEL SIGN E   -- first half of O & AU */
#define TS_BENGALI_VOWEL_SIGN_AA  0x09BEuL /* BENGALI VOWEL SIGN AA  -- second half of O */
#define TS_BENGALI_AU_LENGTH_MARK 0x09D7uL /* BENGALI AU LENGTH MARK -- second half of AU */


static TsUInt8
bengaliGetSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;

    /*
    Order according to MS Typography:

    [Mpre] + {Cpre + [Nukta] + H} +Cbase + {Cbelow + H} + [Mbelow] + [Mabove] + [Ra + H]reph + [VMabove] + [Cpost + H] + [Mpost] + [VMpost]
    
    (Out of Mpre, Mbelow, Mabove or Mpost at most two can be present)
    */

    /* 
    What Microsoft seems to actually be using has [VMabove] later in the sequence, i.e.: 
    ...+ [Mpost] + [VMabove] + [VMpost] 
    */

    switch(context)
    {
        case TS_INDIC_CONTEXT_M_PRE:                order =  1; break; /* [Mpre] */

        case TS_INDIC_CONTEXT_C_PRE:                order =  2; break; /* {Cpre + [Nukta] + H} */

        case TS_INDIC_CONTEXT_C_BASE:               order =  3; break; /* Cbase */

        case TS_INDIC_CONTEXT_C_VATTU:
        case TS_INDIC_CONTEXT_C_BELOW:              order =  4; break; /* {Cbelow + H} */
        case TS_INDIC_CONTEXT_C_BELOW_HALANT:       order =  5; break;

        case TS_INDIC_CONTEXT_VO:                   order =  6; break;
                                                    
        case TS_INDIC_CONTEXT_M_BELOW:              order =  7; break; /* [Mbelow] */
        case TS_INDIC_CONTEXT_VM_BELOW:             order =  8; break;
        case TS_INDIC_CONTEXT_SM_BELOW:             order =  9; break;
        case TS_INDIC_CONTEXT_M_ABOVE:              order = 10; break; /* [Mabove] */

        case TS_INDIC_CONTEXT_C_REPH:               order = 11; break; /* [Ra + H]reph */

        case TS_INDIC_CONTEXT_C_POST:               order = 12; break; /* [Cpost + H] */
        case TS_INDIC_CONTEXT_C_POST_HALANT:        order = 13; break;

        case TS_INDIC_CONTEXT_M_POST:
        case TS_INDIC_CONTEXT_LM_POST:              order = 14; break; /* [Mpost] */

        case TS_INDIC_CONTEXT_VM_ABOVE:             order = 15; break; /* [VMabove] */
        
        case TS_INDIC_CONTEXT_SM_ABOVE:             order = 16; break;
        case TS_INDIC_CONTEXT_VM_POST:              order = 17; break; /* [VMpost] */
        case TS_INDIC_CONTEXT_M_OTHER:              order = 18; break; /* [MOther] */
        default:
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Bengali shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}

static TsResult
bengaliSplitDualVowels(TS_CONST TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsInt32 index;
    TsResult result;

    /* This code checks for dual-side vowels and splits. */

    result = TS_OK;
    for (index = indicObj->textStart; index <= (indicObj->textEnd + *arrayGrowth); index++)
    {
        if(indicObj->shaperText->textInfoArray[index].character == TS_BENGALI_VOWEL_SIGN_O)
        {
            result = TsShaperText_splitCharacter(indicObj->shaperText, index, TS_BENGALI_VOWEL_SIGN_E, TS_BENGALI_VOWEL_SIGN_AA);
            TS_CHECK_RESULT(result);
            *arrayGrowth += 1;
        } else if(indicObj->shaperText->textInfoArray[index].character == TS_BENGALI_VOWEL_SIGN_AU)
        {
            result = TsShaperText_splitCharacter(indicObj->shaperText, index, TS_BENGALI_VOWEL_SIGN_E, TS_BENGALI_AU_LENGTH_MARK);
            TS_CHECK_RESULT(result);
            *arrayGrowth += 1;
        }
    }
    return result;
}

static TsBool
bengaliHasRephForm(TsIndicControl *indicObj)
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
bengaliHasBelowBaseForm(TsIndicControl *indicObj)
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
bengaliHasVattuForm(TsIndicControl *indicObj)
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
bengaliHasPostBaseForm(TsIndicControl *indicObj)
{
    TsBool result;
    
    result = FALSE;
    if ((indicObj->numConsonantsFound == 1) /* YA must be the final consonant to become YA_phalaa */
     && (TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj))  == TS_INDIC_CLASS_C_POST)
     && (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H)
     && (TsShaper_getIndicCharClass(TS_INDIC_NEXT_CHAR(indicObj)) != TS_INDIC_CLASS_NUKTA))
    {
        indicObj->charsToConsume = 2; /* consume H + C */
        result = TRUE;
    }
    return result;
}

TsResult
TsShaper_shapeBengali(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;
    
    *arrayGrowth = 0;
    result = bengaliSplitDualVowels(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);

    indicObj->textEnd += *arrayGrowth;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = bengaliHasRephForm;
    indicObj->hasBelowBaseForm      = bengaliHasBelowBaseForm;
    indicObj->hasPostBaseForm       = bengaliHasPostBaseForm;
    indicObj->hasVattuForm          = bengaliHasVattuForm;
    indicObj->hasRakarForm          = NULL;
    indicObj->getPreOTSortOrder     = bengaliGetSortOrder;
    indicObj->getPostOTSortOrder    = NULL;
    
    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);

    return result;
}

#endif /* TS_NO_INDIC */
