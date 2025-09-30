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

#ifndef SD_INDEX_H
#define SD_INDEX_H

/* ~~~~~~~~ A MODULE'S TALE ~~~~~~~~~~
* See documentation in sd_index.c */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_shared_session_list.h"
#include "asmlib_sd_common.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
typedef enum _SD_INDEX_STATE {
	SD_INDEX_STATE_INVALID = 0,
	SD_INDEX_STATE_IDLE,
	SD_INDEX_STATE_WAIT_INDEX,
    SD_INDEX_STATE_LAST
} SD_INDEX_STATE;

/* in/out index data */
typedef struct _SD_INDEX_POINT {
	ASMLIB_SD_POINT_TYPE point_type;
    SD_INDEX_STATE index_state;
	ASMLIB_SD_MATCH_ID match_id;
	ASMLIB_SD_SPLICE_EVENT last_splice;
} SD_INDEX_POINT;

typedef struct _SD_INDEX {
	SD_SHARED_SESSION *p_session;
    SD_INDEX_POINT index_out;
	SD_INDEX_POINT index_in;
	ASM_COMMON_SESSION_HANDLE recordSession;
	xint64_t time_offset;
	xint64_t packet_number;
	bool is_append_point_recieved;
	xint64_t append_time_offset;
	xint64_t append_packet_number;
} SD_INDEX;

/*****************************************************************************\
  \Package functions definitions
\*****************************************************************************/

SYSTEM_STATUS SD_INDEX_Init(SD_INDEX *p_this,
							SD_SHARED_SESSION *p_session);

SYSTEM_STATUS SD_INDEX_Term(SD_INDEX *p_this,
							const SD_SHARED_SESSION *p_session);

SYSTEM_STATUS SD_INDEX_RecordStart(SD_INDEX *p_this,
									 const SD_SHARED_SESSION *p_session,
									 ASM_COMMON_SESSION_HANDLE recordSession);

SYSTEM_STATUS SD_INDEX_RecordEnd(SD_INDEX *p_this);

SYSTEM_STATUS SD_INDEX_NewSplice(SD_SHARED_SESSION *p_session,
								   const ASMLIB_SD_SPLICE_EVENT *p_splice,
								   ASMLIB_SD_MATCH_ID match_id);

SYSTEM_STATUS SD_INDEX_NewIndexEvent(SD_SHARED_SESSION *p_session,
                                     ASM_COMMON_SESSION_HANDLE recordSession, 
                                     xint64_t index_time,
                                     xint64_t index_packet_number);

SYSTEM_STATUS SD_INDEX_NewAppendEvent(SD_SHARED_SESSION *p_session,
									 ASM_COMMON_SESSION_HANDLE recordSession, 
									 xint64_t index_time,
									 xint64_t index_packet_number);


/*============================================================================*/

#endif /* #define SD_INDEX_H */
