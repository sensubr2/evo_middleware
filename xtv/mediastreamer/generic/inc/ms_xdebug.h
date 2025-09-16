/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: redefine XDEBUG_EXIT_POINT so that the emacs indentation works
           properly.

\*****************************************************************************/

#ifndef MS_XDEBUG_H
#define MS_XDEBUG_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <sys/time.h>

/* project include files */

#define ASSOCIATION_SUPPORTED

#include "xdebug.h"
#include "ms_common.hpp"
#include "test_macros.h"
#include "ms.h" /* for MS_STATUS */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* global MS group infor */

XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_MS, "MS");

/* in order to change all MS xdebug_trace1 to warn level print, uncomment the following define */
/* #define MS_TRACE1_TO_WARN */


#ifdef SYSTEM_TYPE_MHA
#define SEGMENT_LOG_INFO MHAP_LOGS_INFO_MS
#endif

/* add definition of _GROUP_ID_ and _FILE_NAME_ for new xdebug */
#define	_GROUP_ID_      XDEBUG_G_MS
#define _FILE_NAME_  __FILE__

/* PMON prints */
#ifdef SYSTEM_TYPE_FUSION
#define MS_PMON_PLAY_EOF(xconn) MSM_PMON_PLAY_EOF(xconn)
#define MS_PMON_PLAY_BOF(xconn) MSM_PMON_PLAY_BOF(xconn)
#define MS_PMON_BDL_CNP_ARRIVAL(con, chunk_id, total_chunk, content_id, chunk_size, chunk_offset_hi, chunk_offset_low) MSM_PMON_BDL_CNP_ARRIVAL(con, chunk_id, total_chunk, content_id, chunk_size, chunk_offset_hi, chunk_offset_low)
#else
#define MS_PMON_PLAY_EOF(xconn)
#define MS_PMON_PLAY_BOF(xconn)
#define MS_PMON_BDL_CNP_ARRIVAL(con, chunk_id, total_chunk, content_id, chunk_size, chunk_offset_hi, chunk_offset_low)
#endif


#ifndef SYSTEM_TYPE_FUSION
#ifndef XDEBUG_DEFINE_FUNC_INFO_STATIC
#define XDEBUG_DEFINE_FUNC_INFO_STATIC(x) XDEBUG_DEFINE_FUNC_INFO(x)
#endif
#endif


#if (defined SYSTEM_TYPE_FUSION) && !(defined PC_COMPILATION)
#define MS_MIL_DBG_0(text)	MSM_MILESTONE_DBG_0(text)
#define MS_MIL_DBG_1(text, p1)		MSM_MILESTONE_DBG_1(text, p1)
#define MS_MIL_DBG_2(text, p1, p2)		MSM_MILESTONE_DBG_2(text, p1, p2)
#define MS_MIL_DBG_3(text, p1, p2, p3)		MSM_MILESTONE_DBG_3(text, p1, p2, p3)
#define MS_MIL_DBG_4(text, p1, p2, p3, p4)		MSM_MILESTONE_DBG_4(text, p1, p2, p3, p4)
#define MS_MIL_DBG_5(text, p1, p2, p3, p4, p5)		MSM_MILESTONE_DBG_5(text, p1, p2, p3, p4, p5)
#define MS_MIL_DBG_6(text, p1, p2, p3, p4, p5, p6)		MSM_MILESTONE_DBG_6(text, p1, p2, p3, p4, p5, p6)
#define MS_MIL_DBG_7(text, p1, p2, p3, p4, p5, p6, p7)		MSM_MILESTONE_DBG_7(text, p1, p2, p3, p4, p5, p6, p7)
#define MS_MIL_DBG_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		MSM_MILESTONE_DBG_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#define MS_MIL_DBG_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		MSM_MILESTONE_DBG_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#elif ((defined SYSTEM_TYPE_MOR_CDI) || (defined SYSTEM_TYPE_MHA) || (defined PC_COMPILATION))
#define MS_MIL_DBG_0(text)	XDEBUG_PRINT_0(XDEBUG_LEVEL_MILESTONE, text)
#define MS_MIL_DBG_1(text, p1)		XDEBUG_PRINT_1(XDEBUG_LEVEL_MILESTONE, text, p1)
#define MS_MIL_DBG_2(text, p1, p2)		XDEBUG_PRINT_2(XDEBUG_LEVEL_MILESTONE, text, p1, p2)
#define MS_MIL_DBG_3(text, p1, p2, p3)		XDEBUG_PRINT_3(XDEBUG_LEVEL_MILESTONE, text, p1, p2, p3)
#define MS_MIL_DBG_4(text, p1, p2, p3, p4)		XDEBUG_PRINT_4(XDEBUG_LEVEL_MILESTONE, text, p1, p2, p3, p4)
#define MS_MIL_DBG_5(text, p1, p2, p3, p4, p5)		XDEBUG_PRINT_5(XDEBUG_LEVEL_MILESTONE, text, p1, p2, p3, p4, p5)
#define MS_MIL_DBG_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_PRINT_6(XDEBUG_LEVEL_MILESTONE, text, p1, p2, p3, p4, p5, p6)
#define MS_MIL_DBG_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_PRINT_7(XDEBUG_LEVEL_MILESTONE, text, p1, p2, p3, p4, p5, p6, p7)
#define MS_MIL_DBG_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_PRINT_8(XDEBUG_LEVEL_MILESTONE, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define MS_MIL_DBG_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_PRINT_9(XDEBUG_LEVEL_MILESTONE, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#else
/* TBD: this error is importatnt, but can't leave it on now since MSM includes this file in msm_acq.c and msm_acq_stub.c
They were asked to remove inclusion and once they do we shall reactivate this error. */
/* #error "SYSTEM TYPE NOT DEFINED - DON'T KNOW WHAT TO DO" */
#endif



/*
  remove the trailing ':' from the definition so that we can add it in the
  source code of each file and then the label: will be indented like a label
  should be.
*/
#undef XDEBUG_EXIT_POINT
#define XDEBUG_EXIT_POINT	__XDEBUG_EXIT_LABEL

/* simply goto with no cond check or prints*/
#undef MS_GOTO_EXIT_POINT
#define MS_GOTO_EXIT_POINT 	goto __XDEBUG_EXIT_LABEL

#define MS_XDEBUG_GROUP_ID XDEBUG_G_MS /* TODO: to be defined properly */

/* Assert macro: decide whether to assert or just print an error for
   a specific ms_status */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) && !(defined PC_COMPILATION)
#define MS_CONDITIONAL_ABORT(ms_status, message) \
if (ms_status != MS_STATUS_OK) { \
    if((MS_XDEBUG_IsAbortEnabled() == XTRUE) && \
       (MS_XDEBUG_IsAbortStatus(ms_status) == XTRUE)) { \
       XDEBUG_ERR1_1("MS ASSERT FAILED: [%s]", message); \
       XDEBUG_ASSERT_ZERO(message); \
    } else if (MS_XDEBUG_IsAbortStatus(ms_status) == XTRUE) { \
       XDEBUG_ERR1_1("MS ASSERT FAILED: [%s]", message); \
    } else { \
       XDEBUG_ERR1_1("MS Error: [%s]", \
		     MS_COMMON_StatusToString(ms_status));	\
    } \
}
#define MS_ASSERT_ZERO(message) \
MS_TEST_HOOKS_ASSERT_ZERO(message); \
if (MS_XDEBUG_IsAbortEnabled() == XTRUE) { \
    XDEBUG_ASSERT_ZERO(message); \
} else { \
    XDEBUG_ERR1_1("MS ASSERT FAILED: [%s]", message); \
}
#define MS_ASSERT(condition) \
    ({XBOOL cond=(condition)?XTRUE:XFALSE;				\
	MS_TEST_HOOKS_ASSERT(cond);					\
	if (MS_XDEBUG_IsAbortEnabled() == XTRUE) {			\
	    XDEBUG_ASSERT(cond);					\
	} else {							\
	    if (!(cond)) {						\
		XDEBUG_ERR1_1("MS ASSERT FAILED: [%s]", #condition);		\
	    }								\
	}								\
    });

#define MS_XERR_AB(condition)						\
    ({XBOOL cond=(condition)?XTRUE:XFALSE;				\
	MS_TEST_HOOKS_ASSERT(cond);				\
	if (MS_XDEBUG_IsAbortEnabled() == XTRUE) {			\
	    XERR_AB(cond);						\
	} else {							\
	    if (!(cond)) {						\
		XDEBUG_ERR1_1("MS ASSERT FAILED: [%s]", #condition);	\
		XERR_GO(cond);					\
	    }								\
	}								\
    });


#else /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */
#define MS_CONDITIONAL_ABORT(ms_status, message)
#define MS_ASSERT_ZERO(message)
#define MS_ASSERT(condition)
#define MS_XERR_AB(condition) XERR_GO(condition)
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

/* TODO - to update appropriately */
typedef enum _XDEBUG_MS_FILE_ID {
    E_XDEBUG_MS_432_API_FILE_ID = 1,
    E_XDEBUG_MS_FUSION_API_FILE_ID,
    E_XDEBUG_MS_SYS_INIT_FILE_ID,
    E_XDEBUG_MS_COMMON_FILE_ID,
    E_XDEBUG_MS_item_mgr_FILE_ID,
    E_XDEBUG_MS_chain_factory_FILE_ID,
    E_XDEBUG_MS_filter_mgr_FILE_ID,
    E_XDEBUG_MS_ITEM_FILE_ID,
    E_XDEBUG_MS_filter_FILE_ID,
    E_XDEBUG_MS_srcpull_FILE_ID,
    E_XDEBUG_MS_srcpush_FILE_ID,
    E_XDEBUG_MS_destpull_FILE_ID,
    E_XDEBUG_MS_destpush_FILE_ID,
    E_XDEBUG_MS_SINK_FILE_ID,
    E_XDEBUG_MS_thread_pool_FILE_ID,
    E_XDEBUG_MS_porting2posix_FILE_ID,
    E_XDEBUG_MS_stopwatch_FILE_ID,
    E_XDEBUG_MS_xcon_dev_FILE_ID,
    E_XDEBUG_MS_filter_stubs_FILE_ID,
    E_XDEBUG_MS_disksrc_FILE_ID,
    E_XDEBUG_MS_security_FILE_ID,
    E_XDEBUG_MS_demux_inp_FILE_ID,
    E_XDEBUG_MS_semman_FILE_ID,
    E_XDEBUG_MS_port2win_FILE_ID,
    E_XDEBUG_MS_REMUX_FILE_ID,
    E_XDEBUG_MS_TRANSCODER_FILE_ID,
    E_XDEBUG_MS_OUTPUTBUFF_FILE_ID,
    E_XDEBUG_MS_netdest_FILE_ID,
    E_XDEBUG_MS_POSITIONER_FILE_ID,
    E_XDEBUG_MS_BDL_FILE_ID,
    E_XDEBUG_MS_tee_FILE_ID,
    E_XDEBUG_MS_event_mgr_FILE_ID,
    E_XDEBUG_MS_srcpullstub_FILE_ID,
    E_XDEBUG_MS_destpullstub_FILE_ID,
    E_XDEBUG_MS_test_remux_FILE_ID,
    E_XDEBUG_MS_remux_sim_FILE_ID,
    E_XDEBUG_MS_hfifo_FILE_ID,
    E_XDEBUG_MS_timer_FILE_ID,
    E_XDEBUG_MS_test_hfifo_FILE_ID,
    E_XDEBUG_MS_remuxl2j_FILE_ID,
    E_XDEBUG_BUFFER_MGR_FILE_ID,
    E_XDEBUG_SECURE_BUFFER_MGR_FILE_ID,
    E_XDEBUG_MS_BUFFERPUMP_FILE_ID,
    E_XDEBUG_MS_DISPLAY_FILE_ID,
    E_XDEBUG_MS_PULL_NETSRC_FILE_ID,
    E_XDEBUG_MS_PULL_HORIZONTAL_NETSRC_FILE_ID,
    E_XDEBUG_MS_REPEATER_FILE_ID,
    E_XDEBUG_MS_CDI_SERVER_FILE_ID,
    E_XDEBUG_MS_MDI_SERVER_FILE_ID,
    E_XDEBUG_MS_NET_TAG_HEADER_FILE_ID,
#ifdef USE_FIFO_SIMULATOR
    E_XDEBUG_MS_HTTP_SERVER_FILE_ID,
#endif
    E_XDEBUG_MS_FS_SERVER_FILE_ID,
    E_XDEBUG_MS_TEST_FS_SERVER_FILE_ID,
    E_XDEBUG_MS_SECURITY_FILE_ID,
    E_XDEBUG_MS_DIAGNOSTIC_FILE_ID,
    E_XDEBUG_MS_BUFF_DEST_FILE_ID,
    E_XDEBUG_MS_EXPORT_API_FILE_ID,
    E_XDEBUG_MS_FRONTEND_SERVER_FILE_ID,
    E_XDEBUG_MS_CONFIG_MGR_FILE_ID,
    E_XDEBUG_MS_UTILS_FILE_ID,
    E_XDEBUG_MS_JOB_FILE_ID,
    E_XDEBUG_MS_NETSRC_FILE_ID,
    E_XDEBUG_MS_PACER_FILE_ID,
    E_XDEBUG_MS_PULL_PACER_FILE_ID,
    E_XDEBUG_MS_BIT_PACER_OBJ_FILE_ID,
    E_XDEBUG_MS_SML_SEND_SERVER_FILE_ID,
    E_XDEBUG_MS_NET_SEND_SERVER_FILE_ID,
    E_XDEBUG_MS_WATCHDOG_FILE_ID,
    E_XDEBUG_MS_SML_RX_SRV_FILE_ID,
    E_XDEBUG_MS_DISKDEST_FILE_ID,
    E_XDEBUG_MS_TRANSITION_CONTROLLER_FILE_ID,
    E_XDBG_MS_CDI_SERVER_CHUNK_FILE_ID,
    E_XDBG_MS_CDI_SERVER_DEMUX_FILE_ID,
    E_XDEBUG_MS_PORT_FILE_ID,
    E_XDEBUG_MS_PORT_POSIX_COMMON_FILE_ID,
    E_XDEBUG_MS_PORT_MEM_STATIC_FILE_ID,
    E_XDEBUG_MS_PORT_CE_INFO_FILE_ID,
    E_XDEBUG_MS_UDP_RX_SRV_FILE_ID,
    E_XDEBUG_MS_RTP_RX_SRV_FILE_ID,
    E_XDEBUG_MS_MEMORY_MGR_FILE_ID,
    E_XDEBUG_MS_QMGR_FILE_ID,
    E_XDEBUG_MS_INITERM_FILE_ID,
    E_XDEBUG_MS_ES_FILTER_PROXY_FILE_ID,
    E_XDEBUG_MS_AUDIO_OUTPUT_PROXY_FILE_ID,
    E_XDEBUG_THREAD_PARAMS_FILE_ID,
    E_XDEBUG_SMP_STUB_PMT_FILE_ID,
    E_XDEBUG_SMP_STUB_DEV_RES_FILE_ID,
    E_XDEBUG_TEST_CHAIN_FILE_ID,
    E_XDEBUG_MS_MONITOR_FILE_ID,
    E_XDEBUG_MS_FTSRC_FILE_ID,
    E_XDEBUG_MS_VOD_SECURITY_FILE_ID,
    E_XDEBUG_MS_PORT_VFS_STUB_FILE_ID,
    E_XDEBUG_MS_IOCTL_DEBUG_FILE_ID,
    E_XDEBUG_LLIST_FILE_ID,
    E_XDEBUG_MS_CDI_PROXY_TO_ICDIP_FILE_ID,
    E_XDEBUG_MS_NET_LAYER_FILE_ID,
    E_XDEBUG_MS_DECODER_SYNC_FILE_ID,
    E_XDEBUG_MS_HTTP_NET_LAYER_FILE_ID,
    E_XDEBUG_MS_FUSION_HTTP_NET_LAYER_FILE_ID,
    E_XDEBUG_MS_UDP_NET_LAYER_FILE_ID,
    E_XDEBUG_MS_FLM_NET_LAYER_FILE_ID,
    E_XDEBUG_MS_ABRSRC_ASYNC_FILE_ID,
    E_XDEBUG_MS_ABRSRC_SYNC_FILE_ID,
    E_XDEBUG_MS_COMMAND_HANDLER_FILE_ID,
    E_XDEBUG_MS_CLIENT_TRANSITION_CONTROLLER_FILE_ID,
    E_XDEBUG_MS_UDP_TRANSITION_CONTROLLER_FILE_ID,
    E_XDEBUG_MS_STREAMING_SYNC_FILE_ID,
    E_XDEBUG_MS_THREAD_POOL_FILE_ID,
    E_XDEBUG_MS_HTTP_SERVER_FILE_ID,
    E_XDEBUG_MS_NET_WRITE_CLIENT_SIM,
    E_XDEBUG_MS_GRAPHS_FILE_ID,
    E_XDEBUG_MS_POSITION_TRACKER_FILE_ID,
    E_XDEBUG_MS_GPDMA_FILE_ID,
    E_XDEBUG_MS_GOI_FILE_ID,
    E_XDEBUG_MS_GENERAL_SPUSH_DPUSH_FILE_ID,
    E_XDEBUG_MS_GENERAL_SPULL_DPULL_FILE_ID,
    E_XDEBUG_MS_CMD_MGR_FILE_ID,
    E_XDEBUG_MS_CDI_SIM_FILE_ID,
    E_XDEBUG_MS_USER_CONTENT_TRANSCONT_FILE_ID,
    E_XDEBUG_MS_USER_CONTENT_STATE_MACHINE_FILE_ID,
    E_XDEBUG_MS_USER_CONTENT_DECODER_STARTER_FILE_ID,
    E_XDEBUG_MS_UcParser_FILE_ID,
    E_XDEBUG_MS_DecoderWriter_FILE_ID,
    E_XDEBUG_MS_FLM_SIM_FILE_ID,
    E_XDEBUG_MS_UcServer_FILE_ID,
    E_XDEBUG_MS_HUB_FILE_ID,
    E_XDEBUG_MS_SPLICER_MGR_FILE_ID,
    E_XDEBUG_MS_SPLICER_FILE_ID,
    E_XDEBUG_MS_ESP_FILE_ID,
    E_XDEBUG_MS_ESP_PROXY_FILE_ID,
    E_XDEBUG_MS_INJECTION_LIMITER_FILE_ID,
    E_XDEBUG_MS_SPLICING_FILE_ID,
    E_XDEBUG_MS_XDEBUG_FILE_ID,
    E_XDEBUG_MS_DTT_FILE_ID,
    E_XDEBUG_MS_DRM_PUSH_FILTER_FILE_ID,
    E_XDEBUG_MS_DRM_PULL_FILTER_FILE_ID,
    E_XDEBUG_MS_DRM_VGC_CLIENT_FILE_ID,
    E_XDEBUG_MS_DRM_SIM_SERVER_FILE_ID,
    E_XDEBUG_MS_DRM_SIM_CLIENT_FILE_ID,
    E_XDEBUG_MS_DRM_CLIENT_FILE_ID,
    E_XDEBUG_MS_DRM_LICENSE_MGR_FILTER_FILE_ID,
    E_XDEBUG_MS_MCP_GENERIC_FILE_ID,
    E_XDEBUG_MS_MDI_INDEXER_PROXY_FILE_ID,
    E_XDEBUG_MS_SESSION_FILE_ID,
    E_XDEBUG_MS_SESSION_MGR_FILE_ID,
    E_XDEBUG_MS_BLOB_INJECTOR_FILE_ID,
    E_XDEBUG_MS_PES_UTILS_FILE_ID,
    E_XDEBUG_MS_DLI_SERVER_FILE_ID,
    E_XDEBUG_MS_TRANSCODER_EOF_SYNC_FILE_ID,
    E_XDEBUG_MS_NET_REQUEST_MANAGER_FILE_ID,
    E_XDEBUG_MS_PMTINJECTOR_FILE_ID,
    E_XDEBUG_MS_SOFT_RASP_FILE_ID,
    E_XDEBUG_MS_DRM_LICENSE_STORE_FILTER_FILE_ID,
    E_XDEBUG_MS_RANGE_LIMITER_FILE_ID,
    E_XDEBUG_MS_SHARED_FILTER_FILE_ID,
    E_XDEBUG_MS_ABR_DOWNLOADER_FILE_ID,
    E_XDEBUG_MS_DRM_HARDENING_CLIENT_FILE_ID,
    E_XDEBUG_MS_LOCAL_NET_LAYER_FILE_ID,
    E_XDEBUG_MS_SW_DEMUX_RESTAMP_FILE_ID,
    E_XDEBUG_MS_CLOCKSYNC_PROXY_FILE_ID,
    E_XDEBUG_THREADSAFE_BUFFER_MGR_FILE_ID,
    E_XDEBUG_MS_SW_TSP_FILE_ID,
    E_XDEBUG_MS_USB_CAM_FILE_ID,

} XDEBUG_MS_FILE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
void MS_PC_LOG_PRINT_FUNC(char *a_LogLevel, uint32_t a_Line, char *a_File, char *a_Function, char *a_LogFormat, ...);
/*===========================================================================*/

#if (defined MS_DEBUG_TO_PRINTF) || (defined PC_COMPILATION)

#ifndef __GM_MS_GLOBAL_VARIABLE__
#define __GM_MS_GLOBAL_VARIABLE__
#endif

/* MSDEBUG MACROS */
/* void MS_PC_LOG_PRINT_FUNC(char *a_LogLevel, ...);    */

#ifdef PC_COMPILATION /* macros shouldn't use other components defines */


#define MS_EXPAND_BUF(...) __VA_ARGS__

#define MS_PC_LOG_WRITE(level, line, file, function, buf) do { \
   MS_PC_LOG_PRINT_FUNC(level, (uint32_t)line, (char *)file, (char *)function, MS_EXPAND_BUF buf);\
   } while(0)

#undef XDEBUG_TRACE1_0
#define XDEBUG_TRACE1_0(fmt)              MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt))
#undef XDEBUG_TRACE1_1
#define XDEBUG_TRACE1_1(fmt,p1)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1))
#undef XDEBUG_TRACE1_2
#define XDEBUG_TRACE1_2(fmt,p1, p2)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2))
#undef XDEBUG_TRACE1_3
#define XDEBUG_TRACE1_3(fmt,p1, p2, p3)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3))
#undef XDEBUG_TRACE1_4
#define XDEBUG_TRACE1_4(fmt,p1, p2, p3, p4)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4))
#undef XDEBUG_TRACE1_5
#define XDEBUG_TRACE1_5(fmt,p1, p2, p3, p4, p5)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5))
#undef XDEBUG_TRACE1_6
#define XDEBUG_TRACE1_6(fmt,p1, p2, p3, p4, p5, p6)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6))
#undef XDEBUG_TRACE1_7
#define XDEBUG_TRACE1_7(fmt,p1, p2, p3, p4, p5, p6, p7)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7))
#undef XDEBUG_TRACE1_8
#define XDEBUG_TRACE1_8(fmt,p1, p2, p3, p4, p5, p6, p7, p8)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8))
#undef XDEBUG_TRACE1_9
#define XDEBUG_TRACE1_9(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9))
#undef XDEBUG_TRACE1_10
#define XDEBUG_TRACE1_10(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)           MS_PC_LOG_WRITE("TRACE1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))


#undef XDEBUG_TRACE2_0
#define XDEBUG_TRACE2_0(fmt)              MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt))
#undef XDEBUG_TRACE2_1
#define XDEBUG_TRACE2_1(fmt,p1)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1))
#undef XDEBUG_TRACE2_2
#define XDEBUG_TRACE2_2(fmt,p1, p2)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2))
#undef XDEBUG_TRACE2_3
#define XDEBUG_TRACE2_3(fmt,p1, p2, p3)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3))
#undef XDEBUG_TRACE2_4
#define XDEBUG_TRACE2_4(fmt,p1, p2, p3, p4)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4))
#undef XDEBUG_TRACE2_5
#define XDEBUG_TRACE2_5(fmt,p1, p2, p3, p4, p5)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5))
#undef XDEBUG_TRACE2_6
#define XDEBUG_TRACE2_6(fmt,p1, p2, p3, p4, p5, p6)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6))
#undef XDEBUG_TRACE2_7
#define XDEBUG_TRACE2_7(fmt,p1, p2, p3, p4, p5, p6, p7)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7))
#undef XDEBUG_TRACE2_8
#define XDEBUG_TRACE2_8(fmt,p1, p2, p3, p4, p5, p6, p7, p8)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8))
#undef XDEBUG_TRACE2_9
#define XDEBUG_TRACE2_9(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9))
#undef XDEBUG_TRACE2_10
#define XDEBUG_TRACE2_10(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)           MS_PC_LOG_WRITE("TRACE2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))


#undef XDEBUG_WARN1_0
#define XDEBUG_WARN1_0(fmt)              MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt))
#undef XDEBUG_WARN1_1
#define XDEBUG_WARN1_1(fmt,p1)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1))
#undef XDEBUG_WARN1_2
#define XDEBUG_WARN1_2(fmt,p1, p2)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2))
#undef XDEBUG_WARN1_3
#define XDEBUG_WARN1_3(fmt,p1, p2, p3)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3))
#undef XDEBUG_WARN1_4
#define XDEBUG_WARN1_4(fmt,p1, p2, p3, p4)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4))
#undef XDEBUG_WARN1_5
#define XDEBUG_WARN1_5(fmt,p1, p2, p3, p4, p5)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5))
#undef XDEBUG_WARN1_6
#define XDEBUG_WARN1_6(fmt,p1, p2, p3, p4, p5, p6)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6))
#undef XDEBUG_WARN1_7
#define XDEBUG_WARN1_7(fmt,p1, p2, p3, p4, p5, p6, p7)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7))
#undef XDEBUG_WARN1_8
#define XDEBUG_WARN1_8(fmt,p1, p2, p3, p4, p5, p6, p7, p8)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8))
#undef XDEBUG_WARN1_9
#define XDEBUG_WARN1_9(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9))
#undef XDEBUG_WARN1_10
#define XDEBUG_WARN1_10(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)           MS_PC_LOG_WRITE("WARN1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))


#undef XDEBUG_WARN2_0
#define XDEBUG_WARN2_0(fmt)              MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt))
#undef XDEBUG_WARN2_1
#define XDEBUG_WARN2_1(fmt,p1)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1))
#undef XDEBUG_WARN2_2
#define XDEBUG_WARN2_2(fmt,p1, p2)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2))
#undef XDEBUG_WARN2_3
#define XDEBUG_WARN2_3(fmt,p1, p2, p3)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3))
#undef XDEBUG_WARN2_4
#define XDEBUG_WARN2_4(fmt,p1, p2, p3, p4)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4))
#undef XDEBUG_WARN2_5
#define XDEBUG_WARN2_5(fmt,p1, p2, p3, p4, p5)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5))
#undef XDEBUG_WARN2_6
#define XDEBUG_WARN2_6(fmt,p1, p2, p3, p4, p5, p6)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6))
#undef XDEBUG_WARN2_7
#define XDEBUG_WARN2_7(fmt,p1, p2, p3, p4, p5, p6, p7)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7))
#undef XDEBUG_WARN2_8
#define XDEBUG_WARN2_8(fmt,p1, p2, p3, p4, p5, p6, p7, p8)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8))
#undef XDEBUG_WARN2_9
#define XDEBUG_WARN2_9(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9))
#undef XDEBUG_WARN2_10
#define XDEBUG_WARN2_10(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)           MS_PC_LOG_WRITE("WARN2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))


#undef XDEBUG_ERR1_0
#define XDEBUG_ERR1_0(fmt)              MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt))
#undef XDEBUG_ERR1_1
#define XDEBUG_ERR1_1(fmt,p1)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1))
#undef XDEBUG_ERR1_2
#define XDEBUG_ERR1_2(fmt,p1, p2)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2))
#undef XDEBUG_ERR1_3
#define XDEBUG_ERR1_3(fmt,p1, p2, p3)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3))
#undef XDEBUG_ERR1_4
#define XDEBUG_ERR1_4(fmt,p1, p2, p3, p4)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4))
#undef XDEBUG_ERR1_5
#define XDEBUG_ERR1_5(fmt,p1, p2, p3, p4, p5)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5))
#undef XDEBUG_ERR1_6
#define XDEBUG_ERR1_6(fmt,p1, p2, p3, p4, p5, p6)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6))
#undef XDEBUG_ERR1_7
#define XDEBUG_ERR1_7(fmt,p1, p2, p3, p4, p5, p6, p7)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7))
#undef XDEBUG_ERR1_8
#define XDEBUG_ERR1_8(fmt,p1, p2, p3, p4, p5, p6, p7, p8)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8))
#undef XDEBUG_ERR1_9
#define XDEBUG_ERR1_9(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9))
#undef XDEBUG_ERR1_10
#define XDEBUG_ERR1_10(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)           MS_PC_LOG_WRITE("ERR1",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))


#undef XDEBUG_ERR2_0
#define XDEBUG_ERR2_0(fmt)              MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt))
#undef XDEBUG_ERR2_1
#define XDEBUG_ERR2_1(fmt,p1)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1))
#undef XDEBUG_ERR2_2
#define XDEBUG_ERR2_2(fmt,p1, p2)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2))
#undef XDEBUG_ERR2_3
#define XDEBUG_ERR2_3(fmt,p1, p2, p3)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3))
#undef XDEBUG_ERR2_4
#define XDEBUG_ERR2_4(fmt,p1, p2, p3, p4)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4))
#undef XDEBUG_ERR2_5
#define XDEBUG_ERR2_5(fmt,p1, p2, p3, p4, p5)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5))
#undef XDEBUG_ERR2_6
#define XDEBUG_ERR2_6(fmt,p1, p2, p3, p4, p5, p6)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6))
#undef XDEBUG_ERR2_7
#define XDEBUG_ERR2_7(fmt,p1, p2, p3, p4, p5, p6, p7)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7))
#undef XDEBUG_ERR2_8
#define XDEBUG_ERR2_8(fmt,p1, p2, p3, p4, p5, p6, p7, p8)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8))
#undef XDEBUG_ERR2_9
#define XDEBUG_ERR2_9(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9))
#undef XDEBUG_ERR2_10
#define XDEBUG_ERR2_10(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)           MS_PC_LOG_WRITE("ERR2",__LINE__,__FILE__ ,__FUNCTION__ ,(fmt,p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#undef XDEBUG_ASSERT
#define XDEBUG_ASSERT(cond) g_ms_xdebug_dummy_variable = 0; if(!(cond)) {MS_PC_LOG_WRITE("XDEBUG_ASSERT",__LINE__,__FILE__ ,__FUNCTION__ ,(""));}
#undef XDEBUG_ASSERT_ZERO
#define XDEBUG_ASSERT_ZERO(message) g_ms_xdebug_dummy_variable = 0; MS_PC_LOG_WRITE("XDEBUG_ASSERT_ZERO",__LINE__,__FILE__ ,__FUNCTION__ ,("%s", (message)));
#undef XERR_RAISE
#define XERR_RAISE(variable, status) g_ms_xdebug_dummy_variable = 0; MS_PC_LOG_WRITE("XERR_RAISE",__LINE__,__FILE__ ,__FUNCTION__ , ("status = %s", (#status))); variable=status;goto XDEBUG_EXIT_POINT
#undef MS_ASSERT
#define MS_ASSERT(cond) g_ms_xdebug_dummy_variable = 0; if(!(cond)) {MS_PC_LOG_WRITE("MS_ASSERT",__LINE__,__FILE__ ,__FUNCTION__ , ("%s",(#cond)));}
#undef MS_ASSERT_ZERO
#define MS_ASSERT_ZERO(message) g_ms_xdebug_dummy_variable = 0; MS_PC_LOG_WRITE("MS_ASSERT_ZERO",__LINE__,__FILE__ ,__FUNCTION__ , ("%s", (message)));
#undef MS_XERR_AB
#define MS_XERR_AB(condition) g_ms_xdebug_dummy_variable = 0; if (!(condition)) {MS_PC_LOG_WRITE("MS_XERR_AB",__LINE__,__FILE__ ,__FUNCTION__ , ("%s",(#condition))); goto XDEBUG_EXIT_POINT;}
#undef XERR_GO
#define XERR_GO(cond) g_ms_xdebug_dummy_variable = 0; if (!(cond)) {MS_PC_LOG_WRITE("XERR_GO",__LINE__,__FILE__ ,__FUNCTION__ , ("%s",(#cond)));goto XDEBUG_EXIT_POINT;}




#undef MS_PMON_PLAY_EOF
#define MS_PMON_PLAY_EOF(xconn) MS_PRINT(xconn)
#undef MS_PMON_PLAY_BOF
#define MS_PMON_PLAY_BOF(xconn) MS_PRINT(xconn)
#undef MS_PMON_BDL_CNP_ARRIVAL
#define MS_PMON_BDL_CNP_ARRIVAL(con, chunk_id, total_chunk, content_id, chunk_size, chunk_offset_hi, chunk_offset_low) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_DEFINE_FUNC_INFO_STATIC
#define XDEBUG_DEFINE_FUNC_INFO_STATIC(func) static char g_ms_xdebug_dummy_variable = 1; struct timeval tv; tv.tv_sec = 0;  do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_DEFINE_FUNC_INFO
#define XDEBUG_DEFINE_FUNC_INFO(func) static char g_ms_xdebug_dummy_variable = 1; struct timeval tv; tv.tv_sec = 0; do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#define PRINT_DEBUG_INFO(prefix) MS_PRINT((#prefix))

/* trace3 messages */
#undef XDEBUG_TRACE3_0
#define XDEBUG_TRACE3_0(text) do { g_ms_xdebug_dummy_variable = 0 ; } while (0)
#undef XDEBUG_TRACE3_1
#define XDEBUG_TRACE3_1(text, p1) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_2
#define XDEBUG_TRACE3_2(text, p1, p2) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_3
#define XDEBUG_TRACE3_3(text, p1, p2, p3) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_4
#define XDEBUG_TRACE3_4(text, p1, p2, p3, p4) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_5
#define XDEBUG_TRACE3_5(text, p1, p2, p3, p4, p5) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_6
#define XDEBUG_TRACE3_6(text, p1, p2, p3, p4, p5, p6) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_7
#define XDEBUG_TRACE3_7(text, p1, p2, p3, p4, p5, p6, p7) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_8
#define XDEBUG_TRACE3_8(text, p1, p2, p3, p4, p5, p6, p7, p8)  do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_9
#define XDEBUG_TRACE3_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)
#undef XDEBUG_TRACE3_10
#define XDEBUG_TRACE3_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) do { g_ms_xdebug_dummy_variable = 0 ;} while (0)


#else /* no PC_COMPILATION, only MS_DEBUG_TO_PRINTF*/

#define PRINT_DEBUG_INFO(prefix) MSUTILS_PrintDebugInfo(#prefix,__FILE__, _XDEBUG_MsgInfo.funcInfo->funcName, __LINE__)
#undef XDEBUG_ASSERT
#define XDEBUG_ASSERT(cond) if(!(cond))MSUTILS_Abort(__FILE__, _XDEBUG_MsgInfo.funcInfo->funcName, __LINE__, #cond)
#undef XDEBUG_ASSERT_ZERO
#define XDEBUG_ASSERT_ZERO(message) MSUTILS_Abort(__FILE__, _XDEBUG_MsgInfo.funcInfo->funcName, __LINE__, message)
/* goto functions */
/* xerr_raise, assignes the status to the given variable,
   prints a debug message and jumps to the function exit point */
#undef XERR_RAISE
#define XERR_RAISE(variable, status) if (!((variable = status),PRINT_DEBUG_INFO(MSERR_RAISED), MSUTILS_PrintfWithNewline("status = %s", MS_COMMON_StatusToString(status)),0))goto __XDEBUG_EXIT_LABEL
/* can't be bothered about the error print, simply goto */
#undef XERR_GO
#define XERR_GO(cond) if (!(cond))goto __XDEBUG_EXIT_LABEL

#endif


/* i don't know what this does, so I'll simply assert */
#undef XDEBUG_CHECK_ABORT
#define XDEBUG_CHECK_ABORT(cond) XDEBUG_ASSERT(cond)

/* can't assert, and goto */
#undef XERR_AB
#define XERR_AB(cond) ({XBOOL condition=(cond)?XTRUE:XFALSE; XDEBUG_ASSERT(condition);XERR_GO(condition); })

/* err1 messages */
#if (defined MS_DEBUG_TO_PRINTF_ERR1) && !(defined PC_COMPILATION)
#undef XDEBUG_ERR1_0
#define XDEBUG_ERR1_0 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_1
#define XDEBUG_ERR1_1 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_2
#define XDEBUG_ERR1_2 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_3
#define XDEBUG_ERR1_3 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_4
#define XDEBUG_ERR1_4 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_5
#define XDEBUG_ERR1_5 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_6
#define XDEBUG_ERR1_6 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_7
#define XDEBUG_ERR1_7 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_8
#define XDEBUG_ERR1_8 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_9
#define XDEBUG_ERR1_9 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR1_10
#define XDEBUG_ERR1_10 PRINT_DEBUG_INFO(ERR1);MSUTILS_PrintfWithNewline
#endif /* MS_DEBUG_TO_PRINTF_ERR1 */

/* err2 messages */
#if (defined MS_DEBUG_TO_PRINTF_ERR2) && !(defined PC_COMPILATION)
#undef XDEBUG_ERR2_0
#define XDEBUG_ERR2_0 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_1
#define XDEBUG_ERR2_1 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_2
#define XDEBUG_ERR2_2 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_3
#define XDEBUG_ERR2_3 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_4
#define XDEBUG_ERR2_4 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_5
#define XDEBUG_ERR2_5 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_6
#define XDEBUG_ERR2_6 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_7
#define XDEBUG_ERR2_7 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_8
#define XDEBUG_ERR2_8 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_9
#define XDEBUG_ERR2_9 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#undef XDEBUG_ERR2_10
#define XDEBUG_ERR2_10 PRINT_DEBUG_INFO(ERR2);MSUTILS_PrintfWithNewline
#endif /* MS_DEBUG_TO_PRINTF_ERR2 */

/* warn1 messages */
#if (defined MS_DEBUG_TO_PRINTF_WARN1) && !(defined PC_COMPILATION)
#undef XDEBUG_WARN1_0
#define XDEBUG_WARN1_0 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_1
#define XDEBUG_WARN1_1 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_2
#define XDEBUG_WARN1_2 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_3
#define XDEBUG_WARN1_3 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_4
#define XDEBUG_WARN1_4 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_5
#define XDEBUG_WARN1_5 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_6
#define XDEBUG_WARN1_6 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_7
#define XDEBUG_WARN1_7 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_8
#define XDEBUG_WARN1_8 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_9
#define XDEBUG_WARN1_9 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN1_10
#define XDEBUG_WARN1_10 PRINT_DEBUG_INFO(WARN1);MSUTILS_PrintfWithNewline
#endif /* MS_DEBUG_TO_PRINTF_WARN1 */

/* warn2 messages */
#if (defined MS_DEBUG_TO_PRINTF_WARN2) && !(defined PC_COMPILATION)
#undef XDEBUG_WARN2_0
#define XDEBUG_WARN2_0 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_1
#define XDEBUG_WARN2_1 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_2
#define XDEBUG_WARN2_2 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_3
#define XDEBUG_WARN2_3 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_4
#define XDEBUG_WARN2_4 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_5
#define XDEBUG_WARN2_5 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_6
#define XDEBUG_WARN2_6 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_7
#define XDEBUG_WARN2_7 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_8
#define XDEBUG_WARN2_8 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_9
#define XDEBUG_WARN2_9 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#undef XDEBUG_WARN2_10
#define XDEBUG_WARN2_10 PRINT_DEBUG_INFO(WARN2);MSUTILS_PrintfWithNewline
#endif /* MS_DEBUG_TO_PRINTF_WARN2 */

/* trace1 messages */
#if (defined MS_DEBUG_TO_PRINTF_TRACE1) && !(defined PC_COMPILATION)
#undef XDEBUG_TRACE1_0
#define XDEBUG_TRACE1_0 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_1
#define XDEBUG_TRACE1_1 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_2
#define XDEBUG_TRACE1_2 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_3
#define XDEBUG_TRACE1_3 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_4
#define XDEBUG_TRACE1_4 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_5
#define XDEBUG_TRACE1_5 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_6
#define XDEBUG_TRACE1_6 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_7
#define XDEBUG_TRACE1_7 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_8
#define XDEBUG_TRACE1_8 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_9
#define XDEBUG_TRACE1_9 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE1_10
#define XDEBUG_TRACE1_10 PRINT_DEBUG_INFO(TRACE1);MSUTILS_PrintfWithNewline
#endif /* MS_DEBUG_TO_PRINTF_TRACE1 */

/* trace2 messages */
#if (defined MS_DEBUG_TO_PRINTF_TRACE2) && !(defined PC_COMPILATION)
#undef XDEBUG_TRACE2_0
#define XDEBUG_TRACE2_0 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_1
#define XDEBUG_TRACE2_1 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_2
#define XDEBUG_TRACE2_2 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_3
#define XDEBUG_TRACE2_3 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_4
#define XDEBUG_TRACE2_4 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_5
#define XDEBUG_TRACE2_5 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_6
#define XDEBUG_TRACE2_6 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_7
#define XDEBUG_TRACE2_7 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_8
#define XDEBUG_TRACE2_8 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_9
#define XDEBUG_TRACE2_9 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE2_10
#define XDEBUG_TRACE2_10 PRINT_DEBUG_INFO(TRACE2);MSUTILS_PrintfWithNewline
#endif /* MS_DEBUG_TO_PRINTF_TRACE2 */

/* trace3 messages */
#if (defined MS_DEBUG_TO_PRINTF_TRACE3) && !(defined PC_COMPILATION)
#undef XDEBUG_TRACE3_0
#define XDEBUG_TRACE3_0 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_1
#define XDEBUG_TRACE3_1 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_2
#define XDEBUG_TRACE3_2 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_3
#define XDEBUG_TRACE3_3 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_4
#define XDEBUG_TRACE3_4 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_5
#define XDEBUG_TRACE3_5 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_6
#define XDEBUG_TRACE3_6 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_7
#define XDEBUG_TRACE3_7 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_8
#define XDEBUG_TRACE3_8 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_9
#define XDEBUG_TRACE3_9 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#undef XDEBUG_TRACE3_10
#define XDEBUG_TRACE3_10 PRINT_DEBUG_INFO(TRACE3);MSUTILS_PrintfWithNewline
#endif /* MS_DEBUG_TO_PRINTF_TRACE3 */

/*===========================================================================*/
#endif /*  MS_DEBUG_TO_PRINTF */


#ifdef MS_TRACE1_TO_WARN
#undef XDEBUG_TRACE1_0
#define XDEBUG_TRACE1_0 XDEBUG_WARN1_0
#undef XDEBUG_TRACE1_1
#define XDEBUG_TRACE1_1 XDEBUG_WARN1_1
#undef XDEBUG_TRACE1_2
#define XDEBUG_TRACE1_2 XDEBUG_WARN1_2
#undef XDEBUG_TRACE1_3
#define XDEBUG_TRACE1_3 XDEBUG_WARN1_3
#undef XDEBUG_TRACE1_4
#define XDEBUG_TRACE1_4 XDEBUG_WARN1_4
#undef XDEBUG_TRACE1_5
#define XDEBUG_TRACE1_5 XDEBUG_WARN1_5
#undef XDEBUG_TRACE1_6
#define XDEBUG_TRACE1_6 XDEBUG_WARN1_6
#undef XDEBUG_TRACE1_7
#define XDEBUG_TRACE1_7 XDEBUG_WARN1_7
#undef XDEBUG_TRACE1_8
#define XDEBUG_TRACE1_8 XDEBUG_WARN1_8
#undef XDEBUG_TRACE1_9
#define XDEBUG_TRACE1_9 XDEBUG_WARN1_9
#undef XDEBUG_TRACE1_10
#define XDEBUG_TRACE1_10 XDEBUG_WARN1_10
#endif /* MS_TRACE1_TO_WARN */


PUBFUNC MS_STATUS MS_XDEBUG_Init(void);

PUBFUNC XBOOL MS_XDEBUG_IsAbortEnabled(void);

PUBFUNC XBOOL MS_XDEBUG_IsAbortStatus(_in_ MS_STATUS ms_status);

PUBFUNC const char *StaticGetAssociationString(void);
PUBFUNC const char *GetAssociationString(void);

#endif /* MS_XDEBUG_H */
