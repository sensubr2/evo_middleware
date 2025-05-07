/*****************************************************************************
 *
 *  otutil.c - OpenType layout utility implementations.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otutil.h"

TsUInt8 *
TsUInt16_init(TsUInt16 *n, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
    *n = TS_COPYW(b);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
void
TsUInt16_done(TsUInt16 *n)
{
    TS_UNUSED_PARAMETER(n);  /* silence warning */
}
#endif

TsUInt8 *
TsOtGlyphID_init(TsOtGlyphID *n, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
    *n = TS_COPYW(b);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtGlyphID_done(TsOtGlyphID *n)
{
    TS_UNUSED_PARAMETER(n);  /* silence warning */
}

void
TsOtArray_delete(void *v, TsOtDoneFunc done, TsSize size, TsLength len)
{
    if (v != NULL)
    {
        TsIndex i;
        TsByte *n;

        n = v;

        for (i = 0; i < len; i++)
        {
            done(n);
            n += size;
        }
        TS_SET_MEMSTR(NULL, "TsOtArray_delete");
        TsMemMgr_free(NULL, v);
        TS_CLEAR_MEMSTR(NULL);
    }
}

void
TsOtArray1_delete(void *v,
                  TsOtDoneFunc1 done, TsSize size, TsLength len, void *arg)
{
    if (v != NULL)
    {
        TsIndex i;
        TsByte *n;

        n = v;

        for (i = 0; i < len; i++)
        {
            done(n, arg);
            n += size;
        }
        TS_SET_MEMSTR(NULL, "TsOtArray1_delete");
        TsMemMgr_free(NULL, v);
        TS_CLEAR_MEMSTR(NULL);
    }
}

void
TsOtArray2_delete(void *v,
                  TsOtDoneFunc2 done, TsSize size, TsLength len,
                  void *arg1, void *arg2)
{
    if (v != NULL)
    {
        TsIndex i;
        TsByte *n;

        n = v;

        for (i = 0; i < len; i++)
        {
            done(n, arg1, arg2);
            n += size;
        }
        TS_SET_MEMSTR(NULL, "TsOtArray2_delete");
        TsMemMgr_free(NULL, v);
        TS_CLEAR_MEMSTR(NULL);
    }
}

void
TsOtArray3_delete(void *v,
                  TsOtDoneFunc3 done, TsSize size, TsLength len,
                  void *arg1, void *arg2, void *arg3)
{
    if (v != NULL)
    {
        TsIndex i;
        TsByte *n;

        n = v;

        for (i = 0; i < len; i++)
        {
            done(n, arg1, arg2, arg3);
            n += size;
        }
        TS_SET_MEMSTR(NULL, "TsOtArray3_delete");
        TsMemMgr_free(NULL, v);
        TS_CLEAR_MEMSTR(NULL);
    }
}

void *
TsOtArray_new(TsOtInitFunc init,
              TsUInt8 *begin, TsUInt8 **bp, TsSize size, TsLength len)
{
    TsIndex i;
    TsByte *n;
    void *v;
    TsUInt8 *b;

    TS_SET_MEMSTR(NULL, "TsOtArray_new");
    n = TsMemMgr_malloc(NULL, size * len);
    TS_CLEAR_MEMSTR(NULL);

    v = n;
    b = *bp;

    if (n == NULL) return(NULL);

    for (i = 0; i < len; i++)
    {
        b = init(n, begin, b);
        n += size;
    }
    *bp = b;
    return(v);
}

void *
TsOtArray1_new(TsOtInitFunc1 init,
             TsUInt8 *begin, TsUInt8 **bp, TsSize size, TsLength len, void *arg)
{
    TsIndex i;
    TsByte *n;
    void *v;
    TsUInt8 *b;

    TS_SET_MEMSTR(NULL, "TsOtArray1_new");
    n = TsMemMgr_malloc(NULL, size * len);
    TS_CLEAR_MEMSTR(NULL);

    v = n;
    b = *bp;

    if (n == NULL) return(NULL);

    for (i = 0; i < len; i++)
    {
        b = init(n, begin, b, arg);
        n += size;
    }
    *bp = b;
    return(v);
}

void *
TsOtArray2_new(TsOtInitFunc2 init, TsUInt8 *begin,
             TsUInt8 **bp, TsSize size, TsLength len, void *arg1, void *arg2)
{
    TsIndex i;
    TsByte *n;
    void *v;
    TsUInt8 *b;

    TS_SET_MEMSTR(NULL, "TsOtArray2_new");
    n = TsMemMgr_malloc(NULL, size * len);
    TS_CLEAR_MEMSTR(NULL);
    v = n;
    b = *bp;

    if (n == NULL) return(NULL);

    for (i = 0; i < len; i++)
    {
        b = init(n, begin, b, arg1, arg2);
        n += size;
    }
    *bp = b;
    return(v);
}

void *
TsOtArray3_new(TsOtInitFunc3 init, TsUInt8 *begin,
             TsUInt8 **bp, TsSize size, TsLength len,
             void *arg1, void *arg2, void *arg3)
{
    TsIndex i;
    TsByte *n;
    void *v;
    TsUInt8 *b;

    TS_SET_MEMSTR(NULL, "TsOtArray3_new");
    n = TsMemMgr_malloc(NULL, size * len);
    TS_CLEAR_MEMSTR(NULL);

    v = n;
    b = *bp;

    if (n == NULL) return(NULL);

    for (i = 0; i < len; i++)
    {
        b = init(n, begin, b, arg1, arg2, arg3);
        n += size;
    }
    *bp = b;
    return(v);
}

void *
TsOtOffsetArray_new(TsOtInitFunc init,
                  TsUInt8 *begin, TsUInt8 **bp, TsSize size, TsLength len)
{
    TsOtOffset offset;
    TsIndex i;
    TsByte *n;
    void *v;
    TsUInt8 *b;

    TS_SET_MEMSTR(NULL, "TsOtOffsetArray_new");
    n = TsMemMgr_malloc(NULL, size * len);
    TS_CLEAR_MEMSTR(NULL);

    v = n;
    b = *bp;

    if (n == NULL) return(NULL);

    for (i = 0; i < len; i++)
    {
        offset = TS_COPYW(b);
        (void)init(n, begin + offset, begin + offset);
        n += size;
    }
    *bp = b;
    return(v);
}

void *
TsOtOffsetArray1_new(TsOtInitFunc1 init,
                   TsUInt8 *begin, TsUInt8 **bp, TsSize size, TsLength len, void *arg)
{
    TsOtOffset offset;
    TsIndex i;
    TsByte *n;
    void *v;
    TsUInt8 *b;

    TS_SET_MEMSTR(NULL, "TsOtOffsetArray1_new");
    n = TsMemMgr_malloc(NULL, size * len);
    TS_CLEAR_MEMSTR(NULL);

    v = n;
    b = *bp;

    if (n == NULL) return(NULL);

    for (i = 0; i < len; i++)
    {
        offset = TS_COPYW(b);
        (void)init(n, begin + offset, begin + offset, arg);
        n += size;
    }
    *bp = b;
    return(v);
}

void *
TsOtOffsetArray2_new(TsOtInitFunc2 init, TsUInt8 *begin,
                   TsUInt8 **bp, TsSize size, TsLength len, void *arg1, void *arg2)
{
    TsOtOffset offset;
    TsIndex i;
    TsByte *n;
    void *v;
    TsUInt8 *b;

    TS_SET_MEMSTR(NULL, "TsOtOffsetArray2_new");
    n = TsMemMgr_malloc(NULL, size * len);
    TS_CLEAR_MEMSTR(NULL);

    v = n;
    b = *bp;

    if (n == NULL) return(NULL);

    for (i = 0; i < len; i++)
    {
        offset = TS_COPYW(b);
        (void)init(n, begin + offset, begin + offset, arg1, arg2);
        n += size;
    }
    *bp = b;
    return(v);
}

void **
TsOtOffsetVector_new(TsOtInitFunc init,
                   TsUInt8 *begin, TsUInt8 **bp, TsSize size, TsLength len)
{
    TsOtOffset offset;
    TsIndex i;
    void **vec;
    void **v;
    TsUInt8 *b;

    TS_SET_MEMSTR(NULL, "TsOtOffsetVector_new");
    vec = TsMemMgr_malloc(NULL, sizeof(void *) * len);
    TS_CLEAR_MEMSTR(NULL);

    v = vec;
    b = *bp;

    if (vec == NULL) return(NULL);

    for (i = 0; i < len; i++, vec++)
    {
        offset = TS_COPYW(b);
        if (offset != 0)
        {
            TS_SET_MEMSTR(NULL, "TsOtOffsetVector_new");
            *vec = TsMemMgr_malloc(NULL, size);
            TS_CLEAR_MEMSTR(NULL);
            if (*vec != NULL)
            {
                (void)init(*vec, begin + offset, begin + offset);
            }
        }
        else *vec = NULL;
    }
    *bp = b;
    return(v);
}

void
TsOtVector_delete(void **vec, TsOtDoneFunc done, TsLength len)
{
    void **v;
    v = vec;
    if (vec != NULL)
    {
        TsIndex i;

        for (i = 0; i < len; i++, vec++)
        {
            if (*vec != NULL)
            {
                done(*vec);
                TS_SET_MEMSTR(NULL, "TsOtVector_delete");
                TsMemMgr_free(NULL, *vec);
                TS_CLEAR_MEMSTR(NULL);
            }
        }
        TS_SET_MEMSTR(NULL, "TsOtVector_delete");
        TsMemMgr_free(NULL, v);
        TS_CLEAR_MEMSTR(NULL);
    }
}
#endif
