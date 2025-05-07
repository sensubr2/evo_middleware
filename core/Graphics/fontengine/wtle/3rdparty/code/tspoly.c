/*****************************************************************************
 *
 *  tspoly.c - Implements the interface for a polygon.
 *
 *  Copyright (C) 2006, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/


#include "tsmem.h"
#include "tspoly.h"


/*
   Special line sorting for polygon intersection calculations
*/
static TsInt32
TsLine_compare(void *pL1, void *pL2)
{
    TsLine *l1, *l2;

    l1 = (TsLine*)pL1;
    l2 = (TsLine*)pL2;

    if (l1->p1.y == l2->p1.y)
    {
        return (l1->p2.y - l2->p2.y);
    }
    else return (l1->p1.y - l2->p1.y);
}

/*
   Theory of operation:
        preparation for intersections of horizontal lines:
            ignore horizontal segments
            put each non-horizontal segment into low-y/high-y orientation
            sort non-horizontal segments into list with increasing low-y values
                -- for equal low-y, sort secondarily by increasing high-y
                (see TsLine_compare(), above)
*/
static TsResult
TsPolygon_sortYsegments(TsPolygon *polygon)
{
    TsPoint *fp;    /* first point */
    TsPoint *pp;    /* previous point */

    TsInt32 count;
    TsInt32 i;

    count = TsDynamicArray_length(&polygon->points);
    if (count == 0)
        return (TS_OK);

    i = 0;

    fp = TsDynamicArray_element(&polygon->points, i);
    if (fp == NULL)
        return (TS_ERR);
    pp = fp;

    for (i++; i <= count; i++)
    {
        TsPoint *cp;    /* current point */

        if (i == count)
        {
            /* if last point seen is not equal to the first point */
            if ((fp->x != pp->x) || (fp->y != pp->y))
            {
                /* ensure "closed" polygon */
                cp = fp;
            }
            else
            {
                /* already "closed" */
                break;
            }
        }
        else
        {
            cp = TsDynamicArray_element(&polygon->points, i);
            if (cp == NULL)
                return (TS_ERR);
        }
        if (pp->y != cp->y)     /* only non-horizontal segments */
        {
            TsLine l;

            if (pp->y < cp->y)
            {
                l.p1 = *pp;
                l.p2 = *cp;
            }
            else /* (pp->y > cp->y) */
            {
                l.p1 = *cp;
                l.p2 = *pp;
            }
            if (-1 == TsDynamicArray_insertDuplicates(&polygon->ySortedSegments, &l))
                return (TS_ERR_REALLOC_FAIL);
        }
        pp = cp;
    }

    return (TS_OK);
}

/* ========================================================================= */


static TsResult
TsPolygon_init(TsPolygon *polygon)
{
    TsResult result;

    result = TsDynamicArray_initex(&polygon->ySortedSegments,
                              polygon->memMgr, sizeof(TsLine),
                              NULL,
                              NULL,
                              TsLine_compare,
                              NULL);

    if (result != TS_OK) return result;

    return (TsDynamicArray_initex(&polygon->points,
                               polygon->memMgr,
                               sizeof(TsPoint),
                               NULL,
                               NULL,
                               NULL,
                               NULL));
}

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsPolygon *
TsPolygon_newex(TsMemMgr *memMgr)
{
    TsPolygon *p;

    TS_SET_MEMSTR(memMgr, "TsPolygon_newex");
    p = TsMemMgr_malloc(memMgr, sizeof(TsPolygon));
    TS_RETURN_NULL_IF_NULL(p);

    p->memMgr = TsMemMgr_copyHandle(memMgr);
    p->refCount = 0;

    if (TsPolygon_init(p) != TS_OK)
    {
        TsMemMgr_free(memMgr, p);  /* Note: Klocwork reports 'Unreachable code' here (since TsPolygon_init
                                      currently always returns TS_OK) */
        return (NULL);
    }

#ifdef TS_USE_EXTERNAL_USERDATA
    p->externalUserData.deleteIt = NULL;
    p->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsPolygon, (void*)p, &p->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsPolygon_delete(p);
        return (NULL);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsPolygon_copyHandle(p));
}

TsPolygon *
TsPolygon_new()
{
    return (TsPolygon_newex(NULL));
}

TsPolygon *
TsPolygon_copyHandle(TsPolygon *polygon)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(polygon);

    polygon->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(polygon);

    return (polygon);
}

void
TsPolygon_releaseHandle(TsPolygon *polygon)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(polygon);

    if (polygon->refCount <= 1)
    {
        TsPolygon_delete(polygon);
    }
    else
    {
        polygon->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(polygon);
    }
}

static void
TsPolygon_done(TsPolygon *polygon)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(polygon);

    TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_done (points)");
    TsDynamicArray_done(&polygon->points);
    TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_done (ySortedSegments)");
    TsDynamicArray_done(&polygon->ySortedSegments);
}

void
TsPolygon_delete(TsPolygon *polygon)
{
    if (polygon != NULL)
    {
        if (polygon->refCount <= 1)
        {
            TsMemMgr *memMgr;
            memMgr = polygon->memMgr;

            TS_STORE_MEMSTR(memMgr);
            TS_DELETE_EXTERNAL_USERDATA(polygon);
            TsPolygon_done(polygon);
            TS_SET_MEMSTR(memMgr, "TsPolygon_delete");
            TsMemMgr_free(memMgr, polygon);
            TsMemMgr_releaseHandle(memMgr);
            TS_RESTORE_MEMSTR(memMgr);
        }
        else
        {
            polygon->refCount--;
            TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(polygon);
        }
    }
}

TsMemMgr *
TsPolygon_getMemMgr(TS_CONST TsPolygon *polygon)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(polygon);

    return polygon->memMgr;
}

TsInt32
TsPolygon_appendPoint(TsPolygon *polygon, TsPoint *point)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(polygon, -1)
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(point, -1)

    TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_appendPoint");
    if (-1 == TsDynamicArray_append(&polygon->points, point)) return -1;

    return TsDynamicArray_length(&polygon->points);
}

TsInt32
TsPolygon_appendLine(TsPolygon *polygon, TsLine *line)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(polygon, -1)
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(line, -1)

    TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_appendLine");
    if (-1 == TsDynamicArray_append(&polygon->points, &line->p1)) return -1;

    if (-1 == TsDynamicArray_append(&polygon->points, &line->p2)) return -1;

    return TsDynamicArray_length(&polygon->points);
}

TsInt32
TsPolygon_appendRect(TsPolygon *polygon, TS_CONST TsRect *rectangle)
{
    TsPoint p;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(polygon, -1)
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(rectangle, -1)

    p.x = rectangle->x1;
    p.y = rectangle->y1;

    TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_appendRect");
    if (-1 == TsDynamicArray_append(&polygon->points, &p)) return -1;

    p.x = rectangle->x2;
    p.y = rectangle->y1;

    if (-1 == TsDynamicArray_append(&polygon->points, &p)) return -1;

    p.x = rectangle->x2;
    p.y = rectangle->y2;

    if (-1 == TsDynamicArray_append(&polygon->points, &p)) return -1;

    p.x = rectangle->x1;
    p.y = rectangle->y2;

    if (-1 == TsDynamicArray_append(&polygon->points, &p)) return -1;

    p.x = rectangle->x1;
    p.y = rectangle->y1;

    if (-1 == TsDynamicArray_append(&polygon->points, &p)) return -1;

    return TsDynamicArray_length(&polygon->points);
}

TsInt32
TsPolygon_close(TsPolygon *polygon)
{
    TsInt32 c;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(polygon, -1)

    c = TsDynamicArray_length(&polygon->points);

    if (c > 0)
    {
        TsPoint *fp, *lp;

        fp = TsDynamicArray_element(&polygon->points, 0);
        if (fp == NULL) return -1;

        lp = TsDynamicArray_last(&polygon->points);
        if (lp == NULL) return -1;

        if ((fp->x != lp->x) || (fp->y != lp->y))
        {
            TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_close");
            if (-1 == TsDynamicArray_append(&polygon->points, fp)) return -1;
        }
    }
    return TsDynamicArray_length(&polygon->points);
}

/* inlined in header file
TsUInt32
TsPolygon_length(TsPolygon *polygon)
{
    return TsDynamicArray_length(&polygon->points);
}
*/

void
TsPolygon_clear(TsPolygon *polygon)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(polygon);

    TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_clear");
    TsDynamicArray_clear(&polygon->points);
    TsDynamicArray_clear(&polygon->ySortedSegments);
}

/*
   Theory of operation:
        intersecting with horizontal line (y = Y):
            NOTE: consider matching low-y to NOT be a match, but consider
                matching high-y TO be a match.  this allows for lack of
                duplication of "hits"

            for each segment where low-y is less than Y
                if high-y is greater than or equal to Y
                    calculate x intersection and store
            sort x intersections
*/
TsFixed
TsPolygon_yIntersects(TsPolygon *polygon, TsFixed y, TsBool loMatch,
                      TsDynamicArray /* <TsFixed> */ *xCoords)
{
    TsInt32 count;
    TsInt32 i;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(polygon, 0x7fffffff)
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(xCoords, 0x7fffffff)

    if (TsDynamicArray_length(&polygon->ySortedSegments) == 0)
    {
        if (TS_OK != TsPolygon_sortYsegments(polygon))
            return 0x7fffffff;
    }
    count = TsDynamicArray_length(&polygon->ySortedSegments);

    for (i = 0; i < count; i++)
    {
        TsLine *l;

        l = TsDynamicArray_element(&polygon->ySortedSegments, i);
        if (l == NULL) return 0x7fffffff;

        if ((l->p1.y < y) || (loMatch && (l->p1.y == y)))
        {
            if ((l->p2.y > y) || (!loMatch && (l->p2.y == y)))
            {
                TsFixed x;

                x = TsLine_yIntersect(l, y);

                TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_yIntersects");
                if (-1 == TsDynamicArray_insertDuplicates(xCoords, &x))
                    return 0x7fffffff;
            }
        }
        else
        {
            return l->p1.y;
        }
    }
    return 0x7fffffff;
}

/*
   Theory of operation:
        intersecting with horizontal line (y = Y):
            NOTE: consider matching low-y to NOT be a match, but consider
                matching high-y TO be a match.  this allows for lack of
                duplication of "hits"

            for each segment where low-y is less than Y
                if high-y is greater than or equal to Y
                    calculate x intersection and store
            sort x intersections
*/
TsInt32
TsPolygon_yIntersectsEx(TsPolygon *polygon, TsInt32 xorigin, TsInt32 yorigin, TsInt32 y, TsBool loMatch,
                      TsDynamicArray /* <TsInt32> */ *xCoords)
{
    TsInt32 count;
    TsInt32 i;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(polygon, 0x7fffffff)
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(xCoords, 0x7fffffff)

    if (TsDynamicArray_length(&polygon->ySortedSegments) == 0)
    {
        if (TS_OK != TsPolygon_sortYsegments(polygon))
            return 0x7fffffff;
    }
    count = TsDynamicArray_length(&polygon->ySortedSegments);

    for (i = 0; i < count; i++)
    {
        TsLine *l;

        l = TsDynamicArray_element(&polygon->ySortedSegments, i);
        if (l == NULL) return 0x7fffffff;

        if (((yorigin + TsFixed_round(l->p1.y)) < y) || (loMatch && ( (yorigin + TsFixed_round(l->p1.y)) == y)))
        {
            if ( ((yorigin + TsFixed_round(l->p2.y)) > y) || (!loMatch && ((yorigin + TsFixed_round(l->p2.y)) == y) ) )
            {
                TsInt32 x;

                x = TsLine_yIntersectEx(l, xorigin, yorigin, y);

                TS_SET_MEMSTR(polygon->memMgr, "TsPolygon_yIntersectsEx");
                if (-1 == TsDynamicArray_insertDuplicates(xCoords, &x))
                    return 0x7fffffff;
            }
        }
        else
        {
            return (yorigin + TsFixed_round(l->p1.y));
        }
    }
    return 0x7fffffff;
}

TsExternalUserData *
TsPolygon_getExternalUserdata(TsPolygon *polygon)
{
    TS_RETURN_EXTERNAL_USERDATA(polygon);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
