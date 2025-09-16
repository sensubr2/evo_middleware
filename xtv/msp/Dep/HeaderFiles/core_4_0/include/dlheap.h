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

extern void DlHeapInit(void);

/********************* defines required for DOUG LEA MEMORY MANAGER *******************/
#define API_CLIENT_UNKNOWN 0x0001
#define API_IF 0x0001

/* Don't want va_list unnecessarily */
/* For LOG_NOTICE */
#define LOG_NOTICE CORE_SEVERITY_NONE
#define LOG_WARNING CORE_SEVERITY_WARNING
#define LOG_ERROR  CORE_SEVERITY_CRITICAL

#define HEAP_MGR_DBG(X) CORE_DBG(X)

/*callback type definition for periodic timer*/
typedef void (*CoreDebugPeriodicCb_t)(void);
typedef unsigned int            uint32_t;
extern USHORT DebugTask_PeriodicReg(CoreDebugPeriodicCb_t pfn, USHORT timeout);

typedef struct heap_mem_stats
{
    ULONG num_mallocs;
    ULONG num_frees;
    ULONG total_used;
    ULONG largest_allocation;
    ULONG total_free;
    ULONG largest_free_block;
}HEAP_MEM_STATS;

/********************* defines required for DOUG LEA MEMORY MANAGER *******************/
#endif /*DL_HEAP_HEADER_INC*/

