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
#include "xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* global MS group infor */
#ifdef HERMES /* temporary xdebug group id in the HERMES project */
XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_XSET, "MS");
#else
XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_MS, "MS");
#endif


/* add definition of _GROUP_ID_ and _FILE_NAME_ for new xdebug */
#ifdef HERMES /* temporary xdebug group id in the HERMES project */
#define	_GROUP_ID_      XDEBUG_G_XSET
#else
#define	_GROUP_ID_      XDEBUG_G_MS
#endif
#define _FILE_NAME_  __FILE__


/*
  remove the trailing ':' from the definition so that we can add it in the
  source code of each file and then the label: will be indented like a label
  should be.
*/
#undef XDEBUG_EXIT_POINT
#define XDEBUG_EXIT_POINT	__XDEBUG_EXIT_LABEL


#ifdef HERMES /* temporary xdebug group id in the HERMES project */
#define MS_XDEBUG_GROUP_ID XDEBUG_G_XSET
#else
#define MS_XDEBUG_GROUP_ID XDEBUG_G_MS /* TODO: to be defined properly */
#endif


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
    E_XDEBUG_MS_srcdisk_FILE_ID,
    E_XDEBUG_MS_destdisk_FILE_ID,
    E_XDEBUG_MS_security_FILE_ID,
    E_XDEBUG_MS_demux_inp_FILE_ID,
    E_XDEBUG_MS_semman_FILE_ID,
    E_XDEBUG_MS_port2win_FILE_ID,
    E_XDEBUG_MS_REMUX_FILE_ID,
    E_XDEBUG_MS_netdest_FILE_ID,
    E_XDEBUG_MS_splicerpull_FILE_ID,
    E_XDEBUG_MS_splicerpushnto1_FILE_ID,
    E_XDEBUG_MS_splicerpush1ton_FILE_ID,
    E_XDEBUG_MS_POSITIONER_FILE_ID,
    E_XDEBUG_MS_tee_FILE_ID,
    E_XDEBUG_MS_event_mgr_FILE_ID,
    E_XDEBUG_MS_srcpullstub_FILE_ID,
    E_XDEBUG_MS_destpullstub_FILE_ID,
    E_XDEBUG_MS_test_remux_FILE_ID,
    E_XDEBUG_MS_remux_sim_FILE_ID,
    E_XDEBUG_MS_hfifo_FILE_ID,
    E_XDEBUG_MS_test_hfifo_FILE_ID,
    E_XDEBUG_MS_remuxl2j_FILE_ID,
    E_XDEBUG_BUFFER_MGR_FILE_ID,
    E_XDEBUG_MS_BUFFERPUMP_FILE_ID,
    E_XDEBUG_MS_DISPLAY_FILE_ID,
    E_XDEBUG_MS_CDI_SERVER_FILE_ID,
    E_XDEBUG_MS_MDI_SERVER_FILE_ID,
    E_XDEBUG_MS_FS_SERVER_FILE_ID,
    E_XDEBUG_MS_TEST_FS_SERVER_FILE_ID,
    E_XDEBUG_MS_SECURITY_FILE_ID,
    E_XDEBUG_MS_CONFIG_MGR_FILE_ID,
    E_XDEBUG_MS_UTILS_FILE_ID,
    E_XDEBUG_MS_JOB_FILE_ID,
    E_XDEBUG_MS_NETSRC_FILE_ID,
    E_XDEBUG_MS_PACER_FILE_ID,
    E_XDEBUG_MS_SML_SEND_SERVER_FILE_ID,
    E_XDEBUG_MS_WATCHDOG_FILE_ID,
    E_XDEBUG_MS_SML_RX_SRV_FILE_ID,
    E_XDEBUG_MS_DISKDEST_FILE_ID,
    E_XDEBUG_MS_TRANSITION_CONTROLLER_FILE_ID,
    E_XDBG_MS_CDI_SERVER_CHUNK_FILE_ID,
    E_XDBG_MS_CDI_SERVER_DEMUX_FILE_ID,
    E_XDEBUG_MS_PORT_FILE_ID,
    E_XDEBUG_MS_PORT_POSIX_COMMON_FILE_ID,
    E_XDEBUG_MS_UDP_RX_SRV_FILE_ID,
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
    E_XDEBUG_MS_SRCFT_FILE_ID
} XDEBUG_MS_FILE_ID;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#endif /* MS_XDEBUG_H */
