/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Common Utils
*  File Name			:	memhelper.c
*  Author				:	R.Vijay
*  Originated			:	15/06/2007
*
*  Description			:	Memory management helper for MSP & Common Utils
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  June 15, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef WIN32

#include <stdlib.h>
#include <stdarg.h>
#include "basictypes.h"
#include "xporting.h"
#include "xdebug_external.h"

#ifndef MW_CORE
#include "xmalloc.h"
#else
#include "cmi_cmm.h"
#endif

#ifdef CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES
    /* For 1000 records it requires 80K for transcode. So calculated the memory based on 80K per 1000 records */
    #if defined(ENABLE_SYNC_AND_GO) && defined(ENABLE_PDL_SUPPORT)
    #define MSP_HEAP_SIZE		((164 * KILO_BYTE) + ((CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES/1000) * (80 * KILO_BYTE)) + (((CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES%1000)!=0) * (80 * KILO_BYTE)))
    #elif defined (ENABLE_PDL_SUPPORT) /* Heap Size increased from 100K to 164K to support OECM download */
    #define MSP_HEAP_SIZE		(164 * KILO_BYTE)
    #elif defined (ENABLE_SYNC_AND_GO)
    #define MSP_HEAP_SIZE		((100 * KILO_BYTE) + ((CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES/1000) * (80 * KILO_BYTE)) + (((CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES%1000)!=0) * (80 * KILO_BYTE)))
    #else
    #define MSP_HEAP_SIZE		(0)
    #endif
#else
    /* Heap size increased from 164K to 244K for Sync and Go - transcoding*/
    #if defined(ENABLE_SYNC_AND_GO) && defined(ENABLE_PDL_SUPPORT)
    #define MSP_HEAP_SIZE		(244 * KILO_BYTE)
    #elif defined (ENABLE_PDL_SUPPORT) /* Heap Size increased from 100K to 164K to support OECM download */
    #define MSP_HEAP_SIZE		(164 * KILO_BYTE)
    #elif defined (ENABLE_SYNC_AND_GO)
    #define MSP_HEAP_SIZE		(180 * KILO_BYTE)
    #else
    #define MSP_HEAP_SIZE		(0)
    #endif
#endif

#ifdef ENABLE_DLNA_SUPPORT
#define DLNA_HEAP_SIZE		(1000 * KILO_BYTE)
#else
#define DLNA_HEAP_SIZE		(0)
#endif


#define TOTAL_HEAP_SIZE 	(MSP_HEAP_SIZE + DLNA_HEAP_SIZE)

#ifdef MW_CORE
PARTITION_TAG gPartitionTag = NULL;
#endif

void InitMemHelper (void);
void* virtualmalloc (unsigned int bytes);
void* virtualcalloc	 (unsigned int nelements, unsigned int bytes);
void* virtualrealloc (void *ptr, unsigned int bytes);
void virtualfree (void *ptr);
void virtualcfree (void *ptr);

/* TBD: Isolate into two sets of funtions for Core & OTV and new "API" CMM functions */
/* Check for memory leaks */

void InitMemHelper (void)
{
#ifdef MW_CORE
	static UBYTE heapBuffer [TOTAL_HEAP_SIZE];
	STATUS stat;

	do {

		stat = APIPartitionRequest (&gPartitionTag, sizeof(heapBuffer), heapBuffer);

	#ifdef DBG_MODE
		if (stat != OK) {

			XDEBUG_Abort (1, "Partition request failed!!!", __FILE__, __LINE__);
			break;
		}
	#endif

	} while (FALSE);
#endif
}

void* virtualmalloc (unsigned int bytes)
{
#ifndef MW_CORE
	void *ptr = malloc (bytes);
#else
	void *ptr = APIPseudoMallocInPartition (gPartitionTag, bytes);
#endif

#ifdef DBG_MODE
	if (NULL == ptr)
		XDEBUG_Abort (1, "malloc() failed!!!", __FILE__, __LINE__);
#endif

	return ptr;
}

void* virtualcalloc	 (unsigned int nElements, unsigned int bytes)
{
#ifndef MW_CORE
	void *ptr = calloc (nElements, bytes);
#else
	ULONG allocSize = (bytes * nElements);
	void *ptr = APIPseudoMallocInPartition (gPartitionTag, allocSize);
	if (ptr != NULL)
		memset (ptr, 0, allocSize);
#endif

#ifdef DBG_MODE
	if (NULL == ptr)
		XDEBUG_Abort (1, "calloc() failed!!!", __FILE__, __LINE__);
#endif

	return ptr;
}

void* virtualrealloc (void *ptr, unsigned int bytes)
{
#ifndef MW_CORE
	void *ptrNew = realloc (ptr, bytes);
#else
	void *ptrNew = APIPseudoReallocInPartition (gPartitionTag, ptr, bytes);
#endif

#ifdef DBG_MODE
	if (NULL == ptrNew)
		XDEBUG_Abort (1, "realloc() failed!!!", __FILE__, __LINE__);
#endif

	return ptrNew;
}

void virtualfree (void *ptr)
{
#ifndef MW_CORE
	free (ptr);
#else
	APIPseudoFreeInPartition (gPartitionTag, ptr);
#endif
}

void virtualcfree (void *ptr)
{
	virtualfree (ptr);
}

#endif
