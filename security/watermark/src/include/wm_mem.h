/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark memory functionality                      *
*  File Name           :  wm_mem.h                                            *
*  Description         :  API interface for watermark memory                  *
*  Author              :  dchellam                                            *
*                      :                                                      *
*                                                                             *
*******************************************************************************/


#ifndef _WM_MEM_H
#define _WM_MEM_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/******************************************************************************
*  Function Name : WmMem_CreatePartition
*  Description   : Create partition from local array pool for allocation 
*                   and deallocation operation
*  Parameters    : None
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmMem_CreatePartition (void);

/******************************************************************************
*  Function Name : WmMem_AllocateMem
*  Description   : Allocate memory from the watermark partition
*  Parameters    : size to allocate
*  Returns       : allocated memory pointer
******************************************************************************/
void* WmMem_AllocateMem (uint32_t size);

/******************************************************************************
*  Function Name : WmMem_DeallocateMem
*  Description   : Deallocate memory to the watermark partition
*  Parameters    : mem_ptr allocated memory pointer
*  Returns       : None
******************************************************************************/
void WmMem_DeallocateMem (void *mem_ptr);

/******************************************************************************
*  Function Name : WmMem_GetStats
*  Description   : Get statistics of memory
*  Parameters    : unfrag_memory and total_free_memory to be filled
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmMem_GetStats (uint32_t *unfrag_memory, uint32_t *total_free_memory);

/******************************************************************************
*  Function Name : WmMem_ReleasePartition
*  Description   : Release the partition
*  Parameters    : None
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmMem_ReleasePartition (void);


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _WM_MEM_H */


