 /*****************************************************************************
 *
 *  pvtextcn.h - Defines private interface to the TsTextContainer class.
 *
 *  Copyright (C) 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential
 *
 ****************************************************************************/

#ifndef PVTEXTCN_H
#define PVTEXTCN_H

#include "tstextcn.h"
#include "tsmem.h"
#ifdef TS_USE_EXTERNAL_USERDATA
#include "tseudata.h"
#endif

TS_BEGIN_HEADER



typedef struct TsAnchoredShapeInfo_
{
    TsBool isRectangle;

    TsInt32 id;

    TsInt32 x;
    TsInt32 y;

    TsShape *shape;
} TsAnchoredShapeInfo;

struct TsTextContainer_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsDynamicArray /* <TsAnchoredShapeInfo> */ anchoredShapes;
    TsDynamicArray /* <TsObserverInfo> */ observers;

    TsInt32 sizeX;
    TsInt32 sizeY;
    TsInt32 maxLines;
    TsRefCount refCount;
    TsRefCount observerCount;
    TsMemMgr *memMgr;
    
    TsDynamicArray intersections;         /* used in findAvailableXRangesAtGivenYRange() in tstextcn.c */
    TsDynamicArray allowedRangesForShape; /* used in findAvailableXRangesAtGivenYRange() in tstextcn.c */
};

#ifdef TS_ENABLE_LAYOUT_MARKS
/* Private functions */
TsInt32
TsTextContainer_getShapePointCount(TS_CONST TsTextContainer *container, TsIndex shapeIndex);

TsResult
TsTextContainer_getShapePoint(TS_CONST TsTextContainer *container, TsIndex shapeIndex,
                              TsIndex pointIndex, TsPoint *point);

#endif /*#ifdef TS_ENABLE_LAYOUT_MARKS*/

TS_END_HEADER


#endif /* PVTEXTCN_H */
