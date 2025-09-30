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

#ifndef ASMLIB_SD_DEBUG_H
#define ASMLIB_SD_DEBUG_H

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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASM_SESSION_EVENT_TYPE_2_STR(type) (((type) == ASM_SESSION_EVENT_TYPE_SPLICE_EVENT) ? "ASM_SESSION_EVENT_TYPE_SPLICE_EVENT" :\
									   (((type) == ASM_SESSION_EVENT_TYPE_INDEX_EVENT) ? "ASM_SESSION_EVENT_TYPE_INDEX_EVENT" :\
									   (((type) == ASM_SESSION_EVENT_TYPE_RULES_EVENT) ? "ASM_SESSION_EVENT_TYPE_RULES_EVENT" :\
									   (((type) == ASM_SESSION_EVENT_TYPE_INTERRUPT_EVENT) ? "ASM_SESSION_EVENT_TYPE_INTERRUPT_EVENT" :\
									    "! Invalid type !"))))


#define ASMLIB_SD_ASM_SESSION_STATE_2_STR(type) (((type) == E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED) ? "E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED" :\
								   (((type) == E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING) ? "E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING" :\
								   "! Invalid type !"))

#define ASMLIB_SD_POINT_TYPE_2_STR(type) (((type) == E_ASMLIB_SD_POINT_OUT_POINT) ? "E_ASMLIB_SD_POINT_OUT_POINT" :\
								   (((type) == E_ASMLIB_SD_POINT_IN_POINT) ? "E_ASMLIB_SD_POINT_IN_POINT" :\
								   (((type) == E_ASMLIB_SD_POINT_APPEND_POINT) ? "E_ASMLIB_SD_POINT_APPEND_POINT" :\
								   "! Invalid type !")))
 
/*lint -e960 order of evaluation is not important */
#define ASMLIB_SD_DEBUG_PRINT_BUFFER(buff, size, max_size, debug_level) {\
	uint8_t *head = (uint8_t*)(buff);	\
	uint8_t * tail = (uint8_t*)(buff) + (((size) > (max_size)) ? (max_size) : (size)) ;	\
	while ((head + 10) <= tail) { \
	ASM_LOG_##debug_level##_10("%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x", \
			head[0],head[1],head[2],head[3],head[4],head[5],head[6],head[7],head[8],head[9]); \
		head += 10;\
	} \
	switch (tail - head) { \
		case 1:\
			ASM_LOG_##debug_level##_1("%02x",\
				head[0]);\
			break;\
		case 2:\
			ASM_LOG_##debug_level##_2("%02x %02x",\
				head[0], head[1]);\
			break;\
		case 3:\
			ASM_LOG_##debug_level##_3("%02x %02x %02x",\
				head[0], head[1], head[2]);\
			break;\
		case 4:\
			ASM_LOG_##debug_level##_4("%02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3]);\
			break;\
		case 5:\
			ASM_LOG_##debug_level##_5("%02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4]);\
			break;\
		case 6:\
			ASM_LOG_##debug_level##_6("%02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5]);\
			break;\
		case 7:\
			ASM_LOG_##debug_level##_7("%02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6]);\
			break;\
		case 8:\
			ASM_LOG_##debug_level##_8("%02x %02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6], head[7]);\
			break;\
		case 9:\
			ASM_LOG_##debug_level##_9("%02x %02x %02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6], head[7], head[8]);\
			break;\
		default:\
			break;\
	} \
	ASM_LOG_##debug_level##_0("[End Of Buff]");\
} 

#define ASMLIB_SD_PRINT_EXTERNAL_SIGNAL_DATA(p_signal)\
\
 ASM_LOG_LOW_REPORT_5("SIGNALING_DATA: match_id=%u, event_type_mask=%d, "\
		    "p_splice_event=%p, p_rules_event=%p, p_index_event=%p.",\
            (p_signal)->match_id,\
			((p_signal)->event_type_mask),\
		    &((p_signal)->p_splice_event),\
		    &((p_signal)->p_rules_event),\
		    &((p_signal)->p_index_event));\
    \
    if (((uint32_t)(p_signal)->event_type_mask & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)>0u)\
    {\
\
        ASM_LOG_LOW_REPORT_0("SPLICE_EVENT:");\
        ASM_LOG_LOW_REPORT_2("\tsplice_point_pts=[%ld, %lu]",\
			xint64_t_high(((p_signal)->p_splice_event.splice_point_pts)),\
			xint64_t_low(((p_signal)->p_splice_event.splice_point_pts)));\
		ASM_LOG_LOW_REPORT_2("\tsplice_duration=[%ld, %lu]",\
			xint64_t_high(((p_signal)->p_splice_event.duration)),\
			xint64_t_low(((p_signal)->p_splice_event.duration)));\
        ASM_LOG_LOW_REPORT_1("\tsplice_point_type=%s",\
			ASMLIB_SD_POINT_TYPE_2_STR(((p_signal)->p_splice_event.point_type)));\
	}\
\
    if (((uint32_t)(p_signal)->event_type_mask & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)>0u)\
    {\
\
	ASM_LOG_LOW_REPORT_1("\trules: len=%lu, rules=[",\
			*((p_signal)->p_rules_event.payload_length));\
	ASMLIB_SD_DEBUG_PRINT_BUFFER(((p_signal)->p_rules_event.rules_payload), *((p_signal)->p_rules_event.payload_length), 1024u, HIGH_REPORT);\
	ASM_LOG_LOW_REPORT_0("\t]");\
\
    } /* splice event */\
\
    if (((uint32_t)(p_signal)->event_type_mask & (uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT)>0u)\
    {\
	ASM_LOG_LOW_REPORT_0("INDEX_EVENT:");\
	\
	ASM_LOG_LOW_REPORT_2("\t"\
			"time_offset=[%ld, %lu].",\
			xint64_t_high(&((p_signal)->p_index_event.rap_before_splice->time_offset)),\
			xint64_t_low(&((p_signal)->p_index_event.rap_before_splice->time_offset)));\
\
	ASM_LOG_LOW_REPORT_1("\trelated splice point: point_type=%s ",\
			ASMLIB_SD_POINT_TYPE_2_STR(((p_signal)->p_index_event.point_type)));\
    }
/*lint +e960 order of evaluation is not important */

#ifdef __cplusplus
}
#endif

#endif /* ASMLIB_SD_DEBUG_H */
