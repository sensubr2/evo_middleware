/*****************************************************************************
*  Copyright (c) 2007  : NDS ltd.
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
*  File Name           : dlcoreheap.h
*  Author              : Igor Kopriva
*  Originated          :
*
*  Description         : CORE HEAP header file. Definitions and headers specific for API Heap only
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/
#ifndef DL_COREHEAP_HEADER_INC
#define DL_COREHEAP_HEADER_INC

#define CORE_HEAP_SIZE            ((size_t)(64 * 1024))

extern void *CHIMalloc(USHORT client_id, size_t size);
extern void CHIFree(void* ptr);
extern size_t CHIMemsize(void* ptr);
extern void *CHIRealloc(USHORT client_id, void *ptr, size_t size);
extern void *CHICalloc(USHORT client_id, size_t size);

extern void DlConfigCoreHeap(void);


#endif

