/*****************************************************************************
 *
 *  tsmem.c - Implements memory manager functions.
 *
 *  Copyright (C) 2008, 2012, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tsmem.h"
#include "pvmem.h"

/* Prototypes for functions that exist only when the TS_MEM_TRACING configuration option is defined */
#ifdef TS_MEM_TRACING
static void TsMemMgr_traceMalloc(TsMemMgr *mgr, TsUInt32 size, void *ptr, TS_CONST char * TS_CONST file, int line);
static void TsMemMgr_traceRealloc(TsMemMgr *mgr, void *oldPtr, void *ptr, TsUInt32 size, TS_CONST char * TS_CONST file, int line);
static void TsMemMgr_traceFree(TsMemMgr *mgr, void *ptr, TsUInt32 size, TS_CONST char * TS_CONST file, int line);
#endif


/*
 * Function to compare TsMemMgrObserverInfo objects.
 *
 * The observers of a TsMemMgr object can be assigned a priority (to determine
 * the order in which they are called when memory needs to be recovered). The
 * priority is passed to TsMemMgr_registerObserver. This function is called
 * when determining if an observer has a valid priority.
*/
static TsInt32
TsMemMgrObserver_compare(void *object1, void *object2)
{
    TsMemMgrObserverInfo *mmo1;
    TsMemMgrObserverInfo *mmo2;

    mmo1 = (TsMemMgrObserverInfo *)object1;
    mmo2 = (TsMemMgrObserverInfo *)object2;

    if (mmo1->priority < mmo2->priority)
        return (-1);
    else if (mmo1->priority == mmo2->priority)
        return (0);
    else
        return (1);
}

/*
 * Function that loops over any observers that have registered with the
 * TsMemMgr object and calls the associated callback function.
 */
static void
TsMemMgr_sendMessage(TS_CONST TsMemMgr *mgr, TsEvent event, TsMemMgrMessageData *data)
{
    if (mgr->observerCount > 0)
    {
        TsLength len;
        TsIndex i;
        TsUInt32 target;

        len = TsDynamicArray_length(&mgr->observers);

        target = MAX(0, ((TsInt32)mgr->allocated - (TsInt32)data->bytesNeeded));

        for (i = 0; i < len; i++)
        {
            TsMemMgrObserverInfo *mmoi;
            mmoi = TsDynamicArray_element(&mgr->observers, i);

            data->bytesNeeded = mgr->allocated - target;

            /*TS_PRINTF_DEBUG(("#########  Sending Message to recover memory. Need %ld\n", data->bytesNeeded));*/

            if ((mmoi != NULL) && (mmoi->oi.callback != NULL))
            {
                mmoi->oi.callback(mmoi->oi.observer, mgr, event, data);
            }

            /*TS_PRINTF_DEBUG(("#########  Recovered %ld \n", mgr->allocated - (data->bytesNeeded+target)));*/
        }
    }
}

#ifndef TS_INT_MEM

/*
 * Function that checks whether the TsMemMgr's heap limit will be surpassed if
 * the requested allocation is done. If it will, attempt to recover memory
 * by sending a message to registered observers of the object.
 */
static TsResult
checkHeapSizeAndRecoverMemory(TsMemMgr *mgr, TsUInt32 requested)
{
    if (mgr->allocated + requested > mgr->heapSize)
    {
        TsMemMgrMessageData md;

        md.freeMaximumPossible = FALSE;
        md.bytesNeeded = requested - (mgr->heapSize - mgr->allocated);
        md.sender = (void *)mgr;
        md.senderID = 0;
        md.senderTag = TsTag_memMgrMalloc;

        /* send message to clients to free some memory */
        TsMemMgr_sendMessage(mgr, TS_EVENT_MEMMGR_HEAP_FULL, &md);

        /* see if enough memory was freed */
        if (mgr->allocated + requested > mgr->heapSize)
            return (TS_ERR_MALLOC_FAIL);
    }

    return (TS_OK);
}

#else

static TsBool getSomeBack(TsMemMgr *mgr)
{
    TsMemMgrMessageData md;

    /* set up message data to indicate that observers should free as much as possible */
    md.freeMaximumPossible = TRUE;
    md.bytesNeeded = 0;
    md.sender = (void *)mgr;
    md.senderID = 0;
    md.senderTag = TsTag_memMgrMalloc;

    mgr->freeCalled = FALSE;

    /* send message to clients to free some memory */
    TsMemMgr_sendMessage(mgr, TS_EVENT_MEMMGR_HEAP_FULL, &md);

    /* see if anything was freed */
    return mgr->freeCalled;
}

#endif

static TsMemMgr* internalInit(TsMemMgr *mgr, TsUInt32 heapSize)
{
    TsResult result;

    mgr->refCount = 0;
    mgr->observerCount = 0;
    mgr->heapSize = heapSize;
    mgr->allocated = 0;

    result = TsDynamicArray_initex(&mgr->observers, mgr, sizeof(TsMemMgrObserverInfo),
                                    NULL, NULL, TsMemMgrObserver_compare, NULL);
    if (result == TS_OK)
    {
        result = TsDynamicArray_setGrowthElemCount(&mgr->observers, 1);
    }

    if (TS_IS_ERROR(result))
    {
        TsDynamicArray_done(&mgr->observers); /* Klocwork reports 'unreachable code' here since TsDynamicArray_setGrowthElemCount always returns TS_OK. */
        TsMemMgr_free(NULL, mgr);
        return (NULL);
    }

#ifdef TS_USE_EXTERNAL_USERDATA
    mgr->externalUserData.deleteIt = NULL;
    mgr->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsMemMgr, (void*)mgr, &mgr->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsMemMgr_delete(mgr);
        return (NULL);
    }
#endif

#ifdef TS_MEM_TRACING
    mgr->memStr = (char *)"";
    mgr->tempStr = (char *)"";
#endif

    return(TsMemMgr_copyHandle(mgr));
}



/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

 /*****************************************************************************
 *
 * Implementation of TsMemMgr object.
 *
 */



TsMemMgr*
TsMemMgr_new(TsUInt32 heapSize)
{
#ifndef TS_INT_MEM
    TsMemMgr *mgr;

    if (heapSize < TS_MINIMUM_ALLOWED_HEAP_SIZE)
        return (NULL);

    TS_SET_MEMSTR(NULL, "TsMemMgr_new");
    mgr = TsMemMgr_malloc(NULL, sizeof(TsMemMgr));
    TS_CLEAR_MEMSTR(NULL);

    TS_RETURN_NULL_IF_NULL(mgr);

    return (internalInit(mgr, heapSize));
#else
    TS_UNUSED_PARAMETER(heapSize);
    TS_PRINTF_DEBUG(("TsMemMgr_newex must be used if TS_INT_MEM is defined.\n"));
    return NULL;
#endif
}


TsMemMgr *
TsMemMgr_newex(
#ifndef TS_INT_MEM
                TS_CONST
#endif
                void *sysHeap, TsUInt32 heapSize)
{
#ifdef TS_INT_MEM
    TsBool thisObjectOwnsHeap;
    TsUInt32 usableHeapSize;
    TsUInt32 *beginningOfHeap, *p, num;
    TsMemMgr *mgr;
    tsblock *blk;
    TsUInt32 paddedObjectSize;

    /* check  inputs */
    if (heapSize < TS_MINIMUM_ALLOWED_HEAP_SIZE)
        return (NULL);

    thisObjectOwnsHeap = FALSE;

    if (sysHeap == NULL)
    {
        /* Allocate one large block */
        sysHeap = TS_MALLOC(heapSize);
        if (sysHeap == NULL)
            return (NULL);
        thisObjectOwnsHeap = TRUE;
    }

    /* The beginning of the system heap will be used to store the 
       new TsMemMgr object, the remainder of the system block
       will be the managed heap */
    mgr = (TsMemMgr *)sysHeap;

    /* the managed heap must be on an 8-byte boundary */
    paddedObjectSize = sizeof(TsMemMgr) + GRANULARITY;
    paddedObjectSize &= ~GRANULARITY;

    /* zero the object */
    TS_MEMSET(mgr, 0, sizeof(TsMemMgr));

    /* determine suitable heap size */
    usableHeapSize = (TsUInt32)heapSize - paddedObjectSize;
    usableHeapSize += GRANULARITY;
    usableHeapSize &= ~GRANULARITY;
    if (usableHeapSize > (heapSize - paddedObjectSize))
    {
        usableHeapSize -= GRANULARITY+1;
        usableHeapSize &= ~GRANULARITY;
    }

    /* do regular initialization of the object  */
    mgr = internalInit(mgr, usableHeapSize);
    if (mgr == NULL)
    {
        /* Klocwork note: unreachable code is reported here. This is reasonable */
        /* since the function calls within internalInit all will return TS_OK   */
        /* and so internalInit will not return NULL.                            */
        if (thisObjectOwnsHeap)
            TS_FREE(sysHeap);

        return NULL;
    }

    mgr->ownHeap = thisObjectOwnsHeap;

    /* now set up the internal memory heap */

    beginningOfHeap = (TsUInt32 *)((TsByte *)sysHeap + paddedObjectSize);

    mgr->heapSize = usableHeapSize;
    mgr->heap.heapsize = usableHeapSize;
    mgr->heap.mem = TSMPsp_OFF(beginningOfHeap);

    p = beginningOfHeap;

    num = usableHeapSize >> 2;

    /* fake first block, 2 words, *permanently* in_use */
    /* just the leading and trailing size fields */
    p[0] = p[1] = 2|BLOCK_IN_USE;
    blk = TS_LP_TO_BLOCK(p);
    mgr->heap.first_block = TSMPsp_OFF(blk);

    /* fake last block, 2 words, *permanently* in_use */
    /* just the leading and trailing size fields */
    p[num-2] = p[num-1] = 2|BLOCK_IN_USE;
    /*lint -e826 */  /* tell lint to ignore info 826 "Suspicious pointer-to-pointer conversion (area too small)" */ 
    blk = TS_LP_TO_BLOCK(p+num-2);
    /*lint +e826 */ /* turn lint warning back on */
    mgr->heap.last_block = TSMPsp_OFF(blk);

    /* the rest becomes a real free block . */
    /* the ONLY free block so blk->fwd = blk->bak = NULL; */
    /* starts p[2] ... ends at p[num-3] ... blocks=num-4 */
    p[2] = p[num-3] = num-4;
    blk = TS_LP_TO_BLOCK(p+2);
    blk->fwd = blk->bak = NULL; 
    ts_add_block(mgr,blk);

#ifdef DUMP_LARGE_SLOTS
    {
        FS_ULONG j, k, l = 0xFFFFFFFF;
        FS_LONG m, n = 0x80000000;
        FS_INT64 u;
        for (j = 4; j <= 0xfffffffd; j+=2)
        {
            k = LARGE_SLOT(j);
            m = 31 - TSMSB32((j) - OVERHEAD_WORDS - 2) - LARGE_SLOT_ADJUST;
            if ((k != l) || (m != n))
            {
                u = ((FS_INT64)j-2)*4;
                FS_PRINTF(("%lu\t%I64d\t%lu\t%ld\n", j, u, k, m));
                l = k;
                n = m;
            }
        }
    }
#endif

    return (mgr);

#else
    
    if (sysHeap != NULL)
    {
        TS_PRINTF_DEBUG(("Passing a system heap to TsMemMgr_newex is supported only when TS_INT_MEM is defined.\n"));
        return (NULL);
    }
    else
        return TsMemMgr_new(heapSize);

#endif
}


void
TsMemMgr_delete(TsMemMgr *mgr)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(mgr);

    if (mgr->refCount <= 1)
    {
        TS_DELETE_EXTERNAL_USERDATA(mgr);

        TS_SET_MEMSTR(NULL, "TsMemMgr_delete (observers)");
        TsDynamicArray_done(&mgr->observers);

#ifdef TS_INT_MEM

        if (mgr->ownHeap)
        {
            TS_FREE(mgr);
        }
        else
        {
            /* Just zero the space that was used for this object */
            TS_MEMSET(mgr, 0, sizeof(TsMemMgr));
        }

#else

        if (mgr->allocated > 0)
        {
            TS_PRINTF_DEBUG(("\n***** WARNING: Memory Leak Detected! *****\n\n"));
        }

        TS_SET_MEMSTR(NULL, "TsMemMgr_delete");
        TsMemMgr_free(NULL, mgr);
        TS_CLEAR_MEMSTR(NULL);

#endif
    }
    else
    {
        TS_PRINTF_DEBUG(("\n***** WARNING: TsMemMgr_delete called with refCount > 1, Potential Leak Detected! *****\n\n"));
        mgr->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(mgr);
    }
} /* Klocwork Note: KW reports error here when TS_INT_MEM is defined. Not a problem since object should not free memory it does not own. */

TsMemMgr *
TsMemMgr_copyHandle(TsMemMgr *mgr)
{
    if (mgr != NULL)
    {
        mgr->refCount++;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(mgr);
    }

    return (mgr);
}

void
TsMemMgr_releaseHandle(TsMemMgr *mgr)
{
    if (mgr == NULL)
        return;

    if (mgr->refCount <= 1)
    {
        TsMemMgr_delete(mgr);
    }
    else
    {
        mgr->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(mgr);
    }
}

TsResult
TsMemMgr_registerObserver(TsMemMgr *mgr, void *observer, TsInt32 observerPriority, TsEventCallback callback)
{
    TsMemMgrObserverInfo mmoi;
    TsLength len;
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(mgr);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callback);

    mmoi.oi.observer = observer;
    mmoi.oi.callback = callback;
    mmoi.priority = observerPriority;

    len = TsDynamicArray_length(&mgr->observers);

    if (len == 0)
    {
        /* first one - just insert it */
        TS_SET_MEMSTR(NULL, "TsMemMgr_registerObserver (grow observers array)");
        if (-1 == TsDynamicArray_append(&mgr->observers, &mmoi))
        {
            return (TS_ERR);
        }
    }
    else
    {
        /* there can be only one observer that has priority of either first or last */
        if ((observerPriority == TS_OBSERVER_PRIORITY_FIRST) || (observerPriority == TS_OBSERVER_PRIORITY_LAST))
        {
            i = TsDynamicArray_findIndex(&mgr->observers, &mmoi);
            if (i != -1)
            {
                return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
            }
        }

        for (i = 0; i < len; i++)
        {
            TsMemMgrObserverInfo *mmoi2;

            mmoi2 = TsDynamicArray_element(&mgr->observers, i);

            if ((mmoi2 != NULL) && (mmoi2->priority > observerPriority))
                break;
        }

        if (i == len)
        {
            if (-1 == TsDynamicArray_append(&mgr->observers, &mmoi))
            {
                return (TS_ERR);
            }
        }
        else
        {
            if (-1 == TsDynamicArray_insertBefore(&mgr->observers, &mmoi, i))
            {
                return (TS_ERR);
            }
        }
    }

    mgr->observerCount++;

    return (TS_OK);
}

TsResult
TsMemMgr_unregisterObserver(TsMemMgr *mgr, TS_CONST void *observer)
{
    TsLength len;
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(mgr);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);

    len = TsDynamicArray_length(&mgr->observers);

    for (i = 0; i < len; i++)
    {
        TsMemMgrObserverInfo *mmoi;

        mmoi = TsDynamicArray_element(&mgr->observers, i);

        if ((mmoi != NULL) && (mmoi->oi.observer == observer))
        {
            mgr->observerCount--;

            TsDynamicArray_remove(&mgr->observers, i);

            return (TS_OK);
        }
    }

    /* Did not find matching observer */
    return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
}

TsExternalUserData *
TsMemMgr_getExternalUserdata(TsMemMgr *mgr)
{
    TS_RETURN_EXTERNAL_USERDATA(mgr);
}

#ifndef TS_MEM_FILE_AND_LINE_INFO

/* Standard versions of the memory routines */

void *
TsMemMgr_mallocAux(TsMemMgr *mgr, TsUInt32 size)
{
    if (mgr == NULL)
    {
        void *ptr;
        ptr = TS_MALLOC(size);
        TS_TRACE_MALLOC(mgr, size, ptr, NULL, 0);
        return(ptr);
    }
    else
    {
#ifdef TS_INT_MEM

        void *newPtr;

        newPtr = __ts_malloc(mgr, (TsUInt32)size);

        if (newPtr == NULL)
        {
            if (getSomeBack(mgr))
            {
                newPtr = __ts_malloc(mgr, (TsUInt32)size);
            }
        }

        return newPtr;
#else
        TsResult result;
        TS_MEMPTR *ptrObj;

        size += sizeof(TS_MEMPTR);
        if (size == sizeof(TS_MEMPTR))
            size += sizeof(void *);

        result = checkHeapSizeAndRecoverMemory(mgr, size);
        if (TS_IS_ERROR(result))
        {
            TS_PRINTF_DEBUG(("returning NULL from TsMemMgr_malloc\n"));
            return (NULL);
        }

        ptrObj = (TS_MEMPTR *)TS_MALLOC(size);
        TS_TRACE_MALLOC(mgr, size, ptrObj, NULL, 0);
        if (ptrObj == NULL)
            return (NULL);

        ptrObj->size = size;
        mgr->allocated += size;

        /*lint -e{810} suppress "Arithmetic modification of custodial pointer 'ptrObj'" */
        return (void *) ++ptrObj;
#endif
    }
}

void *
TsMemMgr_callocAux(TsMemMgr *mgr, TsUInt32 num, TsUInt32 size)
{
    if (mgr == NULL)
    {
        void *ptr;
        ptr = TS_CALLOC(num, size);
        TS_TRACE_MALLOC(mgr, num*size, ptr, NULL, 0);
        return(ptr);
    }
    else
    {
#ifdef TS_INT_MEM

        void *ptr;

        ptr = __ts_malloc(mgr, (TsUInt32)(num*size));
        
        if (ptr == NULL)
        {
            if (getSomeBack(mgr))
            {
                ptr = __ts_malloc(mgr, (TsUInt32)(num*size));
            }
        }
        if (ptr != NULL)
        {
            TS_MEMSET(ptr, 0, num*size);
        }

        return (ptr);

#else

        TsResult result;
        TsUInt32 sizeOfHeader, amount;
        TS_MEMPTR *ptrObj;

        sizeOfHeader = sizeof(TS_MEMPTR);

        amount = num*size;
        amount += sizeOfHeader;
        if (amount == sizeof(TS_MEMPTR))
            amount += sizeof(void *);

        result = checkHeapSizeAndRecoverMemory(mgr, amount);
        if (TS_IS_ERROR(result))
        {
            TS_PRINTF_DEBUG(("returning NULL from TsMemMgr_calloc\n"));
            return (NULL);
        }

        ptrObj = (TS_MEMPTR *)TS_CALLOC(1, amount);
        TS_TRACE_MALLOC(mgr, amount, ptrObj, NULL, 0);
        if (ptrObj == NULL)
            return (NULL);

        ptrObj->size = amount;
        mgr->allocated += amount;

        /*lint -e{810} suppress "Arithmetic modification of custodial pointer 'ptrObj'" */
        return (void *) ++ptrObj;

#endif
    }
}

void *
TsMemMgr_reallocAux(TsMemMgr *mgr, void *ptr, TsUInt32 size)
{
    if (mgr == NULL)
    {
        void *newPtr, *oldPtr;
        oldPtr = ptr;
        TS_UNUSED_PARAMETER(oldPtr);
        newPtr = TS_REALLOC(ptr, size); /* Note: Klocwork reports 'Inconsistent Freeing of Memory' here.
                                           In this branch, where a memory manager is not used, 'ptr' _is_
                                           freed, whereas when a memory manager is used, pointer math is
                                           done on the passed in pointer prior to the realloc, which
                                           causes the KW message. */
        TS_TRACE_REALLOC(mgr, oldPtr, newPtr, size, NULL, 0);

        return(newPtr);
    }
    else
    {
#ifdef TS_INT_MEM

        void *newPtr;

        newPtr = __ts_realloc(mgr, ptr, (TsUInt32)size);
        if (newPtr == NULL)
        {
            if (getSomeBack(mgr))
            {
                newPtr = __ts_realloc(mgr, ptr, (TsUInt32)size);
            }
        }
        return (newPtr);

#else

        TsResult result;
        void *oldPtr;
        TS_MEMPTR *ptrObj, *newPtrObj;
        TsUInt32 currSize, expansion;

        ptrObj = (TS_MEMPTR *)ptr;
        if (ptrObj != NULL)
            ptrObj--;

        oldPtr = ptrObj;
        TS_UNUSED_PARAMETER(oldPtr);

        currSize = ((ptrObj == NULL) ? 0 : ptrObj->size);

        expansion = MAX(0, ((TsInt32)size - (TsInt32)currSize));

        result = checkHeapSizeAndRecoverMemory(mgr, expansion);
        if (TS_IS_ERROR(result))
        {
            TS_PRINTF_DEBUG(("returning NULL from TsMemMgr_realloc\n"));
            return (NULL);
        }

        size += sizeof(TS_MEMPTR);
        if (size == sizeof(TS_MEMPTR))
            size += sizeof(void *);

        /* Note: Klocwork reports 'Freeing Unallocated Memory (pointer arithmetic) - possible'
                 here. This is due to the way that this code operates which is that the size of the
                 allocation is stored at the actual pointer returned from the system allocation
                 function and the client is returned that pointer+1. */
        newPtrObj = (TS_MEMPTR *)TS_REALLOC(ptrObj, size);
        TS_TRACE_REALLOC(mgr, oldPtr, newPtrObj, size, NULL, 0);
        if (newPtrObj == NULL)
            return (NULL);

        newPtrObj->size = size;
        mgr->allocated -= currSize;
        mgr->allocated += size;

        /*lint -e{810} suppress "Arithmetic modification of custodial pointer 'newPtrObj'" */
        return (void *) ++newPtrObj;

#endif
    }
}

void
TsMemMgr_freeAux(TsMemMgr *mgr, void *ptr)
{
    if (ptr == NULL) return;

    if (mgr == NULL)
    {
        TS_TRACE_FREE(mgr, ptr, 0, NULL, 0);
        TS_FREE(ptr);    /* Note: Klocwork reports 'Inconsistent Freeing of Memory' here.
                            In this branch, where a memory manager is not used, 'ptr' _is_
                            freed, whereas when a memory manager is used, pointer math is
                            done on the passed in pointer prior to the free, which causes
                            the KW message. */
    }
    else
    {

#ifdef TS_INT_MEM

        TsResult result;

        mgr->freeCalled = TRUE;

        result = __ts_free(mgr, ptr);
        if (result != TS_OK)
        {
            TS_PRINTF(("__ts_free() returned an error!\n"));
        }

#else

        TS_MEMPTR *ptrObj;

        ptrObj = (TS_MEMPTR *)ptr-1;

        TS_TRACE_FREE(mgr, ptrObj, ptrObj->size, NULL, 0);
        mgr->allocated -= ptrObj->size;
        /*lint -e{424} "Inappropriate deallocation (free) for 'modified' data" */
        TS_FREE(ptrObj);    /* Note: Klocwork reports 'Freeing Unallocated Memory (pointer arithmetic)' here.
                                     This is due to the way that this code operates which is that the size of the
                                     allocation is stored at the actual pointer returned from the system allocation
                                     function and the client is returned that pointer+1. */

#endif
    }
}

#else

/*
 * Version of memory routines that take the file and line number. These exist
 * only when the TS_MEM_FILE_AND_LINE_INFO configuration option is defined.
 */

void *
TsMemMgr_mallocAux(TsMemMgr *mgr, TsUInt32 size, TS_CONST char * TS_CONST file, int line)
{
    TS_UNUSED_PARAMETER(file);
    TS_UNUSED_PARAMETER(line);

    if (mgr == NULL)
    {
        void *ptr;
        ptr = TS_MALLOC_DEBUG(size, file, line);
        TS_TRACE_MALLOC(mgr, size, ptr, file, line);
        return(ptr);
    }
    else
    {
        TsResult result;
        TS_MEMPTR *ptrObj;

        size += sizeof(TS_MEMPTR);
        if (size == sizeof(TS_MEMPTR))
            size += sizeof(void *);

        result = checkHeapSizeAndRecoverMemory(mgr, size);
        if (TS_IS_ERROR(result))
        {
            TS_PRINTF_DEBUG(("returning NULL from TsMemMgr_malloc\n"));
            return (NULL);
        }

        ptrObj = (TS_MEMPTR *)TS_MALLOC_DEBUG(size, file, line);
        TS_TRACE_MALLOC(mgr, size, ptrObj, file, line);

        if (ptrObj == NULL)
            return (NULL);

        ptrObj->size = size;
        mgr->allocated += size;

        return (void *) ++ptrObj;
    }
}

void *
TsMemMgr_callocAux(TsMemMgr *mgr, TsUInt32 num, TsUInt32 size, TS_CONST char * TS_CONST file, int line)
{
    TS_UNUSED_PARAMETER(file);
    TS_UNUSED_PARAMETER(line);

    if (mgr == NULL)
    {
        void *ptr;
        ptr = TS_CALLOC_DEBUG(num, size, file, line);
        TS_TRACE_MALLOC(mgr, num*size, ptr, file, line);
        return(ptr);
    }
    else
    {
        TsResult result;
        TsUInt32 sizeOfHeader, amount;
        TS_MEMPTR *ptrObj;

        sizeOfHeader = sizeof(TS_MEMPTR);

        amount = num*size;
        amount += sizeOfHeader;
        if (amount == sizeof(TS_MEMPTR))
            amount += sizeof(void *);

        result = checkHeapSizeAndRecoverMemory(mgr, amount);
        if (TS_IS_ERROR(result))
        {
            TS_PRINTF_DEBUG(("returning NULL from TsMemMgr_calloc\n"));
            return (NULL);
        }

        ptrObj = (TS_MEMPTR *)TS_CALLOC_DEBUG(1, amount, file, line);
        TS_TRACE_MALLOC(mgr, amount, ptrObj, file, line);
        if (ptrObj == NULL)
            return (NULL);

        ptrObj->size = amount;
        mgr->allocated += amount;

        return (void *) ++ptrObj;
    }
}

void *
TsMemMgr_reallocAux(TsMemMgr *mgr, void *ptr, TsUInt32 size, TS_CONST char * TS_CONST file, int line)
{
    TS_UNUSED_PARAMETER(file);
    TS_UNUSED_PARAMETER(line);

    if (mgr == NULL)
    {
        void *newPtr, *oldPtr;
        oldPtr = ptr;
        newPtr = TS_REALLOC_DEBUG(ptr, size, file, line);
        TS_TRACE_REALLOC(mgr, oldPtr, newPtr, size, file, line);
        return(newPtr);
    }
    else
    {
        TsResult result;
        void *oldPtr;
        TS_MEMPTR *ptrObj, *newPtrObj;
        TsUInt32 currSize, expansion;

        ptrObj = (TS_MEMPTR *)ptr;
        if (ptrObj != NULL)
            ptrObj--;

        oldPtr = ptrObj;

        currSize = ((ptrObj == NULL) ? 0 : ptrObj->size);

        expansion = MAX(0, ((TsInt32)size - (TsInt32)currSize));

        result = checkHeapSizeAndRecoverMemory(mgr, expansion);
        if (TS_IS_ERROR(result))
        {
            TS_PRINTF_DEBUG(("returning NULL from TsMemMgr_realloc\n"));
            return (NULL);
        }

        size += sizeof(TS_MEMPTR);
        if (size == sizeof(TS_MEMPTR))
            size += sizeof(void *);

        newPtrObj = (TS_MEMPTR *)TS_REALLOC_DEBUG(ptrObj, size, file, line);
        TS_TRACE_REALLOC(mgr, oldPtr, newPtrObj, size, file, line);
        if (newPtrObj == NULL)
            return (NULL);

        newPtrObj->size = size;
        mgr->allocated -= currSize;
        mgr->allocated += size;

        return (void *) ++newPtrObj;
    }
}

void
TsMemMgr_freeAux(TsMemMgr *mgr, void *ptr, TS_CONST char * TS_CONST file, int line)
{
    TS_UNUSED_PARAMETER(file);
    TS_UNUSED_PARAMETER(line);

    if (ptr == NULL) return;

    if (mgr == NULL)
    {
        TS_TRACE_FREE(mgr, ptr, 0, file, line);
        TS_FREE_DEBUG(ptr, file, line);
    }
    else
    {
        TS_MEMPTR *ptrObj;

        ptrObj = (TS_MEMPTR *)ptr-1;

        TS_TRACE_FREE(mgr, ptrObj, ptrObj->size, file, line);
        mgr->allocated -= ptrObj->size;
        TS_FREE_DEBUG(ptrObj, file, line);
    }
}

#endif


TsResult
TsMemMgr_setHeapSize(TsMemMgr *mgr, TsUInt32 newHeapSize)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(mgr);

    if (newHeapSize < TS_MINIMUM_ALLOWED_HEAP_SIZE)
        return (TS_ERR_RESIZE_FAIL);

    if ((newHeapSize >= mgr->heapSize) || (mgr->allocated < newHeapSize))
    {
        mgr->heapSize = newHeapSize;
    }
    else
    {
        /* we need to try to recover some memory */
        if (mgr->allocated > newHeapSize)
        {
            TsMemMgrMessageData md;

            md.freeMaximumPossible = FALSE;
            md.bytesNeeded = mgr->allocated - newHeapSize;
            md.sender = (void *)mgr;
            md.senderID = 0;
            md.senderTag = TsTag_memMgrResize;

            TsMemMgr_sendMessage(mgr, TS_EVENT_MEMMGR_HEAP_RESIZE, &md);

            if (mgr->allocated <= newHeapSize)
            {
                mgr->heapSize = newHeapSize;
            }
            else
            {
                return (TS_ERR_RESIZE_FAIL);
            }
        }
    }

    return (TS_OK);
}

TsUInt32
TsMemMgr_getHeapSize(TS_CONST TsMemMgr *mgr)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(mgr, 0);

    return mgr->heapSize;
}

TsUInt32
TsMemMgr_getHeapUsed(TS_CONST TsMemMgr *mgr)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(mgr, 0);

    return mgr->allocated;
}

TsResult
TsMemMgr_reduce(TsMemMgr *mgr, TsMemMgrMessageData *md)
{
    TsUInt32 init;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(mgr);

    init = mgr->allocated;

    if (md == NULL)
    {
        /* Free as much memory as possible */
        TsMemMgrMessageData maxMd;

        maxMd.bytesNeeded = 0;
        maxMd.freeMaximumPossible = TRUE;
        maxMd.senderTag = TsTag_memMgrReduce;
        maxMd.senderID = 0;
        maxMd.sender = (void *)mgr;
        TsMemMgr_sendMessage(mgr, TS_EVENT_MEMMGR_HEAP_REDUCE, &maxMd);

        if (mgr->allocated < init)
            return (TS_OK);
    }
    else
    {
        /* pass on the passed in message data */
        TsMemMgr_sendMessage(mgr, TS_EVENT_MEMMGR_HEAP_REDUCE, md);

        if (md->freeMaximumPossible)
        {
            if (mgr->allocated < init)
                return (TS_OK);
        }
        else
        {
            if (init - mgr->allocated > md->bytesNeeded)
                return (TS_OK);
        }
    }

    return (TS_ERR_RESIZE_FAIL); /* we weren't able to free anything/enough */
}


#ifdef TS_MEM_TRACING
/*****************************************************************************
 *
 * Debugging functions that print out information about memory operations.
 */


/* The char* globals below exist for the case where a memory manager object
   is not being used (mgr = NULL); in which case the string message associated
   with the allocation/deallocation is stored in the globals. The gWroteHeader
   is just a flag that indicates whether a column header row has been written.
 */
#ifdef TS_WRITABLE_STATICS_ALLOWED
char *gMemStr = "";
char *gTempStr = "";
TsBool gWroteHeader = FALSE;
#define SET_STR(a,b) (a = b)
#else
TS_CONST char *gMemStr = "Memory operation";
TS_CONST char *gTempStr = "";
#define SET_STR(a,b)
#endif


static void
TsMemMgr_traceMalloc(TsMemMgr *mgr, TsUInt32 size, void *ptr, TS_CONST char * TS_CONST file, int line)
{
    char *strToPrint;

    if (gWroteHeader == FALSE)
    {
        TS_PRINTF(("function\told ptr\tptr\t# bytes\tcomment\tmem mgr\tfile\tline\n"));
        gWroteHeader = TRUE;
    }

    strToPrint = ((mgr == NULL) ? (char *)gMemStr : mgr->memStr);

    if (*strToPrint == 0)
        strToPrint = (char *)"***";

    TS_PRINTF(("MALLOC\t\t%p\t%8u\t%s\t%p\t%p\t%8d\n", ptr, size, strToPrint, mgr, file, line));
}

static void
TsMemMgr_traceRealloc(TsMemMgr *mgr, void *oldPtr, void *ptr, TsUInt32 size, TS_CONST char * TS_CONST file, int line)
{
    char *strToPrint;

    strToPrint = ((mgr == NULL) ? (char *)gMemStr : mgr->memStr);

    if (*strToPrint == 0)
        strToPrint = (char *)"***";

    if (oldPtr == NULL)
    {
        TS_PRINTF(("REALLOC\t00000000\t%p\t%8u\t%s\t%p\t%p\t%8d\n", ptr, size, strToPrint, mgr, file, line));
    }
    else
    {
        TS_PRINTF(("REALLOC\t%p\t%p\t%8u\t%s\t%p\t%p\t%8d\n", oldPtr, ptr, size, strToPrint, mgr, file, line));
    }
}

static void
TsMemMgr_traceFree(TsMemMgr *mgr, void *ptr, TsUInt32 size, TS_CONST char * TS_CONST file, int line)
{
    char *strToPrint;

    strToPrint = ((mgr == NULL) ? (char *)gMemStr : mgr->memStr);

    if (*strToPrint == 0)
        strToPrint = (char *)"***";

    TS_PRINTF(("FREE\t\t%p\t%8u\t%s\t%p\t%p\t%8d\n", ptr, size, strToPrint, mgr, file, line));
}

void
TsMemMgr_setString(TsMemMgr *mgr, TS_CONST char *str)
{
    if (mgr == NULL)
        SET_STR(gMemStr, (char *)str);
    else
        mgr->memStr = (char *)str;
}

void
TsMemMgr_clearString(TsMemMgr *mgr)
{
    if (mgr == NULL)
        SET_STR(gMemStr, (char *)"");
    else
        mgr->memStr = (char *)"";
}

void
TsMemMgr_storeString(TsMemMgr *mgr)
{
    if (mgr != NULL)
        mgr->tempStr = mgr->memStr;
    else
        SET_STR(gTempStr, gMemStr);
}

void
TsMemMgr_restoreString(TsMemMgr *mgr)
{
    if (mgr == NULL)
        SET_STR(gMemStr, gTempStr);
    else
        mgr->memStr = mgr->tempStr;
}
#endif /* TS_MEM_TRACING */




/*****************************************************************************
 *
 * These functions are deprecated
 *
 */
void *
TsMem_calloc(TsUInt32 nmemb, TsUInt32 size)
{
    void *ptr;

    TS_SET_MEMSTR(NULL, "TsMem_calloc");
    ptr = TsMemMgr_calloc(NULL, nmemb, size);
    TS_CLEAR_MEMSTR(NULL);

    return(ptr);
}

void
TsMem_free(void *ptr)
{
    TS_SET_MEMSTR(NULL, "TsMem_free");
    TsMemMgr_free(NULL, ptr);
    TS_CLEAR_MEMSTR(NULL);
}

void *
TsMem_malloc(TsUInt32 size)
{
    void *ptr;

    TS_SET_MEMSTR(NULL, "TsMem_malloc");
    ptr = TsMemMgr_malloc(NULL, size);
    TS_CLEAR_MEMSTR(NULL);

    return(ptr);
}

void *
TsMem_realloc(void *ptr, TsUInt32 size)
{
    void *newPtr;

    TS_SET_MEMSTR(NULL, "TsMem_realloc");
    newPtr = TsMemMgr_realloc(NULL, ptr, size);
    TS_CLEAR_MEMSTR(NULL);

    return(newPtr);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
