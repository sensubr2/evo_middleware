/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : core 
*  File Name        : mem_obj.c
*  Author           : Rohit Ballurgi
*  Originated       : 09/21/2012
*
*  Description      : 
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
 
/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "mem_obj.h"


/*******************************************************************************
 *  Function Name : RequestMemory
 *  Description   : Memory request
 *  Parameters    : [In/Out] MEMORY_OBJECT *mem_obj caller has to give the size
 *  Returns       : STATUS
 ******************************************************************************/
#ifdef MEMORY_OBJECT_ANALYSIS
STATUS RequestMemory_Debug(MEMORY_OBJECT *mem_obj,
                           UBYTE *file_name,
                           ULONG line_no,
                           UBYTE *func_name)
#else
STATUS RequestMemory(MEMORY_OBJECT *mem_obj)
#endif
{
    STATUS ret_status = NOT_OK;

    if(OK == CMIMemoryRequest(&mem_obj->tag, NO_DISCARD, mem_obj->size))
    {
        ret_status = CMIMemoryLock(mem_obj->tag, &mem_obj->ptr);

        (ret_status == OK)?(mem_obj->lock_status = TRUE):(mem_obj->lock_status = FALSE);

        /* If Lock failed, release memory */
        if( NOT_OK == ret_status)
        {
            CMIMemoryRelease(&mem_obj->tag);
        }
    }

    MEM_OBJ_DBG((CORE_SEVERITY_NONE,file_name,line_no,func_name,
                 "RequestMemory ret_status 0x%x tag 0x%x",ret_status,mem_obj->tag));

    return ret_status;
}


/*******************************************************************************
 *  Function Name : ReleaseMemory
 *  Description   : Release memory
 *  Parameters    : [In/Out] MEMORY_OBJECT *mem_obj 
 *  Returns       : STATUS
 ******************************************************************************/
#ifdef MEMORY_OBJECT_ANALYSIS
STATUS ReleaseMemory_Debug(MEMORY_OBJECT *mem_obj,
                                UBYTE *file_name,
                                ULONG line_no,
                                UBYTE *func_name)
#else
STATUS ReleaseMemory(MEMORY_OBJECT *mem_obj)
#endif
{
    STATUS ret_status = NOT_OK;

    if(NULL != mem_obj->tag)
    {
        MEM_OBJ_DBG((CORE_SEVERITY_NONE,
                   file_name,
                   line_no,
                   func_name,
                   "ReleaseMemory tag 0x%x",
                   mem_obj->tag));
        ret_status = CMIMemoryRelease(&mem_obj->tag);

        MEM_OBJ_DBG((CORE_SEVERITY_NONE,
                   file_name,
                   line_no,
                   func_name,
                   "ReleaseMemory status 0x%x",
                   ret_status));

        if(OK == ret_status)
        {
            mem_obj->ptr = NULL;
            mem_obj->lock_status = FALSE;
            mem_obj->size = 0;
            mem_obj->tag = NULL;
        }    
    }
    else
    {        
        MEM_OBJ_DBG((CORE_SEVERITY_NONE,file_name,line_no,func_name,"ERROR: MEM_TAG NULL"));
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  MemoryCopy   
*  Description   :  Copy source to destination
*  Parameters    :  [Out] MEMORY_OBJECT *dest_block, 
*                   [In]  MEMORY_OBJECT *src_block
*  Returns       :  STATUS
*    
*****************************************************************************/
STATUS MemoryCopy(MEMORY_OBJECT *dest_block, MEMORY_OBJECT *src_block)
{
    STATUS ret_status = NOT_OK;

    if(dest_block->size >= src_block->size)
    {
        (void)memcpy((void*)dest_block->ptr, (void*)src_block->ptr, dest_block->size);
        ret_status = OK;
    }

    return ret_status;
}

/*******************************************************************************
 *  Function Name : ResetMemoryObject
 *  Description   : Resets Memory
 *  Parameters    : [Out] MEMORY_OBJECT *mem_obj
 *  Returns       : none
 ******************************************************************************/
void ResetMemoryObject(MEMORY_OBJECT *mem_obj)
{
    mem_obj->size = 0;
    mem_obj->tag = NULL;
    mem_obj->ptr = NULL;
    mem_obj->lock_status = FALSE;
}


/****************************************************************************
*
*  Function Name :  CopyMemoryObject   
*  Description   :  Copy memory object structure
*  Parameters    :  [Out] MEMORY_OBJECT *dest_block, 
*                   [In]  const MEMORY_OBJECT *src_block
*  Returns       :  none
*    
*****************************************************************************/
void CopyMemoryObject(MEMORY_OBJECT *dest_block, const MEMORY_OBJECT *src_block)
{
    dest_block->tag = src_block->tag;
    dest_block->ptr = src_block->ptr;
    dest_block->size = src_block->size;
    dest_block->lock_status =src_block->lock_status;
}

/****************************************************************************
*
*  Function Name : MemoryCopyToMemoryObject   
*  Description   : Copy memory from source buffer to destination(memory object)
*  Parameters    : [Out] MEMORY_OBJECT *mem_obj
*                  [In]  void *payload
*                  [In]  ULONG payload_size
*  Returns       : none
*    
*****************************************************************************/
void MemoryCopyToMemoryObject(MEMORY_OBJECT *mem_obj, void *payload, ULONG payload_size)
{
    memcpy(mem_obj->ptr, payload, payload_size);
}

