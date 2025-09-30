/*****************************************************************************
*  Copyright (c) 2008  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DirecTV Core 4.2
*  Task/Module Name    : HEAP Memory Manager
*  File Name           : dlheap.h
*  Author              : Igor Kopriva
*  Originated          :
*
*  Description         :DL HEAP header file visible for all Core 4.2
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/
#ifndef DL_HEAP_HEADER_INC
#define DL_HEAP_HEADER_INC

typedef struct heap_mem_stats
{
    ULONG num_mallocs;
    ULONG num_frees;
    ULONG total_used;
    ULONG largest_allocation;
    ULONG total_free;
    ULONG largest_free_block;
}HEAP_MEM_STATS;

/*****************************************************************************
* Function Name :   NFDLHEAP_ConfigureMemory
* Description   :   Doug Lea Memmory Manager Configure Memory Function
*
* Parameters    :   void* ptr: Memory Pointer to be configured
*               :   ULONG size: Size of the memory allocated
*
* Returns       :   STATUS
*****************************************************************************/
STATUS NFDLHEAP_ConfigureMemory(void* ptr, ULONG size);

/*****************************************************************************
* Function Name :   NFDLHEAP_DestroyMemory
* Description   :   Doug Lea Memmory Manager Destroy Memory Function
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
void NFDLHEAP_DestroyMemory(void);

/*****************************************************************************
* Function Name :   NFDLHEAP_CustomMalloc
* Description   :   Doug Lea Memmory Manager Malloc Function
*
* Parameters    :   ULONG size: Size of the memory needed
*
* Returns       :   void*
*****************************************************************************/
void *NFDLHEAP_CustomMalloc(ULONG size);

/*****************************************************************************
* Function Name :   NFDLHEAP_CustomFree
* Description   :   Doug Lea Memmory Manager Free Function
*
* Parameters    :   void* ptr: Pointer to the memory to be freeed
*
* Returns       :   void
*****************************************************************************/
void NFDLHEAP_CustomFree(void* ptr);

/*****************************************************************************
* Function Name :   NFDLHEAP_CustomRealloc
* Description   :   Realloc the Tank Memory which is used by Netfront Slim Module
*
* Parameters    :   void* ptr : Pointer to the memory to be realloced
*               :   ULONG size: New size of the memory needed after
*               :       reallocation
*
* Returns       :   void*
*****************************************************************************/
void* NFDLHEAP_CustomRealloc(void* ptr, ULONG size);

/*****************************************************************************
* Function Name :   NFDLHEAP_CustomStats
* Description   :   Doug Lea Memmory Manager Stats Function
*
* Parameters    :   ULONG* free_mem: Free memory available
*               :   ULONG* largest_block: Largest Free Block
*
* Returns       :   void
*****************************************************************************/
void NFDLHEAP_CustomStats(ULONG* free_mem, ULONG* largest_block);


#endif /*DL_HEAP_HEADER_INC*/

