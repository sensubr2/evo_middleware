/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup sd_event sd_event
 * @{
 */
/**
 * 
 * @file   sd_event.c
 * @author Keren Tal
 * @date   Sun Mar 22 14:31:31 2009
 * 
 * @brief  Handle signaling events pool
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    
#include <string.h> /* for memset() */

/* project include files */	
#include "asmlib_sd_common.h"					    
#include "asmlib_sd_event.h"
#include "asmlib_sd_caps.h"
#include "asmlib_sd_os_port.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define SD_EVENT_ILLEGAL_ENTRY 0xFFFFFFFFu

typedef struct _SD_EVENT_ENTRY
{
    ASMLIB_SD_EVENT      sd_event;
    bool         is_valid;
    ASM_SESSION_EVENT_TYPE event_type; 
    uint32_t        splice_entry;
    uint32_t        index_entry;
    uint32_t        rules_entry;
} SD_EVENT_ENTRY;

typedef struct _SD_SPLICE_EVENT_ENTRY
{
    bool           is_valid;
    ASMLIB_SD_SPLICE_EVENT splice_event;
} SD_SPLICE_EVENT_ENTRY;

typedef struct _SD_INDEX_EVENT_ENTRY
{
    bool           is_valid;
    ASMLIB_SD_INDEX_EVENT  index_event;
} SD_INDEX_EVENT_ENTRY;

typedef struct _SD_RULES_EVENT_ENTRY
{
    bool           is_valid;
    ASMLIB_SD_RULES_EVENT  rules_event;
} SD_RULES_EVENT_ENTRY;

static uint32_t nMaxSpliceEvents=0u;
static uint32_t nMaxIndexEvents=0u;
static uint32_t nMaxRulesEvents=0u;
static uint32_t nMaxEvents=0u;
static SD_EVENT_ENTRY        *SdEventsPool;              /*!< @brief signaling event to send to client. */
static SD_SPLICE_EVENT_ENTRY *SdSpliceEventsPool; /*!< @brief splice events' buffers pool. */
static SD_INDEX_EVENT_ENTRY  *SdIndexEventsPool;   /*!< @brief index events' buffers pool. */
static SD_RULES_EVENT_ENTRY  *SdRulesEventsPool;   /*!< @brief rules events' buffers pool. */
static MEMMAN_API_MemoryPoolHandle* DsdMemoryPool = NULL;
static MEMMAN_API_Allocator* DsdSdEventsPoolAllocator = NULL;
static MEMMAN_API_Allocator* DsdSdSpliceEventsPoolAllocator = NULL;
static MEMMAN_API_Allocator* DsdSdIndexEventsPoolAllocator = NULL;
static MEMMAN_API_Allocator* DsdSdRulesEventsPoolAllocator = NULL;

#define CAST_SD_EVENT_TO_SD_EVENT_ENTRY(p_sd_event) \
    ((SD_EVENT_ENTRY*) ((char*)(p_sd_event)))

ASM_DEFINE_LOGGING_ID

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/


/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_EVENT_Init(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_EVENT_Init");

	nMaxSpliceEvents=SD_GetMaxSpliceEvents();
	nMaxIndexEvents=SD_GetMaxIndexEvents();
	nMaxRulesEvents=SD_GetMaxRulesEvents();
	nMaxEvents=SD_GetMaxEvents();
	DsdMemoryPool = GetDsdMemoryPoolHandle();
	
	ASM_LOG_LOW_REPORT_4("nMaxSpliceEvents=%d nMaxIndexEvents=%d nMaxRulesEvents=%d nMaxEvents=%d",
		nMaxSpliceEvents,nMaxIndexEvents,nMaxRulesEvents,nMaxEvents);
	
	/* init SdEventsPool */
	DsdSdEventsPoolAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_EVENT_ENTRY)))/* elemSize */,
		nMaxEvents/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(DsdSdEventsPoolAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	SdEventsPool = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdSdEventsPoolAllocator);
	if(SdEventsPool == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
    memset(SdEventsPool, 0, (size_t)(nMaxEvents*sizeof(SD_EVENT_ENTRY)));
	
	/* init SdSpliceEventsPool */
	DsdSdSpliceEventsPoolAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_SPLICE_EVENT_ENTRY)))/* elemSize */,
		nMaxSpliceEvents/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(DsdSdSpliceEventsPoolAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	SdSpliceEventsPool = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdSdSpliceEventsPoolAllocator);
	if(SdSpliceEventsPool == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
    memset(SdSpliceEventsPool, 0, (size_t)(nMaxSpliceEvents*sizeof(SD_SPLICE_EVENT_ENTRY)));

	/* init SdIndexEventsPool */
	DsdSdIndexEventsPoolAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_INDEX_EVENT_ENTRY)))/* elemSize */,
		nMaxIndexEvents/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(DsdSdIndexEventsPoolAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	SdIndexEventsPool = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdSdIndexEventsPoolAllocator);
	if(SdIndexEventsPool == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
    memset(SdIndexEventsPool, 0, (size_t)(nMaxIndexEvents*sizeof(SD_INDEX_EVENT_ENTRY)));

	/* init SdRulesEventsPool */
	DsdSdRulesEventsPoolAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_RULES_EVENT_ENTRY)))/* elemSize */,
		nMaxRulesEvents/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(DsdSdRulesEventsPoolAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	SdRulesEventsPool = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdSdRulesEventsPoolAllocator);
	if(SdRulesEventsPool == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
    memset(SdRulesEventsPool, 0, (size_t)(nMaxRulesEvents*sizeof(SD_RULES_EVENT_ENTRY)));

ASM_EXIT_POINT
		
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_EVENT_Term(void)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_EVENT_Term");

	/* validity check */
	if((DsdMemoryPool == NULL) || (SdEventsPool == NULL) || (DsdSdEventsPoolAllocator == NULL)
		|| (SdSpliceEventsPool==NULL) || (DsdSdSpliceEventsPoolAllocator==NULL)
		|| (SdIndexEventsPool==NULL) || (DsdSdIndexEventsPoolAllocator==NULL)
		|| (SdRulesEventsPool==NULL) || (DsdSdRulesEventsPoolAllocator==NULL))
	{
		stat = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
		ASM_ERR_OK_GO(stat);
	}

	
	/* deallocate SdEventsPool */
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdSdEventsPoolAllocator, SdEventsPool);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	SdEventsPool=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdSdEventsPoolAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdSdEventsPoolAllocator = NULL;
	nMaxEvents = 0U;

	/* deallocate SdSpliceEventsPool */
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdSdSpliceEventsPoolAllocator, SdSpliceEventsPool);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	SdSpliceEventsPool=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdSdSpliceEventsPoolAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdSdSpliceEventsPoolAllocator = NULL;
	nMaxSpliceEvents = 0U;

	/* deallocate SdIndexEventsPool */
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdSdIndexEventsPoolAllocator, SdIndexEventsPool);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	SdIndexEventsPool=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdSdIndexEventsPoolAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdSdIndexEventsPoolAllocator = NULL;
	nMaxIndexEvents = 0U;

	/* deallocate SdRulesEventsPool */
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdSdRulesEventsPoolAllocator, SdRulesEventsPool);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	SdRulesEventsPool=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdSdRulesEventsPoolAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdSdRulesEventsPoolAllocator = NULL;
	nMaxRulesEvents = 0U;

	DsdMemoryPool = NULL;
	
ASM_EXIT_POINT

    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS SD_EVENT_AllocateEventBuffer(
     ASM_SESSION_EVENT_TYPE   event_type,
     ASMLIB_SD_EVENT      **pp_event_buf)
{
    SYSTEM_STATUS status       = ASM_COMMON_STATUS_FAILURE;
    uint32_t  i            = 0u;
    uint32_t  event_entry  = SD_EVENT_ILLEGAL_ENTRY;
    uint32_t  splice_entry = SD_EVENT_ILLEGAL_ENTRY;
    uint32_t  index_entry  = SD_EVENT_ILLEGAL_ENTRY;
    uint32_t  rules_entry  = SD_EVENT_ILLEGAL_ENTRY;

	DIAG_DECLARE_FUNCTION("SD_EVENT_AllocateEventBuffer");

    *pp_event_buf = NULL;

    for (i = 0u; i < nMaxEvents; i++)
    {
	if (SdEventsPool[i].is_valid == false)
	{
	    event_entry = i;
	    break;
	}
    }
	ASM_ERR_AB(event_entry != SD_EVENT_ILLEGAL_ENTRY);
    
    if ((uint32_t)event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
    {
	for (i = 0u; i < nMaxSpliceEvents; i++)
	{
	    if (SdSpliceEventsPool[i].is_valid == false)
	    {
		splice_entry = i;
		break;
	    }
	}
	ASM_ERR_AB(splice_entry != SD_EVENT_ILLEGAL_ENTRY);
    }
    
    if ((uint32_t)event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT)
    {
	for (i = 0u; i < nMaxIndexEvents; i++)
	{
	    if (SdIndexEventsPool[i].is_valid == false)
	    {
		index_entry = i;
		break;
	    }
	}
	ASM_ERR_AB(index_entry != SD_EVENT_ILLEGAL_ENTRY);
    }
    
    if ((uint32_t)event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)
    {
	for (i = 0u; i < nMaxRulesEvents; i++)
	{
	    if (SdRulesEventsPool[i].is_valid == false)
	    {
		rules_entry = i;
		break;
	    }
	}
	ASM_ERR_AB(rules_entry != SD_EVENT_ILLEGAL_ENTRY);
    }

    /* if we got till here, we can allocate the entries that were found */
    SdEventsPool[event_entry].is_valid = true;
    SdEventsPool[event_entry].event_type = event_type;
    SdEventsPool[event_entry].splice_entry = splice_entry;
    SdEventsPool[event_entry].index_entry = index_entry;
    SdEventsPool[event_entry].rules_entry = rules_entry;

    if ((uint32_t)event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
    {
	SdSpliceEventsPool[splice_entry].is_valid = true;
	SdEventsPool[event_entry].sd_event.signaling_data.p_splice_event = 
	    &(SdSpliceEventsPool[splice_entry].splice_event);
    }
    else
    {
	SdEventsPool[event_entry].sd_event.signaling_data.p_splice_event = NULL;
    }

    if ((uint32_t)event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT)
    {
	SdIndexEventsPool[index_entry].is_valid = true;
	SdEventsPool[event_entry].sd_event.signaling_data.p_index_event = 
	    &(SdIndexEventsPool[index_entry].index_event);
    }
    else
    {
	SdEventsPool[event_entry].sd_event.signaling_data.p_index_event = NULL;
    }
    
    if ((uint32_t)event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)
    {
	SdRulesEventsPool[rules_entry].is_valid = true;
	SdEventsPool[event_entry].sd_event.signaling_data.p_rules_event = 
	    &(SdRulesEventsPool[rules_entry].rules_event);
    }
    else
    {
	SdEventsPool[event_entry].sd_event.signaling_data.p_rules_event = NULL;
    }

    ASM_LOG_HIGH_REPORT_6("found event to allocate slot=%lu (p_event=%p), type=%s, "
		    "splice=%lu, index=%lu, rules=%lu.",
		    event_entry, &(SdEventsPool[event_entry].sd_event),
		    ASM_SESSION_EVENT_TYPE_2_STR(event_type),
		    splice_entry, 
		    index_entry, 
		    rules_entry);

    *pp_event_buf = &(SdEventsPool[event_entry].sd_event);

    status = ASM_COMMON_STATUS_OK;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_EVENT_ReleaseEventBuffer(
     const ASMLIB_SD_EVENT       *p_event_buf)
{
    SYSTEM_STATUS         status = ASM_COMMON_STATUS_FAILURE;
    SD_EVENT_ENTRY *p_sd_event_entry = NULL;
	uint32_t i=0u;

	DIAG_DECLARE_FUNCTION("SD_EVENT_ReleaseEventBuffer");

    ASM_LOG_HIGH_REPORT_1("release p_event = %p", p_event_buf);

    /*p_sd_event_entry = CAST_SD_EVENT_TO_SD_EVENT_ENTRY(p_event_buf);*/
    for(i=0u; i<nMaxEvents; i++)
	{
		if ((SdEventsPool[i].is_valid) && (&(SdEventsPool[i].sd_event)==p_event_buf)) 
		{
			p_sd_event_entry = &(SdEventsPool[i]);
			break;
		}
	}
	ASM_ERR_AB(p_sd_event_entry!=NULL);

    if ((uint32_t)p_sd_event_entry->event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
    {
		SdSpliceEventsPool[p_sd_event_entry->splice_entry].is_valid = false;
		memset(&(SdSpliceEventsPool[p_sd_event_entry->splice_entry]),
			0,
			sizeof(SD_SPLICE_EVENT_ENTRY));
    }
	
    if ((uint32_t)p_sd_event_entry->event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT)
    {
		SdIndexEventsPool[p_sd_event_entry->index_entry].is_valid = false;
		memset(&(SdIndexEventsPool[p_sd_event_entry->index_entry]),
			0,
			sizeof(SD_INDEX_EVENT_ENTRY));
    }

    if ((uint32_t)p_sd_event_entry->event_type & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)
    {
		SdRulesEventsPool[p_sd_event_entry->rules_entry].is_valid = false;
		memset(&(SdRulesEventsPool[p_sd_event_entry->rules_entry]),
			0,
			sizeof(SD_RULES_EVENT_ENTRY));
    }
	
    p_sd_event_entry->is_valid = false;
    memset(&(p_sd_event_entry->sd_event), 0, sizeof(ASMLIB_SD_EVENT));
    
    status = ASM_COMMON_STATUS_OK;
	
	ASM_EXIT_POINT
    return status;
}

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/


/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup sd_event
 */
