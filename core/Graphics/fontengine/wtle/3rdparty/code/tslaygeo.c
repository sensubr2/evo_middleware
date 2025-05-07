/*****************************************************************************
 *
 *  tslaygeo.c - Defines some geometry-related utilities.
 *
 *  Copyright (C) 2006, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tslaygeo.h"


TsResult
TsLayout_subtractRange(TsDynamicArray *pairs, TS_CONST TsMargin *p)
{
    TsLength count;
    TsLength i;

    count = TsDynamicArray_length(pairs);

    i = 0;
    while(i < count)
    {
        TsMargin *q;

        q = TsDynamicArray_element(pairs, i);
        if (q == NULL) return (TS_ERR);

        if (p->right <= q->left)
        {
            i++;
            continue;
        }

        if (p->left >= q->right)
        {
            i++;
            continue;
        }

        if (p->left <= q->left)
        {
            if (p->right >= q->right)
            {
                TsDynamicArray_remove(pairs, i);
                count--;
                i--;
            }
            else
            {
                q->left = p->right;
            }
        }
        else if (p->right >= q->right)
        {
            q->right = p->left;
        }
        else
        {
            TsMargin r;

            r.left = q->left;
            r.right = p->left;

            q->left = p->right;

            if (-1 == TsDynamicArray_insertBefore(pairs, &r, i))
                return (TS_ERR_REALLOC_FAIL);
            count++;
            i++;
        }
        i++;
    }

    return(TS_OK);
}

#if 0
/* NOTE: if these are ever used, they will need to be modified to check the dynamic array calls */
void
TsLayout_getMarginPairs(TsShape *polys, TsUInt32 nPolys,
                        TsMargin page, TsFixed y,
                        TsDynamicArray /* <TsMargin> */ *pairs)
{
    TsMargin p;
    TsDynamicArray intersections;
    TsUInt32 i;

    TS_ASSERT(page.left <= page.right);

    TsDynamicArray_clear(pairs);

    p = page;

    TsDynamicArray_append(pairs, &p);


    TsDynamicArray_initex(&intersections, NULL, sizeof(TsFixed),
                        NULL,
                        NULL,
                        TsFixed_compare,
                        NULL);

    for (i = 0; i < nPolys; i++)
    {
        TsLength count;
        TsLength j;

        TsDynamicArray_clear(&intersections);

        TsShape_yIntersects(polys + i, y, FALSE, &intersections);

        count = TsDynamicArray_length(&intersections);

        TS_ASSERT(!(count & 0x1));

        for (j = 0; j < count; j += 2)
        {
            TsFixed *c;

            c = TsDynamicArray_element(&intersections, j);

            p.left = *c;

            c = TsDynamicArray_element(&intersections, j + 1);

            p.right = *c;

            TsLayout_subtractRange(pairs, &p);
        }
    }
    TsDynamicArray_done(&intersections);
}

void
TsLayout_getMarginPairsRange(TsShape *polys, TsUInt32 nPolys,
                             TsMargin page, TsFixed lo_y, TsFixed hi_y,
                             TsDynamicArray /* <TsMargin> */ *pairs)
{
    TsMargin p;
    TsDynamicArray intersections;
    TsUInt32 i;

    TS_ASSERT(page.left <= page.right);

    TsDynamicArray_clear(pairs);

    p = page;

    TsDynamicArray_append(pairs, &p);


    TsDynamicArray_initex(&intersections, NULL, sizeof(TsFixed),
                        NULL,
                        NULL,
                        TsFixed_compare,
                        NULL);

    for (i = 0; i < nPolys; i++)
    {
        TsFixed new_y, y;
        TsBool loMatch;

        new_y = lo_y;
        loMatch = TRUE;

        do
        {
            TsLength count;
            TsLength j;

            TsDynamicArray_clear(&intersections);

            if (new_y >= hi_y)
            {
                y = hi_y;
                loMatch = FALSE;
            }
            else
            {
                y = new_y;
            }
            new_y = TsShape_yIntersects(polys + i, y, loMatch, &intersections);

            count = TsDynamicArray_length(&intersections);

            TS_ASSERT(!(count & 0x1));

            for (j = 0; j < count; j += 2)
            {
                TsFixed *c;

                c = TsDynamicArray_element(&intersections, j);

                p.left = *c;

                c = TsDynamicArray_element(&intersections, j + 1);

                p.right = *c;

                TsLayout_subtractRange(pairs, &p);
            }
        } while (y < hi_y);
    }
    TsDynamicArray_done(&intersections);
}
#endif
