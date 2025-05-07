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
*  File Name        : mem_obj.h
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

#ifndef __MEM_MANG_HEADER_
#define __MEM_MANG_HEADER_

/* #undef MEMORY_OBJECT_ANALYSIS */
/* #undef MEMORY_BLOCK_DEBUGS */

#if ((defined MEMORY_BLOCK_DEBUGS) && (defined MEMORY_OBJECT_ANALYSIS))
#define MEM_OBJ_DBG(X) CORE_DBG(X)
#else
#define MEM_OBJ_DBG(X) 
#endif /* ((defined MEMORY_BLOCK_DEBUGS) && (defined MEMORY_OBJECT_ANALYSIS)) */


typedef struct mem_block_log
{
    MEMORY_TAG tag;
    void *ptr;
    ULONG size;
    BOOLEAN lock_status;
}MEMORY_OBJECT;


/*******************************************************************************
 *  Function Name : RequestMemory
 *  Description   : Memory request
 *  Parameters    : [In/Out] MEMORY_OBJECT *mem_obj caller has to give the size
 *  Returns       : STATUS
 ******************************************************************************/
#ifdef MEMORY_OBJECT_ANALYSIS
#define RequestMemory(mem_obj) RequestMemory_Debug(mem_obj, __FILE__, __LINE__, __FUNCTION__)

STATUS RequestMemory_Debug(MEMORY_OBJECT *mem_obj, 
                                    UBYTE *file_name, 
                                    ULONG line_no, 
                                    UBYTE *func_name);
#else 
STATUS RequestMemory(MEMORY_OBJECT *mem_obj);
#endif /* MEMORY_OBJECT_ANALYSIS */


/*******************************************************************************
 *  Function Name : ReleaseMemory
 *  Description   : Release memory
 *  Parameters    : [In/Out] MEMORY_OBJECT *mem_obj 
 *  Returns       : STATUS
 ******************************************************************************/
#ifdef MEMORY_OBJECT_ANALYSIS
#define ReleaseMemory(mem_obj) ReleaseMemory_Debug(mem_obj, __FILE__, __LINE__, __FUNCTION__) 

STATUS ReleaseMemory_Debug(MEMORY_OBJECT *mem_obj, 
                                    UBYTE *file_name, 
                                    ULONG line_no, 
                                    UBYTE *func_name); 
#else 
STATUS ReleaseMemory(MEMORY_OBJECT *mem_obj);
#endif /* MEMORY_OBJECT_ANALYSIS */


/****************************************************************************
*
*  Function Name :  MemoryCopy   
*  Description   :  Copy source to destination
*  Parameters    :  [Out] MEMORY_OBJECT *dest_block, 
*                   [In]  MEMORY_OBJECT *src_block
*  Returns       :  STATUS
*    
*****************************************************************************/
STATUS MemoryCopy(MEMORY_OBJECT *dest_block, MEMORY_OBJECT *src_block);

/****************************************************************************
*
*  Function Name :  CopyMemoryObject   
*  Description   :  Copy memory object structure
*  Parameters    :  [Out] MEMORY_OBJECT *dest_block, 
*                   [In]  const MEMORY_OBJECT *src_block
*  Returns       :  none
*    
*****************************************************************************/
void CopyMemoryObject(MEMORY_OBJECT *dest_block, const MEMORY_OBJECT *src_block);

/*******************************************************************************
 *  Function Name : ResetMemoryObject
 *  Description   : Resets Memory
 *  Parameters    : [Out] MEMORY_OBJECT *mem_obj
 *  Returns       : none
 ******************************************************************************/
void ResetMemoryObject(MEMORY_OBJECT *mem_obj);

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
void MemoryCopyToMemoryObject(MEMORY_OBJECT *mem_obj, void *payload, ULONG payload_size);

#endif /* __MEM_MANG_HEADER_ */

