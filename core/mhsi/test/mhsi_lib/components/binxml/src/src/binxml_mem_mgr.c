/*******************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name                : BinXML
*  Task/Module Name            : BinXML Interface
*  File Name                   : binxml_mem_mgr.c
*  Author                      : LokeshB
*  Originated                  : 14/07/2010
*
*  Description                 : This file memory allocation functionality
*                                required to perform BinXML decode operations.
*
*******************************************************************************/
#include <stdbool.h>

#if defined(CMC_MEMAPI_DEFINED)
#include "memman.h"
#include "memman_api.h"
#include "binxml_log.h"
#endif

#include "EwDecoderInterface.h"
#include "EwDecoderMemoryManager.h"
#include "EwDecoderMemoryManagerImpl.h"

#include "binxml_api.h"
#include "binxml_internal.h"

#define BINXML_MEM_POOL_SIZE       (100 * 1024)

/*!
 *  @brief  CUSTOM client malloc function
 */
typedef void *(*CUSTOM_MALLOC_FUNCTION)(uint32_t size);

/*!
 *  @brief  CUSTOM client free function
 */
typedef void (*CUSTOM_FREE_FUNCTION)(void *ptr);

/*!
 *  @brief  Structure defining memory functions that should be overridden
 *          by client.
 */
typedef struct BINXML_DECODER_CUSTOM_MEM_APIS
{
    CUSTOM_MALLOC_FUNCTION malloc_function;
                /*!< CUSTOM client malloc function */
    CUSTOM_FREE_FUNCTION free_function;
                /*!< CUSTOM client free function */
}BINXML_DECODER_CUSTOM_MEM_APIS;


/*******************************************************************************
 *  Function Name : BINXML_API_SetCustomMemoryAPIs
 ******************************************************************************/
/*!
 * @brief           This interface is used to insist the BinXML component to
 *                  use CUSTOM malloc & free functions for any memory
 *                  allocations and de-allocations.
 *
 * @param[in]       custom_mem_apis      CUSTOM malloc & free function.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Only one memory allocator shall be initialised for all
 *                  schemas.
 *
 * @post            Decoder initialisation shall happen only after setting
 *                  custom memory API's
 *
 ******************************************************************************/
static BINXML_INT_STATUS BINXML_MEM_setCustomMemoryAPIs(
                        BINXML_DECODER_CUSTOM_MEM_APIS *custom_mem_apis)
/******************************************************************************/
{
    BINXML_INT_STATUS int_status = BINXML_INT_STATUS_NOT_OK;

    custom_mem_apis = custom_mem_apis; /* MISRA */
    do
    {
        if (custom_mem_apis == NULL)
        {
            break;
        }

        if ((custom_mem_apis->malloc_function != NULL) &&
            (custom_mem_apis->free_function != NULL))
        {
            EwDecoderSetCustomMalloc(
                (EwCustomMallocHandler)custom_mem_apis->malloc_function);
            EwDecoderSetCustomFree(
                (EwCustomFreeHandler)custom_mem_apis->free_function);
            int_status = BINXML_INT_STATUS_OK;
        }
    }while(false);

    return int_status;
}

#if defined(CMC_MEMAPI_DEFINED)

static MEMMAN_API_MemoryPoolHandle *f_binxml_mempool = NULL;

/******************************************************************************/
static void *BINXML_MEM_malloc(uint32_t size)
/******************************************************************************/
{
    void *ptr;

    BINXML_DECLARE_FUNCTION("BINXML_MEM_malloc");
    BINXML_LOG_FN_ENTRY();

    do
    {
        ptr = MEMMAN_API_AllocStaticP(f_binxml_mempool,
                                                (size + sizeof(ptr)));

        if (ptr == NULL)
        {
            break;
        }


    }while(false);

    BINXML_LOG_FN_EXIT(0);
    return (void *)ptr;
}


/******************************************************************************/
static void BINXML_MEM_free(void *ptr)
/******************************************************************************/
{

    BINXML_INT_STATUS status = BINXML_INT_STATUS_NOT_OK;

    BINXML_DECLARE_FUNCTION("BINXML_MEM_free");
    BINXML_LOG_FN_ENTRY();

    do
    {

        status = MEMMAN_API_FreeStaticP(f_binxml_mempool,ptr);
        if (MEMMAN_API_STATUS_OK != status )
        {
            BINXML_LOG_FATAL(("MEMMAN_API_LockP MEMMAN_API_UNLOCKED Failed"));
        }

    }while(false);

    BINXML_LOG_FN_EXIT(0);
}

/******************************************************************************/
BINXML_INT_STATUS BINXML_MEM_MemoryInit(void)
/******************************************************************************/
{
    BINXML_INT_STATUS status = BINXML_INT_STATUS_NOT_OK;
    BINXML_DECODER_CUSTOM_MEM_APIS custom_mem_apis;

    BINXML_DECLARE_FUNCTION("BINXML_MEM_MemoryInit");
    BINXML_LOG_FN_ENTRY();

    do
    {
        if (MEMMAN_API_STATUS_OK != MEMMAN_API_Init())
        {
            break;
        }

        if (MEMMAN_API_STATUS_OK ==
                MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                            &f_binxml_mempool,
                                            "BINXML_MEMPOOL",
                                            NULL,
                                            (uint32_t)BINXML_MEM_POOL_SIZE))
        {
            custom_mem_apis.malloc_function = BINXML_MEM_malloc;
            custom_mem_apis.free_function = BINXML_MEM_free;
            if (BINXML_INT_STATUS_OK ==
                    BINXML_MEM_setCustomMemoryAPIs(&custom_mem_apis))
            {
                status = BINXML_INT_STATUS_OK;
            }
        }
        else
        {
            BINXML_LOG_FATAL((
                "MEMMAN_API_MemoryPoolCreateFixedSizeP Failed"));
            (void)MEMMAN_API_Term();
            status = BINXML_INT_STATUS_NOT_OK;
        }
    }while(false);

    BINXML_LOG_FN_EXIT(0);
    return status;
}

/******************************************************************************/
BINXML_INT_STATUS BINXML_MEM_MemoryTerm(void)
/******************************************************************************/
{
    BINXML_INT_STATUS status = BINXML_INT_STATUS_OK;

    BINXML_DECLARE_FUNCTION("BINXML_MEM_MemoryTerm");
    BINXML_LOG_FN_ENTRY();

    do
    {
        if (NULL != f_binxml_mempool)
        {
            if (MEMMAN_API_STATUS_OK !=
                    MEMMAN_API_MemoryPoolDestroyP(f_binxml_mempool))
            {
                BINXML_LOG_FATAL((
                    "MEMMAN_API_MemoryPoolCreateFixedSizeP Failed"));
                status = BINXML_INT_STATUS_NOT_OK;
            }
            (void)MEMMAN_API_Term();
            f_binxml_mempool = NULL;
        }
        else
        {
            BINXML_LOG_FATAL((
                    "f_binxml_mempool already terminated"));
        }
    }while(false);

    BINXML_LOG_FN_EXIT(0);
    return status;
}

#else
/******************************************************************************/
BINXML_INT_STATUS BINXML_MEM_MemoryInit(void)
/******************************************************************************/
{
    BINXML_INT_STATUS status = BINXML_INT_STATUS_NOT_OK;
    BINXML_DECODER_CUSTOM_MEM_APIS custom_mem_apis;

    do
    {
        custom_mem_apis.malloc_function = (CUSTOM_MALLOC_FUNCTION)malloc;
        custom_mem_apis.free_function = (CUSTOM_FREE_FUNCTION)free;
        if (BINXML_INT_STATUS_OK ==
                BINXML_MEM_setCustomMemoryAPIs(&custom_mem_apis))
        {
            status = BINXML_INT_STATUS_OK;
        }
    }while(false);

    return status;
}

/******************************************************************************/
BINXML_INT_STATUS BINXML_MEM_MemoryTerm(void)
/******************************************************************************/
{
    return BINXML_INT_STATUS_OK;
}

#endif

