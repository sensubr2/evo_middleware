/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"

#include "hsa_api.h"
#include "hsa_int.h"
#include "hsa_mem_util.h"
#include "hsa_config_util.h"
#include "hsa_diag_util.h"

#include "memman.h"

#define MAX_MEMPOOL_NAME_LEN              (16)

static uint8_t *f_hsa_mem_pool = NULL;

static MEMMAN_API_MemoryPoolHandle *f_hsa_mem_pool_handle = NULL;


/*******************************************************************************
 *
 *  Function Name : HSA_MEM_UTIL_Init
 *  Description   : Initializes HSA memory 
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_MEM_UTIL_Init ()
{
    HSA_STRING_PARAM mem_pool = {NULL,0};
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_INVALID_PARAMETER;
    HSA_INT_STATUS status = HSA_INT_STATUS_ILLEGAL_OPERATION;
    uint32_t pool_size = 0;
    uint8_t pool_name[MAX_MEMPOOL_NAME_LEN] = {0};

    if (NULL == f_hsa_mem_pool_handle)
    {
        sys_status = MEMMAN_API_Init();

        if (MEMMAN_API_STATUS_OK == sys_status)
        {
            mem_pool.p_data = pool_name;
            mem_pool.length = MAX_MEMPOOL_NAME_LEN;
            (void)HSA_CONFIG_UTIL_GetStrParam(HSA_CONFIG_PARAM_STR_MEMORY_PARTITION_NAME, &mem_pool);

            (void)HSA_CONFIG_UTIL_GetIntParam(HSA_CONFIG_PARAM_INT_MEMORY_PARTITION_SIZE_IN_KB, &pool_size);


            /* Multiply by 1024 to get the memory in bytes */
            pool_size = pool_size * 1024;

            sys_status =  MEMMAN_API_MemoryPoolCreateFixedSizeP(&f_hsa_mem_pool_handle,
                                                                (char*)mem_pool.p_data,
                                                                (void*)f_hsa_mem_pool,
                                                                pool_size);

            if (sys_status == MEMMAN_API_STATUS_OK)
            {
                status = HSA_INT_STATUS_OK;
            }
            else
            {
                //printf("HSA_MEM_UTIL_Init. MEMMAN_API_MemoryPoolCreateFixedSizeP Failed. Sys_status = %d\n", status);
                status = HSA_INT_STATUS_OUT_OF_MEMORY;
            }
        }
        else
        {
            //printf("HSA_MEM_UTIL_Init. MEMMAN_API_Init Failed. Sys_status = %d\n", status);
            status = HSA_INT_STATUS_ERROR;
        }
    }
    else
    {
        status = HSA_INT_STATUS_OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_MEM_UTIL_Term
 *  Description   : Terminates HSA memory 
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_MEM_UTIL_Term ()
{
    SYSTEM_STATUS memman_status = MEMMAN_API_STATUS_OK;
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;

    if (f_hsa_mem_pool_handle != NULL)
    {
        memman_status = MEMMAN_API_MemoryPoolDestroyP(f_hsa_mem_pool_handle);
        
        if (MEMMAN_API_STATUS_OK == memman_status)
        {
            f_hsa_mem_pool_handle = NULL;

            memman_status = MEMMAN_API_Term();

            if (MEMMAN_API_STATUS_OK != memman_status)
            {
                status= HSA_INT_STATUS_ERROR;
            }
            else
            {
                status= HSA_INT_STATUS_OK;
            }
        }
    }
    
    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_MEM_UTIL_Malloc
 *  Description   : Allocates requested bytes in the HSA memory pool
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : pointer to memory
 *
 ******************************************************************************/
void* HSA_MEM_UTIL_Malloc (size_t size)
{
    void *ptr = NULL;

    HSA_DECLARE_FUNCTION(("HSA_MEM_UTIL_Malloc"));

    ptr = MEMMAN_API_AllocStaticP(f_hsa_mem_pool_handle,size);

    if (!ptr)
    {
        HSA_ERROR(("MEMMAN_API_AllocStaticP failed for size: %d", size));
    }

    return (void *)ptr;
}


/*******************************************************************************
 *
 *  Function Name : HSA_MEM_UTIL_Free
 *  Description   : Frees the pointer in the HSA memory pool
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void HSA_MEM_UTIL_Free (void *ptr)
{
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_INVALID_PARAMETER;

    HSA_DECLARE_FUNCTION(("HSA_MEM_UTIL_Free"));

    sys_status = MEMMAN_API_FreeStaticP(f_hsa_mem_pool_handle,ptr);

    if(MEMMAN_API_STATUS_OK != sys_status)
    {
        HSA_ERROR(("MEMMAN_API_FreeStaticP failed"));
    }

    return;
}

