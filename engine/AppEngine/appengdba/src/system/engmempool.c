/******************************************************************************
 *
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************

 *! \file engine_mempool.c
 *  \brief The Client Engine componenet sytem resource file
 *
 *  This module is responsible for the resource initalisation of the application
 *  Engines like Java, Html... Also it inits the common modules
 *
 *  \author SatishA
 ******************************************************************************/
/* System common headers */
#include "type.h"

/* Middleware specefic headers */
#include "apitype.h"

/* project include files */
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_common.h"

#include "engmempool.h"

#if (defined _DEBUG  || defined WIN32)
#define ENG_MEMPOOL_DBG(params)
#define ENG_MEMPOOL_ERROR_DBG(params)
#else
#define ENG_MEMPOOL_DBG(params)
#define ENG_MEMPOOL_ERROR_DBG(params)
#endif

 /* Defines the name for the configuration section in the config file */
#define MWP_CONFIG_SECTION_CLT_MEMORY_POOL      ("MWP_CLIENT_MEMORY")
/** Defines the maximum lenght for the pool name*/
#define MHC_MEMMAN_MAX_POOL_NAME_LENGTH             64U

/* NOTE: pool name should be less then 64 characters */
#define MWP_MEMORY_POOL_DEFAULT_NAME            ("ENGINE_CLIENT_MEMORY_POOL")
/* flags, reserved for future use */
#define MWP_MEMORY_POOL_DEFAULT_FLAGS           (0u)
/* Default pool size is 1MB */
#define MWP_MEMORY_POOL_DEFAULT_INITIAL_SIZE    (1024u*1024u)
/* Default Chunk size is 128K */
#define MWP_MEMORY_POOL_DEFAULT_CHUNK_SIZE      (128u*1024u)

/* Contain the config params for a memory pool */
typedef struct _ENG_MEMORY_POOL_PARAMS
{
    char    *pool_name;
    uint32_t flags;
    uint32_t initialSize;
    uint32_t chunkSize;
    uint32_t maxBookings;
} ENG_MEMORY_POOL_PARAMS;

/* MHC memory pool variables */
static MEMMAN_API_MemoryPoolHandle* f_engine_memorypool_handle = NULL;

static STATUS ReadDefaultMemoryParams(ENG_MEMORY_POOL_PARAMS *default_pool_params);


/*******************************************************************************
 *
 *  Function Name : ENGMEMPOOL_Init
 *  Description   : Method for initalization of Engine memory pool registred with MemMan
 *                  called only in start up.
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ENGMEMPOOL_Init(void)
{
    SYSTEM_STATUS stat = MEMMAN_API_STATUS_FAILURE;
    ENG_MEMORY_POOL_PARAMS default_pool_params = {0};
    char pool_name_buffer[MHC_MEMMAN_MAX_POOL_NAME_LENGTH + 1U] = {0};

    default_pool_params.pool_name = pool_name_buffer;

    /* 1. Read the Memory params from vrm config file
     * 2. create memory pool
     */
    if (OK == ReadDefaultMemoryParams(&default_pool_params))
    {
        stat = MEMMAN_API_MemoryPoolCreateP(&f_engine_memorypool_handle,
            default_pool_params.pool_name, default_pool_params.flags,
            NULL /* use the default memory space */, default_pool_params.initialSize,
            default_pool_params.chunkSize, MEMMAN_API_MEMORY_POOL_NO_LIMIT);
    }

    if (SYSTEM_STATUS_IS_OK(stat))
    {
        ENG_MEMPOOL_DBG(("Succefuly created memory pool [%s] flags: 0x%x, initialSize: %d, chunkSize: %d",
            default_pool_params.pool_name, default_pool_params.flags, default_pool_params.initialSize,
            default_pool_params.chunkSize));
    }
    else
    {
        ENG_MEMPOOL_ERROR_DBG(("Fail create memory pool for %s", pool_name_buffer));
    }
}

/*******************************************************************************
 *
 *  Function Name : ENGMEMPOOL_Malloc
 *  Description   : Method allocates the memory from Engine pool registred with MemMan
 *
 *  Parameters    : IN: size In Bytes for memory allocation
 *  Changes       :
 *  Returns       : OK On success - Pointer for the memory allocated.
 *
 ******************************************************************************/
void *ENGMEMPOOL_Malloc(ULONG size)
{
    return MEMMAN_API_AllocStaticP(f_engine_memorypool_handle, size);
}

/*******************************************************************************
 *
 *  Function Name : ENGMEMPOOL_Free
 *  Description   : Method Frees the memory from Engine pool registred with MemMan
 *
 *  Parameters    : IN: ptr Pointer for the memory to be freed.
 *  Changes       :
 *  Returns       : SYSTEMITC_OK On success and ERROR On failure.
 *
 ******************************************************************************/
SYSTEM_STATUS ENGMEMPOOL_Free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_engine_memorypool_handle, ptr);
}

/*******************************************************************************
 *
 *  Function Name : ReadDefaultMemoryParams
 *  Description   : This method used to read the default memory params
 *
 *  Parameters    : OUT: default pool values.
 *  Changes       :
 *  Returns       : OK On success. ERROR On failure.
 *
 ******************************************************************************/
static STATUS ReadDefaultMemoryParams(ENG_MEMORY_POOL_PARAMS *default_pool_params)
{
    /* This can be enhanced by taking this vlaues from Project configuration file */
    default_pool_params->flags          = MWP_MEMORY_POOL_DEFAULT_FLAGS;;
    default_pool_params->pool_name      = MWP_MEMORY_POOL_DEFAULT_NAME;
    default_pool_params->initialSize    = MWP_MEMORY_POOL_DEFAULT_INITIAL_SIZE;
    default_pool_params->chunkSize      = MWP_MEMORY_POOL_DEFAULT_CHUNK_SIZE;

    return OK;
}

