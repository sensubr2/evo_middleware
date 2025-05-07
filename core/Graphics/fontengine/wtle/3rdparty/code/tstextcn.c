 /*****************************************************************************
 *
 *  tstextcn.c - implementation of interface of the TsTextContainer object.
 *
 *  Copyright (C) 2006, 2007, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tstypes.h"
#include "tstextcn.h"
#include "tsevent.h"
#include "tslaygeo.h"
#include "pvlayout.h"
#include "pvtextcn.h"

static TsResult
TsAnchoredShapeInfoCopy(void *dest, void *src)
{
    TsAnchoredShapeInfo *siin, *siout;
    TsMemMgr *memMgr;

    siout = (TsAnchoredShapeInfo *)dest;
    siin = (TsAnchoredShapeInfo *) src;

    siout->isRectangle = siin->isRectangle;
    siout->id = siin->id;
    siout->x = siin->x;
    siout->y = siin->y;

    memMgr = TsShape_getMemMgr(siin->shape);

    siout->shape = TsPolygon_newex(memMgr);
    if (siout->shape == NULL)
    {
        return (TS_ERR);
    }

    TsDynamicArray_copy(&siout->shape->points, &siin->shape->points);

    return (TS_OK);
}


static void
TsAnchoredShapeInfoDone(void *v)
{
    TsAnchoredShapeInfo* si;

    si = (TsAnchoredShapeInfo *) v;

    TsPolygon_delete(si->shape);
}

static TsBool
TsPolygon_isRectangle(TS_CONST TsPolygon *shape)
{
    TsBool ret;
    TsLength len;
    TsPoint *p0, *p1, *p2, *p3;

    len = TsDynamicArray_length(&shape->points);

    if ((len > 5) || (len < 3))
        return (FALSE);

    ret = FALSE;

    p0 = (TsPoint *)TsDynamicArray_element(&shape->points, 0);
    p1 = (TsPoint *)TsDynamicArray_element(&shape->points, 1);
    p2 = (TsPoint *)TsDynamicArray_element(&shape->points, 2);
    p3 = (TsPoint *)TsDynamicArray_element(&shape->points, 3);

    if ((p0 != NULL) && (p1 != NULL) && (p2 != NULL) && (p3 != NULL))
    {
        if (((p0->y == p1->y) && (p2->y == p3->y) && (p0->x == p3->x) && (p1->x == p2->x)) ||
            ((p0->x == p1->x) && (p3->x == p2->x) && (p0->y == p3->y) && (p1->y == p2->y)))
        {
            ret = TRUE;
        }

        if (len == 5)
        {
            /* make sure last point == first point */
            p1 = (TsPoint *)TsDynamicArray_element(&shape->points, 4);
            if ((p1 == NULL) || !((p0->x == p1->x) && (p0->y == p1->y)))
                ret = FALSE;
        }
    }

    return ret;
}

static TsBool
checkForOverlap(TS_CONST TsAnchoredShapeInfo *si, TsInt32 *leftSide, TsInt32 *rightSize,
                TsInt32 top, TsInt32 *bottom, TsBool adjustHeight)
{
    TsBool retVal;
    TsBool impactsOnLeft;
    TsBool firstHitFound;
    TsInt32 i, startY, endY, left, right;
    TsInt32 lowestIntersect, highestIntersect;
    TsDynamicArray intersections;

    retVal = FALSE;

    startY = top;
    endY = *bottom;
    left = *leftSide;
    right = *rightSize;

    lowestIntersect = TS_INT32_MAX;
    highestIntersect = TS_INT32_MIN;
    impactsOnLeft = FALSE;
    firstHitFound = FALSE;

    if (TS_OK != TsDynamicArray_initex(&intersections, si->shape->memMgr, sizeof(TsInt32),
                                       NULL, NULL, TsInt32_compare, NULL))
    {
        /* Klocwork reports 'unreachable code' here since TsDynamicArray_initex always returns TS_OK. */
        TS_PRINTF_DEBUG(("TsDynamicArray_initex failed in checkForOverlap.\n"));
        return FALSE;
    }

    for (i = startY; i < endY; i++)
    {
        TsDynamicArray_clear(&intersections);

        TsShape_yIntersectsEx(si->shape, si->x, si->y, i, TRUE, &intersections);

        if (TsDynamicArray_length(&intersections) == 0)
            continue; /* no intersection */
        else if ((TsDynamicArray_length(&intersections) == 1) ||
                 (TsDynamicArray_length(&intersections) > 2))
            /* Not sure how to handle this yet. Currently thise code handles only convex polygons. */
            break;
        else
        {
            TsInt32 *leftIntersect, *rightIntersect;

            leftIntersect  = TsDynamicArray_element(&intersections, 0);
            rightIntersect = TsDynamicArray_element(&intersections, 1);
            if ((leftIntersect == NULL) || (rightIntersect == NULL))
            {
                TS_PRINTF_DEBUG(("TsDynamicArray_element failed in checkForOverlap.\n"));
                break;
            }

            if (!firstHitFound)
            {
                if (adjustHeight)
                {
                    if (i != startY)
                    {
                        retVal = TRUE;
                        *bottom = i;
                        break;
                    }
                }
                else
                {
                    if (right == *leftIntersect)
                    {
                        impactsOnLeft = TRUE;
                        firstHitFound = TRUE;
                    }
                    else if (left == *rightIntersect)
                    {
                        firstHitFound = TRUE;
                        impactsOnLeft = FALSE;
                    }
                }
            }
            else
            {
                if (impactsOnLeft)
                {
                    if (right > *leftIntersect)
                    {
                        retVal = TRUE;
                        if (*leftIntersect < lowestIntersect)
                            lowestIntersect = *leftIntersect;
                        if (adjustHeight)
                        {
                            *bottom = i;
                            break;
                        }
                    }
                }
                else
                {
                    if (left < *rightIntersect)
                    {
                        retVal = TRUE;
                        if (*rightIntersect > highestIntersect)
                            highestIntersect = *rightIntersect;
                        if (adjustHeight)
                        {
                            *bottom = i;
                            break;
                        }
                    }
                }
            }
        }
    }

    TsDynamicArray_done(&intersections);

    if ((retVal) && !adjustHeight)
    {
        if (lowestIntersect != TS_INT32_MAX)
            *rightSize = lowestIntersect;
        if (highestIntersect != TS_INT32_MIN)
            *leftSide = highestIntersect;
    }

    return retVal;
}


static TsResult
findAvailableXRangesAtGivenYRange(TsTextContainer *container,
                                TsInt32 lowY, TsInt32 highY, TsDynamicArray *pairs)
{
    TsResult result;
    TsInt32 numShapes;
    TsIndex i, j;
    TsMargin *pageSize;
    TsAnchoredShapeInfo* si;
    TsMargin rangeToRemove;

    numShapes = TsDynamicArray_length(&container->anchoredShapes);

    pageSize = (TsMargin *)TsDynamicArray_element(pairs, 0);
    if (pageSize == NULL)
        return TS_ERR;

    result = TsDynamicArray_initex(&container->intersections, container->memMgr, sizeof(TsInt32),
                                    NULL, NULL, TsInt32_compare, NULL);
    TS_CHECK_RESULT(result);


    result = TsDynamicArray_initex(&container->allowedRangesForShape, container->memMgr, sizeof(TsMargin),
                          NULL, NULL, NULL, NULL);
    if TS_IS_ERROR(result)
    {
        /* Klocwork reports 'unreachable code' here since TsDynamicArray_initex always returns TS_OK. */
        TsDynamicArray_done(&container->intersections);
        return result;
    }

    /*
     * loop over the anchored shapes and determine the x-ranges over which
     * the (Y) span of the proposed rect will intersect any shape
     */
    for (i = 0; ((i < numShapes) && (result == TS_OK)); i++)
    {
        TsInt32 new_y, y;
        TsBool loMatch;

        new_y = lowY;

        loMatch = TRUE;

        /* get the current shape */
        si = TsDynamicArray_element(&container->anchoredShapes, i);
        if (si == NULL)
        {
            result = TS_ERR;
            break;
        }

        /*
         * scan the Y-range, and determine the X-ranges over which text can be placed.
         * 'pairs' is filled with the X-ranges that are usable.
         */
        do
        {
            TsDynamicArray_clear(&container->intersections);
            TsDynamicArray_clear(&container->allowedRangesForShape);

            if (-1 == TsDynamicArray_append(&container->allowedRangesForShape, pageSize))
            {
                result = TS_ERR;
                break;
            }

            if (new_y >= highY)
            {
                y = highY;
                loMatch = FALSE;
            }
            else
            {
                y = new_y;
            }

            new_y = TsShape_yIntersectsEx(si->shape, si->x, si->y, y, loMatch, &container->intersections);

            for (j = 0; j < TsDynamicArray_length(&container->intersections); j += 2)
            {
                TsInt32 *c;

                c = TsDynamicArray_element(&container->intersections, j);
                if (c == NULL)
                {
                    result = TS_ERR;
                    break;
                }

                rangeToRemove.left = *c;

                c = TsDynamicArray_element(&container->intersections, j + 1);
                if (c == NULL)
                {
                    result = TS_ERR;
                    break;
                }

                rangeToRemove.right = *c;

                result = TsLayout_subtractRange(&container->allowedRangesForShape, &rangeToRemove);
                if (result != TS_OK)
                    break;

                result = TsLayout_subtractRange(pairs, &rangeToRemove);
                if (result != TS_OK)
                    break;
            }
        } while ((y < highY) && (result == TS_OK));

        /* if shape is not a rectangle, check to see if the shape occupies the area
           that is bounded by (highestXfound,lowY) , (next highest X left in pairs,highY) */
        if (!si->isRectangle)
        {
            if (highY - lowY > 1)
            {
                for (j = 0; j < TsDynamicArray_length(&container->allowedRangesForShape); j++)
                {
                    TsMargin *m, m2;

                    m = (TsMargin *)TsDynamicArray_element(&container->allowedRangesForShape, j);
                    if (m == NULL)
                        break;

                    m2.left = m->left;
                    m2.right = m->right;

                    if (checkForOverlap(si, &m2.left, &m2.right, lowY, &highY, FALSE))
                    {
                        if (m2.left != m->left)
                        {
                            rangeToRemove.left = m->left;
                            rangeToRemove.right = m2.left;

                            TsLayout_subtractRange(pairs, &rangeToRemove);
                        }
                        if (m2.right != m->right)
                        {
                            rangeToRemove.left = m2.right;
                            rangeToRemove.right = m->right;

                            TsLayout_subtractRange(pairs, &rangeToRemove);
                        }
                    }
                }
            }
        }
    }

    TsDynamicArray_done(&container->allowedRangesForShape);
    TsDynamicArray_done(&container->intersections);

    return (result);
}


/*
 * Given an X range, and a starting Y value,
 * find the next lowest Y value that any of the shapes has within the X range,
 * this will be the bottom of the actual rect. If there are no shapes 'blocking'
 * this X-range, then the bottom of the actual rect will be the bottom of the container.
 */
static TsResult
findLowestYinXRange(TS_CONST TsTextContainer *container, TsInt32 startX, TsInt32 endX,
                                    TsInt32 startY, TsInt32 *endY)
{
    TsInt32 proposedY2, shapeMin;
    TsIndex i, j;
    TsAnchoredShapeInfo* si;

    /* initialize answer to the bottom of the container */
    proposedY2 = container->sizeY;

    for (i = 0; i < TsDynamicArray_length(&container->anchoredShapes); i++)
    {
        TsLine line;

        shapeMin = proposedY2;

        si = TsDynamicArray_element(&container->anchoredShapes, i);
        if (si == NULL)
        {
            return (TS_ERR);
        }

        for (j = 0; j < TsDynamicArray_length(&si->shape->points); j++)
        {
            TsPoint *point1_1616, *point2_1616; /* 16.16 value */
            TsPoint point1, point2;  /* 32 bit value */
            TsInt32 lineMin, temp1;

            point1_1616 = (TsPoint *)TsDynamicArray_element(&si->shape->points, j);
            if (j == TsDynamicArray_length(&si->shape->points)-1)
                point2_1616 = (TsPoint *)TsDynamicArray_element(&si->shape->points, 0);
            else
                point2_1616 = (TsPoint *)TsDynamicArray_element(&si->shape->points, j+1);

            if ((point1_1616 == NULL) || (point2_1616 == NULL))
            {
                return (TS_ERR);
            }

            line.p1 = *point1_1616;
            line.p2 = *point2_1616;

            point1.x = TsFixed_round(point1_1616->x) + si->x;
            point1.y = TsFixed_round(point1_1616->y) + si->y;
            point2.x = TsFixed_round(point2_1616->x) + si->x;
            point2.y = TsFixed_round(point2_1616->y) + si->y;

            /* consider the line point1, point2 */

            if ((point1.y <= startY) && (point2.y <= startY))
            {
                continue;
            }
            else if (((point1.x <= startX) && (point2.x <= startX)) || ((point1.x >= endX) && (point2.x >= endX)))
            {
                /* line is not within the X-range so we don't consider it */
                continue;
            }
            else if ((point1.x > startX) && (point1.x < endX) && (point2.x > startX) && (point2.x < endX))
            {
                /* the line is entirely within the X range, so use the minimum Y */
                lineMin = MIN(point1.y, point2.y);
            }
            else if ((point1.x < startX) && ((point2.x > startX) && (point2.x < endX)))
            {
                /* the line ends within the X range, and spans the start X,
                   use the minumum of point2.y and the y instersect with startX */

                temp1 = TsLine_xIntersectEx(&line, si->x, si->y, startX);

                lineMin = MIN(point2.y, temp1);
            }
            else if ((point2.x < startX) && (point1.x > startX) && (point1.x < endX) )
            {
                /* the line ends within the X range, and spans the start X,
                   use the minumum of point1.y and the y instersect with startX */
                temp1 = TsLine_xIntersectEx(&line, si->x, si->y, startX);
                lineMin = MIN(point1.y, temp1);
            }
            else if ((point1.x > startX) && (point1.x < endX) && (point2.x > endX))
            {
                /* the line ends within the X range, and spans the end X,
                   use the minumum of point1.y and the y instersect with endX */

                temp1 = TsLine_xIntersectEx(&line, si->x, si->y, endX);
                lineMin = MIN(point2.y, temp1);
            }
            else if ((point2.x > startX) && (point2.x < endX) && (point1.x > startX) )
            {
                /* the line ends within the X range, and spans the end X,
                   use the minumum of point1.y and the y instersect with endX */
                temp1 = TsLine_xIntersectEx(&line, si->x, si->y, endX);
                lineMin = MIN(point1.y, temp1);
            }
            else
            {
                TsInt32 temp2;
                /* the line spans the X range, use the minimum of the Y intersects */

                temp1 = TsLine_xIntersectEx(&line, si->x, si->y, startX);
                temp2 = TsLine_xIntersectEx(&line, si->x, si->y, endX);
                lineMin = MIN(temp1, temp2);
            }

            if (si->isRectangle)
            {
                if (lineMin < shapeMin)
                    shapeMin = lineMin;
            }
            else
            {
                checkForOverlap(si, &startX, &endX, startY, &proposedY2, TRUE);
            }
        }

        if ((shapeMin < proposedY2) && (shapeMin > startY))
            proposedY2 = shapeMin;
    }

    *endY = proposedY2;

    return (TS_OK);
}


static void
TsTextContainer_sendMessage(TS_CONST TsTextContainer *container, TsEvent event)
{
    if ((container != NULL) && (container->observerCount > 0))
    {
        TsLength len = TsDynamicArray_length(&container->observers);
        TsIndex i;

        for (i = 0; i < len; i++)
        {
            TsObserverInfo *oi;
            oi = TsDynamicArray_element(&container->observers, i);

            if ((oi != NULL) && oi->callback != NULL)
            {
                oi->callback(oi->observer, container, event, NULL);
            }
        }
    }
}


#ifdef TS_ENABLE_LAYOUT_MARKS

/* private functions */
TsInt32
TsTextContainer_getShapePointCount(TS_CONST TsTextContainer *container, TsIndex shapeIndex)
{
    TsAnchoredShapeInfo* si;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(container, -1)

    si = TsDynamicArray_element(&container->anchoredShapes, shapeIndex);
    if (si == NULL)
        return -1;

    return TsDynamicArray_length(&si->shape->points);
}


TsResult
TsTextContainer_getShapePoint(TS_CONST TsTextContainer *container, TsIndex shapeIndex,
                              TsIndex pointIndex, TsPoint *point)
{
    TsAnchoredShapeInfo* si;
    TsPoint* pt1616;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(point)

    si = TsDynamicArray_element(&container->anchoredShapes, shapeIndex);
    if (si == NULL)
        return (TS_ERR);

    pt1616 = TsDynamicArray_element(&si->shape->points, pointIndex);
    if (pt1616 == NULL)
        return (TS_ERR);

    point->x = TsFixed_round(pt1616->x) + si->x;
    point->y = TsFixed_round(pt1616->y) + si->y;

    return (TS_OK);
}

#endif /*#ifdef TS_ENABLE_LAYOUT_MARKS*/


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsTextContainer *
TsTextContainer_newex(TsMemMgr *memMgr)
{
    TsTextContainer *container;
    TsResult result;

    TS_SET_MEMSTR(memMgr, "TsTextContainer_newex");
    container = TsMemMgr_malloc(memMgr, sizeof(TsTextContainer));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(container);

    container->refCount = 0;
    container->observerCount = 0;
    container->memMgr = TsMemMgr_copyHandle(memMgr);
    container->sizeX = 0;
    container->sizeY = 0;

    container->maxLines = TS_INT32_MAX;

    result = TsDynamicArray_initex(&container->anchoredShapes, memMgr,
                                   sizeof(TsAnchoredShapeInfo),
                                   NULL, TsAnchoredShapeInfoCopy, NULL,
                                   TsAnchoredShapeInfoDone);

    if (result == TS_OK)
    {
        result = TsDynamicArray_setGrowthElemCount(&container->anchoredShapes, 10);
    }

    if (result == TS_OK)
    {
        result = TsDynamicArray_initex(&container->observers, memMgr, sizeof(TsObserverInfo),
                                       NULL, NULL, NULL, NULL);
    }
    if (result == TS_OK)
    {
        result = TsDynamicArray_setGrowthElemCount(&container->observers, 10);
    }

    if (TS_OK != result)
    {
        TsTextContainer_delete(container); /* Klocwork reports 'unreachable code' here since TsDynamicArray_setGrowthElemCount always returns TS_OK. */
        return (NULL);
    }

#ifdef TS_USE_EXTERNAL_USERDATA
    container->externalUserData.deleteIt = NULL;
    container->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsTextContainer, (void*)container,
                                &container->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsTextContainer_delete(container);
        return (NULL);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsTextContainer_copyHandle(container));
}


TsTextContainer *
TsTextContainer_new(void)
{
    return (TsTextContainer_newex(NULL));
}


void
TsTextContainer_delete(TsTextContainer *container)
{
    if (container != NULL)
    {
        if (container->refCount <= 1)
        {
            TsMemMgr *memMgr;

            memMgr = container->memMgr;

            TS_DELETE_EXTERNAL_USERDATA(container);
            TS_STORE_MEMSTR(memMgr);
            TS_SET_MEMSTR(memMgr, "TsTextContainer_delete (anchoredShapes array)");
            TsDynamicArray_done(&container->anchoredShapes);

            TS_SET_MEMSTR(memMgr, "TsTextContainer_delete (observers array)");
            TsDynamicArray_done(&container->observers);

            TS_SET_MEMSTR(memMgr, "TsTextContainer_delete");
            TsMemMgr_free(memMgr, container);
            TS_RESTORE_MEMSTR(memMgr);
            TsMemMgr_releaseHandle(memMgr);
        }
        else
        {
            container->refCount--;
            TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(container);
        }
    }
}


TsTextContainer *
TsTextContainer_copyHandle(TsTextContainer *container)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(container);

    container->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(container);

    return (container);
}


void
TsTextContainer_releaseHandle(TsTextContainer *container)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(container);

    if (container->refCount <= 1)
    {
        TsTextContainer_delete(container);
    }
    else
    {
        container->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(container);
    }
}


TsResult
TsTextContainer_registerObserver(TsTextContainer *container, void *observer, TsEventCallback callback)
{
    TsObserverInfo oi;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callback);

    oi.observer = observer;
    oi.callback = callback;

    container->observerCount++;

    TS_SET_MEMSTR(container->memMgr, "TsTextContainer_registerObserver (growing observers array)");
    if (-1 == TsDynamicArray_append(&container->observers, &oi))
    {
        return (TS_ERR);
    }

    return (TS_OK);
}


TsResult
TsTextContainer_unregisterObserver(TsTextContainer *container, TS_CONST void *observer)
{
    TsLength len;
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);

    len = TsDynamicArray_length(&container->observers);

    for (i = 0; i < len; i++)
    {
        TsObserverInfo *oi;

        oi = TsDynamicArray_element(&container->observers, i);

        if ((oi != NULL) && (oi->observer == observer))
        {
            container->observerCount--;

            TsDynamicArray_remove(&container->observers, i);

            return (TS_OK);
        }
    }

    /* Did not find matching observer */
    return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
}


TsResult
TsTextContainer_setSize(TsTextContainer *container, TsInt32 x, TsInt32 y)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);

    if ((x < 0) || (y < 0))
    {
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
    }

    /* confirm that size has actually changed before we send a message */
    if((container->sizeX != x) || (container->sizeY != y))
    {
        container->sizeX = x;
        container->sizeY = y;
    
        TsTextContainer_sendMessage(container, TS_EVENT_TEXT_CONTAINER_SIZE);
    }
    return (TS_OK);
}


TsResult
TsTextContainer_getSize(TS_CONST TsTextContainer *container, TsInt32 *x, TsInt32 *y)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(x);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(y);

    *x = container->sizeX;
    *y = container->sizeY;

    return (TS_OK);
}


TsResult
TsTextContainer_setMaxLines(TsTextContainer *container, TsInt32 maxLines)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);

    if (maxLines < 1)
    {
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
    }

    container->maxLines = maxLines;

    TsTextContainer_sendMessage(container, TS_EVENT_TEXT_CONTAINER_MAX_LINES);

    return (TS_OK);
}


TsInt32
TsTextContainer_getMaxLines(TS_CONST TsTextContainer *container)
{
    TS_ASSERT(container);
    if (container == NULL)
        return(0);

    return container->maxLines;
}


TsResult
TsTextContainer_addAnchoredShape(TsTextContainer *container, TsShape *shape,
                                 TsInt32 x, TsInt32 y, TsInt32 shapeID)
{
    TsAnchoredShapeInfo newShape;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shape);

    newShape.id = shapeID;
    newShape.x = x;
    newShape.y = y;
    newShape.shape = shape;
    newShape.isRectangle = TsPolygon_isRectangle(shape);

    if (TsDynamicArray_append(&container->anchoredShapes, &newShape) < 0)
    {
        return (TS_ERR);
    }

    /* Send message that something related to anchored objects changed */
    TsTextContainer_sendMessage(container, TS_EVENT_TEXT_CONTAINER_ANCHORED_OBJECT);

    return (TS_OK);
}


TsResult
TsTextContainer_removeAnchoredShape(TsTextContainer *container, TsInt32 shapeID)
{
    TsIndex i;
    TsResult result = TS_ERR_INVALID_SHAPE_ID;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);

    i = 0;
    while(i < TsDynamicArray_length(&container->anchoredShapes))
    {
        TsAnchoredShapeInfo* p;
        p = TsDynamicArray_element(&container->anchoredShapes, i);
        if (p == NULL)
        {
            result = TS_ERR;
            break;
        }
        if (p->id == shapeID)
        {
            TsDynamicArray_remove(&container->anchoredShapes, i);
            --i;
            result = TS_OK;
        }
        i++;
    }

    /* Send message that something related to anchored objects changed */
    if (result == TS_OK)
    {
        TsTextContainer_sendMessage(container, TS_EVENT_TEXT_CONTAINER_ANCHORED_OBJECT);
    }

    return result;
}


TsInt32
TsTextContainer_getAnchoredShapeCount(TS_CONST TsTextContainer *container)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(container, -1)

    return TsDynamicArray_length(&container->anchoredShapes);
}


TsResult
TsTextContainer_getRect(TsTextContainer *container, TS_CONST TsTextFlow *textFlow,
              TS_CONST TsRect *proposedRect, TsRect *actualRect, TsInt32 *remainingSegments)
{
    TsResult result;
    TsInt32 numShapes, numPairs, proposedHeight;
    TsDynamicArray pairs;
    TsMargin page, *m;
    TsIndex indexOfXRangeForActualRect;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(textFlow);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(proposedRect);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(actualRect);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(remainingSegments);

    if ((proposedRect->x1 > proposedRect->x2) || (proposedRect->y1 > proposedRect->y2))
    {
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
    }

    /* initialize results */
    actualRect->x1 = 0;
    actualRect->x2 = 0;
    actualRect->y1 = 0;
    actualRect->y2 = 0;

    *remainingSegments = 0;

    if ((textFlow->glyphsFlow != TsGlyphsFlowLeftToRight) &&
        (textFlow->glyphsFlow != TsGlyphsFlowRightToLeft))
    {
        /* not supported yet */
        return (TS_ERR_UNSUPPORTED_GLYPHS_FLOW);
    }

    if (textFlow->linesFlow != TsLinesFlowTopToBottom)
    {
        /* not supported yet */
        return (TS_ERR_UNSUPPORTED_LINE_FLOW);
    }

    if (proposedRect->y2 > container->sizeY)
    {
        /* can't fit */
        return (TS_OK);
    }

    numShapes = TsDynamicArray_length(&container->anchoredShapes);

    /*
     * If there are no anchored objects then the actual rect is limited by the
     * container size
     */
    if (0 == numShapes)
    {
        if ((proposedRect->x1 > container->sizeX) || (proposedRect->x2 < 0) ||
            (proposedRect->y1 > container->sizeY) || (proposedRect->y2 < 0))
        {
            return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
        }

        actualRect->x1 = MAX(0, proposedRect->x1);
        actualRect->x2 = MIN(proposedRect->x2, container->sizeX);
        actualRect->y1 = MAX(0, proposedRect->y1);
        actualRect->y2 = container->sizeY;

        return (TS_OK);
    }

    result = TsDynamicArray_initex(&pairs, container->memMgr, sizeof(TsMargin),
                          NULL, NULL, NULL, NULL);
    TS_CHECK_RESULT(result)

    /* set up the x-range to be considered */
    page.left = MAX(0, proposedRect->x1);
    page.right = MIN(proposedRect->x2, container->sizeX);

    if (-1 == TsDynamicArray_append(&pairs, &page))
    {
        TsDynamicArray_done(&pairs);
        return (TS_ERR_REALLOC_FAIL);
    }

    result = findAvailableXRangesAtGivenYRange(container, proposedRect->y1, proposedRect->y2, &pairs);
    if (result != TS_OK)
    {
        TsDynamicArray_done(&pairs);
        return result;
    }

    numPairs = TsDynamicArray_length(&pairs);

    if (0 == numPairs)
    {
        TsInt32 lo_y, hi_y;

        /* there are no available segments in the container at the Y range of the proposed rect.
         * Retry with a rect the height of the proposed rect, shifting it down one pixel each try,
         * until there are available segment(s) or we reach the bottom
         */
        lo_y = proposedRect->y1;
        hi_y = proposedRect->y2;

        while ((numPairs == 0) && (hi_y <= container->sizeY))
        {
            if (-1 == TsDynamicArray_append(&pairs, &page))
            {
                TsDynamicArray_done(&pairs);
                return (TS_ERR_REALLOC_FAIL);
            }

            lo_y++;
            hi_y++;

            result = findAvailableXRangesAtGivenYRange(container, lo_y, hi_y, &pairs);
            if (result != TS_OK)
            {
                TsDynamicArray_done(&pairs);
                return result;
            }

            numPairs = TsDynamicArray_length(&pairs);
        }

        if (numPairs > 0)
        {
            actualRect->y1 = lo_y;
        }
        else
        {
            /* can't fit */
            actualRect->x1 = 0;
            actualRect->y1 = 0;
            actualRect->x2 = 0;
            actualRect->y2 = 0;
            TsDynamicArray_done(&pairs);
            return (TS_OK);
        }
    }
    else
    {
        actualRect->y1 = proposedRect->y1;
    }

    indexOfXRangeForActualRect = (TsGlyphsFlowRightToLeft == textFlow->glyphsFlow) ? numPairs-1 : 0;
    m = (TsMargin *)TsDynamicArray_element(&pairs, indexOfXRangeForActualRect);
    if (m == NULL)
    {
        TsDynamicArray_done(&pairs);
        return (TS_ERR);
    }

    actualRect->x1 = m->left;
    actualRect->x2 = m->right;

    proposedHeight = proposedRect->y2 - proposedRect->y1;
    result = findLowestYinXRange(container, actualRect->x1, actualRect->x2, actualRect->y1 + proposedHeight -1 , &actualRect->y2);

    *remainingSegments = numPairs-1;

    TsDynamicArray_done(&pairs);

    /***
    TS_PRINTF_DEBUG(("propsd rect: %d, %d, %d, %d \n",proposedRect->x1, proposedRect->y1, proposedRect->x2, proposedRect->y2));
    TS_PRINTF_DEBUG(("actual rect: %d, %d, %d, %d \n\n",actualRect->x1, actualRect->y1, actualRect->x2, actualRect->y2));
    ***/

    if ((actualRect->y1 > actualRect->y2) ||
        ((actualRect->y2 == container->sizeY) && (proposedRect->y2-proposedRect->y1 > actualRect->y2 - actualRect->y1)))
    {
        /* problem */
        actualRect->x1 = 0;
        actualRect->y1 = 0;
        actualRect->x2 = 0;
        actualRect->y2 = 0;

        return (TS_ERR);
    }

    return result;
}


TsExternalUserData *
TsTextContainer_getExternalUserdata(TsTextContainer *container)
{
    TS_RETURN_EXTERNAL_USERDATA(container);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
