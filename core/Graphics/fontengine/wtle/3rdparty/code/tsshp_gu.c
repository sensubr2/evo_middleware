/*****************************************************************************
 *
 *  tsshp_gu.c - WTLE Shaping Interface -- Gujarati shaping
 *
 *  Copyright (C) 2005, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_INDIC

#include "pvshaper.h"

static TsUInt8
gujaratiGetSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;
                                  
    /* Order according to MS Typography:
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
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Gujarati shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}


static TsBool
gujaratiHasRephForm(TsIndicControl *indicObj)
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
gujaratiHasVattuForm(TsIndicControl *indicObj)
{
    TsBool result;

    result = FALSE;
    if(TsShaper_getIndicCharClass(TS_INDIC_CURR_CHAR(indicObj)) == TS_INDIC_CLASS_C_RA) /* i.e. RA's vattu form = below base form */
    {
        if(TsShaper_getIndicCharClass(TS_INDIC_PREV_CHAR(indicObj)) == TS_INDIC_CLASS_H)
        {
            indicObj->charsToConsume = 2; /* consume H + C */
            result = TRUE;
        }
    }

    return result;
}

TsResult
TsShaper_shapeGujarati(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;
    
    *arrayGrowth = 0;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = gujaratiHasRephForm;
    indicObj->hasBelowBaseForm      = NULL;
    indicObj->hasPostBaseForm       = NULL;
    indicObj->hasVattuForm          = gujaratiHasVattuForm;
    indicObj->hasRakarForm          = NULL;
    indicObj->getPreOTSortOrder     = gujaratiGetSortOrder;
    indicObj->getPostOTSortOrder    = NULL;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);

    return result;
}

#endif /* TS_NO_INDIC */
