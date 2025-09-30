/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#include "memman_api.h"
#include "mock_defs.h"

#define ACTION_SUCCEED          0U
#define ACTION_FAIL             1U
#define ACTION_PASS_THROUGH     2U

#define DUMMY_DATA_SIZE         0x40000

static uint32_t f_call_to_fail = MOCK_PASS_THROUGH;

static uint8_t                          f_dummy_data[ DUMMY_DATA_SIZE ];
static MEMMAN_API_Handle                f_dummy_memman_handle;
static MEMMAN_API_MemoryPoolHandle*     f_dummy_memory_pool_handle_ptr = (MEMMAN_API_MemoryPoolHandle*)f_dummy_data;
static MEMMAN_API_Allocator*            f_dummy_allocator_ptr = (MEMMAN_API_Allocator*)f_dummy_data;

void SO_MOCK_MEMMAN_SetCallToFail(uint32_t call_to_fail)
{
    f_call_to_fail = call_to_fail;
}

static uint32_t SO_MOCK_MEMMAN_action(void)
{
    uint32_t action = ACTION_PASS_THROUGH;

    if (f_call_to_fail != MOCK_PASS_THROUGH)
    {
        if ((f_call_to_fail == 1U) || (f_call_to_fail == MOCK_ALWAYS_FAIL))
        {
            action = ACTION_FAIL;
        }
        else
        {
            action = ACTION_SUCCEED;
        }
        if ((f_call_to_fail > 0U) && (f_call_to_fail != MOCK_ALWAYS_FAIL))
        {
            f_call_to_fail--;
        }
    }
    return action;
}

SYSTEM_STATUS SO_MEMMAN_API_Init(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        status = MEMMAN_API_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = MEMMAN_API_STATUS_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = MEMMAN_API_Init();
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_MEMMAN_API_Term(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        status = MEMMAN_API_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = MEMMAN_API_STATUS_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = MEMMAN_API_Term();
        break;
    default:
        break;
    }
    return status;
}


MEMMAN_API_Handle *SO_MEMMAN_API_AllocP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size, int32_t gcollect)
{
    MEMMAN_API_Handle *handle = (MEMMAN_API_Handle*)NULL;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        handle = (MEMMAN_API_Handle*)&f_dummy_memman_handle;
        break;
    case ACTION_FAIL:
        handle = (MEMMAN_API_Handle*)NULL;
        break;
    case ACTION_PASS_THROUGH:
        handle = MEMMAN_API_AllocP(pool, size, gcollect);
        break;
    default:
        break;
    }
    return handle;
}

SYSTEM_STATUS SO_MEMMAN_API_FreeP(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Handle *handle)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        status = MEMMAN_API_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = MEMMAN_API_STATUS_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = MEMMAN_API_FreeP(pool, handle);
        break;
    default:
        break;
    }
    return status;
}

int32_t SO_MEMMAN_API_LockP(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Handle *handle, int32_t lockIt)
{
    int32_t rtn = -1;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        MEMMAN_API_OBJECT_OF(handle) = f_dummy_data;
        rtn = 0;
        break;
    case ACTION_FAIL:
        rtn = -1;
        break;
    case ACTION_PASS_THROUGH:
        rtn = MEMMAN_API_LockP(pool, handle, lockIt);
        break;
    default:
        break;
    }
    return rtn;
}

int32_t SO_MEMMAN_API_HandleBlockIsValidP(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Handle *handle)
{
    int32_t rtn = -1;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        rtn = 0;
        break;
    case ACTION_FAIL:
        rtn = -1;
        break;
    case ACTION_PASS_THROUGH:
        rtn = MEMMAN_API_HandleBlockIsValidP(pool, handle);
        break;
    default:
        break;
    }
    return rtn;
}

SYSTEM_STATUS SO_MEMMAN_API_MemoryPoolCreateP(MEMMAN_API_MemoryPoolHandle **pool, char *name, uint32_t flags, void *baseAddr, uint32_t initialSize, uint32_t chunkSize, uint32_t maxSize)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        *pool = f_dummy_memory_pool_handle_ptr;
        status = MEMMAN_API_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = MEMMAN_API_STATUS_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = MEMMAN_API_MemoryPoolCreateP(pool, name, flags, baseAddr, initialSize, chunkSize, maxSize);
        break;
    default:
        break;
    }
    return status;
}

MEMMAN_API_Allocator *SO_MEMMAN_API_CreateAllocatorP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t elemSize, uint32_t elemNumber, uint32_t numberIncrement)
{
    MEMMAN_API_Allocator *allocator = (MEMMAN_API_Allocator*)NULL;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        allocator = (MEMMAN_API_Allocator*)f_dummy_allocator_ptr;
        break;
    case ACTION_FAIL:
        allocator = (MEMMAN_API_Allocator*)NULL;
        break;
    case ACTION_PASS_THROUGH:
        allocator = MEMMAN_API_CreateAllocatorP(pool, elemSize, elemNumber, numberIncrement);
        break;
    default:
        break;
    }
    return allocator;
}

SYSTEM_STATUS SO_MEMMAN_API_SetHandleAllocatorP(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Allocator *handleAllocator)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        status = MEMMAN_API_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = MEMMAN_API_STATUS_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = MEMMAN_API_SetHandleAllocatorP(pool, handleAllocator);
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_MEMMAN_API_DestroyAllocatorP(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Allocator *theAllocator)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        status = MEMMAN_API_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = MEMMAN_API_STATUS_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = MEMMAN_API_DestroyAllocatorP(pool, theAllocator);
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_MEMMAN_API_MemoryPoolDestroyP(MEMMAN_API_MemoryPoolHandle *pool)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        status = MEMMAN_API_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = MEMMAN_API_STATUS_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = MEMMAN_API_MemoryPoolDestroyP(pool);
        break;
    default:
        break;
    }
    return status;
}

uint32_t SO_MEMMAN_API_GetMemorySizeP(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_MemInfo infoType)
{
    uint32_t rtn = 0U;
    switch(SO_MOCK_MEMMAN_action())
    {
    case ACTION_SUCCEED:
        rtn = 100U;
        break;
    case ACTION_FAIL:
        rtn = 0U;
        break;
    case ACTION_PASS_THROUGH:
        rtn = MEMMAN_API_GetMemorySizeP(pool, infoType);
        break;
    default:
        break;
    }
    return rtn;
}
