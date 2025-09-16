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

/* project include files */

#define ASSOCIATION_SUPPORTED

#include "xdebug.h"
#include "ms_common.hpp"
#include "test_macros.h"
#include "ms.h" /* for MS_STATUS */

#include "fusion_to_ivp_wrapper_debug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* global MS group infor */



/* PMON prints */
#define MS_PMON_PLAY_EOF(xconn)
#define MS_PMON_PLAY_BOF(xconn)
#define MS_PMON_BDL_CNP_ARRIVAL(con, chunk_id, total_chunk, content_id, chunk_size, chunk_offset_hi, chunk_offset_low)


#ifndef XDEBUG_DEFINE_FUNC_INFO_STATIC
#define XDEBUG_DEFINE_FUNC_INFO_STATIC(x) XDEBUG_DEFINE_FUNC_INFO(x)
#endif


#define MS_MIL_DBG_0(text)	XDEBUG_WARN1_0(text)
#define MS_MIL_DBG_1(text, p1)		XDEBUG_WARN1_1(text, (p1))
#define MS_MIL_DBG_2(text, p1, p2)		XDEBUG_WARN1_2(text, (p1), (p2))
#define MS_MIL_DBG_3(text, p1, p2, p3)		XDEBUG_WARN1_3(text, (p1), (p2), (p3))
#define MS_MIL_DBG_4(text, p1, p2, p3, p4)		XDEBUG_WARN1_4(text, (p1), (p2), (p3), (p4))
#define MS_MIL_DBG_5(text, p1, p2, p3, p4, p5)		XDEBUG_WARN1_5(text, (p1), (p2), (p3), (p4), (p5))
#define MS_MIL_DBG_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_WARN1_6(text, (p1), (p2), (p3), (p4), (p5), (p6))
#define MS_MIL_DBG_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_WARN1_7(text, (p1), (p2), (p3), (p4), (p5), (p6), (p7))
#define MS_MIL_DBG_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_WARN1_8(text, (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8))
#define MS_MIL_DBG_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_WARN1_9(text, (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8), (p9))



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

/* Assert macro: decide whether to assert or just print an error for
   a specific ms_status */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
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

#define XMSMERR_RAISE(variable, status) XERR_RAISE(variable, status)


#else /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */
#define MS_CONDITIONAL_ABORT(ms_status, message)
#define MS_ASSERT_ZERO(message)
#define MS_ASSERT(condition)
#define MS_XERR_AB(condition) XERR_GO(condition)
#define XMSMERR_RAISE(variable, status)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

/* TODO - to update appropriately */
typedef enum _XDEBUG_MS_FILE_ID {
    E_XDEBUG_MS_432_API_FILE_ID = 1,
    E_XDEBUG_MS_FUSION_API_FILE_ID,
    E_XDEBUG_MS_FUSION_NETWORK_API_FILE_ID,
    E_XDEBUG_MS_PARAMBAG_FILE_ID,
    E_XDEBUG_MS_PORT_VFS_FILE_ID,
    E_XDEBUG_MS_PORT_MEM_FUSION2_FILE_ID,
    E_XDEBUG_MS_RANGE_FILE_ID,
    E_XDEBUG_MS_RANGEMGR_FILE_ID,
    E_XDEBUG_MS_FUSION_LIVE_TO_HTTP_API_FILE_ID,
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
    E_XDEBUG_MS_ABR_SRC_FILE_ID,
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
    E_XDEBUG_MS_DRM_DTCP_CLIENT_FILE_ID,
    E_XDEBUG_MS_DRM_SIM_SERVER_FILE_ID,
    E_XDEBUG_MS_DRM_SIM_CLIENT_FILE_ID,
	E_XDEBUG_MS_DRM_CLIENT_FILE_ID,
    E_XDEBUG_MS_FCP_FILE_ID,
    E_XDEBUG_MS_MDI_INDEXER_PROXY_FILE_ID,
    E_XDEBUG_MS_SESSION_FILE_ID,
    E_XDEBUG_MS_SESSION_MGR_FILE_ID,
    E_XDEBUG_MS_BLOB_INJECTOR_FILE_ID,
    E_XDEBUG_MS_PES_UTILS_FILE_ID,
    E_XDEBUG_MS_DLI_SERVER_FILE_ID,
    E_XDEBUG_MS_TRANSCODER_EOF_SYNC_FILE_ID,
    E_XDEBUG_MS_NET_REQUEST_MANAGER_FILE_ID,
    E_XDEBUG_MS_PMTINJECTOR_FILE_ID,
    E_XDEBUG_MS_DESCRAMBLER_FILE_ID,
    E_XDEBUG_DRM_LICENSE_BUFFER_MGR_FILE_ID,
    E_XDEBUG_HTTP_HEADER_BUFFER_MGR_FILE_ID,
    } XDEBUG_MS_FILE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/*===========================================================================*/





PUBFUNC MS_STATUS MS_XDEBUG_Init(void);

PUBFUNC XBOOL MS_XDEBUG_IsAbortEnabled(void);

PUBFUNC XBOOL MS_XDEBUG_IsAbortStatus(_in_ MS_STATUS ms_status);

PUBFUNC const char *StaticGetAssociationString(void);
PUBFUNC const char *GetAssociationString(void);

#endif /* MS_XDEBUG_H */
