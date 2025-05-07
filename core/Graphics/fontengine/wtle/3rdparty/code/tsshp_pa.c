/*****************************************************************************
 *
 *  tsshp_pa.c - WTLE Shaping Interface -- Gurmukhi shaping
 *  (Gurmukhi script for the Punjabi language)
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
gurmukhiGetSortOrder(TsContextPosition context)
{
    TsUInt8 order;

    order = 0;

    /*
    
    Sort order according to MS Typography:
    
    [Mpre] + {Cpre + [Nukta] + H} + Cbase + [Cbelow + H] + [Mbelow] + [Mabove] + [Cpost + H] + [Mpost] + [VMabove]
    (Only one of Mpre, Mbelow, Mabove or Mpost can be present)
    
    */
    switch(context)
    {
        case TS_INDIC_CONTEXT_M_PRE:                order =  1; break; /* [Mpre] */

        case TS_INDIC_CONTEXT_C_PRE:                order =  2; break; /* {Cpre + [Nukta] + H} */

        case TS_INDIC_CONTEXT_C_BASE:               order =  3; break; /* Cbase */

        case TS_INDIC_CONTEXT_C_BELOW:              order =  4; break; /* [Cbelow + H] */
        case TS_INDIC_CONTEXT_C_BELOW_HALANT:       order =  5; break;
    
        case TS_INDIC_CONTEXT_VO:                   order =  6; break;
                                                    
        case TS_INDIC_CONTEXT_M_BELOW:              order =  7; break;  /* [Mbelow] */
        case TS_INDIC_CONTEXT_VM_BELOW:             order =  8; break;
        case TS_INDIC_CONTEXT_SM_BELOW:             order =  9; break;
        case TS_INDIC_CONTEXT_M_ABOVE:              order = 10; break; /* [Mabove] */

        case TS_INDIC_CONTEXT_C_POST:               order = 11; break; /* [Cpost + H] */
        case TS_INDIC_CONTEXT_C_POST_HALANT:        order = 12; break;

        case TS_INDIC_CONTEXT_M_POST:               order = 13; break; /* [Mpost] */
        case TS_INDIC_CONTEXT_VM_ABOVE:             order = 14; break; /* [VMabove] */
        case TS_INDIC_CONTEXT_SM_ABOVE:             order = 15; break;
        case TS_INDIC_CONTEXT_VM_POST:              order = 16; break;
        case TS_INDIC_CONTEXT_M_OTHER:              order = 17; break; /* [MOther] */
        default:
            INDIC_DEBUG_MESSAGE(("ERROR: tagging error in Gurmukhi shaper.\n"));
            TS_ASSERT(0);
            break;
    }
    return order;
}

static TsBool
gurmukhiHasBelowBaseForm(TsIndicControl *indicObj)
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
gurmukhiHasPostBaseForm(TsIndicControl *indicObj)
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

TsResult
TsShaper_shapeGurmukhi(TsIndicControl *indicObj, TsInt32 *arrayGrowth)
{
    TsResult result;

    *arrayGrowth = 0;

    indicObj->getCharClass          = TsShaper_getIndicCharClass;
    indicObj->hasRephForm           = NULL;
    indicObj->hasBelowBaseForm      = gurmukhiHasBelowBaseForm;
    indicObj->hasPostBaseForm       = gurmukhiHasPostBaseForm;
    indicObj->hasVattuForm          = NULL;
    indicObj->hasRakarForm          = NULL;
    indicObj->getPreOTSortOrder     = gurmukhiGetSortOrder;
    indicObj->getPostOTSortOrder    = NULL;

    result = TsShaper_shapeIndicText(indicObj, arrayGrowth);

    return result;
}


#endif /* TS_NO_INDIC */
