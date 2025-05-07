/*****************************************************************************
 *
 *  tslaygeo.h - Declares some geometry-related utilities.
 *
 *  Copyright (C) 2006, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSLAYGEO_H
#define TSLAYGEO_H


#include "tsdynarr.h"
#include "tsshape.h"


TS_BEGIN_HEADER


typedef struct TsMargin_
{
    TsInt32 left;
    TsInt32 right;
} TsMargin;

#if 0
void
TsLayout_getMarginPairs(TsShape *polys, TsUInt32 nPolys,
                        TsMargin page, TsFixed y,
                        TsDynamicArray /* <TsMargin> */ *pairs);

void
TsLayout_getMarginPairsRange(TsShape *polys, TsUInt32 nPolys,
                             TsMargin page, TsFixed lo_y, TsFixed hi_y,
                             TsDynamicArray /* <TsMargin> */ *pairs);
#endif

TsResult
TsLayout_subtractRange(TsDynamicArray *pairs, TS_CONST TsMargin *p);

TS_END_HEADER


#endif /* TSLAYGEO_H */
