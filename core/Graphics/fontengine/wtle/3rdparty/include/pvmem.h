/*****************************************************************************
 *
 *  pvmem.h - private internal structures of the memory manager object.
 *
 *  Copyright (C) 2008, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVMEM_H
#define PVMEM_H

#include "tsproj.h"
#include "tsmem.h"
#include "tsdynarr.h"
#include "tsintmem.h"

TS_BEGIN_HEADER

/*
 * This is needed to maintain the 'highwater mark' variable <allocated>.
 * We need to allocate some extra space to hold the size field.
 * But it can't just be a unsigned long, since this screws up alignments on
 * machines like the ALPHA which want pointers to be on 8 byte
 * boundaries.  So we use a union -- let the compiler do the math!
 */
typedef union
{
    TsULong *ptr;    /* just for alignment purposes */
    TsUInt32 size;
} TS_MEMPTR;


typedef struct TsMemMgrObserverInfo_
{
    TsInt32 priority;       /* the priority of this observer */
    TsObserverInfo oi;      /* observer info */
} TsMemMgrObserverInfo;

struct TsMemMgr_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsRefCount refCount;
    TsRefCount observerCount;

    TsDynamicArray /* <TsMemMgrObserverInfo> */ observers;

    TsUInt32 heapSize;
    TsUInt32 allocated;   /* if TS_INT_MEM this in the highwater mark, else it is how much is currently used */

#ifdef TS_INT_MEM
    /* we malloc(heapsize), then work within that lump */
    /* Why?  it keeps from fragmenting the system heap */
    _tsheap heap;
    TsResult error;
    TsBool ownHeap;
    TsBool freeCalled;
#endif /* TS_INT_MEM */

#ifdef TS_MEM_TRACING
    char *memStr;
    char *tempStr;  /* allows for one level of caching of string */
#endif /* TS_MEM_TRACING */
};

#ifdef TS_MEM_TRACING

#define TS_TRACE_MALLOC(mgr, size, ptr, file, line)             TsMemMgr_traceMalloc(mgr, size, ptr, file, line)
#define TS_TRACE_REALLOC(mgr, oldptr, newptr, size, file, line) TsMemMgr_traceRealloc(mgr, oldptr, newptr, size, file, line)
#define TS_TRACE_FREE(mgr, ptr, size, file, line)               TsMemMgr_traceFree(mgr, ptr, size, file, line)

#else

#define TS_TRACE_MALLOC(mgr, size, ptr, file, line)
#define TS_TRACE_REALLOC(mgr, oldptr, newptr, size, file, line)
#define TS_TRACE_FREE(mgr, ptr, size, file, line)

#endif


TS_END_HEADER

#endif /* PVMEM_H */
