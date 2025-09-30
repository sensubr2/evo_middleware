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
 * @file   sd_parser.h
 * @author Keren Tal
 * @date   Thu Jan  1 10:02:33 2009
 * 
 * @brief  
 * 
 */
#ifndef SD_PARSER_H
#define SD_PARSER_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
#include "asmlib_sd.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_caps.h"
#include "asmlib_sd_common.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
typedef struct _SD_PARSER   SD_PARSER;

typedef struct _SD_PARSER_HEADER_DESC
{
    bool  is_valid;
    xint64_t header_pts;
    uint32_t total_info_length;
    uint32_t descriptors_loop_length;
    uint32_t header_length;
    uint32_t crc_length;
	uint32_t splice_command_length;
} SD_PARSER_HEADER_DESC;

typedef struct _SD_PARSER_SPLICE_DESC
{
    bool                   is_valid;
    ASMLIB_SD_SPLICE_EVENT_ID      id;
    ASMLIB_SD_POINT_TYPE          splice_point_types;
    ASMLIB_SD_SPLICE_EVENT         parsed_splice_event;
} SD_PARSER_SPLICE_DESC;

typedef struct _SD_PARSER_RULES_DESC
{
	ASMLIB_SD_RULES_TYPE	rules_type;
    bool             is_valid;
    ASMLIB_SD_RULES_ID       id;
    uint32_t            payload_length;
    uint32_t            header_length; 
    const uint8_t      *p_rules_payload_start;
	uint32_t			  encoding_profile;
} SD_PARSER_RULES_DESC;


/**
 * @brief The Parser
 */
struct _SD_PARSER
{
    const uint8_t                  *p_raw_buffer;
    uint32_t                   raw_buffer_length;
    ASM_SESSION_EVENT_TYPE            raw_buffer_events_types;
    const uint8_t                  *p_cursor;
    uint32_t                   bytes_read;

    SD_PARSER_HEADER_DESC   parser_header_info;
    SD_PARSER_SPLICE_DESC   parser_splice_event_info;
    SD_PARSER_RULES_DESC    parser_rules_event_info;
};

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

SYSTEM_STATUS SD_PARSER_Init(void);

SYSTEM_STATUS SD_PARSER_Term(void);

SD_PARSER *SD_PARSER_Construct(void);

void SD_PARSER_Destruct(
     const SD_PARSER    *p_this);

SYSTEM_STATUS SD_PARSER_AttachRawBuffer(
     SD_PARSER     *p_this,
     ASM_SESSION_EVENT_TYPE  data_type,
     const uint8_t        *p_buffer,
     uint32_t         buffer_size,
    ASM_SESSION_EVENT_TYPE *p_real_data_type);

SYSTEM_STATUS SD_PARSER_DettachRawBuffer(
     SD_PARSER     *p_this);

SYSTEM_STATUS SD_PARSER_GetRulesEventId(
     const SD_PARSER         *p_this,
    ASMLIB_SD_RULES_ID       *p_rules_id);

SYSTEM_STATUS SD_PARSER_ParseRulesEvent(
     const SD_PARSER         *p_this,
    ASMLIB_SD_RULES_EVENT    *p_rules_event);

SYSTEM_STATUS SD_PARSER_GetSpliceEventIdAndType(
     const SD_PARSER          *p_this,
    ASMLIB_SD_SPLICE_EVENT_ID *p_event_id,
    ASMLIB_SD_POINT_TYPE     *p_splice_type);

SYSTEM_STATUS SD_PARSER_ParseSpliceEvent(
     const SD_PARSER         *p_this,
     ASMLIB_SD_POINT_TYPE     splice_point_type,
     ASMLIB_SD_SPLICE_EVENT_ID splice_event_id,
    ASMLIB_SD_SPLICE_EVENT   *p_splice_point_event);

 void SD_PARSER_AddPts(
	xint64_t *result,
	 const xint64_t *firstPts,
	 const xint64_t *secondPts);
/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

#endif /* SD_PARSER_H */
/** @} end addtogroup sd_parser
 */
