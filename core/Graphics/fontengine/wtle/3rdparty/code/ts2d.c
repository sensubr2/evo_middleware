/*****************************************************************************
 *
 *  ts2d.c - Implements some simple 2D graphics types and methods.
 *
 *  Copyright (C) 2003-2006, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/


#include "ts2d.h"
#include "tsproj.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues */

/*****************************************************************************
 *  Implement compare function
 */

TsInt32
TsFixed_compare(void *pC1, void *pC2)
{
    TsFixed *c1, *c2;

    TS_ASSERT((pC1 != NULL) && (pC2 != NULL));
    if (pC1 == NULL || pC2 == NULL) return 0;

    c1 = (TsFixed *)pC1;
    c2 = (TsFixed *)pC2;

    return (TsInt32)(*c1 - *c2);
}

TsInt32
TsInt32_compare(void *pC1, void *pC2)
{
    TsInt32 *c1, *c2;

    TS_ASSERT((pC1 != NULL) && (pC2 != NULL));
    if (pC1 == NULL || pC2 == NULL) return 0;

    c1 = (TsInt32 *)pC1;
    c2 = (TsInt32 *)pC2;

    return (TsInt32)(*c1 - *c2);
}

/*****************************************************************************
 *  Implement TsPoint functions
 */

void
TsPoint_getCoords(TS_CONST TsPoint *point, TsInt32 *x, TsInt32 *y)
{
    TS_ASSERT((point != NULL) && (x != NULL) && (y != NULL));
    if ((point == NULL) || (x == NULL) || (y == NULL)) return;

    *x = point->x;
    *y = point->y;
}

TsPoint
TsPoint_setCoords(TsPoint *point, TsInt32 x, TsInt32 y)
{
    TsPoint p;

    p.x = 0;
    p.y = 0;

    TS_ASSERT(point != NULL);
    if (point == NULL) return p;

    point->x = x;
    point->y = y;

    return (*point);
}


/*****************************************************************************
 *  Implement TsLine functions
 */

TsFixed
TsLine_yIntersect(TS_CONST TsLine *l, TsFixed y)
{
    TsFixed rise, run;

    TS_ASSERT(l != NULL);
    if (l == NULL) return 0;

    /*
        m * (x - x1) =   y - y1
             x - x1  =  (y - y1) / m
             x - x1  =  (y - y1) * run / rise
                   x = ((y - y1) * run / rise) + x1
    */

    rise = l->p1.y - l->p2.y;

    run = l->p1.x - l->p2.x;

    if (rise == 0)
    {
        return (TsFixed_mul(y - l->p1.y, run) < 0) ? -0x7fffffff : 0x7fffffff;
    }
    else
    {
        return (TsFixed_mulDiv(y - l->p1.y, run, rise) + l->p1.x);
    }
}

TsInt32
TsLine_yIntersectEx(TS_CONST TsLine *l, TsInt32 xorigin, TsInt32 yorigin, TsInt32 y)
{
    TsFixed rise, run;

    TS_ASSERT(l != NULL);
    if (l == NULL) return 0;

    /*
        m * (x - x1) =   y - y1
             x - x1  =  (y - y1) / m
             x - x1  =  (y - y1) * run / rise
                   x = ((y - y1) * run / rise) + x1
    */

    /* the points in l are 16.16 */
    rise = l->p1.y - l->p2.y;
    run = l->p1.x - l->p2.x;

    if (rise == 0)
    {
        return  ((y - yorigin) * run < 0) ? -0x7fffffff : 0x7fffffff;
    }
    else
    {
        TsFixed slope;
        TsInt32 dy;
        TsFixed dx;

        slope = TsFixed_div(run, rise);
        dy = y - (yorigin + TsFixed_round(l->p1.y));

        if (ABS(dy) > (1 << 15))
        {
            TS_ASSERT(0);
            dy = (1 << 15) - 1;
        }

        dx = TsFixed_mul(TsFixed_init(dy), slope);

        return (TsFixed_round(dx) + xorigin + TsFixed_round(l->p1.x));
    }
}

TsInt32
TsLine_xIntersectEx(TS_CONST TsLine *l, TsInt32 xorigin, TsInt32 yorigin, TsInt32 x)
{
    TsFixed rise, run;

    TS_ASSERT(l != NULL);
    if (l == NULL) return 0;

    /*
                   m * (x - x1)      =   y - y1
                   m * (x - x1) + y1 =   y
        (rise / run) * (x - x1) + y1 =   y

        y = (rise / run) * (x - x1) + y1
    */

    /* the points in l are 16.16 */
    rise = l->p1.y - l->p2.y;
    run = l->p1.x - l->p2.x;

    if (run == 0)
    {
        return  ((x - xorigin) < 0) ? -0x7fffffff : 0x7fffffff;
    }
    else
    {
        TsFixed slope;
        TsInt32 dx;
        TsFixed dy;

        slope = TsFixed_div(rise, run);
        dx = (x - xorigin) - TsFixed_round(l->p1.x);

        if (ABS(dx) > (1 << 15))
        {
            TS_ASSERT(0);
            dx = (1 << 15) - 1;
        }

        dy = TsFixed_mul(slope, TsFixed_init(dx));

        return (TsFixed_round(dy) + yorigin + TsFixed_round(l->p1.y));
    }
}

/*****************************************************************************
 *  Implement TsRect functions
 */

void
TsRect_getPoints(TS_CONST TsRect *rect, TsPoint *p1, TsPoint *p2)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p1);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p2);

    p1->x = rect->x1;
    p1->y = rect->y1;
    p2->x = rect->x2;
    p2->y = rect->y2;
}

void
TsRect_getAllPoints(TS_CONST TsRect *rect, TsPoint *p0, TsPoint *p1, TsPoint *p2, TsPoint *p3)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p0);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p1);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p2);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p3);

    p0->x = rect->x1;
    p0->y = rect->y1;
    p1->x = rect->x2;
    p1->y = rect->y1;
    p2->x = rect->x2;
    p2->y = rect->y2;
    p3->x = rect->x1;
    p3->y = rect->y2;
}

void
TsRect_setPoints(TsRect *rect, TS_CONST TsPoint *p1, TS_CONST TsPoint *p2)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p1);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p2);

    rect->x1 = MIN(p1->x, p2->x);
    rect->y1 = MIN(p1->y, p2->y);
    rect->x2 = MAX(p1->x, p2->x);
    rect->y2 = MAX(p1->y, p2->y);
}

void
TsRect_setCoords(TsRect *rect, TsInt32 x1, TsInt32 y1, TsInt32 x2, TsInt32 y2)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect);

    rect->x1 = MIN(x1, x2);
    rect->y1 = MIN(y1, y2);
    rect->x2 = MAX(x1, x2);
    rect->y2 = MAX(y1, y2);
}

TsBool
TsRect_intersect(TsRect *rect, TS_CONST TsRect *rect1, TS_CONST TsRect *rect2)
{
    TsRect temp;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(rect,  FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(rect1, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(rect2, FALSE);

    temp.x1 = MAX(rect1->x1, rect2->x1);
    temp.y1 = MAX(rect1->y1, rect2->y1);
    temp.x2 = MIN(rect1->x2, rect2->x2);
    temp.y2 = MIN(rect1->y2, rect2->y2);

    /* If the intersection has no area, assign rect to all 0 and return FALSE */
    if ((temp.x1 >= temp.x2) || (temp.y1 >= temp.y2))
    {
        rect->x1 = rect->y1 = rect->x2 = rect->y2 = 0;
        return (FALSE);
    }
    else
    {
        *rect = temp;
        return (TRUE);
    }
}

void
TsRect_union(TsRect *rect, TS_CONST TsRect *rect1, TS_CONST TsRect *rect2)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect1);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect2);

    rect->x1 = MIN(rect1->x1, rect2->x1);
    rect->y1 = MIN(rect1->y1, rect2->y1);
    rect->x2 = MAX(rect1->x2, rect2->x2);
    rect->y2 = MAX(rect1->y2, rect2->y2);
}

void
TsRect_offset(TsRect *rect, TsInt32 x, TsInt32 y)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect);

    rect->x1 += x;
    rect->y1 += y;
    rect->x2 += x;
    rect->y2 += y;
}

void
TsRect_getDistance(TS_CONST TsRect *rect, TS_CONST TsPoint *point, TsPoint *distance)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(distance);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(point);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(rect);

    /*
        Dividing space around rectangle into the following sectors:
            A B C
            D E F
            G H I
        where "E" is the rectangle itself.
    */
    if(point->x < rect->x1)
    {   /* sectors A, D, G */
        distance->x = rect->x1 - point->x;
    } else if(point->x <= rect->x2)
    {   /* sectors B, E, H */
        distance->x = 0;
    } else
    {   /* sectors C, F, I */
        distance->x = point->x - rect->x2;
    }
    if(point->y < rect->y1)
    {   /* sectors A, B, C */
        distance->y = rect->y1 - point->y;
    } else if (point->y <= rect->y2)
    {   /* sectors D, E, F */
        distance->y = 0;
    } else
    {   /* sector G, H, I */
        distance->y = point->y - rect->y2;
    }
}

/*****************************************************************************
 *  Implement TsMatrix functions
 */

void
TsMatrix_ident(TsMatrix *matrix)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);

    matrix->a = TS_FIXED_ONE;
    matrix->b = TS_FIXED_ZERO;
    matrix->c = TS_FIXED_ZERO;
    matrix->d = TS_FIXED_ONE;
}

void
TsMatrix_copy(TsMatrix *matrix, TS_CONST TsMatrix *source)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(source);

    matrix->a = source->a;
    matrix->b = source->b;
    matrix->c = source->c;
    matrix->d = source->d;
}

TsBool
TsMatrix_equal(TS_CONST TsMatrix *matrix, TS_CONST TsMatrix *source)
{
    TS_ASSERT((matrix != NULL) && (source != NULL));
    if ((matrix == NULL) || (source == NULL)) return FALSE;

    return((TsBool)((matrix->a == source->a) && (matrix->b == source->b) &&
                    (matrix->c == source->c) && (matrix->d == source->d)));
}

void
TsMatrix_get(TS_CONST TsMatrix *matrix,
            TsFixed *a, TsFixed *b, TsFixed *c, TsFixed *d)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);
    TS_ASSERT((a != NULL) && (b != NULL) && (c != NULL) && (d != NULL));
    if ((a==NULL)||(b==NULL)||(c==NULL)||(d==NULL)) return;

    *a = matrix->a;
    *b = matrix->b;
    *c = matrix->c;
    *d = matrix->d;
}

void
TsMatrix_set(TsMatrix *matrix, TsFixed a, TsFixed b, TsFixed c, TsFixed d)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);

    matrix->a = a;
    matrix->b = b;
    matrix->c = c;
    matrix->d = d;
}

void
TsMatrix_scale(TsMatrix *matrix, TsFixed scaleX, TsFixed scaleY)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);

    matrix->a = scaleX;
    matrix->b = TS_FIXED_ZERO;
    matrix->c = TS_FIXED_ZERO;
    matrix->d = scaleY;
}

void
TsMatrix_rotate(TsMatrix *matrix, TsFixed angle)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);

    matrix->a =  TsAngle_cos(angle);
    matrix->b = -TsAngle_sin(angle);
    matrix->c = -matrix->b;             /* =  TsAngle_sin(angle) */
    matrix->d =  matrix->a;             /* =  TsAngle_cos(angle) */
}

void
TsMatrix_skew(TsMatrix *matrix, TsFixed skewX, TsFixed skewY)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);

    matrix->a = TS_FIXED_ONE;
    matrix->b = TsAngle_tan(skewX);
    matrix->c = TsAngle_tan(skewY);
    matrix->d = TS_FIXED_ONE;
}

void
TsMatrix_transform(TS_CONST TsMatrix *matrix, TS_CONST TsPoint *p, TsPoint *t)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(p);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(t);

    t->x = TsFixed_mul(matrix->a, p->x) + TsFixed_mul(matrix->b, p->y);
    t->y = TsFixed_mul(matrix->c, p->x) + TsFixed_mul(matrix->d, p->y);
}

void
TsMatrix_transform2(TS_CONST TsMatrix *matrix, TsFixed x, TsFixed y, TsFixed *u, TsFixed *v)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(u);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(v);

    *u = TsFixed_mul(matrix->a, x) + TsFixed_mul(matrix->b, y);
    *v = TsFixed_mul(matrix->c, x) + TsFixed_mul(matrix->d, y);
}

/******************************************************************************
 * Matrix A is the pre-multiplicand and premultiplies B.
 * Matrix B is the post-multiplicand and postmultiplies A.
 * Each entry in row i of A is multiplied by the corresponding entry in
 * column k of B and the products are summed and stored in (i,k)th entry of C.
 */
void
TsMatrix_multiply(TsMatrix *C, TS_CONST TsMatrix *A, TS_CONST TsMatrix *B)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(C);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(A);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(B);

    C->a = TsFixed_mul(A->a, B->a) + TsFixed_mul(A->b, B->c);
    C->b = TsFixed_mul(A->a, B->b) + TsFixed_mul(A->b, B->d);
    C->c = TsFixed_mul(A->c, B->a) + TsFixed_mul(A->d, B->c);
    C->d = TsFixed_mul(A->c, B->b) + TsFixed_mul(A->d, B->d);
}

void
TsMatrix_init(TsMatrix *matrix, TsFixed scaleX, TsFixed scaleY, TsFixed angle, TsFixed skewX)
{
    TsMatrix scaleMat, rotateMat, skewMat, tempMat;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);

    TsMatrix_scale(&scaleMat, scaleX, scaleY);
    TsMatrix_rotate(&rotateMat, angle);
    TsMatrix_skew(&skewMat, skewX, 0);

    TsMatrix_multiply(&tempMat, &skewMat, &scaleMat);
    TsMatrix_multiply(matrix, &rotateMat, &tempMat);
}

/* Implement the 3x3 matrix functions */

void
TsMatrix33_ident(TsMatrix33 *matrix)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);

    matrix->a00 = TS_FIXED_ONE;  matrix->a01 = TS_FIXED_ZERO; matrix->a02 = TS_FIXED_ZERO;
    matrix->a10 = TS_FIXED_ZERO; matrix->a11 = TS_FIXED_ONE;  matrix->a12 = TS_FIXED_ZERO;
    matrix->a20 = TS_FIXED_ZERO; matrix->a21 = TS_FIXED_ZERO; matrix->a22 = TS_FIXED_ONE;
}

void
TsMatrix33_copy(TsMatrix33 *matrix, TS_CONST TsMatrix33 *source)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(matrix);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(source);

    matrix->a00 = source->a00;
    matrix->a01 = source->a01;
    matrix->a02 = source->a02;
    matrix->a10 = source->a10;
    matrix->a11 = source->a11;
    matrix->a12 = source->a12;
    matrix->a20 = source->a20;
    matrix->a21 = source->a21;
    matrix->a22 = source->a22;
}



/********************************************************************
 * Routine: rotate(a, c, s)
 * Performs rotation of vector (1,0) by angle "a" using CORDIC.
 *********************************************************************/

#define TO_FIXED(x) ((TsFixed)x << 16)

#define INT90   TO_FIXED(90)
#define INT180  TO_FIXED(180)
#define INT360  TO_FIXED(360)

typedef struct
{
    TsFixed arcTan; /* arctan(1/(2^n)) */
    TsFixed cosArc; /* cos(arcTan) */
} TsTrigValues;

static TS_CONST TsTrigValues trigValues[23] =
{
    { 0x2d0000, /* 45.0000000 */ 0x0b505 },
    { 0x1a90a7, /* 26.5650512 */ 0x0e4f9 },
    { 0x0e0947, /* 14.0362435 */ 0x0f85b },
    { 0x072001, /*  7.1250163 */ 0x0fe06 },
    { 0x03938b, /*  3.5763344 */ 0x0ff80 },
    { 0x01ca38, /*  1.7899106 */ 0x0ffe0 },
    { 0x00e52a, /*  0.8951737 */ 0x0fff8 },
    { 0x007297, /*  0.4476142 */ 0x0fffe },
    { 0x00394c, /*  0.2238105 */ 0x10000 },
    { 0x001ca6, /*  0.1119057 */ 0x10000 },
    { 0x000e53, /*  0.0559529 */ 0x10000 },
    { 0x000729, /*  0.0279765 */ 0x10000 },
    { 0x000395, /*  0.0139882 */ 0x10000 },
    { 0x0001ca, /*  0.0069941 */ 0x10000 },
    { 0x0000e5, /*  0.0034971 */ 0x10000 },
    { 0x000073, /*  0.0017485 */ 0x10000 },
    { 0x000039, /*  0.0008743 */ 0x10000 },
    { 0x00001d, /*  0.0004371 */ 0x10000 },
    { 0x00000e, /*  0.0002186 */ 0x10000 },
    { 0x000007, /*  0.0001093 */ 0x10000 },
    { 0x000004, /*  0.0000546 */ 0x10000 },
    { 0x000002, /*  0.0000273 */ 0x10000 },
    { 0x000001, /*  0.0000137 */ 0x10000 }
};

/*
    this value is the pre-computed product of all the above-listed
    "cos" factors (cosArc).  could be used in function below...
 */
/* #define ACCUMULATED_MULTIPLIER 0x09b75 */  /* real value = 0.6072529 */

/*
    rotate vector (1,0) by angle "a" (in degrees) using the CORDIC
    method, returning (via pointer arguments) the cosine and sine of
    the angle.
 */
static void
rotate(TsFixed a, TsFixed *c, TsFixed *s)
{
    TsIndex k;
    TsFixed x, y, angle;
    TS_CONST TsTrigValues *trigV;
    TsFixed multiplier;
    TsBool cosNeg, sinNeg;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(c);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(s);

    x = TS_FIXED_ONE;
    y = TS_FIXED_ZERO;

    if (a < 0) a = INT360 + (a % INT360);

    if (a >= INT360) a = a % INT360;

    if (a >= INT180)
    {
        a -= INT180;
        cosNeg = sinNeg = TRUE;
    }
    else
    {
        cosNeg = sinNeg = FALSE;
    }

    if (a > INT90)
    {
        a = INT180 - a;
        cosNeg = !cosNeg;
    }

    angle = a;

    /*
        could be sped up a bit (maybe) by removing "break" at a == 0 and
        removing the repeated multiplication of the "cos" factors, and just
        multiply once, after the loop, by the above-defined pre-calculated
        product, ACCUMULATED_MULTIPLIER.
     */

    multiplier = TS_FIXED_ONE;

    for (k = 0, trigV = trigValues; k < 23; k++, trigV++)
    {
        TsFixed dx, dy;

        if (a == 0)
        {
            break;
        }

        dy = ((y < 0) ? -(TsFixed)((TsUInt32)(-y) >> k) : (TsFixed)((TsUInt32)y >> k));
        dx = ((x < 0) ? -(TsFixed)((TsUInt32)(-x) >> k) : (TsFixed)((TsUInt32)x >> k));

        if (a > 0)
        {
            x -= dy;
            y += dx;
            a -= trigV->arcTan;
        }
        else
        {
            x += dy;
            y -= dx;
            a += trigV->arcTan;
        }
        multiplier = TsFixed_mul(multiplier, trigV->cosArc);
    }

    if (angle == TsFixed_init(90))
        *c = 0;
    else
        *c = cosNeg ? -TsFixed_mul(x, multiplier) : TsFixed_mul(x, multiplier);

    *s = sinNeg ? -TsFixed_mul(y, multiplier) : TsFixed_mul(y, multiplier);
}

TsFixed
TsAngle_sin(TsFixed a)
{
    TsFixed c, s;

    if (a == TS_FIXED_ZERO)
    {
        return (TS_FIXED_ZERO);
    }

    rotate(a, &c, &s);
    return (s);
}

TsFixed
TsAngle_cos(TsFixed a)
{
    TsFixed c, s;

    if (a == TS_FIXED_ZERO)
    {
        return (TS_FIXED_ONE);
    }

    rotate(a, &c, &s);
    return (c);
}

TsFixed
TsAngle_tan(TsFixed a)
{
    TsFixed c, s;

    if (a == TS_FIXED_ZERO)
    {
        return (TS_FIXED_ZERO);
    }

    rotate(a, &c, &s);
    return (TsFixed_div(s, c));
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
