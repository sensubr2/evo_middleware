/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    memory leak detection etc. in UMS.

*************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <stdbool.h>
#include <pthread.h>

#include "memman_api.h"
#include "memwatch.h"

#include "memwatch_memman_fake.h"

static volatile bool fakeMEMMANInit = false;

int fakeMEMMAN_API_MemoryInit(void)
{
    fakeMEMMANInit = true;
    return (int)MEMMAN_API_STATUS_OK;
}


void *fakeMEMMAN_API_AllocStatic(size_t size, const char* file, int line)
{
    if (fakeMEMMANInit == false)
    {
        return NULL;
    }
    else
    {
        return mwMalloc(size, file, line);
    }
}

void *fakeMEMMAN_API_CallocStatic(size_t nelem, size_t elsize,
                                  const char* file, int line)
{
    if (fakeMEMMANInit == false)
    {
        return NULL;
    }
    else
    {
        return mwCalloc(nelem, elsize, file, line);
    }
}

void *fakeMEMMAN_API_ReallocStatic(void *p, size_t size,
                                   const char* file, int line)
{
    if (fakeMEMMANInit == false)
    {
        return NULL;
    }
    else
    {
        return mwRealloc(p, size, file, line);
    }
}

int fakeMEMMAN_API_FreeStatic(void *p, const char* file, int line)
{
    if (fakeMEMMANInit == false)
    {
        return (int)MEMMAN_API_STATUS_UNINITIALIZED;
    }
    else
    {
        mwFree(p, file, line);
    }
    return (int)MEMMAN_API_STATUS_OK;
}


/****************************************************************************************/
/************************************ STATIC POOL FAKE **********************************/
/****************************************************************************************/
#define FMM_UNUSED -1
#define MEMWATCH_MEMMAN_FAKE_NUM_POOLS  10

int memoryPoolIDVector[MEMWATCH_MEMMAN_FAKE_NUM_POOLS] =
{
    FMM_UNUSED, FMM_UNUSED, FMM_UNUSED, FMM_UNUSED, FMM_UNUSED,
    FMM_UNUSED, FMM_UNUSED, FMM_UNUSED, FMM_UNUSED, FMM_UNUSED
};

pthread_mutex_t memoryPoolVectorMutex = PTHREAD_MUTEX_INITIALIZER;

static int get_mem_pool(int pool)
{
    int i;

    for (i = 0; i < MEMWATCH_MEMMAN_FAKE_NUM_POOLS; i++)
    {
        if (memoryPoolIDVector[i] == pool)
        {
            break;
        }
    }

    return i;
}

int fakeMEMMAN_API_MemoryPoolCreateP(void** pPool)
{
    int i;
    int ret = (int)MEMMAN_API_STATUS_OK;

    pthread_mutex_lock(&memoryPoolVectorMutex);

    /* Find a free memory pool */
    i = get_mem_pool(FMM_UNUSED);

    if (i >= MEMWATCH_MEMMAN_FAKE_NUM_POOLS)
    {
        ret = (int)MEMMAN_API_STATUS_FAILURE;
    }
    else
    {
        memoryPoolIDVector[i] = i + 1;
        *pPool = (void*) memoryPoolIDVector[i];
    }

    pthread_mutex_unlock(&memoryPoolVectorMutex);

    return ret;
}


int fakeMEMMAN_API_MemoryPoolDestroyP(void* pool)
{
    int i;
    int ret = (int)MEMMAN_API_STATUS_OK;

    pthread_mutex_lock(&memoryPoolVectorMutex);

    i = get_mem_pool((int) pool);

    if (i >= MEMWATCH_MEMMAN_FAKE_NUM_POOLS)
    {
        ret = (int)MEMMAN_API_STATUS_FAILURE;
    }
    else
    {
        memoryPoolIDVector[i] = FMM_UNUSED;
    }

    pthread_mutex_unlock(&memoryPoolVectorMutex);

    return ret;
}

void *fakeMEMMAN_API_AllocStaticP(void* pool, size_t size, const char* file, int line)
{
    int i;
    void* ret;

    /* check whether the pool is initialised or not */
    pthread_mutex_lock(&memoryPoolVectorMutex);

    /* find the memory pool */
    i = get_mem_pool((int) pool);

    if (i == MEMWATCH_MEMMAN_FAKE_NUM_POOLS)
    {
        ret = NULL;
    }
    else
    {
        ret = mwMalloc(size, file, line);
    }

    pthread_mutex_unlock(&memoryPoolVectorMutex);

    return ret;
}

void *fakeMEMMAN_API_CallocStaticP(void* pool, size_t nelems, size_t elsize,
                                   const char* file, int line)
{
    int i;
    void* ret;

    /* check whether the pool is initialised or not */
    pthread_mutex_lock(&memoryPoolVectorMutex);

    /* find the memory pool */
    i = get_mem_pool((int) pool);

    if (i == MEMWATCH_MEMMAN_FAKE_NUM_POOLS)
    {
        ret = NULL;
    }
    else
    {
        ret = mwCalloc(nelems, elsize, file, line);
    }

    pthread_mutex_unlock(&memoryPoolVectorMutex);

    return ret;
}

void *fakeMEMMAN_API_ReallocStaticP(void* pool, void *p, size_t size,
                                    const char* file, int line)
{
    int i;
    void* ret;

    /* check whether the pool is initialised or not */
    pthread_mutex_lock(&memoryPoolVectorMutex);

    /* find the memory pool */
    i = get_mem_pool((int) pool);

    if (i == MEMWATCH_MEMMAN_FAKE_NUM_POOLS)
    {
        ret = NULL;
    }
    else
    {
        ret = mwRealloc(p, size, file, line);
    }

    pthread_mutex_unlock(&memoryPoolVectorMutex);

    return ret;
}

int fakeMEMMAN_API_FreeStaticP(void* pool, void *p, const char* file, int line)
{
    int i;
    int ret = (int)MEMMAN_API_STATUS_OK;

    /* check whether the pool is initialised or not */
    pthread_mutex_lock(&memoryPoolVectorMutex);

    /* find the memory pool */
    i = get_mem_pool((int) pool);

    if (i == MEMWATCH_MEMMAN_FAKE_NUM_POOLS)
    {
        ret = MEMMAN_API_STATUS_FAILURE;
    }
    else
    {
        mwFree(p, file, line);
    }

    pthread_mutex_unlock(&memoryPoolVectorMutex);

    return ret;
}
