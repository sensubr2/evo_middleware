/*****************************************************************************
*  Copyright (c) 2007  : NDS - News Digital Systems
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
*  File Name           : dlapiheap.h
*  Author              : Igor Kopriva
*  Originated          :
*
*  Description         :API HEAP header file. Definitions and headers specific for API Heap only
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/
#ifndef DL_APIHEAP_HEADER_INC
#define DL_APIHEAP_HEADER_INC
/********************* defined not required for DOUG LEA MEMORY MANAGER in MHCORE*******************/
#if 0
#define API_HEAP_STANDARD       (1024 * 1024)


/* if we're using davinci, we need extra heap. */
#ifdef DAVINCI_GFX_USED

#define API_HEAP_FOR_DAVINCI    (2048 * 1024)

#else

#define API_HEAP_FOR_DAVINCI    (0)

#endif


#ifdef JAVA_APPLICATION

#define API_HEAP_FOR_JAVA_APP   (1024 * 1024)

#else

#define API_HEAP_FOR_JAVA_APP   (0)

#endif


/* Extra memory defined for non-production builds to compensate overhead
   Numbers are estimated on average 20k blocks allocated during game lounge (June 07).
   The 14k allocations are bucket allocations therefore 36bytes is reserved extra
   for each one bucket. This is approx. 450 buckets including few non-full buckets.
   Resulting in 16k extra memory space defined by API_HEAP_DEBUG_EXTRA_BYTES_BUCKETS.
   Each memory block has 8bytes overhead. Therefore 6k normal block + 450buckets
   gives 25k extra on heap.
*/
#ifdef HEAP_MGR_DEBUG

#define API_HEAP_DEBUG_EXTRA_BYTES_HEAP (25U * 1024U) /*extra memory for allocations on heap*/
#define API_HEAP_DEBUG_EXTRA_BYTES_BUCKETS (16U * 1024U) /*extra memory for complete buckets' allocations*/

#else

#define API_HEAP_DEBUG_EXTRA_BYTES_HEAP (0U)
#define API_HEAP_DEBUG_EXTRA_BYTES_BUCKETS (0U)

#endif /*HEAP_MGR_DEBUG*/

#endif

#ifndef HEAPSIZE

#ifdef SKYLIFE_HEAP_INCREASE
#define HEAPSIZE     ((unsigned int)(2150 * 1024))
#else
#define HEAPSIZE     ((unsigned int)(580 * 1024))
#endif

#endif /* end of #ifndef HEAPSIZE */

#define API_HEAP_SIZE           ( HEAPSIZE )

extern void DlConfigApiHeap(void);


#endif
