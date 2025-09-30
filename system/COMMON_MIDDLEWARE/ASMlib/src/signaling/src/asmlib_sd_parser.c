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

/** @addtogroup sd_parser sd_parser
 * @{
 */
/**
 * 
 * @file   sd_parser.c
 * @author Keren Tal
 * @date   Tue Dec 30 21:14:38 2008
 * 
 * @brief  Parser Generic module
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <string.h> /* for memset() */

/* project include files */						    
#include "asmlib_sd_parser.h"
#include "asmlib_sd_parser_port.h"
#include "asmlib_sd_common.h"
#include "asmlib_sd_os_port.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

typedef struct _SD_PARSER_ENTRY
{
    bool     is_valid;
    SD_PARSER parser;
} SD_PARSER_ENTRY;

static uint32_t sd_max_parsers=0u;
static SD_PARSER_ENTRY *SdParserPool;
static MEMMAN_API_MemoryPoolHandle* DsdMemoryPool = NULL;
static MEMMAN_API_Allocator* DsdSdParsersPoolAllocator = NULL;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static SYSTEM_STATUS ParseInPointEventFromOutPoint(
      const SD_PARSER         *p_this,
     ASMLIB_SD_SPLICE_EVENT   *p_splice_in_point_event);

static SYSTEM_STATUS CalcNewPtsFromPtsAndDuration(
      xint64_t start_pts,
      xint64_t   duration,
     xint64_t *p_new_pts);

static SD_PARSER_ENTRY *SdParserFindEntryByParserP(const SD_PARSER           *p_this);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_Init(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_PARSER_Init");

	sd_max_parsers=SD_GetMaxAsmlibSessions()*SD_GetMaxAsmlibSessionsInSharedSession();/*SD_MAX_SESSIONS * SD_MAX_CONN_SESSIONS_IN_SHARED_SESSION*/
	ASM_LOG_LOW_REPORT_1("Start.sd_max_parsers=%d",sd_max_parsers);
	DsdMemoryPool = GetDsdMemoryPoolHandle();
	/* init SdParsersPool */
	DsdSdParsersPoolAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof( SD_PARSER_ENTRY)))/* elemSize */,
		sd_max_parsers/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(DsdSdParsersPoolAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	SdParserPool = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdSdParsersPoolAllocator);
	if(SdParserPool == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	memset(SdParserPool,0,(size_t)(sizeof(SD_PARSER_ENTRY)*sd_max_parsers));
    /* init all parser types */
    status = SD_PARSER_PORT_Init();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_Term(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_PARSER_Term");

    /* term all parser types */
    status = SD_PARSER_PORT_Term();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	/* validity check */
	if((DsdMemoryPool == NULL) || (SdParserPool == NULL) || (DsdSdParsersPoolAllocator == NULL))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	/* deallocate SdEventsPool */
	status = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdSdParsersPoolAllocator, SdParserPool);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	SdParserPool=NULL;
	status = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdSdParsersPoolAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	DsdSdParsersPoolAllocator = NULL;
	sd_max_parsers = 0U;
	
	DsdMemoryPool = NULL;
	
	ASM_EXIT_POINT

    return status;

}

/*===========================================================================*/
SD_PARSER *SD_PARSER_Construct(void)
{
    uint32_t     i            = 0u;
    SD_PARSER *p_parser = NULL;

	DIAG_DECLARE_FUNCTION("SD_PARSER_Construct");

	ASM_LOG_LOW_REPORT_0("Start.");
    /* allocate entry in the array for the parser */
    for (i = 0u; i < sd_max_parsers; i++)
    {
	if (SdParserPool[i].is_valid == false)
	{
	    p_parser = &(SdParserPool[i].parser);
	    SdParserPool[i].is_valid = true;
	    break;
	}
    }

    if (p_parser == NULL)
    {
		ASM_LOG_ERROR_0("Failed to allocate parser");
		ASM_ERR_AB(p_parser!=NULL);
    }
    else
    {
		memset(p_parser, 0, sizeof(SD_PARSER));
    }
    
	ASM_EXIT_POINT

    return p_parser;
}

/*===========================================================================*/
void SD_PARSER_Destruct(
     const SD_PARSER           *p_this)
{
    SD_PARSER_ENTRY *p_parser_entry = NULL;

	DIAG_DECLARE_FUNCTION("SD_PARSER_Destruct");

	ASM_LOG_LOW_REPORT_0("Start.");
	ASM_ERR_AB(p_this!=NULL);

	p_parser_entry = SdParserFindEntryByParserP(p_this);
	ASM_ERR_AB(p_parser_entry!=NULL);
	if(p_parser_entry!=NULL)
	{
		p_parser_entry->is_valid = false;   
	}
	
	ASM_EXIT_POINT

    return;
}
static SD_PARSER_ENTRY *SdParserFindEntryByParserP(const SD_PARSER           *p_this)
{
	uint32_t i;
	SD_PARSER_ENTRY *res=NULL;
	
	for (i = 0u; i < sd_max_parsers; i++)
    {
		if (&(SdParserPool[i].parser)==p_this)
		{
			res=&(SdParserPool[i]);
			break;
		}
    }
	return res;

}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_AttachRawBuffer(
      SD_PARSER     *p_this,
      ASM_SESSION_EVENT_TYPE  data_type,
      const uint8_t        *p_buffer,
      uint32_t         buffer_size,
     ASM_SESSION_EVENT_TYPE *p_real_data_type)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_PARSER_AttachRawBuffer");

    ASM_ERR_AB(p_this->p_raw_buffer == NULL);
    status = ASM_COMMON_STATUS_OK;
    
    p_this->p_raw_buffer = p_buffer;
    p_this->raw_buffer_length = buffer_size;
    p_this->p_cursor = p_buffer;
    p_this->bytes_read = 0u;
    p_this->raw_buffer_events_types = ASM_SESSION_EVENT_TYPE_UNDEF;
    *p_real_data_type = ASM_SESSION_EVENT_TYPE_UNDEF;

    /* 
       The data packet is build as:
       - All packet header (e.g. PES and SAD header, or section filter header),
       this header usually contains important information as the current PTS and
       the length of the packet.
       - Splice: list of descriptors / commands for splice info. Should be short
       and easy to parse.
       - Rules:
       build from:
       --- Rules header: contains the rules length, avail id, version, etc.
       --- Rules BLOB: not being parsed by the SD component, copied as-is to 
       the higher level. Since it is large, we do not want to do this copy when 
       don't have to.
    */
    status = SD_PARSER_PORT_ParseHeader(p_this, 
					&(p_this->raw_buffer_events_types));
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));

    /* the user will get the intersection of the event types requested, and the ones found */
    p_this->raw_buffer_events_types = (ASM_SESSION_EVENT_TYPE)((uint32_t)p_this->raw_buffer_events_types & (uint32_t)data_type);
	
    if ((uint32_t)p_this->raw_buffer_events_types & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)
    {
	ASM_LOG_LOW_REPORT_1("go to parse rules header: bytes_read so far=%lu.",
			p_this->bytes_read);
	status = SD_PARSER_PORT_ParseRulesHeader(p_this);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
    }					

    if ((uint32_t)p_this->raw_buffer_events_types & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
    {
	ASM_LOG_LOW_REPORT_1("go to parse splice event: bytes_read so far=%lu.",
			p_this->bytes_read);
	status = SD_PARSER_PORT_ParseSpliceEvent(p_this);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
    }

    *p_real_data_type = p_this->raw_buffer_events_types;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_DettachRawBuffer(
      SD_PARSER     *p_this)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_PARSER_DettachRawBuffer");

    ASM_LOG_HIGH_REPORT_2("Total info: bytes_read=%lu, buffer_size=%lu.",
		    p_this->bytes_read,
		    p_this->raw_buffer_length);

    ASM_ERR_AB(p_this->p_raw_buffer != NULL);
    status = ASM_COMMON_STATUS_OK;

    memset(p_this, 0, sizeof(SD_PARSER));
    
ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_GetRulesEventId(
      const SD_PARSER   *p_this,
     ASMLIB_SD_RULES_ID *p_rules_id)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_PARSER_GetRulesEventId");

    p_rules_id->avail_id = 0u;
    p_rules_id->version = 0u;

    ASM_ERR_AB(p_this->p_raw_buffer != NULL);
    ASM_ERR_AB(p_this->parser_rules_event_info.is_valid == true);
    status = ASM_COMMON_STATUS_OK;

    *p_rules_id = p_this->parser_rules_event_info.id;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_ParseRulesEvent(
      const SD_PARSER         *p_this,
     ASMLIB_SD_RULES_EVENT    *p_rules_event)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_PARSER_ParseRulesEvent");

    ASM_ERR_AB(p_this->p_raw_buffer != NULL);
    ASM_ERR_AB(p_this->parser_rules_event_info.is_valid == true);
    status = ASM_COMMON_STATUS_OK;

    status = SD_PARSER_PORT_ParseRulesEvent(p_this,
					    p_rules_event);
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
    
ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_GetSpliceEventIdAndType(
      const SD_PARSER          *p_this,
     ASMLIB_SD_SPLICE_EVENT_ID *p_event_id,
     ASMLIB_SD_POINT_TYPE     *p_splice_type)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_PARSER_GetSpliceEventIdAndType");
    
    *p_event_id = ASMLIB_SD_SPLICE_EVENT_ID_INVALID;
    *p_splice_type = E_ASMLIB_SD_POINT_INVALID;

    ASM_ERR_AB(p_this->p_raw_buffer != NULL);
    ASM_ERR_AB(p_this->parser_splice_event_info.is_valid == true);
    status = ASM_COMMON_STATUS_OK;

    *p_event_id = p_this->parser_splice_event_info.id;
    *p_splice_type = p_this->parser_splice_event_info.splice_point_types;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_ParseSpliceEvent(
      const SD_PARSER         *p_this,
      ASMLIB_SD_POINT_TYPE     splice_point_type,
      ASMLIB_SD_SPLICE_EVENT_ID splice_event_id,
     ASMLIB_SD_SPLICE_EVENT   *p_splice_point_event)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_PARSER_ParseSpliceEvent");
    
    ASM_ERR_AB(p_this->p_raw_buffer != NULL);
    ASM_ERR_AB(p_this->parser_splice_event_info.is_valid == true);
    ASM_ERR_AB(p_this->parser_splice_event_info.id == splice_event_id);
    /* event must be either in point or out point.
       Cannot parse both at once!!! 
       One of the following must be true:
       1. a. requested type is OUT, b. and OUT is available in buffers
       2. a. requested type is IN,  b. and IN is available in buffers
    */
    ASM_ERR_AB(
	(((splice_point_type == E_ASMLIB_SD_POINT_OUT_POINT) &&   /* 1 a */
	 (((uint32_t)p_this->parser_splice_event_info.splice_point_types & (uint32_t)E_ASMLIB_SD_POINT_OUT_POINT)))) ||  /* 1 b */
	(((splice_point_type == E_ASMLIB_SD_POINT_IN_POINT) &&    /* 2 a */
	 (((uint32_t)p_this->parser_splice_event_info.splice_point_types & (uint32_t)E_ASMLIB_SD_POINT_IN_POINT)))));    /* 2 b */

    status = ASM_COMMON_STATUS_OK;

    if ((splice_point_type == E_ASMLIB_SD_POINT_OUT_POINT) && 
	(((uint32_t)p_this->parser_splice_event_info.splice_point_types & (uint32_t)E_ASMLIB_SD_POINT_OUT_POINT)))
    {
	*p_splice_point_event = p_this->parser_splice_event_info.parsed_splice_event;
    }
    else if ((splice_point_type == E_ASMLIB_SD_POINT_IN_POINT) &&
	     (((uint32_t)p_this->parser_splice_event_info.splice_point_types & (uint32_t)E_ASMLIB_SD_POINT_IN_POINT)))
    {
	/* if the available event in buffer is in_out, we need to calculate the in event from 
	   the existing (parsed) out event */
	if (((uint32_t)p_this->parser_splice_event_info.splice_point_types & (uint32_t)E_ASMLIB_SD_POINT_OUT_POINT))
	{
	    status = ParseInPointEventFromOutPoint(p_this, p_splice_point_event);
	    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
	}
	else if ((uint32_t)p_this->parser_splice_event_info.splice_point_types & (uint32_t)E_ASMLIB_SD_POINT_IN_POINT)
	{
	    *p_splice_point_event = p_this->parser_splice_event_info.parsed_splice_event;
	}
	else
	{
	    ASM_LOG_ERROR_2("Undefined splice IN point type: exist in buffer=0x%x, type requested=0x%x.",
			  p_this->parser_splice_event_info.splice_point_types,
			  splice_point_type);
	    ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	}
    }
    else
    {
		ASM_LOG_ERROR_2("Undefined event type: exist in buffer=0x%x, type requested=0x%x.",
			p_this->parser_splice_event_info.splice_point_types,
			splice_point_type);
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

ASM_EXIT_POINT
    return status;
}

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static SYSTEM_STATUS ParseInPointEventFromOutPoint(
      const SD_PARSER         *p_this,
     ASMLIB_SD_SPLICE_EVENT   *p_splice_in_point_event)
{
    xint64_t  in_point_pts;
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("ParseInPointEventFromOutPoint");

    ASM_ERR_AB(p_this->parser_splice_event_info.parsed_splice_event.point_type == 
	    E_ASMLIB_SD_POINT_OUT_POINT);
    ASM_ERR_AB(p_this->parser_splice_event_info.parsed_splice_event.duration_info.auto_return == true);
    status = ASM_COMMON_STATUS_OK;

    status = CalcNewPtsFromPtsAndDuration(
	p_this->parser_splice_event_info.parsed_splice_event.splice_point_pts,
	p_this->parser_splice_event_info.parsed_splice_event.duration_info.duration,
	&in_point_pts);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    *p_splice_in_point_event = p_this->parser_splice_event_info.parsed_splice_event;
    p_splice_in_point_event->point_type = E_ASMLIB_SD_POINT_IN_POINT;
    p_splice_in_point_event->splice_point_pts = in_point_pts;

ASM_EXIT_POINT
    return status;
}

static SYSTEM_STATUS CalcNewPtsFromPtsAndDuration(
      xint64_t start_pts,
      xint64_t   duration,
     xint64_t *p_new_pts)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("CalcNewPtsFromPtsAndDuration");

    /* @todo Should this function be moved to COMMON ? */
    SD_PARSER_AddPts(p_new_pts, &start_pts, &duration);    

	ASM_LOG_LOW_REPORT_6( "out:(%d;%u), duration:(%d;%u), in:(%d,%u)",
		SD_XI64Hi(&start_pts), SD_XI64Low(&start_pts), 
		SD_XI64Hi(&duration), SD_XI64Low(&duration),
		SD_XI64Hi(p_new_pts), SD_XI64Low(p_new_pts));
			
	
    return status;
}


 void SD_PARSER_AddPts(
	 xint64_t *result,
	  const xint64_t *firstPts,
	  const xint64_t *secondPts)
{
	int32_t oneLong = 0;
	uint32_t oneUlong = 0u;
	xint64_t wrap;

	DIAG_DECLARE_FUNCTION("SD_PARSER_AddPts");

	ASM_LOG_LOW_REPORT_4( "firstPts:(%d;%u) secondPts:(%d;%u)", 
		SD_XI64Hi(firstPts), SD_XI64Low(firstPts),
		SD_XI64Hi(secondPts), SD_XI64Low(secondPts));

	SD_XI64Add(result, firstPts, secondPts);

	/* take care of wrap arround per project */
	
	/* wrap arround after 33 bits */
	oneUlong = 0x00000000u;
	oneLong = 0x00000002;


	SD_XI64SetLong(&wrap, oneLong, oneUlong);

    if (xint64_t_cmp(result, &wrap) >= 0) {
		ASM_LOG_LOW_REPORT_2( "Wrap around. before:(%d;%u)", SD_XI64Hi(result), SD_XI64Low(result));           
	  	SD_XI64Sub(result, result, &wrap);
      	ASM_LOG_LOW_REPORT_2( "Wrap around. after :(%d;%u)", SD_XI64Hi(result), SD_XI64Low(result));
     }

	ASM_LOG_LOW_REPORT_2("result:(%d;%u)", SD_XI64Hi(result), SD_XI64Low(result));
	
}

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup sd_parser
 */
