/*****************************************************************************
 *
 *  tsdynarr.c - Implements a dynamic array object.
 *
 *  Copyright (C) 2003, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"
#include "tsdynarr.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues */

/*#define DA_LOGGING*/
#ifdef DA_LOGGING
#define DA_LOG(a) TS_PRINTF_DEBUG(a)
#else
#define DA_LOG(a)
#endif


#define DA_ARRAY_REF(z) ((TsByte *)da->array + ((z) * da->objSize))


TsDynamicArray *
TsDynamicArray_new(TsMemMgr *memMgr, TsSize objectSize,
                   TsObjectInitFunc init,
                   TsObjectCopyFunc copy,
                   TsObjectCompareFunc compare,
                   TsObjectDoneFunc done)
{
    TsDynamicArray *da;

    da = TsMemMgr_malloc(memMgr, sizeof(TsDynamicArray));
    if (da == NULL)
    {
        return(NULL);
    }

    /* initex will always return TS_OK as long as input data da is defined */
    if (TS_OK != TsDynamicArray_initex(da, memMgr, objectSize, init, copy, compare, done))
    {
        TsMemMgr_free(memMgr, da);/* Note: Klocwork reports 'Unreachable code' here (since TsDynamicArray_initex
                                     currently always returns TS_OK) */
        return(NULL);
    }

    return(da);
}

TsResult
TsDynamicArray_initex(TsDynamicArray *da, TsMemMgr *memMgr, TsSize objectSize,
                    TsObjectInitFunc init,
                    TsObjectCopyFunc copy,
                    TsObjectCompareFunc compare,
                    TsObjectDoneFunc done)
{

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(da);

    da->length = 0;
    da->capacity = 0;
    da->growthElems = TS_DEFAULT_MINIMUM_SIZE_GROWTH;
    da->shrinkElems = TS_DEFAULT_MINIMUM_SIZE_SHRINK;
    da->array = NULL;
    da->memMgr = memMgr;
    da->isSorted = TRUE;

    da->objSize = objectSize;
    da->init = init;
    da->copy = copy;
    da->compare = compare;
    da->done = done;

    DA_LOG(("x%p,init,%d\n", da, da->objSize));

    return(TS_OK);
}

TsResult
TsDynamicArray_init(TsDynamicArray *da, TsSize objectSize,
                    TsObjectInitFunc init,
                    TsObjectCopyFunc copy,
                    TsObjectCompareFunc compare,
                    TsObjectDoneFunc done)
{
    return(TsDynamicArray_initex(da, NULL, objectSize, init, copy, compare, done));
}


TsResult
TsDynamicArray_setGrowthElemCount(TsDynamicArray *da, TsUInt32 count)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(da);

    /* Growth count should be at least 1 */
    da->growthElems = MAX(count, 1);

    return (TS_OK);
}

TsUInt32
TsDynamicArray_getGrowthElemCount(TS_CONST TsDynamicArray *da)
{
    if (da == NULL)
    {
        return 0;
    }

    return da->growthElems;
}


TsResult
TsDynamicArray_setShrinkElemCount(TsDynamicArray *da, TsUInt32 count)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(da);

    /* Shrink count should be at least 1 */
    da->shrinkElems = MAX(count, 1);

    return (TS_OK);
}


TsUInt32
TsDynamicArray_getShrinkElemCount(TS_CONST TsDynamicArray *da)
{
    if (da == NULL)
    {
        return 0;
    }

    return da->shrinkElems;
}


TsResult
TsDynamicArray_copy(TsDynamicArray *da, TsDynamicArray *daSrc)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(da);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(daSrc);

    TsDynamicArray_done(da);
    TsDynamicArray_compact(daSrc);

    da->length = daSrc->length;
    da->capacity = daSrc->capacity;
    da->growthElems = daSrc->growthElems;
    da->shrinkElems = daSrc->shrinkElems;

    da->objSize = daSrc->objSize;
    da->memMgr = daSrc->memMgr;
    da->isSorted = daSrc->isSorted;

    da->init = daSrc->init;
    da->copy = daSrc->copy;
    da->compare = daSrc->compare;
    da->done = daSrc->done;

    if (da->capacity == 0)
    {
        return(TS_OK);
    }
    else
    {
        da->array = TsMemMgr_malloc(da->memMgr, da->objSize * da->capacity);

        if (da->array == NULL)
        {
            da->length = 0;
            da->capacity = 0;
            return(TS_ERR_MALLOC_FAIL);
        }
        else
        {
            if (da->init != NULL)
            {
                TsIndex i;
                for (i = 0; i < da->capacity; i++)
                {
                    TsResult result;
                    result = da->init(DA_ARRAY_REF(i));
                    if (result != TS_OK)
                    {
                        return(result);
                    }
                }
            }
            if (da->copy != NULL)
            {
                TsIndex i;
                for (i = 0; i < da->length; i++)
                {
                    (void)da->copy(DA_ARRAY_REF(i), ((TsByte *)daSrc->array + ((i) * da->objSize)));
                }
            }
            else
            {
                TS_MEMCPY(da->array, daSrc->array, da->objSize * da->length);
            }
            return(TS_OK);
        }
    }
}


void
TsDynamicArray_clear(TsDynamicArray *da)
{
    TsIndex i;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(da);

    if (da->done != NULL)
    {
        for (i = 0; i < da->length; i++)
        {
            da->done(DA_ARRAY_REF(i));
        }
    }
    da->length = 0;

    TsDynamicArray_shrink(da);
}


void *
TsDynamicArray_grow(TsDynamicArray *da, TsLength elements)
{
    void *next;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(da);

    if (elements <= 0) return (NULL);

    if ((da->length + elements) > da->capacity)
    {
        TsIndex i;
        TsLength saveCapacity;
        void *saveArray;
        /*TsLength growth;*/

        /*growth = da->growthElems;*/

        saveCapacity = da->capacity;
        saveArray = da->array;

        /* The growth used to occur in exact integer multiles of growth count:
           da->capacity = ((da->length + elements + growth - 1) / growth) * growth;

           Avoid the integer divide by using an approximation to this growth
           pattern. If elements is always 1 then this approximation is exact.
           But we don't need to be exact.
         */
        da->capacity = MAX(((TsUInt32)(da->length + elements) << 1), da->growthElems);

        da->array = TsMemMgr_realloc(da->memMgr, da->array, da->objSize * da->capacity);

        if (da->array == NULL)
        {
            da->capacity = saveCapacity;
            da->array = saveArray;
            return(NULL);
        }
        if (da->init != NULL)
        {
            for (i = saveCapacity; i < da->capacity; i++)
            {
                TsResult result;
                result = da->init(DA_ARRAY_REF(i));
                if (result != TS_OK)
                {
                    return(NULL);
                }
            }
        }
        DA_LOG(("x%p,grow,%d,%d\n", da, da->objSize, da->objSize * da->capacity));
    }
    else
    {
        DA_LOG(("x%p,insert,%d,%d,%d\n", da, da->objSize, da->objSize * da->capacity,da->length*da->objSize));
    }

    next = DA_ARRAY_REF(da->length);


    return(next);
}


TsIndex
TsDynamicArray_insert(TsDynamicArray *da, void *object)
{
    TsIndex i;
    void *v;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, -1);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(object, -1);

    if (da->compare != NULL)
    {
        for (i = 0; i < da->length; i++)
        {
            TsInt32 c = da->compare(DA_ARRAY_REF(i), object);
            if (c == 0) return(i);
            else if (c > 0) break;
        }
    }
    else
    {
        for (i = 0; i < da->length; i++)
        {
            TsInt32 c = TS_MEMCMP(DA_ARRAY_REF(i), object, da->objSize);
            if (c == 0) return(i);
            else if (c > 0) break;
        }
    }
    v = TsDynamicArray_grow(da, 1);
    if (v != NULL)
    {
        void *l = DA_ARRAY_REF(i);
        da->length += 1;
        TS_MEMMOVE(DA_ARRAY_REF(i + 1), l, (da->length - i - 1) * da->objSize);
        if (da->init != NULL)
        {
            (void)da->init(l);
        }
        if (da->copy != NULL)
        {
            (void)da->copy(l, object);
        }
        else
        {
            TS_MEMCPY(l, object, da->objSize);
        }
        return(i);
    }
    return(-1);
}


TsIndex
TsDynamicArray_insertDuplicates(TsDynamicArray *da, void *object)
{
    TsIndex e;

    e = TsDynamicArray_findIndex(da, object);
    if (e < 0)
    {
        /* if element does not already exist, use the basic _insert method */

        return TsDynamicArray_insert(da, object);
    }
    else
    {
        /* if element is found (a duplicate), insert again "before" it */

        return TsDynamicArray_insertBefore(da, object, e);
    }
}


TsIndex
TsDynamicArray_insertBefore(TsDynamicArray *da, void *object, TsIndex index)
{
    void *v;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, -1);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(object, -1);

    if (index >= da->length || index < 0)
        return(-1);

    da->isSorted = FALSE;

    v = TsDynamicArray_grow(da, 1);
    if (v != NULL)
    {
        void *el = DA_ARRAY_REF(index);
        da->length += 1;
        TS_MEMMOVE(DA_ARRAY_REF(index+1), el, (da->length - index - 1) * da->objSize);
        if (da->init != NULL)
        {
            (void)da->init(el);
        }
        if (da->copy != NULL)
        {
            if (da->copy(v, object) != TS_OK)
            {
                --da->length;
                TS_MEMMOVE(el, DA_ARRAY_REF(index+1), (da->length - index - 1) * da->objSize);
                return(-1);
            }
        }
        else
        {
            TS_MEMCPY(el, object, da->objSize);
        }
        return(index);
    }
    return(-1);
}

TsResult
TsDynamicArray_replace(TsDynamicArray *da, void *object, TsIndex index)
{
    TsResult result;
    void *v;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(da);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(object);

    if (index >= da->length || index < 0)
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);

    da->isSorted = FALSE;

    v = DA_ARRAY_REF(index);
    if (da->done != NULL)
        da->done(v);

    if (da->init != NULL)
    {
        (void)da->init(v);
    }
    if (da->copy != NULL)
    {
        result = da->copy(v, object);
        if (result != TS_OK)
        {
            if (da->init != NULL)
            {
                (void)da->init(v);
            }
            else
            {
                TS_MEMSET(v, 0, da->objSize);
            }
            return(result);
        }
    }
    else
    {
        TS_MEMCPY(v, object, da->objSize);
    }

    return(TS_OK);
}


TsIndex
TsDynamicArray_append(TsDynamicArray *da, void *object)
{
    void *v;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, -1);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(object, -1);

    da->isSorted = FALSE;

    v = TsDynamicArray_grow(da, 1);
    if (v != NULL)
    {
        da->length += 1;
        if (da->copy != NULL)
        {
            if (da->copy(v, object) != TS_OK)
            {
                --da->length;
                return(-1);
            }
        }
        else
        {
            TS_MEMCPY(v, object, da->objSize);
        }
        return(da->length - 1);
    }
    return(-1);
}

void *
TsDynamicArray_element(TS_CONST TsDynamicArray *da, TsIndex i)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(da);

    return(((i >= 0) && (i < da->length)) ? DA_ARRAY_REF(i) : NULL);
}

void *
TsDynamicArray_last(TS_CONST TsDynamicArray *da)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(da);

    return((da->length > 0) ? DA_ARRAY_REF(da->length - 1) : NULL);
}

/*  this is defined via inline macro in header file
TsLength
TsDynamicArray_length(TsDynamicArray *da)
{
    return(da->length);
}
*/

void *
TsDynamicArray_find(TS_CONST TsDynamicArray *da, void *compare)
{
    return(TsDynamicArray_element(da, TsDynamicArray_findIndex(da, compare)));
}

TsIndex
TsDynamicArray_findIndex(TS_CONST TsDynamicArray *da, void *compare)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, -1);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(compare, -1);

    if (da->length != 0)
    {
        if (da->isSorted)
        {
            /* use a binary search */
            TsInt32 high, mid, low;

            low = -1;
            high = da->length;

            /* Binary search code based on example in
             * "Programming Pearls 2nd ed." by Jon Bentley, pg. 93.  */

            if (da->compare != NULL)
            {
                while ((low + 1) != high)
                {
                    mid = TS_INT32_DIV2(high + low);

                    if (da->compare(DA_ARRAY_REF(mid), compare) < 0)
                        low  = mid;
                    else
                        high = mid;
                }

                if ((high >= da->length) || (0 != da->compare(compare, DA_ARRAY_REF(high))))
                    high = -1; /* the one we are looking for is not in the list */
            }
            else
            {
                while ((low + 1) != high)
                {
                    mid = TS_INT32_DIV2(high + low);

                    if (TS_MEMCMP(compare, DA_ARRAY_REF(mid), da->objSize) < 0)
                        low  = mid;
                    else
                        high = mid;
                }

                if ((high >= da->length) || (0 != TS_MEMCMP(compare, DA_ARRAY_REF(high), da->objSize)))
                    high = -1;
            }

            return(high);
        }
        else
        {
            /* use a linear search */

            TsIndex i;

            if (da->compare != NULL)
            {
                for (i = 0; i < da->length; i++)
                {
                    if (da->compare(compare, DA_ARRAY_REF(i)) == 0)
                    {
                        return(i);
                    }
                }
            }
            else
            {
                for (i = 0; i < da->length; i++)
                {
                    if (TS_MEMCMP(compare, DA_ARRAY_REF(i), da->objSize) == 0)
                    {
                        return(i);
                    }
                }
            }
        }
    }

    return(-1);
}

TsBool
TsDynamicArray_remove(TsDynamicArray *da, TsIndex i)
{
    void *v;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, FALSE);

    v = TsDynamicArray_element(da, i);
    if (v == NULL)
    {
        return(FALSE);
    }
    if (da->done != NULL)
        da->done(v);

    --da->length;
    if (da->length > i)
    {
        TS_MEMMOVE(v, DA_ARRAY_REF(i + 1), (da->length - i) * da->objSize);
    }
    if (da->init != NULL)
    {
        (void)da->init(DA_ARRAY_REF(da->length));
    }
    TsDynamicArray_shrink(da);

    return(TRUE);
}

TsBool
TsDynamicArray_removeLast(TsDynamicArray *da)
{
    void *v;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, FALSE);

    v = TsDynamicArray_last(da);
    if (v == NULL)
    {
        return(FALSE);
    }
    if (da->done != NULL)
        da->done(v);

    --da->length;

    TsDynamicArray_shrink(da);

    return(TRUE);
}

static TsSize
TsDynamicArray_reduce(TsDynamicArray *da, TsLength capacity)
{
    TsSize savings;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, 0);

    savings = 0;
    if (capacity < da->capacity)
    {
        if (capacity <= 0)
        {
            savings = da->capacity * da->objSize;
            da->capacity = 0;

            TsMemMgr_free(da->memMgr, da->array);

            da->array = NULL;
        }
        else
        {
            void *newArray;

            newArray = TsMemMgr_realloc(da->memMgr, da->array, da->objSize * capacity);
            if (newArray != NULL)
            {
                savings = (da->capacity - capacity) * da->objSize;
                da->array = newArray;
                da->capacity = capacity;
            }
        }
    }

    DA_LOG(("x%p,reduce,%d,%d\n", da, da->objSize, da->objSize * da->capacity));
    return(savings);
}

TsSize
TsDynamicArray_shrink(TsDynamicArray *da)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, 0);

    /* If the length is less then one fourth of the current capacity 
        then capacity will shrink to twice of the length.
    */
    return ((((TsUInt32)da->length <= ((TsUInt32)da->capacity>>2)) ? TsDynamicArray_reduce(da, MAX(((TsUInt32)da->length<<1), da->shrinkElems)) : 0));
}

TsSize
TsDynamicArray_compact(TsDynamicArray *da)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(da, 0);

    return(TsDynamicArray_reduce(da, da->length));
}

void
TsDynamicArray_done(TsDynamicArray *da)
{
    TsIndex i;

    /* Allow NULL values to make it easier to cleanup objects with NULL arrays */
    if (da == NULL) return;

    if (da->done != NULL)
    {
        for (i = 0; i < da->length; i++)
        {
            da->done(DA_ARRAY_REF(i));
        }
    }
    if (da->array != NULL)
    {
        TsMemMgr_free(da->memMgr, da->array);
    }

    da->length = 0;
    da->capacity = 0;

    da->array = NULL;

    DA_LOG(("x%p,done\n", da));
}

void
TsDynamicArray_delete(TsDynamicArray *da)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(da);

    TsDynamicArray_done(da);

    TsMemMgr_free(da->memMgr, da);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
