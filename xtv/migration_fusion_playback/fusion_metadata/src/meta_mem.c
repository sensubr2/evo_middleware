/******************************************************************************
 *
 * meta_mem.c -- XTV Services (Metadata) memory management
 *
 * This file contains the calculation of the memory requirment and
 *	manage the memory allocation
 *
 * Copyright (C) 2011 NDS.  All rights reserved.
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#include <string.h>

#include "meta_mem.h"
#include "meta_mw.h"
#include "meta_buf.h"
#include "meta_stb.h"
#include "meta_params.h"

#ifdef META_BUILD_FUISION
#include "systemobject.h"
#include "systemobject_esi.h"
#include "nds/xstd.h"	   /* for bool */
#endif
#include "mil_debug_api.h"	/* for Milestones debug */
#include "mil_xtv_mdi_milestones.h"	/* for Milestones debug */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_mem.c"
static const char *helloString		= FILE_NAME;
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_MEM_FILE_ID, "META_MEM");

#define MAX_NUM_OF_CONNECTION_TYPE META_MEMORY_CONNECTION_TYPE_LAST

/* the number of mdi modules that has contexts (if a module has two types of context it should be counted twice) */
#define META_MODULES_CONTEXTS 39U
#define MAX_ALLOCATION_SIZES 50U + META_MODULES_CONTEXTS

#ifdef META_MEMORY_DEBUG
#define	MAX_FILE_NAME_LENGTH 20U
#define	MAX_FUNCTION_NAME_LENGTH 40U
#define MAX_ALLOC 400U
#endif

static XULONG aMemoryPoolSize[MAX_NUM_OF_CONNECTION_TYPE];
static XULONG aNumOfConnection[MAX_NUM_OF_CONNECTION_TYPE];

static XULONG MaxRecordDescriptorSize;	/* the max size of the descriptors =max(xmd,mta,mti) during record and import */
static XBOOL	bMayAllocMem;	/* indicates if the main memory pool was already allocated, to allow modules to allocate memory */

#define FUSION_MDI_MEMPOOL_REQUIREMENT 358212
static XULONG					MemAllocPool[FUSION_MDI_MEMPOOL_REQUIREMENT] = {0};

/******************** TYPE DEFINITIONS ****************************************/

/*
  Define a type for the header of an allocated block.
	- If the block is in use, it will contain the block's size in bytes.
	- If not, it will contain a link to the next on the free list.
  The block itself immediately follows this header.
 */
typedef union _MALLOC_HEAD
{
	XULONG					blockSize;	/* used when allocated, to know the size when freeing */
	union _MALLOC_HEAD	   *next;		/* used when the memory is not allocated, pointer to the next free */
} MALLOC_HEAD;

/*
  Define a type for a header for allocated blocks of a given size.
 */
typedef struct _MALLOC_LIST_HEAD
{
	XULONG						blockSize;
	unsigned int				numberAllocated;
	MALLOC_HEAD 				*pFreeHead;
	struct _MALLOC_LIST_HEAD	*pNextHead;
} MALLOC_LIST_HEAD;

typedef struct _MEM_CONTEXT
{
	META_CONTEXT				conHandle;
	XBOOL						bIsUsed;	/* needed because META_NULL_HANDLE is used to represent shared memory */
	META_MEMORY_CONNECTION_TYPE	memoryConnectionType;
	XULONG					usedMemory;
} MEM_CONTEXT;

typedef struct _MEM_NEEDS
{
	XULONG					allocationSize;
	XULONG					numOfAllocations;
} MEM_NEEDS;

#ifdef META_MEMORY_DEBUG
typedef struct _ALLOCATION_DESC
{
	META_CONTEXT 				metaContext;
	char						fileName[MAX_FILE_NAME_LENGTH];
	char						functionName[MAX_FUNCTION_NAME_LENGTH];
	int							line;
	XULONG						size;
	char						*address;
} ALLOCATION_DESC;
#endif

/******************** MODULE-LEVEL DATA ***************************************/

/* Define the header for the linked list of headers of allocated blocks */
static MALLOC_LIST_HEAD    *pMallocListHead;
static MEM_CONTEXT			*ContextDesc;
static MEM_NEEDS			MemNeeds[MAX_ALLOCATION_SIZES];
static XULONG				*PMaxContexts;
static XULONG				ContextDescSize;

#ifdef META_MEMORY_DEBUG
static ALLOCATION_DESC	allocationArray[MAX_ALLOC];
#endif

/* define the string of META_MEMORY_CONNECTION_TYPE for debug printing */
#ifndef META_NON_DEBUG
static const char * aMetaMemoryConnectionStrings[]={
	"META_MEMORY_CONNECTION_TYPE_INVALID",
	"META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD",
	"META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC",		/* real gc (but not gc that is part of record) */
	"META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT",	/* PDL */
	"META_MEMORY_CONNECTION_TYPE_MASTER_OF_GENERAL",	/* minimal play for conversion (time to byte)*/
	"META_MEMORY_CONNECTION_TYPE_MASTER_OF_PLAYBACK",
	"META_MEMORY_CONNECTION_TYPE_MASTER_OF_CLEAR_PLAYBACK",
	"META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD",
	"META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC",
	"META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT",
	"META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL",
	"META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK",
	"META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK",
	"META_MEMORY_CONNECTION_TYPE_SHARED", 		/* shard memory", memory that is used for more than one connection */
	"META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED", /* e.g bdl */
	"META_MEMORY_CONNECTION_TYPE_LAST"
};
#endif

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

META_STATUS static getContext (META_CONTEXT metaContext, MEM_CONTEXT **ppMemoryContext);
META_STATUS static setNumOfConnectionsByParameter(META_PARAMS_TYPE paramsType);

/******************** GLOBAL FUNCTIONS ****************************************/

META_STATUS MetaMemoryInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaMemoryInit");

	META_STATUS	metaStatus;

	META_PRINT_DEBUG_1 ("starting %s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif
	ContextDesc = NULL;

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);

	/* 	ContextDesc is twice the size of max contexts since it's both for record and play,
		in addition it holds one more context for META_MEMORY_CONNECTION_TYPE_SHARED (which isn't linked to a context)	*/
	ContextDescSize = 1 + 2 * (*PMaxContexts);

	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/* reset the global variables */
	memset(aMemoryPoolSize, 0, sizeof(XULONG)*(XULONG)MAX_NUM_OF_CONNECTION_TYPE);
	memset(aNumOfConnection, 0, sizeof(XULONG)*(XULONG)MAX_NUM_OF_CONNECTION_TYPE);
	memset(MemNeeds, 0, sizeof(MEM_NEEDS)*MAX_ALLOCATION_SIZES);
	MaxRecordDescriptorSize = 0U;

#ifdef META_MEMORY_DEBUG
	memset (allocationArray,0,sizeof(ALLOCATION_DESC)*MAX_ALLOC);
#endif

	bMayAllocMem = XFALSE;

	/*	Initialize the linked list of headers of allocated blocks.	*/
	pMallocListHead = NULL;

	/* set the aNumOfConnection */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_NUM_OF_RECORDING);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_NUM_OF_GC);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_NUM_OF_IMPORT_SESSION);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_NUM_OF_BDL_SESSION);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_NUM_OF_PLAYBACK_TO_NETWORK);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_NUM_OF_MINIMAL_PLAY);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_NUM_OF_PLAYBACK);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_NUM_OF_LIVE_TO_CLIENT);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = setNumOfConnectionsByParameter(META_PARAMS_TYPE_MAX_SUBSTITUTED_PLAYBACKS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/* allocate dummy context for the shared memory */
		/* There is one "connection"  of shared memory (since it shared) */
		/* Context is allocated further in MetaMemAllocAllBuffers, after allocating contextDesc */
		aNumOfConnection[META_MEMORY_CONNECTION_TYPE_SHARED] = 1U;
	}

META_EXIT_POINT:
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2 ("error! status=%s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);
	}

	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaMemoryShutdown(void)
{
	return MetaMwFreeMemPool();
}

/*===========================================================================*/
META_STATUS MetaMemAlloc	(XULONG					allocSize,
							 META_CONTEXT			metaContext,
							 void				  **ppBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaMemAlloc");

	META_STATUS					metaStatus;
	MALLOC_LIST_HEAD		   *pMallocHeader;
	MALLOC_HEAD				   *pMallocBuffer;
	MEM_CONTEXT 			   *pMemoryContext;

	META_PRINT_DEBUG_3( "(metaContext=0x%lx, allocSize=%lu, ppBuffer=0x%p) starts.", metaContext, allocSize, ppBuffer);

	if (bMayAllocMem == XFALSE)
	{
		META_PRINT_FATAL_3 ("MetaMemAllocAllBuffers wasn't called yet, memory allocating is not allowed yet "
							"(metaContext=0x%lx, allocSize=%lu, ppBuffer=0x%p) starts.",
							metaContext,
							allocSize,
							ppBuffer);
	}

	metaStatus = getContext(metaContext,&pMemoryContext);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2 ("getContext failed, metaContext=0x%lx, allocSize=%lu",
						metaContext,
						allocSize);
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((pMemoryContext->usedMemory+allocSize)> aMemoryPoolSize[pMemoryContext->memoryConnectionType])
		{
			META_PRINT_ERROR_5 ("usedMemory [%lu] (for this connetion) will be bigger than the maximum "
								"memory allowed [%lu] for this connction type [=%s], metaContext=0x%lx, allocSize=%lu",
								pMemoryContext->usedMemory,
								aMemoryPoolSize[pMemoryContext->memoryConnectionType],
								MetaMemConnectionTypeToString(pMemoryContext->memoryConnectionType),
								metaContext,
								allocSize);
			MetaMemStat();
			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
 		/* Find the list header, if it already exists, for blocks of this size. */
		pMallocHeader		= pMallocListHead;

		while ((pMallocHeader != NULL) &&
			   (pMallocHeader->blockSize < allocSize))
		{
			pMallocHeader		= pMallocHeader->pNextHead;
		}

		/* header of the requested size need to be exist, since it was requested at the init of the STB */
		if ((pMallocHeader != NULL) && (pMallocHeader->blockSize == allocSize))
		{
			/* A free block should be exist, since it was requested */
			if (pMallocHeader->pFreeHead != NULL)
			{
				pMallocBuffer				= pMallocHeader->pFreeHead;
				pMallocHeader->pFreeHead	= pMallocBuffer->next;

				/*	Store the block size, for use by MetaMemFree later. */
				pMallocBuffer->blockSize = pMallocHeader->blockSize;

				pMemoryContext->usedMemory += allocSize;

				/* update the pointer to the block, immediately following the header */
				*ppBuffer = ++pMallocBuffer;
			}
			else
			{
				META_PRINT_ERROR_2 ("there is no free block. metaContext=0x%lx, allocSize=%lu",
									metaContext,
									allocSize);
				MetaMemStat();
				metaStatus = META_FAILURE;
			}
		}
		else
		{
			META_PRINT_ERROR_2 ("there is no header at the requested size. metaContext=0x%lx, allocSize=%lu",
								metaContext,
								allocSize);
			MetaMemStat();
			metaStatus = META_FAILURE;
		}
	}

	return metaStatus;
}

/*===========================================================================*/
#ifdef META_MEMORY_DEBUG
META_STATUS MetaMemAllocDebug(	XULONG					allocSize,
								META_CONTEXT			metaContext,
								void					**ppBuffer,
								const char 				*fileName,
								const char				*functionName,
								const int 				lineNum)
{
	META_DEBUG_DEFINE_FUNC("MetaMemAllocDebug");

	META_STATUS		metaStatus;
	XULONG		i;


	META_PRINT_DEBUG_6 ("-METADATA_MEMORY_DEBUG- (metaContext=%#d, ppBuffer=0x%lx, size=%d, file=%s, function=%s, line=%d) starts.",
						metaContext,
						ppBuffer,
						allocSize,
						fileName,
						functionName,
						lineNum);

	metaStatus = MetaMemAlloc(allocSize, metaContext, ppBuffer);

	if (metaStatus == META_SUCCESS)
	{
		/* find free slot for saving allocation data */
		for (i=0U;i<MAX_ALLOC;i++)
		{
			if (allocationArray[i].address == NULL)
			{
				/*
					At init, all the entries of fileName and functionName were set to 0, so this
					will ensure that the fileName and functionName will be null-terminated
					(needed since strncpy doesn't add null-termination)
				*/
				strncpy(allocationArray[i].fileName, fileName, MAX_FILE_NAME_LENGTH-1U);
				strncpy(allocationArray[i].functionName, functionName, MAX_FUNCTION_NAME_LENGTH-1U);
				allocationArray[i].metaContext	= metaContext;
				allocationArray[i].line 		= lineNum;
				allocationArray[i].size 		= allocSize;
				allocationArray[i].address 		= *ppBuffer;
				META_PRINT_DEBUG_7 (
					"-META_MEMORY_DEBUG- ALLOCATING: block[%d] (metaContext=0x%lx, address=0x%lx, size=%d, file=%s, function=%s, line=%d) ",
					i,
					allocationArray[i].metaContext,
					allocationArray[i].address,
					allocationArray[i].size,
					allocationArray[i].fileName,
					allocationArray[i].functionName,
					allocationArray[i].line);
				break;
			}
		}
		if (i==MAX_ALLOC)
		{
			META_PRINT_ERROR_0	("-META_MEMORY_DEBUG- max memory allocations for debug reached. Enlarge max.");
		}
	}
	else
	{
		META_PRINT_FATAL_0 ("-META_MEMORY_DEBUG- Failed to allocate memory");
	}
	/* print the memory map */
	for (i=0U;i<MAX_ALLOC;i++)
	{
		if (allocationArray[i].address != NULL)
		{
			META_PRINT_DEBUG_7 (
				"-META_MEMORY_DEBUG- block[%d] (metaContext=0x%lx, address=0x%lx, size=%d, file=%s, function=%s, line=%d) ",
				i,
				allocationArray[i].metaContext,
				allocationArray[i].address,
				allocationArray[i].size,
				allocationArray[i].fileName,
				allocationArray[i].functionName,
				allocationArray[i].line);
		}
	}

	return (metaStatus);
}
#endif


/*===========================================================================*/
META_STATUS MetaMemFree		(META_CONTEXT			metaContext,
							void				  **ppBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaMemFree");

	MALLOC_LIST_HEAD	   *pMallocHeader;
	MALLOC_HEAD			   *pMallocBuffer;
	META_STATUS				metaStatus;
	MEM_CONTEXT			   *pMemoryContext;

	metaStatus = META_SUCCESS;

	if (*ppBuffer == NULL)
	{
		META_PRINT_ERROR_0 ("*ppBuffer == NULL");
		MetaMemStat();
		metaStatus = META_FAILURE;
	}

	if (metaStatus == META_SUCCESS)
	{
		/* Get a pointer to the block header */
		pMallocBuffer = (MALLOC_HEAD *) *ppBuffer;
		pMallocBuffer--;

		metaStatus = getContext(metaContext,&pMemoryContext);
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1 ("getContext failed, metaContext=0x%lx", metaContext);
	}

	if (metaStatus == META_SUCCESS)
	{
		if (pMemoryContext->usedMemory < pMallocBuffer->blockSize) /*lint !e644 variable pMallocBuffer has been initialized */
		{
			META_PRINT_ERROR_3 ("usedMemory [%lu] (for this connection) is smaller than the "
								"memory that should be freed [%lu], metaContext=0x%lx",
								pMemoryContext->usedMemory,
								pMallocBuffer->blockSize,
								metaContext);
			MetaMemStat();
			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/* Find the list header for blocks of this size */
		pMallocHeader = pMallocListHead;
		while ((pMallocHeader != NULL) &&
			   (pMallocHeader->blockSize < pMallocBuffer->blockSize))
		{
			pMallocHeader = pMallocHeader->pNextHead;
		}

		/* If no list header for this size was found, that's an error */
		if ((pMallocHeader == NULL) ||
			(pMallocHeader->blockSize > pMallocBuffer->blockSize))
		{
			if (pMallocHeader == NULL)
			{
				META_PRINT_ERROR_1 ("(pMallocHeader == NULL). ppBuffer = 0x%p", ppBuffer);
			}
			else
			{
				META_PRINT_ERROR_3 (
					"(pMallocHeader->blockSize [%lu] > pMallocBuffer->blockSize [%lu])."
					" ppBuffer = 0x%p",
					pMallocHeader->blockSize,
					pMallocBuffer->blockSize,
					ppBuffer);
			}
			MetaMemStat();
			metaStatus = META_FAILURE;
		}
		else
		{
			META_PRINT_TRACE_2( "Freeing block for %d at 0x%08x.",
						  pMallocHeader->blockSize,
						  (XULONG) pMallocBuffer);

			/*	useing tha data of blockSize must be before setting the next, since
				pMallocBuffer is union, the next data will overide the blockSize */
			pMemoryContext->usedMemory -= pMallocBuffer->blockSize;

			/* Add the block to the free list */
			pMallocBuffer->next 		= pMallocHeader->pFreeHead;
			pMallocHeader->pFreeHead	= pMallocBuffer;

			*ppBuffer = NULL;
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
#ifdef META_MEMORY_DEBUG
META_STATUS MetaMemFreeDebug(	META_CONTEXT	metaContext,
								void			**ppBuffer,
								const char		*fileName,
								const char		*functionName,
								const int		lineNum)
{
	META_DEBUG_DEFINE_FUNC("MetaMemFreeDebug");

	META_STATUS		metaStatus;
	void		   *pBuffer;
	XULONG		i;

	META_PRINT_DEBUG_5 (
					"-META_MEMORY_DEBUG- (metaContxt=0x%lx, ppBuffer=0x%lx, file=%s, function=%s, line=%d) starts.",
					metaContext,
					*ppBuffer,
					fileName,
					functionName,
					lineNum);

	/* saving the pointer */
	pBuffer = *ppBuffer;

	metaStatus = MetaMemFree(metaContext, ppBuffer);

	if (metaStatus == META_SUCCESS)
	{
		/* remove allocation data of this allocation */
		for (i=0U;i<MAX_ALLOC;i++)
		{
			if (allocationArray[i].address == pBuffer)
			{
				if (allocationArray[i].metaContext != metaContext)
				{
					META_PRINT_ERROR_3 ("the allocator of block[%d] is metaContext=0x%lx, but the "
										"releaser is metaContext=0x%lx",
										i,
										allocationArray[i].metaContext,
										metaContext);
					MetaMemStat();
					metaStatus = META_FAILURE;
				}

				META_PRINT_DEBUG_7 (
								"-META_MEMORY_DEBUG- FREEING: block[%d] (metaContext=0x%lx, address=0x%lx, size=%d, file=%s, function=%s, line=%d) ",
								i,
								allocationArray[i].metaContext,
								allocationArray[i].address,
								allocationArray[i].size,
								allocationArray[i].fileName,
								allocationArray[i].functionName,
								allocationArray[i].line);

				allocationArray[i].address = NULL;
				break;
			}
		}
		if (i==MAX_ALLOC)
		{
			META_PRINT_ERROR_0 ("-META_MEMORY_DEBUG- allocation data was not found.");
		}
	}
	else
	{
		META_PRINT_FATAL_0 ("-META_MEMORY_DEBUG- Failed to free memory");
	}
	/* print the memory map */
	for (i=0U;i<MAX_ALLOC;i++)
	{
		if (allocationArray[i].address != NULL)
		{
			META_PRINT_DEBUG_7 (
							"-META_MEMORY_DEBUG- block[%d] (metaContext=0x%lx, address=0x%lx, size=%d, file=%s, function=%s, line=%d) ",
							i,
							allocationArray[i].metaContext,
							allocationArray[i].address,
							allocationArray[i].size,
							allocationArray[i].fileName,
							allocationArray[i].functionName,
							allocationArray[i].line);
		}
	}

	return(metaStatus);
}
#endif

/*===========================================================================*/
META_STATUS MetaMemRequest	(META_MEMORY_CONNECTION_TYPE memoryConnectionType, XULONG allocSize)
{
	META_DEBUG_DEFINE_FUNC("MetaMemRequest");

	META_STATUS		metaStatus;
	XULONG		i;

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_3 ( "(allocSize=%lu, memoryConnectionType=%s [%d])",
						allocSize,
						MetaMemConnectionTypeToString(memoryConnectionType),
						memoryConnectionType);

	if (bMayAllocMem == XTRUE)
	{
		META_PRINT_FATAL_3( "MetaMemAllocAllBuffers was already called, so MetaMemRequest is not allowed any more. "
							"(allocSize=%lu, memoryConnectionType=%s [%d]).",
							allocSize,
							MetaMemConnectionTypeToString(memoryConnectionType),
							memoryConnectionType);

		MetaMemStat();
		metaStatus = META_FAILURE;
	}

	if (	(memoryConnectionType<=META_MEMORY_CONNECTION_TYPE_INVALID)
		||	(memoryConnectionType>=META_MEMORY_CONNECTION_TYPE_LAST))
	{
 		META_PRINT_FATAL_2 ("There is no memoryConnectionType %lu (allocSize=%d)",
							allocSize,
							memoryConnectionType);

		MetaMemStat();
		metaStatus = META_FAILURE;
	}

	if (aNumOfConnection[memoryConnectionType] == 0U)
	{
		META_PRINT_DEBUG_3( "There is no connection from the requested type, memory can't be marked. "
							"(allocSize=%lu, memoryConnectionType=%s [%d]) .",
							allocSize,
							MetaMemConnectionTypeToString(memoryConnectionType),
							memoryConnectionType);
	}

	if ((metaStatus == META_SUCCESS) && (aNumOfConnection[memoryConnectionType] != 0UL))
	{
		/* increase the memory requirment for the relvant connection type*/
		aMemoryPoolSize[memoryConnectionType] += allocSize;

		/* write the size and the amout of the request, to the array of requests */
		for (i=0UL; (i<MAX_ALLOCATION_SIZES) && (MemNeeds[i].allocationSize != allocSize); i++)
		{
			/* there is no entry with "our" size, using free record (=entry) */
			if (MemNeeds[i].allocationSize == 0U)
			{
				META_PRINT_DEBUG_2 ("allocating entry %lu, for size %lu", i, allocSize);
				MemNeeds[i].allocationSize = allocSize;
				break;
			}

		}
		if (i == MAX_ALLOCATION_SIZES)
		{
			META_PRINT_FATAL_4( "MAX_ALLOCATION_SIZES [%d] is too small, increase it "
								"(allocSize=%lu, memoryConnectionType=%s [%d]) .",
								MAX_ALLOCATION_SIZES,
								allocSize,
								MetaMemConnectionTypeToString(memoryConnectionType),
								memoryConnectionType);
			MetaMemStat();
			metaStatus = META_FAILURE;
		}
		else
		{
			/* increasing the memory request for the relevat size */
			MemNeeds[i].numOfAllocations += aNumOfConnection[memoryConnectionType];
		}
	}
	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaMemAllocAllBuffers	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaMemAllocAllBuffers");

	MALLOC_LIST_HEAD				*pMallocHeader;
	MALLOC_LIST_HEAD				*pPrevMallocHeader;
	MALLOC_HEAD						*pMallocBuffer;
	META_STATUS						metaStatus;
	XULONG							i;
	XULONG							j;
	XULONG							allocationSize;
	XULONG							allocationSizePaded;
	XULONG							numOfAllocationsSizes;
	XULONG							numOfAllocations;

	metaStatus				= META_SUCCESS;
	allocationSize			= 0U;
	numOfAllocationsSizes	= 0U;
	numOfAllocations		= 0U;

	META_PRINT_DEBUG_0 ( "start...");

	if (bMayAllocMem == XTRUE)
	{
		META_PRINT_FATAL_0( "MetaMemAllocAllBuffers was already called, can't performed twice");

		MetaMemStat();
		metaStatus = META_FAILURE;
	}
	else
	{
		bMayAllocMem = XTRUE;
	}

	for (i=0U; i<MAX_ALLOCATION_SIZES; i++)
	{
		/*
			It is assumed that all the non-zero allocationSizes are
			consecutive starting from the beginning of the array, so
			that if we reach one that is 0, we are done with all allocations.
		*/
		if (MemNeeds[i].allocationSize != 0U)
		{
			META_PRINT_DEBUG_3 ("allocating %lu bytes so far. allocationSize=%lu. numOfAllocations=%lu",
				allocationSize,
				MemNeeds[i].allocationSize,
				MemNeeds[i].numOfAllocations);
			/*	MSCQ1095714:Each memory allocation must be aligned to 4 bytes division.
				In MetaMwMemAlloc ()  memory requests are aligned to 4 bytes division
				Hence, our calculation for memory usage should, too, be aligned to 4 byets division.
				Otherwise, we will request less than used, and have a memory shortage.

				i.e. if we allocate is MetaMemAllocAllBuffers (our function) 7 bytes, eventually, when MetaMwMemAlloc is called,
				it will use 8 bytes (=aligned to 4 bytes division). Eventually this will lead to less memory than required.

				Hence, we add 3 to our mem request and zero the two most LSB.
				So, request of 7 bytes will lead to an 8 bytes requst, and so on.
			*/
			allocationSizePaded = MemNeeds[i].allocationSize + sizeof(XULONG) - 1U;
			allocationSizePaded >>= 2;
			allocationSizePaded <<= 2;
			allocationSize			+= allocationSizePaded*MemNeeds[i].numOfAllocations;
			numOfAllocations 		+= MemNeeds[i].numOfAllocations;
			numOfAllocationsSizes	= i+1U; /* i is based 0 */
		}
		else
		{
			/* all the used entry of this array are at the begin of it (there is no holes) */
			break;
		}
	}

	META_PRINT_WARN_3 ("Milestone : allocating %lu bytes, for %lu buffers of %lu different sizes",
		allocationSize,
		numOfAllocations,
		numOfAllocationsSizes);

	if (metaStatus == META_SUCCESS)
	{
		/*	Adding ContextDesc of current module, since it's NOT possible using MetaMemAlloc for allocating it (MetaMemAlloc requires ContextDesc
			to be initialized - making a "catch").
			ContextDesc will be allocated at the begining of the memory pool not inerupting the allocation for MetaMemAlloc callings		*/

		/* the memory requirement is sum of all the buffers plus the memory that is required for managing the memory,
			i.e. header per each allocation size and header per each allocation */
#if 0
		metaStatus = MetaMwInitMemPool (allocationSize +
										(	(numOfAllocationsSizes * sizeof(MALLOC_LIST_HEAD)) +
											(numOfAllocations * sizeof(MALLOC_HEAD))) +
											(sizeof(MEM_CONTEXT) * (ContextDescSize))); /* MISRA - adding brackets for misra*/
#else
        metaStatus = MetaMwInitMemPool (MemAllocPool,FUSION_MDI_MEMPOOL_REQUIREMENT);

#endif

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2(	"MetaMwInitMemPool failed, status = %s [%d]",
								MetaUtlStatusToString(metaStatus),
								metaStatus);
			MetaMemStat();
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaMwMemAlloc((sizeof(MEM_CONTEXT) * (ContextDescSize)), (void **) &ContextDesc);
		META_PRINT_DEBUG_1("ContextDesc[%lu] allocated", (ContextDescSize));

		if (metaStatus == META_SUCCESS)
		{
			for (i=0U; i<(ContextDescSize); i++)
			{
				ContextDesc[i].conHandle		= META_NULL_HANDLE;
				ContextDesc[i].bIsUsed			= XFALSE;
				ContextDesc[i].memoryConnectionType = META_MEMORY_CONNECTION_TYPE_INVALID;
				ContextDesc[i].usedMemory		= 0U;
			}
		}

		else
		{
			META_PRINT_FATAL_2(	"MetaMwMemAlloc failed, status = %s [%d]",
								MetaUtlStatusToString(metaStatus),
								metaStatus);
			MetaMemStat();
		}

	}

	if (metaStatus == META_SUCCESS)
	{
		/* assuming that META_NULL_HANDLE represents shared memory
			(as it will never be used for a real META_CONTEXT) */
		metaStatus = MetaMemAllocateContext (META_NULL_HANDLE, META_MEMORY_CONNECTION_TYPE_SHARED);
	}

	/* split the whole buffer chunk to pieces */
	for (i=0UL; (i<numOfAllocationsSizes) && (metaStatus == META_SUCCESS); i++)
	{
		/*
		  Find the list header, if it already exists, for blocks of this size.
		  pMallocListHead points to the block with the smallest blockSize
		 */
		pMallocHeader		= pMallocListHead;
		pPrevMallocHeader	= NULL;

		while ((pMallocHeader != NULL) &&
			   (pMallocHeader->blockSize < MemNeeds[i].allocationSize))
		{
			pPrevMallocHeader	= pMallocHeader;
			pMallocHeader = pMallocHeader->pNextHead;
		}

		/*
		  If no list header for this size was found, allocate one and insert it into
		  the list.
		 */
		if	(	(pMallocHeader == NULL)
			||	(pMallocHeader->blockSize > MemNeeds[i].allocationSize))
		{
			metaStatus = MetaMwMemAlloc(sizeof(MALLOC_LIST_HEAD), (void **) &pMallocHeader);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_4 ("MetaMwMemAlloc failed to allocate %d bytes, status = %s [%u] allocSize=%lu",
									sizeof(MALLOC_LIST_HEAD),
									MetaUtlStatusToString(metaStatus),
									metaStatus,
									MemNeeds[i].allocationSize);
				MetaMemStat();
			}

			if (metaStatus == META_SUCCESS)
			{
				pMallocHeader->blockSize		= MemNeeds[i].allocationSize;
				pMallocHeader->numberAllocated	= 0U;
				pMallocHeader->pFreeHead		= NULL;
				if (pPrevMallocHeader == NULL)
				{
					pMallocHeader->pNextHead	= pMallocListHead;
					pMallocListHead 			= pMallocHeader;
				}
				else
				{
					pMallocHeader->pNextHead		= pPrevMallocHeader->pNextHead;
					pPrevMallocHeader->pNextHead	= pMallocHeader;
				}
				META_PRINT_DEBUG_2( "allocated header for %lu at 0x%08lx.",
							  MemNeeds[i].allocationSize,
							  (XULONG) pMallocHeader);
			}
		}

		/* alloc the memory block itself */
		for (j=0U; (j<MemNeeds[i].numOfAllocations) && (metaStatus == META_SUCCESS); j++)
		{
			metaStatus = MetaMwMemAlloc((pMallocHeader->blockSize + sizeof(MALLOC_HEAD)), (void **)(&pMallocBuffer));
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_4 ("MetaMwMemAlloc failed to allocate %lu bytes, status = %s [%u] allocSize=%lu",
									pMallocHeader->blockSize + sizeof(*pMallocBuffer),
									MetaUtlStatusToString(metaStatus),
									metaStatus,
									MemNeeds[i].allocationSize);
				MetaMemStat();
			}

			if (metaStatus == META_SUCCESS)
			{
				pMallocHeader->numberAllocated++;
				META_PRINT_DEBUG_2( "allocated block for %lu at 0x%08lx.",
							  pMallocHeader->blockSize,
							  (XULONG) pMallocBuffer);

				/* add the new allocation to the head of the list */
				pMallocBuffer->next = pMallocHeader->pFreeHead;
				pMallocHeader->pFreeHead = pMallocBuffer;
			}
		}
	}
	MetaMemStat();
	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaMemAllocateContext (META_CONTEXT metaContext, META_MEMORY_CONNECTION_TYPE memoryConnectionType)
{
	META_DEBUG_DEFINE_FUNC("MetaMemAllocateContext");

	META_STATUS 	metaStatus;
	XULONG			i;
	XULONG			numOfConnections;

	META_PRINT_DEBUG_3 ("metaContext = 0x%lx, memoryConnectionType = %s [%d]",
		metaContext,
		MetaMemConnectionTypeToString(memoryConnectionType),
		memoryConnectionType);

	metaStatus = META_SUCCESS;
	numOfConnections = 0U;

	/* verify that we allowed to allocate more connections from the requested type*/
	for (i=0ul; i<(ContextDescSize); i++)
	{
		if (	(ContextDesc[i].bIsUsed == XTRUE)
			&&	(ContextDesc[i].memoryConnectionType == memoryConnectionType))
		{
			numOfConnections++;
		}
	}
	if (numOfConnections >= aNumOfConnection[memoryConnectionType])
	{
		META_PRINT_ERROR_4 ("metaContext = 0x%lx, memoryConnectionType = %s [%d], there "
			"are already %lu connection from this type. Can't allocate one more",
			metaContext,
			MetaMemConnectionTypeToString(memoryConnectionType),
			memoryConnectionType,
			numOfConnections);
		MetaMemStat();
		metaStatus = META_FAILURE;
	}

	if (metaStatus == META_SUCCESS)
	{
		for (i=0u; i<(ContextDescSize); i++)
		{
			if (ContextDesc[i].bIsUsed == XFALSE)
			{
				ContextDesc[i].bIsUsed 					= XTRUE;
				ContextDesc[i].conHandle				= metaContext;
				ContextDesc[i].memoryConnectionType		= memoryConnectionType;
				ContextDesc[i].usedMemory				= 0U;

				META_PRINT_WARN_4 ("Milestone : context %lu, was allocated for META_CONTEXT 0x%lx, memoryConnectionType %s [%d]",
					i,
					metaContext,
					MetaMemConnectionTypeToString(memoryConnectionType),
					memoryConnectionType);
				break;
			}
		}

		if (i== (ContextDescSize))
		{
			metaStatus = META_FAILURE;
			META_PRINT_ERROR_3 ("there is no free memContext for metaContext 0x%lx, pMemoryContext %s[%d]",
				metaContext,
				MetaMemConnectionTypeToString(memoryConnectionType),
				memoryConnectionType);
			MetaMemStat();
		}
	}

	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaMemDeallocateContext (META_CONTEXT metaContext)
{
	META_DEBUG_DEFINE_FUNC("MetaMemDeallocateContext");

	META_STATUS metaStatus;
	MEM_CONTEXT *pMemoryContext;

	metaStatus = getContext(metaContext, &pMemoryContext);

	if (metaStatus == META_SUCCESS)
	{
		if (pMemoryContext->usedMemory != 0U)
		{
			META_PRINT_ERROR_4 ("usedMemory [%lu] != 0. META_CONTEXT = 0x%lx, memoryConnection %s [%d]",
				pMemoryContext->usedMemory,
				metaContext,
				MetaMemConnectionTypeToString(pMemoryContext->memoryConnectionType),
				pMemoryContext->memoryConnectionType);

			MetaMemStat ();
			metaStatus = META_FAILURE;
		}

		META_PRINT_DEBUG_3 ("freeing META_CONTEXT 0x%lx, memoryConnection %s [%d]",
			metaContext,
			MetaMemConnectionTypeToString(pMemoryContext->memoryConnectionType),
			pMemoryContext->memoryConnectionType);

		pMemoryContext->conHandle 		= META_NULL_HANDLE;
		pMemoryContext->bIsUsed			= XFALSE;
		pMemoryContext->memoryConnectionType = META_MEMORY_CONNECTION_TYPE_INVALID;
		pMemoryContext->usedMemory		= 0U;
	}
	else
	{
		META_PRINT_ERROR_1 ("can't find metaContext 0x%lx", metaContext);
	}

	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaMemUpdateMemoryConnectionType (META_CONTEXT			metaContext,
											   META_ACTION_TYPE		actionType)
{
	META_DEBUG_DEFINE_FUNC("MetaMemUpdateMemoryConnectionType");

	META_STATUS		metaStatus;
	MEM_CONTEXT		*pMemoryContext;

	META_PRINT_DEBUG_2 ("metaContext = 0x%lx, actionType = %d",
						metaContext,
						actionType);

	metaStatus = getContext(metaContext, &pMemoryContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1 ("getContext failed, metaContext=0x%lx",
							metaContext);
	}
	else
	{
		/*	Update the memory connection type to fit the new memory requirements - for a case
			where a connection type with a larger memory requirements joins an existing type.
			The memory allocation will not fail since the "chosen" type is checked according to
			the maximum memory allowed for a connection type.
			For example: recording that joins and existing playback. Without updating the
			connection type the allocation will fail because the useedMemory
			for record connection type will be bigger than the maximum memory
			allowed for playback connection type.
		*/
		if (actionType & META_ACTION_TYPE_RECORD)
		{
			pMemoryContext->memoryConnectionType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD;
		}
		else if (actionType & META_ACTION_TYPE_GC)
		{
			pMemoryContext->memoryConnectionType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC;
		}
		else
		{
			if (actionType & META_ACTION_TYPE_PLAYBACK)
			{
				pMemoryContext->memoryConnectionType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_PLAYBACK;
			}
		}

		if (pMemoryContext->usedMemory > aMemoryPoolSize[pMemoryContext->memoryConnectionType])
		{
			META_PRINT_ERROR_4 ("usedMemory [%lu] (for this connetion) will be bigger than the maximum "
								"memory allowed [%lu] for this connction type [=%s], metaContext=0x%lx",
								pMemoryContext->usedMemory,
								aMemoryPoolSize[pMemoryContext->memoryConnectionType],
								MetaMemConnectionTypeToString(pMemoryContext->memoryConnectionType),
								metaContext);
			MetaMemStat();
			metaStatus = META_FAILURE;
		}
	}

	return (metaStatus);
}

/*===========================================================================*/
void MetaMemUpdateMaxRecordDescriptorSize (XULONG bufferSize)
{
	META_DEBUG_DEFINE_FUNC("MetaMemUpdateMaxRecordDescriptorSize");

	if (bufferSize > MaxRecordDescriptorSize)
	{
		META_PRINT_DEBUG_2 ("updating MaxRecordDescriptorSize, %lu->%lu", MaxRecordDescriptorSize, bufferSize);
		MaxRecordDescriptorSize = bufferSize;
	}
}

/*===========================================================================*/
void MetaMemGetMaxRecordDescriptorSize (XULONG *bufferSize)
{
	if (bufferSize != NULL)
	{
		*bufferSize = MaxRecordDescriptorSize;
	}
}

/******************************************************************************
 *
 * setNumOfConnectionsByParameter -- update the number of connection per type
 *
 * This function reads a parameter from meta_param and updates the number of connections for the
 * connection type that are impacted by this parameter.
 *
 * INPUTS
 *		paramsType			parameter type
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/
META_STATUS static setNumOfConnectionsByParameter(META_PARAMS_TYPE paramsType)
{
	META_DEBUG_DEFINE_FUNC("setNumOfConnectionsByParameter");

	META_STATUS		metaStatus;
	XULONG			*pNumOfConnection;

	META_PRINT_DEBUG_2 ("paramsType = %s [%d]", MetaParamsTypeToString(paramsType), paramsType);

	metaStatus = MetaParGetParameter(paramsType,(void**)&pNumOfConnection);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_4("MetaParGetParameter failed to get %s [%d] value. status=%s [%d]",
			MetaParamsTypeToString(paramsType),
			paramsType,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{
		switch (paramsType)
		{
			case META_PARAMS_TYPE_NUM_OF_RECORDING:
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD] = *pNumOfConnection;
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD] = *pNumOfConnection;
				break;
			case META_PARAMS_TYPE_NUM_OF_GC:
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC] = *pNumOfConnection;
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC] = *pNumOfConnection;
				break;
			case META_PARAMS_TYPE_NUM_OF_IMPORT_SESSION:
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT] = *pNumOfConnection;
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT] = *pNumOfConnection;
				break;
			case META_PARAMS_TYPE_NUM_OF_BDL_SESSION:
				/* allocate dummy context for BDL - META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED
				Accordig to Jonathan Gruenhut (VRM-2/2011) the code in vrm is limited to 1 	BDL session simultaneously */

				/* multiple by two, since for each BDL connection two session will be allocated, one for the master and
					the second for the minimal playback context. */
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED] += (*pNumOfConnection)*2U;
				break;
			case META_PARAMS_TYPE_NUM_OF_PLAYBACK_TO_NETWORK:
				/* multiple by two, since for each playback to network connection two session will be allocated, one for the master and
					the second for the minimal playback context. */
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED] += (*pNumOfConnection)*2U;
				break;
			case META_PARAMS_TYPE_NUM_OF_LIVE_TO_CLIENT:
				/* multiple by 4, since for each client may have 2 lives (picture in picture) and each live needs two sessions,
					master & minimal playback */
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED] += (*pNumOfConnection)*4U;
				break;
			case META_PARAMS_TYPE_NUM_OF_MINIMAL_PLAY:
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_MASTER_OF_GENERAL] = *pNumOfConnection;
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL] = *pNumOfConnection;
				break;
			case META_PARAMS_TYPE_NUM_OF_PLAYBACK:
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_MASTER_OF_PLAYBACK] = *pNumOfConnection;
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK] = *pNumOfConnection;
				break;
			case META_PARAMS_TYPE_MAX_SUBSTITUTED_PLAYBACKS:
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_MASTER_OF_CLEAR_PLAYBACK] = *pNumOfConnection;
				aNumOfConnection[META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK] = *pNumOfConnection;
				break;
			default:
				META_PRINT_ERROR_1 ("paramsType = %d is not supported", paramsType);
				metaStatus = META_FAILURE;
				break;
		}
	}

	return metaStatus;
}

/******************************************************************************
 *
 * getContext -- get the module context
 *
 *
 * INPUTS
 *		metaContext			metaContext number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppMemoryContext		-> mem context handle
 *
 ******************************************************************************/
META_STATUS static getContext (META_CONTEXT metaContext, MEM_CONTEXT **ppMemoryContext)
{
	META_DEBUG_DEFINE_FUNC("getContext");

	META_STATUS 	metaStatus;
	XULONG			i;

	metaStatus = META_SUCCESS;

	for (i=0u; i<(ContextDescSize); i++)
	{
		if ((ContextDesc[i].bIsUsed == XTRUE) && (ContextDesc[i].conHandle == metaContext))
		{
			*ppMemoryContext = &(ContextDesc[i]);
			META_PRINT_DEBUG_2 ("metaContext = 0x%lx, index=%lu",metaContext, i);
			break;
		}
	}

	if (i == (ContextDescSize))
	{
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_1 ("can't find memContext for metaContext 0x%lx",metaContext);
		*ppMemoryContext = NULL;
		MetaMemStat();
	}

	return metaStatus;
}

/*===========================================================================*/
void MetaMemStat (void)
{
#ifndef META_NON_DEBUG
	META_DEBUG_DEFINE_FUNC("MetaMemStat");

	int 				i;
	XULONG 				poolSize;
	MALLOC_LIST_HEAD	*pMallocHeader;
	MALLOC_HEAD			*pMallocBuffer;

	if (ContextDesc != NULL)
	{
		poolSize = 0U;

		for (i=0; i<(ContextDescSize); i++)
		{
			if (ContextDesc[i].bIsUsed == XTRUE)
			{
				META_PRINT_WARN_5 ("Milestone : context %d, is allocated for META_CONTEXT %#x, memoryConnection %s [%d], memoryUsed=%d",
					i,
					ContextDesc[i].conHandle,
					MetaMemConnectionTypeToString(ContextDesc[i].memoryConnectionType),
					ContextDesc[i].memoryConnectionType,
					ContextDesc[i].usedMemory);
			}
			else
			{
				META_PRINT_WARN_1 ("Milestone : context %d, is not allocated",i);
			}
		}

		for (i=(META_MEMORY_CONNECTION_TYPE_INVALID+1); i<META_MEMORY_CONNECTION_TYPE_LAST; i++)
		{
			META_PRINT_WARN_3 ("Milestone : pool size for %s [%d] is %d",
				MetaMemConnectionTypeToString(i),
				i,
				aMemoryPoolSize[i]);

			poolSize += aMemoryPoolSize[i]*aNumOfConnection[i];
		}
		META_PRINT_WARN_1 ("Milestone : total memory pool size is %d",poolSize);

		for (i=(META_MEMORY_CONNECTION_TYPE_INVALID+1); i<META_MEMORY_CONNECTION_TYPE_LAST; i++)
		{
			META_PRINT_WARN_3 ("Milestone : num of connection for %s [%d] is %d",
				MetaMemConnectionTypeToString(i),
				i,
				aNumOfConnection[i]);
		}

		/*
		  For each size block, print the numbers of allocated and free blocks.
		 */
		pMallocHeader = pMallocListHead;
		while (pMallocHeader != NULL)
		{
			i = 0;
			pMallocBuffer = pMallocHeader->pFreeHead;
			while (pMallocBuffer != NULL)
			{
				if (i++ >= (int)pMallocHeader->numberAllocated)
				{
					/*
					  The number of free blocks is greater than the number
					  allocated, so the free list must have been corrupted!
					 */
					META_PRINT_FATAL_1( "Malloc free list length > number allocated %u!",
								  pMallocHeader->numberAllocated);
					break;
				}
				pMallocBuffer = pMallocBuffer->next;
			}
			META_PRINT_DEBUG_3( "Milestone : %u allocated blocks, %u of them free, of size %d",
						  pMallocHeader->numberAllocated,
						  i,
						  pMallocHeader->blockSize);
			pMallocHeader = pMallocHeader->pNextHead;
		}
#ifdef META_MEMORY_DEBUG
		for (i=0U;i<MAX_ALLOC;i++)
		{
			if (allocationArray[i].address != NULL)
			{
				META_PRINT_WARN_7 (
								"-META_MEMORY_DEBUG- block[%d] (metaContext=%#x, address=%#x, size=%d, file=%s, function=%s, line=%d) ",
								i,
								allocationArray[i].metaContext,
								allocationArray[i].address,
								allocationArray[i].size,
								allocationArray[i].fileName,
								allocationArray[i].functionName,
								allocationArray[i].line);
			}
		}
#endif
	}
	else
	{
		META_PRINT_DEBUG_0(	"ContextDesc = null, preventing any printings of memory allocations. "
							"Probably since MetaMemAllocAllBuffers has not been called yet!");
	}
#endif
}

#ifndef META_NON_DEBUG
/*===========================================================================*/
const char *MetaMemConnectionTypeToString(META_MEMORY_CONNECTION_TYPE memoryConnectionType)
{
	META_DEBUG_DEFINE_FUNC("MetaMemConnectionTypeToString");

	const char	*returnConnectionString;

	if (   (memoryConnectionType < META_MEMORY_CONNECTION_TYPE_INVALID)
		|| (memoryConnectionType > META_MEMORY_CONNECTION_TYPE_LAST)
	   )
	{
		META_PRINT_ERROR_1(
					 "invalid connection = %d",
					 memoryConnectionType);

		returnConnectionString = "unknownString";
	}
	else
	{
		returnConnectionString = aMetaMemoryConnectionStrings[memoryConnectionType];
	}

	return (returnConnectionString);
}
#endif

