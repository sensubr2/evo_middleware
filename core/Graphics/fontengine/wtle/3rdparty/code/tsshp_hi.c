/*****************************************************************************
 *
 *  tsshp_hi.c - WTLE Shaping Interface -- Devanagari shaping
 *  (supports Hindi, Marathi, and other languages that use the Devanagari script)
 *
 *  Copyright (C) 2005-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"


static TsUInt8
devanagariGetSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;

    /*
    Order according to MS Typography:
    [Mpre] + {Cpre + [Nukta] + H + [Ra + H]vattu} + Cbase + [Ra + H]vattu + [Mbelow] + [VMbelow] + [SMbelow] + [Mabove] + [Mpost] + [Ra + H]reph + [VMabove] + [SMabove] + [VMpost]
    (Only one of Mpre, Mbelow, Mabove or Mpost can be present)
    */

    switch(context)
    {
        case TS_INDIC_CONTEXT_M_PRE:                order =  1; break; /* [Mpre] */

        case TS_INDIC_CONTEXT_VO:                   order =  2; break;

        case TS_INDIC_CONTEXT_C_PRE:
        case TS_INDIC_CONTEXT_C_BASE:
        case TS_INDIC_CONTEXT_C_VATTU:
        case TS_INDIC_CONTEXT_C_BELOW:
        case TS_INDIC_CONTEXT_C_POST:               order =  5; break; /* {Cpre + [Nukta] + H + [Ra + H]vattu} + Cbase + [Ra + H]vattu */
    
        case TS_INDIC_CONTEXT_C_BELOW_HALANT:
        case TS_INDIC_CONTEXT_C_POST_HALANT:        order =  6; break;

                                                    
        case TS_INDIC_CONTEXT_M_BELOW:              order =  8; break; /* [Mbelow]     */
        case TS_INDIC_CONTEXT_VM_BELOW:             order =  9; break; /* [VMbelow]    */
        case TS_INDIC_CONTEXT_SM_BELOW:             order = 10; break; /* [SMbelow]    */
        case TS_INDIC_CONTEXT_M_ABOVE:              order = 11; break; /* [Mabove]     */
        case TS_INDIC_CONTEXT_M_POST:               order = 12; break; /* [Mpost]      */
        case TS_INDIC_CONTEXT_C_REPH:               order = 13; break; /* [Ra + H]reph */
        case TS_INDIC_CONTEXT_VM_ABOVE:             order = 14; break; /* [VMabove]    */
        case TS_INDIC_CONTEXT_SM_ABOVE:             order = 15; break; /* [SMabove]    */
        case TS_INDIC_CONTEXT_VM_POST:              order = 16; break; /* [VMpost]     */
        case TS_INDIC_CONTEXT_M_OTHER:              order = 17; break; /* [MOther]     */
        default:
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Devanagari shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}

static TsResult
marathiRraWorkaround(TS_CONST TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsInt32 index;
    TsResult result;

    /* NOTE: Font issue work-around!
             Some Devanagari fonts have a dot under the "eyelash" form of RRA,
             so replace RRA+VIRAMA with equivalent sequence RA+VIRAMA+ZWJ */

    *arrayGrowth = 0;
    result = TS_OK;
    for (index = indicObj->textStart; index <= (indicObj->textEnd + *arrayGrowth); index++)
    {
        if(indicObj->shaperText->textInfoArray[index].character == TS_CHAR_DEVANAGARI_LETTER_RRA)
        {
            if(indicObj->shaperText->textInfoArray[index+1].character == TS_CHAR_DEVANAGARI_SIGN_HALANT) /* HALANT == VIRAMA */
            {
                indicObj->shaperText->textInfoArray[index].character = TS_CHAR_DEVANAGARI_LETTER_RA;
                result = TsShaperText_splitCharacter(indicObj->shaperText, index + 1, TS_CHAR_DEVANAGARI_SIGN_HALANT, TS_CHAR_ZWJ);
                TS_CHECK_RESULT(result);
                *arrayGrowth += 1;
            }
        }
    }
    return result;
}

static TsBool
devanagariHasRephForm(TsIndicControl *indicObj)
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
devanagariHasVattuForm(TsIndicControl *indicObj)
{
    TsBool result;

    result = FALSE;
    if(indicObj->foundBaseChar)
    {
        /* pre-base */
        if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj)) == TS_INDIC_CLASS_C_RA) &&
           (TsShaper_getIndicCharClass(TS_INDIC_NEXT_CHAR(indicObj)) == TS_INDIC_CLASS_H))
        {
            if(TsShaper_getIndicCharClass(TS_INDIC_NEXT2_CHAR(indicObj)) != TS_INDIC_CLASS_ZWJ)
            {
                result = TRUE;
            } else if(TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H) 
            {
                /* note that RA + H + ZWJ is RA_eyelash, not RA_vattu, but C + H + RA + H + ZWJ forms RA_vattu per table 9-4 in The Unicode Standard 5.0 */
                result = TRUE;
            }
        }
    } 
    else
    {
        /* post-base */
        if((TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj)) == TS_INDIC_CLASS_C_RA) &&
           (TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H))
        {
            indicObj->charsToConsume = 2; /* consume H + C */
            result = TRUE;
        }
    }
        
    return result;
}


TsResult
TsShaper_shapeDevanagari(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;

    result = marathiRraWorkaround(indicObj, arrayGrowth);
    TS_CHECK_RESULT(result);
    indicObj->textEnd += *arrayGrowth;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = devanagariHasRephForm;
    indicObj->hasBelowBaseForm      = NULL;
    indicObj->hasPostBaseForm       = NULL;
    indicObj->hasVattuForm          = devanagariHasVattuForm;
    indicObj->hasRakarForm          = NULL;
    indicObj->getPreOTSortOrder     = devanagariGetSortOrder;
    indicObj->getPostOTSortOrder    = NULL;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);

    return result;
}

#endif /* TS_NO_INDIC */
