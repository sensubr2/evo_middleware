/*
  ===========================================================================
  Copyright (c) NDS Limited 2006
  
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
*/

/** 
 * @addtogroup SD_SUBSTITUTION_EVENT_DESCRIPTION
 * The following is the high level description of SD Substitution Event.
 *  @{
 *    This API defines the Signaling Substitution Event that is being sent to 
 *    the SD client, to notify on substitution avail.
 *
 * @author  Keren Tal
 * @version 1.0.0 
 * @date    9/11/2008
 *
*/
/** @}
 * End of group belonging
 */

#ifndef ASMLIB_SD_SIGNALING_INFO_H
#define ASMLIB_SD_SIGNALING_INFO_H

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* project include files */
#include "nds/xstd.h"
#include "stdbool.h"
#include "asm_common.h"
#include "asm_types.h"
#include "asmlib_session.h"
#include "asmlib_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup SD_DATATYPES
 * The following typedefs and definitions belong to group SD_DATATYPES
 *  @{
 */

/**
 * @brief Max size of rules 
 */
#define ASMLIB_SD_MAX_SD_SUBSTITUTION_RULES_SIZE  (4u*1024u) 
	
 /**
	* @brief Max size of recorded event 
	* @todo  To check the correct size
	* Currently the max size 3KB.
	*/
#define ASMLIB_SD_MAX_RECORD_EVENT_SIZE (ASMLIB_SD_MAX_SD_SUBSTITUTION_RULES_SIZE+1024u)

/**
 * @brief Match Id
 */
typedef uint32_t ASMLIB_SD_MATCH_ID;

/**
 * @brief match Invalid ID
 */
#define ASMLIB_SD_MATCH_ID_INVALID 0xffffffffu

/**
 * @brief Unique counter of matches
 */
typedef uint32_t ASMLIB_SD_MATCH_COUNTER;
#define ASMLIB_SD_MATCH_COUNTER_INVALID 0x0u
#define ASMLIB_SD_MATCH_COUNTER_MAX 0xffffffffu


/**
 * @brief Possible session statuses:
 * 
 * 
 */
typedef enum _ASMLIB_SD_ASM_SESSION_STATE
{
    E_ASMLIB_SD_ASM_SESSION_STATE_INVALID,  /*!< @brief Undef This value is invalid */
    E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED,  /*!< @brief This asm session is currently suspended in MCM */
    E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING,  /*!< @brief This asm session is currently running in MCM */
    E_ASMLIB_SD_ASM_SESSION_STATE_LAST/*!< @brief Last. This value is invalid */
} ASMLIB_SD_ASM_SESSION_STATE;

/** 
 * @brief Event must be either:
 * out-point (going out from main stream to ad break)
 * in-point  (going back from ad break to the main stream)
 * append-point (on record start the point in shrec)
 */
typedef enum _ASMLIB_SD_POINT_TYPE
{
    E_ASMLIB_SD_POINT_INVALID   = (0x0U),  /*!< @brief Undef This value is invalid */
    E_ASMLIB_SD_POINT_OUT_POINT = (0x1U),  /*!< @brief Out point event */
    E_ASMLIB_SD_POINT_IN_POINT  = (0x2U),  /*!< @brief In point event */
	E_ASMLIB_SD_POINT_APPEND_POINT  = (0x4U),  /*!< @brief Append point event */
    E_ASMLIB_SD_POINT_LAST      = (0x8U)   /*!< @brief Last. This value is invalid */
} ASMLIB_SD_POINT_TYPE;

/**
* @brief Splice event 
* (A.K.A left-hand event, pre-event)
*/
typedef struct _ASMLIB_SD_SPLICE_EVENT_EXT
{
	ASMLIB_SD_POINT_TYPE point_type; /*!< @brief Whether this PTS is out or in point */
    xint64_t             *splice_point_pts;     /*!< @brief PTS of the substitution point */
	xint64_t  *duration;
} ASMLIB_SD_SPLICE_EVENT_EXT;

/**
 * @brief Random Access Point data 
 */
typedef struct _ASMLIB_SD_RAP_INDEX_DATA
{
    xint64_t pts;           /*!< @brief PTS of access point */
    xint64_t   packet_number; /*!< @brief Packet Number */
    xint64_t   time_offset;   /*!< @brief Time offset in the stream */
} ASMLIB_SD_RAP_INDEX_DATA;

/**
 * @brief Substitution indexed event 
 * (A.K.A right-hand, post event)
 */
typedef struct _ASMLIB_SD_INDEX_EVENT_EXT
{ 
	ASMLIB_SD_POINT_TYPE      point_type; /*!< @brief Whether this splice event was in or out point */
    ASMLIB_SD_RAP_INDEX_DATA  *rap_before_splice;           /*!< @brief RAP before substitution */
} ASMLIB_SD_INDEX_EVENT_EXT;

/**
 * @brief Rules Event
 */
typedef struct _ASMLIB_SD_RULES_EVENT_EXT
{
    uint32_t      *payload_length;                                /*!< @brief Rules payload actual length */
    uint8_t       *rules_payload; /*!< @brief Payload */
} ASMLIB_SD_RULES_EVENT_EXT;

typedef enum _ASMLIB_SD_REGION_TYPE
{
    E_ASMLIB_SD_REGION_TYPE_INVALID=0u,  /*!< @brief Undef This value is invalid */
    E_ASMLIB_SD_REGION_TYPE_MAIN,  /*!< @brief Main event */ 
    E_ASMLIB_SD_REGION_TYPE_SPOT,  /*!< @brief  Spot event */
	E_ASMLIB_SD_REGION_TYPE_EOF,  /*!< @brief EOF event */
	E_ASMLIB_SD_REGION_TYPE_BOF,  /*!< @brief BOF event */
	E_ASMLIB_SD_REGION_TYPE_APPEND,  /*!< @brief APPEND event */
	E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT,  /*!< @brief Skipped Spot event */
    E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT,  /*!< @brief Skipped Spot event created from a GAP in the recorded stream */
    E_ASMLIB_SD_REGION_TYPE_UNKNOWN,  /*!< @brief Unknown region type */
    E_ASMLIB_SD_REGION_TYPE_LAST /*!< @brief Last. This value is invalid */
} ASMLIB_SD_REGION_TYPE;

/**
 * @brief The Substitution Event
 */
typedef struct _ASMLIB_SD_SIGNALING_DATA_EXT
{
	ASMLIB_SD_MATCH_COUNTER match_counter;  /*!< @brief unique counter of matches. grows by 1 for each next recieved match. */
	ASMLIB_SD_MATCH_ID match_id;                  /*!< @brief id that matches a splice to its rules and its index */
	ASM_SESSION_EVENT_TYPE event_type_mask;              /*!< @brief Mask of valid info in the current struct */
	ASMLIB_SD_REGION_TYPE region_type; /*!< @brief Region type: main/spot/eof/bof */				   
	ASMLIB_SD_RULES_EVENT_EXT  p_rules_event;  /*!< @brief Substitution Rules */
	ASMLIB_SD_SPLICE_EVENT_EXT p_splice_event; /*!< @brief Splice event info */
	ASMLIB_SD_INDEX_EVENT_EXT  p_index_event;  /*!< @brief Splice indexed event */
	bool 					   isNearGC; 	   /*!< @brief Whether this region is near a GC hole */
												   
} ASMLIB_SD_SIGNALING_DATA_EXT;

/**
 * @brief The Substitution Event with shared session handle
 */
typedef struct _ASMLIB_SD_EVENT_EXT
{
	ASMLIB_SHARED_SESSION_HANDLE hSharedSessionHandle;
    SYSTEM_STATUS         status;
    ASMLIB_SD_SIGNALING_DATA_EXT  signaling_data_ext;
	uint32_t *asmlib_sd_event_buffer_handle;
} ASMLIB_SD_EVENT_EXT;


/** @}
 * End of group belonging
 */


#ifdef __cplusplus
}
#endif

#endif /* ASMLIB_SD_SIGNALING_INFO_H */
