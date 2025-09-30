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

/** @addtogroup sd_common sd_common
 * @{
 */
/**
 * 
 * @file   sd_common.h
 * @author Keren Tal
 * @date   Sun Dec 14 14:01:32 2008
 * 
 * @brief common helper functions
 */

#ifndef SD_COMMON_H
#define SD_COMMON_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */					    
#include "asmlib_sd.h"
#include "asm_debug.h" /* for XDEBUG_CONFIG_COMPILE_LEVEL */
#include "asmlib_sd_signaling_info.h"
#include "asmlib.h"	
#include "asmlib_sd_debug.h"
/*****************************************************************************\
\Definitions								     
\*****************************************************************************/
#define SD_90KHZ_IN_27MHZ (300)

/**
 * @brief Max specific ID's
 * @todo  To define the correct size
 */
#define ASMLIB_SD_MAX_SPECIFIC_IDS               3u

/**
 * @brief Splice Event Id
 */
typedef uint32_t ASMLIB_SD_SPLICE_EVENT_ID;

/**
 * @brief Splice define for Invalid ID
 */
#define ASMLIB_SD_SPLICE_EVENT_ID_INVALID 0xffffffffu

/**
 * @brief Specific ID's is used to connect the splice event to 
 * other events in the system, as: specific avail or specific spot.
 */
typedef struct _ASMLIB_SD_SPECIFIC_ID
{
    uint8_t type;                    /*!< @brief id type */
    uint32_t id;                      /*!< @brief id bytes: the actual id */
} ASMLIB_SD_SPECIFIC_ID;


/**
 * @brief A set of singals for one ad break
 */
/* TBD - for future use in record */
/*typedef struct _ASMLIB_SD_SIGNALING_MATCH
{
	ASMLIB_SD_MATCH_ID match_id;
	ASMLIB_SD_SPLICE_EVENT splice_out;
	ASMLIB_SD_SPLICE_EVENT splice_in;
	ASMLIB_SD_INDEX_EVENT index_out;
	ASMLIB_SD_INDEX_EVENT index_in;
	ASMLIB_SD_RULES_EVENT rules;
} ASMLIB_SD_SIGNALING_MATCH;*/


typedef struct _ASMLIB_SD_DURATION_INFO
{
	bool duration_flag;
    bool auto_return;
    xint64_t  duration; /* make sure it's in 90 kHz units */
} ASMLIB_SD_DURATION_INFO;

/**
 * @brief Splice event 
 * (A.K.A left-hand event, pre-event)
 */
typedef struct _ASMLIB_SD_SPLICE_EVENT
{
    ASMLIB_SD_SPLICE_EVENT_ID splice_event_id;      /* INVALID shouldn't be used! */ /*!< @brief ID of the substitution event */
    ASMLIB_SD_POINT_TYPE     point_type;           /*!< @brief Whether this PTS is out or in point */
    xint64_t             splice_point_pts;     /*!< @brief PTS of the substitution point */

    /* specific Id's */
    uint32_t          num_specific_ids;                 /*!< @brief  number of specific id's */
    ASMLIB_SD_SPECIFIC_ID  specific_id[ASMLIB_SD_MAX_SPECIFIC_IDS]; /* INVALID shouldn't be used! */ /*!< @brief  id's related to this splice event */
	ASMLIB_SD_DURATION_INFO duration_info;

} ASMLIB_SD_SPLICE_EVENT;


/**
 * @brief Substitution indexed event 
 * (A.K.A right-hand, post event)
 */
typedef struct _ASMLIB_SD_INDEX_EVENT
{
 	ASMLIB_SD_SPLICE_EVENT_ID related_splice_id;
	ASMLIB_SD_POINT_TYPE point_type;
    ASMLIB_SD_RAP_INDEX_DATA  rap_before_splice;           /*!< @brief RAP before substitution */
} ASMLIB_SD_INDEX_EVENT;

typedef struct _ASMLIB_SD_RULES_ID
{
    uint32_t avail_id;
    uint32_t version;
} ASMLIB_SD_RULES_ID;
/**
 * @brief Rules Event
 */
typedef struct _ASMLIB_SD_RULES_EVENT
{
    ASMLIB_SD_RULES_ID rules_id; /* INVALID shouldn't be used! */
    uint32_t      payload_length;                                /*!< @brief Rules payload actual length */
    uint8_t      rules_payload[ASMLIB_SD_MAX_SD_SUBSTITUTION_RULES_SIZE]; /*!< @brief Payload */
} ASMLIB_SD_RULES_EVENT;

/**
 * @brief The Substitution Event
 */
typedef struct _ASMLIB_SD_SIGNALING_DATA
{
	ASMLIB_SD_MATCH_COUNTER match_counter;  /*!< @brief unique counter of matches. grows by 1 for each next recieved match. */
	ASMLIB_SD_MATCH_ID match_id;                  /*!< @brief id that matches a splice to its rules and its index */
    ASM_SESSION_EVENT_TYPE type_flags;              /*!< @brief bitmask. Type of substitution info 
				                 in the current event */
    /* events data */
    /* @notes 
       - this is not a union, since few events types can come together (e.g. splice+rules for SAD streams) 
       - pointers to events in order to avoid mem allocation for rules (max size == 16KB) when 
       only splice / index is required (few bytes) */
    ASMLIB_SD_SPLICE_EVENT *p_splice_event; /*!< @brief Splice event info */
    ASMLIB_SD_INDEX_EVENT  *p_index_event;  /*!< @brief Splice indexed event */
    ASMLIB_SD_RULES_EVENT  *p_rules_event;  /*!< @brief Substitution Rules */


} ASMLIB_SD_SIGNALING_DATA;

/**
 * @brief The Substitution Event with shared session handle
 */
typedef struct _ASMLIB_SD_EVENT
{
	ASMLIB_SHARED_SESSION_HANDLE hSharedSessionHandle;
    SYSTEM_STATUS         status;
    ASMLIB_SD_SIGNALING_DATA  signaling_data;
	ASMLIB_SD_EVENT_EXT signaling_data_to_raise;
} ASMLIB_SD_EVENT;

#define ASMLIB_SD_ENCODING_PROFILE_ILLEGAL 0xffffffffu

typedef enum _ASMLIB_SD_RULES_TYPE
{
    E_ASMLIB_SD_RULES_TYPE_INVALID   = 0x0,  /*!< @brief Undef This rules type is invalid */
    E_ASMLIB_SD_RULES_TYPE_DIRECT = 0x1,  /*!< @brief direct rules */
    E_ASMLIB_SD_RULES_TYPE_CAMPAIGN  = 0x2,  /*!< @brief campaign rules */
    E_ASMLIB_SD_RULES_TYPE_LAST      = 0x4   /*!< @brief Last. This value is invalid */
} ASMLIB_SD_RULES_TYPE;


#define SD_COMMON_PRINT_SESSIONS(p_session,max_sessions_in_sh_session)\
\
{\
uint32_t i;\
	for (i=0u; i<max_sessions_in_sh_session; i++) {\
		if ((p_session)->asm_session_data[i].asm_session_handle != ASM_COMMON_SESSION_HANDLE_INVALID) {\
		ASM_LOG_LOW_REPORT_3( "shared_session:%p. session[%d]:%u", (p_session), i, (p_session)->asm_session_data[i].asm_session_handle);\
		}\
	}\
}

/* TBD-for future use*/
/*#define SD_COMMON_PRINT_MATCH(p_match)\
	ASM_LOG_LOW_REPORT_5( "Signal Match. id:%u, splice_out:(%d,%u), splice_in:(%d,%u)",\
		(p_match)->match_id, xint64_t_high((p_match)->splice_out.splice_point_pts), xint64_t_low((p_match)->splice_out.splice_point_pts),\
		xint64_t_high(&(p_match)->splice_in.splice_point_pts), xint64_t_low(&(p_match)->splice_in.splice_point_pts));\
	ASM_LOG_LOW_REPORT_5( "index_out:(%d,%u), index_in:(%d,%u), rules len:%d, rules->",\
		xint64_t_high(&(p_match)->index_out.rap_before_splice.time_offset), xint64_t_low(&(p_match)->index_out.rap_before_splice.time_offset),\
		xint64_t_high(&(p_match)->index_in.rap_before_splice.time_offset), xint64_t_low(&(p_match)->index_in.rap_before_splice.time_offset),\
		(p_match)->rules.payload_length);\
	ASMLIB_SD_DEBUG_PRINT_BUFFER((p_match)->rules.rules_payload, (p_match)->rules.payload_length, 1024, LOW_REPORT); \
	ASM_LOG_LOW_REPORT_1("encoding_profile=%lu",(p_match)->rules.encoding_profile);*/

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Init the component's threads and modules. 
 *        synchronized by a semaphore
 * @pre ASMLIB_SD_Init
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal synchronous, long 
 * @sa ASMLIB_SD_Init
 */
SYSTEM_STATUS SD_COMMON_Init(void);

SYSTEM_STATUS SD_COMMON_Prepare(void);

/** 
 * @brief Terminate all component's modules and threads
 * @pre ASMLIB_SD_Init, SD_COMMON_Init, ASMLIB_SD_Term
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, long 
 * @sa SD_COMMON_Init, ASMLIB_SD_Term
 */
SYSTEM_STATUS SD_COMMON_Term(void);

/** 
 * @brief returns the component's version string
 * 
 * @return pointer to version string
 * 
 * @temporal synchronous, immediate
 */
const char *SD_COMMON_GetVersionString(void);


/**  @brief  Callback function to notity the client when RASP arrives.

     @param[in] client_handle     client handle
     @param[in] p_event         Signaling data and relevant shared session handle
*/
typedef void (*ASMLIB_SD_SDNFY_RaspCallback)(
  		 ASMLIB_SD_CLIENT_ID       hClientHandle,
		 void *user_data);

/** 
 * @brief register client to RASP callback
 * @pre sd module is initiated
 * 
 * @param[in]  func callback function for the client
 * @param[in]  p_client_handle returned client id
 * 
 * @return 
 */
SYSTEM_STATUS ASMLIB_SD_RegisterRASPRecievedCallback(
													 ASMLIB_SD_SDNFY_RaspCallback   pCallbackFunc,
													 ASMLIB_SD_CLIENT_ID             *phClientHandle);

SYSTEM_STATUS ASMLIB_SD_UnRegisterRASPRecievedCallback(
													   ASMLIB_SD_CLIENT_ID             hClientHandle);

 
/** 
 * @brief get the low value of xint64_t
 * 
 * @param value xint64_t number to get the low from
 * 
 * @return low value
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
uint32_t SD_XI64Low(
    const xint64_t *value);

/** 
 * @brief get the high value of xint64_t
 * 
 * @param value xint64_t number to get the high form
 * 
 * @return high value
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
int32_t SD_XI64Hi(
    const xint64_t *value);

void SD_XI64SetLong(xint64_t* ptarget, int32_t high, uint32_t low);

void SD_XI64Add(xint64_t* presult, const xint64_t* porigin, const xint64_t* poffset); /* *presult = *porigin + *poffset */
void	SD_XI64Sub(xint64_t* presult, const xint64_t* porigin, const xint64_t* poffset); /* *presult = *porigin - *poffset */
void SD_XI64Set(xint64_t* ptarget, const xint64_t* porigin);
char*	SD_XI64ToChar(const xint64_t* ptarget);

/**
* @brief copy constructor for signaling data
 * 
 * @param p_to the target data
 * @param p_from the source data
 * 
 * @temporal synchronous, immediate
*/
 void SD_CopySignalingData(ASMLIB_SD_SIGNALING_DATA *p_to, ASMLIB_SD_SIGNALING_DATA *p_from); 

uint32_t SD_GetMaxAsmlibSessions(void);
uint32_t SD_GetMaxAsmlibSharedSessions(void);
uint32_t SD_GetMaxAsmlibSessionsInSharedSession(void);
uint32_t SD_GetMaxAsmlibPlaybackSessionsInSharedSession(void);
uint32_t SD_GetMaxAsmlibRecordSessionsInSharedSession(void);
uint32_t SD_GetMaxSdClients(void);
uint32_t SD_GetMaxSimultaneousSpots(void);
uint32_t SD_GetMaxSpliceEvents(void);
uint32_t SD_GetMaxIndexEvents(void);
uint32_t SD_GetMaxRulesEvents(void);
uint32_t SD_GetMaxInterruptEvents(void);
uint32_t SD_GetMaxEvents(void);
bool SD_GetIsSignalExceptionEnabled(void);
xint64_t SD_GetAsmlibPtsInMilliSecond(void);
xint64_t SD_GetAsmlibMaxPtsValue(void);
uint32_t SD_GetAsmlibMinimumMainDurationPts(void);
uint32_t SD_GetAsmMaxSpotDurationDifference(void);

 
 /*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

#endif /* SD_COMMON_H */

/** @} end addtogroup sd_common
 */
