/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
   
\*****************************************************************************/
/* SIVA => Added the define to avoid sysinit dependencies */
#define DISABLE_SYSINIT_DEPENDENCIES

#ifndef ASM_DEBUG_H
#define ASM_DEBUG_H


/* This files defines ASM debug macros */
/*****************************************************************************\
\Include files
\*****************************************************************************/

#include "nds/xstd.h"
#include "system_common.h"
#include "diag_log.h"
#include "diag_config.h"
#include "diag_pmon.h"
#include "diag_smon.h"
#include "diag_smartmon.h"
#ifndef DISABLE_SYSINIT_DEPENDENCIES
#include "asm.h"
#else
#include "asm_common.h"
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */

#ifdef __cplusplus
extern          "C" {
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*[LINEAR_DAI]-MILESTONE and few more debugs were not coming in EVO and IVP as these trace levels
  were not added in by default.So added the required trace levels in below list to get the Milestone prints.
  See gerrit id - https://gerrit-bgl01.synamedia.com/76130/*/
#define ASM_TRACE_ALL ((uint32_t)DIAG_CMN_TRACE_ASSERT      | \
                       (uint32_t)DIAG_CMN_TRACE_FATAL       | \
                       (uint32_t)DIAG_CMN_TRACE_ERROR       | \
                       (uint32_t)DIAG_CMN_TRACE_WARN        | \
                       (uint32_t)DIAG_CMN_TRACE_INFO        | \
                       (uint32_t)DIAG_CMN_TRACE_FN_ENTRY    | \
                       (uint32_t)DIAG_CMN_TRACE_FN_EXIT     | \
                       (uint32_t)DIAG_CMN_TRACE_EVENT       | \
                       (uint32_t)DIAG_CMN_TRACE_PARAMS      | \
                       (uint32_t)DIAG_CMN_TRACE_RETURN      | \
                       (uint32_t)DIAG_CMN_TRACE_MILESTONE   | \
                       (uint32_t)DIAG_CMN_TRACE_API_ENTRY   | \
                       (uint32_t)DIAG_CMN_TRACE_API_EXIT    | \
                       (uint32_t)DIAG_CMN_TRACE_CB_ENTRY    | \
                       (uint32_t)DIAG_CMN_TRACE_CB_EXIT)

#define ASM_EXIT_POINT	__ASM_EXIT_LABEL:

#define ASM_NAME					"ASM "   /*!< \brief Name of the ASM component */

#define	ASM_DECLARE_LOGGING_ID		uint32_t ASM_LoggingId;
#define	ASM_DEFINE_LOGGING_ID		extern uint32_t ASM_LoggingId;
#define	ASM_REGISTER_LOGGING_ID()	\
	DIAG_LOG_RegisterTraceSegment(ASM_NAME, (uint32_t)strlen(ASM_NAME), NULL, (DIAG_LOG_uiSegmentId_t*)&ASM_LoggingId)
#define	ASM_SET_TRACE_SETTINGS()	\
	DIAG_LOG_SetTraceSettings(ASM_LoggingId, ASM_TRACE_ALL)



#define ASM_LOG_FN_ENTRY()			 DIAG_LOG_FN_ENTRY(ASM_LoggingId)
#define ASM_LOG_FN_EXIT(message) DIAG_LOG_FN_EXIT(ASM_LoggingId, message)
#define ASM_LOG_RETURN(message)  DIAG_LOG_RETURN(ASM_LoggingId, message)

#define ASM_LOG_HIGH_REPORT_0(fmt)									DIAG_LOG_INFO(ASM_LoggingId, (fmt))
#define ASM_LOG_HIGH_REPORT_1(fmt,p1)								DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1))
#define ASM_LOG_HIGH_REPORT_2(fmt,p1,p2)							DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2))
#define ASM_LOG_HIGH_REPORT_3(fmt,p1,p2,p3)							DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3))
#define ASM_LOG_HIGH_REPORT_4(fmt,p1,p2,p3,p4)						DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_LOG_HIGH_REPORT_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_LOG_HIGH_REPORT_6(fmt,p1,p2,p3,p4,p5,p6)				DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_LOG_HIGH_REPORT_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_LOG_HIGH_REPORT_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_LOG_HIGH_REPORT_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_LOG_HIGH_REPORT_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_LOG_LOW_REPORT_0(fmt)									DIAG_LOG_INFO(ASM_LoggingId, (fmt))
#define ASM_LOG_LOW_REPORT_1(fmt,p1)								DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1))
#define ASM_LOG_LOW_REPORT_2(fmt,p1,p2)								DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2))
#define ASM_LOG_LOW_REPORT_3(fmt,p1,p2,p3)							DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3))
#define ASM_LOG_LOW_REPORT_4(fmt,p1,p2,p3,p4)						DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_LOG_LOW_REPORT_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_LOG_LOW_REPORT_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_LOG_LOW_REPORT_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_LOG_LOW_REPORT_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_LOG_LOW_REPORT_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_LOG_LOW_REPORT_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_INFO(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))





#define ASM_LOG_WARNING_0(fmt)									DIAG_LOG_WARN(ASM_LoggingId, (fmt))
#define ASM_LOG_WARNING_1(fmt,p1)								DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1))
#define ASM_LOG_WARNING_2(fmt,p1,p2)							DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2))
#define ASM_LOG_WARNING_3(fmt,p1,p2,p3)							DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2,p3))
#define ASM_LOG_WARNING_4(fmt,p1,p2,p3,p4)						DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_LOG_WARNING_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_LOG_WARNING_6(fmt,p1,p2,p3,p4,p5,p6)				DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_LOG_WARNING_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_LOG_WARNING_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_LOG_WARNING_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_LOG_WARNING_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_WARN(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_LOG_ERROR_0(fmt)									DIAG_LOG_ERROR(ASM_LoggingId, (fmt))
#define ASM_LOG_ERROR_1(fmt,p1)									DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1))
#define ASM_LOG_ERROR_2(fmt,p1,p2)								DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2))
#define ASM_LOG_ERROR_3(fmt,p1,p2,p3)							DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2,p3))
#define ASM_LOG_ERROR_4(fmt,p1,p2,p3,p4)						DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_LOG_ERROR_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_LOG_ERROR_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_LOG_ERROR_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_LOG_ERROR_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_LOG_ERROR_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_LOG_ERROR_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_ERROR(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_LOG_FATAL_0(fmt)									DIAG_LOG_FATAL(ASM_LoggingId, (fmt))
#define ASM_LOG_FATAL_1(fmt,p1)									DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1))
#define ASM_LOG_FATAL_2(fmt,p1,p2)								DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2))
#define ASM_LOG_FATAL_3(fmt,p1,p2,p3)							DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2,p3))
#define ASM_LOG_FATAL_4(fmt,p1,p2,p3,p4)						DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_LOG_FATAL_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_LOG_FATAL_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_LOG_FATAL_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_LOG_FATAL_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_LOG_FATAL_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_LOG_FATAL_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_FATAL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_LOG_MIL_0(fmt)									DIAG_LOG_MIL(ASM_LoggingId, (fmt))
#define ASM_LOG_MIL_1(fmt,p1)									DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1))
#define ASM_LOG_MIL_2(fmt,p1,p2)								DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2))
#define ASM_LOG_MIL_3(fmt,p1,p2,p3)							DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2,p3))
#define ASM_LOG_MIL_4(fmt,p1,p2,p3,p4)						DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_LOG_MIL_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_LOG_MIL_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_LOG_MIL_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_LOG_MIL_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_LOG_MIL_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_LOG_MIL_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_MIL(ASM_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_LOG_MIL_DYNAMIC_SPLICE_INDEX(session_id,packet,time_ms) DIAG_PMON_DYNAMIC_SPLICE_INDEX(ASM_LoggingId,session_id,packet,time_ms)
#define ASM_LOG_MIL_DYNAMIC_RECORD_STORE_SPLICE_INFO(session,time_msec,packet) DIAG_PMON_DYNAMIC_RECORD_STORE_SPLICE_INFO(ASM_LoggingId,session,time_msec,packet)
#define ASM_LOG_MIL_DYNAMIC_READ_SPLICE_INFO_UPDATE(session) DIAG_PMON_DYNAMIC_READ_SPLICE_INFO_UPDATE(ASM_LoggingId, session)

#define ASM_LOG_MIL_DYNAMIC_SCTE_SPLICE_MSG(session_id,avail_id) DIAG_PMON_DYNAMIC_SCTE_SPLICE_MSG(ASM_LoggingId,session_id,avail_id)
#define ASM_LOG_MIL_DYNAMIC_SCTE35_RULE(session_id,avail_id,size_bytes) DIAG_PMON_DYNAMIC_SCTE35_RULE(ASM_LoggingId,session_id,avail_id,size_bytes)
#define ASM_LOG_MIL_DYNAMIC_LIVE_SUBST_SESSION_START(session_id) DIAG_PMON_DYNAMIC_LIVE_SUBST_SESSION_START(ASM_LoggingId,session_id)
#define ASM_LOG_MIL_DYNAMIC_LIVE_SUBST_SESSION_STOP(session_id) DIAG_PMON_DYNAMIC_LIVE_SUBST_SESSION_STOP(ASM_LoggingId,session_id)
#define ASM_LOG_MIL_DYNAMIC_ENABLED() DIAG_PMON_DYNAMIC_ENABLED(ASM_LoggingId,0)
#define ASM_LOG_MIL_DYNAMIC_DISABLED() DIAG_PMON_DYNAMIC_DISABLED(ASM_LoggingId, 0)

#define ASM_LOG_MIL_DYNAMIC_SPLICE_INDEX(session_id,packet,time_ms) DIAG_PMON_DYNAMIC_SPLICE_INDEX(ASM_LoggingId,session_id,packet,time_ms)
#define ASM_LOG_MIL_DYNAMIC_RECORD_STORE_SPLICE_INFO(session,time_msec,packet) DIAG_PMON_DYNAMIC_RECORD_STORE_SPLICE_INFO(ASM_LoggingId,session,time_msec,packet)
#define ASM_LOG_MIL_DYNAMIC_READ_SPLICE_INFO_UPDATE(session) DIAG_PMON_DYNAMIC_READ_SPLICE_INFO_UPDATE(ASM_LoggingId, session)

#define ASM_LOG_MIL_DYNAMIC_START_LOOKAHEAD_MODE(session) DIAG_PMON_DYNAMIC_START_LOOKAHEAD_MODE(ASM_LoggingId, session)
#define ASM_LOG_MIL_DYNAMIC_STOP_LOOKAHEAD_MODE(session) DIAG_PMON_DYNAMIC_STOP_LOOKAHEAD_MODE(ASM_LoggingId, session)

#define ASM_LOG_MIL_DYNAMIC_PLAY_SUBST_SESSION_START(session) DIAG_PMON_DYNAMIC_PLAY_SUBST_SESSION_START(ASM_LoggingId, session)
#define ASM_LOG_MIL_DYNAMIC_PLAY_SUBST_SESSION_STOP(session) DIAG_PMON_DYNAMIC_PLAY_SUBST_SESSION_STOP(ASM_LoggingId, session)

#define ASM_LOG_MIL_DYNAMIC_RECORD_SUBST_SESSION_START(session) DIAG_PMON_DYNAMIC_RECORD_SUBST_SESSION_START(ASM_LoggingId, session)
#define ASM_LOG_MIL_DYNAMIC_RECORD_SUBST_SESSION_STOP(session) DIAG_PMON_DYNAMIC_RECORD_SUBST_SESSION_STOP(ASM_LoggingId, session)

#define ASM_LOG_MIL_DYNAMIC_SUBST_ITEM_EVENT(session_id, avail_id,campaign_id, item_upid, ev_type_str, offset_ms, speed) \
	DIAG_PMON_DYNAMIC_SUBST_ITEM_EVENT(ASM_LoggingId, session_id, avail_id,campaign_id, item_upid, ev_type_str, offset_ms, speed)

/* values for call to DIAG_PMON_DYNAMIC_SUBST_ITEM_EVENT / ASM_LOG_MIL_DYNAMIC_SUBST_ITEM_EVENT */
#define ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_START_DISPLAY	DIAG_PMON_DYNAMIC_SUBST_ITEM_START_DISPLAY
#define ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_STOP_DISPLAY	DIAG_PMON_DYNAMIC_SUBST_ITEM_STOP_DISPLAY
#define ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_SET_SPEED		DIAG_PMON_DYNAMIC_SUBST_ITEM_SET_SPEED
#define ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_SKIPPED			DIAG_PMON_DYNAMIC_SUBST_ITEM_SKIPPED
#define ASM_LOG_MIL_DYNAMIC_RB_SUBST_SESSION_START(session) DIAG_PMON_DYNAMIC_RB_RECORD_SUBST_SESSION_START(ASM_LoggingId, session)
#define ASM_LOG_MIL_DYNAMIC_RB_SUBST_SESSION_STOP(session) DIAG_PMON_DYNAMIC_RB_RECORD_SUBST_SESSION_STOP(ASM_LoggingId, session)

#define ASM_LOG_MIL_DYNAMIC_RB_PLAY_SUBST_SESSION_START(session) DIAG_PMON_DYNAMIC_RB_PLAY_SUBST_SESSION_START(ASM_LoggingId, session)
#define ASM_LOG_MIL_DYNAMIC_RB_PLAY_SUBST_SESSION_STOP(session)  DIAG_PMON_DYNAMIC_RB_PLAY_SUBST_SESSION_STOP(ASM_LoggingId, session)
#define ASM_LOG_MIL_DYNAMIC_SPLICEPOINT_TOOLATE(avail_id,ad_instance_id,campaign_id) DIAG_SMON_DYNAMIC_SPLICING_SPLICEPOINT_TOOLATE( ASM_LoggingId, avail_id, ad_instance_id, campaign_id)

/* simple jump with neither condition nor printout, NP stands for No Parameter */
#define ASM_GO_NP()\
    do { \
    	goto __ASM_EXIT_LABEL; \
    } while(0)

#define ASM_CONFIG_DEBUG_ON
/*****************************************************************************/
#ifdef ASM_CONFIG_DEBUG_ON
/* SIVA => To resolve compilation error */
#define ASM_DEBUG_DEFINE_FUNC(func)		DIAG_DECLARE_FUNCTION(#func);

#define ASMLIB_ABORT_FUNC(text, file_name, line_num, expression)	ASMLIB_Abort_With_Arg(text, file_name, line_num, expression)
#define ASM_ASSERT(expression)	\
	((expression) ? (void) 1u : ((void)ASMLIB_ABORT_FUNC("**** ASM_ASSERT failed on:", __FILE__,  __LINE__, #expression)))

/*lint -e960 order of evaluation is not important */
#define ASM_CHECK_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    ASM_LOG_ERROR_6("***** ASM_CHECK_P %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int)(p1), (int)(p1), (int)(p2), (int)(p2)); \
	} \
    } while(0) 		
/*lint +e960 order of evaluation is not important */

#define ASM_ERR_GO(expression) \
    do { \
	if (!(expression)) { \
	    ASM_LOG_ERROR_1("**** ERR_GO: %s failed", #expression); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)
#define ASM_JMP_GO(expression) \
    do { \
	if (!(expression)) { \
	    ASM_LOG_LOW_REPORT_1("**** JMP_GO: %s failed", #expression); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)
    
/*lint -e960 order of evaluation is not important */
#define ASM_ERR_GO_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    ASM_LOG_ERROR_6("***** ERR_GO_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */
	
/*lint -e960 order of evaluation is not important */
#define ASM_JMP_GO_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    ASM_LOG_LOW_REPORT_6("***** JMP_GO_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */
	
#define ASM_ERR_GO_S(expression) \
    do { \
	if (!(expression)) { \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)
#define ASM_JMP_GO_S(expression) ASM_ERR_GO_S(expression)

/*lint -e960 order of evaluation is not important */
#define ASM_ERR_CHECK_RAISE(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    ASM_LOG_ERROR_1("**** ERR_CHECK_RAISE: %s failed", #expression); \
	    stat = (err); \
	    ASM_LOG_ERROR_2("**** ERR_CHECK_RAISE: Setting %s to %s", #stat, #err); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */

#define ASM_ERR_CHECK_RAISE_S(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    stat = (err); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)

/*lint -e960 order of evaluation is not important */
#define ASM_ERR_CHECK_RAISE_P(p1,p2,stat,err) \
    do { \
	if (!((p1) == (p2))) { \
	    ASM_LOG_LOW_REPORT_6("***** ERR_CHECK_RAISE_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    stat = (err); \
	    ASM_LOG_ERROR_2("**** ERR_CHECK_RAISE: Setting %s to %s", #stat, #err); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */

#define ASM_XERR_GO_STR(expression, str, number) \
    do { \
 if (!(expression)) { \
    ASM_LOG_ERROR_3("**** XERR_GO: %s failed, %s [0x%x]", #expression, str, number); \
    goto __ASM_EXIT_LABEL; \
 } \
    } while(0)


/*lint -e960 order of evaluation is not important */
#define ASM_ERR_RAISE(stat, err) \
    do { \
	stat = (err); \
	ASM_LOG_ERROR_2("**** ERR_RAISE: Setting %s to %s", #stat, #err); \
	goto __ASM_EXIT_LABEL; \
    } while (0)
/*lint +e960 order of evaluation is not important */

#define ASM_ERR_AB(expression) \
    do { \
	if (!(expression)) { \
	    ASM_LOG_ERROR_1("**** ERR_AB: %s failed", #expression); \
	    (void) ASMLIB_ABORT_FUNC("**** ERR_AB failed!", __FILE__,  __LINE__, ""); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)

/*lint -e960 order of evaluation is not important */
#define ASM_ERR_AB_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    ASM_LOG_ERROR_6("***** ERR_AB_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    (void) ASMLIB_ABORT_FUNC("**** ERR_AB_P failed!", __FILE__,  __LINE__, ""); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */

/*===========================================================================*/
/** @brief print message text and abort execution
    @param[in] text			message text
    @param[in] file_name	__FILE__ macro at calling line
    @param[in] line_num		__LINE__ macro at calling line
    @param[in] expression	The expression that cause the abort
    @return does not return
*/
 void ASMLIB_Abort_With_Arg(const char *text, char *file_name, int line_num, const char *expression);
/*===========================================================================*/
 
#else	/* ASM_CONFIG_DEBUG_ON */
#define ASM_DEBUG_DEFINE_FUNC(func)

#define ASM_ASSERT(expression)		((void) 0)
#define ASM_CHECK_P(p1,p2)	((void) 0)
   
#define ASM_ERR_GO(expression) \
    do { \
	if (!(expression)) { \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)

#define ASM_ERR_GO_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)

#define ASM_ERR_CHECK_RAISE(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    stat = (err); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)

#define ASM_ERR_CHECK_RAISE_P(p1,p2,stat,err) \
    do { \
	if (!((p1) == (p2))) { \
	    stat = (err); \
	    goto __ASM_EXIT_LABEL; \
	} \
    } while(0)

#define ASM_XERR_GO_STR(expression, str, number) \
    do { \
 if (!(expression)) { \
	 goto __ASM_EXIT_LABEL; \
 } \
   } while(0)


#define ASM_ERR_RAISE(stat, err) \
    do { \
	stat = (err); \
	goto __ASM_EXIT_LABEL; \
    } while (0)
 
#define ASM_JMP_GO(expression)						ASM_ERR_GO(expression)
#define ASM_JMP_GO_P(p1,p2)						ASM_ERR_GO_P(p1,p2)
#define ASM_ERR_GO_S(expression)					ASM_ERR_GO(expression)
#define ASM_JMP_GO_S(expression)					ASM_ERR_GO_S(expression)
#define ASM_ERR_CHECK_RAISE_S(expression,stat,err) ASM_ERR_CHECK_RAISE(expression,stat,err)
#define ASM_ERR_AB(expression)						ASM_ERR_GO(expression)
#define ASM_ERR_AB_P(p1,p2)						ASM_ERR_GO_P(p1,p2)
   
#endif /* ASM_CONFIG_DEBUG_ON */

/*===========================================================================*/
/** @brief Initializes Diag interface
    @return ASM_COMMON_STATUS_OK if succesful, ASM_COMMON_STATUS_FAILURE otherwise
*/
SYSTEM_STATUS ASMLIB_InitDiag(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Terminates Diag interface
    @return ASM_COMMON_STATUS_OK if succesful, ASM_COMMON_STATUS_FAILURE otherwise
*/
SYSTEM_STATUS ASMLIB_TermDiag (void);
/*===========================================================================*/


#define ASM_ERR_OK_GO(expression)	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(expression))

#ifdef __cplusplus
}
#endif

#endif /* ASM_DEBUG_H */

