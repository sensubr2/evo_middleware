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

#ifndef ASMLIB_SD_RECORD_INFO_H
#define ASMLIB_SD_RECORD_INFO_H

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

#define ASMLIB_SD_RECORD_FORMAT_VERSION 0u

	
/**
* @brief data format tag which defined which data follows - RSI or APPEND data
* 
* 
*/
	typedef enum _ASMLIB_SD_DATA_FORMAT_TAG
	{
		E_ASMLIB_SD_DATA_FORMAT_TAG_INVALID=(0x0U),  /*!< @brief Undef This value is invalid */
			E_ASMLIB_SD_DATA_FORMAT_TAG_RSI=(0x1U),  /*!< @brief RSI data */
			E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND=(0x2U),  /*!< @brief Append data */
			E_ASMLIB_SD_DATA_FORMAT_TAG_LAST=(0x40U)/*!< @brief Last. This value is invalid */
	} ASMLIB_SD_DATA_FORMAT_TAG;

/**
 * @brief RASI mask values:
 * 
 * 
 */
typedef enum _ASMLIB_SD_RSI_VALUE
{
    E_ASMLIB_SD_RSI_VALUE_INVALID=(0x0U),  /*!< @brief Undef This value is invalid */
    E_ASMLIB_SD_RSI_VALUE_RULES=(0x1U),  /*!< @brief Rules event in RSI is valid */
    E_ASMLIB_SD_RSI_VALUE_SPLICE=(0x2U),  /*!< @brief Splice out event in RSI is valid */
	E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT=(0x4U),  /*!< @brief Match id out event in RSI is valid */
	E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN=(0x8U),  /*!< @brief Match id in event in RSI is valid */
	E_ASMLIB_SD_RSI_VALUE_INDEX=(0x10U),  /*!< @brief Index in event in RSI is valid */
    E_ASMLIB_SD_RSI_VALUE_LAST=(0x20U)/*!< @brief Last. This value is invalid */
} ASMLIB_SD_RSI_VALUE;
 
/**
 * @brief RSI tag which defines what type of RSI data follows.
 * 
 * 
 */
typedef enum _ASMLIB_SD_RSI_TAG
{
    E_ASMLIB_SD_RSI_TAG_INVALID=(0x0U),  /*!< @brief Undef This value is invalid */
    E_ASMLIB_SD_RSI_TAG_INDEX=(0x1U),  /*!< @brief Index event */
    E_ASMLIB_SD_RSI_TAG_SPLICE=(0x2U),  /*!< @brief Splice out event */
	E_ASMLIB_SD_RSI_TAG_RULES=(0x8U),  /*!< @brief Rules event */
	E_ASMLIB_SD_RSI_TAG_MATCH_ID_OUT=(0x10U),  /*!< @brief Match out id event */
	E_ASMLIB_SD_RSI_TAG_MATCH_ID_IN=(0x20U),  /*!< @brief Match in id event */
    E_ASMLIB_SD_RSI_TAG_LAST=(0x40U)/*!< @brief Last. This value is invalid */
} ASMLIB_SD_RSI_TAG;

/**
 * @brief Substitution indexed event 
 * (A.K.A right-hand, post event)
 */
typedef struct _ASMLIB_SD_RECORD_INDEX_EVENT
{
    ASMLIB_SD_RAP_INDEX_DATA  rap_before_splice;           /*!< @brief RAP before substitution */
} ASMLIB_SD_RECORD_INDEX_EVENT;

/**
 * @brief Rules Event
 */
typedef struct _ASMLIB_SD_RECORD_RULES_EVENT
{
    uint32_t      payload_length;                                /*!< @brief Rules payload actual length */
    uint8_t      rules_payload[ASMLIB_SD_MAX_SD_SUBSTITUTION_RULES_SIZE]; /*!< @brief Payload */
} ASMLIB_SD_RECORD_RULES_EVENT;

/**
 * @brief Splice event 
 * (A.K.A left-hand event, pre-event)
 */
typedef struct _ASMLIB_SD_RECORD_SPLICE_EVENT
{
    ASMLIB_SD_POINT_TYPE     point_type;           /*!< @brief Whether this PTS is out or in point */
    xint64_t             splice_point_pts;     /*!< @brief PTS of the substitution point */
	xint64_t  duration; /* make sure it's in 90 kHz units */
} ASMLIB_SD_RECORD_SPLICE_EVENT;

#define ASMLIB_SD_MAX_RECORDED_INFO_SIZE (5u*1024u) /* 5KB */

#ifdef __cplusplus
}
#endif

#endif /* ASMLIB_SD_RECORD_INFO_H */
