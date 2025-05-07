/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Home Network streaming manager
*  Task/Module Name    : Component Memory module
*  File Name           : hnsmmem.c
*  Author              : Kunal Kishor
*
*  Description         : TODO
******************************************************************************/

    /* System includes */
#include <string.h>
    
    /* General includes */
#include "type.h"
#include "xtvtypes.h"

/* Core Includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "memman_api.h"
#include "memman.h"
/* Component Includes */
#include "hnsm_api.h"
#include "hnsm_internal.h"
#include "hnsm_mem.h" 
#include "hnsm_log.h"

/********************************** MACROS ************************************/
#ifndef HNSM_CLIENT_MEM_POOL_SIZE
#define HNSM_CLIENT_MEM_POOL_SIZE    250000
#endif


#ifndef HNSM_SERVER_MEM_POOL_SIZE
#define HNSM_SERVER_MEM_POOL_SIZE    250000
#endif

/* HNSM Memory pool name */
/* HNSM Memory pool size */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#define HNSM_MEM_MEMORY_POOL_NAME    "HNSM_CLIENT_MEMORY_POOL"
#define HNSM_MEM_MEMORY_POOL_SIZE    HNSM_CLIENT_MEM_POOL_SIZE
#endif

#ifdef ENABLE_MEDIA_GATEWAY
#define HNSM_MEM_MEMORY_POOL_NAME    "HNSM_SERVER_MEMORY_POOL"
#define HNSM_MEM_MEMORY_POOL_SIZE    HNSM_SERVER_MEM_POOL_SIZE
#endif


/*
*  ! static function variable.
*/

/*
*  ! static function variable.
*/
MEMMAN_API_MemoryPoolHandle * f_hnsm_mem_mempool_handle = NULL;

static SYSTEMUTIL_CTX_Context f_hnsm_mem_context_handle = NULL;


/*
*  ! External Functions exposed.
*/

/****************************************************************************
*
*  Function Name:  HNSM_Mem_Alloc   
*  Description   : Allocation of Memory from CMCF Heap                
*  Parameters    :               
*  Returns       : void *                      
*    
*****************************************************************************/
void* HNSM_Mem_Alloc(_HNSM_IN_ uint32_t size)
{
    return MEMMAN_API_AllocStaticP(f_hnsm_mem_mempool_handle, size);
}

/****************************************************************************
*
*  Function Name:  HNSM_Mem_Free   
*  Description   :Freeing of Memory                 
*  Parameters    :                
*  Returns       : SYSTEM_STATUS                      
*    
*****************************************************************************/
SYSTEM_STATUS HNSM_Mem_Free(_HNSM_IN_ void *ptr)
{
     return MEMMAN_API_FreeStaticP(f_hnsm_mem_mempool_handle, ptr);
	 
}

/****************************************************************************
*
*  Function Name:  HNSM_Mem_PrintMsg   
*  Description   :Prints Message                
*  Parameters    :               
*  Returns       : int                      
*    
*****************************************************************************/
int HNSM_Mem_PrintMsg(_HNSM_IN_ char *msg)
{
    msg = msg; /*To avoid PC Lint warnings*/
    return 0;
}

int HNSM_Mem_PrintError(_HNSM_IN_ char *msg)
{
    msg = msg; /*To avoid PC Lint warnings*/
    return 0;
}



/****************************************************************************
*
*  Function Name:  HNSM_Mem_Init   
*  Description   : HNSM Mem Initialization               
*  Parameters    :                
*  Returns       : HNSM_INT_STATUS                      
*    
*****************************************************************************/
HNSM_INT_STATUS HNSM_Mem_Init(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_Mem_Init"));
    HNSM_LOG_FN_ENTRY() ;


    do
    {
        if (MEMMAN_API_STATUS_OK != MEMMAN_API_Init())
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"MEMMAN_API_Init failed!!!!!!!!!!!"));
            break;            
        }        
        
        if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(&f_hnsm_mem_mempool_handle,
                                                                 HNSM_MEM_MEMORY_POOL_NAME,0,NULL,
                                                                 HNSM_MEM_MEMORY_POOL_SIZE,
                                                                 MEMMAN_API_MEMORY_POOL_NO_CHUNK,0U))
        {
             HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"MEMMAN_API_MemoryPoolCreateP failed!!!!!!!!!!!"));
             (void)MEMMAN_API_Term();
             break;         
        }  
        
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&f_hnsm_mem_context_handle,
                                                                 HNSM_Mem_Alloc,
                                                                 HNSM_Mem_Free, 
                                                                 HNSM_Mem_PrintMsg,
                                                                 HNSM_Mem_PrintError))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_CTX_ContextCreate failed!!!!!!!!!!!"));    
            (void)MEMMAN_API_MemoryPoolDestroyP(f_hnsm_mem_mempool_handle);
            f_hnsm_mem_mempool_handle = NULL;
            (void)MEMMAN_API_Term();
            break;
        }

    }while(0);

    status = HNSM_INT_STATUS_OK;
    HNSM_LOG_FN_EXIT();
    return status;
    
}

/****************************************************************************
*
*  Function Name:  HNSM_Mem_Term   
*  Description   :Destroy of Memory pool              
*  Parameters    :                
*  Returns       : HNSM_INT_STATUS                     
*    
*****************************************************************************/
HNSM_INT_STATUS HNSM_Mem_Term(void)
{

    HNSM_DECLARE_FUNCTION(("HNSM_Mem_Term"));
    HNSM_LOG_FN_ENTRY() ;

    (void)SYSTEMUTIL_CTX_ContextDestroy(f_hnsm_mem_context_handle);
    f_hnsm_mem_context_handle = NULL;

    if (f_hnsm_mem_mempool_handle != NULL)
    {
       (void)MEMMAN_API_MemoryPoolDestroyP(f_hnsm_mem_mempool_handle);
       f_hnsm_mem_mempool_handle = NULL;
    }
    (void)MEMMAN_API_Term();

    return HNSM_INT_STATUS_OK;
}

SYSTEMUTIL_CTX_Context HNSM_Mem_GetContextHandle(void)
{
    return f_hnsm_mem_context_handle;
}

