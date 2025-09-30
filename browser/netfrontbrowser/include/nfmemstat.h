/*****************************************************************************
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Satistics/Memory Module
*  File Name           :  nfmemstat.h
*  Author              :  vimasubr
*
*  Description         :  Interface and Data structure to get Netfront memory
*                         usage statistics.
*
*****************************************************************************/

#ifndef _NF_MEMORY_STAT_H_
#define _NF_MEMORY_STAT_H_

/* Data structure for Netfront Memory status */
typedef struct _NF_MEMORY_STATUS
{
    ULONG heap_total_size;
    ULONG heap_free;
    ULONG heap_used;
    ULONG jseng_mem_size;  /* JavaScript Engine Mem size in heap_used */
    ULONG layout_mem_size;  /* Layout Memory Mem size in heap_used */
    ULONG content_mem_size;  /* Content Memory Mem size in heap_used */
    ULONG pixmap_total_size;
    ULONG pixmap_free;
    ULONG pixmap_used;
} NF_MEMORY_STATUS;

/*****************************************************************************
* Function Name : NFMEM_GetMemoryStatus
* Description   : Returns memory related information
*
* Parameters    : NF_MEMORY_STATUS*  OUT  Structure to return memory status
*                                         and caller should allocate memory.
*
* Returns       : None
*****************************************************************************/
void NFMEM_GetMemoryStatus(NF_MEMORY_STATUS* mem_stat);

#endif /* _NF_MEMORY_STAT_H_  */

