
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:  MediaStreamer API implementation.
  Notifications to the client go via a dedicated thread, so as not to
  risk blocking the event_mgr thread. NOTE: The notification for private data
  requires two succesive messages to be written, they are not aggregated with
  the aid of a semaphore since they are both called on the event_mgr thread,
  and it is assumed that there is only ONE EVENT MGR in the system.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef  XDEBUG_CONFIG_COMPILE_LEVEL  */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>  /* for isspace() */

#ifdef STBS_PROBLEMS
#include <errno.h>
#include <sys/stat.h>
#endif

/* project include files */
#include "item.hpp"
extern "C"
{
#include "meta_def.h"
#include "meta_rpl.h"
#include "ms_types.h"
#include "ms_system_defs.h"
#include "ms_port.h"
#include "xporting.h"
}
#include "ms_utils.hpp"
#include "item_mgr.hpp"
#include "filter_chain_factory.hpp"
#include "event_mgr.hpp"
extern "C"
{
#include "ms_xdebug.h"
#include "frontend_server.h"
}

#include "watchdog.hpp"
#include "initerm.hpp"
#include "ms_common.hpp"
extern "C"
{
#include "ms_error.h"
#include "ms_pdl.h"   /* for PDL_XCONN */
#include "config_mgr.h"
#include "ms_splicing.h"
#ifdef ENABLE_DYNAMIC
#include "ms_connection_parameters.h"
#endif
}
#include "ms_mor.hpp"
#ifdef ENABLE_DYNAMIC
#include "splicer.hpp"
#include "splicer_mgr.hpp"
#endif
#include "session_mgr.hpp"
#include "session.hpp"
#include "uc_server.h"

#ifdef ENABLE_STREAM_TO_NETWORK
#include <stdlib.h>
#include "http_net_layer.hpp" /*for sending immediate http error response */
#include "net_requests_mgr.hpp" /* for caching horizontal http requests before a media-connection is created for them */
#include "system_common.h"
#include "systemconfig.h"   /* Fusion system config file. */
#endif
#if defined(MS_ENABLE_DRM)
#include "cmd_manager.hpp"
#endif

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
#include "uc_server.h"
#endif

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
MSNFY_UserContentComponents	MS_MOR::NfyUcComponents	= NULL;
MSNFY_State	MS_MOR::NfyState;
MSNFY_State	MS_MOR::OrigNfyState		= NULL;
MSNFY_ConfigComponent	MS_MOR::NfyConfigComponent;
MSNFY_ConfigComponent	MS_MOR::OrigNfyConfigComponent	= NULL;
MSNFY_ControlComponent	MS_MOR::NfyControlComponent;
MSNFY_ControlComponent	MS_MOR::OrigNfyControlComponent = NULL;
MSNFY_Speed	MS_MOR::NfySpeed;
MSNFY_Speed	MS_MOR::OrigNfySpeed		= NULL;
MSNFY_Position	MS_MOR::NfyPosition;
MSNFY_SignedPosition	MS_MOR::NfySignedPosition;
MSNFY_Position	MS_MOR::OrigNfyPosition	= NULL;
MSNFY_BitRate	MS_MOR::NfyBitRate;
MSNFY_FramesAdvanced	MS_MOR::NfyFramesAdvanced;
MSNFY_XConInfo	MS_MOR::NfyXConInfo;
MSNFY_PrivateData	MS_MOR::NfyPrivateData;
MSNFY_PrivateDataEx	MS_MOR::NfyPrivateDataEx;
MSNFY_EOF	MS_MOR::NfyEof;
MSNFY_ItemEvent	MS_MOR::NfyItemEvent;
MSNFY_FileTransferInfo	MS_MOR::NfyFileTransferInfo;
MSNFY_Duration		MS_MOR::NfyDuration;
MSNFY_PmtProcessingComplete	MS_MOR::NfyPmtProcessingComplete;
MSNFY_Multicast                  MS_MOR::NfyMulticastUpdated;
MSNFY_SpliceEventsMessages      MS_MOR::NfySpliceEvents;
MS_EncryptDataBlob		MS_MOR::EncryptDataBlobCB	= NULL;
MSNFY_PmtToAddIsReady		MS_MOR::PmtToAddIsReadyCB	= NULL;
MSNFY_RefreshStream         MS_MOR::NfyRefreshStream = NULL;
MSNFY_DashSegTimeline      MS_MOR::NfySegmentTimeline = NULL;
MSNFY_UserContentComponents MS_MOR::NfyNewPeriodStreamComponent = NULL;
MSNFY_DiagnosticInfo        MS_MOR::NfyMSDiagnosticInfo = NULL;

#ifdef MULTI_CLIENT_PATCH
MSNFY_State             MS_MOR::PDL_NfyState;
MSNFY_ConfigComponent   MS_MOR::PDL_NfyConfigComponent;
MSNFY_ControlComponent  MS_MOR::PDL_NfyControlComponent;
MSNFY_Speed             MS_MOR::PDL_NfySpeed;
MSNFY_Position          MS_MOR::PDL_NfyPosition;
MSNFY_BitRate           MS_MOR::PDL_NfyBitRate;
MSNFY_FramesAdvanced    MS_MOR::PDL_NfyFramesAdvanced;
MSNFY_XConInfo          MS_MOR::PDL_NfyXConInfo;
MSNFY_PrivateData       MS_MOR::PDL_NfyPrivateData;
MSNFY_EOF               MS_MOR::PDL_NfyEof;
MSNFY_ItemEvent         MS_MOR::PDL_NfyItemEvent;
MSNFY_FileTransferInfo  MS_MOR::PDL_NfyFileTransferInfo;
#endif /* MULTI_CLIENT_PATCH */
void* MS_MOR::PrivateDataSem = NULL;
void* MS_MOR::MonitorsDatabaseSem = NULL;
XUCHAR MS_MOR::PmtData[MAX_PMT_SIZE];
XBOOL  MS_MOR::IsLocked = XFALSE;
MS_STATUS MS_MOR::MSGlobalStat = MS_STATUS_OK;
MS_STATUS MS_MOR::MSAppInfoStat = MS_STATUS_OK;
MS_MONITOR_CLIENT MS_MOR::MonitorClients[MAX_MONITOR_CLIENTS];

#ifdef ENABLE_STREAM_TO_NETWORK
char MS_MOR::AppInfo[MS_MAX_APP_INFO_LEN];
void* MS_MOR::AppInfoSem = NULL;
char MS_MOR::TranscodingUri[MAX_HTTP_PATH_PREFIX] ={'\0'};
uint16_t  MS_MOR::TranscodingPort;
char MS_MOR::TransferUri[MAX_HTTP_PATH_PREFIX] ={'\0'};
uint16_t  MS_MOR::TransferPort;
char MS_MOR::StreamingPath[MAX_HTTP_PATH_PREFIX] = {'\0'};
uint16_t MS_MOR::StreamingPort;
char MS_MOR::StreamToHorizontalClientPath[MAX_HTTP_PATH_PREFIX] = {'\0'};
#endif


#ifdef HIJACK_ABR
XBOOL MS_MOR::IsInAbrLive = XFALSE;
#endif

#define MS_FIRST_PREPARE_LEVEL (1)
#define MS_SECOND_PREPARE_LEVEL (2)
#define MS_THIRD_PREPARE_LEVEL (3)

#ifdef MS_TEST_HOOKS_ENABLED
#define HIJACK_CONNECTION_FOR_TESTING
#endif

#ifdef HIJACK_CONNECTION_FOR_TESTING

#define MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE 7777

int    MS_MOR::ms_test_should_hijack_playback = 0;
int    MS_MOR::ms_test_enable_av = 0;
int    MS_MOR::ms_test_con_type_to_hijack = 0;
XLONG  MS_MOR::VideoPidForTestApp = 0;
XLONG  MS_MOR::AudioPidForTestApp = 0;
int    MS_MOR::ms_test_should_hijack_recording = 0;
int    MS_MOR::ms_test_should_override_pids = 0;
int    MS_MOR::ms_test_video_pid_override = 0;
int    MS_MOR::ms_test_audio_pid_override = 0;
int    MS_MOR::ms_test_should_hijack_this_set_speed = 0;
#endif

#ifdef ENABLE_STREAM_TO_NETWORK

#define MS_SYSTEMCOMMON_CONFIG_FILE                      "systemcommon.cfg"
#define MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_SECTION  "NETWORK_STREAMING"
#define MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_STR      "TRANSCODE_URI_PATH"
#define MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_PORT_NUM "TRANSCODE_PORT_NUMBER"
#define MS_SYSTEMCOMMON_CONFIG_FILE_TRANSFER_STR      "SIDELOAD_URI_PATH"
#define MS_SYSTEMCOMMON_CONFIG_FILE_TRANSFER_PORT_NUM "SIDELOAD_PORT_NUM"

#define MS_SYSTEMCOMMON_CONFIG_FILE_STREAMING_SECTION    "NETWORK_STREAMING"
#define MS_SYSTEMCOMMON_CONFIG_FILE_STRAMING_STR         "STREAMING_PATH"
#define MS_SYSTEMCOMMON_CONFIG_FILE_HTTP_PORT_NUM         "HTTP_PORT_NUMBER"
#define MS_SYSTEMCOMMON_CONFIG_FILE_STREAM_HORIZONTAL_CLIENT_STR		"STREAM_HORIZONTAL_CLIENT_PATH"

MS_NETWORK_CLIENT_LISTENER g_ms_mor_network_listener = (MS_NETWORK_CLIENT_LISTENER)XNULL;
#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
MSCB_GetPatPmt g_ms_mor_transcoded_pat_pmt_callback = (MSCB_GetPatPmt)XNULL;
#endif

#ifdef ENABLE_TRANSCODING
#define MS_MAX_TRANSCODE_LISTENER	(2)
static TRANSCODE_TIMING_HANDLER_INFO transcode_output_timing_info[MS_MAX_TRANSCODE_LISTENER];
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_432_API_FILE_ID, "MS 432");


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS MS_MOR::Init()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_Init");

    MS_STATUS ms_status = MS_STATUS_OK;

    MS_PRINT(("-MS_API- Init called, version: %s, profile = %s\n",
	      MS_COMMON::GetVersionString(), MS_COMMON::GetProfileString()));

    XDEBUG_WARN1_2("-MS_API- Init called, version: %s, profile = %s",
		   MS_COMMON::GetVersionString(), MS_COMMON::GetProfileString());

    /* initialize local data variables */
    memset (MonitorClients, 0, sizeof(MonitorClients));

    /* common initializations (regardless of API version) */
    ms_status = MS_COMMON::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Create semaphore for synchronizing handling of private data */
    MS_PORT_CreateSemaphore(&PrivateDataSem, 1); /* created unlocked */

    /* Create semaphore for synchronizing access to monitors array */
    MS_PORT_CreateSemaphore(&MonitorsDatabaseSem, 1); /* created unlocked */

    /* now that all threads have started, we can start the
       watchdog */
    WATCHDOG::Run();

    /*initialise HTTP server related stuff here - duplicate code with ms_fusion.cpp and needs to refactored out  */
    /* This needs to be merged with the "HN of EVO" stream when it's ready. */
#ifdef ENABLE_STREAM_TO_NETWORK

    /* Create semaphore for synchronizing handling of AppInfo */
    MS_PORT_CreateSemaphore(&AppInfoSem, 1); /* created unlocked */

    ms_status = InitialiseHTTPServer();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

    /* CMD buffer is should not be used in OTT-DRM but should be used if the project is smooth streaming or transcoding or home networking  */
#ifdef MS_ENABLE_DRM
#if defined (ENABLE_STREAM_TO_NETWORK) || defined (DRM_MS_PLAYREADY) ||  defined (ENABLE_STREAM_FROM_NETWORK) || defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)
    /* including calls to CDI server so want to be only after the watchdog is active */
    CMDManager::Init();
#endif
#endif

#ifdef ENABLE_DYNAMIC
    /* initialize the mediastreamer mediaconnection parameters container */
    MS_MCP_Init();
#endif
    /* terminate configuration manager */
    XDEBUG_TRACE1_0("Close config manager. "
		    "CFG shouldn't be used after that point!");
    CONFIG_MGR_Term();

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_API- Init Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_MOR::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_Term");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* before stopping threads, stop the watchdog */
    WATCHDOG::Stop();

    /* Terminate MS */
    MS_COMMON::Term();

    /* unregister callback functions */
    NfyUcComponents	     = NULL;
    NfyState		     = NULL;
    NfyConfigComponent	     = NULL;
    NfyControlComponent      = NULL;
    NfySpeed		     = NULL;
    NfyPosition	     = NULL;
    NfySignedPosition  = NULL;
    NfyFramesAdvanced	     = NULL;
    NfyXConInfo	     = NULL;
    NfyPrivateData	     = NULL;
    NfyPrivateDataEx	     = NULL;
    NfyEof		     = NULL;
    NfyItemEvent	     = NULL;
    NfyFileTransferInfo      = NULL;
    NfyDuration = NULL;
    NfyPmtProcessingComplete = NULL;
    NfyMulticastUpdated = NULL;
    EncryptDataBlobCB	     = NULL;
    PmtToAddIsReadyCB        = NULL;
    NfyRefreshStream         = NULL;
    NfySegmentTimeline = NULL;
    NfyNewPeriodStreamComponent = NULL;
    NfyMSDiagnosticInfo = NULL;

#ifdef MULTI_CLIENT_PATCH
    PDL_NfyState	     = NULL;
    PDL_NfyConfigComponent   = NULL;
    PDL_NfyControlComponent  = NULL;
    PDL_NfySpeed	     = NULL;
    PDL_NfyPosition	     = NULL;
    PDL_NfyFramesAdvanced    = NULL;
    PDL_NfyXConInfo	     = NULL;
    PDL_NfyPrivateData	     = NULL;
    PDL_NfyEof		     = NULL;
    PDL_NfyItemEvent	     = NULL;
    PDL_NfyFileTransferInfo  = NULL;
#endif				/* MULTI_CLIENT_PATCH */

    XDEBUG_TRACE3_0("Destroy semaphore PrivateDataSem");
    MS_PORT_DestroySemaphore(PrivateDataSem);
    PrivateDataSem = NULL;

#ifdef ENABLE_STREAM_TO_NETWORK
    XDEBUG_TRACE3_0("Destroy semaphore AppInfoSem");
    MS_PORT_DestroySemaphore(AppInfoSem);
    AppInfoSem = NULL;
#endif
    XDEBUG_TRACE3_0("Destroy semaphore MonitorsDatabaseSem");
    MS_PORT_DestroySemaphore(MonitorsDatabaseSem);
    MonitorsDatabaseSem = NULL;

#ifdef ENABLE_DYNAMIC
    /* Term mediastreamer mediaconnection parameters container */
    MS_MCP_Term();
#endif
    XDEBUG_TRACE1_1("-MS_API- Term Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_MOR::StoreRecordingPrivateData (XCONNECTION	   xcon,
					     XULONG             size,
					     const void         *data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_StoreRecordingPrivateData ");

    MS_REQUEST req;
    MS_STATUS  ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_3("-MS_API- IN xcon = %d, size = %lu, data = %p", xcon, size, data);

    if (size > MAX_PMT_SIZE)
    {
	MS_ASSERT_ZERO("private_data size is too big");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (data == NULL)
    {
	MS_ASSERT_ZERO("private_data points to NULL");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure only one caller enters this function at a time */
    MS_PORT_AcquireSemaphore(PrivateDataSem);

    /* raise flag */
    IsLocked = XTRUE;

    /* initialize global status */
    MSGlobalStat = MS_STATUS_OK;

    /* keep the pmt data in static storage (protected by the semaphore) */
    memcpy(PmtData, data, size);

    req.tag = E_MS_REQ_SAVE_PRIVATE_DATA;
    req.params.save_pdata.xcon = xcon;
    req.params.save_pdata.size = size;
    req.params.save_pdata.p_data = PmtData; /* point to static storage */

    /*     memcpy(req.params.save_pdata.p_data, data, size); */
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    XDEBUG_TRACE3_0("user blocking on semaphore");
    /* block caller until private data has been saved, this semaphore will
       be released in the function SendFinishedSavingPrivateData() */
    MS_PORT_AcquireSemaphore(PrivateDataSem);
    XDEBUG_TRACE3_0("user unblocked");

    /* record global status */
    ms_status = MSGlobalStat;

    /* Allow another save private data request */
    MS_PORT_ReleaseSemaphore(PrivateDataSem);


XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_2("-MS_API- OUT xcon = %d, return status = %s",
		    xcon, MS_COMMON::StatusToString(ms_status));

    return ms_status;
}

/* item functions */

/*===========================================================================*/
void MS_MOR::OpenItem(XCONNECTION	 xcon,
		      MS_XCON_TYPE	 xcon_type,
		      const char	*item_ext_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_OpenItem");

    MS_REQUEST         req;
    char              *src_buf;
    ITEM_PARAMS       *p_params;
    MS_STATUS          ms_status = MS_STATUS_OK;
#ifdef ENABLE_UDP_CLIENT
    MS_MULTICAST_REQUEST* p_multicast_req;
#endif
#ifdef ENABLE_STREAM_TO_NETWORK
    NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_client_req;
#ifdef ENABLE_REMUX_SHARING
	char		remux_dev[NDS_MAX_DEV_LENGTH];
#endif
#endif

    if (xcon_type == MS_XCON_TYPE_IP_CLIENT_VOD)
    {
	/* MS_XCON_TYPE_IP_CLIENT_VOD is obsolete - change to the update xcon type */
	xcon_type = MS_XCON_TYPE_UDP_CLIENT;
    }

#ifdef HIJACK_CONNECTION_FOR_TESTING
    HijackConnectionIfNeeded(&xcon_type, (char**)&item_ext_info);
#endif


/* #define HIJACK_REC_CHAIN_TO_PB_TO_NETWORK */
/* #define HIJACK_PB_CHAIN_TO_PB_FROM_NETWORK */
/* #define HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK */
#ifdef HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK
    char URL_STRING[100] = "http://10.63.34.81:80/pdl_server/NAS_S1/STREAM.STR";
#endif /* HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK */
/* #define HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK */

#ifdef HIJACK_UDP_CHAIN_TO_STREAM_FROM_NETWORK
    /* for udp connection: local ip and port */
/*
    char LOCAL_IP[100] = "10.45.5.91";
    uint32_t local_port = 4040;
    XULONG UDP_STREAM_BITRATE = 4800000;
*/
#endif /* HIJACK_UDP_CHAIN_TO_STREAM_FROM_NETWORK */


#ifdef HIJACK_ABR

    char	open_item_ext_info[1024];
    XCHAR       url[] =  MS_ABR_URL; /*"http://10.201.251.124/3/"; india*/   /*"http://10.43.35.64/test";*/

    if ((xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) || (xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER))
    {
	xcon_type = MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE;
	sprintf(open_item_ext_info,
		"download_src_url=\"%s\"",
		url);

	XDEBUG_TRACE1_1("ABR hijack - open_item_ext_info = %s\n",url);

	/* assert that should make sure the extended info is of reasonable size */
	XDEBUG_ASSERT(strlen(open_item_ext_info) < MAX_EXTENDED_INFO_LENGTH);

        XDEBUG_TRACE1_4("-MS_API- xcon = %d, xcon_type = %d (%s), open_item_ext_info = `%s'\n",
					xcon, xcon_type, MS_COMMON::XconTypeToString(xcon_type), item_ext_info);
	IsInAbrLive = XTRUE;
    }

#else
    /* assert that should make sure the extended info is of reasonable size */
    XDEBUG_ASSERT(strlen(item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
    MS_MIL_DBG_4("-MS_API- xcon = %d, xcon_type = %d (%s) , item_ext_info = `%s'",
		    xcon, xcon_type, MS_COMMON::XconTypeToString(xcon_type), item_ext_info);
	XDEBUG_TRACE1_1("To search for milestones in the log search for the regex \"-MS_API-.*xcon = %d\"", xcon);
#endif
    memset((void*)&req, 0, sizeof(req));

#ifdef HIJACK_UDP_CHAIN_TO_STREAM_FROM_NETWORK
    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
      {
	xcon_type = MS_XCON_TYPE_IP_CLIENT_VOD;
	XDEBUG_TRACE1_4("-MS_API- xcon = %d, xcon_type = %d (%s), item_ext_info = `%s'\n",
					xcon, xcon_type, MS_COMMON::XconTypeToString(xcon_type), item_ext_info);
      }
#endif /* HIJACK_UDP_CHAIN_TO_STREAM_FROM_NETWORK */


#ifdef HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK
    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
/*	xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK; */
	xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
	XDEBUG_TRACE1_4("-MS_API- xcon = %d, xcon_type = %d (%s), item_ext_info = `%s'\n",
					xcon, xcon_type, MS_COMMON::XconTypeToString(xcon_type), item_ext_info);
    }
#endif /* HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK */

#ifdef HIJACK_REC_CHAIN_TO_PB_TO_NETWORK
    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_LOCAL_RECORD)
    {
	xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	XDEBUG_TRACE1_4("-MS_API- ITAY xcon = %d, xcon_type = %d (%s), item_ext_info = `%s'\n",
					xcon, xcon_type, MS_COMMON::XconTypeToString(xcon_type), item_ext_info);
    }
#endif /* HIJACK_REC_CHAIN_TO_PB_TO_NETWORK */

#ifdef HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK
     /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_LOCAL_RECORD)
    {
	xcon_type = MS_XCON_TYPE_LIVE_TO_NET;
    }
#endif /* HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK */

    /* checks if the given xcon type is supported by this mediastreamer */
    ms_status = CheckSupportOfXconType(xcon_type);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    req.tag = E_MS_REQ_OPEN_ITEM;
    req.params.open_item.xcon = xcon;
    req.params.open_item.xcon_type = xcon_type;

    p_params = &req.params.open_item.item_param;

    /* allocate memory for item param data structure */
    ms_status = MS_COMMON::AllocItemParamBuf(
    xcon,
    &p_params->dest.file_dest.p_file_name,
    &src_buf,
    &p_params->ft_info.data.http_url.url,
    XFALSE, /* no support for DLNA stuff */
    (char**)XNULL);

    XERR_GO(ms_status == MS_STATUS_OK);

#ifdef ENABLE_UDP_CLIENT
    /* MS_COMMON_AllocItemBuf also allocated multicast-request buffer. initializing it to invalid request */
    ms_status = MS_COMMON::GetMulticastReqAllocatedBuf(xcon, &p_multicast_req);
    p_multicast_req->action = MS_MULTICAST_ACTION_INVALID;
#endif

    /*
      TODO: Remove this hack when design allows this

      Currently we are given video encoding too late
      in MS_ItemConfigComponent but we already need this
      info in MS_PrepareItem to choose how to buffer data.

      This is not such a big problem, since set position or
      set speed after config component will fix the problem.

      Current workaround is to assume MPEG2.

      If starting in TM and setting speed before config
      conponent - this may lead to a wrong TM strategy.
    */
    p_params->params_bit_mask |=
	(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING;
    p_params->video_enc_type =
	E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
#if defined (ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK) || defined (ENABLE_FT)
/*this parametser is a struct that has a value and set/not set value so we set it to (not set) for now */
    p_params->params_bit_mask |=
	(uint32_t)E_ITEM_PARAM_TYPE_SERVER_TIMEOUT;
    p_params->server_timeout.timeout_set = XFALSE;
#endif
#ifdef HIJACK_ABR
    if(xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
    {
      ParseParams(open_item_ext_info, p_params, src_buf);
    }
    else
    {
      ParseParams(item_ext_info, p_params, src_buf);
    }
#else
    ParseParams(item_ext_info, p_params, src_buf);
#endif /* HIJACK_ABR */

#ifdef ENABLE_STREAM_TO_NETWORK
    /*  if xcon type is transcoding to network or playback to net then there needs to be a valid net request before opening the xcon */
    if ((xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) ||
		(xcon_type == MS_XCON_TYPE_TRANSFER_TO_NET) ||(xcon_type == MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT)
		||(xcon_type == MS_XCON_TYPE_PLAYBACK_TO_CD))
	{
		ParseHttpClientParams(item_ext_info, p_params, &p_client_req);
		/* If we don't have an associated client request, then raise error */
		if (NULL == p_client_req)
		{
			XDEBUG_ERR1_1("Failing the open item for xcon=%d due to a missing net request.... This should not happen. If a net request is not removed from the queue, the next GET request may not get a reply", xcon);
			XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		}
		else
		{
			p_client_req->xcon = xcon;
		}
        p_params->net_descriptors.net_growing_status = XFALSE;
	}
#endif /* ENABLE_TRANSCODING */


#if defined (ENABLE_STREAM_TO_NETWORK) || defined (ENABLE_STREAM_FROM_NETWORK)
	/*  if xcon type is live to net or play to net (GW) or stream from net (IPC) */
	if ((xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK) ||
		(xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
		(xcon_type == MS_XCON_TYPE_LIVE_TO_NET))
	{
		ParseMGWParams(item_ext_info, p_params, src_buf);
	}
#endif


    if ((xcon_type == MS_XCON_TYPE_UDP_CLIENT) ||
	(xcon_type == MS_XCON_TYPE_UDP_TO_DEMUX))
    {
	/* the cm connection should arrive to us via a new network_src_locator */
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

	p_params->net_descriptors.cm_connection = 0xc0ffee;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION;

	p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_UDP;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
    }

#ifdef ENABLE_DYNAMIC
    if (xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
        if(p_params->source.file_source.reuse_xconn != 0u)
        {
            XDEBUG_TRACE1_1("Linear Dai: Live xconnection handle = %d",p_params->source.file_source.reuse_xconn);
            p_params->is_substitution = XTRUE;
        }
    }
#endif/*ENABLE_DYNAMIC*/

#ifdef HIJACK_PLAYBACK_CHAIN_TO_SUBSTITUTION
    /*
      @hack This code is a hack to replace local playback connection
      type with substitution.
      This was done as there is not other way to open a substitution
      connection - There is no XH_SubstitutionOpen.
    */
    if (xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
	p_params->is_substitution = XTRUE;
	XDEBUG_TRACE1_1("-MS_API- Hack for dynamic testing - "
			"changing local playback to substitution, xcon=%d.",
			xcon);
    }
#endif /* HIJACK_PLAYBACK_CHAIN_TO_SUBSTITUTION */

#ifdef HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK
    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
    {
	/* the cm connection should arrive to us via a new network_src_locator */
	p_params->cm_connection.cm_connection = 0xc0ffee;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_CM_CONNECTION;

	p_params->connection_type = E_ITEM_CONNECTION_TYPE_HTTP;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_CONNECTION_TYPE;

	XDEBUG_TRACE1_0("adding item param of url source (and offset)");
	p_params->source.path_source.p_path = src_buf;
	strncpy(p_params->source.path_source.p_path, URL_STRING, sizeof(URL_STRING));
	p_params->source.path_source.p_path[sizeof(URL_STRING)] = '\0';  /* null terminate */
	p_params->source.path_source.offset64 = URL_OFFSET;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;
    }
#endif /* HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK */

    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
    {
/*	/\* the cm connection should arrive to us via a new network_src_locator *\/ */
/*	p_params->cm_connection.cm_connection = 0xc0ffee; */
/*	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_CM_CONNECTION; */

#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK) || defined(ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK)
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_FLM;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
#endif
	/*in this xcon type we always use this item param - sometimes it is 0 */
	p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_POSITION;
    }

#if(defined(HIJACK_REC_CHAIN_TO_PB_TO_NETWORK) || defined(HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK))

    /* @hack to insert fake parameters */
    if ((xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) || (xcon_type == MS_XCON_TYPE_LIVE_TO_NET))
    {
		p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
		p_params->net_descriptors.cm_connection = 0xc0ffee;
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION;

	p_params->source.file_source.p_file_name = p_params->dest.file_dest.p_file_name;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;
	p_params->params_bit_mask &= ~(uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST;

	p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
	p_params->pos.from_where = MS_REF_POINT_START;
	XI64SetLong(&p_params->pos.time_pos, 0, 0);
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;

		p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
   }
#endif
#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
 if ((xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) || (xcon_type == MS_XCON_TYPE_LIVE_TO_NET)
 	||(xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK) || (xcon_type == MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT) || (xcon_type == MS_XCON_TYPE_PLAYBACK_TO_CD))
    {
			p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
			p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
			p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
    }
 #ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
 if(xcon_type == MS_XCON_TYPE_PLAYBACK_TO_CD)
 {
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;
	p_params->params_bit_mask &= ~(uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST;
	p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
	p_params->pos.from_where = MS_REF_POINT_START;
	XI64SetLong(&p_params->pos.time_pos, 0, 0);
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
 }
#endif
#endif

#if defined(ENABLE_STREAM_TO_NETWORK) && defined(ENABLE_REMUX_SHARING)
/*in case we are in live to net or record conection type we need to get the remux name from mdm synchronously
	  this remux name is currently saved in the src param in ITEM*/
	if ((MS_XCON_TYPE_LIVE_TO_NET == xcon_type)
#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)
	  || (MS_XCON_TYPE_LOCAL_RECORD == xcon_type)
#endif
	   )
	{
		XDEBUG_TRACE1_0("This a live to net /record xcon - calling Dev resolver to resolve remux for sharing");
		memset(remux_dev, 0, NDS_MAX_DEV_LENGTH);
		ms_status =  DEVRESOLVER_ResolveDeviceImmediate(
			xcon,
			E_MS_DEV_TYPE_REMUX,
			remux_dev);
		if(ms_status != MS_STATUS_OK)
		{
			XERR_RAISE(ms_status,MS_STATUS_ERROR);
		}
		p_params->source.file_source.p_file_name = src_buf;
		strncpy(p_params->source.file_source.p_file_name, remux_dev,NDS_MAX_DEV_LENGTH);
		p_params->source.file_source.p_file_name[NDS_MAX_DEV_LENGTH -1] = 0;
		XDEBUG_TRACE1_1("MDM returned remux name = %s",p_params->source.file_source.p_file_name);
	}
#endif
	/* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("open item failed");
#ifdef MULTI_CLIENT_PATCH
	if (PDL_NfyState && xcon == PDL_XCONN)
	{
	    PDL_NfyState(xcon, ms_status, MS_ITEM_ERROR);
	} else
#endif /* MULTI_CLIENT_PATCH */
	if (NfyState)
	{
	     NfyState(xcon, ms_status, MS_ITEM_ERROR);
	}
    }
}

/*===========================================================================*/
void MS_MOR::PrepareItem(XCONNECTION     xcon, const char *item_ext_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PrepareItem");
    char              *src_buf;
    MS_REQUEST         req;
    ITEM_PARAMS       *p_params;
    MS_STATUS          ms_status = MS_STATUS_OK;
    int prepare_level = 0;

#ifdef HIJACK_ABR
    char prepare_item_ext_info[] = "level=\"1\" packet_size=\"188\" from_where=\"begin\" speed=\"1000\" start_pos=\"0\"";
    if(IsInAbrLive == XTRUE)
    {
	/* assert that should make sure the extended info is of reasonable size */
	XDEBUG_ASSERT(strlen(prepare_item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
	XDEBUG_TRACE1_0("in ms_PrepareItem hijack\n");
    }
    else
    {
	/* assert that should make sure the extended info is of reasonable size */
	XDEBUG_ASSERT(strlen(item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
    }

    ParsePrepareLevel(prepare_item_ext_info,
		      &prepare_level);

#else
    /* assert that should make sure the extended info is of reasonable size */
    XDEBUG_ASSERT(strlen(item_ext_info) < MAX_EXTENDED_INFO_LENGTH);

    ParsePrepareLevel(item_ext_info,
		      &prepare_level);

#endif

    /* for now only levels 1,2  and 3 are supported */
    if((prepare_level < MS_FIRST_PREPARE_LEVEL) || (prepare_level > MS_THIRD_PREPARE_LEVEL))
    {
	ms_status = MS_STATUS_ERROR;
	XERR_GO(ms_status == MS_STATUS_OK);
    }

    MS_MIL_DBG_3("-MS_API- xcon = %d, level=%d, item_ext_info = '%s'", xcon, prepare_level, item_ext_info);
    memset((void*)&req, 0, sizeof(req));

    req.tag = E_MS_REQ_PREPARE_ITEM;
    req.params.prepare_item.xcon = xcon;
    req.params.prepare_item.level = prepare_level;
    p_params = &req.params.prepare_item.item_param;

#ifdef HIJACK_ABR
	if(IsInAbrLive == XTRUE)
	{
	  ParseParams(prepare_item_ext_info, p_params, src_buf);
	}
	else
	{
	  ParseParams(item_ext_info, p_params, src_buf);
	}
#else
	ParseParams(item_ext_info, p_params, src_buf);
#endif

#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
	ParseDrmParams(item_ext_info, p_params);
#endif

	/* ParseMGWParams() is not called from here as the parameters for MGW connections are not passed in prepare item.
	  IF you wish to call it here, then add a check for xconnection type and call it only for related xconnections */

    /* alocating param bufer and parse params should be exeute only for prepare level 1*/
    if(prepare_level == MS_FIRST_PREPARE_LEVEL)
    {
    /* allocate memory for item param data structure */
	ms_status = MS_COMMON::AllocItemParamBuf(
	    xcon,
	    &p_params->dest.file_dest.p_file_name,
	    &src_buf,
	    &p_params->ft_info.data.http_url.url,
	    XFALSE, /* no support for DLNA stuff */
	    (char**)XNULL);

	XERR_GO(ms_status == MS_STATUS_OK);


	/* validate that the initial position that was given is only 0 from begin */
	if ((p_params->params_bit_mask & E_ITEM_PARAM_TYPE_POSITION) &&
	    ((p_params->pos.from_where != MS_REF_POINT_START) ||
	     (!XI64Equal0(&p_params->pos.time_pos))))
	{
	    XDEBUG_ERR1_3("Position [%d, %lu] from %d is not supported! "
			  "support only position 0 from begin!",
			  MSUTILS::XI64Hi(&p_params->pos.time_pos),
			  MSUTILS::XI64Low(&p_params->pos.time_pos),
			  p_params->pos.from_where);
	    MS_ASSERT("given position in prepare not supported! support only 0 and begin!");
	}
    }
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("prepare item failed");
#ifdef MULTI_CLIENT_PATCH
	if (PDL_NfyState && xcon == PDL_XCONN)
	{
	    PDL_NfyState(xcon, ms_status, MS_ITEM_ERROR);
	} else
#endif /* MULTI_CLIENT_PATCH */
	if (NfyState)
	{
	    NfyState(xcon, ms_status, MS_ITEM_ERROR);
	}
    }
}

/*===========================================================================*/
MS_STATUS MS_MOR::ItemConfigComponent (
    XCONNECTION	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE	              component,
    MS_COMPONENT_ENCODING_TYPE        enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_ItemConfigComponent");
    MS_REQUEST         req;

    MS_MIL_DBG_4("-MS_API- xcon = %d, operation=%d, component=%d, enc_type=%d",
		    xcon,
		    operation,
		    component,
		    enc_type);

    req.tag = E_MS_REQ_ITEM_CONFIG_COMPONENT;
    req.params.item_config_component.xcon = xcon;
    req.params.item_config_component.operation = operation;
    req.params.item_config_component.component = component;
    req.params.item_config_component.enc_type = enc_type;

    /* this API is deprecated. It is only in use in order to
       keep support older Clients / Drivers versions.
       In this case, the pid is not available from the client,
       so we set an invalid pid (older drivers doesnt require it) */
    req.params.item_config_component.pid = MS_INVALID_PID;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::ItemConfigComponentEx (
    XCONNECTION	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE	              component,
    MS_COMPONENT_PARAMS_BAG          *p_component_params_bag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_ItemConfigComponentEx");
    MS_REQUEST         req;

#ifdef HIJACK_CONNECTION_FOR_TESTING

    /*
       with the current SHIM it is not possible to get playback running
       unless you work with video/audio. Therefore they only
       way to check streaming without AV is not hijack config and
       control component and return immediately
    */
    if (ms_test_should_hijack_playback && !ms_test_enable_av)
    {
	SendNfyConfigComponent(xcon, operation, component, MS_STATUS_OK);
	return MS_STATUS_OK;
    }

#endif

    MS_MIL_DBG_6("-MS_API- xcon = %d, operation=%d, component=%d, "
		    "params_bag: bitmask=0x%x, enc_type=%d, pid=0x%x.",
		    xcon,
		    operation,
		    component,
		    (p_component_params_bag ?
		     p_component_params_bag->available_params_bitmask : 0xFFFF),
		    (p_component_params_bag ?
		     p_component_params_bag->enc_type : MS_COMPONENT_ENC_TYPE_INVALID),
		    (p_component_params_bag ?
		     p_component_params_bag->pid : MS_INVALID_PID));

    req.tag = E_MS_REQ_ITEM_CONFIG_COMPONENT;
    req.params.item_config_component.xcon = xcon;
    req.params.item_config_component.operation = operation;
    req.params.item_config_component.component = component;
    /* Initiate the optional params with default values.
       If the params bag include other valid values, it will be overidden later */
    req.params.item_config_component.enc_type = MS_COMPONENT_ENC_TYPE_INVALID;
    req.params.item_config_component.pid = MS_INVALID_PID;

    /* Allow NULL p_component_params_bag.
       In this case, the default values will remain to the optional params */
    if (p_component_params_bag != NULL)
    {
	/* validate the params bitmask. In release mode, we can continue to
	   run with default values.. (until a real error occurs somewhere) */
	MS_ASSERT((p_component_params_bag->available_params_bitmask >=
		   MS_COMPONENT_PARAM_TYPE_NONE) &&
		  (p_component_params_bag->available_params_bitmask <
		   MS_COMPONENT_PARAM_TYPE_LAST));

	if ((p_component_params_bag->available_params_bitmask &
	     MS_COMPONENT_PARAM_TYPE_ENC_TYPE) != 0)
	{
	    req.params.item_config_component.enc_type = p_component_params_bag->enc_type;
	}

	if ((p_component_params_bag->available_params_bitmask &
	     MS_COMPONENT_PARAM_TYPE_PID) != 0)
	{
	    req.params.item_config_component.pid = p_component_params_bag->pid;
	}
    }

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::ItemControlComponent (XCONNECTION         xcon,
					   XBOOL               is_enabled,
					   MS_COMPONENT_TYPE   component)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_ItemControlComponent");
    MS_REQUEST         req;

#ifdef HIJACK_CONNECTION_FOR_TESTING

    /*
       with the current SHIM it is not possible to get playback running
       unless you work with video/audio. Therefore they only
       way to check streaming without AV is not hijack config and
       control component and return immediately
    */
    if (ms_test_should_hijack_playback && !ms_test_enable_av)
    {
	SendNfyControlComponent(xcon, is_enabled, component, MS_STATUS_OK);
	return MS_STATUS_OK;
    }

#endif

    MS_MIL_DBG_3("-MS_API- xcon = %d, is_enabled=%d, component=%d",
		    xcon,
		    is_enabled,
		    component);

    req.tag = E_MS_REQ_ITEM_CONTROL_COMPONENT;
    req.params.item_control_component.xcon = xcon;
    req.params.item_control_component.is_enabled = is_enabled;
    req.params.item_control_component.component = component;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}


/*===========================================================================*/
void MS_MOR::RunItem (XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RunItem ");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_API- xcon = %d", xcon);
    req.tag = E_MS_REQ_RUN_ITEM;
    req.params.run_item.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::StopItem (XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_StopItem");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_STOP_ITEM;
    req.params.stop_item.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}
/*===========================================================================*/
void MS_MOR::FreeItem(XCONNECTION xcon, const char *item_ext_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FreeItem");
    MS_REQUEST         req;
    MS_STATUS          ms_status = MS_STATUS_OK;
    int free_level = 0;

    /* assert that should make sure the extended info is of reasonable size */
    XDEBUG_ASSERT(strlen(item_ext_info) < MAX_EXTENDED_INFO_LENGTH);

    ParsePrepareLevel(item_ext_info,
		      &free_level);

    MS_MIL_DBG_3("-MS_API- xcon = %d, level=%d, item_ext_info='%s'\n",
                 xcon,free_level,item_ext_info);

    /* for now only level 1 is supported */
    if(free_level != MS_FIRST_PREPARE_LEVEL)
    {
	XDEBUG_ERR1_1("invalid prepare level=%d",free_level);
	ms_status = MS_STATUS_ERROR;
	XERR_GO(ms_status == MS_STATUS_OK);
    }
    /* create a request and send to event manager thread  */
    memset((void*)&req, 0, sizeof(req));
    req.tag = E_MS_REQ_FREE_ITEM;
    req.params.free_item.xcon = xcon;
    req.params.free_item.level = free_level;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("free item failed");
	if (NfyState)
	{
	    NfyState(xcon, ms_status, MS_ITEM_ERROR);
	}
    }

}

/*===========================================================================*/
void MS_MOR::CloseItem(XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_CloseItem");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_API- xcon = %d", xcon);

#ifdef HIJACK_ABR
    if(IsInAbrLive == XTRUE)
    {
	/* marking that we're not in ABR_live anymore, so from now on we'll not behave like in ABR hijack */
	IsInAbrLive = XFALSE;
    }
#endif

    req.tag = E_MS_REQ_CLOSE_ITEM;
    req.params.close_item.xcon = xcon;

    /* Ohad - WE need to ensure that the memoty have been allocated is not in use
       while event manager closing the connection */
    MS_COMMON::FreeItemParamBuf(xcon);

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::AdvanceFrames(XCONNECTION    xcon,
			      XBOOL          isForward,
			      XULONG         numberOfFrames)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_AdvanceFrames");
    MS_REQUEST req;

    MS_MIL_DBG_3("-MS_API- xcon = %d, isForward = %s, numberOfFrames = %lu",
		    xcon, XBOOL_TO_STRING(isForward), numberOfFrames);

    req.tag = E_MS_REQ_ADVANCE_FRAMES;
    req.params.advance_frames.xcon = xcon;
    req.params.advance_frames.isForward = isForward;
    req.params.advance_frames.numberOfFrames = numberOfFrames;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
MS_STATUS MS_MOR::CreateItemMonitor(XCONNECTION           xcon,
				       MSNFY_MonitorEvent    callback,
				       MS_MONITOR_REQUEST   *pMonitorRequest,
				       XULONG               *pMonitorId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_CreateItemMonitor");

    int         i;
    MS_STATUS   ms_status = MS_STATUS_OK;

    /* validate in params */
    MS_ASSERT(callback != NULL && pMonitorRequest != NULL && pMonitorId != NULL);

    /* this debug assumes certain structure, beware.. */
    XDEBUG_TRACE1_7("xcon = %d, pMonitorRequest->type=%s, min=%d min_defined=%d, max=%d max_defined=%d, data=%u",
		    xcon,
		    (pMonitorRequest->type==MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION
		     ? "PROGRESS_IN_POSITION" : "PROGRESS_IN_BYTES"),
		    pMonitorRequest->min_time_between_notifications,
		    pMonitorRequest->is_min_time_defined,
		    pMonitorRequest->max_time_between_notifications,
		    pMonitorRequest->is_max_time_defined,
		    pMonitorRequest->data.notify_msec_position_change);

    /* validate that the monitor request is valid input */
    MS_ASSERT(IsMonitorRequestValid(pMonitorRequest) == XTRUE);

    /* find a free client */
    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    for (i=0; i<MAX_MONITOR_CLIENTS; ++i)
    {
	if (MonitorClients[i].monitorId == 0)
	{
	    MonitorClients[i].xcon = xcon;
	    MonitorClients[i].callback = callback;
	    memcpy (&MonitorClients[i].monitorRequest,
		    pMonitorRequest,
		    sizeof(MS_MONITOR_REQUEST));
	    GenerateUniqueMonitorID(i, pMonitorId);
	    MonitorClients[i].monitorId = *pMonitorId;
	    XDEBUG_TRACE1_2("-MS_API- keeping new monitor at %d, monitorId=%d",
			    i, MonitorClients[i].monitorId);
	    break;
	}
    }

    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

    /* make sure we found a free place for new client */
    if (i >= MAX_MONITOR_CLIENTS)
    {
	*pMonitorId = 0;
	MS_ASSERT_ZERO("TOO MANY MONITOR CLIENTS!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    XDEBUG_TRACE1_1("-MS_API- returning status %s", MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}

/*===========================================================================*/
void MS_MOR::StartItemMonitor (XULONG             monitorId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_StartItemMonitor");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_API- monitorId=%d", monitorId);

    req.tag = E_MS_REQ_START_MONITOR;
    req.params.monitor.monitorId = monitorId;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::StopItemMonitor (XULONG             monitorId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_StopItemMonitor");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_API- monitorId=%d", monitorId);

    req.tag = E_MS_REQ_STOP_MONITOR;
    req.params.monitor.monitorId = monitorId;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
MS_STATUS MS_MOR::DestroyItemMonitor (XULONG             monitorId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_DestroyItemMonitor");

    MS_STATUS    ms_status = MS_STATUS_OK;

    /* find this monitor ID */
    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    /* validate monitor ID */
    if (monitorId == 0)
    {
	MS_ASSERT_ZERO("invalid monitor id to destroy");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* we do NOT verify now that the monitor was stopped (as it involves item) */

    /* make sure we can find the monitor */
    if (EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(monitorId) >=
	MAX_MONITOR_CLIENTS)
    {
	MS_ASSERT_ZERO("cannot find monitor");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_API- destroying monitor with id %d at index %d",
		    monitorId,
		    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(monitorId));

    memset (&MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(monitorId)],
	    0,
	    sizeof (MS_MONITOR_CLIENT));

XDEBUG_EXIT_POINT:

    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

    XDEBUG_TRACE1_1("-MS_API- returning status %s", MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}

#ifdef ENABLE_TRANSCODING
/*===========================================================================*/
MS_STATUS MS_MOR::RegisterTranscodeOutputTimingHandler(XCONNECTION xconn,MS_TIMING_NOTIFY_FUNC pfn_transcode_timing)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR::RegisterTranscodeOutputTimingHandler");
    MS_REQUEST req;
    ITEM         *p_item    = ITEM_MGR::GetItemByXcon(xconn);
    MS_STATUS ms_status;

    XDEBUG_TRACE1_2("-MS_API- hMC = %d, func = %p", xconn, pfn_transcode_timing);

    ms_status = p_item->RegisterTranscodeTimingListener(pfn_transcode_timing);
    XDEBUG_TRACE1_1("Status %d", ms_status);

    /* bulid request and send it to the reactor thread */
    req.tag = E_MS_REQ_TYPE_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER;
    req.params.tx_output_timing_reg_handler_info.xcon = xconn;
    req.params.tx_output_timing_reg_handler_info.listener_func = pfn_transcode_timing;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    XDEBUG_TRACE1_3("-MS_API- hMC = %d, func = %p, got item %p", xconn, pfn_transcode_timing, p_item);


    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::UnregisterTranscodeOutputTimingHandler(XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR::UnregisterTranscodeOutputTimingHandler");
    MS_REQUEST req;
    XDEBUG_TRACE1_1("-MS_API- hMC = %d", xconn);
    MS_STATUS ms_status;

    ITEM         *p_item    = ITEM_MGR::GetItemByXcon(xconn);
    ms_status =  p_item->UnregisterTranscodeTimingListener();

    /* bulid request and send it to the reactor thread */
    req.tag = E_MS_REQ_TYPE_UNREGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER;
    req.params.tx_output_timing_unreg_handler_info.xcon = xconn;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterTranscodeSeekHandler(XCONNECTION xconn,MS_TRANSCODE_SEEK_NOTIFY_FUNC pfn_nfy_seek)
{
    MS_STATUS ms_status;
    ITEM *p_item    = ITEM_MGR::GetItemByXcon(xconn);

    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR::RegisterTranscodeSeekHandler");

    ms_status = p_item->RegisterTranscodeSeekListener(pfn_nfy_seek);
    XDEBUG_TRACE1_1("Status %d", ms_status);

    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_MOR::UnRegisterTranscodeSeekHandler(XCONNECTION xconn)
{
    MS_STATUS ms_status;
    ITEM *p_item    = ITEM_MGR::GetItemByXcon(xconn);

    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR::UnRegisterTranscodeSeekHandler");

    ms_status = p_item->UnRegisterTranscodeSeekListener();
    XDEBUG_TRACE1_1("Status %d", ms_status);

    return ms_status;
}
#endif

/*===========================================================================*/
void MS_MOR::GetXConInfo(XCONNECTION   xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetXConInfo");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_INFO;
    req.params.get_info.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::SetSpeed(XCONNECTION    xcon,
			 XLONG          speed)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SetSpeed");
    MS_REQUEST req;
    XBOOL is_rewind = XFALSE;

#ifdef HIJACK_CONNECTION_FOR_TESTING
    if(HijackSetSpeedIfNeeded(xcon,speed) == XTRUE)
    {
	return;
    }
#endif

    if(speed < 0)
    {
	is_rewind = XTRUE;
    }
    MS_MIL_DBG_3("-MS_API- xcon = %d, speed = %s%d",
		    xcon,
		    is_rewind ? "REW" : "FF",
		    speed);

    req.tag = E_MS_REQ_SET_SPEED;
    req.params.set_speed.xcon = xcon;
    req.params.set_speed.speed = speed;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

void MS_MOR::SetVirtualBoundaries(XCONNECTION xconn, XULONG start_position, XULONG end_position)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SetVirtualBoundaries");
	MS_REQUEST req;
	XI64	start_time;
	XI64	end_time;

	XDEBUG_TRACE1_3("-MS_API- xcon = %d, start_position = %lu end_position = %lu ",
					 xconn,
					 start_position,
					 end_position);

	XI64SetLong(&start_time,0,start_position);
	XI64SetLong(&end_time, 0, end_position);

	req.tag = E_MS_REQ_NOTIFY_SET_BOUNDARY;
	req.params.set_boundary_info.xcon = xconn;
	req.params.set_boundary_info.start_offset_in_ms = start_time;
	req.params.set_boundary_info.end_offset_in_ms = end_time;
	EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::GetSpeed(XCONNECTION   xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetSpeed");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_SPEED;
    req.params.get_speed.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}


/*===========================================================================*/
void MS_MOR::SetPosition(XCONNECTION     xcon,
			    MS_POSITION     position)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SetPosition");
    MS_REQUEST  req;

    MS_MIL_DBG_3("-MS_API- xcon = %d, position.fromWhere = %d,"
		    "position.offset = %d", xcon, position.fromWhere,
		    position.offset);

    req.tag = E_MS_REQ_SET_POSITION;
    req.params.set_pos.xcon = xcon;
    req.params.set_pos.pos = position;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}


/*===========================================================================*/
void MS_MOR::GetPosition(XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetPosition");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_POSITION;
    req.params.get_pos.xcon = xcon;
    req.params.get_pos.ref_pos = MS_REF_POINT_INVALID;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::GetDashSegTime(XCONNECTION  xcon, MS_DASH_SEGMENT_TIMELINE *seg_timeline)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetDashSegTime");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    req.tag = E_MS_REQ_GET_DASH_SEG_TIME;
    req.params.get_dash_seg_timeline.xcon = xcon;
    req.params.get_dash_seg_timeline.seg_timeline = *seg_timeline;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
#endif
}

void MS_MOR::SetUCNewPeriodStreamPids(XCONNECTION    xcon,
			 MS_DASH_SET_NEW_PERIOD_STREAM_PIDS *pids_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetUCNewPeriodStreamPids");
    MS_REQUEST req;

    MS_MIL_DBG_4("multiperiod_dbg: -MS_API- xcon = %d, video_pid = %u audio_pid = %u subtitle_pid = %u",
		    xcon,
		    pids_info->video_pid,pids_info->audio_pid,pids_info->subtitle_pid);

    req.tag = E_MS_REQ_SET_NEW_PERIOD_STREAM_PIDS;
    req.params.new_period_stream_pids.xcon = xcon;
    req.params.new_period_stream_pids.pids_info = *pids_info;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::GetDiagnosticsInfo(XCONNECTION  xcon,MS_DIAGNOSTICS_INFO *ms_diag_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetDiagnosticsInfo");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GetDiagnosticsInfo- xcon = %d", xcon);

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    req.tag = E_MS_REQ_GET_DIAGNOSTIC_INFO;
    req.params.get_diagnostic_info.xcon = xcon;
    req.params.get_diagnostic_info.diag_info = *ms_diag_info;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
#endif
}

/*===========================================================================*/
void MS_MOR::GetPosition(XCONNECTION  xcon, MS_REF_POINT ref_point)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetPosition");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_POSITION;
    req.params.get_pos.xcon = xcon;
    req.params.get_pos.ref_pos = ref_point;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
MS_STATUS MS_MOR::SendAppInfo(XCONNECTION  xcon, const char *request_string, XBOOL is_update)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SendAppInfo");
    MS_STATUS  ms_status = MS_STATUS_OK;
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);

#ifdef ENABLE_STREAM_TO_NETWORK
    if(strlen(request_string)>MS_MAX_APP_INFO_LEN)
    {
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }
    MS_PORT_AcquireSemaphore(AppInfoSem);
    /* initialize global status */
    MSAppInfoStat = MS_STATUS_OK;
    req.tag = E_MS_REQ_SEND_APP_INFO;
    req.params.cd_app_info.xcon = xcon;
    memcpy(AppInfo,request_string,MS_MAX_APP_INFO_LEN);
    req.params.cd_app_info.request_string = AppInfo;
    req.params.cd_app_info.is_update = is_update;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    XDEBUG_TRACE1_0("user blocking on semaphore");
    /* block caller until AppInfo has been saved, this semaphore will
       be released in the function SendAppInfoCallback() */
    MS_PORT_AcquireSemaphore(AppInfoSem);
    XDEBUG_TRACE1_0("user unblocked");

    /* record global status */
    ms_status = MSGlobalStat;

    /* Allow another SendAppInfo request */
    MS_PORT_ReleaseSemaphore(AppInfoSem);
#else
        XDEBUG_ERR1_0("Sending App Info to CD is not supported in this build profile");
#endif
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_2("-MS_API- OUT xcon = %d, return status = %s",
            xcon, MS_COMMON::StatusToString(ms_status));
    return ms_status;

}

/*===========================================================================*/
MS_STATUS MS_MOR::SetGrowingStatus(XCONNECTION  xcon, XBOOL growing_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SetGrowingStatus");
    MS_REQUEST req;
    MS_STATUS  ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_2("-MS_API- xcon = %d growing_status %d", xcon, growing_status);
#ifdef ENABLE_STREAM_TO_NETWORK
    req.tag = E_MS_REQ_SEND_GROWING_STATUS;
    req.params.cd_growing_status.xcon = xcon;
    req.params.cd_growing_status.growing_status = growing_status;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
#else
    XDEBUG_ERR1_0("Setting Growing Status to CD is not supported in this build profile");
    ms_status =MS_STATUS_NOT_ALLOWED;
#endif
    return ms_status;
}
/*===========================================================================*/

MS_STATUS MS_MOR::GetDuration(XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetDuration");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    MS_ASSERT(NfyDuration != NULL);

    req.tag = E_MS_REQ_GET_DURATION;
    req.params.get_dur.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
void MS_MOR::GetFileTransferInfo(XCONNECTION                 xcon,
				    MS_FILE_TRANSFER_INFO_TYPE  request_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetFileTransferInfo");
    MS_REQUEST req;

    XDEBUG_TRACE1_2("-MS_GET_API- xcon = %d, type=%s",
		    xcon,
		    FileTransferInfoRequestTypeToString(request_type));

    /* the item info API is currently available only for PDL
       connections, to get conn info */
    MS_ASSERT(xcon == PDL_XCONN);

    MS_ASSERT((request_type > MS_FILE_TRANSFER_INFO_TYPE_INVALID) &&
	      (request_type < MS_FILE_TRANSFER_INFO_TYPE_LAST));

    req.tag = E_MS_REQ_GET_FILE_TRANSFER_INFO;

    req.params.ft_info.xcon = xcon;
    req.params.ft_info.ft_info_type = request_type;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::SetBitrate(XCONNECTION  xcon,
			   XULONG	sample_interval_window,
			   XULONG	bps_bitrate,
			   XULONG       granularity_quantum)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_Set_Bitrate");
    MS_REQUEST         req;

    XDEBUG_TRACE1_4("-MS_API- xcon = %d, window = %d, bps_bitrate = %d, "
		    "granularity_quantum = %d.",
		    xcon, sample_interval_window, bps_bitrate, granularity_quantum);

    memset((void*)&req, 0, sizeof(req));

    req.tag = E_MS_REQ_SET_BITRATE;
    req.params.set_bitrate.xcon = xcon;
    req.params.set_bitrate.sample_interval_window = sample_interval_window;
    req.params.set_bitrate.bps_bitrate = bps_bitrate;
    req.params.set_bitrate.granularity_quantum = granularity_quantum;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::GetBitrate(XCONNECTION     xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetBitRate");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_BITRATE;
    req.params.get_pos.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::PmtProcessingComplete(XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PmtProcessingComplete");
    MS_REQUEST req;
    XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_PMT_PROCESSINS_DONE;
    req.params.pmt_processing_done.xcon = xcon;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::UpdateMulticastAddresses (XCONNECTION           xcon,
				       MS_MULTICAST_ACTION   action,
				       MS_MULTICAST_ADDR*    group_addr_array,
				       unsigned int          addr_array_size,
				       unsigned short        port)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateMulticastAddresses");
    MS_STATUS  ms_status = MS_STATUS_OK;

#ifdef ENABLE_UDP_CLIENT
    MS_REQUEST         req;
    MS_MULTICAST_REQUEST* p_multicast_req;

    XDEBUG_TRACE1_4("-MS_API- xcon = %d, action = %d, addr_array_size = %d, port=%d", xcon, action, addr_array_size,port);

    /* MS_COMMON_AllocItemBuf also allocated multicast-request buffer (on MS_OpenItem) */
    ms_status = MS_COMMON::GetMulticastReqAllocatedBuf(xcon, &p_multicast_req);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* if a valid multicast request is already cached, reject this request */
    if (p_multicast_req->action != MS_MULTICAST_ACTION_INVALID)
    {
	MS_ASSERT_ZERO("A previous multicast request is currently executed!");
	XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
    }


    memset(p_multicast_req,0,sizeof(MS_MULTICAST_REQUEST));
    /* copy params into static multicast-request */
    p_multicast_req->action = action;
    memcpy(p_multicast_req->addr_array, group_addr_array, sizeof(MS_MULTICAST_ADDR) * addr_array_size);
    p_multicast_req->addr_array_size = addr_array_size;
    p_multicast_req->port = port;

    /* send a request to event-mgr, including a pointer to the static request's data */
    req.tag = E_MS_REQ_UPDATE_MULTICAST;
    req.params.update_multicast.xcon = xcon;
    req.params.update_multicast.p_data = p_multicast_req;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));

#else
    MS_ASSERT_ZERO("updating multicast is not supported in this build-profile");
    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("updating multicast addresses failed");
	if (NfyMulticastUpdated)
	{
	    NfyMulticastUpdated(xcon, ms_status, action, group_addr_array, addr_array_size, port);
	}
    }
}

/* notification registration functions */

/* notification registration functions */


/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::AddPmtToRecordedFile(XCONNECTION			 xcon,
				       MS_ADD_PMT_TO_STREAM_INFO	*p_pmt_info,
				       unsigned int			 frequency_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddPmtToRecordedFile");

    MS_REQUEST req;
    MS_STATUS  ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_3("-MS_API- IN xcon = %d, p_pmt_info=%p, frequency_in_milli=%lu",
		    xcon, p_pmt_info,
		    frequency_in_milli);

    if (p_pmt_info == NULL)
    {
	MS_ASSERT_ZERO("p_pmt_info points to NULL");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (p_pmt_info->actual_pmt_size > MAX_PMT_SIZE)
    {
	MS_ASSERT_ZERO("given PMT size is too big");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }


    /* make sure only one caller enters this function at a time
       ( 1. we can have more then one recording in parallel
	 2. the same buffer is being used for the StoreRecordingPrivateData function) */
    MS_PORT_AcquireSemaphore(PrivateDataSem);

    /* initialize global status */
    MSGlobalStat = MS_STATUS_OK;

    /* keep the pmt data in static storage (protected by the semaphore) */
    memcpy(PmtData, p_pmt_info->pmt, p_pmt_info->actual_pmt_size);

    req.tag			 = E_MS_REQ_ADD_PMT_TO_STREAM;
    req.params.add_pmt.xcon	 = xcon;
    req.params.add_pmt.size	 = p_pmt_info->actual_pmt_size;
    req.params.add_pmt.p_pmt	 = PmtData;	/* point to static storage */
    req.params.add_pmt.pid	 = p_pmt_info->pid;
    req.params.add_pmt.frequency = frequency_in_milli;

    XDEBUG_TRACE1_5("-MS_API- recording pmt params: xcon = %lu, pmt_size=%lu, p_pmt=%x, pmt_pid=%x, frequency=%d",
		    req.params.add_pmt.xcon,
		    req.params.add_pmt.size,
		    req.params.add_pmt.p_pmt,
		    req.params.add_pmt.pid,
		    req.params.add_pmt.frequency);

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    XDEBUG_TRACE1_0("user blocking on semaphore");
    /* block caller until private data has been saved, this semaphore will
       be released in the function FinishedAddingStreamPMT() */
    MS_PORT_AcquireSemaphore(PrivateDataSem);
    XDEBUG_TRACE1_0("user unblocked");

    /* record global status */
    ms_status = MSGlobalStat;

    /* Allow another add pmt to stream request */
    MS_PORT_ReleaseSemaphore(PrivateDataSem);

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_2("-MS_API- OUT xcon = %d, return status = %s",
		    xcon, MS_COMMON::StatusToString(ms_status));

    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterUserContentComponentsNfy(MSNFY_UserContentComponents   func)
{
    NfyUcComponents = func;

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterUCNewPeriodStreamComponentsNfy(MSNFY_UserContentComponents   func)
{
    NfyNewPeriodStreamComponent = func;

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterUserContentDashSegTimelineNfy(MSNFY_DashSegTimeline	 func)
{
    NfySegmentTimeline = func;

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterDiagnosticInfoNfy(MSNFY_DiagnosticInfo  func)
{
    NfyMSDiagnosticInfo = func;

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterEncryptDataBlob(MS_EncryptDataBlob   func)
{
    EncryptDataBlobCB = func;

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPmtToAddIsReady(MSNFY_PmtToAddIsReady   func)
{
    PmtToAddIsReadyCB = func;

    return MS_STATUS_OK;
}
/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyState(MSNFY_State   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyState");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyState == NULL)
    {
	NfyState = func;
	return MS_STATUS_OK;
    }
#ifdef MS_STREAM_EXPORT_SIM
    else
    {
	XDEBUG_TRACE1_0("-SP_SRV_SIM- hack - register in secund time ");
	NfyState = func;
	return MS_STATUS_OK;
    }
#endif /* MS_STREAM_EXPORT_SIM */
    XDEBUG_ERR1_0("NfyState already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyConfigComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyConfigComponent == NULL)
    {
	NfyConfigComponent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyConfigComponent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyControlComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyControlComponent == NULL)
    {
	NfyControlComponent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyControlComponent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfySpeed(MSNFY_Speed    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfySpeed");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfySpeed == NULL)
    {
	NfySpeed = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfySpeed already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPosition(MSNFY_Position   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyPosition");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyPosition == NULL)
    {
	NfyPosition = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyPosition already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfySignedPosition(MSNFY_SignedPosition   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfySignedPosition");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfySignedPosition == NULL)
    {
	NfySignedPosition = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfySignedPosition already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyRefreshStream(MSNFY_RefreshStream   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterNfyRefreshStream");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyRefreshStream == NULL)
    {
        NfyRefreshStream = func;
        return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyRefreshStream already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyDuration(MSNFY_Duration   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterNfyDuration");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyDuration == NULL)
    {
	NfyDuration = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyDuration already been registered");
    return MS_STATUS_ERROR;
}

void MS_MOR::OverrideNfySpeed(MSNFY_Speed    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfySpeed");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfySpeed == NULL);
    OrigNfySpeed = NfySpeed;
    NfySpeed = func;
}

void MS_MOR::RestoreNfySpeed(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfySpeed");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfySpeed = OrigNfySpeed;
    OrigNfySpeed = NULL;
}


void MS_MOR::OverrideNfyPosition(MSNFY_Position   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfyPosition");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfyPosition == NULL);

    XDEBUG_ASSERT(OrigNfyPosition == NULL);
    OrigNfyPosition = NfyPosition;
    NfyPosition = func;
}

void MS_MOR::RestoreNfyPosition(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfyPosition");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfyPosition = OrigNfyPosition;
    OrigNfyPosition = NULL;
}

void MS_MOR::OverrideNfyState(MSNFY_State   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfyState");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfyState == NULL);

    OrigNfyState = NfyState;
    NfyState = func;
}

void MS_MOR::RestoreNfyState(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfyPosition");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfyState = OrigNfyState;
    OrigNfyState = NULL;
}

void MS_MOR::OverrideNfyControlComponent(MSNFY_ControlComponent   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfyControlComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfyControlComponent == NULL);

    OrigNfyControlComponent = NfyControlComponent;
    NfyControlComponent = func;
}

void MS_MOR::RestoreNfyControlComponent(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfyControlComponent");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfyControlComponent = OrigNfyControlComponent;
    OrigNfyControlComponent = NULL;
}

void MS_MOR::OverrideNfyConfigComponent(MSNFY_ConfigComponent   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfyConfigComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfyConfigComponent == NULL);

    OrigNfyConfigComponent = NfyConfigComponent;
    NfyConfigComponent = func;
}

void MS_MOR::RestoreNfyConfigComponent(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfyConfigComponent");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfyConfigComponent = OrigNfyConfigComponent;
    OrigNfyConfigComponent = NULL;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyBitRate(MSNFY_BitRate    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyBitrate");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyBitRate == NULL)
    {
	NfyBitRate = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyBitrate already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyFramesAdvanced");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyFramesAdvanced == NULL)
    {
	NfyFramesAdvanced = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyFramesAdvanced already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyXConInfo(MSNFY_XConInfo  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyXConInfo");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyXConInfo == NULL)
    {
	NfyXConInfo = func;
	return MS_STATUS_OK;
    }
    XDEBUG_ERR1_0("NfyXConInfo already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPrivateData(MSNFY_PrivateData   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyPrivateData");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyPrivateData == NULL)
    {
	NfyPrivateData = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyPrivateData already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPrivateDataex(MSNFY_PrivateDataEx   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyPrivateDataex");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyPrivateDataEx == NULL)
    {
	NfyPrivateDataEx = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyPrivateDataEx already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyEOF(MSNFY_EOF   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyEOF");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyEof == NULL)
    {
	NfyEof = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyEOF already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyItemEvent(MSNFY_ItemEvent   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyItemEvent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyItemEvent == NULL)
    {
	NfyItemEvent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyItemEvent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPmtProcessingComplete(MSNFY_PmtProcessingComplete   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyPmtProcessingComplete");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyPmtProcessingComplete == NULL)
    {
	NfyPmtProcessingComplete = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyPmtProcessingComplete already been registered");
    return MS_STATUS_ERROR;
}

MS_STATUS MS_MOR::RegisterNfyMultcast(MSNFY_Multicast    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyMultcast");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyMulticastUpdated == XNULL)
    {
	NfyMulticastUpdated = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyMulticastUpdated already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/


#ifdef MULTI_CLIENT_PATCH
/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyState(MSNFY_State   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyState");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyState == NULL)
    {
	PDL_NfyState = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyState already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyConfigComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyConfigComponent == NULL)
    {
	PDL_NfyConfigComponent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyConfigComponent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyControlComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyControlComponent == NULL)
    {
	PDL_NfyControlComponent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyControlComponent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfySpeed(MSNFY_Speed    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfySpeed");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfySpeed == NULL)
    {
	PDL_NfySpeed = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfySpeed already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyPosition(MSNFY_Position   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyPosition");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyPosition == NULL)
    {
	PDL_NfyPosition = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyPosition already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyBitRate(MSNFY_BitRate  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyBitRate");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyBitRate == NULL)
    {
	PDL_NfyBitRate = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyBitRate already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyFramesAdvanced");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyFramesAdvanced == NULL)
    {
	PDL_NfyFramesAdvanced = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyFramesAdvanced already been registered");
    return MS_STATUS_ERROR;
}
/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyXConInfo(MSNFY_XConInfo  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyXConInfo");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyXConInfo == NULL)
    {
	PDL_NfyXConInfo = func;
	return MS_STATUS_OK;
    }
    XDEBUG_ERR1_0("PDL_NfyXConInfo already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyPrivateData(MSNFY_PrivateData   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyPrivateData");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyPrivateData == NULL)
    {
	PDL_NfyPrivateData = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyPrivateData already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyEOF(MSNFY_EOF   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyEOF");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyEof == NULL)
    {
	PDL_NfyEof = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyEOF already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyItemEvent(MSNFY_ItemEvent   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyItemEvent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyItemEvent == NULL)
    {
	PDL_NfyItemEvent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyItemEvent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyFileTransferInfo(
    MSNFY_FileTransferInfo   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyFileTransferInfo");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyFileTransferInfo == NULL)
    {
	PDL_NfyFileTransferInfo = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyFileTransferInfo already been registered");
    return MS_STATUS_ERROR;
}
#endif /* MULTI_CLIENT_PATCH */

/*===========================================================================*/
#ifdef ENABLE_DYNAMIC
MS_STATUS MS_MOR::SwitchPointDef(XCONNECTION main_asset,
                     MS_SPLICING_SWITCH_DEFINITION *p_switch_point_def)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SwitchPointDef");
    MS_REQUEST req;

    XDEBUG_TRACE1_5("-MS_SPLICE- main_asset = %d, from entry id=%lu, to entry id=%lu, from xcon =%d, to xcon=%d",
            main_asset,
            p_switch_point_def->from_playlist_entry_id,
            p_switch_point_def->to_playlist_entry_id,
            p_switch_point_def->from_xcon,
            p_switch_point_def->to_xcon);

    XDEBUG_TRACE1_6("-MS_SPLICE- from_transition_point.pts=[INT64(%d,%u)],from_transition_point.pos_time=[INT64(%d,%u)],from_transition_point.packet_number=[INT64(%d,%u)]\n",
            xint64_t_high(&p_switch_point_def->from_transition_point.pts),
            xint64_t_low(&p_switch_point_def->from_transition_point.pts),
            xint64_t_high(&p_switch_point_def->from_transition_point.shrec_msec_position),
            xint64_t_low(&p_switch_point_def->from_transition_point.shrec_msec_position),
            xint64_t_high(&p_switch_point_def->from_transition_point.shrec_packet_number),
            xint64_t_low(&p_switch_point_def->from_transition_point.shrec_packet_number));

    XDEBUG_TRACE1_6("-MS_SPLICE- to_transition_point.pts=[INT64(%d,%u)],to_transition_point.pos_time=[INT64(%d,%u)],to_transition_point.packet_number=[INT64(%d,%u)]\n",
            xint64_t_high(&p_switch_point_def->to_transition_point.pts),
            xint64_t_low(&p_switch_point_def->to_transition_point.pts),
            xint64_t_high(&p_switch_point_def->to_transition_point.shrec_msec_position),
            xint64_t_low(&p_switch_point_def->to_transition_point.shrec_msec_position),
            xint64_t_high(&p_switch_point_def->to_transition_point.shrec_packet_number),
            xint64_t_low(&p_switch_point_def->to_transition_point.shrec_packet_number));

    XDEBUG_TRACE1_6("-MS_SPLICE- main_transition_point.pts=[INT64(%d,%u)],main_transition_point.pos_time=[INT64(%d,%u)],main_transition_point.packet_number=[INT64(%d,%u)]\n",
            xint64_t_high(&p_switch_point_def->main_transition_point.pts),
            xint64_t_low(&p_switch_point_def->main_transition_point.pts),
            xint64_t_high(&p_switch_point_def->main_transition_point.shrec_msec_position),
            xint64_t_low(&p_switch_point_def->main_transition_point.shrec_msec_position),
            xint64_t_high(&p_switch_point_def->main_transition_point.shrec_packet_number),
            xint64_t_low(&p_switch_point_def->main_transition_point.shrec_packet_number));

    req.tag = E_MS_REQ_SWITCH_POINT_DEF;
    req.params.switch_point_def.main_asset = main_asset;
    req.params.switch_point_def.from_playlist_entry_id = p_switch_point_def->from_playlist_entry_id;
    req.params.switch_point_def.to_playlist_entry_id = p_switch_point_def->to_playlist_entry_id;
    req.params.switch_point_def.from_xcon = p_switch_point_def->from_xcon;
    req.params.switch_point_def.to_xcon = p_switch_point_def->to_xcon;
    req.params.switch_point_def.from_transition_point = p_switch_point_def->from_transition_point;
    req.params.switch_point_def.to_transition_point = p_switch_point_def->to_transition_point;
    req.params.switch_point_def.main_transition_point = p_switch_point_def->main_transition_point;
    req.params.switch_point_def.to_asset_estimated_end_transition_point = p_switch_point_def->to_asset_estimated_end_transition_point;
    req.params.switch_point_def.from_asset_estimated_start_transition_point = p_switch_point_def->from_asset_estimated_start_transition_point;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
    return MS_STATUS_OK;
}

MS_STATUS MS_MOR::IsSwitchPointDefTooLate(
                                XCONNECTION                      main_asset,
                                uint32_t                         from_playlist_entry_id,
                                uint32_t                         to_playlist_entry_id,
                                MS_SHREC_POSITION_MSEC           shrec_msec_position,
                                MS_SHREC_POSITION_PACKET_NUM     shrec_packet_number,
                                MS_SPLICING_IS_TOO_LATE_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsSwitchPointDefTooLate");
    MS_REQUEST req;

    XDEBUG_TRACE1_6("-MS_API- h_media_connection=%d,from_playlist_entry_id=%lu,to_playlist_entry_id=%lu,shrec_msec_position=%ll,shrec_packet_number=%ll,callback=%p",
                        main_asset,
                        from_playlist_entry_id,
                        to_playlist_entry_id,
                        shrec_msec_position,
                        shrec_packet_number,
                        callback);

    /* build request and send it to the reactor thread */
    req.tag = E_MS_REQ_IS_SWITCH_POINT_DEF_TOO_LATE;
    req.h_media_connection = main_asset;
    req.params.is_switch_point_def_too_late.from_playlist_entry_id = from_playlist_entry_id;
    req.params.is_switch_point_def_too_late.to_playlist_entry_id   = to_playlist_entry_id;
    req.params.is_switch_point_def_too_late.shrec_msec_position    = shrec_msec_position;
    req.params.is_switch_point_def_too_late.shrec_packet_number    = shrec_packet_number;
    req.params.is_switch_point_def_too_late.callback               = callback;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::SubstitutionReset(XCONNECTION main_asset)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICING_SubstitutionReset");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_SPLICE- main_asset = %d",
            main_asset);

    req.tag = E_MS_REQ_SUBSTITUION_RESET;
    req.params.substitution_reset.main_asset = main_asset ;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::CancelSwitchPointDef( XCONNECTION main_asset,
                                        uint32_t from_playlist_entry_id,
                                        uint32_t to_playlist_entry_id)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_SwitchPointDef");
    MS_REQUEST req;

    XDEBUG_TRACE1_3("-MS_SPLICE- main_asset = %d, from entry id=%lu, to entry id=%lu",
            main_asset,
            from_playlist_entry_id,
            to_playlist_entry_id);

    req.tag = E_MS_REQ_CANCEL_SWITCH_POINT_DEF;
    req.params.switch_point_def.main_asset = main_asset;
    req.params.switch_point_def.from_playlist_entry_id = from_playlist_entry_id;
    req.params.switch_point_def.to_playlist_entry_id = to_playlist_entry_id;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::Halt(XCONNECTION main_asset,
                      MS_SPLICING_HALT_CALLBACK halt_callback,
                      const void *p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER_Halt");
    MS_REQUEST req;

    XDEBUG_TRACE1_3("-MS_API- h_media_connection=%d,halt_callback=0x%x,p_private_data=0x%x",
            main_asset,
            halt_callback,
            p_private_data);

    memset((void*)&req, 0, sizeof(req));
    /* build request and send it to the reactor thread */
    req.tag = E_MS_REQ_HALT;
    req.h_media_connection = main_asset;
    req.params.halt.halt_callback = halt_callback;
    req.params.halt.p_private_data = p_private_data;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::Resume(XCONNECTION main_asset)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER_Resume");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_API- h_media_connection=%d",
                    main_asset);

    memset((void*)&req, 0, sizeof(req));
    /* build request and send it to the reactor thread */
    req.tag = E_MS_REQ_RESUME;
    req.h_media_connection = main_asset;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

MS_STATUS MS_MOR::RegisterSpliceEventsNfy(MSNFY_SpliceEventsMessages   func)
{
    NfySpliceEvents = func;

    return MS_STATUS_OK;
}

MS_STATUS MS_MOR::SetStartLiveInSubstitionParameters(XCONNECTION     main_asset_mcon,
                                    uint32_t                starting_subst_entry_id,
                                    XBOOL                   is_start_subst_offset_valid,
                                    MS_SHREC_POSITION_MSEC  shrec_msec_position)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_SetStartLiveInSubstitionParameters");
    MS_REQUEST req;

    XDEBUG_TRACE1_4("-MS_API- h_media_connection=%d, starting_entry_id=%d, is_offset_valid=%d,shrec_msec_pos=%ll",
            main_asset_mcon,
            starting_subst_entry_id,
            is_start_subst_offset_valid,
            shrec_msec_position);

    memset((void*)&req, 0, sizeof(req));
    /* build request and send it to the reactor thread */
    req.tag = E_MS_REQ_SET_START_LIVE_IN_SUBST_PARAMS;
    req.h_media_connection = main_asset_mcon;
    req.params.set_start_live_params.starting_subst_entry_id = starting_subst_entry_id;
    req.params.set_start_live_params.is_start_subst_offset_valid = is_start_subst_offset_valid;
    MSUTILS::xint64_t_to_XI64(&shrec_msec_position,&req.params.set_start_live_params.shrec_msec_position);

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}
#endif /*ENABLE_DYNAMIC*/

/*******************  private functions *********************************/

/******************** functions called by internal modules ******************/

#if (defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined(ENABLE_SMOOTH_STREAMING))
void MS_MOR::SendNfyMsUcComponents( _in_ XCONNECTION                 xcon,
                                    _in_ MS_NOTIFY_TAG                  message_tag,
				    _in_ MS_STATUS                   status,
				    _in_ MS_USER_CONTENT_COMPONENTS  *p_components)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyMsUcComponents");
    NFY_MSG   msg;

    /* send message to frontend thread */
    msg.tag = message_tag;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_uc_components.components = *p_components;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyState(_in_ XCONNECTION   xcon,
			       _in_ MS_STATUS     status,
			       _in_ MS_ITEM_STATE new_state)
/*!<
  \Description: An Item has changed it's state.
  \Parameters:
  \- xcon : Xcon associated with the item
  \- status : The status of the notification, MS_STATUS_OK if state change
  succeeded without problems, one of MS_STATUS_ERROR if not. An
  exception is MS_ITEM_STATE_ERROR which will always have an
  erronous status.
  \- new_state : The new state of the Item
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyState");
    NFY_MSG   msg;


    XDEBUG_TRACE3_3("xcon = %lu, status = %d, new_state = %s",
		    xcon, status, ItemStateToString(new_state));

    /* send message to frontend thread */
    msg.tag = E_MS_NFY_STATE;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_state.new_state = new_state;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyConfigComponent(_in_ XCONNECTION                   xcon,
				    _in_ MS_COMPONENT_CONFIG_OPERATION operation,
				    _in_ MS_COMPONENT_TYPE             component,
				    _in_ MS_STATUS                     status)
/*!<
  \Description: Notifies MS client that config component was complete
  \Parameters:
  \- xcon : The xconnection that defines this item
  \- operation : The operation specified in the async call
  \- component : the component specified in the async call
  \- result : The result of the asynchronous call
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyConfigComponent");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, operation = %d, component = %d, status = %s",
		    xcon, operation, component, MS_COMMON::StatusToString(status));

    msg.tag = E_MS_NFY_CONFIG_COMPONENT;
    msg.xcon = xcon;
    msg.nfy.nfy_config_component.operation = operation;
    msg.nfy.nfy_config_component.component = component;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyControlComponent(_in_ XCONNECTION           xcon,
				    _in_ XBOOL                  is_enabled,
				    _in_ MS_COMPONENT_TYPE      component,
				    _in_ MS_STATUS              status)
/*!<
  \Description: Notifies MS client that control component was complete
  \Parameters:
  \- xcon : The xconnection that defines this item
  \- operation : The operation specified in the async call
  \- component : the component specified in the async call
  \- result : The result of the asynchronous call
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyControlComponent");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, is_enabled = %s, component = %d, status = %s",
		    xcon, XBOOL_TO_STRING(is_enabled), component,
		    MS_COMMON::StatusToString(status));

    msg.tag = E_MS_NFY_CONTROL_COMPONENT;
    msg.xcon = xcon;
    msg.nfy.nfy_control_component.is_enabled = is_enabled;
    msg.nfy.nfy_control_component.component = component;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfySpeed(_in_ XCONNECTION            xcon,
			       _in_ XBOOL           is_set,
			       _in_ MS_STATUS       status,
			       _in_ XLONG	    speed)
/*!<
  \Description: Notifies MS client that speed has been set or get
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_set : XTRUE if the speed has been set, XFALSE if got speed
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- speed :  The current speed.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfySpeed");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, is_set = %s, status = %d, speed = %ld",
		    xcon, XBOOL_TO_STRING(is_set), status, speed);

    msg.tag = E_MS_NFY_SPEED;
    msg.xcon = xcon;
    msg.nfy.nfy_speed.is_set = is_set;
    msg.status = status;
    msg.nfy.nfy_speed.speed = speed;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyPosition(_in_ XCONNECTION            xcon,
			     _in_ XBOOL           is_set,
			     _in_ MS_STATUS       status,
			     _in_ XULONG	       new_position)
/*!<
  \Description: Notifies MS client that position has been set or get
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_set : XTRUE if the speed has been set, XFALSE if got speed
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- new_position :  The current position.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyPosition");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, is_set = %s, status = %d, new_position = %lu",
		    xcon, XBOOL_TO_STRING(is_set), status, new_position);

    msg.tag = E_MS_NFY_POS;
    msg.xcon = xcon;
    msg.nfy.nfy_pos.is_set = is_set;
    msg.status = status;
    msg.nfy.nfy_pos.new_pos = new_position;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyDashSegTime(_in_ XCONNECTION            xcon,
                                _in_ MS_DASH_SEGMENT_TIMELINE	       dash_seg_timeline)
/*!<
  \Description: Notifies MS client DASH segment timeline
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_set : XTRUE if the speed has been set, XFALSE if got speed
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- dash_seg_timeline :  The current segment time.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyDashSegTime");
    NFY_MSG   msg;

    XDEBUG_TRACE3_2("xcon = %lu, dash_seg_timeline = %llu",
                       xcon, dash_seg_timeline.segment_starttime);

    msg.tag = E_MS_NFY_DASH_SEG_TIMELINE;
    msg.xcon = xcon;
    msg.nfy.nfy_dash_seg_timeline.dash_seg_timeline = dash_seg_timeline;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyMSDiagnosticInfo(_in_ XCONNECTION            xcon,
                                              _in_ MS_DIAGNOSTICS_INFO    ms_diag_info)
/*!<
  \Description: Notifies MS client Diagnostics param info.
  \Parameters:
    \- xcon : Xcon associated with the item
    \- ms_diag_info :  MS Diagnostic informations.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyMSDiagnosticInfo");
    NFY_MSG   msg;

    XDEBUG_TRACE3_3("xcon = %lu, ms_demux_video_buffer:(Size/Usage) = %u/%u",
                       xcon, ms_diag_info.video_buffer_size, ms_diag_info.video_buffer_used);

    msg.tag = E_MS_NFY_MS_DIAG_INFO;
    msg.xcon = xcon;
    msg.nfy.nfy_ms_diags.ms_diag_info = ms_diag_info;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfySignedPosition(_in_ XCONNECTION            xcon,
			     _in_ XBOOL           is_set,
			     _in_ MS_STATUS       status,
			     _in_ XLONG	       new_position)
/*!<
  \Description: Notifies MS client that position has been set or get
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_set : XTRUE if the speed has been set, XFALSE if got speed
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- new_position :  The current position, in signed form.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfySignedPosition");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, is_set = %s, status = %d, new_signedpos = %ld",
		    xcon, XBOOL_TO_STRING(is_set), status, new_position);

    msg.tag = E_MS_NFY_POS;
    msg.xcon = xcon;
    msg.nfy.nfy_sigpos.is_set = is_set;
    msg.status = status;
    msg.nfy.nfy_sigpos.new_pos = new_position;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyDuration(_in_ XCONNECTION            xcon,
			     _in_ MS_STATUS       status,
			     _in_ XULONG	       duration)
/*!<
  \Description: Notifies MS client the duration
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_set : XTRUE if the speed has been set, XFALSE if got speed
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- duration :  The duration
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyDuration");
    NFY_MSG   msg;

    XDEBUG_TRACE3_3("xcon = %lu, , status = %d, duration = %lu",
		    xcon, status, duration);

    msg.tag = E_MS_NFY_DUR;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_dur.duration = duration;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


void MS_MOR::SendNfyBitRate(_in_ XCONNECTION     xcon,
			    _in_ XBOOL           is_set,
			    _in_ MS_STATUS       status,
			    _in_ XULONG	         bps_bitrate)

/*!<
  \Description: Notifies MS client that bitrate has been set or get
  \Parameters:
    \- xcon : Xcon associated with the item
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- new_kpbs_bitrate :  The current bitrate.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyBitRate");
    NFY_MSG   msg;

    XDEBUG_TRACE1_3("xcon = %lu, status = %d, bitrate = %lu",
		    xcon, status, bps_bitrate);

    msg.tag = E_MS_NFY_BITRATE;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_bitrate.bps_bitrate = bps_bitrate;
    msg.nfy.nfy_bitrate.is_set=is_set;
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyFramesAdvanced(_in_ XCONNECTION  xcon,
				   _in_ MS_STATUS    status)
/*!<
  \Description: Frames have been advanced
  \Parameters:
  \- xcon : Xcon associated with the item
  \- size : number of bytes of data available
  \- p_data : pointer to the data itself
  \- p_start_packet_num: Packet number from which pmt data is valid.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyFramesadvanced");
    NFY_MSG   msg;

    XDEBUG_TRACE3_2("xcon = %lu, status = %d",
		    xcon, status);

    msg.tag = E_MS_NFY_FRAMES_ADVANCED;
    msg.xcon = xcon;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyXConInfo(_in_ XCONNECTION  xcon,
				  _in_ MS_STATUS    status,
				  _in_ unsigned char      packet_size)
/*!<
  \Description: Response to MS_GetXConInfo request
  \Parameters:
  \- xcon : Xcon associated with the item
  \- status : MS_STATUS_OK, MS_STATUS_ERROR
  \- packet_size : 130 or 188
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyXConInfo");
    NFY_MSG   msg;

    XDEBUG_TRACE1_3("-MS_GET_API- xcon = %lu, status = %d, packet_size = %d",
		    xcon, status, packet_size);

    msg.tag = E_MS_NFY_INFO;
    msg.xcon = xcon;
    msg.nfy.nfy_info.packet_size = packet_size;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendFinishedSavingPrivateData(_in_ XCONNECTION   xcon,
						_in_ MS_STATUS     status)
/*!<
  \Description: Called by the item, when private data has been saved.
  This function tells us that the frontend semaphore can be released.
  \Parameters:
  \- p_this : pointer to this item
  \- ms_status :  status of the saving.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendFinishedSavingPrivateData");
    XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);

    /* this flag needs to be checked, because if pmt was saved before item was
       running it will be temporarily stored in the diskdest filter and the
       semaphore will be immediately released (long before the metadata really
       finished saving the pmt).
    */
    if (IsLocked)
    {
	/* update global status */
	MSGlobalStat = status;

	XDEBUG_TRACE3_0("un-blocking user from semaphore");
	/* release the semaphore, to unblock the user saving private data */
	MS_PORT_ReleaseSemaphore(PrivateDataSem);
	/* lower flag */
	IsLocked = XFALSE;
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::FinishedAddingPMTToRecording(_in_ XCONNECTION   xcon,
					  _in_ MS_STATUS     status)
/*!<
  \Description: Called by the item, when the addding PMT to stream has been completed
  This function tells us that the frontend semaphore can be released.
  \Parameters:
  \- ms_status : status of the action.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FinishedAddingPMTToRecording");
    XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);

    /* update global status */
    MSGlobalStat = status;

    XDEBUG_TRACE1_0("un-blocking user from semaphore");
    /* release the semaphore, to unblock the user saving private data */
    MS_PORT_ReleaseSemaphore(PrivateDataSem);

    SendNfyRecordingPmtBlobReady(xcon,
				 status);
    return;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyPrivateData( _in_ XCONNECTION		 xcon,
				 _in_ MS_XCON_TYPE               xcon_type,
				 _in_ ITEM_EVENT	*p_item_event,
				 _in_ MS_PRIVATE_DATA_TYPE	 private_data_type)
/*!<
  \Description: Private data has been encountered during playback
  \Parameters:
  \- xcon : Xcon associated with the item
  \- size : number of bytes of data available
  \- p_data : pointer to the data itself
  \- p_start_packet_num: Packet number from which pmt data is valid.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyPrivateData");
    NFY_MSG   msg;
    /* @todo this is a static buffer */
    static char p_buf[MAX(MAX_PMT_SIZE, MAX_ECM_SIZE) +sizeof(NFY_MSG)];
    int buf_size = 0;

    switch(private_data_type)
    {
	case MS_PRIVATE_DATA_TYPE_PMT:

	    XDEBUG_TRACE1_4("xcon = %lu, size = %u, ref_high = %ld, ref_lo = %lu",
			    xcon,
			    p_item_event->u.pmt.size,
			    MSUTILS::XI64Hi(p_item_event->u.pmt.p_start_packet_num),
			    MSUTILS::XI64Low(p_item_event->u.pmt.p_start_packet_num));

	    msg.tag			     = E_MS_NFY_PMT;
	    msg.xcon			     = xcon;
	    msg.xcon_type                    = xcon_type;
	    msg.nfy.nfy_pmt.size	     = p_item_event->u.pmt.size;
	    msg.nfy.nfy_pmt.start_packet_num = *p_item_event->u.pmt.p_start_packet_num;

	    /* first copy the message */
	    memcpy(p_buf, &msg, sizeof(NFY_MSG));
	    buf_size = sizeof(NFY_MSG);

	    /* then copy the ECM into the buffer */
	    memcpy((p_buf+sizeof(NFY_MSG)),
		   p_item_event->u.pmt.data,
		   p_item_event->u.pmt.size);
	    buf_size += p_item_event->u.pmt.size;

	    break;

	case MS_PRIVATE_DATA_TYPE_ECM:
	    XDEBUG_TRACE1_5("xcon = %lu, ecm_size = %u, start_packet_high = %ld, start_packet_lo = %lu, num_ecm=%d",
			    xcon,
			    p_item_event->u.ecms.size,
			    MSUTILS::XI64Hi(p_item_event->u.ecms.p_start_packet_num),
			    MSUTILS::XI64Low(p_item_event->u.ecms.p_start_packet_num),
			    p_item_event->u.ecms.num_ecms);

	    msg.tag			     = E_MS_NFY_ECM;
	    msg.xcon			     = xcon;
	    msg.xcon_type                    = xcon_type;
	    msg.nfy.nfy_ecm.size	     = p_item_event->u.ecms.size;
	    msg.nfy.nfy_ecm.start_packet_num =*p_item_event->u.ecms.p_start_packet_num;
	    msg.nfy.nfy_ecm.num_ecms         = p_item_event->u.ecms.num_ecms;

	    /* first copy the message */
	    memcpy(p_buf, &msg, sizeof(NFY_MSG));
	    buf_size = sizeof(NFY_MSG);

	    /* then copy the PMT into the buffer */
	    memcpy((p_buf+sizeof(NFY_MSG)),
		   p_item_event->u.ecms.p_data,
		   p_item_event->u.ecms.size);
	    buf_size += p_item_event->u.ecms.size;

	    break;

	case MS_PRIVATE_DATA_TYPE_INVALID:
	case MS_PRIVATE_DATA_TYPE_LAST:
	    MS_ASSERT("non valid data type type");

    }

    /* write the entire buffer into the pipe */
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &p_buf, buf_size);

    /* NOTE: a sempahore is not used here because this function is called from
       the event_mgr thread which is assumed to be single */
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyEOF(_in_ XCONNECTION     xcon,
			     _in_ XBOOL           is_eof)
/*!<
  \Description: Notifies MS client that edge of file was reached.
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_bof : XTRUE if end of file was reached; XFALSE if beginning of file
	was reached.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyEOF");
    NFY_MSG   msg;

    XDEBUG_TRACE3_2("xcon = %lu, is_eof = %s", xcon, XBOOL_TO_STRING(is_eof));

    msg.tag = E_MS_NFY_EOF;
    msg.xcon = xcon;
    msg.nfy.nfy_eof.is_eof = is_eof;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyItemEvent(_in_ XCONNECTION          xcon,
			      _in_ const MS_ITEM_EVENT *p_event)
/*!<
  \Description: Notifies MS client that an item event has occured.
  THE PROCESS NEEDS TO BE RESTARTED.
  \Parameters:
  \- status : The error that occured.
  \- p_event : the event that occured.

  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyItemEvent");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag = E_MS_NFY_ITEM_EVENT;
    msg.xcon = xcon;
    memcpy(&msg.nfy.nfy_item_event.event, p_event, sizeof(MS_ITEM_EVENT));

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}
/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyItemMonitor(_in_ XCONNECTION          xcon,
				_in_ MSNFY_MonitorEvent   callback,
				_in_ XULONG               monitor_id,
				_in_ MS_STATUS            ms_status,
				_in_ const MS_ITEM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyItemMonitor");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag = E_MS_NFY_ITEM_MONITOR;
    msg.xcon = xcon;
    msg.status = ms_status;
    msg.nfy.nfy_item_monitor.callback = callback;
    msg.nfy.nfy_item_monitor.monitor_id = monitor_id;
    memcpy(&msg.nfy.nfy_item_monitor.event, p_event, sizeof(MS_ITEM_EVENT));

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyFileTransferInfo(_in_ XCONNECTION                  xcon,
				     _in_ MS_STATUS                    status,
				     _in_ const MS_FILE_TRANSFER_INFO *p_ft_info)
/*!<
  \Description: Notifies MS client of file transfer info.
  \Parameters:
  \- xcon : The xcon of relevant item.
  \- status : The returned status
  \- p_ft_info : the info that was requested.

  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyFileTransferInfo");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag = E_MS_NFY_FILE_TRANSFER_INFO;

    msg.xcon = xcon;

#ifndef ENABLE_FT

    msg.status = MS_STATUS_NOT_IMPLEMENTED;

#else /* ENABLE_FT */
    msg.status = status;

    msg.nfy.nfy_ft_info.info.type = p_ft_info->type;

    if (status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_2("Failed to get info for xcon %lu, status %d.",
		      xcon,
		      status);
	MS_XERR_AB(status == MS_STATUS_OK);
    }

    switch(p_ft_info->type)
    {
	case MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL:
	    /* if we got here, the status is ok, so the data should
	       include the correct url info
	       anyway make sure that the url string is null terminated before
	       printing it to the debug */

	    /* Copy the url form the pre-allocated buffer */
	    msg.nfy.nfy_ft_info.info.data.http_url.url = p_ft_info->data.http_url.url;

	    /* Validate the the url has null termination tag */
	    msg.nfy.nfy_ft_info.info.data.http_url.url[MS_MAX_HTTP_URL_LEN-1] = '\0';
		XDEBUG_TRACE1_5("xcon=%d, status=%s, info_type=%s, "
			    "url_given:[%s], msg:[%s].",
			    msg.xcon,
			    MS_COMMON::StatusToString(msg.status),
			    FileTransferInfoRequestTypeToString(
				msg.nfy.nfy_ft_info.info.type),
			    p_ft_info->data.http_url.url,
			    msg.nfy.nfy_ft_info.info.data.http_url.url);
	    break;

	case MS_FILE_TRANSFER_INFO_TYPE_INVALID:
	case MS_FILE_TRANSFER_INFO_TYPE_LAST:
	    msg.status = MS_STATUS_ERROR;
	    MS_ASSERT_ZERO("info type not supported");
	    break;
    }

XDEBUG_EXIT_POINT:

#endif /* ENABLE_FT */

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyPmtProcessingComplete(_in_ XCONNECTION   xcon,
					  _in_ MS_STATUS     status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyPmtProcessingComplete");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag    = E_MS_NFY_PMT_PROCESSING;
    msg.xcon   = xcon;
    msg.status = status;
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

void MS_MOR::SendNfyRecordingPmtBlobReady(_in_ XCONNECTION   xcon,
					  _in_ MS_STATUS     status)
/*!<
  \Description: nfy the client that a recording omt blob is ready
  \Parameters:
  \- xcon : Xcon associated with the item
  \- status :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyRecordingPmtBlobReady");
    NFY_MSG   msg;

    XDEBUG_TRACE1_2("xcon = %lu, status = %d",
		    xcon,
		    status);

    /* send message to frontend thread */
    msg.tag = E_MS_NFY_RECORDING_PMT_BLOB_READY;
    msg.xcon = xcon;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyMulticast(_in_ XCONNECTION           xcon,
			      _in_ MS_STATUS             status,
			      _in_ MS_MULTICAST_REQUEST* p_request)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyMulticast");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag    = E_MS_NFY_MULTICAST_UPDATED;
    msg.xcon   = xcon;
    msg.status = status;
    msg.nfy.nfy_multicast.p_request = p_request;
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}



/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyTriggerRefreshStream(_in_ XCONNECTION            xcon,
                                                    _in_ MS_COMPONENT_TYPE      comp_type,
                                                    _in_ MS_STATUS              status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyTriggerRefreshStream");
    NFY_MSG   msg;

    msg.tag = E_MS_NFY_REFRESH_STREAM;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_refresh_stream.comp_type = comp_type;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::APIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: This function runs on the event_mgr callback, and passes user
  requests down to the items.
  \Parameters:
  \- nfy_data  :  data specific for each request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("APIEventMgrCallback");
    MS_REQUEST  *p_req = NULL;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(MS_REQUEST));

    p_req = (MS_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;

    switch (p_req->tag)
    {
	case E_MS_REQ_OPEN_ITEM:
	    HandleOpenItem(&(p_req->params.open_item));
	    break;

	case E_MS_REQ_PREPARE_ITEM:
	    HandlePrepareItem(&(p_req->params.prepare_item));
	    break;

	case E_MS_REQ_GET_INFO:
	    HandleGetInfo(&p_req->params.get_info);
	    break;

	case E_MS_REQ_CLOSE_ITEM:
	    HandleCloseItem(&p_req->params.close_item);
	    break;

	case E_MS_REQ_ITEM_CONFIG_COMPONENT:
	    HandleItemConfigComponent(&p_req->params.item_config_component);
	    break;

	case E_MS_REQ_ITEM_CONTROL_COMPONENT:
	    HandleItemControlComponent(&p_req->params.item_control_component);
	    break;

	case E_MS_REQ_RUN_ITEM:
	    HandleRunItem(&p_req->params.run_item);
	    break;

	case E_MS_REQ_STOP_ITEM:
	    HandleStopItem(&p_req->params.stop_item);
	    break;

	case E_MS_REQ_FREE_ITEM:
	    HandleFreeItem(&p_req->params.free_item);
	    break;

	case E_MS_REQ_SET_SPEED:
	    HandleSetSpeed(&p_req->params.set_speed);
	    break;

	case E_MS_REQ_GET_SPEED:
	    HandleGetSpeed(&p_req->params.get_speed);
	    break;

	case E_MS_REQ_SET_POSITION:
	    HandleSetPosition(&p_req->params.set_pos);
	    break;

	case E_MS_REQ_GET_POSITION:
	    HandleGetPosition(&p_req->params.get_pos);
	    break;

    case E_MS_REQ_GET_DASH_SEG_TIME:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
        HandleGetDashSegTime(&p_req->params.get_dash_seg_timeline);
#endif
	    break;

    case E_MS_REQ_GET_DIAGNOSTIC_INFO:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
        HandleGetDiagnosticsInfo(&p_req->params.get_diagnostic_info);
#endif
        break;

	case E_MS_REQ_SET_NEW_PERIOD_STREAM_PIDS:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    HandleSetNewPeriodStreamPids(&p_req->params.new_period_stream_pids);
#endif
	    break;

	case E_MS_REQ_GET_DURATION:
	    HandleGetDuration(&p_req->params.get_dur);
	    break;

	case E_MS_REQ_SET_BITRATE:
	    HandleSetBitRate(&p_req->params.set_bitrate);
	    break;

	case E_MS_REQ_GET_BITRATE:
	    HandleGetBitRate(&p_req->params.get_bitrate);
	    break;

	case E_MS_REQ_SAVE_PRIVATE_DATA:
	    HandleSavePrivateData(&p_req->params.save_pdata);
	    break;
	case E_MS_REQ_ADD_PMT_TO_STREAM:
	    HandleAddPmtToRecordedFile(&p_req->params.add_pmt);
	    break;

	case E_MS_REQ_ADVANCE_FRAMES:
	    HandleAdvanceFrames(&p_req->params.advance_frames);
	    break;

	case E_MS_REQ_START_MONITOR:
	    HandleStartMonitor(&p_req->params.monitor);
	    break;

	case E_MS_REQ_STOP_MONITOR:
	    HandleStopMonitor(&p_req->params.monitor);
	    break;

	case E_MS_REQ_GET_FILE_TRANSFER_INFO:
	    HandleGetFileTransferInfo(&p_req->params.ft_info);
	    break;
	case E_MS_REQ_HTTP_GET_REQUEST:
#ifdef ENABLE_STREAM_TO_NETWORK
	    HandleHttpRequestCallback(&p_req->params.http_get_request.socket_fd,
				      &p_req->params.http_get_request.http_server_conn);
#endif /*ENABLE_STREAM_TO_NETWORK*/
	    break;

	case E_MS_REQ_PMT_PROCESSINS_DONE:
	    HandlePmtProcessingComplete(&p_req->params.pmt_processing_done);
	    break;

	case E_MS_REQ_UPDATE_MULTICAST:
	    HandleUpdateMulticast(&p_req->params.update_multicast);
	    break;

    case E_MS_REQ_SWITCH_POINT_DEF:
#ifdef ENABLE_DYNAMIC
        HandleSwitchPointDef(&(p_req->params.switch_point_def));
#endif
        break ;
    case E_MS_REQ_CANCEL_SWITCH_POINT_DEF:
#ifdef ENABLE_DYNAMIC
        HandleCancelSwitchPointDef(p_req->h_media_connection,
                                   p_req->params.cancel_switch_point_def.from_playlist_entry_id,
                                   p_req->params.cancel_switch_point_def.to_playlist_entry_id);
#endif
    break;
    case E_MS_REQ_SUBSTITUION_RESET:
#ifdef ENABLE_DYNAMIC
        HandleSubstitutionReset(p_req->params.substitution_reset.main_asset);
#endif
        break;
    case E_MS_REQ_HALT:
#ifdef ENABLE_DYNAMIC
        HandleHalt(p_req->h_media_connection,
                   p_req->params.halt.halt_callback,
                   &p_req->params.halt.item_params,
                   p_req->params.halt.p_private_data);
#endif
        break;
    case E_MS_REQ_RESUME:
#ifdef ENABLE_DYNAMIC
        HandleResume(p_req->h_media_connection, &p_req->params.resume.item_params);
#endif
        break;
    case E_MS_REQ_IS_SWITCH_POINT_DEF_TOO_LATE:
#ifdef ENABLE_DYNAMIC
            HandleIsSwitchPointDefTooLate(p_req->h_media_connection,
                  p_req->params.is_switch_point_def_too_late.from_playlist_entry_id,
                  p_req->params.is_switch_point_def_too_late.to_playlist_entry_id,
                  p_req->params.is_switch_point_def_too_late.shrec_msec_position,
                  p_req->params.is_switch_point_def_too_late.shrec_packet_number,
                  p_req->params.is_switch_point_def_too_late.callback);
#endif
        break;
    case E_MS_REQ_SET_START_LIVE_IN_SUBST_PARAMS:
#ifdef ENABLE_DYNAMIC
            HandleSetStartLiveInSubstParams(p_req->h_media_connection,
                    p_req->params.set_start_live_params.starting_subst_entry_id,
                    p_req->params.set_start_live_params.is_start_subst_offset_valid,
                    p_req->params.set_start_live_params.shrec_msec_position);
#endif
        break;
	case E_MS_REQ_HORIZONTAL_CLIENT_HTTP_GET:
#ifdef ENABLE_STREAM_TO_NETWORK
	    HandleHorizontalClientHttpRequestCallback(&p_req->params.http_get_request.socket_fd,
						 &p_req->params.http_get_request.http_server_conn);
#endif /* ENABLE_STREAM_TO_NETWORK */
		break;
	case E_MS_REQ_SET_PAT_PMT:
	    HandleSetContentPATandPMT(p_req->params.transcoding_pat_pmt.xconnection);
	  break;
    case E_MS_REQ_NOTIFY_CLIENT_REQ_STATUS:
#ifdef ENABLE_STREAM_TO_NETWORK
		HandleNetworkClientReqStatus(p_req->params.client_req_status.cookie, p_req->params.client_req_status.status);
#endif
		break;
	case E_MS_REQ_NOTIFY_CLIENT_XCON_STATUS:
#ifdef ENABLE_STREAM_TO_NETWORK
		HandleNetworkClientXconStatus(p_req->params.client_xcon_status.xcon, p_req->params.client_xcon_status.status);
#endif
		break;
       case E_MS_REQ_SEND_APP_INFO:
#ifdef ENABLE_STREAM_TO_NETWORK
	   HandleSendAppInfo(&p_req->params.cd_app_info);
#endif
		break;
	   case E_MS_REQ_TYPE_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER:
#ifdef ENABLE_TRANSCODING
        HandleRegisterTranscoderOutputTimingHandler(p_req->params.tx_output_timing_reg_handler_info.xcon, p_req->params.tx_output_timing_reg_handler_info.listener_func);
#endif
		break;
		case E_MS_REQ_TYPE_UNREGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER:
#ifdef ENABLE_TRANSCODING
        HandleUnregisterTranscoderOutputTimingHandler(p_req->params.tx_output_timing_reg_handler_info.xcon);
#endif
	   break;
	case E_MS_REQ_NOTIFY_SET_BOUNDARY:
		HandleSetBoundary(&(p_req->params.set_boundary_info));
		break;
    case E_MS_REQ_SEND_GROWING_STATUS:
#ifdef ENABLE_STREAM_TO_NETWORK
        HandleSetGrowingStatus(&(p_req->params.cd_growing_status));
#endif
        break;
    case E_MS_REQ_TRIGGER_REFRESH_STREAM:
        XDEBUG_TRACE1_0("E_MS_REQ_TRIGGER_REFRESH_STREAM - HandleTriggerRefreshStream");
        HandleTriggerRefreshStream(&p_req->params.refresh_stream_params);
        break;

	case E_MS_REQ_TAG_INVALID:
	case E_MS_REQ_TAG_LAST:
	    MS_ASSERT_ZERO("unrecognized request");
	    break;
    }
}

#ifdef ENABLE_DYNAMIC
/*!<
  \Description: This function runs on the frontend server callback, and passes MS
  requests up to the client.
  \Parameters:
  \- nfy_data  :  data specific for each request
  \*---------------------------------------------------------------------------*/
void MS_MOR::APIFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("APIFrontEndCallback");

    MS_MSG  *p_req = NULL;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_FRONTEND_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
          sizeof(MS_MSG));

    p_req = (MS_MSG*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_req->type >= E_MS_MSG_TYPE_INVALID) &&
          (p_req->type <= E_MS_MSG_TYPE_LAST));

    switch (p_req->type)
    {
        case E_MS_MSG_TYPE_NFY_HALTED:
        XDEBUG_TRACE1_3("-MS_API- Halted Notify: "
                "h_media_connection=%d, status=%x, p_private_data=0x%x",
                p_req->h_media_connection,
                p_req->u.nfy_halted.status,
                p_req->u.nfy_halted.p_private_data);
        p_req->u.nfy_halted.halt_callback(p_req->h_media_connection,p_req->u.nfy_halted.status,p_req->u.nfy_halted.p_private_data);
        break;
    case E_MS_MSG_TYPE_NFY_IS_SWITCH_POINT_DEF_TOO_LATE:
            MS_ASSERT(NULL!=p_req->u.nfy_is_switch_point_def_too_late.callback);

            if (NULL != p_req->u.nfy_is_switch_point_def_too_late.callback)
            {
                XDEBUG_TRACE1_4("-MS_API- is switch point def too late notify: "
                                "from_playlist_entry_id=%d, to_playlist_entry_id=%d, speed=%d, is_valid=%d",
                                p_req->u.nfy_is_switch_point_def_too_late.from_playlist_entry_id_too_late,
                                p_req->u.nfy_is_switch_point_def_too_late.to_playlist_entry_id_too_late,
                                p_req->u.nfy_is_switch_point_def_too_late.speed,
                                p_req->u.nfy_is_switch_point_def_too_late.is_valid);
                p_req->u.nfy_is_switch_point_def_too_late.callback(p_req->h_media_connection,
                                                                   p_req->u.nfy_is_switch_point_def_too_late.status,
                                                                   p_req->u.nfy_is_switch_point_def_too_late.from_playlist_entry_id_too_late,
                                                                   p_req->u.nfy_is_switch_point_def_too_late.to_playlist_entry_id_too_late,
                                                                   p_req->u.nfy_is_switch_point_def_too_late.speed,
                                                                   p_req->u.nfy_is_switch_point_def_too_late.is_valid);
            }
        break;
    }

    return;
}
#endif /*ENABLE_DYNAMIC*/

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleOpenItem(_in_ MS_REQ_OPEN_ITEM *p_open_item)
/*!<
  \Description: open the item
  \Parameters:
  \- p_open_item: pointer to open_item request
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenItem");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_PARAMS *p_item_params = NULL;
    SESSION *p_session = NULL;
    SESSION_PROPERTY session_property;
    ITEM *p_item = NULL;
    p_item_params = &p_open_item->item_param;
#ifdef ENABLE_DYNAMIC
    SPLICER     *p_splicer = NULL;

    if ((MS_XCON_TYPE_LOCAL_LIVE == p_open_item->xcon_type) ||
    (MS_XCON_TYPE_LOCAL_PLAYBACK == p_open_item->xcon_type))
    {
        if (p_item_params->is_substitution == XTRUE)
        {
            /* Open a splicer */
            p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item_params->source.file_source.reuse_xconn);

            if (p_splicer == XNULL)
            {
                MS_ASSERT_ZERO("splicer with that xcon does not exists");
                XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
            }
            ms_status = p_splicer->AddItem(p_open_item->xcon, p_item_params, SplicerEventCallback);
            MS_XERR_AB(MS_STATUS_OK == ms_status);
        }
        else
        {
            ms_status = SPLICER_MGR::NewSplicer(&p_splicer);
            MS_XERR_AB(MS_STATUS_OK == ms_status);

            if (MS_XCON_TYPE_LOCAL_LIVE == p_open_item->xcon_type)
            {
                ITEM_PARAMS item_params_live ;
                ITEM_ACTION_LIST     action_list ; /* the action list is needed in case that we want to start the live */

                new (p_splicer) SPLICER(p_open_item->xcon, p_open_item->xcon_type, p_item_params, SplicerLiveEventCallback, HandleSpliceEventsNotification);

                action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE ;
                action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE ;

                item_params_live.params_bit_mask = 0 ;

                p_splicer->ItemDoActionList(
                    p_open_item->xcon,
                    &action_list,
                    &item_params_live,
                    StartRunLiveCallback);
            }
            else
            {
                new(p_splicer) SPLICER(p_open_item->xcon, p_open_item->xcon_type, p_item_params, SplicerEventCallback, HandleSpliceEventsNotification);
            }
        }
    }
    else
    {
#endif /* ENABLE_DYNAMIC*/
        if ((MS_XCON_TYPE_LIVE_TO_NET == p_open_item->xcon_type) || (MS_XCON_TYPE_LOCAL_RECORD == p_open_item->xcon_type) ||
            (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == p_open_item->xcon_type))
        {

#ifdef ENABLE_REMUX_SHARING
            char remux_dev[NDS_MAX_DEV_LENGTH];

            memset(remux_dev, 0, NDS_MAX_DEV_LENGTH);
            /*look for the session of the given remux [which is found in the source param]  */
            session_property.type = E_SESSION_PROPERTY_TYPE_INPUT_DEVICE_NAME;
            strncpy(remux_dev, p_open_item->item_param.source.file_source.p_file_name, NDS_MAX_DEV_LENGTH);
            remux_dev[NDS_MAX_DEV_LENGTH -1] = 0;
            session_property.u.input_device_name = remux_dev;
            p_session = SESSION_MGR::GetSessionByProperty(&session_property);
#else /*ENABLE_REMUX_SHARING*/
            session_property.type = E_SESSION_PROPERTY_TYPE_INPUT_DEVICE_NAME;
            session_property.u.input_device_name = "";
#endif /*ENABLE_REMUX_SHARING*/

            XDEBUG_TRACE1_0("live or record Xcon - constructing item through session");

            /* the pointer we got is null than we need to create a new session*/
            if(p_session == NULL)
            {
                XDEBUG_TRACE1_1("a session with remux name = %s was not found - creating new session with this remux name",session_property.u.input_device_name);
                ms_status = SESSION_MGR::NewSession(session_property.u.input_device_name,E_SESSION_PROPERTY_TYPE_INPUT_DEVICE_NAME,&p_session);
                MS_XERR_AB(ms_status == MS_STATUS_OK);
            }
            else
            {
                XDEBUG_TRACE1_1("a session with remux name = %s was found ",session_property.u.input_device_name);
            }
            MS_ASSERT(p_session != NULL);
            p_session->CreateItem(p_open_item->xcon,
                                  p_open_item->xcon_type,
                                  p_item_params,
                                  ItemEventCallback);
        }
        else
        {
            p_item = ITEM_MGR::GetItemByXcon(p_open_item->xcon);
            if (p_item == NULL) /* item doesn't exist */
            {
                /* allocate new item */
                ms_status = ITEM_MGR::NewItem(&p_item);
                MS_XERR_AB(ms_status == MS_STATUS_OK);

                /* constuct the newly allocated Item */
                p_item = new(p_item) ITEM(
                                    p_open_item->xcon,
                                    p_open_item->xcon_type,
                                    p_item_params,
                                    ItemEventCallback);
                MS_XERR_AB(ms_status == MS_STATUS_OK);
            }
            else
            {
                MS_ASSERT_ZERO("item with that xcon already exists");
                XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
            }
        }
#ifdef ENABLE_DYNAMIC
    }
#endif
XDEBUG_EXIT_POINT:
    if (ms_status == MS_STATUS_OK)
    {
    SendNfyState(p_open_item->xcon,
             ms_status,
             MS_ITEM_OPENED);
    }
    else
    {
    SendNfyState(p_open_item->xcon,
             ms_status,
             MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandlePrepareItem(_in_ MS_REQ_PREPARE_ITEM *p_prepare_item)
/*!<
  \Description: prepare the item
  \Parameters:
  \- p_prepare_item: pointer to prepare_item request
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareItem");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS *p_item_params = NULL;
    SESSION	*p_session = NULL;

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	ITEM_VARIABLE item_var;
#endif
    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_prepare_item->xcon);
    ITEM_VARIABLE      item_var_horizontal_client;


    p_item_params = &p_prepare_item->item_param;
    memset(&action_list, 0,sizeof(ITEM_ACTION_LIST));

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	if(p_prepare_item->level == 1)
	{

#ifdef ENABLE_STREAM_TO_NETWORK
		/* 1. Update associated net requests only for horizontal clients.
		   2. If any HEAD request was received before xconnection was opended, then store it's params in item . */
		UpdateNetRequestsForProcessing(p_item, p_item_params);
#endif  /* ENABLE_STREAM_TO_NETWORK */
	    switch (p_item->GetXconType())
	    {
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY |
				E_ITEM_LOCAL_PB_ACT_PREPARE_MDI;
		    break;
		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY;
		    break;
		case MS_XCON_TYPE_UDP_CLIENT:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC |
			(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV;
		    break;
		case MS_XCON_TYPE_UDP_TO_DEMUX:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV;
		    break;
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_DTT_ACT_PREAPRE;
		    break;
        case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
            action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_MDI |
            (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_PLAY_TO_NET;
           break;
		case MS_XCON_TYPE_PLAYBACK_TO_CD:
		    action_list.actions_bit_map = (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_MDI | E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_PLAY_TO_NET;
		    break;
		case MS_XCON_TYPE_LIVE_TO_NET:
		    action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY;
		    break;
		case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
		    action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_PREPARE_TO_STREAM;
		    break;
		case MS_XCON_TYPE_CLIENT_VOD:
		    action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS;
		    break;
		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD;
		    break;
		case MS_XCON_TYPE_LOCAL_RECORD:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD;
		    break;
		case MS_XCON_TYPE_DISK_COPY:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_DISK_COPY_ACT_PREPARE_TO_COPY;
		    break;
		case MS_XCON_TYPE_FILE_TRANSFER:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_FILE_TRANSFER_ACT_PREPARE_TO_COPY;
		    break;
		case MS_XCON_TYPE_TRANSFER_TO_NET:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_PREPARE_MDI;

			/* if a HEAD request was received before this, UpdateNetRequestsForProcessing() will set the socket fd on the "Cmd" socket.
			   So, here, I update the action list to include head request action. */
			if (p_item_params->net_descriptors.net_params_bit_mask &
				(uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO)
			{
				action_list.actions_bit_map |= (uint32_t) E_ITEM_TRANSFER_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST;
			}

		    break;
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY;
		    break;
		case MS_XCON_TYPE_SERVER_EXPORT:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT;
		break;
		case MS_XCON_TYPE_PLAY_USER_CONTENT:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT |
			(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING |
			(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS;
		    break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:

		    /*Set initial position and speed. */
		    p_item_params->pos.type = MS_POSITION_TYPE_BY_TIME;
		    XI64SetLong(&p_item_params->pos.time_pos,0,0);
		    p_item_params->pos.from_where = MS_REF_POINT_START;
		    p_item_params->params_bit_mask |=(uint32_t) E_ITEM_PARAM_TYPE_POSITION;
		    p_item_params->speed = 1000;
		    p_item_params->params_bit_mask|= (uint32_t) E_ITEM_PARAM_TYPE_SPEED;

			action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI |
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING |
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY;


			/* if a HEAD request was received before this, UpdateNetRequestsForProcessing() will set the socket fd on the "Cmd" socket.
			   So, here, I update the action list to include head request action. */
			/* searchforthis: Check that the action list is in correct order and xocnn is correct state. */
			if (p_item_params->net_descriptors.net_params_bit_mask &
				(uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO)
			{
				action_list.actions_bit_map |= (uint32_t) E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST;
			}


			break;
		case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		    /*Set initial position and speed. */
		    if(!(p_item_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION))
		    {
			/* Set intial position as BOF, if it has not been set by the client
			It will be set by the client in case of append */
			p_item_params->pos.type = MS_POSITION_TYPE_BY_TIME;
			XI64SetLong(&p_item_params->pos.time_pos,0,0);
			p_item_params->pos.from_where = MS_REF_POINT_START;
			p_item_params->params_bit_mask |=(uint32_t) E_ITEM_PARAM_TYPE_POSITION;
		    }
		    p_item_params->speed = 1000;
		    p_item_params->params_bit_mask|= (uint32_t) E_ITEM_PARAM_TYPE_SPEED;

		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_MDI |
			(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_TRANSCODING |
			(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_TO_PLAY |
			(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_TO_RECORD;
		    break;
		/*Tarun: added support for smooth streaming vod*/
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
			action_list.actions_bit_map =
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE |
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_BUFFERING;
#if defined (DRM_MS_PLAYREADY)

		    /* if there was a drm license identifier on the ext_info then we need to also prepare DRM*/
		    if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
		    {
			XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");

			action_list.actions_bit_map |= (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM;
		    }
#endif /* DRM_MS_PLAYREADY */
			break;

                case MS_XCON_TYPE_LOCAL_LIVE:
                    MS_ASSERT_ZERO("Not implemented");
                    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		    break;

		case MS_XCON_TYPE_USB_CAM_LIVE:
#ifdef MS_ENABLE_USB_CAM_LIVE
		    action_list.actions_bit_map = (uint32_t)E_ITEM_USB_CAM_LIVE_ACT_PREPARE;
#endif /* MS_ENABLE_USB_CAM_LIVE */
		    break;

		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid xcon type");
		    break;

		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_CLIENT_IMPORT:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		    MS_ASSERT_ZERO("Not implemented");
		    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		    break;

	    }
#ifdef ENABLE_DYNAMIC
	    if ((p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
                (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_LIVE))
	    {
		SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_prepare_item->xcon);
		if (p_splicer == NULL)
		{
		    MS_ASSERT_ZERO("splicer with that xcon does not exists");
		    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		}
		p_splicer->ItemDoActionList(p_prepare_item->xcon,&action_list,p_item_params,SplicerPreparedCallback );
	    }
	    else
	    {
#endif
    if ((MS_XCON_TYPE_LIVE_TO_NET == p_item->GetXconType()) ||
        (MS_XCON_TYPE_LOCAL_RECORD == p_item->GetXconType()) ||
        (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == p_item->GetXconType()))
	{
		p_session = SESSION_MGR::GetSessionByXcon(p_prepare_item->xcon);
		if(p_session == NULL)
		{
		    MS_ASSERT_ZERO("a session for this xcon was not found");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		p_session->DoActionList(p_prepare_item->xcon,
					&action_list,
					p_item_params,
					ItemPrepared);
	}
	else
	{
		p_item->DoActionList(&action_list, p_item_params, ItemPrepared);
	}
#ifdef ENABLE_DYNAMIC
	    }
#endif

	}
	else if(p_prepare_item->level == 2)
	{
	    switch (p_item->GetXconType())
	    {
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
            action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT |
                (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE |
                (uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING;

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
            /* if there was a drm license identifier on the ext_info then we need to also prepare DRM*/
            if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
            {
                XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
                action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM;
            }
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/

#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
            /* If clear key support is enabled in the build, then perform undo action.
               There is no license ID in clear key encryption, so we've to check .  */
            if(!(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER))
            {
                XDEBUG_TRACE1_0("there no DRM license ID, but clearkey support is enabled in the build, so preparing for clearkey decryption.");
                action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM;
            }
#endif /*MS_ENABLE_HLS_CLEARKEY_DRM*/
		    break;
		case MS_XCON_TYPE_TRANSFER_TO_NET:
			action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_PREPARE_TRANSFER_TO_NET;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		    /* if there was a drm license identifier on the ext_info then we need to also prepare DRM*/
		    if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
		    {
			XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
			action_list.actions_bit_map |= (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_PREPARE_DRM;
		    }
		    else
		    {
			XDEBUG_TRACE1_0("there was NO drm license_identifier so we are moving the DRM filters to pass thru mode");
			action_list.actions_bit_map |= (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_SET_NO_ENCRYPTION;
		    }
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
		    break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
#ifdef ENABLE_TRANSCODING
		    if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
		    {
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
				action_list.actions_bit_map |=
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM |
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_DRM_BUFFERS ;
			}
		    else
		      {
			XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
			action_list.actions_bit_map |= E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_NO_ENCRYPTION;
		      }
#endif /*ENABLE_TRANSCODING*/
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
			break;
		case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		    action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_MMAP_CHUNK_INPUT;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
#ifdef ENABLE_TRANSCODING
		    if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
		    {
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the actio list");
				action_list.actions_bit_map |=
					(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_DRM |
					(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_SET_DRM_BUFFERS;
		    }
		    else
			{
				XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
				action_list.actions_bit_map |= E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_NO_ENCRYPTION;
			}

#endif /*ENABLE_TRANSCODING*/
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
		    break;
		case MS_XCON_TYPE_LIVE_TO_NET:
#ifdef ENABLE_STREAM_TO_NETWORK
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
			 if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
		    {
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
				action_list.actions_bit_map |= (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_DRM;
		    }
		    else
		    {
				XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
				action_list.actions_bit_map |= (uint32_t)E_ITEM_LIVE_TO_NET_ACT_SET_NO_ENCRYPTION;
			}
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
#endif /*ENABLE_STREAM_TO_NETWORK*/
	  break;
       case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
#ifdef ENABLE_STREAM_TO_NETWORK
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
           if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
           {
               XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
               action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_BUFFERING |
               (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_DRM |
               (uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING;
           }
           else
           {
               XDEBUG_TRACE1_0("there was no drm license_identifier so we are putting DRM filter into pass thru mode");
                action_list.actions_bit_map =(uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_BUFFERING |
                (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_NO_ENCRYPTION |
                (uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING;
           }
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
#endif /*ENABLE_STREAM_TO_NETWORK*/
              break;
		   case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
#ifdef ENABLE_STREAM_TO_NETWORK
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA

	    if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
	    {
		XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
		action_list.actions_bit_map |= (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_PREPARE_DRM;
	    }
	    else
	    {
		XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
		action_list.actions_bit_map |= (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_SET_NO_ENCRYPTION;
	    }
#endif/* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
#endif /*ENABLE_LIVE_STREAMING_PASSTHROUGH_CD*/
	       break;
		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
#ifdef ENABLE_STREAM_FROM_NETWORK
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
			if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
			{
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
				action_list.actions_bit_map |= (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM;
			}
			else

			{
				XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
				action_list.actions_bit_map |= E_ITEM_STREAM_FROM_NET_ACT_SET_NO_ENCRYPTION;
			}
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
#endif /*ENABLE_STREAM_FROM_NETWORK*/
	       break;
		case MS_XCON_TYPE_LOCAL_RECORD:
#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB) && defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
			if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
			{
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
				action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_DRM;
			}
			else

			{
				XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
				action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_SET_NO_ENCRYPTION;
			}
#else
			MS_ASSERT_ZERO("prepare level 2 is not supported for this xcon type");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif/*MS_ENABLE_EVOLUTION_DRM_RECORD_PB && MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
			break;
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB) && defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
			if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
			{
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
				action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_DRM;
			}
			else
			{
				XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
				action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_NO_ENCRYPTION;
			}
#else
			MS_ASSERT_ZERO("prepare level 2 is not supported for this xcon type");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif/*MS_ENABLE_EVOLUTION_DRM_RECORD_PB && MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
			break;

		case MS_XCON_TYPE_PLAYBACK_TO_CD:
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
			if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
			{
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
				action_list.actions_bit_map = (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_DRM| (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_BUFFERING|
                                                                        (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_START_BUFFERING |  (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_SET_DRM_BUFFERS;
			}
			else
			{
				XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
                            action_list.actions_bit_map = (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_SET_NO_ENCRYPTION| (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_BUFFERING|
                                                                        (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_START_BUFFERING;
			}
#endif
		    break;

		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_PLAY_USER_CONTENT:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_CLIENT_IMPORT:
		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		case MS_XCON_TYPE_UDP_TO_DEMUX:
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_USB_CAM_LIVE:
		    MS_ASSERT_ZERO("prepare level 2 is not supported for this xcon type");
		    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		    break;
		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid xcon type");
		    break;
	    }
         if ((MS_XCON_TYPE_LIVE_TO_NET == p_item->GetXconType()) ||
             (MS_XCON_TYPE_LOCAL_RECORD == p_item->GetXconType()) ||
             (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == p_item->GetXconType()))
		{
			p_session = SESSION_MGR::GetSessionByXcon(p_prepare_item->xcon);
			if(p_session == NULL)
			{
			    MS_ASSERT_ZERO("a session for this xcon was not found");
			    XERR_RAISE(ms_status, MS_STATUS_ERROR);
			}
			p_session->DoActionList(p_prepare_item->xcon,
						&action_list,
						p_item_params,
						ItemPreparedLevel2);
		}
		else

		{
#if ((defined(ENABLE_STREAM_FROM_NETWORK)|| defined(ENABLE_STREAM_TO_NETWORK))&& !defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA))
	if((p_item->GetXconType() == MS_XCON_TYPE_STREAM_FROM_NETWORK) ||
		(p_item->GetXconType() == MS_XCON_TYPE_LIVE_TO_NET))
	{
		SendNfyState(p_item->GetXconnection(),
				 MS_STATUS_OK,
				MS_ITEM_PREPARED_LEVEL_2);
	}
#else
	    p_item->DoActionList(&action_list, p_item_params, ItemPreparedLevel2);
#endif
		}
	}/*else if(p_prepare_item->level == 2)*/
	else if(p_prepare_item->level == 3)
	{
		switch (p_item->GetXconType())
	    {
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
			action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT|
				(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
		if(item_var.u.drm_identifier.license_identifier_len != 0)
		  {
			  XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the set drm buffers action ");
			 action_list.actions_bit_map |=	 (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_DRM_BUFFERS;
		  }
		else
		  {
			  XDEBUG_TRACE1_0("No Drm license identifier. Ignoring Set drm activity");
		  }
#endif
					   break;
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_LOCAL_RECORD:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
        	case MS_XCON_TYPE_PLAYBACK_TO_CD:
		case MS_XCON_TYPE_LIVE_TO_NET:
		case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_CLIENT_IMPORT:
		case MS_XCON_TYPE_PLAY_USER_CONTENT:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		case MS_XCON_TYPE_UDP_TO_DEMUX:
		case MS_XCON_TYPE_TRANSFER_TO_NET:
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("prepare level 3 is not supported for this xcon type");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
			break;
		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid xcon type");
		    break;
		}

		p_item->DoActionList(&action_list, p_item_params, ItemPreparedLevel3);
	}
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("prepare item failed");
	/* TODO: Is it ok that we enter error state?
	   shouldn't we just return prepare error */
	SendNfyState(p_prepare_item->xcon,
			  ms_status,
			  MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetInfo(_in_ MS_REQ_GET_INFO *p_get_info)
/*!<
  \Description: get_info the item
  \Parameters:
  \- p_get_info: pointer to get_info request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetInfo");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_info->xcon);
    if (p_item != NULL)
    {
	/* get the packet size and the encoding from MDI and return
	   it to the caller */
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_INFO;
	p_item->DoActionList(&action_list, NULL, ItemInfoReady);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get info failed");
	SendNfyXConInfo(p_get_info->xcon, ms_status, (unsigned char)0);
    }
}
/* Milindam: Thoughts on the design: Why not just store all of the actions that were done at various prepare levels,
   one by one, and undo them? This is very straightforward to do, if there's duplication of logic between this function and
   the prepare levels. I will simply query the actions that have been done at the prepare levels and undo them;
   instead of having to decide here what needs to be undone. Alternatively, we can have
   a single function called "buildrunstopactionlist" which returns the action list to be done or undone, if the actions are common. */

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleCloseItem(_in_ MS_REQ_CLOSE_ITEM *p_close_item)
/*!<
  \Description: close the item
  \Parameters:
  \- p_close_item: pointer to close_item request
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCloseItem");

    MS_STATUS        ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    bool		should_undo_action_list = true;
	uint32_t item_state_bitmask = 0;
    SESSION *p_session = NULL;

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
    ITEM_VARIABLE item_var;
#endif


    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_close_item->xcon);
	if (p_item != NULL)
	{
		item_state_bitmask = p_item->GetItemStateBitMask();
		XDEBUG_TRACE1_2("For xcon = %d item_state_bitmask is %#x", p_close_item->xcon, item_state_bitmask);
	}

    memset(&action_list, 0,sizeof(action_list));

    /* search for monitors on this xcon and close if found */
    RemoveAllMonitors(p_close_item->xcon, p_item);

#ifdef ENABLE_STREAM_TO_NETWORK
	/* If there are any requests then they're removed */
	CleanupNetRequests(p_item);
#endif

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
				    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY |
				    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_MDI ;
		if(item_state_bitmask & (1u << MS_ITEM_PREPARED_LEVEL_2))
		{
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
						action_list.actions_bit_map |=
										 (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_DRM;
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
		}

		break;

	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
			action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING|
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT|
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY ;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
			/* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
			p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
			if(item_var.u.drm_identifier.license_identifier_len != 0)
			{
				action_list.actions_bit_map |=
					(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM;
			}
#endif
		break;
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY;
		break;
	    case MS_XCON_TYPE_UDP_CLIENT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC;
		break;
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
		action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV;
		break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_DTT_ACT_PREAPRE;
		break;
		/*Currently The below code is not tested. All the tranisition will be tested in next sprint.Only Live to playback is tested.*/
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
#ifdef ENABLE_STREAM_TO_NETWORK
        action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_MDI |
        (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_PLAY_TO_NET |
        (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_BUFFERING |
        (uint32_t) E_ITEM_PB_TO_NET_ACT_START_BUFFERING;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
        /* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
        p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
        if(item_var.u.drm_identifier.license_identifier_len != 0)
        {
            action_list.actions_bit_map |= (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_DRM;
        }
        else
        {
            action_list.actions_bit_map |= (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_NO_ENCRYPTION;
        }
#endif
#endif
        break;
		case MS_XCON_TYPE_PLAYBACK_TO_CD:
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
			action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_MDI |(uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_PLAY_TO_NET | (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_BUFFERING
		        | (uint32_t) E_ITEM_PLAYBACK_TO_CD_ACT_START_BUFFERING;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	            p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
	            if(item_var.u.drm_identifier.license_identifier_len != 0)
	            {
	                action_list.actions_bit_map |=
                    (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PREPARE_DRM;
	                action_list.actions_bit_map |=
                    (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_SET_DRM_BUFFERS;
	            }
#endif
#endif
		break;
	    case MS_XCON_TYPE_LIVE_TO_NET:
			/* TODO: Think of handling the case where not all the prepare levels are called, but close item is called.
			   You can use a check like: if(item_state_bitmask & (1u << MS_ITEM_PREPARED_LEVEL_2)) */
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
			/* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
			p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
			if(item_var.u.drm_identifier.license_identifier_len != 0)
			{
				action_list.actions_bit_map |=
					(uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_DRM;
			}
#endif
		break;
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
		   action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_PREPARE_TO_STREAM;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
#ifdef ENABLE_LIVE_STREAMING_PASSTHROUGH_CD
	    /* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
	    p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
	    if(item_var.u.drm_identifier.license_identifier_len != 0)
	    {
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_PREPARE_DRM;
	    }
#endif /*ENABLE_LIVE_STREAMING_PASSTHROUGH_CD*/
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS;
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		should_undo_action_list = false;
		break;
	    case MS_XCON_TYPE_LOCAL_RECORD:
		action_list.actions_bit_map =	    E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD;
		if(item_state_bitmask & (1u << MS_ITEM_PREPARED_LEVEL_2))
		{
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
			p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
			if(item_var.u.drm_identifier.license_identifier_len != 0)
			{
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
				action_list.actions_bit_map |= (uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_DRM;
			}
			else
			{
				XDEBUG_TRACE1_0("there was NO drm license_identifier so we are putting DRM filter into pass thru mode");
				action_list.actions_bit_map |= (uint32_t)E_ITEM_LOCAL_REC_ACT_SET_NO_ENCRYPTION;
			}
#endif/*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
		}
		break;
	    case MS_XCON_TYPE_DISK_COPY:
		action_list.actions_bit_map =
		    E_ITEM_DISK_COPY_ACT_PREPARE_TO_COPY;
		break;
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.actions_bit_map =
		    E_ITEM_FILE_TRANSFER_ACT_PREPARE_TO_COPY |
		    E_ITEM_FILE_TRANSFER_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
		action_list.actions_bit_map =
		  E_ITEM_TRANSFER_TO_NET_ACT_PREPARE_MDI |
		  E_ITEM_TRANSFER_TO_NET_ACT_PREPARE_TRANSFER_TO_NET ;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		/* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
		p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
		if(item_var.u.drm_identifier.license_identifier_len != 0)
		{
		      action_list.actions_bit_map |= E_ITEM_TRANSFER_TO_NET_ACT_PREPARE_DRM;
		}
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:

            /* this is prepare-1 action */
            action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY;

            /*add these actions only if prepare level 2 was successfully done */
            if(item_state_bitmask & (1u << MS_ITEM_PREPARED_LEVEL_2))
            {
                action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING;
                action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE;
                action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT;

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
                /* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
                p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
                if(item_var.u.drm_identifier.license_identifier_len != 0)
                {
                    action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM;
                }
#endif
#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
                /* If clear key support is enabled in the build, then perform undo action.
                   There is no license ID in clear key encryption, so there's no check.  */
                action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM;
#endif /*MS_ENABLE_HLS_CLEARKEY_DRM*/
            }
		break;

	    case MS_XCON_TYPE_SERVER_EXPORT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING |
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS |
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT;
		break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			/* If Close item is called, by default do these actions because it's assumed that prepare-item level-1 was called. */
			action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI |
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING |
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY;

			/* If we went to 2nd preparation stage, then undo the second level actions also. */
			if(item_state_bitmask & (1u << MS_ITEM_PREPARED_LEVEL_2))
			{
				action_list.actions_bit_map |=
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT ;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
#ifdef ENABLE_TRANSCODING
				/* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
				p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
				if(item_var.u.drm_identifier.license_identifier_len != 0)
				{
					XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
					action_list.actions_bit_map |=      (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM | (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_DRM_BUFFERS;
				}
#endif /*ENABLE_TRANSCODING*/
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
			}
			break;

	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
			/* If Close item is called, by default do these actions because it's assumed that prepare-item level-1 was called. */
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_MDI |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_TRANSCODING |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_TO_PLAY |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_TO_RECORD;

		/* If we went to 2nd preparation stage, then undo the second level actions also. */
		if(item_state_bitmask & (1u << MS_ITEM_PREPARED_LEVEL_2))
		{
			action_list.actions_bit_map |=
				(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_MMAP_CHUNK_INPUT ;
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
#ifdef ENABLE_TRANSCODING
			/* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
			p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
			if(item_var.u.drm_identifier.license_identifier_len != 0)
			{
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the actio list");
				action_list.actions_bit_map |=
					(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_DRM |
					(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_SET_DRM_BUFFERS;
			}
#endif /*ENABLE_TRANSCODING*/
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
		}
		    break;
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		action_list.actions_bit_map =
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE |
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_BUFFERING;
#if defined (DRM_MS_PLAYREADY)

		/* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
		p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
		if(item_var.u.drm_identifier.license_identifier_len != 0)
		{
		    action_list.actions_bit_map |= (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM;
		}
#endif /*DRM_MS_PLAYREADY*/


		break;

	    case MS_XCON_TYPE_USB_CAM_LIVE:
#ifdef MS_ENABLE_USB_CAM_LIVE
		action_list.actions_bit_map = (uint32_t)E_ITEM_USB_CAM_LIVE_ACT_PREPARE;
#endif /* MS_ENABLE_USB_CAM_LIVE */
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;

            case MS_XCON_TYPE_LOCAL_LIVE:
            {
                MS_ASSERT_ZERO("Not implemented");
                XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
            }
                break;

	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}

	if(should_undo_action_list)
	{
#ifdef ENABLE_DYNAMIC

	SPLICER *p_splicer;
	if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	{
	    p_splicer = SPLICER_MGR::GetSplicerByXcon(p_close_item->xcon);
	    if (p_splicer == NULL)
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	    }
	    p_splicer->ItemUndoActionList(p_close_item->xcon,&action_list,SplicerClosedCallback);
	}
	else if(p_item->GetXconType() == MS_XCON_TYPE_LOCAL_LIVE)
	{
	    p_splicer = SPLICER_MGR::GetSplicerByXcon(p_close_item->xcon);
	    if (p_splicer == NULL)
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	    }

	    SplicerClosedCallback(p_splicer, p_close_item->xcon, &action_list, MS_STATUS_OK);

	}
	else
	{
#endif
        if ((MS_XCON_TYPE_LIVE_TO_NET == p_item->GetXconType()) ||
            (MS_XCON_TYPE_LOCAL_RECORD == p_item->GetXconType()) ||
            (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == p_item->GetXconType()))
        {
            p_session = SESSION_MGR::GetSessionByXcon(p_close_item->xcon);
            if(p_session == NULL)
            {
                MS_ASSERT_ZERO("a session for this xcon was not found");
                XERR_RAISE(ms_status, MS_STATUS_ERROR);
            }
            p_session->UndoActionList(p_close_item->xcon,
                                      &action_list,
                                      SessionClosed);
        }
        else
        {
            p_item->UndoActionList(&action_list, ItemClosed);
        }
#ifdef ENABLE_DYNAMIC
	}
#endif
    }
	else /*should_undo_action_list == flase  we anly need do destroy the item*/
	{
	    p_item->ITEM::~ITEM();
	    ms_status = ITEM_MGR::DeleteItem(p_item);
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	    SendNfyState(p_close_item->xcon, ms_status, MS_ITEM_CLOSED);
	}
    }
    else
    {
	XDEBUG_ERR1_0("close item failed,"
		      "can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("close item failed");
	SendNfyState(p_close_item->xcon,
			  ms_status,
			  MS_ITEM_ERROR);
    }
}
#ifdef ENABLE_STREAM_TO_NETWORK
/*---------------------------------------------------------------------------*/
void MS_MOR::CleanupNetRequests(_in_ ITEM           *p_item)
/*!<
  \Description: Remove associated net requests,if any, related to the specified xcon
  \Parameters:
  \- xcon : the xcon whose net requests should be deleted
  \- p_item : pointer to the relevant item (might be NULL on error cases).
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CleanupNetRequests");

    NET_REQUESTS_MGR* p_net_request_mgr;
	MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_client_entry = NULL;
    int net_request_index;
	MS_STATUS net_request_status = MS_STATUS_OK;
    bool is_pending_exists = false;
    int                          pending_socket_fd;
    HTTPSERVER_API_Connection_t  pending_http_server_conn;
	ITEM_VARIABLE      item_var_horizontal_client;
	MS_STATUS status_to_send = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;

	if (p_item != NULL)
	{
		p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();

		p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var_horizontal_client);
		if (item_var_horizontal_client.u.is_horizontal_client.value == true)
		{

			/* For horizontal clients: If there's any request in "pending" state
			   then it means: the xconnection didn't get to running state but it is being closed.
			   It also means that there's a bug in upper layers that they didn't send error status to MS to be sent as respnose to client.
			   In such a case MS will send defualt error response, "content gone".  */

			/*1. Get net request by xcon  */
			net_request_status = p_net_request_mgr->GetRequestByXcon(&p_client_entry, &net_request_index, p_item->GetXconnection());

			if (( MS_STATUS_OK == net_request_status) && (p_client_entry != NULL))
			{
				XDEBUG_TRACE1_3("An associated net request exists at index = %d. "
								"GET request state =%s, HEAD request state =%s",
								net_request_index,
								NET_REQUESTS_MGR::StateToString(p_client_entry->get_request.state),
								NET_REQUESTS_MGR::StateToString(p_client_entry->head_request.state));

				/* 2. now, check for pending request that was received while processing the previous request
				   i.e. 2nd seek before 1st seek completed or 1st seek before xcon running. */
				is_pending_exists = p_net_request_mgr->PopPendingGetRequestByXcon(p_item->GetXconnection(), &pending_socket_fd, &pending_http_server_conn);
				if (is_pending_exists)
				{
					XDEBUG_TRACE1_1("A pending request was found. socket fd = %d, Rejecting it with HTTP content gone status.",
									pending_socket_fd);
					HTTP_NET_LAYER::SendErrorAndClose(pending_http_server_conn, pending_socket_fd, status_to_send);
					p_client_entry->get_request.pending_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
				}

				/* 3. check if any GET request is in pending state (only open item was called)
				    OR in processing state (only prepare was called and no run / unsuccessful run) if yes, reject it. */
				if (((p_client_entry->get_request.state == E_NET_REQUEST_STATE_PENDING) ||
					 (p_client_entry->get_request.state == E_NET_REQUEST_STATE_PROCESSING))	&&
					(p_client_entry->get_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE))
				{
					/* first, assert and remind core and then reject request*/
					MS_ASSERT_ZERO("GET request in pending state and xcon getting closed! Sending default error resposnse! ");
					MS_ASSERT_ZERO("Probably CORE should have called error sending API. Sending default error resposnse! ");

					HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->get_request.http_conn_handle,
													  p_client_entry->get_request.socket_fd, status_to_send);

					p_client_entry->get_request.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;

					/* now handle an "old" get-request, if exists */
					if (p_client_entry->get_request.old_http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
					{
						XDEBUG_TRACE1_0("Also rejecting an old get request");
						HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->get_request.old_http_conn_handle,
														  p_client_entry->get_request.old_socket_fd, status_to_send);

						p_client_entry->get_request.old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
					}
				}
				/* 4. check if any HEAD request is pending - if yes, reject it.*/

				if ((p_client_entry->head_request.state == E_NET_REQUEST_STATE_PENDING) &&
					(p_client_entry->head_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE))
				{
					/* first, assert and remind core and then reject request*/
					MS_ASSERT_ZERO("HEAD request in pending state and xcon getting closed! Sending default error resposnse! ");
					MS_ASSERT_ZERO("Probably CORE should have called error sending API. Sending default error resposnse! ");

					HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->head_request.http_conn_handle,
													  p_client_entry->head_request.socket_fd, status_to_send);

					p_client_entry->head_request.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;

					/* now handle an "old" head-request, if exists */
					if (p_client_entry->head_request.old_http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
					{
						XDEBUG_TRACE1_0("Also rejecting an old HEAD request");
						HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->head_request.old_http_conn_handle,
														  p_client_entry->head_request.old_socket_fd, status_to_send);

						p_client_entry->head_request.old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
					}
				}
				/* 5. reject any previous pending HEAD (i.e. STB receives HEAD-HEAD sequence) request also -call HTTP net layer directly. */
				if (p_client_entry->head_request.pending_http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
				{
					HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->head_request.pending_http_conn_handle,
													  p_client_entry->head_request.pending_socket_fd, status_to_send);

					p_client_entry->head_request.pending_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
				}
			}
		}
		/* 6. remove the client request entry from net requests queue. */
		p_net_request_mgr->RemoveRequestByXcon(p_item->GetXconnection());
	}
	return;
}
/*---------------------------------------------------------------------------*/
void MS_MOR::UpdateNetRequestsForProcessing(_in_ ITEM *p_item,  _out_ ITEM_PARAMS     *p_params)
/*!<
  \Description: Update associated net requests,if any, related to the specified xcon
  when the xconnection enters processing state. If any pending requests are there, then reject them.
  This can happen, if two GET ( or a head) requests where received before xconnection was opened.
  This function will reject and close the first GET request.
  \Parameters:
  \- xcon : the xcon whose net requests should be deleted
  \- p_item : pointer to the relevant item (might be NULL on error cases).
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateNetRequestsForProcessing");

    NET_REQUESTS_MGR* p_net_request_mgr;
	MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_client_entry = NULL;
    int net_request_index;
	MS_STATUS net_request_status = MS_STATUS_OK;
	ITEM_VARIABLE      item_var_horizontal_client;
	XCONNECTION xcon;

	MS_XERR_AB(p_item != NULL);

	p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var_horizontal_client);

	if (item_var_horizontal_client.u.is_horizontal_client.value == true)
	{
	/* check if a request with the same xcon exists */
		xcon = p_item->GetXconnection();

		p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();

		net_request_status = p_net_request_mgr->GetRequestByXcon(&p_client_entry, &net_request_index, xcon);

		/* If no matched request found: assert and return.*/
		if (net_request_status != MS_STATUS_OK)
		{
			MS_ASSERT_ZERO("No matching client's request was found but horizontal client is set to true. returning.");
			XERR_GO(net_request_status == MS_STATUS_OK);
		}

		XDEBUG_TRACE1_3("Net request found at index = %d. GET in state: %s. HEAD in state: %s",
						net_request_index,
						NET_REQUESTS_MGR::StateToString(p_client_entry->get_request.state),
						NET_REQUESTS_MGR::StateToString(p_client_entry->head_request.state));


		if (p_client_entry->get_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
		{
			/* and this is the opportunity to close "old" get request, if needed */
			XDEBUG_TRACE1_0("and this is the time to reject an old (overridden) get request, if it exists.");
			p_net_request_mgr->CloseOldConnection(&(p_client_entry->get_request));
		}
		/* else - Case where only HEAD request arrives and there is not socket for streaming the data.
		   in this case we will
		   1. avoid PROCESS_HTTP_GET_REQUEST job on START_BUFFER graph.
		   2. avoid openning net conneciton on START_RUN graph
		   3. on Run, netdest will "throw" the data that need to be streamed to net.
		*/

		/* whether if there GET request or not, move get request state to PROCESSING as additional GET request
		   can be handled only after Run operation is completed */
		XDEBUG_TRACE1_0("Updating GET request state to E_NET_REQUEST_STATE_PROCESSING");
		p_client_entry->get_request.state = E_NET_REQUEST_STATE_PROCESSING;

		/* If a HEAD request was received before xconnection was opened, start processing here. */
		if (p_client_entry->head_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
		{
			/* use the command_socket_info existing param (originally created for vertical client's command socket)
			   - for the head_request's httpserver-handle */
			XDEBUG_TRACE1_0("Updating Item's params with head-request's handle");
			p_params->net_descriptors.command_socket_info.http_server_handle = p_client_entry->head_request.http_conn_handle;
			p_params->net_descriptors.command_socket_info.socket_fd = p_client_entry->head_request.socket_fd;
			p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO;
			/* move the head request to RUNNING state */
			p_client_entry->head_request.state = E_NET_REQUEST_STATE_RUNNING;

			/* and this is the opportunity to close "old" head request, if needed */
			XDEBUG_TRACE1_0("and this is the time to reject an old (overridden) head request");
			p_net_request_mgr->CloseOldConnection(&(p_client_entry->head_request));
		}
	}
	/*Else: Not horizontal client, nothing to do. */

XDEBUG_EXIT_POINT:
	return;
}
#endif  /* ENABLE_STREAM_TO_NETWORK */

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleItemConfigComponent(
    _in_ MS_REQ_ITEM_CONFIG_COMPONENT *p_item_config_component)
/*!<
  \Description:
  \Parameters:
  \- p_item_config_component: pointer to item config component request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponent");

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_item_config_component->xcon);
    XBOOL need_to_do_action = XFALSE;
    MS_STATUS ms_status = MS_STATUS_OK;

    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
		/* @todo - what the point of having 3 function that call the same graph??
		 must merge these function as they are copy paste one of the other! */
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForPlayback(
			p_item,
			p_item_config_component->operation,
			p_item_config_component->component,
			p_item_config_component->pid,
			p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
#ifdef MS_DTT_TEST
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForPlayback(
			p_item,
			p_item_config_component->operation,
			p_item_config_component->component,
			p_item_config_component->pid,
			p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
#else
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
		break;
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
#ifdef HIJACK_CONNECTION_FOR_TESTING
		if (ms_test_should_hijack_playback)
		{
		    need_to_do_action = XTRUE;
		    ms_status = HandleItemConfigComponentForPlayback(
			p_item,
			p_item_config_component->operation,
			p_item_config_component->component,
			p_item_config_component->pid,
			p_item_config_component->enc_type);
		    XERR_GO(ms_status == MS_STATUS_OK);

		}
#else
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForPlaybackFromNet(
		    p_item,
		    p_item_config_component->operation,
		    p_item_config_component->component,
		    p_item_config_component->pid,
		    p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;

	    case MS_XCON_TYPE_CLIENT_VOD:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForVOD(
		    p_item,
		    p_item_config_component->operation,
		    p_item_config_component->component,
		    p_item_config_component->pid,
		    p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;

	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
		/* no need to do action - just return ok */
		break;
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
		break;

	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForUserContent(
		    p_item,
		    p_item_config_component->operation,
		    p_item_config_component->component,
		    p_item_config_component->pid,
		    p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;
		/*TARUN: */
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForSmoothStreaming(
			p_item,
			p_item_config_component->operation,
			p_item_config_component->component,
			p_item_config_component->pid,
			p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
		break;

	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	} /* end of switch on xcon type */
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    /*
      we can return to client immediately if we do not wait for
      a callback. This happens if there's nothing to do, or
      in case we got an error
    */
    if (!need_to_do_action || (ms_status != MS_STATUS_OK))
    {
	SendNfyConfigComponent(p_item->GetXconnection(),
			       p_item_config_component->operation,
			       p_item_config_component->component,
			       ms_status);
    }
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForPlayback(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description:
  \Parameters:
  \- p_this : Pointer to the item
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForPlayback");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS      item_params;
    MS_STATUS        ms_status = MS_STATUS_OK;
    XCONNECTION      xcon = p_item->GetXconType();
#ifdef ENABLE_DYNAMIC
    SPLICER  *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());
#endif
    /* this function should only be called in local playback and adaptive bitrate live connections */
   MS_ASSERT((xcon == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
			 (xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE) ||
			 (xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD) ||
#ifdef HIJACK_CONNECTION_FOR_TESTING
			 (xcon == MS_XCON_TYPE_UDP_TO_DEMUX) ||
#endif
#ifdef ENABLE_TRANSCODING
			 (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon) ||
	     (MS_XCON_TYPE_TRANSCODE_TO_DISK == xcon) ||

#endif /*ENABLE_TRANSCODING*/
			 (xcon == MS_XCON_TYPE_UDP_CLIENT) ||
			 (xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX));

   memset(&item_params, 0, sizeof(item_params));

   action_list.xcon_type = p_item->GetXconType();

   switch (operation)
   {
   case MS_COMPONENT_OPERATION_ADD:
	   switch (component)
	   {
	   case MS_COMPONENT_VIDEO:
		   /* parse the video encoding and store
			  it in the parameter bag  */
		   ParseVideoEncoding(enc_type, &item_params);

		   /* set "has video" param to true. No need to update params
			  as they are passed along with the action list. */
		   item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		   item_params.is_video_added = XTRUE;
		   item_params.params_bit_mask |=
			   (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;

		   item_params.video_pid = pid;

		   /* set the action */
		   if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
		   {
			   action_list.actions_bit_map =
				   E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
				   E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
				   E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;

		   }
		   else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
		   {
			   action_list.actions_bit_map =
				   E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
				   E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER |
				   E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;

		   }
		   else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
		   {
			   action_list.actions_bit_map =
				   E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
				   E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
		   }
#ifdef HIJACK_CONNECTION_FOR_TESTING
		    else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
			{
				action_list.actions_bit_map =
					E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
					E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
			}
#endif
		    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX)
		    {
			action_list.actions_bit_map =
			    E_ITEM_DTT_ACT_FLUSH_BUFFERS |
			    E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER |
			    E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
		    }
			else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
			{
				action_list.actions_bit_map =
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
				  (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER;

			}
		    else if (MS_XCON_TYPE_TRANSCODE_TO_DISK == xcon)
		    {
			action_list.actions_bit_map =
			    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_FLUSH_BUFFERS |
			    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_VIDEO_DECODER;

		    }
		    else
		    {
			XDEBUG_ASSERT_ZERO("Not expected");
		    }

		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to true. No need to update params
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
		    item_params.audio_pid = pid;

		    /* set the action */
		    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
		    {
		    action_list.actions_bit_map =
				E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
				E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
				E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;

		    }
		    else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
		    {
			action_list.actions_bit_map =
			    E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
			    E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
#ifdef ALTERNATE_AUDIO_SUPPORT
			    action_list.actions_bit_map |= E_ITEM_ABR_LIVE_ACT_TRIGGER_STREAM_REFRESH;
#endif

		    }
		    else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
		    {
			action_list.actions_bit_map =
				E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
		    }
		    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX)
		    {
			action_list.actions_bit_map =
			    E_ITEM_DTT_ACT_FLUSH_BUFFERS |
			    E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
		    }
#ifdef HIJACK_CONNECTION_FOR_TESTING
			else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
			{
				action_list.actions_bit_map =
					E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
			}
#endif
			else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
			{
				action_list.actions_bit_map =
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
				  (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER;
			}
			else if (MS_XCON_TYPE_TRANSCODE_TO_DISK == xcon)
			{
			    action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_FLUSH_BUFFERS |
				(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_AUDIO_DECODER;
			}
		    else
		    {
			XDEBUG_ASSERT_ZERO("Not expected");
		    }

		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* do the action */
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		MS_ASSERT(p_splicer != NULL);
		p_splicer->ItemDoActionList(
			p_item->GetXconnection(),
			&action_list,
			&item_params,
			SplicerComponentConfigured);
	    }
            else
#endif /* ENABLE_DYNAMIC */
	    {
		p_item->DoActionList(&action_list,
				 &item_params,
				 ComponentConfigured);
	    }
	    break;

	case MS_COMPONENT_OPERATION_REMOVE:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* set "has video" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XFALSE;

		    /* set the action */


		    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
		    {
		    action_list.actions_bit_map =
				E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
				E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
				E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;

		    }
		    else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
		    {
			action_list.actions_bit_map =
				E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
				E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER |
				E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;

		    }
		    else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
		    {
			action_list.actions_bit_map =
				E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
		    }
#ifdef HIJACK_CONNECTION_FOR_TESTING
		    else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
		    {
			action_list.actions_bit_map =
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
		    }
#endif
		    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX)
		    {
			action_list.actions_bit_map =
			    E_ITEM_DTT_ACT_FLUSH_BUFFERS |
			    E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER |
			    E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
		    }
			else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
			{
				action_list.actions_bit_map =
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
				  (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER;
			}
		    else if (MS_XCON_TYPE_TRANSCODE_TO_DISK == xcon)
		    {
			action_list.actions_bit_map =
			    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_FLUSH_BUFFERS |
			    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_VIDEO_DECODER;
		    }
		    else
		    {
			XDEBUG_ASSERT_ZERO("Not expected");
		    }

		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XFALSE;

		    /* set the action */

		    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
		    {
		    action_list.actions_bit_map =
				E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
				E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
				E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;

		    }
		    else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
		    {
			action_list.actions_bit_map =
			    E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
			    E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;

		    }
		    else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
		    {
			action_list.actions_bit_map =
				E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
		    }
		    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX)
		    {
			action_list.actions_bit_map =
			    E_ITEM_DTT_ACT_FLUSH_BUFFERS |
			    E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
		    }
#ifdef HIJACK_CONNECTION_FOR_TESTING
		    else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
		    {
			action_list.actions_bit_map =
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
		    }
#endif
			else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
			{
				action_list.actions_bit_map =
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
				  (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER;
			}
			else if (MS_XCON_TYPE_TRANSCODE_TO_DISK == xcon)
			{
			    action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_FLUSH_BUFFERS |
				(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_AUDIO_DECODER;
			}
	    else
		    {
			XDEBUG_ASSERT_ZERO("Not expected");
		    }

		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* undo the action */
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		MS_ASSERT(p_splicer != NULL);

		p_splicer->ItemUndoActionList(p_item->GetXconnection(),
                        &action_list, SplicerComponentUnconfigured);

		/* update the video/audio added params */
		p_splicer->ItemUpdateParams(p_item->GetXconnection(), &item_params);
	    }
	    else
#endif /* ENABLE_DYNAMIC */
	    {
		p_item->UndoActionList(&action_list, ComponentUnconfigured);

		/* update the video/audio added params */
		p_item->UpdateParams(&item_params);
	    }
	    break;

	case MS_COMPONENT_OPERATION_REMOVE_ALL:


	    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		action_list.actions_bit_map =
			E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
			E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
			E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
	    else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
	    {
			action_list.actions_bit_map =
		     E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
		     E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER |
		     E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID|
		     E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER |
		     E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
	    }
	    else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
	    {
		 action_list.actions_bit_map =
			  E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
			  E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			  E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
		     E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
	    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX)
	    {
		action_list.actions_bit_map =
		    E_ITEM_DTT_ACT_FLUSH_BUFFERS |
		    E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER |
		    E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		    E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER |
		    E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
	    }
#ifdef HIJACK_CONNECTION_FOR_TESTING
	    else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
	    {
		action_list.actions_bit_map =
		    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
		    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
		    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
#endif
	    else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
	    {
		action_list.actions_bit_map =
			E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
			E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER |
		  E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER ;
	    }
	    else if (MS_XCON_TYPE_TRANSCODE_TO_DISK == xcon)
	    {
		action_list.actions_bit_map =
		    E_ITEM_TRANSCODE_TO_DISK_ACT_FLUSH_BUFFERS |
		    E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_VIDEO_DECODER |
		    E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_AUDIO_DECODER ;
	    }
	    else
	    {
		XDEBUG_ASSERT_ZERO("Not expected");
	    }

	    /* undo the actions */
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		MS_ASSERT(p_splicer != NULL);
		p_splicer->ItemUndoActionList(p_item->GetXconnection(),
                        &action_list, SplicerComponentUnconfigured);
	    }
	    else
#endif /* ENABLE_DYNAMIC */
	    {
		p_item->UndoActionList(&action_list, ComponentUnconfigured);
	    }

	    /* set "has audio/video" param to false. Update Params. */
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
	    item_params.is_audio_added = XFALSE;
	    item_params.is_video_added = XFALSE;

	    /* update the video/audio added params */
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		MS_ASSERT(p_splicer != NULL);
		p_splicer->ItemUpdateParams(p_item->GetXconnection(), &item_params);
	    }
	    else
#endif /* ENABLE_DYNAMIC */
	    {
		p_item->UpdateParams(&item_params);
	    }
	    break;

	case MS_COMPONENT_OPERATION_INVALID:
	case MS_COMPONENT_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    } /* end of switch on operation */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForPlaybackFromNet(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description:
  \Parameters:
  \- p_this : Pointer to the item
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForPlaybackFromNet");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS      item_params;
    MS_STATUS        ms_status = MS_STATUS_OK;

    /* this function should only be called in stream from network connections */
    MS_ASSERT((p_item->GetXconType() == MS_XCON_TYPE_STREAM_FROM_NETWORK) ||
	      (p_item->GetXconType() == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER) ||
	      (p_item->GetXconType() == MS_XCON_TYPE_IP_CLIENT_VOD));

    memset(&item_params, 0, sizeof(item_params));

    action_list.xcon_type = p_item->GetXconType();
    switch (operation)
    {
	case MS_COMPONENT_OPERATION_ADD:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* parse the video encoding and store
		       it in the parameter bag  */
		    ParseVideoEncoding(enc_type, &item_params);

		    /* set "has video" param to true. No need to update params
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;

		    item_params.video_pid = pid;
		    /* set the action */
		    action_list.actions_bit_map =
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER |
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to true. No need to update params
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;

		    item_params.audio_pid = pid;

		    /* set the action */

		    action_list.actions_bit_map =
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
			E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    XDEBUG_ASSERT_ZERO("Subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* do the action */
	    p_item->DoActionList(
			      &action_list,
			      &item_params,
			      ComponentConfigured);
	    break;

	case MS_COMPONENT_OPERATION_REMOVE:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* set "has video" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map =
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER |
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map =
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
			E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    XDEBUG_ASSERT_ZERO("Subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* undo the action */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
	    break;

	case MS_COMPONENT_OPERATION_REMOVE_ALL:

	    action_list.actions_bit_map =
		E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER |
		E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER |
		E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;

	    /* undo the actions */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* set "has audio/video" param to false. Update Params. */
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
	    item_params.is_audio_added = XFALSE;
	    item_params.is_video_added = XFALSE;

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
	    break;

	case MS_COMPONENT_OPERATION_INVALID:
	case MS_COMPONENT_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    } /* end of switch on operation */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForSmoothStreaming(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description:
  \Parameters:
  \- p_this : Pointer to the item
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForSmoothStreaming");

	ITEM_ACTION_LIST action_list;
		ITEM_PARAMS	 item_params;
		MS_STATUS		 ms_status = MS_STATUS_OK;

		/* this function should only be called in Smooth Streaming connection */
		MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD);

		memset(&item_params, 0, sizeof(item_params));

		 action_list.xcon_type = MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD;
		switch (operation)
		{
		case MS_COMPONENT_OPERATION_ADD:
			switch (component)
			{
			case MS_COMPONENT_VIDEO:
				/* parse the video encoding and store
				   it in the parameter bag	*/
				ParseVideoEncoding(enc_type, &item_params);

				/* set "has video" param to true. No need to update params
				   as they are passed along with the action list. */
				item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
				item_params.is_video_added = XTRUE;
				item_params.params_bit_mask |=
				(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;

				item_params.video_pid = pid;
				/* set the action */
				action_list.actions_bit_map =
				E_ITEM_SMOOTH_STREAMING_VOD_ACT_UPDATE_SELECTION |
				E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER;
				break;

			case MS_COMPONENT_AUDIO:
				/* set "has audio" param to true. No need to update params
				   as they are passed along with the action list. */
				item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
				item_params.is_audio_added = XTRUE;
				item_params.params_bit_mask |=
				(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;

				item_params.audio_pid = pid;

				/* set the action */

				action_list.actions_bit_map =
				E_ITEM_SMOOTH_STREAMING_VOD_ACT_UPDATE_SELECTION |
				E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER;
				break;

			case MS_COMPONENT_SUBTITLES:
				MS_ASSERT_ZERO("subtitles not yet supported");
				break;

			case MS_COMPONENT_TYPE_INVALID:
			case MS_COMPONENT_TYPE_LAST:
				MS_ASSERT_ZERO("Invalid component");
				XERR_RAISE(ms_status, MS_STATUS_ERROR);
				break;
			} /* end of switch on component */

			/* do the action */
			p_item->DoActionList(
					  &action_list,
					  &item_params,
					  ComponentConfigured);
			break;

		case MS_COMPONENT_OPERATION_REMOVE:
			switch (component)
			{
			case MS_COMPONENT_VIDEO:
				/* set "has video" param to false. Update Params. */
				item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
				item_params.is_video_added = XFALSE;

				/* set the action */
				action_list.actions_bit_map =
				E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER;
				break;

			case MS_COMPONENT_AUDIO:
				/* set "has audio" param to false. Update Params. */
				item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
				item_params.is_audio_added = XFALSE;

				/* set the action */
				action_list.actions_bit_map =
				E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER;
				break;

			case MS_COMPONENT_SUBTITLES:
				MS_ASSERT_ZERO("subtitles not yet supported");
				break;

			case MS_COMPONENT_TYPE_INVALID:
			case MS_COMPONENT_TYPE_LAST:
				MS_ASSERT_ZERO("Invalid component");
				XERR_RAISE(ms_status, MS_STATUS_ERROR);
				break;
			} /* end of switch on component */

			/* undo the action */
			p_item->UndoActionList(&action_list, ComponentUnconfigured);

			/* update the video/audio added params */
			p_item->UpdateParams(&item_params);
			break;

		case MS_COMPONENT_OPERATION_REMOVE_ALL:

			action_list.actions_bit_map =
			E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO |
			E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO;

			/* undo the actions */
			p_item->UndoActionList(&action_list, ComponentUnconfigured);

			/* set "has audio/video" param to false. Update Params. */
			item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
			item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
			item_params.is_audio_added = XFALSE;
			item_params.is_video_added = XFALSE;

			/* update the video/audio added params */
			p_item->UpdateParams(&item_params);
			break;

		case MS_COMPONENT_OPERATION_INVALID:
		case MS_COMPONENT_OPERATION_LAST:
			MS_ASSERT_ZERO("Invalid operation");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on operation */

	XDEBUG_EXIT_POINT:
		return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForVOD(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description:
  \Parameters:
  \- p_this : Pointer to the item
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForVod");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS      item_params;
    MS_STATUS        ms_status = MS_STATUS_OK;

    /* this function should only be called in local vod connection */
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_CLIENT_VOD);

    memset(&item_params, 0, sizeof(item_params));

    action_list.xcon_type = MS_XCON_TYPE_CLIENT_VOD;
    switch (operation)
    {
	case MS_COMPONENT_OPERATION_ADD:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* parse the video encoding and store
		       it in the parameter bag */
		    ParseVideoEncoding(enc_type, &item_params);

		    /* set "has video" param to true. No need to update params
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;
		    item_params.video_pid = pid;

		    /* set the action */
		    action_list.actions_bit_map =
			E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER |
			E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_AUDIO:

		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
		    item_params.audio_pid = pid;

		    /* set "has audio" param to true. No need to update params
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XTRUE;

		    /* set the action */
		    action_list.actions_bit_map =
			E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
			E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;

	    } /* end of switch on component */

	    /* do the action */
	    p_item->DoActionList(
			      &action_list,
			      &item_params,
			      ComponentConfigured);
	    break;

	case MS_COMPONENT_OPERATION_REMOVE:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* set "has video" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map =
			E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER |
			E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_AUDIO:
		    /* set the action */
		    /* set "has audio" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map =
			E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
			E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* undo the action */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
	    break;

	case MS_COMPONENT_OPERATION_REMOVE_ALL:

	    action_list.actions_bit_map =
		E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER |
		E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER |
		E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;

	    /* undo the actions */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* set "has audio.video" param to false. Update Params. */
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
	    item_params.is_audio_added = XFALSE;
	    item_params.is_video_added = XFALSE;
	    p_item->UpdateParams(&item_params);
	    break;

	case MS_COMPONENT_OPERATION_INVALID:
	case MS_COMPONENT_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    } /* end of switch on operation */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForUserContent(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description:
  \Parameters:
  \- p_this : Pointer to the item
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForUserContent");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS      item_params;
    MS_STATUS        ms_status = MS_STATUS_OK;

    /* this function should only be called in local playback connection */
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_PLAY_USER_CONTENT);

    memset(&item_params, 0, sizeof(item_params));

    action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
    XDEBUG_TRACE2_4("operation = %d component = %d pid=%d enc_type=%d", operation,component,pid,enc_type);
    switch (operation)
    {
    case MS_COMPONENT_OPERATION_ADD:
        switch (component)
        {
        case MS_COMPONENT_VIDEO:
            /* parse the video encoding and store
               it in the parameter bag  */
            ParseVideoEncoding(enc_type, &item_params);

            /* set "has video" param to true. No need to update params
               as they are passed along with the action list. */
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
            item_params.is_video_added = XTRUE;
            item_params.params_bit_mask |=
            (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;

            item_params.video_pid = pid;
            /* set the action */
            action_list.actions_bit_map =
            E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION |
            E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO;
            break;

        case MS_COMPONENT_AUDIO:
            /* set "has audio" param to true. No need to update params
               as they are passed along with the action list. */
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
            item_params.is_audio_added = XTRUE;
            item_params.params_bit_mask |=
            (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;

            item_params.audio_pid = pid;

            /* set the action */

            action_list.actions_bit_map =
            E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION |
            E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO;
            break;

        case MS_COMPONENT_SUBTITLES:
                    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

                    item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED;
                    item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_PID;
                    item_params.uc_params.is_subs_added = XTRUE;
                    item_params.uc_params.subs_pid = pid;
                    /* set the action */
                    action_list.actions_bit_map =
                        E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION |
                        E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES;
            break;

        case MS_COMPONENT_TYPE_INVALID:
        case MS_COMPONENT_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid component");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
        } /* end of switch on component */

        /* do the action */
        p_item->DoActionList(
                  &action_list,
                  &item_params,
                  ComponentConfigured);
        break;

    case MS_COMPONENT_OPERATION_REMOVE:
        switch (component)
        {
        case MS_COMPONENT_VIDEO:
            /* set "has video" param to false. Update Params. */
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
            item_params.is_video_added = XFALSE;

            /* set the action */
            action_list.actions_bit_map =
            E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO;
            break;

        case MS_COMPONENT_AUDIO:
            /* set "has audio" param to false. Update Params. */
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
            item_params.is_audio_added = XFALSE;

            /* set the action */
            action_list.actions_bit_map =
                        E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION |
            E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO;
            break;

        case MS_COMPONENT_SUBTITLES:
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;
            item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED;
            item_params.uc_params.is_subs_added = XFALSE;

            action_list.actions_bit_map =
                E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION |
                E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES;

            break;

        case MS_COMPONENT_TYPE_INVALID:
        case MS_COMPONENT_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid component");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
        } /* end of switch on component */


        /* update the video/audio/subtitle added params */
        p_item->UpdateParams(&item_params);

        /* undo the action */
        p_item->UndoActionList(&action_list, ComponentUnconfigured);
        break;

    case MS_COMPONENT_OPERATION_CHANGE:
        switch (component)
        {
        case MS_COMPONENT_SUBTITLES:
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

            item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED;
            item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_PID;
            item_params.uc_params.is_subs_added = XTRUE;
            item_params.uc_params.subs_pid = pid;
            /* set the action */
            action_list.actions_bit_map =
                E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES;
            break;
        default:
            MS_ASSERT_ZERO("Invalid component");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
        } /* end of switch on component */
        p_item->DoActionList(
                  &action_list,
                  &item_params,
                  ComponentConfigured);
        break;

    case MS_COMPONENT_OPERATION_REMOVE_ALL:

        action_list.actions_bit_map =
        E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO |
        E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO|
        E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES;

        /* undo the actions */
        p_item->UndoActionList(&action_list, ComponentUnconfigured);

        /* set "has audio/video" param to false. Update Params. */
        item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
        item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
        item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

        item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED;
        item_params.uc_params.is_subs_added = XFALSE;

        item_params.is_audio_added = XFALSE;
        item_params.is_video_added = XFALSE;

        /* update the video/audio added params */
        p_item->UpdateParams(&item_params);
        break;
        case MS_COMPONENT_OPERATION_UPDATE:
            if(pid!=AVCU_API_STREAM_ID_ILLEGAL){
            switch (component)
            {
                case MS_COMPONENT_VIDEO:
                    ParseVideoEncoding(enc_type, &item_params);
                    /* set "has video" param to true. No need to update params
                       as they are passed along with the action list. */
                    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
                    item_params.is_video_added = XTRUE;
                    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;

                    item_params.video_pid = pid;
                    action_list.actions_bit_map = E_ITEM_PLAY_USER_CONTENT_ACT_NEW_PERIOD_STREAM_UPDATE;
                break;
                case MS_COMPONENT_AUDIO:
                    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
                    item_params.is_audio_added = XTRUE;
                    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;

                    item_params.audio_pid = pid;
                    action_list.actions_bit_map = E_ITEM_PLAY_USER_CONTENT_ACT_NEW_PERIOD_STREAM_UPDATE;
                break;
                case MS_COMPONENT_SUBTITLES:
                    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

                    item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED;
                    item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_PID;
                    item_params.uc_params.is_subs_added = XTRUE;
                    item_params.uc_params.subs_pid = pid;
                    action_list.actions_bit_map = E_ITEM_PLAY_USER_CONTENT_ACT_NEW_PERIOD_STREAM_UPDATE;
                #ifdef MS_ENABLE_DASH_ADAPTATION_SET_ORDER_CHANGE_SUPPORT
                    action_list.actions_bit_map |= E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES;
                #endif
                break;
                case MS_COMPONENT_TYPE_INVALID:
                case MS_COMPONENT_TYPE_LAST:
                    MS_ASSERT_ZERO("Invalid component");
                    XERR_RAISE(ms_status, MS_STATUS_ERROR);
                break;
            } /* end of switch on component */
            /* do the action */
            p_item->DoActionList(&action_list, &item_params, ComponentConfigured);
            }
            else
            {
                XDEBUG_ERR1_0("NoOperationDone here. Because InvalidPids");
            }
        break;
    case MS_COMPONENT_OPERATION_INVALID:
    case MS_COMPONENT_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid operation");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
        break;
    } /* end of switch on operation */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleItemControlComponent(
    _in_ MS_REQ_ITEM_CONTROL_COMPONENT *p_item_control_component)
/*!<
  \Description:
  \Parameters:
  \- p_item_control_component: pointer to item control component request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemControlComponent");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_item_control_component->xcon);
    ITEM_ACTION_LIST action_list;
     XBOOL has_action_list_to_do = XTRUE; /* default is to run an action list */
#ifdef ENABLE_DYNAMIC
    SPLICER *p_splicer;
#endif
    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO;
			break;

		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;

		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;

	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		action_list.xcon_type = p_item->GetXconType();
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_AUDIO;
			break;

		case MS_COMPONENT_SUBTITLES:
		    XDEBUG_ASSERT_ZERO("Subtitles not yet supported");
		    break;

		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;

	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.xcon_type = MS_XCON_TYPE_CLIENT_VOD;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_CLIENT_VOD_ACT_START_DECODING_AUDIO;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;

		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;

	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;

	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		action_list.xcon_type = p_item->GetXconType();
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO;
			action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_START_PLAY;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_ABR_LIVE_ACT_START_DECODING_AUDIO;
			/*Video is not required for Radio services. so check if video pid is not set then need to call  LIVE_ACT_START_PLAY from audio control comp */
			if (!p_item->IsVideoConfigured())
			{
			    action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_START_PLAY;
			}
#ifdef HIJACK_ABR /* in the MS twsting system we still don't have SHIM version that calls prepare level 2 so we have to run those graphs here */
			action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT;
			action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE;
			action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING;
#endif
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("Sub-titles is not a relevant component for ABR live");
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */

		break;
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		action_list.xcon_type = MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_VIDEO_DECODER;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_AUDIO_DECODER;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("Sub-titles is not a relevant.");
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		}
		break;
	    case MS_XCON_TYPE_UDP_CLIENT:
		action_list.xcon_type = MS_XCON_TYPE_UDP_CLIENT;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("Sub-titles is not a relevant.");
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
#ifdef MS_DTT_TEST
		action_list.xcon_type = MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_DTT_ACT_START_DECODING_VIDEO;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_DTT_ACT_START_DECODING_AUDIO;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("Sub-titles is not a relevant.");
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
#else
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		break;
#endif
		break;

	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
		    case MS_COMPONENT_AUDIO:
			/*For transcoding  Start and Stop of Decoders is move to Run item.
			ItemControlComponent call for Audio and video Decoder from client is dummy and just return OK*/
			XDEBUG_TRACE1_0("This is dummy call for video/audio start");
			has_action_list_to_do = XFALSE;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;

		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_TO_DISK;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
		    case MS_COMPONENT_AUDIO:
			XDEBUG_TRACE1_0("This is dummy call for video/audio start");
			has_action_list_to_do = XFALSE;
			break;

		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;

		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
           case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;

            case MS_XCON_TYPE_LOCAL_LIVE:
                MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
                XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
            break;

	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
#ifdef HIJACK_CONNECTION_FOR_TESTING
		if (ms_test_should_hijack_playback)
		{
		    action_list.xcon_type = MS_XCON_TYPE_UDP_TO_DEMUX;
		    switch (p_item_control_component->component)
		    {
			case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map =
			    E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO;
			break;
			case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map =
			    E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO;
			break;
			case MS_COMPONENT_SUBTITLES:
			    MS_ASSERT_ZERO("Sub-titles is not a relevant.");
			case MS_COMPONENT_TYPE_INVALID:
			case MS_COMPONENT_TYPE_LAST:
			    MS_ASSERT_ZERO("Invalid component");
			    XERR_RAISE(ms_status, MS_STATUS_ERROR);
			    break;
		    } /* end of switch on component */
		}
#else
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif
		break;
	} /* end of switch on xcon type */

	if(has_action_list_to_do)
	{
	if (p_item_control_component->is_enabled)
	{
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item_control_component->xcon);
		if (p_splicer == NULL)
		{
		    MS_ASSERT_ZERO("splicer with that xcon does not exists");
		    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		}
		p_splicer->ItemDoActionList(p_item_control_component->xcon,&action_list,NULL,SplicerComponentEnabled);
	    }
	    else
	    {
#endif
		p_item->DoActionList(&action_list, NULL, ComponentEnabled);
#ifdef ENABLE_DYNAMIC
	    }
#endif
	}
	else
	{
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item_control_component->xcon);
		if (p_splicer == NULL)
		{
		    MS_ASSERT_ZERO("splicer with that xcon does not exists");
		    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		}
		p_splicer->ItemUndoActionList(p_item_control_component->xcon,&action_list,SplicerComponentDisabled);
	    }
	    else
	    {
#endif
		p_item->UndoActionList(&action_list, ComponentDisabled);
#ifdef ENABLE_DYNAMIC
	    }
#endif
	}
    }
    else
    {
		SendNfyControlComponent(p_item->GetXconnection(),
						p_item_control_component->is_enabled,
						p_item_control_component->component,
						MS_STATUS_OK);
	}
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("item control component failed");
	SendNfyState(p_item_control_component->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleRunItem(_in_ MS_REQ_RUN_ITEM *p_run_item)
/*!<
  \Description: run the item
  \Parameters:
  \- p_run_item: pointer to run_item request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunItem");
    MS_STATUS ms_status = MS_STATUS_OK;
	SESSION *p_session = NULL;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_run_item->xcon);

    ITEM_ACTION_LIST action_list;
    XBOOL has_action_list_to_do = XTRUE; /* default is to run an action list */

    memset(&action_list, 0,sizeof(ITEM_ACTION_LIST));
    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING |
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY;

		if(MS_CONTENT_ENCRYPTION_TYPE_DRM == p_item->GetContentEncryptionType())
		{
			action_list.actions_bit_map |=
				(uint32_t)E_ITEM_LOCAL_PB_ACT_SET_DRM_BUFFERS;
		}

		break;

	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
#ifdef ENABLE_STREAM_TO_NETWORK
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
#endif
           break;
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
 #ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
		action_list.actions_bit_map = (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_START_PLAY;
#endif
             break;
	    case MS_XCON_TYPE_LIVE_TO_NET:
#ifdef ENABLE_STREAM_TO_NETWORK
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY;
#endif
		break;
	   case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
#ifdef ENABLE_LIVE_STREAMING_PASSTHROUGH_CD
	    action_list.actions_bit_map =
	    (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_START_STREAM;
#endif
		 break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_PLAY;
			break;
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT |
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING |
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_PLAY;
		break;
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING_IPTV |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_STREAMING;
	    break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_DTT_ACT_RUN | E_ITEM_DTT_ACT_MMAP_CHUNK_INPUT;
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING;
		break;
	    case MS_XCON_TYPE_LOCAL_RECORD:
	       if(MS_CONTENT_ENCRYPTION_TYPE_DRM == p_item->GetContentEncryptionType())
		{
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
			action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_START_DRM_RECORDING ;
#endif
		}
		else
		{
			action_list.actions_bit_map =    (uint32_t)E_ITEM_LOCAL_REC_ACT_START_RECORDING |
		       (uint32_t)E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER;
		}
		break;
	    case MS_XCON_TYPE_DISK_COPY:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_DISK_COPY_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_FILE_TRANSFER_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_START_TRANSFER |
			(uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_SET_SOCKET_PARAMS;
		/* Set socket params can be done after http_net_layer is opened  */
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		has_action_list_to_do = XFALSE;
		break;
	    case MS_XCON_TYPE_SERVER_EXPORT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY;
		break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_SOCKET_PARAMS |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_BUFFERING |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY ;
		break;
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_BUFFERING_GET_REQUEST |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_TRANSCODING |
  		(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_DECODING_VIDEO |
			(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_VIDEO_ES_FILTER |
					    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_DECODING_AUDIO |
		(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_AUDIO_ES_FILTER |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_BUFFERING |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_PLAY |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_RECORDING |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_FLUSH_LAST_BUFFER;
		break;
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
			action_list.actions_bit_map =  (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_PLAY;
		break;

		case MS_XCON_TYPE_USB_CAM_LIVE:
#ifdef MS_ENABLE_USB_CAM_LIVE
			action_list.actions_bit_map = (uint32_t)E_ITEM_USB_CAM_LIVE_ACT_RUN;
#endif /* MS_ENABLE_USB_CAM_LIVE */
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;

	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	if(has_action_list_to_do == XTRUE)
	{
#ifdef ENABLE_DYNAMIC
	    if ((p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
                (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_LIVE))
	    {
		SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_run_item->xcon);
		if (p_splicer == NULL)
		{
		    MS_ASSERT_ZERO("splicer with that xcon does not exists");
		    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		}
		p_splicer->ItemDoActionList(p_run_item->xcon,&action_list,NULL,SplicerRunning);
	    }
	    else
	    {
#endif
        if ((MS_XCON_TYPE_LIVE_TO_NET == p_item->GetXconType()) ||
            (MS_XCON_TYPE_LOCAL_RECORD == p_item->GetXconType()) ||
            (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == p_item->GetXconType()))
		{
			p_session = SESSION_MGR::GetSessionByXcon(p_run_item->xcon);
			if(p_session == NULL)
			{
			    MS_ASSERT_ZERO("a session for this xcon was not found");
			    XERR_RAISE(ms_status, MS_STATUS_ERROR);
			}
			p_session->DoActionList(p_run_item->xcon,
						&action_list,
						NULL,
						ItemRunning);
	    }
		else
	    {
			p_item->DoActionList(&action_list, NULL, ItemRunning);
	    }

#ifdef ENABLE_DYNAMIC
	    }
#endif
	}
	else /* have no action to do, just return with ok status to client */
	{
	    SendNfyState(p_run_item->xcon,
			 MS_STATUS_OK,
			 MS_ITEM_RUNNING);
	}
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("run item failed");
	SendNfyState(p_run_item->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}
/* Milindam: Thoughts on the design: Why not just store all of the actions
   that were done at run time and undo them?
   This is very straightforward to do, only if there's duplication of
   logic between this function and HandleRun.... */

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleStopItem(_in_ MS_REQ_STOP_ITEM *p_stop_item)
/*!<
  \Description: stop the item
  \Parameters:
  \- p_stop_item: pointer to stop_item request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStopItem");
    MS_STATUS ms_status = MS_STATUS_OK;
    XBOOL has_action_list_to_do = XTRUE; /* default is to run an action list */
	SESSION *p_session = NULL;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_stop_item->xcon);
    ITEM_ACTION_LIST action_list;
    memset(&action_list, 0,sizeof(ITEM_ACTION_LIST));
    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
			(uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING |
			(uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY;

		if(MS_CONTENT_ENCRYPTION_TYPE_DRM == p_item->GetContentEncryptionType())
		{
			action_list.actions_bit_map |=
				(uint32_t)E_ITEM_LOCAL_PB_ACT_SET_DRM_BUFFERS;
		}

		break;

	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_PLAY ;
		break;
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		action_list.actions_bit_map =
		    E_ITEM_STREAM_FROM_NET_ACT_START_PLAY |
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING |
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT;
		break;
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_STREAMING |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING_IPTV |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT;
		break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_DTT_ACT_RUN | E_ITEM_DTT_ACT_MMAP_CHUNK_INPUT;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
		break;
		case MS_XCON_TYPE_PLAYBACK_TO_CD:
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
		action_list.actions_bit_map = (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_START_PLAY;
#endif
		break;
	    case MS_XCON_TYPE_LIVE_TO_NET:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY;
		break;
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
#ifdef ENABLE_LIVE_STREAMING_PASSTHROUGH_CD
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_START_STREAM;
#endif
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_START_BUFFERING |
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_START_STREAMING;
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		action_list.actions_bit_map =
		    E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING;
		break;
	    case MS_XCON_TYPE_LOCAL_RECORD:
	       if(MS_CONTENT_ENCRYPTION_TYPE_DRM == p_item->GetContentEncryptionType())
		{
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
			action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_START_DRM_RECORDING ;
#endif
		}
		else
		{
			action_list.actions_bit_map =    (uint32_t)E_ITEM_LOCAL_REC_ACT_START_RECORDING |
		       (uint32_t)E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER;
		}
		break;
	    case MS_XCON_TYPE_DISK_COPY:
		action_list.actions_bit_map =
		    E_ITEM_DISK_COPY_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.actions_bit_map =
		    E_ITEM_FILE_TRANSFER_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_START_TRANSFER |
			(uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_SET_SOCKET_PARAMS ;
#ifdef ENABLE_STREAM_TO_NETWORK
		    HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_STOPPED);
#endif
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		has_action_list_to_do = XFALSE;
		break;
	    case MS_XCON_TYPE_SERVER_EXPORT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY;
		break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_SOCKET_PARAMS |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_BUFFERING |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY ;
#ifdef ENABLE_STREAM_TO_NETWORK
		    HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_STOPPED);
#endif
		break;
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_BUFFERING_GET_REQUEST |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_TRANSCODING |
  		(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_DECODING_VIDEO |
			(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_VIDEO_ES_FILTER |
					    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_DECODING_AUDIO |
		(uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_AUDIO_ES_FILTER |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_BUFFERING |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_PLAY |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_START_RECORDING |
		    (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_FLUSH_LAST_BUFFER;
		break;
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		action_list.actions_bit_map =
				(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_PLAY;
		break;

	    case MS_XCON_TYPE_USB_CAM_LIVE:
#ifdef MS_ENABLE_USB_CAM_LIVE
		action_list.actions_bit_map = (uint32_t)E_ITEM_USB_CAM_LIVE_ACT_RUN;
#endif /* MS_ENABLE_USB_CAM_LIVE */
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;

            case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
            case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	if(has_action_list_to_do == XTRUE)
	{
#ifdef ENABLE_DYNAMIC
	if ((p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
            (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_LIVE))
	{
	    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_stop_item->xcon);
	    if (p_splicer == NULL)
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	    }
	    p_splicer->ItemUndoActionList(p_stop_item->xcon,&action_list,SplicerStopped);
	}
	else
	{
#endif
        if ((MS_XCON_TYPE_LIVE_TO_NET == p_item->GetXconType()) ||
            (MS_XCON_TYPE_LOCAL_RECORD == p_item->GetXconType()) ||
            (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == p_item->GetXconType()))
        {
            p_session = SESSION_MGR::GetSessionByXcon(p_stop_item->xcon);
            if(p_session == NULL)
            {
                MS_ASSERT_ZERO("a session for this xcon was not found");
                XERR_RAISE(ms_status, MS_STATUS_ERROR);
            }
            p_session->UndoActionList(p_stop_item->xcon,
                                     &action_list,
                                     ItemStopped);
        }
        else
        {
            p_item->UndoActionList(&action_list, ItemStopped);
        }

#ifdef ENABLE_DYNAMIC
	}
#endif
    }
	else /* has_action_list_to_do = XFALSE, just report ok status ot client*/
	{
	     SendNfyState(p_stop_item->xcon,
			  MS_STATUS_OK,
			  MS_ITEM_STOPPED);
	}
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("stop item failed");
	SendNfyState(p_stop_item->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}

void MS_MOR::HandleFreeItem(_in_ MS_REQ_FREE_ITEM *p_free_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeItem");

    MS_STATUS		 ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST	 action_list;
    ITEM		*p_item    = ITEM_MGR::GetItemByXcon(p_free_item->xcon);

    /* if the free level was not one we would return an error on the caller's thread  */
    MS_ASSERT(p_free_item->level == 1);

    memset(&action_list,0,sizeof(action_list));

    if (p_item != NULL)
    {
        switch(p_item->GetXconType())
        {
            case MS_XCON_TYPE_LOCAL_BDL_RECORD:
            {
                action_list.actions_bit_map = E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD;
                action_list.xcon_type = p_item->GetXconType();
                p_item->UndoActionList(&action_list, ItemFreed);
            }
            break;
            default:
            {
                MS_ASSERT_ZERO("FreeItem in Evolution is not implemented in any xcon but BDL!");
                XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
            }
            break;
        }
    }
    else
    {
        MS_ASSERT_ZERO("can't find item with that xcon");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("stop item failed");
	SendNfyState(p_free_item->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSetSpeed(_in_ MS_REQ_SET_SPEED *p_set_speed)
/*!<
  \Description: set_speed the item
  \Parameters:
  \- p_set_speed: pointer to set_speed request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetSpeed");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_set_speed->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
    params.speed = (int32_t)p_set_speed->speed;

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_SPEED;
		break;

	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_SPEED;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_VOD_ACT_SET_SPEED;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_SPEED;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_SPEED;
		break;
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_SPEED;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
#if defined HIJACK_CONNECTION_FOR_TESTING

		/* temp solution as there is no set speed for this chain, but we hijack normal playabck.*/
		XDEBUG_TRACE1_0("implement empty set speed");
		SendNfySpeed(p_set_speed->xcon, XTRUE, MS_STATUS_OK, p_set_speed->speed);
		return;
#else
		XDEBUG_ASSERT_ZERO("Not expected");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif /* HIJACK_CONNECTION_FOR_TESTING */
		break;
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
#if defined HIJACK_CONNECTION_FOR_TESTING
		/*if we are in MS test env we need a way to call pmt processing complete.
		 this hook allows us to do it by doing set speed to a specific unsupported speed*/
		if(params.speed == MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE)
		{
		    /*build pmt processing params*/
		    XDEBUG_TRACE1_0("Hijacking set speed for PMT processind done!");
		    MS_REQ_PMT_PROCESSING_DONE pmt_processing_done;
		    pmt_processing_done.xcon = p_set_speed->xcon;
		    HandlePmtProcessingComplete(&pmt_processing_done);
		    return;
		}
#endif
		action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_SET_SPEED;
		break;

	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, &params, ItemSpeedSet);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("set speed failed");
	SendNfySpeed(p_set_speed->xcon,
			  XTRUE, ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSetBoundary(_in_ MS_REQ_SET_BOUNDARY *p_set_boundary)
/*!<
  \Description: Update virtual boundaries in to ITEM
  \Parameters:
  \- p_set_boundary: pointer to boundary information
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetBoundary");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_set_boundary->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;


    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_EXT_PARAM;
    params.ext_params_bit_mask= (uint32_t)E_ITEM_EXT_PARAM_BOUNDARY_INFO;
	params.virtual_EOF_in_ms = p_set_boundary->end_offset_in_ms;
	params.virtual_BOF_in_ms = p_set_boundary->start_offset_in_ms;

	if (p_item != NULL)
	{
		action_list.xcon_type = p_item->GetXconType();
		switch (p_item->GetXconType())
		{
			case MS_XCON_TYPE_LOCAL_PLAYBACK:
				action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_BOUNDARY;
				break;
			case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
				action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_BOUNDARY;
				break;
			case MS_XCON_TYPE_TRANSCODE_TO_DISK:
				action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_SET_BOUNDARY;
				break;

			case MS_XCON_TYPE_INVALID:
			case MS_XCON_TYPE_LOCAL_BDL_RECORD:
			case MS_XCON_TYPE_LOCAL_RECORD:
			case MS_XCON_TYPE_LOCAL_LIVE:
			case MS_XCON_TYPE_SERVER_LIVE:
			case MS_XCON_TYPE_SERVER_PLAYBACK:
			case MS_XCON_TYPE_CLIENT_VOD:
			case MS_XCON_TYPE_DISK_COPY:
			case MS_XCON_TYPE_FILE_TRANSFER:
			case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
			case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
			case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
			case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
			case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
			case MS_XCON_TYPE_STREAM_FROM_NETWORK:
			case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
			case MS_XCON_TYPE_LIVE_TO_NET:
			case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
			case MS_XCON_TYPE_SERVER_EXPORT:
			case MS_XCON_TYPE_CLIENT_IMPORT:
			case MS_XCON_TYPE_PLAY_USER_CONTENT:
			case MS_XCON_TYPE_IP_CLIENT_VOD:
			case MS_XCON_TYPE_UDP_CLIENT:
			case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
			case MS_XCON_TYPE_UDP_TO_DEMUX:
			case MS_XCON_TYPE_IPTV_LIVE:
			case MS_XCON_TYPE_IPTV_RECORD:
			case MS_XCON_TYPE_TRANSFER_TO_NET:
			case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
			case MS_XCON_TYPE_PLAYBACK_TO_CD:
			case MS_XCON_TYPE_LAST:
			case MS_XCON_TYPE_USB_CAM_LIVE:
				MS_ASSERT_ZERO("Not implemented");
				XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
				break;
		}
		p_item->DoActionList(&action_list, &params, ItemBoundarySet);
	}
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
		MS_ASSERT_ZERO("set boundary failed");
    }
}



/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetSpeed(_in_ MS_REQ_GET_SPEED *p_get_speed)
/*!<
  \Description: get_speed the item
  \Parameters:
  \- p_get_speed: pointer to get_speed request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetSpeed");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_speed->xcon);
    ITEM_ACTION_LIST action_list;
    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_SPEED;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_ABR_LIVE_ACT_GET_SPEED;
		break;
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_SPEED;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;

	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, NULL, ItemSpeedNfy);

    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get speed failed");
	SendNfySpeed(p_get_speed->xcon,
			  XFALSE, ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSetPosition(_in_ MS_REQ_SET_POS *p_set_pos)
/*!<
  \Description: sets Item position
  \Parameters:
  \- p_set_pos: pointer to set_pos request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetPosition");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_set_pos->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;
    XULONG abs_offset = 0;
    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
    params.pos.from_where = p_set_pos->pos.fromWhere;
    params.pos.type = MS_POSITION_TYPE_BY_TIME;

    if(p_set_pos->pos.offset < 0)
    {
	/* set negative XI64.
	   The safest way is to set the positive number and multiply it by
	   ms_minus_one */
	abs_offset = p_set_pos->pos.offset * (-1);
	XI64SetLong(&params.pos.time_pos, 0, abs_offset);
	XI64Mul(&params.pos.time_pos,
		&params.pos.time_pos,
		&ms_minus_one64);
    }
    else
    {
	XI64SetLong(&params.pos.time_pos, 0, p_set_pos->pos.offset);
    }

    if (p_item != NULL)
    {
        action_list.xcon_type = p_item->GetXconType();

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
        p_item->SetPositionOffset(p_set_pos->pos.offset);
#endif

	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_POSITION;
		break;

	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_SET_POSITION;
		break;

		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_POSITION;
		break;

	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_POSITION;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_VOD_ACT_SET_POSITION;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_POSITION;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_POSITION;
		break;
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_POSITION;
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
#if defined HIJACK_CONNECTION_FOR_TESTING

		/* temp solution as there is no set speed for this chain, but we hijack normal playabck.*/
		XDEBUG_TRACE1_0("implement empty set position");
		SendNfyPosition(p_set_pos->xcon, XTRUE, MS_STATUS_OK, p_set_pos->pos.offset);
		return;
		break;
#else
		MS_ASSERT_ZERO("Not implemented");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
#endif /* HIJACK_CONNECTION_FOR_TESTING */

	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
#ifdef ENABLE_DYNAMIC
	if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	{
	    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_set_pos->xcon);
	    if (p_splicer == NULL)
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	    }
	    p_splicer->ItemDoActionList(p_set_pos->xcon,&action_list,&params,SplicerPositionSetCallback);
	}
	else
	{
#endif
	p_item->DoActionList(&action_list, &params, ItemPositionSet);
#ifdef ENABLE_DYNAMIC
	}
#endif
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("set position failed");
	SendNfyPosition(p_set_pos->xcon,
			XTRUE, ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetPosition(_in_ MS_REQ_GET_POS *p_get_pos)
/*!<
  \Description: get item position
  \Parameters:
  \- p_get_pos: pointer to get_pos request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetPosition");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_pos->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;
	/* using func pointer so as to update the pointer in case signed position is needed i.e ItemSignedPositionNfy to be called */
    void (*item_pos_nfy)(_in_ ITEM *, _in_ ITEM_ACTION_LIST *, _in_ ITEM_PARAMS *, _in_ MS_STATUS) = ItemPositionNfy;
	/* create the params bag for the item */
    memset(&params, 0, sizeof(params));

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION;
		break;
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_ABR_LIVE_ACT_GET_POSITION;
		params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
		params.pos.from_where = p_get_pos->ref_pos;
		params.pos.type = MS_POSITION_TYPE_BY_TIME;
		if(p_get_pos->ref_pos != MS_REF_POINT_INVALID){
			item_pos_nfy = ItemSignedPositionNfy;
		}
		break;
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
#if defined HIJACK_CONNECTION_FOR_TESTING

		/* temp solution as there is no set speed for this chain, but we hijack normal playabck.*/
		XDEBUG_TRACE1_0("implement empty get position");
		SendNfyPosition(p_get_pos->xcon, XFALSE, MS_STATUS_OK, 0);
		return;
		break;
#else
		MS_ASSERT_ZERO("Not implemented");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
#endif /* HIJACK_CONNECTION_FOR_TESTING */
	    case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_POSITION;
	    break;

	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
#ifdef ENABLE_DYNAMIC
	if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK)
	{
	    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_get_pos->xcon);
	    if (p_splicer == NULL)
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	    }
	    p_splicer->ItemDoActionList(p_get_pos->xcon,&action_list,NULL,SplicerPositionNfy);
	}
	else
	{
#endif
	p_item->DoActionList(&action_list, &params, item_pos_nfy);
#ifdef ENABLE_DYNAMIC
	}
#endif
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get position failed");
	SendNfyPosition(p_get_pos->xcon,
			XTRUE, ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetDuration(_in_ MS_REQ_GET_DUR *p_get_dur)
/*!<
  \Description: get item duration
  \Parameters:
  \- p_get_dur: pointer to get_dur request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetDuration");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_dur->xcon);
    ITEM_ACTION_LIST action_list;

    MS_ASSERT (p_item != NULL);

    action_list.xcon_type = p_item->GetXconType();
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_DURATION;
	    break;
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_ABR_LIVE_ACT_GET_DURATION;
	    break;
	default:
	    XDEBUG_ERR1_1("get duration is not supported for xcon type: %d",p_item->GetXconType());
	    MS_ASSERT_ZERO("Not implemented");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	    break;
    }
    p_item->DoActionList(&action_list, NULL, ItemDurationNfy);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get duration failed");
	SendNfyDuration(p_get_dur->xcon,
			ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSetBitRate(_in_ MS_REQ_SET_BITRATE *p_set_bitrate)
/*!<
  \Description: set_bitrate of the streaming (set the item params for that)
  \Parameters:
  \- p_set_bitrate: pointer to set bitrate struct
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetBitRate");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_set_bitrate->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_BITRATE;
    params.bit_rate.sample_interval_window = p_set_bitrate->sample_interval_window;
    params.bit_rate.bps_bitrate = p_set_bitrate->bps_bitrate;
    params.bit_rate.granularity_quantum = p_set_bitrate->granularity_quantum;

    /* verify that the given bit rate aparams are  not "0",
       as with "0" we can't perform the bit rate correction */
    if ((p_set_bitrate->sample_interval_window == 0) ||
	(p_set_bitrate->bps_bitrate == 0) ||
	(p_set_bitrate->granularity_quantum == 0))
    {
	MS_ASSERT_ZERO("one of the given bitrate params is 0 !!");
	XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
    }

    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_FILE_TRANSFER:
			action_list.xcon_type = MS_XCON_TYPE_FILE_TRANSFER;
			action_list.actions_bit_map = (uint32_t)E_ITEM_FILE_TRANSFER_ACT_SET_BITRATE;
			break;
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
			action_list.xcon_type = MS_XCON_TYPE_TRANSFER_TO_NET;
			action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_SET_BITRATE;
			break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, &params, ItemBitRateSet);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("set bit rate failed");

	SendNfyBitRate(p_set_bitrate->xcon,
		       XTRUE,
		       ms_status,
		       p_set_bitrate->bps_bitrate);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetBitRate(_in_ MS_REQ_GET_BITRATE *p_get_bitrate)
/*!<
  \Description: get the actual bitrate of the streaming (set the item params for that)
  \Parameters:
  \- p_set_bitrate: pointer to get bitrate struct
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetBitRate");

    MS_STATUS        ms_status = MS_STATUS_OK;
    ITEM            *p_item = ITEM_MGR::GetItemByXcon(p_get_bitrate->xcon);
    ITEM_ACTION_LIST action_list;

    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_FILE_TRANSFER:
			action_list.xcon_type = MS_XCON_TYPE_FILE_TRANSFER;
			action_list.actions_bit_map =
		    (uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_BITRATE;
			break;
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
			action_list.xcon_type = MS_XCON_TYPE_TRANSFER_TO_NET;
			action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_GET_BITRATE;
			break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, NULL, ItemBitRateNfy);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("GetBitRate Failed");
	SendNfyBitRate(p_get_bitrate->xcon,
		       XFALSE,
		       ms_status,
		       0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSavePrivateData(_in_ MS_REQ_SAVE_PDATA *p_save_pdata)
/*!<
  \Description: save private data
  \Parameters:
  \- p_save_pdata: pointer to save_pdata request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSavePrivateData");

    ITEM_PARAMS params;
    ITEM_ACTION_LIST action_list;
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_save_pdata->xcon);
    if (p_item != NULL)
    {
	/* create the pmt param bag */
	memset(&params, 0, sizeof(params));
	params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_PMT;
	params.pmt.size = p_save_pdata->size;
	params.pmt.data = p_save_pdata->p_data;

	/* create the action */
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_RECORD;
	action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_SAVE_PMT;

	if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_BDL_RECORD)
	{
	    /* Replace this with an XERR_RAISE, once we can afford the assert */
	    SendFinishedSavingPrivateData(
		    p_save_pdata->xcon,
		    MS_STATUS_OK);
	    return;
	}

	/* Do the action */
	p_item->DoActionList(&action_list, &params, PrivateDataSaved);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("save private data failed");
	/* record error status */
	SendFinishedSavingPrivateData(
	    p_save_pdata->xcon,
	    ms_status);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleAddPmtToRecordedFile(_in_ MS_REQ_ADD_PMT *p_add_pmt)
/*!<
  \Description: Add PMT to stream
  \Parameters:
  \- p_add_pmt: pointer to the PMT info
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAddPmtToRecordedFile");

    ITEM_PARAMS params;
    ITEM_ACTION_LIST action_list;
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_add_pmt->xcon);
    if (p_item != NULL)
    {
	/* create the pmt param bag */
	memset(&params, 0, sizeof(params));
	params.add_pmt.size		 = p_add_pmt->size;
	params.add_pmt.p_pmt		 = p_add_pmt->p_pmt;
	params.add_pmt.pid		 = p_add_pmt->pid;
	params.add_pmt.frequency	 = p_add_pmt->frequency;
	/* The CB function to perform the PMT blob encryption by */
	params.add_pmt.pmt_encryption_func = EncryptDataBlobCB;

	params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_RECORDING_PMT_INFO;

	/* create the action */
	action_list.xcon_type = p_item->GetXconType();

	if(action_list.xcon_type == MS_XCON_TYPE_LOCAL_RECORD)
	{
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_ADD_PMT_TO_STREAM;
	}
	else
	{
	    XDEBUG_ERR1_0("currently add pmt to stream implemented for local recording only");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* Do the action */
	p_item->DoActionList(&action_list, &params, PmtAddedToRecordedFile);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("add PMT to stream has failed");
	/* record error status */
	FinishedAddingPMTToRecording(p_add_pmt->xcon,
				     MS_STATUS_ERROR);
    }
    return;
}


/*---------------------------------------------------------------------------*/
void MS_MOR::HandleAdvanceFrames(_in_ MS_REQ_ADVANCE_FRAMES *p_advance_frames)
/*!<
  \Description: Advances frames in a specific playback item.
  \Parameters:
  \- p_advance_frames: pointer to advance_frames request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAdvanceFrames");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_advance_frames->xcon);
    if (p_item != NULL)
    {
	/* this function not supported */
	XDEBUG_ERR1_0("AdvanceFrames not supported\n");
	XERR_RAISE(ms_status, MS_STATUS_NOT_IMPLEMENTED);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	SendNfyFramesAdvanced(p_advance_frames->xcon,
			      ms_status);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleStartMonitor(_in_ MS_REQ_MONITOR *p_monitor)
/*!<
  \Description: add monitor.
  \Parameters:
  \- p_add_monitor: pointer to add_monitor request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartMonitor");

    MS_STATUS            ms_status = MS_STATUS_OK;
    ITEM                 *p_item;
    MS_ITEM_EVENT        ms_item_event;
    ITEM_MONITOR_REQUEST monitor_req;
    MS_MONITOR_CLIENT    client_copy;

    /* find this monitor ID */
    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    /* make sure we can find the monitor */
    if (EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId) >=
	MAX_MONITOR_CLIENTS)
    {
	MS_ASSERT_ZERO("cannot find monitor");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_API- starting monitor with id %d at index %d",
		    p_monitor->monitorId,
		    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId));

    memcpy (&client_copy,
	    &MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId)],
	    sizeof (MS_MONITOR_CLIENT));

    /* release semaphore now, before we pass request to item and we have no
       idea what could happen... */
    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

    /* validate item */
    p_item = ITEM_MGR::GetItemByXcon(client_copy.xcon);
    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    /* prepare request data */
    switch (client_copy.monitorRequest.type)
    {
	/* to check if can improve - the block appears twice... */
	case MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION:
	    monitor_req.type = E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION;
	    monitor_req.min_time_between_notifications =
		client_copy.monitorRequest.min_time_between_notifications;
	    monitor_req.is_min_time_defined =
		client_copy.monitorRequest.is_min_time_defined;
	    monitor_req.max_time_between_notifications =
		client_copy.monitorRequest.max_time_between_notifications;
	    monitor_req.is_max_time_defined =
		client_copy.monitorRequest.is_max_time_defined;
	    monitor_req.u.notify_msec_position_change =
		client_copy.monitorRequest.data.notify_msec_position_change;
	    break;

	case MS_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES:
	    monitor_req.type = E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES;
	    monitor_req.min_time_between_notifications =
		client_copy.monitorRequest.min_time_between_notifications;
	    monitor_req.is_min_time_defined =
		client_copy.monitorRequest.is_min_time_defined;
	    monitor_req.max_time_between_notifications =
		client_copy.monitorRequest.max_time_between_notifications;
	    monitor_req.is_max_time_defined =
		client_copy.monitorRequest.is_max_time_defined;
	    monitor_req.u.notify_bytes_progressed =
		client_copy.monitorRequest.data.notify_bytes_progressed;
	    break;

	case MS_MONITOR_TYPE_INVALID:
	case MS_MONITOR_TYPE_LAST:
	    XDEBUG_ERR1_0("illegal notification request\n");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    ms_status = p_item->StartMonitor (p_monitor->monitorId,&monitor_req);

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("No filter can generate the required notification");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    /* send a notification with error status.
       client does not have to stop this monitor */
    /* if the monitor ID was not found, we cannot send back any error..*/
   if ((ms_status != MS_STATUS_OK) &&
	(client_copy.monitorId != 0) &&
	client_copy.callback )
   {
       ms_item_event.type = MS_ITEM_EVENT_MONITOR_STOPPED;

       SendNfyItemMonitor(client_copy.xcon,
			  client_copy.callback,
			  client_copy.monitorId,
			  ms_status,
			  &ms_item_event);
   }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleStopMonitor(_in_ MS_REQ_MONITOR *p_monitor)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStopMonitor");

    MS_STATUS            ms_status = MS_STATUS_OK;
    ITEM                 *p_item;
    MS_ITEM_EVENT        ms_item_event;
    ITEM_MONITOR_TYPE    item_monitor_type = E_ITEM_MONITOR_TYPE_INVALID;
    MS_MONITOR_CLIENT    client_copy;

    /* find this monitor ID */
    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    /* make sure we can find the monitor */
    if (EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId) >=
	MAX_MONITOR_CLIENTS)
    {
	MS_ASSERT_ZERO("cannot find monitor");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    memcpy (&client_copy,
	    &MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId)],
	    sizeof (MS_MONITOR_CLIENT));

    XDEBUG_TRACE1_3("-MS_API- stopping monitor with id %d at index %d, xcon = %d.",
		    p_monitor->monitorId,
		    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId),
		    client_copy.xcon);

    /* release semaphore now, before we pass request to item and we have no
       idea what could happen... */
    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

    /* validate item */
    p_item = ITEM_MGR::GetItemByXcon(client_copy.xcon);
    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    /* pass request to item */
    switch (client_copy.monitorRequest.type)
    {
	case MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION:
	    item_monitor_type = E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION;
	    break;
	case MS_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES:
	    item_monitor_type = E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES;
	    break;
	case MS_MONITOR_TYPE_INVALID:
	case MS_MONITOR_TYPE_LAST:
	    XDEBUG_ERR1_0("illegal notification request\n");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    ms_status = p_item->StopMonitor (
	p_monitor->monitorId,
	item_monitor_type);

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("Monitor stopping failed");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    /* send a notification with stop status */
    ms_item_event.type = MS_ITEM_EVENT_MONITOR_STOPPED;

    /* if the monitor ID was not found, we cannot send back any error..*/
    if ((client_copy.monitorId != 0) && client_copy.callback)
    {
	SendNfyItemMonitor(client_copy.xcon,
			   client_copy.callback,
			   client_copy.monitorId,
			   ms_status,
			   &ms_item_event);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetFileTransferInfo(
    _in_ MS_REQ_GET_FILE_TRANSFER_INFO *p_get_ft_info)
/*!<
  \Description: get file transfer info. Currently implemented only for PDL xcon.
  \Parameters:
  \- p_get_ft_info: pointer to get_ft_info request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetFileTransferInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_ft_info->xcon);
    ITEM_ACTION_LIST action_list;

    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_FILE_TRANSFER_INFO;
    params.ft_info.type = p_get_ft_info->ft_info_type;

    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.xcon_type = MS_XCON_TYPE_FILE_TRANSFER;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_FILE_TRANSFER_INFO;
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		break;

	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
		case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_IMPLEMENTED);
		break;
	}
	p_item->DoActionList(&action_list, &params, FileTransferInfoNfy);

    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get file transfer info failed");
	SendNfyFileTransferInfo(p_get_ft_info->xcon,
				ms_status,
				&(params.ft_info));
    }
}


/*---------------------------------------------------------------------------*/
void MS_MOR::HandlePmtProcessingComplete (
    _in_ MS_REQ_PMT_PROCESSING_DONE *p_pmt_processing_done)
/*!<
  \Description: get file transfer info. Currently implemented only for PDL xcon.
  \Parameters:
  \- p_get_ft_info: pointer to get_ft_info request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePmtProcessingComplete");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_pmt_processing_done->xcon);
    ITEM_ACTION_LIST action_list;

    XDEBUG_TRACE1_1("xcon = %d", p_pmt_processing_done->xcon);

    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_PMT_PROCESSING_COMPLETE;
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		break;

	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_IMPLEMENTED);
		break;
	}
	p_item->DoActionList(&action_list, NULL, PmtProcessingCompleteNfy);

    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("pmt processing done failed");
	SendNfyPmtProcessingComplete(p_pmt_processing_done->xcon,
				     ms_status);
    }
}

/*!<
  \Description: refreshes the stream based on the component type
  \Parameters:
  \- p_stream_refresh_params: pointer to p_stream_refresh_params request
  \Returns:
  \*---------------------------------------------------------------------------*/
void MS_MOR::HandleTriggerRefreshStream(_in_ MS_REQ_TRIGGER_REFRESH_STREAM *p_stream_refresh_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleTriggerRefreshStream");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_stream_refresh_params->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.refresh_stream_params.comp_type = p_stream_refresh_params->comp_type;
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_REFRESH_STREAM;

    if (p_item != NULL)
    {
        action_list.xcon_type = p_item->GetXconType();

        XDEBUG_TRACE1_1("Xconnection type %s",MS_COMMON::XconTypeToString(action_list.xcon_type));
        switch (action_list.xcon_type)
        {
            case MS_XCON_TYPE_PLAY_USER_CONTENT:
            action_list.actions_bit_map =
                (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_TRIGGER_REFRESH_STREAM;
            break;

            default:
            MS_ASSERT_ZERO("Not implemented");
            XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
            break;
        }
        p_item->DoActionList(&action_list, &params, ItemTriggerRefreshStream);
    }
    else
    {
        MS_ASSERT_ZERO("can't find item with that xcon");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("refresh stream failed");
        SendNfyTriggerRefreshStream(p_stream_refresh_params->xcon,p_stream_refresh_params->comp_type,ms_status);
    }
}

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
/*!<
  \Description: Gets the segment start time
  \Parameters:
  \- p_dash_seg_time_params: pointer to p_dash_seg_time_params request
  \Returns:
  \*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetDashSegTime(_in_ MS_REQ_GET_DASH_SEG_TIME *p_dash_seg_time_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetDashSegTime");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_dash_seg_time_params->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.uc_params.dash_seg_time = p_dash_seg_time_params->seg_timeline;
    params.uc_params.uc_params_bitmask = E_UC_PARAM_TYPE_DASH_SEG_TIME;
    params.params_bit_mask = (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

    if (p_item != NULL)
    {
        action_list.xcon_type = p_item->GetXconType();

        XDEBUG_TRACE1_1("Xconnection type %s",MS_COMMON::XconTypeToString(action_list.xcon_type));
        switch (action_list.xcon_type)
        {
            case MS_XCON_TYPE_PLAY_USER_CONTENT:
            action_list.actions_bit_map =
                (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_DASH_SEG_TIMELINE;
            break;

            default:
            MS_ASSERT_ZERO("Not implemented");
            XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
            break;
        }
        p_item->DoActionList(&action_list, &params, ItemDashSegTimeNfy);
    }
    else
    {
        MS_ASSERT_ZERO("can't find item with that xcon");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("refresh stream failed");
        SendNfyDashSegTime(p_dash_seg_time_params->xcon,p_dash_seg_time_params->seg_timeline);
    }
}

void MS_MOR::HandleGetDiagnosticsInfo(_in_ MS_REQ_GET_DIAGNOSTICS_INFO *p_ms_diag_info_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetDiagnosticsInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_ms_diag_info_params->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.uc_params.ms_diag_info = p_ms_diag_info_params->diag_info;
    params.uc_params.uc_params_bitmask = E_UC_PARAM_TYPE_GET_DIAGNOSTICS;
    params.params_bit_mask = (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

    if (p_item != NULL)
    {
        action_list.xcon_type = p_item->GetXconType();

        XDEBUG_TRACE1_1("Xconnection type %s",MS_COMMON::XconTypeToString(action_list.xcon_type));
        switch (action_list.xcon_type)
        {
            case MS_XCON_TYPE_PLAY_USER_CONTENT:
            action_list.actions_bit_map =
                (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_DIAGNOSTIC_INFO;
            break;

            default:
            MS_ASSERT_ZERO("Not implemented");
            XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
            break;
        }
        p_item->DoActionList(&action_list, &params, ItemMSDiagnosticInfoNfy);
    }
    else
    {
        MS_ASSERT_ZERO("can't find item with that xcon");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("Get Diagnostics Info failed");
        SendNfyMSDiagnosticInfo(p_ms_diag_info_params->xcon,p_ms_diag_info_params->diag_info);
    }
}

void MS_MOR::HandleSetNewPeriodStreamPids(_in_ MS_REQ_SET_NEW_PERIOD_STREAM_PIDS *p_new_period_stream_pids)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetNewPeriodStreamPids");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_new_period_stream_pids->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.uc_params.pids_info = p_new_period_stream_pids->pids_info;
    params.uc_params.uc_params_bitmask = E_UC_PARAM_TYPE_SET_NEW_PERIOD_STREAM_PIDS;
    params.params_bit_mask = (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

    if (p_item != NULL)
    {
        action_list.xcon_type = p_item->GetXconType();

        XDEBUG_TRACE1_1("multiperiod_dbg: Xconnection type %s",MS_COMMON::XconTypeToString(action_list.xcon_type));
        switch (action_list.xcon_type)
        {
            case MS_XCON_TYPE_PLAY_USER_CONTENT:
            action_list.actions_bit_map =
                (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_NEW_PERIOD_STREAM_PIDS;
            break;

            default:
            MS_ASSERT_ZERO("Not implemented");
            XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
            break;
        }
        p_item->DoActionList(&action_list, &params, NULL);
    }
    else
    {
        MS_ASSERT_ZERO("can't find item with that xcon");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("Set New period stream failed");
    }
}

#endif

#ifdef ENABLE_DYNAMIC
/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSwitchPointDef (
    _in_ MS_REQ_SWITCH_POINT_DEF *p_switch_point_def_params)
/*!<
  \Description: defines a switch point.
  \Parameters:
  \- p_switch_point_def_params: pointer to switch point def
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSwitchPointDef");
    MS_STATUS ms_status = MS_STATUS_OK;
    SPLICER_SWITCH_POINT_DEFINITION switch_point ;

    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_switch_point_def_params->main_asset);

    XDEBUG_TRACE1_1("main_asset xcon= %d", p_switch_point_def_params->main_asset);

    if (p_splicer != NULL)
    {
        CopyMsmSwichDefToSplicerSwitchDef(p_switch_point_def_params, &switch_point);

        ms_status = p_splicer->SwitchPointDef(&switch_point);
        XERR_GO(MS_STATUS_OK == ms_status);
    }
    else
    {
        MS_ASSERT_ZERO("can't find item with that xcon");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
    MS_ASSERT_ZERO("Switch point def failed");
    }
}

void MS_MOR::HandleCancelSwitchPointDef(XCONNECTION main_asset_xcon,
                                        uint32_t from_playlist_entry_id,
                                        uint32_t to_playlist_entry_id)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCancelSwitchPointDef");
    MS_STATUS   ms_status;
    SPLICER     *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_xcon);

    if (NULL == p_splicer)
    {
        MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    p_splicer->CancelSwitchPointDef(from_playlist_entry_id, to_playlist_entry_id);

XDEBUG_EXIT_POINT:
    return;
}

void MS_MOR::HandleHalt(XCONNECTION main_asset_xcon,
                           MS_SPLICING_HALT_CALLBACK halt_callback,
                           _in_ ITEM_PARAMS *p_params,
                           _in_ const void *p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleHalt");
    MS_STATUS           ms_status;
    SPLICER             *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_xcon);
    ITEM_ACTION_LIST    action_list;

    if (NULL == p_splicer)
    {
        MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
    MS_MCP_SetHaltListener(main_asset_xcon, halt_callback);
    MS_MCP_SetHaltPrivateData(main_asset_xcon,p_private_data);

    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY |
    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO |
    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO ;

    p_splicer->ItemUndoActionList(main_asset_xcon, &action_list, SplicerConnectionHalted);

XDEBUG_EXIT_POINT:
    return;
}

void MS_MOR::HandleResume(XCONNECTION main_asset_xcon,
                          _in_ ITEM_PARAMS *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResume");
    MS_STATUS         ms_status;
    SPLICER         *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_xcon);

    if (NULL == p_splicer)
    {
        MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    p_splicer->ItemGetParams(main_asset_xcon,
                             SplicerHandleResumeWithItemParams);

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSubstitutionReset (
    _in_ XCONNECTION xcon)
/*!<
  \Description: defines a switch point.
  \Parameters:
  \- xcon: the connection of the main asset
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSubstitutionReset");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("main asset xcon=%d", xcon);

    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(xcon);

    if (p_splicer != NULL)
    {
        p_splicer->SubstitutionReset();
    }
    else
    {
        MS_ASSERT_ZERO("can't find item with that xcon");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("reset substitution failed");
    }
}

void MS_MOR::HandleIsSwitchPointDefTooLate(XCONNECTION     main_asset,
                          uint32_t                         from_playlist_entry_id,
                          uint32_t                         to_playlist_entry_id,
                          MS_SHREC_POSITION_MSEC           shrec_msec_position,
                          MS_SHREC_POSITION_PACKET_NUM     shrec_packet_number,
                          MS_SPLICING_IS_TOO_LATE_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleIsSwitchPointDefTooLate");
    XI64                      shrec_msec_position_XI64;
    XI64                      shrec_packet_number_XI64;
    SPLICER              *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset);
    MS_STATUS                 ms_status ;
    /* item is used here just for assert purposes */
    ITEM                      *p_item    = ITEM_MGR::GetItemByXcon(main_asset);

    if (NULL == p_item)
    {
        MS_ASSERT_ZERO("item with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
    MS_ASSERT(MS_XCON_TYPE_LOCAL_PLAYBACK == p_item->GetXconType());

    if (NULL == p_splicer)
    {
        MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
    MSUTILS::xint64_t_to_XI64(&shrec_msec_position, &shrec_msec_position_XI64);
    MSUTILS::xint64_t_to_XI64(&shrec_packet_number, &shrec_packet_number_XI64);
    MS_MCP_SetIsSwitchDefTooLateListener(main_asset, callback);
    p_splicer->IsSwitchPointDefTooLate(from_playlist_entry_id,
                       to_playlist_entry_id,
                       shrec_msec_position_XI64,
                       shrec_packet_number_XI64,
                       IsSwitchPointDefTooLateCB);
XDEBUG_EXIT_POINT:
    return;
}

void MS_MOR::HandleSetStartLiveInSubstParams(XCONNECTION     main_asset,
                        uint32_t                 starting_subst_entry_id,
                        XBOOL                    is_start_subst_offset_valid,
                        XI64                     shrec_msec_position)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetStartLiveInSubstParams");
    SPLICER         *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset);
    MS_STATUS       ms_status ;
    /* item is used here just for assert purposes */
    ITEM            *p_item    = ITEM_MGR::GetItemByXcon(main_asset);

    XDEBUG_TRACE1_5("main_asset_mcon=%d,starting_subst_entry_id=%d, is_start_subst_offset_valid=%d, shrec_msec_position=(%ld,%lu)",
            main_asset,
            starting_subst_entry_id,
            is_start_subst_offset_valid,
            MSUTILS::XI64Hi(&shrec_msec_position),
            MSUTILS::XI64Low(&shrec_msec_position));

    if (NULL == p_item)
    {
        MS_ASSERT_ZERO("item with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
    MS_ASSERT(MS_XCON_TYPE_LOCAL_PLAYBACK != p_item->GetXconType());

    if (NULL == p_splicer)
    {
        MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    p_splicer->SetStartLiveInSubstParams(starting_subst_entry_id,
                         is_start_subst_offset_valid,
                         shrec_msec_position);

XDEBUG_EXIT_POINT:
    return;
}

void MS_MOR::IsSwitchPointDefTooLateCB(XCONNECTION main_asset,
                    uint32_t   from_playlist_entry_id,
                    uint32_t   to_playlist_entry_id,
                    MS_STATUS  status,
                    int32_t    speed,
                    XBOOL      is_valid)
{
    MS_SPLICING_IS_TOO_LATE_CALLBACK is_too_late_callback;
    MS_MSG msg;

    MS_MCP_GetIsSwitchDefTooLateListener(main_asset, &is_too_late_callback);

    msg.type = E_MS_MSG_TYPE_NFY_IS_SWITCH_POINT_DEF_TOO_LATE;
    msg.h_media_connection = main_asset;
    msg.u.nfy_is_switch_point_def_too_late.from_playlist_entry_id_too_late = from_playlist_entry_id;
    msg.u.nfy_is_switch_point_def_too_late.to_playlist_entry_id_too_late   = to_playlist_entry_id;
    msg.u.nfy_is_switch_point_def_too_late.is_valid                        = is_valid;
    msg.u.nfy_is_switch_point_def_too_late.speed                           = speed;
    msg.u.nfy_is_switch_point_def_too_late.callback                        = is_too_late_callback;
    msg.u.nfy_is_switch_point_def_too_late.status                          = status;

    FRONTEND_CallNfyFunc(APIFrontEndCallback, NULL, &msg, sizeof(msg));
}


/**
 * @brief Callback for handling connection halted action list
 * @param p_this splicer which the event that raise the event belongs to
 * @param p_item item on which the event has occurred
 * @param xcon   the item xcon
 * @param p_event the event which occurred
 */
void MS_MOR::SplicerConnectionHalted(
                _in_ SPLICER           *p_splicer,
                _in_ XCONNECTION	   xcon,
                _in_ ITEM_ACTION_LIST *p_action_list,
                _in_ MS_STATUS         result)
{
    void * p_private_data;
    MS_MSG msg;
    MS_SPLICING_HALT_CALLBACK halt_cb ;
    MS_MCP_GetHaltListener(xcon, &halt_cb);
    MS_MCP_GetHaltPrivateData(xcon, &p_private_data);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_HALTED;
    msg.h_media_connection = (XCONNECTION) xcon;
    msg.u.nfy_halted.halt_callback = halt_cb;
    msg.u.nfy_halted.p_private_data = p_private_data;
    msg.u.nfy_halted.status = result;
    FRONTEND_CallNfyFunc(APIFrontEndCallback, NULL, &msg, sizeof(msg));
}

void MS_MOR::PrepareRunPlaybackActionListByItemParams(ITEM_ACTION_LIST *p_action_list, ITEM_PARAMS  *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareRunPlaybackActionListByItemParams");

    memset(p_action_list, 0, sizeof(ITEM_ACTION_LIST));

    p_action_list->xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;

    /* run -  relevant actions: */

    if (XBOOLIFY(p_params->params_bit_mask &
        (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
        p_params->is_video_added)
    {
        p_action_list->actions_bit_map =
            (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
         (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
         p_params->is_audio_added)
    {
        p_action_list->actions_bit_map |=
            (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO;
    }
    if(p_action_list->actions_bit_map == 0 )
    {
        XDEBUG_WARN1_0("No audio or video in stream ??? ");
    }

    p_action_list->actions_bit_map |= (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY;
}

/**
 * @brief Callback for handling connection resumed action list
 * @param p_this splicer which the event that raise the event belongs to
 * @param p_item item on which the event has occurred
 * @param xcon   the item xcon
 * @param p_event the event which occurred
 */

 void MS_MOR::SplicerHandleResumeWithItemParams(
    _in_ SPLICER      *p_splicer,
    _in_ XCONNECTION   xcon,
    _in_ ITEM_PARAMS  *p_params,
    _in_ MS_STATUS     result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerHandleResumeWithItemParams");

    ITEM_ACTION_LIST  action_list;

    PrepareRunPlaybackActionListByItemParams(&action_list,p_params);

    p_splicer->ItemDoActionList(xcon, &action_list, NULL, SplicerConnectionResumed);
}

void MS_MOR::SplicerConnectionResumed(
    _in_ SPLICER            *p_this,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ ITEM_PARAMS        *p_out_params,
    _in_ MS_STATUS          result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerConnectionResumed");
    XDEBUG_TRACE1_1("xcon=%d",xcon);
}

void MS_MOR::CopyMsmSwichDefToSplicerSwitchDef(const MS_REQ_SWITCH_POINT_DEF *p_msm_switch_def,
                                              SPLICER_SWITCH_POINT_DEFINITION *p_splicer_switch_def)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CopyMsmSwichDefToSplicerSwitchDef");

    p_splicer_switch_def->from_xcon = p_msm_switch_def->from_xcon;
    p_splicer_switch_def->to_xcon = p_msm_switch_def->to_xcon;
    p_splicer_switch_def->from_playlist_entry_id = p_msm_switch_def->from_playlist_entry_id;
    p_splicer_switch_def->to_playlist_entry_id = p_msm_switch_def->to_playlist_entry_id;

    MS_ASSERT(p_msm_switch_def->from_transition_point.data_type_bitmask & MS_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS);
    CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->from_transition_point),
                                                  &(p_splicer_switch_def->from_transition_point));

    MS_ASSERT(p_msm_switch_def->to_transition_point.data_type_bitmask & MS_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS);
    CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->to_transition_point),
                                                  &(p_splicer_switch_def->to_transition_point));

    MS_ASSERT(p_msm_switch_def->main_transition_point.data_type_bitmask & MS_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS);
    CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->main_transition_point),
                                                  &(p_splicer_switch_def->main_transition_point));

    CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->to_asset_estimated_end_transition_point),
                                                  &(p_splicer_switch_def->to_asset_estimated_end_transition_point));

    CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->from_asset_estimated_start_transition_point),
                                                  &(p_splicer_switch_def->from_asset_estimated_start_transition_point));

}

void MS_MOR::CopyMsmTrasitionPointToSplicerTransitionPoint(const MS_SPLICING_TRANSITION_POINT_DEFINITION *p_msm_trans_point,
                                                          SPLICER_TRANSITION_POINT_DEFINITION *p_splicer_trans_point)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CopyMsmTrasitionPointToSplicerTransitionPoint");

    XDEBUG_TRACE3_0("in");

    p_splicer_trans_point->data_type_bitmask = SPLICER_TRANSITION_POINT_DATA_TYPE_INVALID;

    /* make sure we have PTS as is any switch def should be a PTS*/
    if (p_msm_trans_point->data_type_bitmask & MS_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS)
    {
        p_splicer_trans_point->data_type_bitmask |= (uint32_t) SPLICER_TRANSITION_POINT_DATA_TYPE_PTS;
        MSUTILS::xint64_t_to_XI64(&(p_msm_trans_point->pts), &(p_splicer_trans_point->pts));
    }

    if (p_msm_trans_point->data_type_bitmask & MS_SPLICER_TRANSITION_POINT_DATA_TYPE_PACKET_NUMBER)
    {
        p_splicer_trans_point->data_type_bitmask |= (uint32_t) SPLICER_TRANSITION_POINT_DATA_TYPE_PACKET_NUMBER;
        MSUTILS::xint64_t_to_XI64(&(p_msm_trans_point->shrec_packet_number), &(p_splicer_trans_point->packet_number));
    }

    if (p_msm_trans_point->data_type_bitmask & MS_SPLICER_TRANSITION_POINT_DATA_TYPE_SHREC_TIME_OFFSET)
    {
        p_splicer_trans_point->data_type_bitmask |= (uint32_t) SPLICER_TRANSITION_POINT_DATA_TYPE_TIME;
        MSUTILS::xint64_t_to_XI64(&(p_msm_trans_point->shrec_msec_position), &(p_splicer_trans_point->pos_time));
    }

    p_splicer_trans_point->is_estimated_packet_time = XFALSE ;

    if (p_msm_trans_point->data_type_bitmask & MS_SPLICER_TRANSITION_POINT_DATA_TYPE_IS_ESTIMATED_PACKET_TIME)
    {
        if (p_msm_trans_point->is_estimated_packet_time)
        {
            p_splicer_trans_point->is_estimated_packet_time = XTRUE ;
        }
        else
        {
            p_splicer_trans_point->is_estimated_packet_time = XFALSE ;
        }
    }

}
#endif /*ENABLE_DYNAMIC*/

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleUpdateMulticast (
    _in_ MS_REQ_MULTICAST_UPDATE *p_update_multicast)
/*!<
  \Description: Update multicast addresses
  \Parameters:
  \- p_update_multicast: pointer to multicast request's data
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUpdateMulticast");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_update_multicast->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    params.net_descriptors.p_multicast_request = p_update_multicast->p_data;
    params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_MULTICAST_REQUEST;

    if (p_item != XNULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
		action_list.xcon_type = MS_XCON_TYPE_UDP_TO_DEMUX;
		action_list.actions_bit_map = (uint32_t)E_ITEM_UDP_CLIENT_ACT_UPDATE_MULTICAST;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	    case MS_XCON_TYPE_PLAYBACK_TO_CD:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, &params, ItemMulticastUpdated);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("updating multicast failed");

	SendNfyMulticast(p_update_multicast->xcon,
			 ms_status,
			 p_update_multicast->p_data);
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::CheckSupportOfXconType(MS_XCON_TYPE xcon_type)
/*!<
  \Description: Check that requested xcon type is supported by this version
  (or this specific build) of MediaStreamer.
  \Parameters:
  \- xcon_typs  : xconnection type
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckSupportOfXconType");
    MS_STATUS ms_status = MS_STATUS_OK;

#ifndef ENABLE_PVR
    if (xcon_type == MS_XCON_TYPE_LOCAL_RECORD ||
	xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK ||
	xcon_type == MS_XCON_TYPE_LOCAL_BDL_RECORD)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without pvr "
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef MS_ENABLE_PLAY_FROM_NON_TS
	if (xcon_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without Non TS"
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_STREAM_FROM_NETWORK
    if (xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without stream "
		       "from network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_UDP_CLIENT
    if ((xcon_type == MS_XCON_TYPE_UDP_CLIENT) ||
	(xcon_type == MS_XCON_TYPE_UDP_TO_DEMUX))
    {
	MS_ASSERT_ZERO("this mediastreamer was built without udp "
		       "client capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    if (xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)

    {
	MS_ASSERT_ZERO("this mediastreamer was built without playback "
		       "from horizontal network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif /* ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */

#ifndef ENABLE_STREAM_TO_NETWORK
    if (xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK || xcon_type == MS_XCON_TYPE_LIVE_TO_NET)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without playback "
		       "to network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
    if(xcon_type == MS_XCON_TYPE_PLAYBACK_TO_CD)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without playback to cd capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_LIVE_STREAMING_PASSTHROUGH_CD
    if(xcon_type == MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without live to cd capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_NETWORK_CLIENT
    if (xcon_type == MS_XCON_TYPE_CLIENT_VOD)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without client "
		       "network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_NETWORK_SERVER
    if (xcon_type == MS_XCON_TYPE_SERVER_PLAYBACK)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without server "
		       "network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_DISK
    if (xcon_type == MS_XCON_TYPE_DISK_COPY)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without disk "
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_FT
    if (xcon_type == MS_XCON_TYPE_FILE_TRANSFER)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without file transfer"
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_ABR
    if ((xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE) || (xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
    {
	MS_ASSERT_ZERO("this mediastreamer was built without ABR live or VOD"
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

#endif

#ifndef MS_STREAM_EXPORT_MOR
    if (xcon_type == MS_XCON_TYPE_SERVER_EXPORT)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without server "
		       "export capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif
/*Tarun: Added support for HSS*/
#ifndef ENABLE_SMOOTH_STREAMING
if (xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without smooth "
		       "streaming HSS capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif
/*Tarun: Added support for HSS*/

#ifndef ENABLE_EVOLUTION_TRANSCODING
    if ((xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) ||
	(xcon_type == MS_XCON_TYPE_TRANSCODE_TO_DISK))
    {
	MS_ASSERT_ZERO("this mediastreamer was built without transcoding "
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_TRANSFER_TO_NET
    if (xcon_type == MS_XCON_TYPE_TRANSFER_TO_NET)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without transfer to net"
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif


XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
		XDEBUG_ERR1_2("xcon type %d (%s), is not supported", xcon_type, MS_COMMON::XconTypeToString(xcon_type));
    }
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::MsAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
/*!<
  \Description: This function runs on the frontend server callback, and passes MS
  requests up to the client.
  \Parameters:
  \- nfy_data  :  data specific for each request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsAPIFrontEndCallback");
    NFY_MSG		*p_req	    = NULL;
    char	*p_pmt;
    char	*p_ecm;
    MS_PRIVATE_DATA      ms_private_data;
    MS_MULTICAST_REQUEST multicast_req;
    char ecm_packet_title[25]		  = "------ECM-frontend-----";
	xint64_t rx, tx, offset;

    p_req = (NFY_MSG*)nfy_data.data.nfy_requested_data.p_arg;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_FRONTEND_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(NFY_MSG) ||
	      ((p_req->tag == E_MS_NFY_PMT) && ((nfy_data.data.nfy_requested_data.arg_size) < (int)(sizeof(NFY_MSG)+ MAX_PMT_SIZE ))) ||
	      ((p_req->tag == E_MS_NFY_ECM) && (nfy_data.data.nfy_requested_data.arg_size) < (int)(sizeof(NFY_MSG)+ MAX_ECM_SIZE )));

    MS_ASSERT((p_req->tag >= E_MS_NFY_TAG_INVALID) &&
	      (p_req->tag <= E_MS_NFY_TAG_LAST));

    XDEBUG_TRACE1_1("got %s ", ClientNfyTypeToString(p_req->tag));

    switch (p_req->tag)
	{
	    case E_MS_NFY_STATE:
            /* print trace message */
            MS_MIL_DBG_3("-MS_API- State Notify: xcon = %d, new state = %s, status = %s",
                             p_req->xcon,ItemStateToString(p_req->nfy.nfy_state.new_state),
                             MS_COMMON::StatusToString(p_req->status));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyState && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyState(p_req->xcon,
			     p_req->status,
			     p_req->nfy.nfy_state.new_state);
	    } else
#endif /* MULTI_CLIENT_PATCH */
	    if (NfyState)
	    {
		NfyState(p_req->xcon,
			 p_req->status,
			 p_req->nfy.nfy_state.new_state);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "state notification");
		}
		break;
	    case E_MS_NFY_CONFIG_COMPONENT:
		/* print trace message */
		MS_MIL_DBG_4("-MS_API- Config component notify: xcon = %d, operation=%d,"
				"component=%d status=%s",
			    p_req->xcon,
			    p_req->nfy.nfy_config_component.operation,
			    p_req->nfy.nfy_config_component.component,
			    MS_COMMON::StatusToString(p_req->status));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyConfigComponent && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyConfigComponent(p_req->xcon,
				       p_req->nfy.nfy_config_component.operation,
				       p_req->nfy.nfy_config_component.component,
				       p_req->status);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyConfigComponent)
		{
		NfyConfigComponent(p_req->xcon,
				   p_req->nfy.nfy_config_component.operation,
				   p_req->nfy.nfy_config_component.component,
				   p_req->status);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for"
				    " config component notification");
		}
		break;

	    case E_MS_NFY_CONTROL_COMPONENT:
		/* print trace message */
		MS_MIL_DBG_4("-MS_API- Control component notify: xcon = %d, is_enabled=%d,"
				"component=%d status=%s",
			    p_req->xcon,
			    p_req->nfy.nfy_control_component.is_enabled,
			    p_req->nfy.nfy_control_component.component,
			    MS_COMMON::StatusToString(p_req->status));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyControlComponent && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyControlComponent(p_req->xcon,
					p_req->nfy.nfy_control_component.is_enabled,
					p_req->nfy.nfy_control_component.component,
					p_req->status);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyControlComponent)
		{
		    NfyControlComponent(p_req->xcon,
				       p_req->nfy.nfy_control_component.is_enabled,
				       p_req->nfy.nfy_control_component.component,
				       p_req->status);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for"
				    " control component notification");
		}
		break;

	    case E_MS_NFY_SPEED:
		/* print trace message */
		MS_MIL_DBG_5(
		    "%s Speed Notify: xcon = %d, is_set = %s,"
				" status = %s, speed = %ld",
		(p_req->nfy.nfy_speed.is_set?"-MS_API-":"-MS_GET_API-"),
		p_req->xcon,
		XBOOL_TO_STRING(p_req->nfy.nfy_speed.is_set),
		MS_COMMON::StatusToString(p_req->status),
		p_req->nfy.nfy_speed.speed);
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfySpeed && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfySpeed(p_req->xcon,
			     p_req->nfy.nfy_speed.is_set,
			     p_req->status,
			     p_req->nfy.nfy_speed.speed);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfySpeed)
		{
		NfySpeed(p_req->xcon,
			 p_req->nfy.nfy_speed.is_set,
			 p_req->status,
			 p_req->nfy.nfy_speed.speed);
		}
		else
		{
		    MS_MIL_DBG_0("-MS_API- client isn't registered for"
				    " speed notification");
		}
		break;

        case E_MS_NFY_REFRESH_STREAM:
        {
            if (NfyRefreshStream)
            {
                NfyRefreshStream(p_req->xcon,
                    p_req->status,
                    p_req->nfy.nfy_refresh_stream.comp_type);
            }
            else
            {
                XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
                        "refresh stream notification");
            }
        }
        break;

        case E_MS_NFY_DASH_SEG_TIMELINE:
            /* print trace message */
            XDEBUG_TRACE1_2(
                "-MS_GET_API- DASH segment timeline Notify: xcon = %d,"
                " seg starttime = %llu",
                p_req->xcon,
                p_req->nfy.nfy_dash_seg_timeline.dash_seg_timeline.segment_starttime);

            NfySegmentTimeline(p_req->xcon,
                               p_req->nfy.nfy_dash_seg_timeline.dash_seg_timeline);
            break;

        case E_MS_NFY_MS_DIAG_INFO:
            /* print trace message */
            XDEBUG_TRACE1_3(
                "-MS_GET_API- DIAG_INFO Notify: xcon = %d,"
                " MS demux video buffer (Size/Usage) = %u/%u",
                p_req->xcon,
                p_req->nfy.nfy_ms_diags.ms_diag_info.video_buffer_size,
                p_req->nfy.nfy_ms_diags.ms_diag_info.video_buffer_used);

            NfyMSDiagnosticInfo(p_req->xcon,
                               p_req->nfy.nfy_ms_diags.ms_diag_info);
            break;

	    case E_MS_NFY_POS:
		/* print trace message */
		MS_MIL_DBG_4(
		    "%s Position Notify: xcon = %d,"
		    " is_set = %s,"
				" new_position = %lu",
		(p_req->nfy.nfy_pos.is_set?"-MS_API-":"-MS_GET_API-"),
		p_req->xcon,
		XBOOL_TO_STRING(p_req->nfy.nfy_pos.is_set),
		p_req->nfy.nfy_pos.new_pos);
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyPosition && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyPosition(p_req->xcon,
				p_req->nfy.nfy_pos.is_set,
				p_req->status,
				p_req->nfy.nfy_pos.new_pos);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyPosition)
		{
		NfyPosition(p_req->xcon,
			    p_req->nfy.nfy_pos.is_set,
			    p_req->status,
			    p_req->nfy.nfy_pos.new_pos);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "position notification");
		}
		break;
	    case E_MS_NFY_SIGNED_POS:
		MS_MIL_DBG_4(
		    "%s Position Notify: xcon = %d,"
		    " is_set = %s,"
				" new_position = %lu",
		(p_req->nfy.nfy_sigpos.is_set?"-MS_API-":"-MS_GET_API-"),
		p_req->xcon,
		XBOOL_TO_STRING(p_req->nfy.nfy_sigpos.is_set),
		p_req->nfy.nfy_sigpos.new_pos);
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyPosition && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyPosition(p_req->xcon,
				p_req->nfy.nfy_sigpos.is_set,
				p_req->status,
				p_req->nfy.nfy_sigpos.new_pos);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if(NfySignedPosition)
		{
			NfySignedPosition(p_req->xcon,
			    p_req->nfy.nfy_sigpos.is_set,
			    p_req->status,
			    p_req->nfy.nfy_sigpos.new_pos);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "position notification");
		}
		break;

	    case E_MS_NFY_DUR:
		/* print trace message */
		XDEBUG_TRACE1_2(
		    "-MS_GET_API- Duration Notify: xcon = %d,"
		    " duration = %lu",
		p_req->xcon,
		p_req->nfy.nfy_dur.duration);

		NfyDuration(p_req->xcon,
			    p_req->nfy.nfy_dur.duration,
			    p_req->status);
		break;

case E_MS_NFY_BITRATE:
		/* print trace message */
		XDEBUG_TRACE1_4("%s BitRate Notify: xcon = %d,"
				" status = %s , bitrate = %lu",
				p_req->nfy.nfy_bitrate.is_set?"-MS_API-":"-MS_GET_API-",
				p_req->xcon,
				MS_COMMON::StatusToString(p_req->status),
				p_req->nfy.nfy_bitrate.bps_bitrate);
#ifdef MULTI_CLIENT_PATCH
		if (PDL_NfyBitRate && p_req->xcon == PDL_XCONN)
		{
		    PDL_NfyBitRate(p_req->xcon,
				   p_req->nfy.nfy_bitrate.is_set,
				   p_req->status,
				   p_req->nfy.nfy_bitrate.bps_bitrate);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyBitRate)
		{
		    NfyBitRate(p_req->xcon,
			       p_req->nfy.nfy_bitrate.is_set,
			       p_req->status,
			       p_req->nfy.nfy_bitrate.bps_bitrate);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "bitrate notification");
		}
		break;
	    case E_MS_NFY_FRAMES_ADVANCED:
		/* print trace message */
		XDEBUG_TRACE1_2("-MS_API- Frames Advanced Notify: xcon = %d,"
				" status = %s",
			    p_req->xcon,
			    MS_COMMON::StatusToString(p_req->status));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyFramesAdvanced && p_req->xcon == PDL_XCONN)
		{
		PDL_NfyFramesAdvanced(p_req->xcon, p_req->status);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyFramesAdvanced)
		{
		NfyFramesAdvanced(p_req->xcon, p_req->status);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "frames_advanced notification");
		}
		break;

	    case E_MS_NFY_INFO:
		/* print trace message */
		XDEBUG_TRACE1_3("-MS_GET_API- GetXConInfo: xcon = %d,"
				" status = %s, packet_size = %d",
			    p_req->xcon,
			    MS_COMMON::StatusToString(p_req->status),
			    p_req->nfy.nfy_info.packet_size);
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyXConInfo && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyXConInfo(p_req->xcon,
				p_req->status,
				p_req->nfy.nfy_info.packet_size);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyXConInfo)
		{
		NfyXConInfo(p_req->xcon,
			    p_req->status,
			    p_req->nfy.nfy_info.packet_size);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "XConInfo notification");
		}
		break;

	    case E_MS_NFY_PMT:
		/* print trace message */
		XDEBUG_TRACE1_4("-MS_API- Pmt Notify: xcon = %d, size = %d,"
				" packet_num = (%ld, %lu)",
			    p_req->xcon, p_req->nfy.nfy_pmt.size,
			    MSUTILS::XI64Hi(&p_req->nfy.nfy_pmt.start_packet_num),
			    MSUTILS::XI64Low(&p_req->nfy.nfy_pmt.start_packet_num));

	    p_pmt = ((char*)nfy_data.data.nfy_requested_data.p_arg)+sizeof(NFY_MSG);

#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyPrivateData && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyPrivateData(p_req->xcon,
				   MSUTILS::XI64Hi(&p_req->nfy.nfy_pmt.start_packet_num),
				   MSUTILS::XI64Low(&p_req->nfy.nfy_pmt.start_packet_num),
				   p_req->nfy.nfy_pmt.size,
				   p_pmt);
		} else
#endif /* MULTI_CLIENT_PATCH */
		 /* for now this callback used only in ABR connection type,
		       in the future thi if shoiuld be expended if want to use it in additional connections types */
		    if((NfyPrivateDataEx != NULL) && ((p_req->xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(p_req->xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)))
		    {

			/* calling to extended private data function (allow sending more things in addition to PMT
			   like PAT, ECMs)*/
			ms_private_data.data_type = MS_PRIVATE_DATA_TYPE_PMT;
			ms_private_data.payload.pmt_info.packet_number = p_req->nfy.nfy_pmt.start_packet_num;
			ms_private_data.payload.pmt_info.actual_pmt_size = p_req->nfy.nfy_pmt.size;
			memcpy(ms_private_data.payload.pmt_info.pmt, p_pmt, p_req->nfy.nfy_pmt.size);

			NfyPrivateDataEx(p_req->xcon,
					 &ms_private_data);

		    }
		    else if(NfyPrivateData)
		    {

#ifndef HIJACK_ABR
			/* verifying that in ABR connection type the NfyPrivateDataEx function was regisdtered */
			MS_ASSERT(p_req->xcon_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE);
			MS_ASSERT(p_req->xcon_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD);

#endif
			NfyPrivateData(p_req->xcon,
				       MSUTILS::XI64Hi(&p_req->nfy.nfy_pmt.start_packet_num),
				       MSUTILS::XI64Low(&p_req->nfy.nfy_pmt.start_packet_num),
				       p_req->nfy.nfy_pmt.size,
				       p_pmt);
		    }
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for private"
				    " data notification");
		}
		break;

	    case E_MS_NFY_ECM:

		p_ecm = ((char*)nfy_data.data.nfy_requested_data.p_arg)+sizeof(NFY_MSG);

		if(NfyPrivateDataEx)
		{
		    /* calling to extended private data function (allow sending more things in addition to PMT
		       like PAT, ECMs)*/
		    ms_private_data.data_type = MS_PRIVATE_DATA_TYPE_ECM;
		    ms_private_data.payload.ecm_info.packet_number = p_req->nfy.nfy_ecm.start_packet_num;
		    ms_private_data.payload.ecm_info.actual_ecm_size = p_req->nfy.nfy_ecm.size;
		    ms_private_data.payload.ecm_info.num_packets = p_req->nfy.nfy_ecm.num_ecms;
		    memcpy(ms_private_data.payload.ecm_info.ecm_block, p_ecm, p_req->nfy.nfy_ecm.size);

		    MSUTILS::PrintPacket(ecm_packet_title,  ms_private_data.payload.ecm_info.ecm_block,
					 ms_private_data.payload.ecm_info.actual_ecm_size);

		    NfyPrivateDataEx(p_req->xcon,
				     &ms_private_data);
		}

		break;

	    case E_MS_NFY_EOF:
		/* print trace message */
		XDEBUG_TRACE1_2("-MS_API- Eof Notify: xcon = %d, is_eof = %s",
			    p_req->xcon,
			    XBOOL_TO_STRING(p_req->nfy.nfy_eof.is_eof));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyEof && p_req->xcon == PDL_XCONN)
		{
		PDL_NfyEof(p_req->xcon, p_req->nfy.nfy_eof.is_eof);
		} else
#endif /* MULTI_CLIENT_PATCH */

		if (NfyEof)
		{
		    NfyEof(p_req->xcon, p_req->nfy.nfy_eof.is_eof);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "EOF notification");
		}
		break;

	    case E_MS_NFY_ITEM_EVENT:
            /* print trace message */
			XDEBUG_TRACE1_4("%s Item event notify: xcon = %d, "
							"event.type = %d (%s)",
							/* Don't want to print messages with MS_API- and make the logs unreadable
							   on filtering for "-MS_API-" as this event is posted every one second.  */
							(p_req->nfy.nfy_item_event.event.type == MS_ITEM_EVENT_ABR_DIAGNOSTIC)?"-MS_DIAGNOSTIC_API-":"-MS_API-",
							p_req->xcon,
							p_req->nfy.nfy_item_event.event.type, ItemEventTypeToString(p_req->nfy.nfy_item_event.event.type));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyItemEvent && p_req->xcon == PDL_XCONN)
		{
		  PDL_NfyItemEvent(p_req->xcon, &p_req->nfy.nfy_item_event.event);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyItemEvent)
		{
#ifdef ENABLE_TRANSCODING
			if(p_req->nfy.nfy_item_event.event.type == MS_ITEM_EVENT_TRANSCODED_TIME_NFY)
			{
				MS_ASSERT(NULL!=p_req->nfy.nfy_item_event.event.data.transcode_timing_info.callback)
				MSUTILS::XI64_to_xint64_t(&p_req->nfy.nfy_item_event.event.data.transcode_timing_info.rx_PTS, &rx);
				MSUTILS::XI64_to_xint64_t(&p_req->nfy.nfy_item_event.event.data.transcode_timing_info.tx_PTS, &tx);
				MSUTILS::XI64_to_xint64_t(&p_req->nfy.nfy_item_event.event.data.transcode_timing_info.tx_offset, &offset);
				p_req->nfy.nfy_item_event.event.data.transcode_timing_info.callback(p_req->xcon, rx, tx, offset);
			}
			else
#endif
			{
				NfyItemEvent(p_req->xcon, &p_req->nfy.nfy_item_event.event);
			}
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "ItemEvent notification");
		}
		break;

	    case E_MS_NFY_ITEM_MONITOR:
		/* print trace message */
		XDEBUG_TRACE1_4("-MS_API- Item monitor notify: xcon = %d, "
				"event.type = %d, monitor_id=%d, status=%s",
			    p_req->xcon,
			    p_req->nfy.nfy_item_monitor.event.type,
			    p_req->nfy.nfy_item_monitor.monitor_id,
			    MS_COMMON::StatusToString(p_req->status));

	    if (p_req->nfy.nfy_item_monitor.callback)
	    {
		MS_ASSERT(p_req->nfy.nfy_item_monitor.monitor_id != 0);
		p_req->nfy.nfy_item_monitor.callback(
		    p_req->xcon,
		    p_req->nfy.nfy_item_monitor.monitor_id,
		    p_req->status,
		    &p_req->nfy.nfy_item_monitor.event);
		}
		else
		{
		    XDEBUG_WARN1_0("client's monitor callback is invalid");
		}
		break;

	    case E_MS_NFY_FILE_TRANSFER_INFO:
		/* print trace message */
		XDEBUG_TRACE1_2("-MS_API- FileTransferInfo Notify: xcon = %d, "
				"status=%s.",
			    p_req->xcon,
			    MS_COMMON::StatusToString(p_req->status));

#ifdef MULTI_CLIENT_PATCH

		/* this request is currently implemented only for PDL! */
	    if (PDL_NfyFileTransferInfo && p_req->xcon == PDL_XCONN)
		{
		if (p_req->status == MS_STATUS_OK)
		    {
			XDEBUG_TRACE1_3("-MS_API- call PDL_NfyFileTransferInfo: "
					"status=%s, info_type=%s, url=[%s].",
				    MS_COMMON::StatusToString(p_req->status),
				    FileTransferInfoRequestTypeToString(
					p_req->nfy.nfy_ft_info.info.type),
				    p_req->nfy.nfy_ft_info.info.data.http_url.url);
		    }

		PDL_NfyFileTransferInfo(p_req->xcon,
					p_req->status,
					&p_req->nfy.nfy_ft_info.info);
		}
		else
#endif /* MULTI_CLIENT_PATCH */
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "File Transfer Info notification");
		}
		break;

	    case E_MS_NFY_PMT_PROCESSING:
		/* print trace message */
		XDEBUG_TRACE1_2("-MS_API- PmtProcessing Notify: xcon = %d, "
				"status=%s.",
				p_req->xcon,
				MS_COMMON::StatusToString(p_req->status));
		if (NfyPmtProcessingComplete)
		{
		    NfyPmtProcessingComplete(p_req->xcon, p_req->status);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "PMT Processing complete notification");
		}
		break;

	    case E_MS_NFY_MULTICAST_UPDATED:
		/* print trace message */
		XDEBUG_TRACE1_4("-MS_API- Multicast-update Notify: xcon = %d,"
				" status = %s , action = %d , port = %d",
				p_req->xcon,
				MS_COMMON::StatusToString(p_req->status),
				p_req->nfy.nfy_multicast.p_request->action,
				p_req->nfy.nfy_multicast.p_request->port);
		/* reset action to invalid, to enable subsequent requests to use the same request buffer */
		memset(&multicast_req,0,sizeof(MS_MULTICAST_REQUEST));
		/* copy params into static multicast-request */
		multicast_req.action = p_req->nfy.nfy_multicast.p_request->action;
		memcpy(multicast_req.addr_array, p_req->nfy.nfy_multicast.p_request->addr_array, sizeof(MS_MULTICAST_ADDR) * p_req->nfy.nfy_multicast.p_request->addr_array_size);
		multicast_req.addr_array_size = p_req->nfy.nfy_multicast.p_request->addr_array_size;
		multicast_req.port = p_req->nfy.nfy_multicast.p_request->port;

		p_req->nfy.nfy_multicast.p_request->action = MS_MULTICAST_ACTION_INVALID;

#ifdef HIJACK_CONNECTION_FOR_TESTING
		if(ms_test_should_hijack_this_set_speed == XTRUE)
		{
		    int speed_to_hijack = 0;
		    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK,
					       &speed_to_hijack);
		    /* call back func. will run on the caller thread. */
		    SendNfySpeed(p_req->xcon, XTRUE, MS_STATUS_OK, speed_to_hijack);
		    ms_test_should_hijack_this_set_speed = 0;
		    break;
		}
#endif
		if (NfyMulticastUpdated)
		{
		    NfyMulticastUpdated(p_req->xcon,
					p_req->status,
					multicast_req.action,
					multicast_req.addr_array,
					multicast_req.addr_array_size,
					multicast_req.port);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "multicast notification");
		}
		break;

	    case E_MS_NFY_UC_COMPONENTS:
		NfyUcComponents(p_req->xcon, p_req->status, &p_req->nfy.nfy_uc_components.components);
		/* TBD: error conditions etc. */
		break;

	    case E_MS_NFY_UC_NEW_STREAM_COMPONENTS:
		NfyNewPeriodStreamComponent(p_req->xcon, p_req->status, &p_req->nfy.nfy_uc_components.components);
	    break;

	    case E_MS_NFY_SWITCH_POINT_DEF:
#ifdef ENABLE_DYNAMIC
		MS_SPLICING_EVENT_MESSAGE splice_event_message;
		SetMSSpliceEventMessage(&splice_event_message, p_req->xcon, &p_req->nfy.nfy_splicer_event);

		if (NfySpliceEvents != NULL)
		{
		    PrintMsSplicingEventMessage(&splice_event_message);

		    NfySpliceEvents(splice_event_message);
		}
		else
		{
                    XDEBUG_ERR1_0("EventListener not registered for splice events notifications !!!");
		}
#endif
		break ;

	    case E_MS_NFY_RECORDING_PMT_BLOB_READY:
		/* notifying the client that the pmt blob is ready */
		if(PmtToAddIsReadyCB != NULL)
		{
		    PmtToAddIsReadyCB(p_req->xcon,
				      p_req->status);

		}
		else
		{
		    MS_ASSERT_ZERO("PmtToAddIsReadyCB is NULL");
		}
		break;
		case E_MS_NFY_NETWORK_CLIENT_LISTENER:
#ifdef ENABLE_STREAM_TO_NETWORK
			XDEBUG_TRACE1_2("-MS_API- Network client listener: httpserver connection  = 0x%x, cookie = %p",
							 p_req->nfy.nfy_network_client_listener.http_server_connection, p_req->nfy.nfy_network_client_listener.cookie);
			if (g_ms_mor_network_listener != NULL)
			{
				g_ms_mor_network_listener(p_req->nfy.nfy_network_client_listener.http_server_connection, p_req->nfy.nfy_network_client_listener.cookie);
			}
			else
			{
			  MS_ASSERT_ZERO("g_ms_mor_network_listener is NULL. Was the network client notify callbacak registered?");
			}
#else
			MS_ASSERT_ZERO("ENABLE_STREAM_TO_NETWORK not defined");

#endif /*ENABLE_STREAM_TO_NETWORK*/
		break;

		case E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED:
#ifdef ENABLE_TRANSCODING
			MS_ASSERT(NULL!=p_req->nfy.nfy_item_event.event.data.transcode_timing_info.callback)
			MSUTILS::XI64_to_xint64_t(&p_req->nfy.nfy_item_event.event.data.transcode_timing_info.rx_PTS, &rx);
			MSUTILS::XI64_to_xint64_t(&p_req->nfy.nfy_item_event.event.data.transcode_timing_info.tx_PTS, &tx);
			MSUTILS::XI64_to_xint64_t(&p_req->nfy.nfy_item_event.event.data.transcode_timing_info.tx_offset, &offset);
			p_req->nfy.nfy_item_event.event.data.transcode_timing_info.callback(p_req->xcon, rx, tx, offset);
#endif	/*ENABLE_TRANSCODING*/
		break;

	    case E_MS_NFY_TAG_INVALID:
	    case E_MS_NFY_TAG_LAST:
		MS_ASSERT_ZERO("unrecognized message tag");
		break;
	}

    return;
}


#ifdef ENABLE_DYNAMIC
/* ------------------- */
/* callbacks from item */
/* ------------------- */

/**
 * @brief Callback for handling Splicer Item events
 * @param p_this splicer which the event that raise the event belongs to
 * @param p_item item on which the event has occurred
 * @param xcon   the item xcon
 * @param p_event the event which occurred
 */
void MS_MOR::SplicerEventCallback(
    _in_ SPLICER *p_this,
    _in_ ITEM *p_item,
    _in_ XCONNECTION xcon,
    _in_ ITEM_EVENT *p_event)
{
    ItemEventCallback(p_item, p_event);
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_event
 */
void MS_MOR::ItemEventCallback(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemEventCallback");

    MS_ITEM_EVENT       ms_item_event;
    MSNFY_MonitorEvent  monitor_callback;
    XBOOL		send_item_event = XFALSE;
	XULONG		i;
    ITEM_VARIABLE      item_var;
#ifdef ENABLE_TRANSCODING
	MS_TIMING_NOTIFY_FUNC l_TranscoderTimingListenerFunc = NULL;
#endif

    switch (p_event->type)
    {
	case E_ITEM_EVENT_TYPE_ERROR:
	    SendNfyState(
		p_item->GetXconnection(),
		p_event->u.error.status,
		MS_ITEM_UNSOLICITED_ERROR);

		p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
		if (item_var.u.is_horizontal_client.value == true)
		{
#ifdef ENABLE_STREAM_TO_NETWORK
		/* some sync update of the client request entry */
		HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_STOPPED);
#endif
		}
	    break;

	case E_ITEM_EVENT_TYPE_EDGE_REACHED:
		SendNfyEOF(
			p_item->GetXconnection(),
			p_event->u.edge_reached.is_end_of_file);
	    break;

	case E_ITEM_EVENT_TYPE_POSITION_PROGRESSED:
	    XDEBUG_TRACE3_0("generating E_ITEM_EVENT_TYPE_POSITION_PROGRESSED");

	    ms_item_event.type = MS_ITEM_EVENT_POSITION_PROGRESS;
	    ms_item_event.data.position_progress.position.fromWhere = MS_REF_POINT_START;
	    ms_item_event.data.position_progress.position.offset =
		(XLONG)MSUTILS::XI64Low(&p_event->u.position_progressed.position_milli64);
	    MS_ASSERT(MSUTILS::XI64Hi(&p_event->u.position_progressed.position_milli64) == 0);
	    ms_item_event.data.position_progress.time_stamp =
		p_event->u.position_progressed.time_stamp;

	    /* find this monitor's callback using its monitor ID */
	    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);
	    MS_ASSERT(EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
			  p_event->u.position_progressed.monitor_id)
		      < MAX_MONITOR_CLIENTS);
	    XDEBUG_TRACE3_2("callback of monitor with id %d at index %d",
			    p_event->u.position_progressed.monitor_id,
			    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
				p_event->u.position_progressed.monitor_id));
	    monitor_callback =
		MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
				   p_event->u.position_progressed.monitor_id)].callback;
	    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

	    /* send notification */
	    SendNfyItemMonitor(
		p_item->GetXconnection(),
		monitor_callback,
		p_event->u.position_progressed.monitor_id,
		p_event->u.position_progressed.ms_status,
		&ms_item_event);
	    break;

	case E_ITEM_EVENT_TYPE_BYTES_PROGRESSED:
	    XDEBUG_TRACE3_0("generating E_ITEM_EVENT_TYPE_BYTES_PROGRESSED");

	    ms_item_event.type = MS_ITEM_EVENT_BYTES_PROGRESS;
	    ms_item_event.data.byte_progress.time_stamp =
		p_event->u.bytes_progressed.time_stamp;
	    XI64Set(&ms_item_event.data.byte_progress.bytes_from_start,
		    &p_event->u.bytes_progressed.bytes_from_start);

	    XDEBUG_TRACE1_3(
		"progress from start = (%ld, %lu). time stamp=%lu",
		MSUTILS::XI64Hi(&ms_item_event.data.byte_progress.bytes_from_start),
		MSUTILS::XI64Low(&ms_item_event.data.byte_progress.bytes_from_start),
		ms_item_event.data.byte_progress.time_stamp);

	    /* find this monitor's callback using its monitor ID */
	    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);
	    MS_ASSERT(EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
			  p_event->u.bytes_progressed.monitor_id)
		      < MAX_MONITOR_CLIENTS);
	    XDEBUG_TRACE3_2("callback of monitor with id %d at index %d",
			    p_event->u.bytes_progressed.monitor_id,
			    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
				p_event->u.bytes_progressed.monitor_id));
	    monitor_callback =
		MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
				   p_event->u.bytes_progressed.monitor_id)].callback;
	    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

	    /* send notification */
	    SendNfyItemMonitor(
		p_item->GetXconnection(),
		monitor_callback,
		p_event->u.bytes_progressed.monitor_id,
		p_event->u.bytes_progressed.ms_status,
		&ms_item_event);
	    break;

	case E_ITEM_EVENT_TYPE_PMT:
	    SendNfyPrivateData(
		p_item->GetXconnection(),
		p_item->GetXconType(),
		p_event,
		MS_PRIVATE_DATA_TYPE_PMT);
	    break;
	case E_ITEM_EVENT_TYPE_ECM:
	    SendNfyPrivateData(
		p_item->GetXconnection(),
		p_item->GetXconType(),
		p_event,
		MS_PRIVATE_DATA_TYPE_ECM);
	    break;
	case E_ITEM_EVENT_TYPE_NON_TS_STREAM_COMPONENTS:
#ifdef ENABLE_SMOOTH_STREAMING
		SendNfyMsUcComponents(p_item->GetXconnection(),
                        E_MS_NFY_UC_COMPONENTS,
			MS_STATUS_OK,/*TARUN: TODO : check if these values have to be added to item params */
			p_event->u.non_ts_components.p_non_ts_components);
#endif
	    break;
	case E_ITEM_EVENT_TYPE_SIGNAL_LOCKED:
	    memset(&ms_item_event,0,sizeof(ms_item_event));

	    ms_item_event.type = MS_ITEM_EVENT_SIGNAL_LOCKED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_SIGNAL_UNLOCKED:
	    memset(&ms_item_event,0,sizeof(ms_item_event));

	    ms_item_event.type = MS_ITEM_EVENT_SIGNAL_UNLOCKED;
		ms_item_event.data.signal_unlocked_info.reason = p_event->u.signal_unlocked.ms_status;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_ACQUISITION_FAILURE:
	case E_ITEM_EVENT_TYPE_ABR_POINTER_DOWNLOAD_NO_CONNECTION:
	    memset(&ms_item_event,0,sizeof(ms_item_event));

	    ms_item_event.type = MS_ITEM_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE;
	    ms_item_event.data.pointer_file_failure_info.reason = p_event->u.pointer_file_failure.ms_status;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT:
	    XDEBUG_WARN1_0("got E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT in Evolution! currently Ignore!");
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POSITION_EXPIRED:
	    memset(&ms_item_event,0,sizeof(ms_item_event));

	    ms_item_event.type = MS_ITEM_EVENT_ABR_POSITION_EXPIRED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC:
	    memset(&ms_item_event,0,sizeof(ms_item_event));
	    ms_item_event.type = MS_ITEM_EVENT_ABR_DIAGNOSTIC;

	    ms_item_event.data.abr_diagnostic_info.buffer_level_in_bytes    = p_event->u.abr_diagnostic.buffer_level_in_bytes;
	    ms_item_event.data.abr_diagnostic_info.buffer_duration_in_milli = p_event->u.abr_diagnostic.buffer_duration_in_milli;
	    ms_item_event.data.abr_diagnostic_info.observed_bitrate	    = p_event->u.abr_diagnostic.observed_bitrate;
	    ms_item_event.data.abr_diagnostic_info.downloaded_chunk_no	    = p_event->u.abr_diagnostic.downloaded_chunk_no;
	    ms_item_event.data.abr_diagnostic_info.decoded_chunk_no	    = p_event->u.abr_diagnostic.decoded_chunk_no;
	    ms_item_event.data.abr_diagnostic_info.downloaded_chunk_size    = p_event->u.abr_diagnostic.downloaded_chunk_size;
	    ms_item_event.data.abr_diagnostic_info.decoded_chunk_size	    = p_event->u.abr_diagnostic.decoded_chunk_size;
	    ms_item_event.data.abr_diagnostic_info.downloaded_chunk_bitrate = p_event->u.abr_diagnostic.downloaded_chunk_bitrate;
	    ms_item_event.data.abr_diagnostic_info.decoded_chunk_bitrate    = p_event->u.abr_diagnostic.decoded_chunk_bitrate;
	    ms_item_event.data.abr_diagnostic_info.abr_asset_type    = p_event->u.abr_diagnostic.abr_asset_type;
        ms_item_event.data.abr_diagnostic_info.playlist_elapsed_time = p_event->u.abr_diagnostic.playlist_elapsed_time;
        ms_item_event.data.abr_diagnostic_info.playlist_publish_time = p_event->u.abr_diagnostic.playlist_publish_time;
        memcpy(ms_item_event.data.abr_diagnostic_info.sub_chunnel_list_kbps,
		   p_event->u.abr_diagnostic.p_sub_chunnel_list,
		   sizeof(XULONG)*(p_event->u.abr_diagnostic.num_sub_channels));
	    ms_item_event.data.abr_diagnostic_info.actual_sub_channels_num    = p_event->u.abr_diagnostic.num_sub_channels;

        for( int  streamType = 0 ; streamType < MAX_ABR_STREAM_TYPE ; streamType++){
            ms_item_event.data.abr_diagnostic_info.download_elapsed_time[streamType] = p_event->u.abr_diagnostic.download_elapsed_time[streamType];
            ms_item_event.data.abr_diagnostic_info.segment_ranges[streamType].start = p_event->u.abr_diagnostic.segment_ranges[streamType].start;
            ms_item_event.data.abr_diagnostic_info.segment_ranges[streamType].end = p_event->u.abr_diagnostic.segment_ranges[streamType].end;
            ms_item_event.data.abr_diagnostic_info.segment_ranges[streamType].valid = (XBOOL)p_event->u.abr_diagnostic.segment_ranges[streamType].valid;
        }

	    XDEBUG_TRACE1_0("== ABR Diagnostic info (frontend) ==");
	    XDEBUG_TRACE1_1("buffer_level_in_bytes=%lu", ms_item_event.data.abr_diagnostic_info.buffer_level_in_bytes);
	    XDEBUG_TRACE1_1("buffer_duration_in_milli=%lu", ms_item_event.data.abr_diagnostic_info.buffer_duration_in_milli);
	    XDEBUG_TRACE1_1("observed_bitrate=%lu", ms_item_event.data.abr_diagnostic_info.observed_bitrate);
	    XDEBUG_TRACE1_1("downloaded_chunk_no=%lu", ms_item_event.data.abr_diagnostic_info.downloaded_chunk_no);
	    XDEBUG_TRACE1_1("decoded_chunk_no=%lu", ms_item_event.data.abr_diagnostic_info.decoded_chunk_no);
	    XDEBUG_TRACE1_1("decoded_chunk_size=%lu", ms_item_event.data.abr_diagnostic_info.decoded_chunk_size);
	    XDEBUG_TRACE1_1("downloaded_chunk_bitrate=%lu", ms_item_event.data.abr_diagnostic_info.downloaded_chunk_bitrate);
	    XDEBUG_TRACE1_1("decoded_chunk_bitrate=%lu", ms_item_event.data.abr_diagnostic_info.decoded_chunk_bitrate);
	    XDEBUG_TRACE1_1("decoded_chunk_size=%lu", ms_item_event.data.abr_diagnostic_info.decoded_chunk_size);
	    XDEBUG_TRACE1_1("abr_asset_type=%lu", ms_item_event.data.abr_diagnostic_info.abr_asset_type);
        XDEBUG_TRACE1_1("playlist_elapsed_time=%lu", ms_item_event.data.abr_diagnostic_info.playlist_elapsed_time);
        XDEBUG_TRACE1_1("playlist_publish_time=%lu", ms_item_event.data.abr_diagnostic_info.playlist_publish_time);
        XDEBUG_TRACE1_0("Sub channel list:");
	    for(i=0;i<ms_item_event.data.abr_diagnostic_info.actual_sub_channels_num;i++)
	    {
            XDEBUG_TRACE1_1("%lu",ms_item_event.data.abr_diagnostic_info.sub_chunnel_list_kbps[i]);
	    }

        for( int  streamType = 0 ; streamType < MAX_ABR_STREAM_TYPE ; streamType++){
            XDEBUG_TRACE1_1("%lu",ms_item_event.data.abr_diagnostic_info.download_elapsed_time[streamType]);
            XDEBUG_TRACE1_1("%d",ms_item_event.data.abr_diagnostic_info.segment_ranges[streamType].valid);
            XDEBUG_TRACE1_1("%lu",ms_item_event.data.abr_diagnostic_info.segment_ranges[streamType].start);
            XDEBUG_TRACE1_1("%lu",ms_item_event.data.abr_diagnostic_info.segment_ranges[streamType].end);
        }

        /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_ABR_ASSET_INFO:
	    memset(&ms_item_event,0,sizeof(ms_item_event));
	    ms_item_event.type = MS_ITEM_EVENT_ABR_ASSET_INFO;

	    ms_item_event.data.abr_asset_info.asset_type    = p_event->u.abr_asset_info.asset_type;
	    ms_item_event.data.abr_asset_info.asset_duration_ms = p_event->u.abr_asset_info.asset_duration_ms;
	    ms_item_event.data.abr_asset_info.is_tm_available	    = p_event->u.abr_asset_info.is_tm_available;

	    XDEBUG_TRACE1_0("== ABR asset info (frontend) ==");
	    XDEBUG_TRACE1_1("duration=%lu", ms_item_event.data.abr_asset_info.asset_duration_ms);
	    XDEBUG_TRACE1_1("asset type=%d", ms_item_event.data.abr_asset_info.asset_type);
	    XDEBUG_TRACE1_1("trick mode available=%lu", ms_item_event.data.abr_asset_info.is_tm_available);

		    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
		break;

	case E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE:
	    XDEBUG_WARN1_0("the E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE event is not supported in Evolution!");
	    break;

	case E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE:
	    memset(&ms_item_event,0,sizeof(ms_item_event));

	    ms_item_event.type = MS_ITEM_EVENT_IP_STREAMING_SERVICE_FAILURE;
	    ms_item_event.data.ip_service_na_info.reason = p_event->u.ip_streaminhg_failure.ms_status;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_NET_SRC_EVENT:
	    if (p_event->u.net_src_event.is_running)
	    {
		ms_item_event.type = MS_ITEM_EVENT_NET_SRC_RUNNING;
	    }
	    else
	    {
		ms_item_event.type = MS_ITEM_EVENT_NET_SRC_TIMED_OUT;
	    }
	    ms_item_event.data.net_src = p_event->u.net_src_event.net_src;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_PTS_TO_NPT_EVENT:
	    ms_item_event.type = MS_ITEM_EVENT_PTS_TO_NPT;
	    ms_item_event.data.pts_to_npt = p_event->u.pts_to_npt;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_UNDERFLOW:
	    ms_item_event.type = MS_ITEM_EVENT_UNDERFLOW;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED:
	    ms_item_event.type = MS_ITEM_EVENT_UNDERFLOW_RECOVERED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_FIRST_FRAME_PRESETNED:
	    XDEBUG_TRACE1_0("Raising E_ITEM_EVENT_TYPE_FIRST_FRAME_PRESETNED to caller");
	    ms_item_event.type = MS_ITEM_EVENT_FRAME_PRESENTED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE:
	    XDEBUG_TRACE1_0("Raising E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE to caller");
	    ms_item_event.type = MS_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION:
	    ms_item_event.type = MS_ITEM_EVENT_UNDERFLOW;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD:
	    ms_item_event.type = MS_ITEM_EVENT_UNDERFLOW_RECOVERED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE:
	    MS_ASSERT_ZERO("this event should not be raised from item");
	    break;
	case E_ITEM_EVENT_TYPE_DECODER_STARVATION:
#ifdef ENABLE_STREAM_FROM_NETWORK
		XDEBUG_TRACE1_0("Raising E_ITEM_EVENT_TYPE_DECODER_STARVATION to caller");
		ms_item_event.type = MS_ITEM_EVENT_DECODER_STARVATION;
		/* raise flag to send Item Event */
		send_item_event = XTRUE;
#endif
	    break;
	case E_ITEM_EVENT_TYPE_PTS_SEEN:
	    /* KTAL - are we sure that injection completed shall be raised to client????
	       instead - we should raise "pts seen" to client, which means "switch", no? */
	case E_ITEM_EVENT_TYPE_INJECTION_COMPLETED:
	    ms_item_event.type = MS_ITEM_EVENT_INJECTION_COMPLETED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_RUN_TIMER_EXPIRED:
    /* Inform MS_ITEM_ERROR to caller so that caller will call stop and close */
#ifdef ENABLE_STREAM_TO_NETWORK
	XDEBUG_TRACE1_0("Raising MS_ITEM_ERROR to caller");
	SendNfyState(
		    p_item->GetXconnection(),
		    p_event->u.error.status,
		    MS_ITEM_ERROR);
#endif
	    break;
	case E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED:
#ifdef ENABLE_TRANSCODING
		if ((MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == p_item->GetXconType())
			|| (MS_XCON_TYPE_TRANSCODE_TO_DISK == p_item->GetXconType()))
		{
			RetrieveTranscodeOutputTimingHandler(p_item->GetXconnection(), &l_TranscoderTimingListenerFunc);
		}
		if (NULL != l_TranscoderTimingListenerFunc)
		{
			/*send these to listener:*/
			XDEBUG_TRACE1_7("Values of RAI TOB metadata would be send to listener %p"
			"decoded PTS: [%u,%d] "
			"encoded PTS: [%u,%d] "
			"ms offset in encoded content: [%d,%u]",
			l_TranscoderTimingListenerFunc,
			MSUTILS::XI64Hi(&(p_event->u.encoded_RAI_PTS_pair.rx_PTS)),
			MSUTILS::XI64Low(&(p_event->u.encoded_RAI_PTS_pair.rx_PTS)),
			MSUTILS::XI64Hi(&(p_event->u.encoded_RAI_PTS_pair.tx_PTS)),
			MSUTILS::XI64Low(&(p_event->u.encoded_RAI_PTS_pair.tx_PTS)),
			MSUTILS::XI64Hi(&(p_event->u.encoded_RAI_PTS_pair.tx_offset)),
			MSUTILS::XI64Low(&(p_event->u.encoded_RAI_PTS_pair.tx_offset)));


			memset(&ms_item_event,0,sizeof(ms_item_event));

			ms_item_event.type = MS_ITEM_EVENT_TRANSCODED_TIME_NFY;
			ms_item_event.data.transcode_timing_info.callback = l_TranscoderTimingListenerFunc;
			ms_item_event.data.transcode_timing_info.rx_PTS = p_event->u.encoded_RAI_PTS_pair.rx_PTS;
			ms_item_event.data.transcode_timing_info.tx_offset = p_event->u.encoded_RAI_PTS_pair.tx_offset;
			ms_item_event.data.transcode_timing_info.tx_PTS = p_event->u.encoded_RAI_PTS_pair.tx_PTS;
			/* raise flag to send Item Event */
			send_item_event = XTRUE;
		}
		else
		{
			XDEBUG_TRACE1_1("Media Connection %d has no listener registered for Transcoder Timing events", p_item->GetXconnection());
		}
#endif /*ENABLE_TRANSCODING*/
        break;
        case E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY:
        case E_ITEM_EVENT_TYPE_OUT_PTS_TIMEOUT:
        case E_ITEM_EVENT_TYPE_IN_PTS_TIMEOUT:
        case E_ITEM_EVENT_TYPE_ABR_SEGMENTED_DOWNLOAD_FAILURE:
        case E_ITEM_EVENT_TYPE_TRANSITION_FINISHED:
        case E_ITEM_EVENT_TYPE_SET_EOF_STATUS:
        case E_ITEM_EVENT_TYPE_INVALID:
        case E_ITEM_EVENT_TYPE_LAST:
        MS_ASSERT_ZERO("Invalid event type");
        break;
        case E_ITEM_EVENT_TYPE_ABR_NETWORK_ERROR:
        case E_ITEM_EVENT_TYPE_ABR_DISK_ERROR:
        case E_ITEM_EVENT_TYPE_ABR_INDEX_RETRIEVAL_ERROR:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS /* NON-TS Playback */
            /* Propagate the appropriate ABR Network/Disk error to Application */
            switch(p_event->type)
            {
                case E_ITEM_EVENT_TYPE_ABR_NETWORK_ERROR:
                    ms_item_event.type = MS_ITEM_EVENT_ABR_NETWORK_ERROR;
                break;
                case E_ITEM_EVENT_TYPE_ABR_DISK_ERROR:
                    ms_item_event.type = MS_ITEM_EVENT_ABR_DISK_ERROR;
                break;
                case E_ITEM_EVENT_TYPE_ABR_INDEX_RETRIEVAL_ERROR:
                    ms_item_event.type = MS_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR;
                break;
            }
            ms_item_event.data.abr_error_status_info.ms_status = p_event->u.error_status_buffer.ms_status;
            ms_item_event.data.abr_error_status_info.error_code = p_event->u.error_status_buffer.error_code;
            /* raise flag to send Item Event */
            send_item_event = XTRUE;
#endif
        break;

        case E_ITEM_EVENT_TYPE_VIDEO_PROFILE_CHANGED:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS /* NON-TS Playback */
            /* Propagate the new video profile to Application */
            ms_item_event.type = MS_ITEM_EVENT_TYPE_VIDEO_PROFILE_CHANGED;
            ms_item_event.data.video_profile_info.horizontal_res = p_event->u.video_profile_info.horizontal_res;
            ms_item_event.data.video_profile_info.vertical_res = p_event->u.video_profile_info.vertical_res;
            ms_item_event.data.video_profile_info.bitrate = p_event->u.video_profile_info.bitrate;
            ms_item_event.data.video_profile_info.is_interlaced = p_event->u.video_profile_info.is_interlaced;
            /* raise flag to send Item Event */
            send_item_event = XTRUE;
#endif
            break;
        case E_ITEM_EVENT_TYPE_ABR_NEW_STREAM_COMPONENT_UPDATE:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
            SendNfyMsUcComponents(p_item->GetXconnection(),
                                    E_MS_NFY_UC_COMPONENTS,
                                    MS_STATUS_OK,
                                    &(p_event->u.ucstream_info.uc_components));
#endif
        break;
        case E_ITEM_EVENT_TYPE_ABR_NEW_STREAM_COMPONENT_REQUEST:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
            SendNfyMsUcComponents(p_item->GetXconnection(),
                                    E_MS_NFY_UC_NEW_STREAM_COMPONENTS,
                                    MS_STATUS_OK,
                                    &(p_event->u.ucstream_info.uc_components));
#endif
        break;


    }

    /* send item event if needed */
    if (send_item_event)
    {
	SendNfyItemEvent(
	    p_item->GetXconnection(),
	    &ms_item_event);
    }
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemPrepared(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{

	XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemPrepared");
    ITEM_VARIABLE      item_var;
    if (result == MS_STATUS_OK)
    {
		if (p_item != NULL)
		{
			p_item->SetItemStateBitMask( 1u << MS_ITEM_PREPARED);
		}

		SendNfyState(p_item->GetXconnection(),
					 result,
					 MS_ITEM_PREPARED);

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
		if(p_item->GetXconType() ==  MS_XCON_TYPE_PLAY_USER_CONTENT)
		{
			SendNfyMsUcComponents(p_item->GetXconnection(),
					 E_MS_NFY_UC_COMPONENTS,
					 result,
					 p_out_params->uc_params.p_user_content_components);
		}
#endif

    }
    else
    {
		SendNfyState(p_item->GetXconnection(),
					 result,
					 MS_ITEM_ERROR);

/* if there's an associated net request, mark that it is not processing any more and go back to pending state. */
#ifdef ENABLE_STREAM_TO_NETWORK
		p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
		if (item_var.u.is_horizontal_client.value == true)
		{
			HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_PENDING);
		}
#endif
    }

#ifdef ENABLE_STREAM_TO_NETWORK
	/* if the action-list included action of HEAD request - update the state of the head request in the request entry from RUNNING to INVALID */
	if (
		( (p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) &&
		  (p_action_list->actions_bit_map & (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)) ||
		( (p_action_list->xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
		  (p_action_list->actions_bit_map & (uint32_t)E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST))  ||
		( (p_action_list->xcon_type == MS_XCON_TYPE_TRANSFER_TO_NET) &&
		  (p_action_list->actions_bit_map & (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)) ||
        ( (p_action_list->xcon_type == MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT) &&
          (p_action_list->actions_bit_map & (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_PROCESS_HTTP_HEAD_REQUEST))
		)
	{
		XDEBUG_TRACE1_0("Since a head request is completed - updating its state");
		HorizontalClientUpdateRequestState(p_item, "HEAD", E_NET_REQUEST_STATE_INVALID);
	}
#endif
	return;
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemPreparedLevel2(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    ITEM_VARIABLE      item_var;
    if (result == MS_STATUS_OK)
    {
		if (p_item != NULL)
		{
			p_item->SetItemStateBitMask( 1u << MS_ITEM_PREPARED_LEVEL_2);
		}

	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_PREPARED_LEVEL_2);
    }
    else
    {
		SendNfyState(p_item->GetXconnection(),
					 result,
					 MS_ITEM_ERROR);
/* if there's an associated net request, mark that it is not processing any more and go back to pending state. */
#ifdef ENABLE_STREAM_TO_NETWORK
		p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
		if (item_var.u.is_horizontal_client.value == true)
		{
			HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_PENDING);
		}
#endif
    }
	return;
}
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */

void MS_MOR::ItemPreparedLevel3(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    ITEM_VARIABLE      item_var;
    if (result == MS_STATUS_OK)
    {
		if (p_item != NULL)
		{
			p_item->SetItemStateBitMask( 1u << MS_ITEM_PREPARED_LEVEL_3);
		}

		SendNfyState(p_item->GetXconnection(),
					 result,
					 MS_ITEM_PREPARED_LEVEL_3);
    }
    else
    {
		SendNfyState(p_item->GetXconnection(),
					 result,
					 MS_ITEM_ERROR);
/* if there's an associated net request, mark that it is not processing any more and go back to pending state. */
#ifdef ENABLE_STREAM_TO_NETWORK
		p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
		if (item_var.u.is_horizontal_client.value == true)
		{
			HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_PENDING);
		}
#endif
    }
	return;
}


#ifdef ENABLE_DYNAMIC
/**
 * @brief callback called when SPLICER_ItemDoActionList
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::SplicerPreparedCallback(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ItemPrepared(ITEM_MGR::GetItemByXcon(xcon),p_action_list,p_out_params,result);
}

void MS_MOR::SplicerComponentConfigured(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ComponentConfigured(ITEM_MGR::GetItemByXcon(xcon),p_action_list,p_out_params,result);
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ComponentConfigured(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentConfigured");

    MS_COMPONENT_TYPE component = MS_COMPONENT_TYPE_INVALID;

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	    if (p_action_list->actions_bit_map & E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
		 if (p_action_list->actions_bit_map & E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER )
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    if (p_action_list->actions_bit_map & E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    if (p_action_list->actions_bit_map & E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    if (p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO)
	    {
            component = MS_COMPONENT_VIDEO;
	    }
        else if (p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO)
        {
            component = MS_COMPONENT_AUDIO;
        }
	    else
	    {
            component = MS_COMPONENT_SUBTITLES;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    if (p_action_list->actions_bit_map & E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		MS_ASSERT(p_action_list->actions_bit_map & E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER);
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
		/*ilya are you sure this has to be done and not ignored?*/
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    if (p_action_list->actions_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER)
	    {
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    if (p_action_list->actions_bit_map & E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    if (p_action_list->actions_bit_map & E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER)
	    {
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
       case MS_XCON_TYPE_PLAYBACK_TO_CD:
       case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_TRANSFER_TO_NET:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_USB_CAM_LIVE:
	    MS_ASSERT_ZERO("This callback not be called in this xcon type");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    break;
    }
    /* Send async result */
    SendNfyConfigComponent(p_item->GetXconnection(),
			   MS_COMPONENT_OPERATION_ADD,
			   component,
			   result);
}

#ifdef ENABLE_DYNAMIC
void MS_MOR::SplicerComponentUnconfigured( _in_ SPLICER			*p_splicer,
					   _in_ XCONNECTION        xcon,
					   _in_ ITEM_ACTION_LIST	*p_action_list,
					   _in_ MS_STATUS			result)

{
    ComponentUnconfigured(ITEM_MGR::GetItemByXcon(xcon), p_action_list, result);
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_MOR::ComponentUnconfigured(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentUnconfigured");

    MS_COMPONENT_CONFIG_OPERATION   operation = MS_COMPONENT_OPERATION_INVALID;
    MS_COMPONENT_TYPE               component = MS_COMPONENT_TYPE_INVALID;

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    if (((p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map &
		      E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    if (((p_action_list->actions_bit_map & E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map &
		      E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    if (p_action_list->actions_bit_map &
		(E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER |
		 E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if (p_action_list->actions_bit_map &
		     E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    if (((p_action_list->actions_bit_map & E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map &
		      E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    if (((p_action_list->actions_bit_map & E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map &
		      E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    if (((p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO) != 0) &&
           ((p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO) != 0) &&
           ((p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map &
		      E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
        else if (((p_action_list->actions_bit_map &
          E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES) != 0))
        {
            operation = MS_COMPONENT_OPERATION_REMOVE;
            component = MS_COMPONENT_SUBTITLES;
        }
	    else
	    {
		MS_ASSERT((p_action_list->actions_bit_map &
		      E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO) != 0);
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    if (((p_action_list->actions_bit_map & E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map &
		      E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
		/*ilya are you sure this has to be done here and not ignored like all the -to-net cases?*/
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    if (((p_action_list->actions_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
			operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
			component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map &
				  E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
			operation = MS_COMPONENT_OPERATION_REMOVE;
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			operation = MS_COMPONENT_OPERATION_REMOVE;
			component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    if (((p_action_list->actions_bit_map & E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map &
		      E_ITEM_TRANSCODE_TO_DISK_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
			operation = MS_COMPONENT_OPERATION_REMOVE;
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			operation = MS_COMPONENT_OPERATION_REMOVE;
			component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
       case MS_XCON_TYPE_PLAYBACK_TO_CD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_TRANSFER_TO_NET:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_USB_CAM_LIVE:
	    MS_ASSERT_ZERO("This callback not be called in this xcon type");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    break;
    }
    /* Send async result */
    SendNfyConfigComponent(p_item->GetXconnection(),
			   operation,
			   component,
			   result);
}

#ifdef ENABLE_DYNAMIC
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::SplicerComponentEnabled(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ComponentEnabled(ITEM_MGR::GetItemByXcon(xcon), p_action_list,p_out_params, result);
}
#endif
void MS_MOR::ComponentEnabled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentEnabled");
    MS_COMPONENT_TYPE component = MS_COMPONENT_TYPE_INVALID;
    /* @todo - can we merge the below switch ???*/
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    if (p_action_list->actions_bit_map &
		E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	    if (p_action_list->actions_bit_map &
		E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
		if (p_action_list->actions_bit_map &
		E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
		break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    if (p_action_list->actions_bit_map &
		E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    if (p_action_list->actions_bit_map &
		E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    if (p_action_list->actions_bit_map &
		E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		MS_ASSERT(p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO);
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    if (p_action_list->actions_bit_map &
		E_ITEM_DTT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    if (p_action_list->actions_bit_map &
			E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    if (p_action_list->actions_bit_map &
		E_ITEM_TRANSCODE_TO_DISK_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    if (p_action_list->actions_bit_map &
			E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
	case MS_XCON_TYPE_PLAYBACK_TO_CD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_TRANSFER_TO_NET:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_USB_CAM_LIVE:
	    MS_ASSERT_ZERO("This callback not be called in this xcon type");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    break;
    }

    /* send the result */
    SendNfyControlComponent(
	p_item->GetXconnection(),
	XTRUE,
	component,
	result);
}

#ifdef ENABLE_DYNAMIC
/**
 * @brief a callback for item undo action component disabled
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param result
 */
void MS_MOR::SplicerComponentDisabled(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ MS_STATUS			result)
{
    ComponentDisabled(ITEM_MGR::GetItemByXcon(xcon), p_action_list, result);
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_MOR::ComponentDisabled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentDisabled");
    MS_COMPONENT_TYPE component = MS_COMPONENT_TYPE_INVALID;
    /* @todo - can be merge the below switch??*/
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    if (p_action_list->actions_bit_map &
		E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    if (p_action_list->actions_bit_map &
		E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    if (p_action_list->actions_bit_map &
		E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    if (p_action_list->actions_bit_map &
		E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    if (p_action_list->actions_bit_map &
		E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		MS_ASSERT(p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO);
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    if (p_action_list->actions_bit_map &
		E_ITEM_DTT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    if (p_action_list->actions_bit_map &
		E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO)
	    {
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		if (p_action_list->actions_bit_map &
		E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_VIDEO_DECODER)
	    {
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_TO_DISK:
	    if (p_action_list->actions_bit_map &
		E_ITEM_TRANSCODE_TO_DISK_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
       case MS_XCON_TYPE_PLAYBACK_TO_CD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_TRANSFER_TO_NET:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_USB_CAM_LIVE:
	    MS_ASSERT_ZERO("This callback not be called in this xcon type");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    break;
    }

    /* send the result */
    SendNfyControlComponent(
	p_item->GetXconnection(),
	XFALSE,
	component,
	result);
}

/**
 * @brief  callback for both http callback and run pb/live to net.
 assumptions: on error we can notify that the run activity failed.
 * @pre
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void MS_MOR::RunStreamToNetCallback(_in_ ITEM             *p_item,
				     _in_ ITEM_ACTION_LIST *p_action_list,
				     _in_ ITEM_PARAMS      *p_out_params,
				     _in_ MS_STATUS         result)
{
#ifdef ENABLE_STREAM_TO_NETWORK
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RunStreamToNetCallback");

    if(result != MS_STATUS_OK)
    {
		/* notify error on run activity */
		SendNfyState(p_item->GetXconnection(),
			 result,
			 MS_ITEM_ERROR);
    }
#endif /* ENABLE_STREAM_TO_NETWORK */
	return;
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemRunning(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemRunning");
    ITEM_VARIABLE      item_var;

    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
	/* update the horizontal client request status only if the connection is successfully running. */
    if ((item_var.u.is_horizontal_client.value == true) && (result == MS_STATUS_OK))
    {
#ifdef ENABLE_STREAM_TO_NETWORK
		HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_RUNNING);
#endif
    }

	if (result == MS_STATUS_OK)
	{
		SendNfyState(p_item->GetXconnection(),
			 result,
			 MS_ITEM_RUNNING);
	}
	else
	{
	    SendNfyState(p_item->GetXconnection(),
			 result,
			 MS_ITEM_ERROR);
	}

    if (item_var.u.is_horizontal_client.value == true)
    {
#ifdef ENABLE_STREAM_TO_NETWORK
	HorizontalClientHandlePendingGetRequest(p_item);
#endif
    }

}

#ifdef ENABLE_DYNAMIC
void MS_MOR::StopRunLiveCallback(
    _in_ SPLICER    *p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ MS_STATUS    result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopRunLiveCallback");
    XDEBUG_TRACE1_1("stopped running live result=%d",result);

    if (p_splicer->Destruct(xcon) != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to destruct splicer");
    }
    p_splicer->SPLICER::~SPLICER();
    if (SPLICER_MGR::DeleteSplicer(p_splicer) != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to delete splicer");
    }
    SendNfyState(xcon, result, MS_ITEM_CLOSED);
}

void MS_MOR::SplicerLiveEventCallback(
    _in_ SPLICER *p_this,
    _in_ ITEM *p_item,
    _in_ XCONNECTION xcon,
    _in_ ITEM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerLiveEventCallback") ;
    XDEBUG_TRACE1_1("Callback called from live item, xcon=%d",xcon);
}

void MS_MOR::StartRunLiveCallback(
    _in_ SPLICER*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS *p_out_params,
    _in_ MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartRunLiveCallback");
    XDEBUG_TRACE1_1("start local live finished, result =%d",result);
}
void MS_MOR::SplicerRunning(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ItemRunning(ITEM_MGR::GetItemByXcon(xcon), p_action_list,p_out_params, result);
}

void MS_MOR::SplicerStopped(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ MS_STATUS			result)
{
    ItemStopped(ITEM_MGR::GetItemByXcon(xcon), p_action_list, result);
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_MOR::ItemStopped(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    if (result == MS_STATUS_OK)
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_STOPPED);
    }
    else
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_ERROR);
    }
}

void MS_MOR::ItemFreed(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    if (result == MS_STATUS_OK)
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_FREED);
    }
    else
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_ERROR);
    }
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemSpeedSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemSpeedSet");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED));

	SendNfySpeed(p_item->GetXconnection(),
		     XTRUE,
		     result,
		     p_out_params->speed);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemBoundarySet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemBoundarySet");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_EXT_PARAM));
}


#ifdef ENABLE_DYNAMIC
/**
 * @brief a callback for splicer do action list no set position
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param result
 */
void MS_MOR::SplicerPositionSetCallback(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ItemPositionSet(ITEM_MGR::GetItemByXcon(xcon),p_action_list, p_out_params, result) ;
}

void MS_MOR::HandleSpliceEventsNotification(SPLICER_EVENT_NOTIFICATION_PARAMETERS * p_notification_params)
{
    NFY_MSG msg;

    msg.tag = E_MS_NFY_SWITCH_POINT_DEF ;
    msg.xcon =  p_notification_params->main_asset_media_connection;

    SYSTEMTIME_GetTimeMillis(&msg.nfy.nfy_splicer_event.systemtime, &msg.nfy.nfy_splicer_event.milliseconds);
    msg.nfy.nfy_splicer_event.event_type = Convert2MSSplicingEventType(p_notification_params->event_type);

    msg.nfy.nfy_splicer_event.cur_displayed_playlist_entry_id = p_notification_params->cur_displayed_playlist_entry_id;
    msg.nfy.nfy_splicer_event.cur_media_connection = p_notification_params->cur_media_connection;
    (void)MSUTILS::XI64_to_xint64_t(&p_notification_params->position_in_cur_entry, &msg.nfy.nfy_splicer_event.position_in_cur_entry);
    (void)MSUTILS::XI64_to_xint64_t(&p_notification_params->abs_main_position_in_entry, &msg.nfy.nfy_splicer_event.abs_main_position_in_entry);

    msg.nfy.nfy_splicer_event.previous_displayed_play_list_entry_id = p_notification_params->previous_displayed_play_list_entry_id;
    msg.nfy.nfy_splicer_event.previous_media_connection = p_notification_params->previous_media_connection;
    (void)MSUTILS::XI64_to_xint64_t(&p_notification_params->position_in_prev_entry, &msg.nfy.nfy_splicer_event.position_in_prev_entry);

    msg.nfy.nfy_splicer_event.status = Convert2MSSplicingStatus(p_notification_params->event_status);
    msg.nfy.nfy_splicer_event.speed = p_notification_params->speed;

    msg.nfy.nfy_splicer_event.from_playlist_entry_id_too_late = p_notification_params->from_playlist_entry_id_too_late;
    msg.nfy.nfy_splicer_event.to_playlist_entry_id_too_late   = p_notification_params->to_playlist_entry_id_too_late;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

MS_SPLICING_EVENT MS_MOR::Convert2MSSplicingEventType(MS_SPLICER_EVENT splicer_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Convert2MSSplicingEventType");
    MS_SPLICING_EVENT ret_event = MS_SPLICING_EVENT_INVALID ;

    switch (splicer_event)
    {
        case MS_SPLICER_EVENT_START_DISPLAYING_ASSET:
            ret_event = MS_SPLICING_EVENT_START_DISPLAYING_ASSET;
            break ;
        case MS_SPLICER_EVENT_STOP_DISPLAYING_ASSET:
            ret_event = MS_SPLICING_EVENT_STOP_DISPLAYING_ASSET;
            break ;
        case MS_SPLICER_EVENT_SET_POSITION:
            ret_event = MS_SPLICING_EVENT_SET_POSITION;
            break ;
        case MS_SPLICER_EVENT_SPLICE:
            ret_event = MS_SPLICING_EVENT_SPLICE;
            break ;
        case MS_SPLICER_EVENT_SPEED_CHANGE:
            ret_event = MS_SPLICING_EVENT_SPEED_CHANGE;
            break ;
        case MS_SPLICER_EVENT_MISSED:
            ret_event = MS_SPLICING_EVENT_MISSED;
            break ;
        case MS_SPLICER_EVENT_TOO_LATE:
            ret_event = MS_SPLICING_EVENT_TOO_LATE;
            break ;
        case MS_SPLICER_EVENT_TOO_CLOSE_TO_LIVE:
            ret_event = MS_SPLICING_EVENT_TOO_CLOSE_TO_LIVE;
            break ;
        case MS_SPLICER_EVENT_SUBSTITUTION_RESET_COMPLETE:
            ret_event = MS_SPLICING_EVENT_SUBSTITUTION_RESET_COMPLETE;
            break ;
        default:
            XDEBUG_ASSERT_ZERO("Unknown splicer event");
            break;
        }

    return ret_event ;
}

SYSTEM_STATUS MS_MOR::Convert2MSSplicingStatus(MS_STATUS ms_stat)
{
    switch (ms_stat)
    {
        case MS_STATUS_OUT_PTS_TIMEOUT:
            return MSM_SPLICER_STATUS_OUT_PTS_TIMEOUT;

        case MS_STATUS_IN_PTS_TIMEOUT:
            return MSM_SPLICER_STATUS_IN_PTS_TIMEOUT;

        case MS_STATUS_OK:
            return MSM_SPLICER_STATUS_OK;

        default:
            return MSM_SPLICER_STATUS_ERROR;
    }
}
#endif

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemPositionSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemPositionSet");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION) ||
	(p_out_params->pos.type != MS_POSITION_TYPE_BY_TIME));

    SendNfyPosition(p_item->GetXconnection(),
		    XTRUE,
		    result,
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemBitRateSet(_in_ ITEM              *p_item,
			    _in_ ITEM_ACTION_LIST  *p_action_list,
			    _in_ ITEM_PARAMS       *p_out_params,
			    _in_ MS_STATUS          result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemBitRateSet");
    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_BITRATE));

    SendNfyBitRate(p_item->GetXconnection(),
		   XTRUE,
		   result,
		   p_out_params->bit_rate.bps_bitrate);
}

/**
 * @brief calvk from item when the GetBitrate Action is done
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemBitRateNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemBitRateNfy");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_BITRATE));

    SendNfyBitRate(p_item->GetXconnection(),
		   XFALSE,
		   result,
		   p_out_params->bit_rate.bps_bitrate);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemSpeedNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemSpeedNfy");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED));

    SendNfySpeed(p_item->GetXconnection(),
		 XFALSE,
		 result,
		 p_out_params->speed);
}
#ifdef ENABLE_DYNAMIC
/**
 * @brief callback called when SPLICER_ItemDoActionList returns from position notify
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::SplicerPositionNfy(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ItemPositionNfy(ITEM_MGR::GetItemByXcon(xcon),p_action_list,p_out_params,result);
}
#endif

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemPositionNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemPositionNfy");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask &(uint32_t)E_ITEM_PARAM_TYPE_POSITION) ||
	(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME));

    SendNfyPosition(p_item->GetXconnection(),
		    XFALSE,
		    result,
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemDashSegTimeNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemDashSegTimeNfy");

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    MS_ASSERT((result != MS_STATUS_OK) ||
             (p_out_params->params_bit_mask &(uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP) ||
             (p_out_params->uc_params.uc_params_bitmask &(uint32_t)E_UC_PARAM_TYPE_DASH_SEG_TIME));

    SendNfyDashSegTime(p_item->GetXconnection(),
                       p_out_params->uc_params.dash_seg_time);
#endif
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemMSDiagnosticInfoNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemMSDiagnosticInfoNfy");

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    MS_ASSERT((result != MS_STATUS_OK) ||
             (p_out_params->params_bit_mask &(uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP) ||
             (p_out_params->uc_params.uc_params_bitmask &(uint32_t)E_UC_PARAM_TYPE_GET_DIAGNOSTICS));

    SendNfyMSDiagnosticInfo(p_item->GetXconnection(),
                       p_out_params->uc_params.ms_diag_info);
#endif
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemSignedPositionNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemSignedPositionNfy");
    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask &(uint32_t)E_ITEM_PARAM_TYPE_POSITION) ||
	(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME) || (p_out_params->pos.from_where == MS_REF_POINT_INVALID));

	SendNfySignedPosition(p_item->GetXconnection(),
		    XFALSE,
		    result,
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemDurationNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemDurationNfy");

    MS_ASSERT(p_out_params->uc_params.uc_params_bitmask & (uint32_t)E_UC_PARAM_TYPE_DURATION);

    SendNfyDuration(p_item->GetXconnection(),
		    result,
		    p_out_params->uc_params.duration);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemInfoReady(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemInfoReady");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE));

    SendNfyXConInfo(p_item->GetXconnection(),
		    result,
		    (unsigned char)p_out_params->packet_size);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemTriggerRefreshStream(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemTriggerRefreshStream");

    XDEBUG_TRACE1_2("SendNfyTriggerRefreshStream with status %s for comp_type %d",MS_COMMON::StatusToString(result),p_out_params->refresh_stream_params.comp_type);

    SendNfyTriggerRefreshStream(p_item->GetXconnection(),p_out_params->refresh_stream_params.comp_type,result);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::PrivateDataSaved(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendFinishedSavingPrivateData(
	p_item->GetXconnection(),
	result);
}

/**
 * @brief  CB from Item to nfy that the add PMT to stream action is done
 * @pre
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void MS_MOR::PmtAddedToRecordedFile(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    FinishedAddingPMTToRecording(
	p_item->GetXconnection(),
	result);
}

#ifdef ENABLE_DYNAMIC
void MS_MOR::SplicerClosedCallback(
    _in_ SPLICER	    *p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ MS_STATUS	    result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerClosedCallback");
    XBOOL is_main_asset;
    is_main_asset = p_splicer->IsMainAsset(xcon);
    if (XTRUE == is_main_asset)
    {
	if (MS_XCON_TYPE_LOCAL_LIVE == p_splicer->m_main_xcon_type)
	{
	    ITEM_ACTION_LIST action_list ;

	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE ;
	    action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE ;

	    p_splicer->ItemUndoActionList(
		xcon,
		&action_list,
		StopRunLiveCallback);
            /* StopRunLiveCallback will send MS_ITEM_CLOSED notification */
	}
	else
	{
	    if (p_splicer->Destruct(xcon) != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("failed to destruct splicer");
	    }
	    p_splicer->SPLICER::~SPLICER();
	    if (SPLICER_MGR::DeleteSplicer(p_splicer) != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("failed to delete splicer");
	    }
	    SendNfyState(xcon, result, MS_ITEM_CLOSED);
	}
    }
    else
    {
	/*not Main asset just remove item form splicer*/
	p_splicer->RemoveItem(xcon);
	SendNfyState(xcon, result, MS_ITEM_CLOSED);
    }
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_MOR::ItemClosed(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemClosed");
    XCONNECTION closed_xcon = p_item->GetXconnection();

    p_item->ITEM::~ITEM();

    if(ITEM_MGR::DeleteItem(p_item) != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to delete item");
    }

    SendNfyState(closed_xcon, result, MS_ITEM_CLOSED);
}
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_MOR::SessionClosed(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionClosed");
    XCONNECTION closed_xcon = p_item->GetXconnection();
	SESSION *p_session;

	XDEBUG_TRACE1_0("closing item through session");
	p_session = SESSION_MGR::GetSessionByXcon(closed_xcon);
	MS_ASSERT(p_session != NULL);
	p_session->DestroyItem(closed_xcon);
	/*check if session is empty and destroy it*/
	if(p_session->IsEmpty())
	{
	XDEBUG_TRACE1_0("session is empty after destroying item - destroying session");
	SESSION_MGR::DeleteSession(p_session);
	}
    SendNfyState(closed_xcon, result, MS_ITEM_CLOSED);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::FileTransferInfoNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FileTransferInfoNfy");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask &
	 (uint32_t)E_ITEM_PARAM_TYPE_FILE_TRANSFER_INFO));

    SendNfyFileTransferInfo(p_item->GetXconnection(),
			    result,
			    &(p_out_params->ft_info));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::PmtProcessingCompleteNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PmtProcessingCompleteNfy");

    MS_ASSERT(result == MS_STATUS_OK);

    XDEBUG_TRACE1_2("xcon = %u, status = %s", p_item->GetXconnection(),
		    MS_COMMON::StatusToString(result));
#if defined HIJACK_CONNECTION_FOR_TESTING
		/*if we are in MS test env we need a way to call pmt processing complete.
		 this hook allows us to do it by doing set speed to a specific unsupported speed*/
    SendNfySpeed(p_item->GetXconnection(),
		 XTRUE,
		 MS_STATUS_OK,
		 MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE);
#else
    SendNfyPmtProcessingComplete(p_item->GetXconnection(),
				 result);
#endif
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemMulticastUpdated(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemMulticastUpdated");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_MULTICAST_REQUEST));

    XDEBUG_TRACE1_2("xcon = %u, status = %s", p_item->GetXconnection(),
		    MS_COMMON::StatusToString(result));

    SendNfyMulticast(p_item->GetXconnection(),
		     result,
		     p_out_params->net_descriptors.p_multicast_request);
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::TranscodedContentPatPmtSet(
					_in_ ITEM             *p_item,
					_in_ ITEM_ACTION_LIST *p_action_list,
					_in_ ITEM_PARAMS      *p_out_params,
					_in_ MS_STATUS         result)
{
  XDEBUG_DEFINE_FUNC_INFO_STATIC("TranscodedContentPatPmtSet");

  MS_ASSERT(result == MS_STATUS_OK) ;

  /*Do Nothing, only print a debug*/
  XDEBUG_TRACE1_2("-MS_API- Trancoded content PAT and PMT set for xcon = %u, status = %s", p_item->GetXconnection(),
		  MS_COMMON::StatusToString(result));
  return;
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::TranscodingXHNStatusSent(
	_in_ ITEM             *p_item,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ ITEM_PARAMS      *p_out_params,
	_in_ MS_STATUS         result)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("TranscodingXHNStatusSent");
#ifdef ENABLE_TRANSCODING
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
	int                   request_index = 0;
	MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY *p_client_entry = NULL;
	XCONNECTION xcon = 0;
	MS_STATUS ms_status;

	MS_XERR_AB(result == MS_STATUS_OK) ;

	xcon = p_item->GetXconnection();

	XDEBUG_TRACE1_2("-MS_API- X-HN-Status sent for xcon = %u, result = %s", xcon, MS_COMMON::StatusToString(result));

	ms_status = p_net_request_mgr->GetRequestByXcon(&p_client_entry, &request_index, xcon);

	if ((ms_status == MS_STATUS_OK) && (p_client_entry->get_request.state == E_NET_REQUEST_STATE_PROCESSING))
	{
		XDEBUG_TRACE1_0("X-HN-Status was successfully  sent for a GET request in processing state. "
						"Changing the request's state to stopped.");

		/* X-HN-Status is a sent as a response to GET requests only.
		   If this is the call sequence  on the xcon: Open, prepare, X-HN-Status, Close then
		   Close should not send a respnose. So the GET request status is moved from processing to stopped here. */
		ms_status = p_net_request_mgr->UpdateRequestStateByXcon(xcon, "GET", E_NET_REQUEST_STATE_STOPPED);

		if (ms_status != MS_STATUS_OK)
		{
			XDEBUG_ERR1_1("No matching client's request was found for xcon %d. error!", xcon);
		}

	}
XDEBUG_EXIT_POINT:
#endif /* ENABLE_TRANSCODING */
	return;
}

bool MS_MOR::IsSpecialHNError(_in_ MS_STATUS ms_status_to_be_sent)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("IsSpecialHNError");
	bool result = false;
	MS_ASSERT((MS_STATUS_OK <= ms_status_to_be_sent) && (MS_STATUS_LAST > ms_status_to_be_sent)) ;

	switch (ms_status_to_be_sent)
	{
	case MS_STATUS_SMART_CARD_REMOVED:
	case MS_STATUS_FEATURE_DISABLED:
	case MS_STATUS_HDD_FORMAT_STARTED:
	case MS_STATUS_THERMAL_SHUTDOWN_STARTED:
	case MS_STATUS_SW_UPDATE_STARTED:
		result = true;
		break;
	default:
		/* do nothing */
		break;
	}
	return result;
}

MS_STATUS MS_MOR::ConvertMSStatusToHNStatus(_in_ MS_STATUS ms_status_to_be_sent, _out_ uint32_t *hn_status)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertMSStatusToHNStatus");
	MS_STATUS result = MS_STATUS_OK;


	switch (ms_status_to_be_sent)
	{
	case MS_STATUS_SMART_CARD_REMOVED:
		*hn_status = 0x80000001;
		break;
	case MS_STATUS_FEATURE_DISABLED:
		*hn_status = 0x80000002;
		break;
	case MS_STATUS_HDD_FORMAT_STARTED:
		*hn_status = 0x80000003;
		break;
	case MS_STATUS_THERMAL_SHUTDOWN_STARTED:
		*hn_status = 0x80000004;
		break;
	case MS_STATUS_SW_UPDATE_STARTED:
		*hn_status = 0x80000005;
		break;
    case MS_STATUS_SERVICE_UNAUTHORISED:
        *hn_status = 0x80000010;
        break;
	default:
		result = MS_STATUS_ERROR;
		XDEBUG_ERR1_1("Corresponding to =%s no X-HN-Status is defined.", MS_COMMON::StatusToString(ms_status_to_be_sent));
		break;
	}
	return result;
}


void MS_MOR::ParseEncryptionType(_in_ const char * p_params_string, _in_ MS_CONTENT_ENCRYPTION_TYPE *p_encryption_type)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseEncryptionType");
	const  char	*p_val;
	unsigned int	 val_len;

	GetNextVal(p_params_string, "is_drm_protected", &p_val, &val_len);
	if (p_val != NULL)
	{
		if (strncmp(p_val, "true", val_len) == 0)
		{
			*p_encryption_type = MS_CONTENT_ENCRYPTION_TYPE_DRM;
		}
		else if (strncmp(p_val, "false", val_len) == 0)
		{
			*p_encryption_type = MS_CONTENT_ENCRYPTION_TYPE_CA;
		}
		else
		{
			MS_ASSERT_ZERO("Wrong value for is_drm_protected\n");
			*p_encryption_type = MS_CONTENT_ENCRYPTION_TYPE_CA;
		}
	}
	else
	{
		XDEBUG_WARN2_0("is_drm_protected is not supplied setting to CA");
		*p_encryption_type = MS_CONTENT_ENCRYPTION_TYPE_CA;
	}
    return;
}
/**
 * @brief
 *
 * @param p_params_string
 * @param p_params
 */
void MS_MOR::ParseParams(
    _in_ const char    *p_params_string,
    _in_ ITEM_PARAMS   *p_params,
    _in_ char          *src_buf)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseParams");

    /* TODO: Consider returning error if parsing fails */

    const  char	*p_val;
    char		*p_temp;
    unsigned int	 val_len;
    long int		 long_val;

    /* parse packet size */
    GetNextVal(p_params_string, "packet_size", &p_val, &val_len);
    if (p_val != NULL)
    {
	p_params->packet_size = (XSHORT)strtol(p_val, &p_temp, 10);
	MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
	MS_ASSERT(val_len > 0); /* assert non-empty */

/* In I3 packet_size=1 was given for data files, so should not assert */
#define PDL_HACK_TO_SUPPORT_I3
#ifndef PDL_HACK_TO_SUPPORT_I3
	if ((p_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE) &&
	    (p_params->src_file_type.is_data_file == XTRUE))
	{
	    MS_ASSERT_ZERO("packet size argument should not be given for "
			   "data files");
	}
#endif
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
    }

    /* parse source file name */
    GetNextVal(p_params_string, "src_file", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((val_len < MS_MAX_FILE_NAME) && (val_len > 0));
	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.file_source.p_file_name = src_buf;
	strncpy(p_params->source.file_source.p_file_name, p_val, val_len);
	p_params->source.file_source.p_file_name[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;
	/* parse encryption type */
	ParseEncryptionType(p_params_string, &p_params->content_encyption_type);
    }

    /* Parse Reuse Xconnection string*/
#ifdef ENABLE_DYNAMIC
    GetNextVal(p_params_string, "reuse_xconn", &p_val, &val_len);
    if (p_val != NULL)
    {
        p_params->source.file_source.reuse_xconn = strtoul(p_val, &p_temp, 10);
        MS_ASSERT(p_temp == (p_val + val_len));
        MS_ASSERT(val_len > 0); /* assert non-empty */
    }
#endif /*ENABLE_DYNAMIC*/

    /* parse horizontal http client source file name */
    GetNextVal(p_params_string, "src_url", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((p_params->params_bit_mask &
		   E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
	MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN_FUSION) && (val_len > 0));
	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.path_source.p_path = src_buf;
	strncpy(p_params->source.path_source.p_path, p_val, val_len);
	p_params->source.path_source.p_path[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_PATH_SOURCE;

	/* parse horizontal http client source offset */
	GetNextVal(p_params_string, "last_viewed_time_position", &p_val, &val_len);
	if (p_val != NULL)
	{
	    XULONG temp_pos;
	    temp_pos = strtoul(p_val, &p_temp, 10);
	    XI64SetLong(&(p_params->pos.time_pos),0,temp_pos);
	    p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
	    MS_ASSERT(p_temp == p_val + val_len); /* assert that it's number */
	    MS_ASSERT(val_len > 0);

	    XDEBUG_TRACE1_2("last_viewed_time_position  is [%u,%u]",
			    MSUTILS::XI64Hi(&(p_params->pos.time_pos)),
			    MSUTILS::XI64Low(&(p_params->pos.time_pos)));

	}
	else
	{
	    XDEBUG_WARN2_0("path src url supplied, but last viewed time position not defined."
			   " - assuming 0");
	    p_params->source.path_source.offset64 = ms_zero64;
	}
    }
#ifdef ENABLE_ABR
    /* parse adaptive bitrate live source path name */
    GetNextVal(p_params_string, "download_src_url", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((p_params->params_bit_mask &
		 E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
	MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN) && (val_len > 0));
	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.path_source.p_path = src_buf;
	strncpy(p_params->source.path_source.p_path, p_val, val_len);
	p_params->source.path_source.p_path[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;
    }
#endif

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
     GetNextVal(p_params_string, "server_timeout", &p_val, &val_len);
    if(p_val != NULL)
    {
	p_params->server_timeout.timeout = strtol(p_val,&p_temp,10);
	p_params->server_timeout.timeout_set = XTRUE;/* note that this parameter was given */
	MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
	MS_ASSERT(val_len > 0);
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SERVER_TIMEOUT;
	XDEBUG_TRACE1_1("got server timeout = %d",p_params->server_timeout.timeout);
    }

#endif
#ifdef ENABLE_FT
    /* parse progressive download source file name */
    GetNextVal(p_params_string, "download_src_url", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((p_params->params_bit_mask &
		   E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
	MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN) && (val_len > 0));
	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.download_source.p_file_name = src_buf;
	strncpy(p_params->source.download_source.p_file_name, p_val, val_len);
	p_params->source.download_source.p_file_name[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL;

	/* parse download_source_offset */
	GetNextVal(p_params_string, "download_source_offset", &p_val, &val_len);
	if (p_val != NULL)
	{
	    ConvertHexStringToXI64(p_val, val_len, &p_temp,
				   &p_params->source.download_source.offset64);
	    MS_ASSERT(p_temp == p_val + val_len); /* assert that it's number */
	    MS_ASSERT(val_len > 0); /* assert non-empty */
	    p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_DOWNLOAD_OFFSET;
	    XDEBUG_TRACE1_2("-MS_API- download_source_offset is [%X,%08X]",
			    MSUTILS::XI64Hi(&p_params->source.download_source.offset64),
			    MSUTILS::XI64Low(&p_params->source.download_source.offset64));
	}
	else
	{
	    XDEBUG_WARN2_0("download src url supplied, but offset not defined."
			   " - assuming 0");
	    XI64SetLong(&p_params->source.download_source.offset64, 0, 0);
	}

	/* parse download_source_length */
	GetNextVal(p_params_string, "download_source_length", &p_val, &val_len);
	if (p_val != NULL)
	{
	    ConvertHexStringToXI64(p_val, val_len, &p_temp,
				   &p_params->source.download_source.length64);
	    MS_ASSERT(p_temp == p_val + val_len); /* assert that it's number */
	    MS_ASSERT(val_len > 0); /* assert non-empty */
	    p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_DOWNLOAD_LENGTH;
	    XDEBUG_TRACE1_2("-MS_API- download_source_length is [%X,%08X]",
			    MSUTILS::XI64Hi(&p_params->source.download_source.length64),
			    MSUTILS::XI64Low(&p_params->source.download_source.length64));
	}
	else
	{
	    XDEBUG_WARN2_0("download src url supplied, but length not defined");
	    XI64SetLong(&p_params->source.download_source.length64, 0, 0);
	}
    }
#endif /* if (defined(ENABLE_FT) || defined(ENABLE_ABR)) */

	/* NOTE: parsing of params related to MGW connections is moved ParseMGWParams() function. */

    /* parse dest file name */
    GetNextVal(p_params_string, "dest_file", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((val_len < MS_MAX_FILE_NAME) && (val_len > 0));
	strncpy(p_params->dest.file_dest.p_file_name, p_val, val_len);
	p_params->dest.file_dest.p_file_name[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST;

	/* parse open_new_file flag - it is in dest union */
	/* this variable is introduce to handle BDL recording file open mode should not be append and truncate */
	GetNextVal(p_params_string, "open_new_file", &p_val, &val_len);
	if (p_val != NULL)
	{
	    if (strncmp(p_val, "true", val_len) == 0)
	    {
			p_params->dest.file_dest.open_new_file = XTRUE;
	    }
	    else if (strncmp(p_val, "false", val_len) == 0)
	    {
			p_params->dest.file_dest.open_new_file = XFALSE;
	    }
	    else
	    {
			MS_ASSERT_ZERO("Wrong value for open_new_file\n");
			p_params->dest.file_dest.open_new_file = XFALSE;
	    }
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NEW_FILE;
	}
	else
	{
	    XDEBUG_WARN2_0("dest file supplied but not defined if new file is required for "
			   "recording or not - assuming not required");
	    p_params->dest.file_dest.open_new_file = XFALSE;
	}

	/* parse append flag - it is in dest union */
	GetNextVal(p_params_string, "append_to_file", &p_val, &val_len);
	if (p_val != NULL)
	{
	    if (strncmp(p_val, "true", val_len) == 0)
	    {
		    /* append_to_file = true and open_new_file = false ==> for append recording*/
			p_params->dest.file_dest.append_to_file = XTRUE;
	    }
	    else if (strncmp(p_val, "false", val_len) == 0)
	    {
		/* append_to_file = false and open_new_file = true ==> for new recording*/
			p_params->dest.file_dest.append_to_file = XFALSE;
	    }
	    else
	    {
			MS_ASSERT_ZERO("Wrong value for append_to_file\n");
			p_params->dest.file_dest.append_to_file = XFALSE;
	    }
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_APPEND_FILE;
	}
	else
	{
	    XDEBUG_WARN2_0("dest file supplied but not defined if appended "
			   "recording or not - assuming not appended");
	    p_params->dest.file_dest.append_to_file = XFALSE;
	}

       ParseEncryptionType(p_params_string, &p_params->content_encyption_type);
    }

    /* parse file type flag (stream or data), relevant for both source and dest */
    GetNextVal(p_params_string, "data_file", &p_val, &val_len);
    if (p_val != NULL)
    {
	if (strncmp(p_val, "true", val_len) == 0)
	{
	    p_params->src_file_type.is_data_file = XTRUE;
	    /* mark also packet_size, since there is no packet size in
	       data_files */
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
	}
	else if (strncmp(p_val, "false", val_len) == 0)
	{
	    p_params->src_file_type.is_data_file = XFALSE;
	}
	else
	{
	    MS_ASSERT_ZERO("Wrong value for is_data_file\n");
	    p_params->src_file_type.is_data_file = XFALSE;
	}
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE;
    }
    else
    {
	if ((p_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST) ||
	    (p_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE))
	{
	    XDEBUG_WARN2_0("file supplied but not defined if "
			   "data or stream. assuming stream file");
	}
	p_params->src_file_type.is_data_file = XFALSE;
    }





    /* parse file type flag (stream or data), relevant for both source and dest */
    GetNextVal(p_params_string, "audio_only", &p_val, &val_len);
    if (p_val != NULL)
    {
	if (strncmp(p_val, "true", val_len) == 0)
	{
	    XDEBUG_TRACE1_0("audio_only=true!");
	    p_params->src_file_type.is_audio_only_stream = XTRUE;
    }
	else if (strncmp(p_val, "false", val_len) == 0)
	{
	    XDEBUG_TRACE1_0("audio_only=false!");
	    p_params->src_file_type.is_audio_only_stream = XFALSE;
	}
	else
	{
	    MS_ASSERT_ZERO("Wrong value for is_data_file\n");
	    p_params->src_file_type.is_audio_only_stream = XFALSE;
	}

	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE;
    }
    else
    {
	p_params->src_file_type.is_audio_only_stream = XFALSE;
    }



    /* When parsing network params , we have to make sure that PDL and straming is not
      done on the same connection as we have one union holding both (source.net_sources). */
    if((!(p_params->params_bit_mask & E_ITEM_PARAM_TYPE_FILE_SOURCE)) &&
       (!(p_params->params_bit_mask & E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL)) &&
	!(p_params->params_bit_mask & E_ITEM_PARAM_TYPE_PATH_SOURCE) )
    {
	ParseNetParams(p_params , p_params_string, src_buf);
    }

    /* TBD: the following three params are going to become oboslete.
       Instead, SetSpeed/Position should be used. */

    /* parse speed */
    GetNextVal(p_params_string, "speed", &p_val, &val_len);
    if (p_val != NULL)
    {
	XDEBUG_WARN1_0("speed parameter should no longer be used");
	p_params->speed = (XSHORT)strtol(p_val, &p_temp, 10);
	MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
	MS_ASSERT(val_len > 0);
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
    }

    /* parse position - note: position given from user is always
       displayed position by time */
    GetNextVal(p_params_string, "start_pos", &p_val, &val_len);
    if (p_val != NULL)
    {
	XDEBUG_WARN1_0("start_pos parameter should no longer be used");
	long_val = strtol(p_val, &p_temp, 10);
	MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
	MS_ASSERT(val_len > 0);
	if (long_val < 0)  /* make sure it's unsigned */
	{
	    MS_ASSERT_ZERO("\"start_pos\" must be unsigned!!!");
	}
	else
	{
	    XI64SetLong(&p_params->pos.time_pos, 0, (uint32_t)long_val);
	    p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	}
    }

    /* parse ref point */
    GetNextVal(p_params_string, "from_where", &p_val, &val_len); /* optional */
    if (p_val == NULL) /* doesn't exist */
    {
	p_val = "begin"; /* default to begin of file */
    }
    else
    {
	XDEBUG_WARN1_0("from_where parameter should no longer be used");
	/* note: this is the only place in the code where "from_where" ref point is
	   given separately than the position itself. need to check that the position
	   is already set. */
	MS_ASSERT((p_params->params_bit_mask &
		   (uint32_t)E_ITEM_PARAM_TYPE_POSITION) != 0);
    }
    if (strncmp(p_val, "begin", val_len) == 0)
    {
	p_params->pos.from_where = MS_REF_POINT_START;
    }
    else if (strncmp(p_val, "end", val_len) == 0)
    {
	p_params->pos.from_where = MS_REF_POINT_END;
    }
    else
    {
	MS_ASSERT_ZERO("\"from_where\" must be either "
		       "\"begin\" or \"end\"");
    }

    /* Parse USER_CONTENT content source */
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    GetNextVal(p_params_string, "user_content_source", &p_val, &val_len);
    if (p_val != NULL) /* parameter found */
    {

        MS_ASSERT((p_params->params_bit_mask &
            E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
        MS_ASSERT((p_params->params_bit_mask &
            E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL) == 0);
        MS_ASSERT((p_params->params_bit_mask &
            E_ITEM_PARAM_TYPE_NET_SOURCES) == 0);
        MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN) && (val_len > 0));

        /* points to the pre allocated src buffer before coping data into it */
        p_params->source.user_content_src.p_uri = src_buf;
        strncpy(p_params->source.user_content_src.p_uri, p_val, val_len);
        p_params->source.user_content_src.p_uri[val_len] = '\0';  /* null terminate */
        p_params->source.user_content_src.content_type = 0;
        p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_USER_CONTENT_SOURCE;

        /* parse user content format */
        GetNextVal(p_params_string, "user_content_abr", &p_val, &val_len);
        if (p_val != NULL)
        {
            MS_ASSERT((val_len < MS_MAX_FILE_NAME) && (val_len > 0));
            p_params->source.user_content_src.is_user_content_abr= (strncmp(p_val, "true", val_len) == 0)?XTRUE:XFALSE;
        }
        else
        {
            p_params->source.user_content_src.is_user_content_abr = XFALSE;
        }

        GetNextVal(p_params_string, "content_type", &p_val, &val_len);

        if (p_val != NULL) /* parameter found */
        {
            XDEBUG_WARN1_0("start_pos parameter should no longer be used");
            long_val = strtol(p_val, &p_temp, 10);
            MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
            MS_ASSERT(val_len > 0);
            if (long_val < 0)  /* make sure it's unsigned */
            {
                MS_ASSERT_ZERO("\"start_pos\" must be unsigned!!!");
            }
            else
            {
                p_params->source.user_content_src.content_type= (uint32_t)long_val;
            }

            /* parse is_secure. based on is_secure = XTRUE, Secure Video Pipeline (SVP) flow is activated */
            GetNextVal(p_params_string, "is_secure", &p_val, &val_len);
            if (p_val != NULL)
            {
                MS_ASSERT((val_len < MS_MAX_FILE_NAME) && (val_len > 0));
                p_params->source.user_content_src.is_secure = (strncmp(p_val, "true", val_len) == 0) ? XTRUE : XFALSE;
            }
            else
            {
                p_params->source.user_content_src.is_secure = XFALSE;
            }
        }
    }

#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

    /* Parse udp info for VOD streaming */
    GetNextVal(p_params_string, "udp_bind_port", &p_val, &val_len);
    if (p_val != NULL)
    {
		MS_ASSERT((val_len < PORT_LEN) && (val_len > 0));
		p_params->net_descriptors.udp_info.port = atoi(p_val);
	p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_PORT;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    }

		GetNextVal(p_params_string, "udp_bind_address", &p_val, &val_len);
		if (p_val != NULL)
		{
				MS_ASSERT((val_len < IP4_ADDR_LEN) && (val_len > 0));

				strncpy(p_params->net_descriptors.udp_info.address.ip, p_val, val_len);
				p_params->net_descriptors.udp_info.address.ip[val_len] = '\0';  /* null terminate */
	p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_IP;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    }

    GetNextVal(p_params_string, "multicast_local_address", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((val_len < IP4_ADDR_LEN) && (val_len > 0));

	strncpy(p_params->net_descriptors.udp_info.bind_address.ip, p_val, val_len);
	p_params->net_descriptors.udp_info.bind_address.ip[val_len] = '\0';  /* null terminate */
	p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_MULTICAST_LOCAL_IP;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
		}

		GetNextVal(p_params_string, "average_bitrate_in_bps", &p_val, &val_len);
		if (p_val != NULL)
		{
			p_params->net_descriptors.udp_info.bps_bitrate = (XULONG)strtoul(p_val, &p_temp, 10);
	p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_BITRATE;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    }

    /* Parse jitter info for UDP multicast streaming */
    GetNextVal(p_params_string, "clock_sync_jitter", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT(val_len > 0);
		p_params->net_descriptors.udp_info.clock_sync_jitter = strtol(p_val, &p_temp, 10);
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_JITTER;
		p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    }

}

#ifdef ENABLE_DYNAMIC
/*---------------------------------------------------------------------------*/
void MS_MOR::SetMSSpliceEventMessage(MS_SPLICING_EVENT_MESSAGE *p_splice_event_message, XCONNECTION h_media_connection, const NFY_SPLICER_EVENT_NOTIFY *p_nfy_splicer_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetMSMSpliceEventMessage");

    p_splice_event_message->main_asset_media_connection           = h_media_connection;
    p_splice_event_message->event_status                          = p_nfy_splicer_event->status;
    p_splice_event_message->speed                                 = p_nfy_splicer_event->speed;
    p_splice_event_message->event_type                            = p_nfy_splicer_event->event_type;
    p_splice_event_message->systemtime                            = p_nfy_splicer_event->systemtime;
    p_splice_event_message->milliseconds                          = p_nfy_splicer_event->milliseconds;

    p_splice_event_message->cur_displayed_playlist_entry_id       = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
    p_splice_event_message->cur_media_connection                  = p_nfy_splicer_event->cur_media_connection ;
    p_splice_event_message->position_in_cur_entry                 = p_nfy_splicer_event->position_in_cur_entry ;

    p_splice_event_message->previous_displayed_play_list_entry_id = p_nfy_splicer_event->previous_displayed_play_list_entry_id ;
    p_splice_event_message->previous_media_connection             = p_nfy_splicer_event->previous_media_connection ;
    p_splice_event_message->position_in_prev_entry                = p_nfy_splicer_event->position_in_prev_entry ;

    p_splice_event_message->from_playlist_entry_id_too_late       = p_nfy_splicer_event->from_playlist_entry_id_too_late;
    p_splice_event_message->to_playlist_entry_id_too_late         = p_nfy_splicer_event->to_playlist_entry_id_too_late;

    switch (p_splice_event_message->event_type)
    {
        case MS_SPLICING_EVENT_START_DISPLAYING_ASSET:
            p_splice_event_message->u.start_displaying_asset_params.current_asset.displayed_playlist_entry_id = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
            p_splice_event_message->u.start_displaying_asset_params.current_asset.media_connection            = p_nfy_splicer_event->cur_media_connection ;
            p_splice_event_message->u.start_displaying_asset_params.current_asset.position_in_entry           = p_nfy_splicer_event->position_in_cur_entry ;
            break;
        case MS_SPLICING_EVENT_STOP_DISPLAYING_ASSET:
            p_splice_event_message->u.stop_displaying_asset_params.current_asset.displayed_playlist_entry_id = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
            p_splice_event_message->u.stop_displaying_asset_params.current_asset.media_connection            = p_nfy_splicer_event->cur_media_connection ;
            p_splice_event_message->u.stop_displaying_asset_params.current_asset.position_in_entry           = p_nfy_splicer_event->position_in_cur_entry ;
            p_splice_event_message->u.stop_displaying_asset_params.current_asset.abs_main_position_in_entry = p_nfy_splicer_event->abs_main_position_in_entry ;
            break ;
        case MS_SPLICING_EVENT_SET_POSITION:
            p_splice_event_message->u.set_position_params.current_asset.displayed_playlist_entry_id = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
            p_splice_event_message->u.set_position_params.current_asset.media_connection            = p_nfy_splicer_event->cur_media_connection ;
            p_splice_event_message->u.set_position_params.current_asset.position_in_entry           = p_nfy_splicer_event->position_in_cur_entry ;
            p_splice_event_message->u.set_position_params.previous_asset.displayed_playlist_entry_id = p_nfy_splicer_event->previous_displayed_play_list_entry_id ;
            p_splice_event_message->u.set_position_params.previous_asset.media_connection            = p_nfy_splicer_event->previous_media_connection ;
            p_splice_event_message->u.set_position_params.previous_asset.position_in_entry           = p_nfy_splicer_event->position_in_prev_entry ;
            break ;
        case MS_SPLICING_EVENT_SPLICE:
            p_splice_event_message->u.splice_params.current_asset.displayed_playlist_entry_id  = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
            p_splice_event_message->u.splice_params.current_asset.media_connection             = p_nfy_splicer_event->cur_media_connection ;
            p_splice_event_message->u.splice_params.current_asset.position_in_entry            = p_nfy_splicer_event->position_in_cur_entry ;
            p_splice_event_message->u.splice_params.previous_asset.displayed_playlist_entry_id = p_nfy_splicer_event->previous_displayed_play_list_entry_id ;
            p_splice_event_message->u.splice_params.previous_asset.media_connection            = p_nfy_splicer_event->previous_media_connection ;
            p_splice_event_message->u.splice_params.previous_asset.position_in_entry           = p_nfy_splicer_event->position_in_prev_entry ;
            break ;
        case MS_SPLICING_EVENT_MISSED:
            p_splice_event_message->u.missed_params.current_asset.displayed_playlist_entry_id  = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
            p_splice_event_message->u.missed_params.current_asset.media_connection             = p_nfy_splicer_event->cur_media_connection ;
            p_splice_event_message->u.missed_params.current_asset.position_in_entry            = p_nfy_splicer_event->position_in_cur_entry ;
            p_splice_event_message->u.missed_params.previous_asset.displayed_playlist_entry_id = p_nfy_splicer_event->previous_displayed_play_list_entry_id ;
            p_splice_event_message->u.missed_params.previous_asset.media_connection            = p_nfy_splicer_event->previous_media_connection ;
            p_splice_event_message->u.missed_params.previous_asset.position_in_entry           = p_nfy_splicer_event->position_in_prev_entry ;
            break ;
        case MS_SPLICING_EVENT_SPEED_CHANGE:
            p_splice_event_message->u.speed_change_params.current_asset.displayed_playlist_entry_id  = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
            p_splice_event_message->u.speed_change_params.current_asset.media_connection             = p_nfy_splicer_event->cur_media_connection ;
            p_splice_event_message->u.speed_change_params.current_asset.position_in_entry            = p_nfy_splicer_event->position_in_cur_entry ;
            p_splice_event_message->u.speed_change_params.new_speed = p_nfy_splicer_event->speed;
            break ;
        case MS_SPLICING_EVENT_TOO_LATE:
            p_splice_event_message->u.too_late_params.too_late_switch_point_def_id.to_playlist_entry_id   = p_nfy_splicer_event->to_playlist_entry_id_too_late;
            p_splice_event_message->u.too_late_params.too_late_switch_point_def_id.from_playlist_entry_id = p_nfy_splicer_event->from_playlist_entry_id_too_late;
            break ;
        case MS_SPLICING_EVENT_TOO_CLOSE_TO_LIVE:
        case MS_SPLICING_EVENT_SUBSTITUTION_RESET_COMPLETE:
            break ;
        case MS_SPLICING_EVENT_INVALID:
        case MS_SPLICING_EVENT_LAST:
            MS_ASSERT_ZERO("Invalid Event Type");
            break;
        }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::PrintMsSplicingEventCurrEntry(MS_SPLICING_EVENT_MESSAGE *p_splicing_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrintMsSplicingEventCurrEntry");
    MS_MIL_DBG_4("-MS_API- -MS_SPLICE- Splice Event Notify: "
                 "cur_displayed_playlist_entry_id=%u,"
                 "cur_media_connection=%u,"
                 "position_in_cur_entry=(%d,%u),",
                 p_splicing_event->cur_displayed_playlist_entry_id,
                 p_splicing_event->cur_media_connection,
                 xint64_t_high(&p_splicing_event->position_in_cur_entry),
                 xint64_t_low(&p_splicing_event->position_in_cur_entry));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::PrintMsSplicingEventPrevEntry(MS_SPLICING_EVENT_MESSAGE *p_splicing_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrintMsSplicingEventPrevEntry");
    MS_MIL_DBG_4("-MS_API- -MS_SPLICE- Splice Event Notify: "
                 "previous_displayed_play_list_entry_id=%u,"
                 "prev_media_connection=%u,"
                 "position_in_prev_entry=(%d,%d)",
                 p_splicing_event->previous_displayed_play_list_entry_id,
                 p_splicing_event->previous_media_connection,
                 xint64_t_high(&p_splicing_event->position_in_prev_entry),
                 xint64_t_low(&p_splicing_event->position_in_prev_entry));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::PrintMsSplicingEventMessage(MS_SPLICING_EVENT_MESSAGE *p_splicing_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrintMsSplicingEventMessage");

    MS_MIL_DBG_6("-MS_API- -MS_SPLICE- Splice Event Notify: "
                 "event_type=%s,"
                 "main_asset_xcon=%u,"
                 "speed=%d,"
                 "event_status=0x%X,"
                 "event_time=(%u,%u ms)",
                 SplicerEventTypeToString(p_splicing_event->event_type),
                 p_splicing_event->main_asset_media_connection,
                 p_splicing_event->speed,
                 p_splicing_event->event_status,
                 p_splicing_event->systemtime,
                 p_splicing_event->milliseconds);

    switch (p_splicing_event->event_type)
    {
        case MS_SPLICING_EVENT_START_DISPLAYING_ASSET:
            PrintMsSplicingEventCurrEntry(p_splicing_event);
            break;

        case MS_SPLICING_EVENT_STOP_DISPLAYING_ASSET:
            PrintMsSplicingEventCurrEntry(p_splicing_event);
            MS_MIL_DBG_2("-MS_API- -MS_SPLICE- Splice Event Notify: "
                         "stop_displaying_asset.current_asset.abs_main_position_in_entry=(%d,%u)",
                         xint64_t_high(&p_splicing_event->u.stop_displaying_asset_params.current_asset.abs_main_position_in_entry),
                         xint64_t_low(&p_splicing_event->u.stop_displaying_asset_params.current_asset.abs_main_position_in_entry));
            break;

        case MS_SPLICING_EVENT_SPLICE:
        case MS_SPLICING_EVENT_MISSED:
        case MS_SPLICING_EVENT_SET_POSITION:
        case MS_SPLICING_EVENT_SPEED_CHANGE:
            PrintMsSplicingEventCurrEntry(p_splicing_event);
            PrintMsSplicingEventPrevEntry(p_splicing_event);
            break;

        case MS_SPLICING_EVENT_TOO_LATE:
            MS_MIL_DBG_2("-MS_API- -MS_SPLICE- Splice Event Notify: too_late_params "
                         "from_entry_id=%u, to_entry_id=%u",
                         p_splicing_event->u.too_late_params.too_late_switch_point_def_id.from_playlist_entry_id,
                         p_splicing_event->u.too_late_params.too_late_switch_point_def_id.to_playlist_entry_id);
            break ;

        case MS_SPLICING_EVENT_TOO_CLOSE_TO_LIVE:
        case MS_SPLICING_EVENT_SUBSTITUTION_RESET_COMPLETE:
            break;

        case MS_SPLICING_EVENT_INVALID:
        case MS_SPLICING_EVENT_LAST:
            MS_ASSERT_ZERO("Invalid Event Type");
            break;
    }
}
#endif

/*---------------------------------------------------------------------------*/
#ifdef ENABLE_STREAM_TO_NETWORK
void MS_MOR::ParseHttpClientParams(
				   _in_ const char    *p_params_string,
				   _in_ ITEM_PARAMS   *p_params,
				   _out_ NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY**  p_p_associated_client_request)
{
  XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseHttpClientParams");

  const  char	*p_val;
  unsigned int	 val_len;
  NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
  MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_client_entry;
  int net_request_index;

  /* For transcoding, item and the filters don't need IP address and URL so we parse them into local variables */
  char destination_ip[INET6_ADDRSTRLEN+1];
  char source_url[MS_MAX_HTTP_URL_LEN];
 #ifdef ENABLE_TRANSCODING
  char transcode_source[MAX_TRANSCODE_SOURCE_LEN]; /* To hold the string "record" or "rb" */
#endif
  GetNextVal(p_params_string, "content_url", &p_val, &val_len);
  if (p_val != NULL)
  {
      MS_STATUS ms_status = MS_STATUS_OK;
      MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN ) && (val_len > 0));
      memset(source_url, 0, MS_MAX_HTTP_URL_LEN);
      strncpy(source_url, p_val, val_len);

      GetNextVal(p_params_string, "client_address", &p_val, &val_len);
      if (p_val != NULL)
	  {
		  MS_ASSERT((val_len < (INET6_ADDRSTRLEN+1)) && (val_len > 0));
		  memset(destination_ip, 0, INET6_ADDRSTRLEN+1);
		  strncpy(destination_ip, p_val, val_len);
	  }
      else
	  {
		  MS_ASSERT_ZERO("No client_address for client_ip_addr param!");
	  }

	  p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_RECORD_TARGET_INFO;
	  p_params->net_descriptors.is_rb_recording = 0;
#ifdef ENABLE_TRANSCODING
	  GetNextVal(p_params_string, "transcode_source", &p_val, &val_len);
      if (p_val != NULL)
	  {
		  MS_ASSERT((val_len > 0) && (val_len < MAX_TRANSCODE_SOURCE_LEN));
		  memset(transcode_source, 0, MAX_TRANSCODE_SOURCE_LEN);
		  strncpy(transcode_source, p_val, val_len);

		  if(strncmp(transcode_source, "rb", 2) == 0)
		  {
			  p_params->net_descriptors.is_rb_recording = 1;
			  XDEBUG_TRACE1_0("-MS_API- Transcoding from review buffer...!");
		  }
	  }
      else
	  {
		  MS_ASSERT_ZERO("No transcode_source param found, assuming not RB!");
	  }
#endif /*  ENABLE_TRANSCODING */
      ms_status = p_net_request_mgr->GetRequestByIpUri(&p_client_entry, &net_request_index,
													   destination_ip, source_url);
      if (ms_status != MS_STATUS_OK)
	  {

		  XDEBUG_ERR1_2("No request with %s, %s in request manager!!", destination_ip, source_url);
		  if (NULL != p_p_associated_client_request)
		  {
			  *p_p_associated_client_request = NULL;
		  }
	  }
      else
	  {
		  if (NULL != p_p_associated_client_request)
		  {
			  *p_p_associated_client_request = p_client_entry;
		  }

		  /* Set defaults */
		  p_params->packet_size = 188;
		  p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;

		  /*ilya decently copied the rest from ms_fusion*/
		  p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

		  p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
		  p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;

		  /* copy parameters from the cached request */
		  p_params->net_descriptors.protocol_ver = E_NETWORK_PROTOCOL_VERSION_BASIC; /* as this is a horizontal client */
		  /*ilya these two should be prsed from */
		  p_params->net_descriptors.data_socket_info.socket_fd = p_client_entry->get_request.socket_fd;
		  p_params->net_descriptors.data_socket_info.http_server_handle = p_client_entry->get_request.http_conn_handle;

		  p_params->net_descriptors.net_params_bit_mask |=
			  (uint32_t)E_ITEM_NET_PARAM_TYPE_NET_PROTOCOL_VERSION
			  | (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO;

		  /* Set initial position and speed */
		  p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
		  p_params->pos.from_where = MS_REF_POINT_START;
		  XI64SetLong(&p_params->pos.time_pos, 0, 0);
		  p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;

		  p_params->speed = 1000;
		  p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
		  XDEBUG_TRACE1_2("got client-ip = %s, source-url = %s", destination_ip, source_url);

	  }
  }
}
#endif /*  ENABLE_TRANSCODING */
/*---------------------------------------------------------------------------*/
#if defined (ENABLE_STREAM_TO_NETWORK) || defined (ENABLE_STREAM_FROM_NETWORK)
/**
* @brief
*
* @param p_params_string
* @param p_params
*/
void MS_MOR::ParseMGWParams(
	_in_ const char    *p_params_string,
	_in_ ITEM_PARAMS   *p_params,
	_in_ char          *src_buf)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseMGWParams");

	/* TODO: Consider returning error if parsing fails */

	const  char *p_val;
	char  *p_temp;
	unsigned int     val_len;
	long int  long_val;

	GetNextVal(p_params_string, "cm_connection", &p_val, &val_len);
	if (p_val != NULL)
	{
		p_params->net_descriptors.cm_connection = strtoul(p_val, &p_temp, 10);
		MS_ASSERT(p_temp == (p_val + val_len));
		MS_ASSERT(val_len > 0); /* assert non-empty */
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION;
		XDEBUG_TRACE1_1("got cm_connection = %d",p_params->net_descriptors.cm_connection);

	}
	GetNextVal(p_params_string, "http_callback_identifier", &p_val, &val_len);
	if (p_val != NULL)
	{
		p_params->net_descriptors.http_callback_identifier= strtol(p_val, &p_temp, 10);
		MS_ASSERT(p_temp == (p_val + val_len));
		MS_ASSERT(val_len > 0); /* assert non-empty */
		p_params->params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_HTTP_CALLBACK_IDENTIFIER;
		XDEBUG_TRACE1_1("got http_callback_identifier = %d",p_params->net_descriptors.http_callback_identifier);
	}
	GetNextVal(p_params_string, "dest_udn", &p_val, &val_len);
	if (p_val != NULL)
	{
		MS_ASSERT((val_len < MS_MAX_UDN_LENGTH) && (val_len > 0));/* assert UDN non-empty and greater than MAX*/
		strncpy(p_params->net_descriptors.dest_id_info_data.dest_UDN, p_val, val_len);
		p_params->net_descriptors.dest_id_info_data.dest_UDN[val_len] = '\0';  /* null terminate */
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_DEST_ID_INFO;
	}
	p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
	GetNextVal(p_params_string, "gw_service_locator", &p_val, &val_len);
	if (p_val != NULL)
	{
		MS_ASSERT((p_params->params_bit_mask &
				   E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
		MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN_FUSION) && (val_len > 0));
		/* points to the pre allocated src buffer before coping data into it */
		p_params->source.path_source.p_path = src_buf;
		strncpy(p_params->source.path_source.p_path, p_val, val_len);
		p_params->source.path_source.p_path[val_len] = '\0';  /* null terminate */
		p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_PATH_SOURCE;
	}
}
#endif
/*---------------------------------------------------------------------------*/
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
void MS_MOR::ParseDrmParams( _in_ const char    *p_params_string,
			     _in_ ITEM_PARAMS   *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseDrmParams");

    const  char 	*p_val = NULL;
    unsigned int	 val_len;
    char license_id_packet_title[64];

    GetNextVal(p_params_string, "drm_license_identifier", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT(val_len > 0);

	p_params->drm_identifier_info.license_identifier_len = MSUTILS_AsciiToHex(p_val, val_len, (char *)p_params->drm_identifier_info.license_identifier, DRM_CLIENT_LICENSE_IDENTIFIER_LEN);

	/* each 2 chars in the string license ID presentation must be converted into 1 byte in the destination array*/
	MS_ASSERT(p_params->drm_identifier_info.license_identifier_len == val_len/2);

	sprintf(license_id_packet_title, "license ID byte array");

	MSUTILS_PrintPacket(license_id_packet_title,
			    (char*)p_params->drm_identifier_info.license_identifier,
			    p_params->drm_identifier_info.license_identifier_len);

	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
    }
    else
    {
      XDEBUG_WARN1_0("Didn't find the expected DRM params -(drm_license_identifier) - may be no DRM operation is required in this chain.");
    }

    return;
}
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
/*---------------------------------------------------------------------------*/
/**
 * @brief the client has the option to call Ms_PrepareItem in thrice.
	  In the first one the ext_info will include "level=1" and in the second one "level=2".
	  In some connection types this option is being used in order to separate the prepare to 2 deifferent stages.
	  The can call only one prepare without "level=1"
	  If the client will call PrepareItem with level=3 or larger than this, MS will return an err.
 * @pre
 *
 * @param p_params_string the ext_info string passed by the client
 * @param p_level out int parameter include the prepare level (1 or 2)
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void MS_MOR::ParsePrepareLevel(    _in_ const char	*p_params_string,
				   _in_ int	*p_level)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParsePrepareLevel");

    const  char	*val;
    unsigned int	 val_len;

    GetNextVal(p_params_string, "level", &val, &val_len);
    if (val != NULL)
    {
	if (val_len != 1)
	{
	    XDEBUG_ERR1_1("wrong 'level' parameter - %d", atoi(val));
	    MS_ASSERT_ZERO("wroneg 'level' parameter");
	}

	*p_level = atoi(val);

	XDEBUG_TRACE1_1("prepare 'level' parameter is %d", atoi(val));
    }
    else
    {
	/* if client didn't give a level param (it's ok in most of the connection types), give it default number '1' */
	*p_level = 1;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void MS_MOR::ParseVideoEncoding(
    _in_ MS_COMPONENT_ENCODING_TYPE    enc_type,
    _in_ ITEM_PARAMS *p_item_params)
/*!<
  \Description: Parses the video encoding type (MPEG2/MPEG4)
  \Parameters:
  \- enc_type : the video encoding type supplied by the client.
  \- p_item_params - Pointer to the item params bag that will include the
  parsed video encoding value
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseVideoEncoding");

    p_item_params->params_bit_mask |=
	(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING;

    switch (enc_type)
    {
	case MS_COMPONENT_ENC_VIDEO_MPEG1:
	    p_item_params->video_enc_type =
		E_ITEM_VIDEO_ENCODING_TYPE_MPEG1;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG2:
	    p_item_params->video_enc_type =
		E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG4:
	    p_item_params->video_enc_type =
		E_ITEM_VIDEO_ENCODING_TYPE_MPEG4;
	    break;

	case MS_COMPONENT_ENC_VIDEO_HEVC:
	    p_item_params->video_enc_type =
		E_ITEM_VIDEO_ENCODING_TYPE_HEVC;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG4_P2:
	    p_item_params->video_enc_type =
		E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2;
	    break;

	case MS_COMPONENT_ENC_VIDEO_VC1:
	    p_item_params->video_enc_type =
		E_ITEM_VIDEO_ENCODING_TYPE_VC1;
	    break;

	default:
	    if(enc_type > MS_COMPONENT_ENC_VIDEO_LAST && enc_type < MS_COMPONENT_ENC_TYPE_LAST)
	    {
		MS_ASSERT_ZERO("Expected video encoding and recieved audio encoding");
	    }
	    else
	    {
		XDEBUG_WARN1_1("Received illegal encoding value %d", enc_type);
		MS_ASSERT_ZERO("VALUE NOT HANDLED");
	    }
	    break;
    }
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::GetNextVal(_in_  const char	 *extra_params,
			     _in_  const char	 *var,
			     _out_ const char	**p_val,
			     _out_ unsigned int  *p_val_len)
/*!<
  \Description: Retrieves the first pair of (variable, value) from the given
  string. NOTE: values must be quoted by '"', and whitespace is ignored.
  \Parameters:
  \- item_ext_info : The extended params string
  \- var : A NULL terminated string holding the variable name. All the prints
  and strlen(var) are OK, since we know it's NULL terminated.
  \- p_val :  will point to the next value in the string
  \- p_val_len : will hold the value's length
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetNextVal");
    MS_STATUS ms_status = MS_STATUS_OK;
    char      *temp;
    XBOOL      var_found = XFALSE;
    /* in order to avoid substring confusion (like finding src_url when there is only download_src_url in the params),
     we're searching always the param name with space before it's first char */


    temp = (char*)strstr(extra_params, var); /* search for var in string */

    if (temp != NULL)
    {
	/* if this is not the first var, than a white spacse must appear before the first var char
	   (we're adding this check to avoid substring confusion
	   (like finding src_url when there is only download_src_url in the params))*/
	if((temp != extra_params) && (isspace(*(temp-1))))
	{
	    var_found = XTRUE;
	}
	else if(temp == extra_params)
	{
	    /* if this is the first param we're not expecting white space before it*/
	    var_found = XTRUE;
	}
    }

    if(var_found == XTRUE)
    {
	*p_val = temp+strlen(var);
	*p_val = SkipWhitespace(*p_val); /* get to assignment operator */
	if (**p_val != ASSIGN_CHAR)
	{
	    XDEBUG_ERR1_2("missing assignment char `%c' after variable %s",
			  ASSIGN_CHAR, var);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	*p_val = SkipWhitespace(*p_val+1);  /* get to quote character */
	if (**p_val != VAL_QUOTE)
	{
	    XDEBUG_ERR1_2("missing opening quote `%c' before value of %s",
			  VAL_QUOTE, var);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	(*p_val)++;   /* advance to first char of value (after quote)*/
	temp = (char *)strchr(*p_val, VAL_QUOTE);
	if (temp == NULL)
	{
	    XDEBUG_ERR1_2("missing closing quote `%c' after value of %s",
			  VAL_QUOTE, var);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	*p_val_len = temp - *p_val;   /* length of variable */
    }
    else
    {
	    *p_val = NULL;
	    *p_val_len = 0;
	    XDEBUG_TRACE3_1("variable `%s' isn't present in params string",
			    var);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("error while parsing extended params string");
    }
    return ms_status;
}


/*---------------------------------------------------------------------------*/
const char* MS_MOR::SkipWhitespace(_in_ const char *string_begin)
/*!<
  \Description: Skips whitespace (as defined in isspace()) in the given string,
  and returns a pointer to the first non-whitespace character.
  \Parameters:
  \- string_begin : begin point in string
  \Returns: first non-whitespace character if found, or null terminator.
  \*---------------------------------------------------------------------------*/
{
    while ((*string_begin != '\0') && isspace(*string_begin))
    {
	string_begin++;
    }

    return string_begin;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::ParseNetParams( _in_ ITEM_PARAMS		*p_params,
				  _in_ const char       *p_params_string,
				  _in_ char	*src_buf)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseNetParams");
    int num_netsrcs = 0 ;
    MS_NET_SRC	*p_netsrcs ;

    /* points to the pre allocated source buffer */
    p_netsrcs = (MS_NET_SRC*)src_buf;

    p_params->source.net_sources.num_netsrcs = 0 ;
    /* add all AV net srcs to the netsrc filter */
    ParseNetSrcs(p_params_string,
		 MS_NET_SRC_TYPE_AV,
		 p_netsrcs,
		 &num_netsrcs);

    /* add all DATA net srcs to the netsrc filter */
    ParseNetSrcs(p_params_string,
		 MS_NET_SRC_TYPE_DATA,
		 p_netsrcs,
		 &num_netsrcs);

    /* if we have net sources indicate that we have net sources */
    if (num_netsrcs)
    {
	XDEBUG_ASSERT(((p_params->params_bit_mask  & E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0 )  &&
		      (p_params->params_bit_mask  & E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL)== 0 );

	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES;
	p_params->source.net_sources.num_netsrcs = num_netsrcs ;
	p_params->source.net_sources.p_netsrcs = p_netsrcs;
    }
}


MS_STATUS MS_MOR::ParseNetSrcs(_in_ const char		*item_ext_info,
			       _in_ MS_NET_SRC_TYPE	 type,
			       _out_ MS_NET_SRC	*p_netsrcs,
			       _in_out_ int	*p_num_netsrcs)
/*!<
  \Description: Finds netsrcs in extended_info and parses them.
  \Parameters:
  \- item_ext_info: The extended info string
  \- type: one of MS_NET_SRC_TYPE_AV or MS_NET_SRC_TYPE_DATA
  \- p_netsrcs: array to hold the parsed AV net srcs
  \- p_num_netsrcs: number of elements in the array.
  NOTE: num_netsrcs is also an input parameter, meaning that the array might
  be partly filled when this function is called.
  \Returns: MS_STATUS_OK if string was parsed succesfully, MS_STATUS_ERROR
  otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseNetSrcs");
    MS_STATUS		 ms_status = MS_STATUS_OK;
    const char		*val;
    unsigned int	 val_len;
    char		*var_name = NULL;

    switch (type)
    {
	case MS_NET_SRC_TYPE_AV:
	    var_name = "av_net_src";
	    break;
	case MS_NET_SRC_TYPE_DATA:
	    var_name = "data_net_src";
	    break;
	case MS_NET_SRC_TYPE_INVALID:
	case MS_NET_SRC_TYPE_LAST:
	    XDEBUG_ERR1_1("type %d unrecognized", type);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    do
    {
	ms_status = GetNextVal(item_ext_info, var_name, &val, &val_len);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	if (val != NULL)
	{
	    ms_status = ParseIpAndPort(
		val, val_len,
		p_netsrcs[*p_num_netsrcs].ip_address,
		&(p_netsrcs[*p_num_netsrcs].port_num));
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* set type of netsrc to AV */
	    p_netsrcs[*p_num_netsrcs].type = type;

	    /* advance number of netsrcs, which is also index in array */
	    ++(*p_num_netsrcs);

	    /* advance pointer to end of current value, for next iteration */
	    item_ext_info = val + val_len;
	}
    }
    while (val != NULL);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::ParseIpAndPort(_in_ const char        *p_begin,
				 _in_ unsigned int       len,
				 _out_ char	*ip_address,
				 _out_ unsigned short	*p_port_num)
/*!<
  \Description: parses an ip_address:port string in the format
  "xxx.xxx.xxx.xxx:yyy". Copies the ip address string into the ip_address
  variable, converts port to an unsigned short and copies it into
  p_port_num_variable.
  \Parameters:
  \- p_begin: pointer to begining of "ip_address:port" string
  \- len : length of the "ip_address:port" string
  \- ip_address: will hold a copy of the ip_address.
  \- p_port_num_variable: will hold the port number
  \Returns: MS_STATUS_OK if string was parsed succesfully, MS_STATUS_ERROR
  otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseIpAndPort");
    MS_STATUS ms_status = MS_STATUS_OK;
    unsigned int addr_len;
    char *p_temp;

    /* find colon which separates ip_address from port number */
    p_temp = (char*)strchr(p_begin, ':');
    /* make sure it exists */
    if ((p_temp == NULL) || ((unsigned)(p_temp-p_begin) > len))
    {
	MS_ASSERT_ZERO("missing colon ':' in IP address");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* keep length of ip address */
    addr_len = p_temp-p_begin;
    /* copy ip address into extended params struct */
    strncpy (ip_address, p_begin, addr_len);
    ip_address[addr_len] = '\0'; /* null terminate */
    /* set p_begin to point to begining of port number */
    p_begin = p_temp+1;
    /* update length of string */
    len = (len - addr_len)  - 1; /* 1 for the colon, 1 for the newline */
    *p_port_num = (XUSHORT)strtol(p_begin, &p_temp, 10);
    if (p_temp != (p_begin + len))
    {
	MS_ASSERT_ZERO("port is not a number"); /* assert it's number */
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
void MS_MOR::ConvertHexStringToXI64(_in_ const char    *p_begin,
				    _in_ unsigned int   len,
				    _out_ char        **p_end,
				    _out_ XI64         *p_val64)
/*!<
  \Description: TBD
  \Parameters:
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertHexStringToXI64");


    XLONG    first = 0;
    XULONG   second = 0;
    char     first_bytes[9]; /* long plus null termination */
    char    *p_temp_end;

    /* hexa value, of two longs, may be up to 16 characters */
    MS_ASSERT(len <= 16);

    if (len <= 8)
    {
	second = strtoul (p_begin, p_end, 16);
	MS_ASSERT((second < 0xFFFFFFFF) ||
		  (second == 0xFFFFFFFF && errno != ERANGE));
    }

    else
    {
	second = strtoul (p_begin + len - 8, p_end, 16);
	memcpy (first_bytes, p_begin, len - 8);
	first_bytes[len - 8] = 0;
	first = strtol (first_bytes, &p_temp_end, 16);
    }

    /* save in output param */
    XI64SetLong(p_val64, first, second);

    XDEBUG_TRACE1_4("-MS_API- we've got two longs: [%X,%08X], set them in XI64 [%X,%08X]",
		    first, second,
		    MSUTILS::XI64Hi(p_val64), MSUTILS::XI64Low(p_val64));
}


/*---------------------------------------------------------------------------*/
void MS_MOR::GenerateUniqueMonitorID(_in_  XUCHAR  monitor_index,
				     _out_ XULONG *p_handle)
/*!<
  \Description: Generates a unique handle
		MUST BE CALLED WHILE MonitorsDatabaseSem is acquired
  \Parameters:
  \- p_handle : will store the generated handle
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GenerateUniqueMonitorID");

    /* counter which is used for generating unique handles for monitors */
    static XULONG counter = 0;

    if (++counter == 0x00FFFFFF) /* handle wrap */
	counter = 1;

    *p_handle = ADD_MONITOR_INDEX_TO_MONITOR_ID(monitor_index,counter);

    XDEBUG_TRACE1_3("-MS_API- counter=%d, index=%d, monitor_id=%d",
		    counter, monitor_index, *p_handle);
}

/*---------------------------------------------------------------------------*/
void MS_MOR::RemoveAllMonitors(_in_ XCONNECTION     xcon,
			       _in_ ITEM           *p_item)
/*!<
  \Description: Removed all monitors related to the specified xcon
  \Parameters:
  \- xcon : the xcon whose monitors should be deleted
  \- p_item : pointer to the relevant item (might be NULL on error cases. In such
	      cases monitors will only be destroyed from the local list)
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RemoveAllMonitors");

    MS_STATUS      ms_stop_status = MS_STATUS_OK;
    MS_ITEM_EVENT  ms_item_event;
    int            i;

    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    for (i=0; i<MAX_MONITOR_CLIENTS; i++)
    {
	if ((MonitorClients[i].xcon == xcon) && (MonitorClients[i].monitorId != 0))
	{
	    XDEBUG_TRACE1_3("-MS_API- stopping and destroying monitor id=%d, xcon = %d, p_item valid=",
			    MonitorClients[i].monitorId,
			    MonitorClients[i].xcon,
			    XBOOL_TO_STRING(XBOOLIFY(p_item != NULL)));

	    if (p_item != NULL)
	    {
		ms_stop_status = p_item->StopMonitor(
		    MonitorClients[i].monitorId,
		    ((MonitorClients[i].monitorRequest.type ==
		      MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION) ?
		     E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION :
		     E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES));

		/* send a notification with stop status */
		ms_item_event.type = MS_ITEM_EVENT_MONITOR_STOPPED;

		SendNfyItemMonitor(MonitorClients[i].xcon,
				   MonitorClients[i].callback,
				   MonitorClients[i].monitorId,
				   ms_stop_status,
				   &ms_item_event);
	    }
	    else
	    {
		XDEBUG_WARN1_1("monitor with id %d has no valid item, destroyed",
			       MonitorClients[i].monitorId);
	    }
	    /* instead of: MS_DestroyItemMonitor(MonitorClients[i].monitorId); */
	    memset (&MonitorClients[i], 0, sizeof (MS_MONITOR_CLIENT));
	}
    }

    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);
}
#ifdef ENABLE_STREAM_TO_NETWORK

void MS_MOR::HttpRequestCallback(HTTPSERVER_API_Connection_t connection,
			    HTTPSERVER_API_CB_STATUS_t cb_status,
			    HTTPSERVER_API_UserData_t user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttpRequestCallback");
    SYSTEM_STATUS  status;
    MS_REQUEST         req;
    int socket_fd;
    char	*header_string=NULL;	/* received pointer to header data */
    size_t	 header_string_length = 0;

    if(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED != cb_status)
    {
	XDEBUG_ERR1_0(" -MS_NETWORK_SERVER- http request arrived with error. this is fatal behavior , connection needs to be restarted. ");
	return;
    }
    memset((void*)&req, 0, sizeof(req));

    status = HTTPSERVER_API_Get_Socket(connection, &socket_fd);
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
    MS_MIL_DBG_2("-MS_API- -MS_NETWORK_SERVER- http request arrived with socket fd=%d, connection-handle=0x%x",socket_fd, connection);

     /*@note, the other parameters will be read from HTTPSERVER after context-switching, since we don't want to pass long strings
      (uri, ip-addr, range) in the message... */
    req.tag = E_MS_REQ_HTTP_GET_REQUEST;
    req.params.http_get_request.socket_fd = socket_fd;
    req.params.http_get_request.http_server_conn = connection;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));
    return;
}


/*---------------------------------------------------------------------------*/
/**
 * @brief Handle http callback iunder event manager thread.
 *        this method will result on calling 'run' if 'run' was already requested and being stalled.
 *        in addition , we'll need to either have only data channel available or callback recieved on command channel.
 *        if the above exists, we'll call run.
 *        if 'run' wasn't called, we'll send response to the  client.
 * @pre MS_HttpRequestCallback
 *
 * @param p_socket_fd        socket to send data to
 * @param p_http_server_conn     indicates which feature the client supports.
 * @temporal asynchronous, long
 */

void MS_MOR::HandleHttpRequestCallback(   _in_ int			*p_socket_fd,
						     _in_ HTTPSERVER_API_Connection_t *p_http_server_conn)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleHttpRequestCallback");
    MS_VERTICAL_HTTP_REQ_INFO request_info;
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS item_params;
    ITEM		*p_item;
    MS_STATUS		 ms_status = MS_STATUS_OK;
    SESSION		*p_session = NULL;
    XCONNECTION	 xcon;
    NET_CALLBACK_INFO callback_info;

    /* get request info */
    ms_status = ParseHttpRequest(*p_http_server_conn, &request_info);
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_TRACE1_2("-MS_NETWORK_SERVER- failed to parse vertical request with http_server_conn = %d and socket =%d",
			*p_http_server_conn,
			*p_socket_fd);
	MS_ASSERT_ZERO("-MS_NETWORK_SERVER- can't parse vertical request");
	/* @tbd, need to add to WP on error hanlding . how will the media connection be closed at this stage ?
	   do we want to call HTTP_NET_LAYER::SendErrorAndClose(*p_http_server_conn, *p_socket_fd, MS_STATUS_ERROR); ? */
	close(*p_socket_fd);

	/* also raise error locally */
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /*get the item that corresponds to this http request  */
    callback_info.cm_id = request_info.cm_connection_id;
    callback_info.http_callback_identifier = request_info.http_callback_identifier;
    memset(&action_list,0,sizeof(action_list));
    p_item = ITEM_MGR::GetItemByCallbackInfo(&callback_info);
    if (p_item == XNULL)
    {
	XDEBUG_TRACE1_2("-MS_NETWORK_SERVER- can't find item with given cm_connection %d and http_callback_identifier %d. Sending error to client",
			request_info.cm_connection_id,
			request_info.http_callback_identifier);
	MS_ASSERT_ZERO("-MS_NETWORK_SERVER- can't find item with given cm_connection  and http_callback_identifier");

	HTTP_NET_LAYER::SendErrorAndClose(*p_http_server_conn, *p_socket_fd, MS_STATUS_INVALID_ITEM);

	/* also raise error locally */
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
    xcon = p_item->GetXconnection();
    XDEBUG_TRACE1_1("-MS_NETWORK_SERVER- Found Item with xcon=%d",xcon);

    MS_MIL_DBG_4("-MS_API- -MS_NETWORK_SERVER- xcon = %d http request arrived with socket fd=%d, cm-id=%d, connection-handle=0x%x", xcon,
		 *p_socket_fd, request_info.cm_connection_id, *p_http_server_conn);

    if(request_info.channel_type == E_CONNECTION_TYPE_DATA_CHANNEL)
    {
	/* first send response to this HTTP Get request. continue the flow within the callback. */
	/*@tbd do I need to send the protocol version also ?     */
	item_params.net_descriptors.protocol_ver = request_info.protocol_ver;
	item_params.net_descriptors.cm_connection = request_info.cm_connection_id;
	item_params.net_descriptors.data_socket_info.socket_fd = *p_socket_fd;
	item_params.net_descriptors.data_socket_info.http_server_handle = *p_http_server_conn;

	item_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

	item_params.net_descriptors.net_params_bit_mask =
	      (uint32_t)E_ITEM_NET_PARAM_TYPE_NET_PROTOCOL_VERSION
	    | (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION
	    | (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO;
    }
    else
    {
	item_params.net_descriptors.command_socket_info.socket_fd = *p_socket_fd;
	item_params.net_descriptors.command_socket_info.http_server_handle = *p_http_server_conn;
	item_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	item_params.net_descriptors.net_params_bit_mask =
	    (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO;
    }

    /* Propagate the request down to the chain. */
    action_list.xcon_type = p_item->GetXconType();
    switch(p_item->GetXconType())
    {
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	action_list.actions_bit_map =
	    (uint32_t)E_ITEM_PB_TO_NET_ACT_HTTP_REQ_RECEIVED;
	    p_item->DoActionList(&action_list, &item_params, RunStreamToNetCallback);
	break;
	case MS_XCON_TYPE_LIVE_TO_NET:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_LIVE_TO_NET_ACT_HTTP_REQ_RECEIVED;
	    p_session = SESSION_MGR::GetSessionByXcon(xcon);
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->DoActionList(xcon, &action_list, &item_params, RunStreamToNetCallback);
		break;
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_USB_CAM_LIVE:
	    MS_ASSERT_ZERO("shouldn'e get HTTP GET request in this connection type");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("INVALID connection type");
	    break;
    }

XDEBUG_EXIT_POINT:
    return;
}

MS_STATUS  MS_MOR::ParseHttpRequest( _in_ HTTPSERVER_API_Connection_t http_server_conn,
				      _out_ MS_VERTICAL_HTTP_REQ_INFO *p_request_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseHttpRequest");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS  status;
    char	*header_string=NULL;	/* received pointer to header data */
    size_t	 header_string_length = 0;
    XULONG	 cm_connection_id;
    XULONG       channel_type;
    XULONG	protocol_ver = E_NETWORK_PROTOCOL_VERSION_INVALID;
    int http_callback_identifier;

    /* retrieve cm_connection_id */
    status = HTTPSERVER_API_GetHeaderValue(http_server_conn,
					   (char *)"scid.dlna.org",
					   &header_string,
					   &header_string_length);
#if defined(HIJACK_CONNECTION_FOR_TESTING)
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status) || status == HTTPSERVER_API_STATUS_ITEM_NOT_FOUND);
#else
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
    MS_ASSERT(header_string != 0);
#endif

#if defined(HIJACK_CONNECTION_FOR_TESTING)
    if (status == HTTPSERVER_API_STATUS_OK)
    {
	cm_connection_id = atoi(header_string);
	XDEBUG_TRACE1_2("cm_connection_id is %s, converted to %d", header_string, cm_connection_id);
    }
    else
    {
	XDEBUG_TRACE1_0("No cm_connection_id in this request, using default");
	protocol_ver = E_NETWORK_PROTOCOL_VERSION_BASIC ;  /* no trick mode*/
	cm_connection_id = 0xc0ffee;
    }
#else
    if (status != HTTPSERVER_API_STATUS_OK)
    {
	XDEBUG_ERR1_1("HTTPSERVER_API_GetHeaderValue for cm_connection_id fails. status = %d", status);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    cm_connection_id = atoi(header_string);
#endif

    /* retrieve http_cb_id */
    status = HTTPSERVER_API_GetHeaderValue(http_server_conn,
					   (char*)"MS_Prefix.http_callback_id",
					   &header_string,
					   &header_string_length);
#if defined(HIJACK_PB_CHAIN_TO_PB_TO_NETWORK) || defined(HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK)
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status) || status == HTTPSERVER_API_STATUS_ITEM_NOT_FOUND);
#else
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
    MS_ASSERT(header_string != 0);
#endif

#if defined(HIJACK_PB_CHAIN_TO_PB_TO_NETWORK) || defined(HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK)
    if (status == HTTPSERVER_API_STATUS_OK)
    {
	http_callback_identifier = atoi(header_string);
	XDEBUG_TRACE1_2("cb identifier is %s, converted to %d", header_string, http_callback_identifier);
    }
    else
    {
	XDEBUG_TRACE1_0("No http_callback_identifier in this request, using default");
	http_callback_identifier = 777;
    }
#else
    if (status != HTTPSERVER_API_STATUS_OK)
    {
	XDEBUG_ERR1_1("HTTPSERVER_API_GetHeaderValue for http_callback_identifier fails. status = %d", status);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    http_callback_identifier = atoi(header_string);
    XDEBUG_TRACE1_2("cb identifier is %s, converted to %d", header_string, http_callback_identifier);
#endif

    /* retrieve channel_type */
    status = HTTPSERVER_API_GetHeaderValue(http_server_conn,
					   (char*)"MS_Prefix.connection_type",
					   &header_string,
					   &header_string_length);
    /* this field is not mandatory so we allow "NOT_FOUND" status */
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status) || status == HTTPSERVER_API_STATUS_ITEM_NOT_FOUND);

    if (status == HTTPSERVER_API_STATUS_OK)
    {
	channel_type = atoi(header_string);
	XDEBUG_TRACE1_2("channel_type is %s, converted to %d", header_string, channel_type);
    }
    else
    {
	XDEBUG_TRACE1_0("header connection_type not found. channel_type is defaulted to E_CONNECTION_TYPE_DATA_CHANNEL");
	/*since no connection type available,this might indicate horizontal or vertical with lower version.
	  , set to minumum capabilities as possible. */
	channel_type = E_CONNECTION_TYPE_DATA_CHANNEL ;
    }
    if(channel_type == E_CONNECTION_TYPE_DATA_CHANNEL)
    {
	/* protocol version must come on the first command , and we don't care about it on the second command */
	status = HTTPSERVER_API_GetHeaderValue(http_server_conn,
					       (char*)"MS_Prefix.protocol_version",
					       &header_string,
					       &header_string_length);
	MS_ASSERT(SYSTEM_STATUS_IS_OK(status) || status == HTTPSERVER_API_STATUS_ITEM_NOT_FOUND);

	if (status == HTTPSERVER_API_STATUS_OK)
	{
	    protocol_ver = atoi(header_string);
	    XDEBUG_TRACE1_2("-MS_NETWORK_SERVER- protocol_ver  is %s, converted to %d", header_string, protocol_ver);
	    MS_ASSERT((protocol_ver  > E_NETWORK_PROTOCOL_VERSION_INVALID) &&
		      ( protocol_ver < E_NETWORK_PROTOCOL_VERSION_LAST)) ;
	}
	else
	{
	    protocol_ver = E_NETWORK_PROTOCOL_VERSION_BASIC ;
	}
    }

    /* update p_request_info */
    memset(p_request_info, 0, sizeof(MS_VERTICAL_HTTP_REQ_INFO));
    p_request_info->cm_connection_id = cm_connection_id;
    p_request_info->channel_type = channel_type;
    p_request_info->protocol_ver = (NETWORK_PROTOCOL_VERSION)protocol_ver;
    p_request_info->http_callback_identifier = http_callback_identifier;

XDEBUG_EXIT_POINT:
    return ms_status;
}



void MS_MOR::HttpRequestCallbackDone(_in_ ITEM             *p_item,
				     _in_ ITEM_ACTION_LIST *p_action_list,
				     _in_ ITEM_PARAMS      *p_out_params,
				     _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttpRequestCallbackDone");
    bool is_pending_exists = false;
    int                          pending_socket_fd;
    HTTPSERVER_API_Connection_t  pending_http_server_conn;

	XDEBUG_TRACE1_0("reset the seek state as false");
	p_item->SetInSeek(false);

    XDEBUG_TRACE1_2("Handling the client request is completed. xcon = %d, result = %s", p_item->GetXconnection(), MS_COMMON::StatusToString(result));

    /* if the action-list included action of HEAD request - update the state of the head request in the request entry from RUNNING to INVALID */
    if (
		( (p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) &&
	  (p_action_list->actions_bit_map & (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)) ||
	( (p_action_list->xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
	  (p_action_list->actions_bit_map & (uint32_t)E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST))  ||
		( (p_action_list->xcon_type == MS_XCON_TYPE_TRANSFER_TO_NET) &&
          (p_action_list->actions_bit_map & (uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)) ||
        ( (p_action_list->xcon_type == MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT) &&
          (p_action_list->actions_bit_map & (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_PROCESS_HTTP_HEAD_REQUEST))
		  )
    {
		XDEBUG_TRACE1_0("Since a head request is completed - updating its state");
		HorizontalClientUpdateRequestState(p_item, "HEAD", E_NET_REQUEST_STATE_INVALID);
	}

    /* if the action-list included action of GET request - update the state of the get request in the request entry from PROCESSING to RUNNING.
       Then, check if there is a pending request and handle it accordingly */
    if (( (p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) &&
	  (p_action_list->actions_bit_map & (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST)) ||
	( (p_action_list->xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
	  (p_action_list->actions_bit_map & (uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING)))
    {
		XDEBUG_TRACE1_0("Since a SEEK request is completed - updating request's state to RUNNING");
		HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_RUNNING);
		HorizontalClientHandlePendingGetRequest(p_item);
    }
}

MS_STATUS MS_MOR::RegisterNetworkClientListener(MS_NETWORK_CLIENT_LISTENER listener)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_RegisterNetworkClientListener");
    MS_STATUS status = MS_STATUS_ERROR;

    XDEBUG_TRACE1_1("-MS_API- func = %p", listener);

    /* if there already is a listener then return an error without registering the new listener */
    XERR_GO(g_ms_mor_network_listener == (MS_NETWORK_CLIENT_LISTENER)XNULL);

    g_ms_mor_network_listener = listener;
    status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    return status;

}

MS_STATUS MS_MOR::GetTranscodingConfigValues(uint16_t *port, char *buffer, size_t max_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_GetTranscodingConfigValues");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS sys_status;
    SYSTEMCONFIG_HANDLE  systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t value;
    /* The transcoding path format is [/][*][PATH][/][*][\0] ([] due to warnings in compilation) while PATH
       is the string from the config file. Since we get only the PATH from the config, we should accomplish
       the transcoding path according to the format */
    size_t length = max_length - 4;
    buffer[0] = '/';

    /* Open the SYSTEMCOMMON config file*/
    sys_status = SYSTEMCONFIG_OpenFile(MS_SYSTEMCOMMON_CONFIG_FILE, &systemcommon_conf_file);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to open config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* Get the streaming path*/
    sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
											 MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_SECTION,
					    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_STR,
					    (uint32_t *)&length,
					    buffer+1);
    if ((!SYSTEM_STATUS_IS_OK(sys_status)) || (length > (max_length-4)))
    {
	XDEBUG_WARN1_1("Failed to get string var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_STR);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    buffer[length+1] = '/';
    buffer[length+2] = '*';
    buffer[length+3] = '\0';

    /* now get the port */
    sys_status =  SYSTEMCONFIG_GetIntegerValue(systemcommon_conf_file,
					    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_SECTION,
					    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_PORT_NUM,
					    &value);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to get the integer var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_PORT_NUM);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    MS_ASSERT(!(0xFFFF0000 & value)); /* Make sure that the following cast is valid */
    *port = (uint16_t)value;

    XDEBUG_TRACE1_4("%s=[%s] port=%d (len=%d(+4))",
		    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_STR,
		    buffer,
		    *port,
		    length);

XDEBUG_EXIT_POINT:
    if (systemcommon_conf_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
	/* Close the SYSTEMCOMMON config file*/
	sys_status = SYSTEMCONFIG_CloseFile(systemcommon_conf_file);

	if (!SYSTEM_STATUS_IS_OK(sys_status))
	{
	    XDEBUG_ERR1_1("Failed to close config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
	}
    }
    return ms_status;
}

/* NOTE: The systemconfig file is again opened here and the values specific to side loading and trasfer are read.
This function is not merged with the transcoding to network function above because transcoding to network and transcoding to disk and
then transfer are different features which can exist on their own, so the config file for sideloading and transfer  may not have
the values related to transcoding to network.
 */

MS_STATUS MS_MOR::GetSideloadingTransferConfigValues(uint16_t *port, char *buffer, size_t max_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_GetSideloadingTransferConfigValues");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS sys_status;
    SYSTEMCONFIG_HANDLE  systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t value;
    /* The transfer path format is [/][*][PATH][/][*][\0] ([] due to warnings in compilation) while PATH
       is the string from the config file. Since we get only the PATH from the config, we should accomplish
       the transcoding path according to the format */
    size_t length = max_length - 4;
    buffer[0] = '/';

    /* Open the SYSTEMCOMMON config file*/
    sys_status = SYSTEMCONFIG_OpenFile(MS_SYSTEMCOMMON_CONFIG_FILE, &systemcommon_conf_file);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to open config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* Get the streaming path*/
    sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
					    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_SECTION,
					    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSFER_STR,
					    (uint32_t *)&length,
					    buffer+1);
    if ((!SYSTEM_STATUS_IS_OK(sys_status)) || (length > (max_length-4)))
    {
	XDEBUG_WARN1_1("Failed to get string var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_TRANSFER_STR);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    buffer[length+1] = '/';
    buffer[length+2] = '*';
    buffer[length+3] = '\0';

    /* now get the port */
    sys_status =  SYSTEMCONFIG_GetIntegerValue(systemcommon_conf_file,
					    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_SECTION,
					    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSFER_PORT_NUM,
					    &value);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to get the integer var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_TRANSFER_PORT_NUM);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    MS_ASSERT(!(0xFFFF0000 & value)); /* Make sure that the following cast is valid */
    *port = (uint16_t)value;

    XDEBUG_TRACE1_4("%s=[%s] port=%d (len=%d(+4))",
		    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSFER_STR,
		    buffer,
		    *port,
		    length);

XDEBUG_EXIT_POINT:
    if (systemcommon_conf_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
	/* Close the SYSTEMCOMMON config file*/
	sys_status = SYSTEMCONFIG_CloseFile(systemcommon_conf_file);

	if (!SYSTEM_STATUS_IS_OK(sys_status))
	{
	    XDEBUG_ERR1_1("Failed to close config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
	}
    }
    return ms_status;
}

MS_STATUS MS_MOR::GetStreamingConfigValues(uint16_t *port,char *buffer, size_t max_length)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetStreamingConfigValues");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS sys_status;
	uint32_t value = 0;
    SYSTEMCONFIG_HANDLE  systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;
    /* The srteaming path format is [/][*][PATH][/][*][\0] ([] due to warnings in compilation) while PATH
       is the string from the config file. Since we get only the PATH from the config, we should accomplish
       the streaming path according to th format */
    size_t length = max_length - 4;
    buffer[0] = '/';

    /* Open the SYSTEMCOMMON config file*/
    sys_status = SYSTEMCONFIG_OpenFile(MS_SYSTEMCOMMON_CONFIG_FILE, &systemcommon_conf_file);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to open config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* Get the streaming path*/
    sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
					    MS_SYSTEMCOMMON_CONFIG_FILE_STREAMING_SECTION,
					    MS_SYSTEMCOMMON_CONFIG_FILE_STRAMING_STR,
					    (uint32_t *)&length,
					    buffer+1);
    if ((!SYSTEM_STATUS_IS_OK(sys_status)) || (length > (max_length-4)))
    {
	XDEBUG_WARN1_1("Failed to get string var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_STRAMING_STR);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    buffer[length+1] = '/';
    buffer[length+2] = '*';
    buffer[length+3] = '\0';

    XDEBUG_TRACE1_3("%s=[%s] (len=%d(+4))",
		    MS_SYSTEMCOMMON_CONFIG_FILE_STRAMING_STR,
		    buffer,
		    length);
	 /* now get the port */
    sys_status =  SYSTEMCONFIG_GetIntegerValue(systemcommon_conf_file,
					    MS_SYSTEMCOMMON_CONFIG_FILE_STREAMING_SECTION,
					    MS_SYSTEMCOMMON_CONFIG_FILE_HTTP_PORT_NUM,
					    &value);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to get the integer var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_HTTP_PORT_NUM);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    MS_ASSERT(!(0xFFFF0000 & value)); /* Make sure that the following cast is valid */
    *port = (uint16_t)value;

XDEBUG_EXIT_POINT:
    if (systemcommon_conf_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
	/* Close the SYSTEMCOMMON config file*/
	sys_status = SYSTEMCONFIG_CloseFile(systemcommon_conf_file);

	if (!SYSTEM_STATUS_IS_OK(sys_status))
	{
	    XDEBUG_ERR1_1("Failed to close config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
	}
    }
    return ms_status;

    return MS_STATUS_ERROR;

}
MS_STATUS MS_MOR::GetStreamToHorizontalClientConfigValues(uint16_t *port, char *buffer, size_t max_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_GetStreamToHorizontalClientConfigValues");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS sys_status;
    SYSTEMCONFIG_HANDLE  systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t value;
    size_t length = max_length - 4;
    buffer[0] = '/';
    sys_status = SYSTEMCONFIG_OpenFile(MS_SYSTEMCOMMON_CONFIG_FILE, &systemcommon_conf_file);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to open config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
											 MS_SYSTEMCOMMON_CONFIG_FILE_STREAMING_SECTION,
					    MS_SYSTEMCOMMON_CONFIG_FILE_STREAM_HORIZONTAL_CLIENT_STR,
					    (uint32_t *)&length,
					    buffer+1);
    if ((!SYSTEM_STATUS_IS_OK(sys_status)) || (length > (max_length-4)))
    {
	XDEBUG_WARN1_1("Failed to get string var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_STREAM_HORIZONTAL_CLIENT_STR);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    buffer[length+1] = '/';
    buffer[length+2] = '*';
    buffer[length+3] = '\0';
    sys_status =  SYSTEMCONFIG_GetIntegerValue(systemcommon_conf_file,
					    MS_SYSTEMCOMMON_CONFIG_FILE_STREAMING_SECTION,
					    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_PORT_NUM,
					    &value);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to get the integer var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_PORT_NUM);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    MS_ASSERT(!(0xFFFF0000 & value)); /* Make sure that the following cast is valid */
    *port = (uint16_t)value;
    XDEBUG_TRACE1_4("%s=[%s] port=%d (len=%d(+4))",
		    MS_SYSTEMCOMMON_CONFIG_FILE_STREAM_HORIZONTAL_CLIENT_STR,
		    buffer,
		    *port,
		    length);
XDEBUG_EXIT_POINT:
    if (systemcommon_conf_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
	sys_status = SYSTEMCONFIG_CloseFile(systemcommon_conf_file);
	if (!SYSTEM_STATUS_IS_OK(sys_status))
	{
	    XDEBUG_ERR1_1("Failed to close config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
	}
    }
    return ms_status;
}

MS_STATUS MS_MOR::InitialiseHTTPServer(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_InitialiseHTTPServer");
    SYSTEM_STATUS status;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* init http deamon */
	status = HTTPSERVER_API_Init();
	if(status != HTTPSERVER_API_STATUS_OK )
	{
	    MS_ASSERT_ZERO("Failed to initialize http server. ");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
#ifdef ENABLE_TRANSCODING
	ms_status = GetTranscodingConfigValues(&TranscodingPort, TranscodingUri, MAX_HTTP_PATH_PREFIX);
	if (ms_status != MS_STATUS_OK)
	{
	    XDEBUG_WARN1_0("Failed to get transcoding values ....continuing with init");
		/* if config values for one feature are not found, don't fail the init, just goto the next feature.  */
		ms_status = MS_STATUS_OK;
	}
	else
	{
		XDEBUG_TRACE1_2("Transcoding prefix = '%s', Transcoding port = %d", TranscodingUri, TranscodingPort);

		status = HTTPSERVER_API_PBAG_Create(&pbag);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to create param bag");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		status = HTTPSERVER_API_PBAG_SetParam_Uri( pbag, TranscodingUri);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to set param URI");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		status =     HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag, NULL);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to set param URI data ");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
								HorizontalClientHttpRequestCallback);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Setting Transcoding callback failed, reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, (char *)"0.0.0.0");
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Couldn't set listening ip address (interface): reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_Port(pbag, TranscodingPort);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Couldn't set Transcoding port: reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_Register_Uri_CB(pbag);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Registrations against HTTP server for transcoding request - failed , reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
    }
#endif

#ifdef ENABLE_SIDELOADING
	/* Now register the same callback agin for sideloading and trasfer */
	/* If a pbag with the same triplet (uri, IP addr, port) is already registered only then we get error */
	ms_status = GetSideloadingTransferConfigValues(&TransferPort, TransferUri, MAX_HTTP_PATH_PREFIX);
	if (ms_status != MS_STATUS_OK)
	{
	     XDEBUG_WARN1_0("Failed to get side loading transfer  values ....continuing with init");
		/* if config values for one feature are not found, don't fail the init, just goto the next feature.  */
		ms_status = MS_STATUS_OK;
	}
	else
	{
		XDEBUG_TRACE1_2("Transfer prefix = '%s', Transfer port = %d", TransferUri, TransferPort);

		pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
		status = HTTPSERVER_API_PBAG_Create(&pbag);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to create param bag");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		status = HTTPSERVER_API_PBAG_SetParam_Uri( pbag, TransferUri);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to set param URI");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		status =     HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag, NULL);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to set param URI data ");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
								HorizontalClientHttpRequestCallback);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Setting Transfer callback failed, reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, (char *)"0.0.0.0");
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Couldn't set listening ip address (interface): reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_Port(pbag, TransferPort);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Couldn't set Transfer port: reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_Register_Uri_CB(pbag);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Registrations against HTTP server for transfer request - failed , reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
    }
#endif

    /*Register for live streaming cb*/
    ms_status = GetStreamingConfigValues(&StreamingPort, StreamingPath, MAX_HTTP_PATH_PREFIX);
    if (ms_status != MS_STATUS_OK)
    {
	     XDEBUG_WARN1_0("Failed to get streaming config values ....continuing with init");
		/* if config values for one feature are not found, don't fail the init, just goto the next feature.  */
		ms_status = MS_STATUS_OK;
    }
    else
	{
		XDEBUG_TRACE1_2("Streaming prefix = '%s & streaming port = %d'", StreamingPath,StreamingPort);
		status = HTTPSERVER_API_PBAG_Create(&pbag);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to create param bag");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag, StreamingPath);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to set param URI");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		status =     HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag, NULL);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to set param URI data ");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
								HttpRequestCallback);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Setting callback URL failed, reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, (char *)"0.0.0.0");
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Couldn't set listening ip address (interface): reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_Port(pbag, (uint16_t)StreamingPort);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Couldn't set port: reason %d" , StreamingPort) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_Register_Uri_CB(pbag);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Registrations against HTTP server failed , reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
    }
	/* Register to stream to horizontal client without transcoding*/
	ms_status = GetStreamToHorizontalClientConfigValues(&TranscodingPort, StreamToHorizontalClientPath, MAX_HTTP_PATH_PREFIX);
	if (ms_status != MS_STATUS_OK)
	{
	     XDEBUG_WARN1_0("Failed to get Stream to Horizontal client values ....continuing with init");
		/* if config values for one feature are not found, don't fail the init, just goto the next feature.  */
		ms_status = MS_STATUS_OK;
	}
	else
	{
		XDEBUG_TRACE1_2(" Stream to Horizontal client prefix = '%s', Streaming port = %d", StreamToHorizontalClientPath, TranscodingPort);

		status = HTTPSERVER_API_PBAG_Create(&pbag);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to create param bag");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_Uri( pbag, StreamToHorizontalClientPath);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to set param URI");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status =     HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag, NULL);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			MS_ASSERT_ZERO("Failed to set param URI data ");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
								HorizontalClientHttpRequestCallback);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Setting Stream to Horizontal Client callback failed, reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, (char *)"0.0.0.0");
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Couldn't set listening ip address (interface): reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_PBAG_SetParam_Port(pbag, TranscodingPort);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Couldn't set Horizontal client Streaming port: reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		status = HTTPSERVER_API_Register_Uri_CB(pbag);
		if(status != HTTPSERVER_API_STATUS_OK )
		{
			XDEBUG_WARN1_1("Registrations against HTTP server for Horizontal client streaming - failed , reason %d" , status) ;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
    }
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_API- HTTPSERVER Init Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;

}

/* Transcoding callbacks */
void MS_MOR::HorizontalClientHttpRequestCallback(HTTPSERVER_API_Connection_t connection,
					       HTTPSERVER_API_CB_STATUS_t cb_status,
					       HTTPSERVER_API_UserData_t user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_HorizontalClientHttpRequestCallback");
    SYSTEM_STATUS  status;
    MS_REQUEST         req;
    int socket_fd;

    if(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED != cb_status )
    {
	XDEBUG_ERR1_0(" -MS_NETWORK_SERVER- http request arrived with error. this is fatal behavior , connection needs to be restarted. ");
	return;
    }
    status = HTTPSERVER_API_Get_Socket(connection, &socket_fd);
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
    MS_MIL_DBG_2("-MS_API- -MS_NETWORK_SERVER- http request arrived with socket fd=%d, connection-handle=0x%x for either transcoding or transfer or live to horizontal client",socket_fd, connection);

    memset((void*)&req, 0, sizeof(req));
    /*@note, the other parameters will be read from HTTPSERVER after context-switching, since we don't want to pass long strings
     (uri, ip-addr, range) in the message... */
    req.tag = E_MS_REQ_HORIZONTAL_CLIENT_HTTP_GET;
    req.params.http_get_request.socket_fd = socket_fd;
    req.params.http_get_request.http_server_conn = connection;
   EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));
}

void MS_MOR::HandleHorizontalClientHttpRequestCallback(   _in_ int			*p_socket_fd,
							_in_ HTTPSERVER_API_Connection_t *p_http_server_conn)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_HandleHorizontalclientHttpRequestCallback");
    SYSTEM_STATUS  status;
	MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_client_entry;
    int net_request_index;

    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    char method[MAX_METHOD_STRING_LEN]="";
    ITEM  *p_item;
    ITEM_ACTION_LIST  action_list;
    ITEM_PARAMS  item_params;
    MS_STATUS            request_status;
    XBOOL                is_new_entry_added, can_run_now;

	XBOOL force_create_new_entry = XFALSE;
    char *client_uri;
    size_t client_uri_length = 0;
	size_t length_to_compare = 0;
	int comparison_result = 0;

    /* extract the method from HTTPSERVER*/
    status = HTTPSERVER_API_GetMethod(*p_http_server_conn, method, sizeof(method));
    XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = HTTPSERVER_API_GetPath(
	*p_http_server_conn,
	&client_uri,
	&client_uri_length);
    XERR_GO(SYSTEM_STATUS_IS_OK(status));

    XDEBUG_TRACE1_2("Handling client request, method=%s path=%s", method, client_uri);
#ifdef ENABLE_TRANSCODING
	/* If it's a GET request then Check if the request is on a path in which seek is possible. if not, then set force_create_new_entry to true
	   so that net request manager creates a new entry for this request and notifies CORE */

    if (IS_HTTP_GET_METHOD(method))
    {

		length_to_compare = strnlen(TranscodingUri, MAX_HTTP_PATH_PREFIX);
		/* Don't compare the "/" and the "*" which are included as part of the length. */
		length_to_compare -= 2;

		XDEBUG_TRACE1_2("length_to_compare = %d, string to compare = %s", length_to_compare, TranscodingUri);

		comparison_result = strncmp(TranscodingUri, client_uri, length_to_compare);

		if (comparison_result != 0)
		{
			force_create_new_entry = XTRUE;
		}

		XDEBUG_TRACE1_3("After Comparing with transcoding URL prefix = %s comparison_result = %d force_create_new_entry = %d",
						TranscodingUri, comparison_result, force_create_new_entry);
	}
#endif
    p_net_request_mgr->HandleNewRequest(method,
										*p_http_server_conn,
										*p_socket_fd,
										&request_status,
										&p_client_entry,
										&net_request_index,
										&is_new_entry_added,
										&can_run_now,
										&p_item,
										force_create_new_entry);

    /* act according to the returned value */
    if (request_status == MS_STATUS_OK)
    {
		if (is_new_entry_added)
		{
	    /* Notify CORE on the new request */
	    XDEBUG_TRACE1_2("Informing CORE on the new request, index_in_cache=%d, pointer=0x%x", net_request_index, p_client_entry);
	    SendNfyNetworkListener(*p_http_server_conn, p_client_entry);
	}

		if (can_run_now)
		{
			/* in this case - p_item should be valid */
			MS_XERR_AB(p_item != XNULL);
			/* use p_item to server the request */
			memset(&item_params, 0, sizeof(item_params));
			item_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

			/* No implementation for second GET in DLNA yet. Will be added in next WP */
			if (p_item->GetXconType() == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
			{
				MS_ASSERT_ZERO("receive request from client while media connection already exist. can be in run / stop / MSSI raised states."
							   "Sending error response to client and closing socket.");
				/* notify client... */
				HTTP_NET_LAYER::SendErrorAndClose(*p_http_server_conn, *p_socket_fd, MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR);
				MS_XERR_AB(p_item->GetXconType() != MS_XCON_TYPE_PLAYBACK_TO_NETWORK);
			}

			if (IS_HTTP_GET_METHOD(method))
			{
				/* prepare item's params for GET request's action */
				XDEBUG_TRACE1_0("Updating Item's params with the get-request's handle and calling it to do ACT_HTTP_REQ_RECEIVED");
				item_params.net_descriptors.data_socket_info.http_server_handle = *p_http_server_conn;
				item_params.net_descriptors.data_socket_info.socket_fd = *p_socket_fd;
				item_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO;
				/* call the required action-lists for this seek transition */
				DoGetRequestTransitionActions(p_item, &item_params);
			}
			else if (IS_HTTP_HEAD_METHOD(method))
			{
				memset(&action_list, 0, sizeof(action_list));
				action_list.xcon_type = p_item->GetXconType();

				/* prepare item's params for HEAD request's action */

				/* The command socket is really the socket to which the HEAD response should be written. It's the command socket in the sense it's not the socket to which stream data is NOT written; It's not the command socket in the sense of vertical home networking.  */
				XDEBUG_TRACE1_0("Updating Item's params with the head-request's handle and calling it to do ACT_PROCESS_HTTP_HEAD_REQUEST");
				item_params.net_descriptors.command_socket_info.http_server_handle = *p_http_server_conn;
				item_params.net_descriptors.command_socket_info.socket_fd = *p_socket_fd;
				item_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO;

				/* call the required action-list for this seek transition */
		DoHeadRequestAction(p_item, &item_params);
			}
		}
		/* note - all other cases are already handled completely inside net_request_mgr */
    }
    /* note - error cases are already handled completely inside net_request_mgr */

XDEBUG_EXIT_POINT:
    return;
}
/*---------------------------------------------------------------------------*/
void MS_MOR::DoHeadRequestAction( _in_ ITEM*           p_item,
				     _in_ ITEM_PARAMS*    p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO("DoHeadRequestAction");
    ITEM_ACTION_LIST	 action_list;

    HorizontalClientUpdateRequestState(p_item, "HEAD", E_NET_REQUEST_STATE_RUNNING);
    /* prepare the action-list */
    memset(&action_list, 0, sizeof(action_list));
    action_list.xcon_type = p_item->GetXconType();

    if (action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
    {
	action_list.actions_bit_map =
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST;
    }
    else if(action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
    {
	action_list.actions_bit_map =
	    (uint32_t)E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST;
    }
	else if (MS_XCON_TYPE_TRANSFER_TO_NET == action_list.xcon_type)
	{
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST;
	}
    else if (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == action_list.xcon_type)
    {
        action_list.actions_bit_map =
            (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_PROCESS_HTTP_HEAD_REQUEST;
    }
    else if (MS_XCON_TYPE_PLAYBACK_TO_CD == action_list.xcon_type)
    {
        action_list.actions_bit_map =
            (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_PROCESS_HTTP_HEAD_REQUEST;
    }
    else
    {
		XDEBUG_ERR1_2("xcon type %d (%s) is not supported", action_list.xcon_type, MS_COMMON::XconTypeToString(action_list.xcon_type));
	MS_XERR_AB((action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)||
		   (action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET));
    }
    /* do action */
    p_item->DoActionList(&action_list,
			 p_item_params,
			 HttpRequestCallbackDone);
XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::DoGetRequestTransitionActions( _in_ ITEM*           p_item,
									  _in_ ITEM_PARAMS*    p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO("DoGetRequestTransitionActions");
    ITEM_ACTION_LIST  action_list;
	MS_TRANSCODE_SEEK_NOTIFY_FUNC pfn_seek_nfy;

    /* An Internal SetPosition transition is now required, based on the client's requested position.
       For this purpose we will:
       1. Stop the ongoing streaming, by undoing all the "START" graphs.
       2. Do action list that includes:
       2.1 Setting of the new position and new connection
       2.2 doing all "START" graphs. */

    /* Note: UndoActionList and then DoActionList should be called one after the other sequentially, without waiting for completeness of each other,
		  in order to add these 2 action-lists to item's queue together, and to prevent insertion of other action-list (by external API) between them. Since no async calls
			  are executed here (but only insertion of the lists to queue) - there is no possibilty that other api will be inserted in the middle */

    /* First, update the request's state to PROCESSING, in order to prevent other new GET request to be processed in the middle */
    XDEBUG_TRACE1_0("Updating request's state to PROCESSING, before starting the seek-transition");
    HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_PROCESSING);

	action_list.xcon_type = p_item->GetXconType();

    /* build the action-list based on the xcon-type */
    if (action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
    {
	action_list.actions_bit_map =
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST | /* for stop buffering */
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PERFORM_DRM_SEEK_TRANSITION |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_SOCKET_PARAMS |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY;
    }
    else if (action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
    {
	action_list.actions_bit_map =
	    (uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING | /* for stop buffering */
	    (uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
    }
    else
    {
	XDEBUG_ERR1_2("xcon type %d (%s)is not supported", action_list.xcon_type, MS_COMMON::XconTypeToString(action_list.xcon_type));
	MS_XERR_AB((action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)||
		   (action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET));
    }

	XDEBUG_TRACE1_0("seting the seek state true");
	p_item->SetInSeek(true);

	if (p_item->GetTranscodeSeekNotifyFunc(&pfn_seek_nfy) == MS_STATUS_OK)
	{
		 XDEBUG_TRACE1_0("Seek request: Notify Captrans");
		 pfn_seek_nfy(p_item->GetXconnection());
	}

    XDEBUG_TRACE1_0("Stopping the streaming as part of seek transition");
    p_item->UndoActionList(&action_list, HttpRequestCallbackConnectionStopped);

    XDEBUG_TRACE1_0("Setting new pos and restarting the streaming as part of seek transition");
    p_item->DoActionList(&action_list, p_item_params, HttpRequestCallbackDone);

XDEBUG_EXIT_POINT:
    return;
}
/*---------------------------------------------------------------------------*/
void MS_MOR::HorizontalClientUpdateRequestState(_in_ ITEM  *p_item,
						      _in_ const char* request_type,
						      _in_ NET_REQUEST_STATE request_state)
{
    XDEBUG_DEFINE_FUNC_INFO("HorizontalClientUpdateRequestState");
    MS_STATUS ms_status;
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
	int                   request_index = 0;
	MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY *p_client_entry = NULL;
	XCONNECTION xcon = 0;

	MS_XERR_AB(p_item != NULL);

	xcon = p_item->GetXconnection();

	/* Milindam: If there's a GET request in pending / processing state then don't mark it as stopped.
	   This is to enable sending a default error response to a GET request from
	   CloseItem() when no response has been sent and CORE didn't call
	   API to send error response. This can happen if Run failed and then stop was called. */

	ms_status = p_net_request_mgr->GetRequestByXcon(&p_client_entry, &request_index, xcon);

	if (ms_status == MS_STATUS_OK)
	{
		if (((p_client_entry->get_request.state == E_NET_REQUEST_STATE_PENDING) ||
			 (p_client_entry->get_request.state == E_NET_REQUEST_STATE_PROCESSING)) &&
			(request_state == E_NET_REQUEST_STATE_STOPPED))
		{
			XDEBUG_ERR1_3("Client request for xcon %d is in %s state. "
						  "It will not be updated to %s. "
						  "This is to make sure error response will be sent to pending requests as part of close item",
						  xcon, NET_REQUESTS_MGR::StateToString(p_client_entry->get_request.state), NET_REQUESTS_MGR::StateToString(request_state));
			return;
		}
	}
    /* if a corresponding request exists, update its state */
    XDEBUG_TRACE1_3("Updating %s request-entry for xcon %d to state %s",
					request_type, p_item->GetXconnection(), NET_REQUESTS_MGR::StateToString(request_state));

    ms_status = p_net_request_mgr->UpdateRequestStateByXcon(p_item->GetXconnection(), request_type, request_state);

    if (ms_status != MS_STATUS_OK)
    {
		XDEBUG_ERR1_1("No matching client's request was found for xcon %d. error!", p_item->GetXconnection());
    }
XDEBUG_EXIT_POINT:
	return;
}
/*---------------------------------------------------------------------------*/
void MS_MOR::HorizontalClientHandlePendingGetRequest(_in_ ITEM  *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("HorizontalClientHandlePendingGetRequest");
    NET_REQUESTS_MGR*            p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    bool                         is_pending_exists = false;
    int                          pending_socket_fd;
    HTTPSERVER_API_Connection_t  pending_http_server_conn;

    /* now, check for pending request that was received while processing the previous request */
    is_pending_exists = p_net_request_mgr->PopPendingGetRequestByXcon(p_item->GetXconnection(), &pending_socket_fd, &pending_http_server_conn);
    if (is_pending_exists)
    {
		XDEBUG_TRACE1_0("A pending request was found. starting another transition");
		HandleHorizontalClientHttpRequestCallback(&pending_socket_fd,&pending_http_server_conn);
    }
}
/*---------------------------------------------------------------------------*/
void MS_MOR::HttpRequestCallbackConnectionStopped(_in_ ITEM             *p_item,
												  _in_ ITEM_ACTION_LIST *p_action_list,
												  _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("HttpRequestCallbackConnectionStopped");
	XDEBUG_TRACE1_4("Action-list for stopping (as part of seek transition) was completed. continuing transition. xcon = %d ; xcon_type =%d (%s). result = %s", p_item->GetXconnection(), p_item->GetXconType(), MS_COMMON::XconTypeToString(p_item->GetXconType()), MS_COMMON::StatusToString(result));
}
/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyNetworkListener(HTTPSERVER_API_Connection_t connection, void * cookie)
/*!<
    \Description: Notifies MS client that speed has been set or get
      \Parameters:
	  \- xcon : Xcon associated with the item
	      \- is_set : XTRUE if the speed has been set, XFALSE if got speed
		  \- status : MS_STATUS_OK, MS_STATUS_ERROR
		      \- speed :  The current speed.
			\Returns:
			\*---------------------------------------------------------------------------*/
{
  XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyNetworkListener");
  NFY_MSG   msg;


  msg.tag = E_MS_NFY_NETWORK_CLIENT_LISTENER;
  msg.nfy.nfy_network_client_listener.http_server_connection = connection;
  msg.nfy.nfy_network_client_listener.cookie = cookie;

  FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
  return;
}
/*---------------------------------------------------------------------------*/
void MS_MOR::HandleNetworkClientReqStatus(void *cookie, MS_STATUS ms_status_to_be_sent)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleNetworkClientReqStatus");
    MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_client_entry = (MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY*)cookie;
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    bool  is_match_get_request;
    bool  is_match_head_request;
	MS_STATUS ms_status;

	/* validity check on the status */
	if ((ms_status_to_be_sent <= MS_STATUS_OK) && (ms_status_to_be_sent >= MS_STATUS_LAST))
	{
		XDEBUG_WARN1_2("Got an invalid status on pointer=0x%x, status = %d", p_client_entry, ms_status_to_be_sent);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

    if (ms_status_to_be_sent == MS_STATUS_OK)
    {
		/* should not happen, because CORE should call this function only when the status is not ok */
		MS_ASSERT_ZERO("Got OK status on http-request. Possibly a bug in upper layers."
					   "Sending OK response and removing request from queue!");
	}
	is_match_get_request = (p_client_entry->get_request.state != E_NET_REQUEST_STATE_INVALID);
	is_match_head_request = (p_client_entry->head_request.state != E_NET_REQUEST_STATE_INVALID);

	/* validity check on the request pointer */
	if ((p_client_entry->is_valid == XFALSE) ||
		(is_match_get_request == false && is_match_head_request == false))
	{
		XDEBUG_WARN1_1("Got status on an invalid request! pointer=0x%x", p_client_entry);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* First handle the active requests ("old" request will be handled below): Sending error response to client and closing socket. */
	XDEBUG_WARN1_1("Client's request was rejected by higher level. status=%s. Sending error response to client and closing socket",
				   MS_COMMON::StatusToString(ms_status_to_be_sent));

	ms_status = p_net_request_mgr->RejectAndRemoveClient(p_client_entry, ms_status_to_be_sent);
	MS_ASSERT(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return;
}
/* NOTE about this function: If a HTTP 200 OK response was sent by MS already,
   then only a X-HN chunk header will be sent ONLY if a corresponding MS status is received.

   If a HTTP 200 OK response was not sent, then an error response will be sent
   along with a X-HN header extension where applicable.
*/
/*---------------------------------------------------------------------------*/
void MS_MOR::HandleNetworkClientXconStatus(XCONNECTION xcon, MS_STATUS ms_status_to_be_sent)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleNetworkClientXconStatus");
    MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_client_entry = NULL;
	int request_index;
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    bool  is_match_get_request;
    bool  is_match_head_request;
    ITEM *p_item = NULL;
	MS_STATUS ms_status  = MS_STATUS_ERROR;
	ITEM_PARAMS      item_params;
	ITEM_ACTION_LIST action_list;

	memset(&item_params, 0, sizeof(ITEM_PARAMS));

	XDEBUG_WARN1_2("Xcon = %d rejected by higher level with status=%s.", xcon, MS_COMMON::StatusToString(ms_status_to_be_sent));

	/* validate that a net request exists for this xcon */
	ms_status = p_net_request_mgr->GetRequestByXcon(&p_client_entry, &request_index, xcon);

	if (ms_status != MS_STATUS_OK)
	{
		XDEBUG_WARN1_0("We don't have an associated net request so no response can be sent");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* print the state of the net requests: */
	XDEBUG_TRACE1_3("An associated net request exists at index = %d. "
								"get request state =%s, HEAD request state =%s",
								request_index,
								NET_REQUESTS_MGR::StateToString(p_client_entry->get_request.state),
								NET_REQUESTS_MGR::StateToString(p_client_entry->head_request.state));

	/* validate that an item exists */
	p_item = ITEM_MGR::GetItemByXcon(xcon);
	if (p_item == NULL)
	{
		XDEBUG_WARN1_0("We don't have an item associated with this XCON so no response should be sent");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* validity check on the status */
	if ((ms_status_to_be_sent <= MS_STATUS_OK) && (ms_status_to_be_sent >= MS_STATUS_LAST))
	{
		XDEBUG_WARN1_2("Got an invalid status on pointer=0x%x, status = %d", p_client_entry, ms_status_to_be_sent);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	if (ms_status_to_be_sent == MS_STATUS_OK)
    {
		/* should not happen, because CORE should call this function only when the status is not ok */
		MS_ASSERT_ZERO("Got OK status on http-request. Possibly a bug in upper layers."
					   "Sending OK response and removing request from queue!");
	}

	is_match_get_request = (p_client_entry->get_request.state != E_NET_REQUEST_STATE_INVALID);
	is_match_head_request = (p_client_entry->head_request.state != E_NET_REQUEST_STATE_INVALID);

	/* validity check on the request pointer */
	if ((p_client_entry->is_valid == XFALSE) ||
		(is_match_get_request == false && is_match_head_request == false))
	{
		XDEBUG_WARN1_1("Got status on an invalid request! pointer=0x%x", p_client_entry);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* Check if it's any of the statuses for which a special treatment is needed. */
	if(IsSpecialHNError(ms_status_to_be_sent))
	{
		ms_status = ConvertMSStatusToHNStatus(ms_status_to_be_sent, &item_params.net_descriptors.x_hn_status_to_send);

		MS_XERR_AB(ms_status == MS_STATUS_OK);

		item_params.params_bit_mask |= (uint32_t) E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
		item_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_X_HN_STATUS;
		XDEBUG_WARN1_1("The corresponding X-HN-Status to be sent is = 0x%X",
			   item_params.net_descriptors.x_hn_status_to_send);

		action_list.xcon_type = p_item->GetXconType();

		if(p_item->GetXconType() == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
		{
			action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SEND_X_HN_STATUS;
			p_item->DoActionList(&action_list,&item_params,TranscodingXHNStatusSent);
		}
		else  if(p_item->GetXconType() == MS_XCON_TYPE_TRANSFER_TO_NET)
		{
			action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSFER_TO_NET_ACT_SEND_X_HN_STATUS;
			p_item->DoActionList(&action_list,&item_params,TranscodingXHNStatusSent);
		}
	}
	else
	{
		XDEBUG_WARN1_1("Client's request was rejected by higher level. status=%s. Sending error response to client and closing socket",
					   MS_COMMON::StatusToString(ms_status_to_be_sent));

		/* If this API is called after the MS_PrepareItem is called, then the net request will be in processing state.
		   If this API is called then it means that this connection will not go to run state but it will be closed.
		   So I change the net request state to "pending" from "processing" here so that it will be rejected
		   correctly and a response sent. */
		if (p_client_entry->get_request.state == E_NET_REQUEST_STATE_PROCESSING)
		{
			XDEBUG_WARN1_0("Client's request state is E_NET_REQUEST_STATE_PROCESSING. "
						   "Change it to E_NET_REQUEST_STATE_PENDING so we can reject it and send response!");
			p_client_entry->get_request.state = E_NET_REQUEST_STATE_PENDING;
		}

		/* Don't remove the reqest from the queue, because MS_CloseItem will remove the request based on the x_connection id. */
		ms_status = p_net_request_mgr->RejectAndRemoveClient(p_client_entry, ms_status_to_be_sent, false);
		MS_ASSERT(ms_status == MS_STATUS_OK);
	}
XDEBUG_EXIT_POINT:
    return;
}
/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSendAppInfo(_in_ MS_REQ_SEND_APP_INFO *p_app_info)
	/*!<
	\Description: to send app info to cd in streaming xcon
	\Parameters:
	\- p_app_info: pointer having status/content to be sent to cd
	\Returns:
	\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSendAppInfo");
	MS_STATUS ms_status = MS_STATUS_OK;
	ITEM_ACTION_LIST action_list;
	ITEM_PARAMS params;
	ITEM *p_item = ITEM_MGR::GetItemByXcon(p_app_info->xcon);


	if (p_item != NULL)
	{
		memset(&params,0,sizeof(params));
		if(p_item->GetXconType() == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
		{
			action_list.actions_bit_map = E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_APP_INFO;
			action_list.xcon_type = p_item->GetXconType();
			params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
			params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_NET_APP_INFO;
			params.net_descriptors.net_app_info = p_app_info->request_string;
			params.net_descriptors.is_update_app_info = p_app_info->is_update;
			p_item->DoActionList(&action_list, &params, SendAppInfoCallback);
		}
		else
		{
			MS_PORT_ReleaseSemaphore(AppInfoSem);
			MS_ASSERT_ZERO("SendAppInfo is not implemented for this xcon!");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		}
	}
	else
	{
		MS_PORT_ReleaseSemaphore(AppInfoSem);
		MS_ASSERT_ZERO("can't find item with that xcon");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	}
XDEBUG_EXIT_POINT:
	if (ms_status != MS_STATUS_OK)
	{
		MS_ASSERT_ZERO("Sending App info failed");
	}
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendAppInfoCallback(
	_in_ ITEM             *p_item,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ ITEM_PARAMS      *p_out_params,
	_in_ MS_STATUS         result)
	/*!<
	\Description:
	\Parameters:
	\- p_item_config_component: pointer to item config component request
	\Returns:
	\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("SendAppInfoCallback");

    MSAppInfoStat = result;
	/*Do Nothing, only print a debug*/
	XDEBUG_TRACE1_2("-MS_API- MS_SendAppInfo for xcon = %u, status = %s", p_item->GetXconnection(),
		MS_COMMON::StatusToString(result));
    XDEBUG_TRACE3_0("un-blocking user from semaphore");
	/* release the semaphore, to unblock the user saving AppInfo */
	MS_PORT_ReleaseSemaphore(AppInfoSem);
	return;
}

void MS_MOR::HandleSetGrowingStatus(_in_ MS_REQ_SET_GROWING_STATUS *p_growing_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetGrowingStatus");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_PARAMS item_params;
    ITEM_ACTION_LIST action_list;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_growing_status->xcon);
    if (p_item != NULL)
    {
        memset(&item_params,0,sizeof(item_params));
        if(p_item->GetXconType() == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
        {
            action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
            action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_GROWING_STATUS;
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
            item_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_TRANSCODE_GROWING_STATUS;
            item_params.net_descriptors.net_growing_status = p_growing_status->growing_status;
            p_item->DoActionList(&action_list, &item_params, SetGrowingStatusCallback);
        }
        else
        {
            XDEBUG_TRACE3_0("SetGrowingStatus is not implemented for this xcon!");
            XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
        }
    }
    else
    {
        XDEBUG_TRACE3_0("can't find item with that xcon");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("Setting X-HN Growing status failed");
    }
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::SetGrowingStatusCallback(
                    _in_ ITEM             *p_item,
                    _in_ ITEM_ACTION_LIST *p_action_list,
                    _in_ ITEM_PARAMS      *p_out_params,
                    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetGrowingStatusCallback");

    MS_ASSERT(result == MS_STATUS_OK);

    /*Do Nothing, only print a debug*/
    XDEBUG_TRACE1_2("-MS_API- St growing status for xcon = %u, status = %s", p_item->GetXconnection(),
          MS_COMMON::StatusToString(result));
    return;
}

#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_TRANSCODING
void MS_MOR::HandleRegisterTranscoderOutputTimingHandler(XCONNECTION xconn,MS_TIMING_NOTIFY_FUNC listener_func)
/*!<
\Description: Registering the Transcode timing handler based on xconnection
\Parameters:
\- xconn: xconnection
\- listener_func: handler function to be registered
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterTranscoderOutputTimingHandler");
    int i = 0 ;

    for (; i<MS_MAX_TRANSCODE_LISTENER ; i++)
    {
        if (transcode_output_timing_info[i].is_valid == XFALSE)
        {
            transcode_output_timing_info[i].is_valid = XTRUE;
            transcode_output_timing_info[i].xconn = xconn;
            transcode_output_timing_info[i].listener_func = listener_func;
            break;
        }
    }
}

void MS_MOR::HandleUnregisterTranscoderOutputTimingHandler(XCONNECTION xconn)
/*!<
\Description: UnRegistering the Transcode timing handler based on xconnection
\Parameters:
\- xconn: xconnection
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUnregisterTranscoderOutputTimingHandler");
    int i = 0 ;

    while ( (i < MS_MAX_TRANSCODE_LISTENER)
        && (transcode_output_timing_info[i].xconn != xconn) )
    {
        ++i;
    }

    if(i < MS_MAX_TRANSCODE_LISTENER)
    {
        transcode_output_timing_info[i].is_valid = XFALSE;
        transcode_output_timing_info[i].xconn = XCONNECTION_INVALID;
        transcode_output_timing_info[i].listener_func = NULL;
    }

    return;
}

void MS_MOR::RetrieveTranscodeOutputTimingHandler(XCONNECTION xconn, MS_TIMING_NOTIFY_FUNC *listener_func)
/*!<
\Description: Retrieving the registered listener based on xconnection
\Parameters:
\- xconn: xconnection
\Returns: listener_func
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RetrieveTranscodeOutputTimingHandler");

    int i = 0 ;
    while ( (i < MS_MAX_TRANSCODE_LISTENER)
        && (transcode_output_timing_info[i].xconn != xconn) )
    {
        ++i;
    }

    if(i < MS_MAX_TRANSCODE_LISTENER)
    {
        *listener_func = transcode_output_timing_info[i].listener_func;
    }
}
#endif

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::NotifyNetworkClientRequestStatus(void * cookie, MS_STATUS status)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_NotifyNetworkClientRequestStatus");
	MS_MIL_DBG_2("MS_API- in cookie = %#x status = %s", cookie, MS_COMMON::StatusToString(status));

#ifdef ENABLE_STREAM_TO_NETWORK
	MS_REQUEST         req;
	memset((void*)&req, 0, sizeof(req));
	req.tag = E_MS_REQ_NOTIFY_CLIENT_REQ_STATUS;
	req.params.client_req_status.cookie = cookie;
	req.params.client_req_status.status = status;
	EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));
	return MS_STATUS_OK;
#else
    XDEBUG_WARN1_0("This API is not implemented in this build...! ");
	return MS_STATUS_NOT_ALLOWED;
#endif
}
/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::NotifyNetworkClientConnectionStatus(XCONNECTION xcon, MS_STATUS  status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR::NotifyNetworkClientConnectionStatus");
	MS_MIL_DBG_2("MS_API- in xcon = %d status = %s", xcon, MS_COMMON::StatusToString(status));

#ifdef ENABLE_STREAM_TO_NETWORK
	MS_REQUEST         req;
	memset((void*)&req, 0, sizeof(req));
	req.tag = E_MS_REQ_NOTIFY_CLIENT_XCON_STATUS ;
	req.params.client_xcon_status.xcon = xcon;
	req.params.client_xcon_status.status = status;
	EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));
	return MS_STATUS_OK;
#else
    XDEBUG_WARN1_0("This API is not implemented in this build...! ");
	return MS_STATUS_NOT_ALLOWED;
#endif
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::RegisterGetPatPmtCb(MSCB_GetPatPmt func)
{
  XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_MOR_RegisterGetPatPmtCb");
  MS_STATUS status = MS_STATUS_ERROR;

  XDEBUG_TRACE1_1("-MS_API- func = %p", func);

#ifdef ENABLE_STREAM_TO_NETWORK
  /* if there already is a listener then return an error without registering the new listener */
  XERR_GO(g_ms_mor_transcoded_pat_pmt_callback == (MSCB_GetPatPmt)XNULL);
  g_ms_mor_transcoded_pat_pmt_callback = func;
  status = MS_STATUS_OK;
#else
  XDEBUG_ERR1_0("Registering GetPatPmtCb is not supported in this build-profile");
  XERR_RAISE(status, MS_STATUS_NOT_ALLOWED);
#endif

XDEBUG_EXIT_POINT:
  return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::SetPatAndPmtHandle(XCONNECTION xcon)
{
  XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SetPatAndPmtHandle");
  MS_STATUS ms_status = MS_STATUS_OK;

  XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);

#ifdef ENABLE_STREAM_TO_NETWORK
  MS_REQUEST         req;
  memset((void*)&req, 0, sizeof(req));
  req.tag = E_MS_REQ_SET_PAT_PMT ;
  req.params.transcoding_pat_pmt.xconnection = xcon;
  EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));
#else
  XDEBUG_ERR1_0("PAT PMT transfer to client is not supported in this build-profile");
  ms_status = MS_STATUS_NOT_ALLOWED;
#endif

  return ms_status;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSetContentPATandPMT(XCONNECTION xcon)
{
  MS_STATUS ms_status = MS_STATUS_OK;
  ITEM_ACTION_LIST action_list;
  ITEM *p_item = ITEM_MGR::GetItemByXcon(xcon);
  ITEM_PARAMS                  params;
  XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetContentPATandPMT");

  if (p_item != NULL)
    {

      memset(&params, 0, sizeof(params));
      action_list.actions_bit_map = 0;

      /* prepare the item params here and the callbacks  */
      /* extract PAT and PMT sections will be done by item via the callback function */
      params.net_descriptors.pat_pmt_obj.handle = (int) xcon;
      params.net_descriptors.pat_pmt_obj.extract_data_cb = ExtractPatPmtFromHandleCallbackforMOR;
      params.net_descriptors.pat_pmt_obj.delete_handle_cb = DeletePatPmtHandleCallbackforMOR;
      params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
      params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_PAT_PMT_OBJ;

      action_list.xcon_type = p_item->GetXconType();
	  if(action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
	  {
      action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_PAT_PMT;
	  }
	  else if(action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_TO_DISK)
	  {
	      action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_TO_DISK_ACT_UPDATE_PAT_PMT;
	  }
	  else if(action_list.xcon_type == MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT)
	  {
		action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_HORIZONTAL_ACT_UPDATE_PAT_PMT;
	  }
      else if(action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_TO_CD)/* check for item action */
      {
        action_list.actions_bit_map = (uint32_t)E_ITEM_PLAYBACK_TO_CD_ACT_UPDATE_PAT_PMT;
      }
	  else
	  {
	      MS_ASSERT_ZERO("HandleSetContentPATandPMT may be used only for transcode play to net OR transcode to disk");
		  XERR_RAISE(ms_status, MS_STATUS_ERROR);
	  }
      p_item->DoActionList(&action_list, &params, TranscodedContentPatPmtSet);
    }
  else
    {
      MS_ASSERT_ZERO("can't find item with that xcon");
      XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

  /* No notification to client required. This function can fail only if called for an invalid ITEM ;
     so we can't store the error in item also. And we don't notify MW as well.  */
 XDEBUG_EXIT_POINT:
  if (ms_status != MS_STATUS_OK)
    {
      MS_ASSERT_ZERO("Setting transcoded content PAT PMT failed ");
    }
  return;
}
/* --------------------------------------------------------------------------- */
/* Notes about this function: */
/*
1. handle is the xconnection number */
/* 2. It is called from the evt manager thread and there's no ctx switch because the callback to get PAT PMT from MW will only do a memcpy. */
/* 3. consider adding the watchdog for this operation */
MS_STATUS MS_MOR::ExtractPatPmtFromHandleCallbackforMOR(
							_in_ int            handle,
							_out_ char* pat_data,
							_in_out_ XULONG* pat_section_size,
							_out_ char* pmt_data,
							_in_out_ XULONG* pmt_section_size)
{
  XDEBUG_DEFINE_FUNC_INFO_STATIC("ExtractPatPmtFromHandleCallbackforMOR");
  MS_STATUS ms_status = MS_STATUS_ERROR;

#ifdef ENABLE_STREAM_TO_NETWORK
  MS_PAT_AND_PMT transcoded_content_pat_pmt;

  if (g_ms_mor_transcoded_pat_pmt_callback == NULL)
    {
      MS_ASSERT_ZERO("callback function for getting PAT/PMT of transcoded content was not registered.");
      XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

  memset(&transcoded_content_pat_pmt, 0, sizeof(transcoded_content_pat_pmt));
  XDEBUG_TRACE1_1("About to execute callback for xconnection = %d", handle);

  g_ms_mor_transcoded_pat_pmt_callback((XCONNECTION)handle, &transcoded_content_pat_pmt);

  XDEBUG_TRACE1_4("Params from CORE: pat data = %#x pmt data = %#x pat_section_size=%d pmt_section_size=%d\n\r", transcoded_content_pat_pmt.pat, transcoded_content_pat_pmt.pmt, transcoded_content_pat_pmt.pat_size, transcoded_content_pat_pmt.pmt_size);

  /* Validate the params we got  - lengths can't be more than the buffers allocated by item */
  if((*pat_section_size < transcoded_content_pat_pmt.pat_size) ||
     (*pmt_section_size < transcoded_content_pat_pmt.pmt_size) ||
     (NULL == transcoded_content_pat_pmt.pat) ||
     (NULL == transcoded_content_pat_pmt.pmt) )
    {
      MS_ASSERT_ZERO("Incorrect params received from CORE for PAT / PMT");
      XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

  MSUTILS::PrintPacket("PAT payload from CORE\0", transcoded_content_pat_pmt.pat, transcoded_content_pat_pmt.pat_size);
  MSUTILS::PrintPacket("PMT payload from CORE\0", transcoded_content_pat_pmt.pmt, transcoded_content_pat_pmt.pmt_size);

  *pat_section_size = transcoded_content_pat_pmt.pat_size;
  *pmt_section_size = transcoded_content_pat_pmt.pmt_size;

  memcpy(pat_data, transcoded_content_pat_pmt.pat, *pat_section_size);
  memcpy(pmt_data, transcoded_content_pat_pmt.pmt, *pmt_section_size);


  ms_status = MS_STATUS_OK;

#else
  MS_ASSERT_ZERO("Getting PAT PMT is not supported in this build-profile");
  XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif

 XDEBUG_EXIT_POINT:
  return ms_status;
}

void MS_MOR::TriggerRefreshStream(XCONNECTION xcon, MS_COMPONENT_TYPE comp_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TriggerRefreshStream");
    MS_REQUEST  req;

    MS_MIL_DBG_2("-MS_API- xcon = %d, comp_type = %d",xcon,comp_type);

    req.tag = E_MS_REQ_TRIGGER_REFRESH_STREAM;
    req.params.refresh_stream_params.xcon = xcon;
    req.params.refresh_stream_params.comp_type = comp_type;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::DeletePatPmtHandleCallbackforMOR(
					      _in_ int            handle)
{
  XDEBUG_DEFINE_FUNC_INFO_STATIC("DeletePatPmtHandleCallbackforMOR");
  XDEBUG_TRACE1_1("called for xcon = %d. No deletion required.", handle);
  return;
}
/* this function is only compiled in debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char* MS_MOR::ItemStateToString(_in_ MS_ITEM_STATE state)
/*!<
  \Description: Returns a string representing the given even type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given even type
  \*---------------------------------------------------------------------------*/
{
    switch (state)
    {
	case MS_ITEM_STATE_INVALID:
	    return "MS_ITEM_STATE_INVALID";
	case MS_ITEM_OPENED:
	    return "MS_ITEM_OPENED";
	case MS_ITEM_PREPARED:
	    return "MS_ITEM_PREPARED";
	case MS_ITEM_PREPARED_LEVEL_2:
	    return "MS_ITEM_PREPARED_LEVEL_2";
	case MS_ITEM_PREPARED_LEVEL_3:
		return "MS_ITEM_PREPARED_LEVEL_3";
	case MS_ITEM_RUNNING:
	    return "MS_ITEM_RUNNING";
	case MS_ITEM_STOPPED:
	    return "MS_ITEM_STOPPED";
	case MS_ITEM_CLOSED:
	    return "MS_ITEM_CLOSED";
	case MS_ITEM_FREED:
	    return "MS_ITEM_FREED";
	case MS_ITEM_ERROR:
	    return "MS_ITEM_ERROR";
	case MS_ITEM_UNSOLICITED_ERROR:
	    return "MS_ITEM_UNSOLICITED_ERROR";
	case MS_ITEM_STATE_LAST:
	    return "MS_ITEM_STATE_LAST";
    }
    return "UNKNOWN ITEM STATE";
}

/*---------------------------------------------------------------------------*/
const char* MS_MOR::FileTransferInfoRequestTypeToString(
    _in_ MS_FILE_TRANSFER_INFO_TYPE ft_info_type)
/*!<
  \Description: Returns a string representing the given type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given even type
  \*---------------------------------------------------------------------------*/
{
    switch (ft_info_type)
    {
	case MS_FILE_TRANSFER_INFO_TYPE_INVALID:
	    return "MS_FILE_TRANSFER_INFO_TYPE_INVALID";
	case MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL:
	    return "MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL";
	case MS_FILE_TRANSFER_INFO_TYPE_LAST:
	    return "MS_FILE_TRANSFER_INFO_TYPE_LAST";
    }
    return "UNKNOWN FILE TRANSFER INFO TYPE";
}

/**
 * @brief check if a given monitor request parameters are valid
 * @pre
 *
 * @param pMonitorRequest the pointer to monitor request params
 *
 * @return   XTRUE - valid params
 *           XFALSE - wrong params
 * @temporal synchronous, immediate
 * @sa
 */
XBOOL MS_MOR::IsMonitorRequestValid(_in_ MS_MONITOR_REQUEST   *pMonitorRequest)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsMonitorRequestValid");
    XBOOL is_valid = XTRUE;

    /* validate that: */

    /*   the request is not null */
    if (pMonitorRequest == NULL)
    {
	is_valid = XFALSE;
    }

    /* the notification according to progress is not 0 bytes */
    if ((is_valid) && (pMonitorRequest->data.notify_bytes_progressed == 0))
    {
	is_valid = XFALSE;
    }

    /* if maxt time defined:
       max_time_between_notifications is not too short (otherwise we'll load the system with too many notifications)
       max_time is not too long (to verify that it is not garbage, timer.c will if timer is too long) */
    if ((is_valid) &&
	pMonitorRequest->is_max_time_defined == XTRUE &&
	(pMonitorRequest->max_time_between_notifications < (MILLISECS_PER_SEC / MAX_NOTIFICATIONS_IN_SECOND) ||
	 (pMonitorRequest->max_time_between_notifications > MS_MAX_NOTIFICATION_TIME_MILLI)))
    {
	is_valid = XFALSE;
    }

    /* if min and max defined, max cannot be shorter than min */
    if ((is_valid) &&
	pMonitorRequest->is_max_time_defined == XTRUE &&
	pMonitorRequest->is_min_time_defined == XTRUE &&
	pMonitorRequest->is_max_time_defined < pMonitorRequest->is_min_time_defined)
    {
	is_valid = XFALSE;
    }

    return (is_valid);
}
/*---------------------------------------------------------------------------*/
const char* MS_MOR::ItemEventTypeToString(_in_ MS_ITEM_EVENT_TYPE evt_type)
/*!<
  \Description: Returns a string representing the given event type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given event type
  \*---------------------------------------------------------------------------*/
{
    switch(evt_type)
    {
    case MS_ITEM_EVENT_TYPE_INVALID:
        return "MS_ITEM_EVENT_TYPE_INVALID";

    case MS_ITEM_EVENT_NET_SRC_RUNNING:
        return "MS_ITEM_EVENT_NET_SRC_RUNNING";

    case MS_ITEM_EVENT_NET_SRC_TIMED_OUT:
        return "MS_ITEM_EVENT_NET_SRC_TIMED_OUT";

    case MS_ITEM_EVENT_POSITION_PROGRESS:
        return "MS_ITEM_EVENT_POSITION_PROGRESS";

    case MS_ITEM_EVENT_BYTES_PROGRESS:
        return "MS_ITEM_EVENT_BYTES_PROGRESS";

    case MS_ITEM_EVENT_PTS_TO_NPT:
        return "MS_ITEM_EVENT_PTS_TO_NPT";

    case MS_ITEM_EVENT_MONITOR_STOPPED:
        return "MS_ITEM_EVENT_MONITOR_STOPPED";

    case MS_ITEM_EVENT_UNDERFLOW:
        return "MS_ITEM_EVENT_UNDERFLOW";

    case MS_ITEM_EVENT_UNDERFLOW_RECOVERED:
        return "MS_ITEM_EVENT_UNDERFLOW_RECOVERED";

    case MS_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE:
        return "MS_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE";

    case MS_ITEM_EVENT_INJECTION_COMPLETED:
        return "MS_ITEM_EVENT_INJECTION_COMPLETED";

    case MS_ITEM_EVENT_SIGNAL_LOCKED:
        return "MS_ITEM_EVENT_SIGNAL_LOCKED";

    case  MS_ITEM_EVENT_SIGNAL_UNLOCKED:
        return " MS_ITEM_EVENT_SIGNAL_UNLOCKED";

    case MS_ITEM_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE:
        return "MS_ITEM_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE";

    case MS_ITEM_EVENT_ABR_POSITION_EXPIRED:
        return "MS_ITEM_EVENT_ABR_POSITION_EXPIRED";

    case MS_ITEM_EVENT_ABR_DIAGNOSTIC:
        return "MS_ITEM_EVENT_ABR_DIAGNOSTIC";

    case MS_ITEM_EVENT_ABR_ASSET_INFO:
        return "MS_ITEM_EVENT_ABR_ASSET_INFO";

    case MS_ITEM_EVENT_IP_STREAMING_SERVICE_FAILURE:
        return "MS_ITEM_EVENT_IP_STREAMING_SERVICE_FAILURE";

    case MS_ITEM_EVENT_ABR_META_DATA_IS_NOT_AVAILABLE:
        return "MS_ITEM_EVENT_ABR_META_DATA_IS_NOT_AVAILABLE";

    case MS_ITEM_EVENT_ABR_PMT_IS_NOT_AVAILABLE:
        return "MS_ITEM_EVENT_ABR_PMT_IS_NOT_AVAILABLE";

    case MS_ITEM_EVENT_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
        return "MS_ITEM_EVENT_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED";

    case MS_ITEM_EVENT_DECODER_STARVATION:
        return "MS_ITEM_EVENT_DECODER_STARVATION";

    case MS_ITEM_EVENT_TRANSCODED_TIME_NFY:
        return "MS_ITEM_EVENT_TRANSCODED_TIME_NFY";

    case MS_ITEM_EVENT_FRAME_PRESENTED:
        return "MS_ITEM_EVENT_FRAME_PRESENTED";

    case MS_ITEM_EVENT_ABR_NETWORK_ERROR:
        return "MS_ITEM_EVENT_ABR_NETWORK_ERROR";

    case MS_ITEM_EVENT_ABR_DISK_ERROR:
        return "MS_ITEM_EVENT_ABR_DISK_ERROR";

    case MS_ITEM_EVENT_TYPE_VIDEO_PROFILE_CHANGED:
        return "MS_ITEM_EVENT_TYPE_VIDEO_PROFILE_CHANGED";

    case MS_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR:
        return "MS_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR";

    case MS_ITEM_EVENT_TYPE_LAST :
        return "MS_ITEM_EVENT_TYPE_LAST ";
    }
    return "Unknown item evt type";
}
/*---------------------------------------------------------------------------*/
const char* MS_MOR::ClientNfyTypeToString(_in_ MS_NOTIFY_TAG nfy_type)
/*!<
  \Description: Returns a string representing the given even type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given even type
  \*---------------------------------------------------------------------------*/
{
    switch(nfy_type)
    {
	case E_MS_NFY_TAG_INVALID:
	    return "E_MS_NFY_TAG_INVALID";
	case E_MS_NFY_STATE:
	    return "E_MS_NFY_STATE";
	case E_MS_NFY_CONFIG_COMPONENT:
	    return "E_MS_NFY_CONFIG_COMPONENT";
	case E_MS_NFY_CONTROL_COMPONENT:
	    return "E_MS_NFY_CONTROL_COMPONENT";
	case E_MS_NFY_SPEED:
	    return "E_MS_NFY_SPEED";
	case E_MS_NFY_POS:
	    return "E_MS_NFY_POS";
	case E_MS_NFY_SIGNED_POS:
	    return "E_MS_NFY_SIGNED_POS";
	case E_MS_NFY_DUR:
	    return "E_MS_NFY_DUR";
	case E_MS_NFY_BITRATE:
	    return "E_MS_NFY_BITRATE";
	case E_MS_NFY_FRAMES_ADVANCED:
	    return "E_MS_NFY_FRAMES_ADVANCED";
	case E_MS_NFY_INFO:
	    return "E_MS_NFY_INFO";
	case E_MS_NFY_PMT:
	    return "E_MS_NFY_PMT";
	case E_MS_NFY_ECM:
	    return "E_MS_NFY_ECM";
	case E_MS_NFY_EOF:
	    return "E_MS_NFY_EOF";
	case E_MS_NFY_ITEM_EVENT:
	    return "E_MS_NFY_ITEM_EVENT";
	case E_MS_NFY_ITEM_MONITOR:
	    return "E_MS_NFY_ITEM_MONITOR";
	case E_MS_NFY_FILE_TRANSFER_INFO:
	    return "E_MS_NFY_FILE_TRANSFER_INFO";
	case E_MS_NFY_PMT_PROCESSING:
	    return "E_MS_NFY_PMT_PROCESSING";
	case E_MS_NFY_UC_COMPONENTS:
	    return "E_MS_NFY_UC_COMPONENTS";
	case E_MS_NFY_SWITCH_POINT_DEF:
	    return "E_MS_NFY_SWITCH_POINT_DEF";
	case E_MS_NFY_MULTICAST_UPDATED:
	    return "E_MS_NFY_MULTICAST_UPDATED";
	case E_MS_NFY_RECORDING_PMT_BLOB_READY:
	    return "E_MS_NFY_RECORDING_PMT_BLOB_READY";
	case E_MS_NFY_NETWORK_CLIENT_LISTENER:
	    return "E_MS_NFY_NETWORK_CLIENT_LISTENER";
    case E_MS_NFY_REFRESH_STREAM:
        return "E_MS_NFY_REFRESH_STREAM";
    case E_MS_NFY_DASH_SEG_TIMELINE:
        return "E_MS_NFY_DASH_SEG_TIMELINE";
    case E_MS_NFY_UC_NEW_STREAM_COMPONENTS:
        return "E_MS_NFY_UC_NEW_STREAM_COMPONENTS";
    case E_MS_NFY_MS_DIAG_INFO:
        return "E_MS_NFY_MS_DIAG_INFO";
	case E_MS_NFY_TAG_LAST:
	    return "E_MS_NFY_TAG_LAST";
    }
    return "Unknown nfy type";
}

#ifdef ENABLE_DYNAMIC
const char* MS_MOR::SplicerEventTypeToString(MS_SPLICING_EVENT splicer_event)
{
    switch (splicer_event)
    {
        case MS_SPLICING_EVENT_START_DISPLAYING_ASSET:
            return "MS_SPLICING_EVENT_START_DISPLAYING_ASSET";
        case MS_SPLICING_EVENT_STOP_DISPLAYING_ASSET:
            return "MS_SPLICING_EVENT_STOP_DISPLAYING_ASSET";
        case MS_SPLICING_EVENT_SET_POSITION:
            return "MS_SPLICING_EVENT_SET_POSITION";
        case MS_SPLICING_EVENT_SPLICE:
            return "MS_SPLICING_EVENT_SPLICE";
        case MS_SPLICING_EVENT_SPEED_CHANGE:
            return "MS_SPLICING_EVENT_SPEED_CHANGE";
        case MS_SPLICING_EVENT_MISSED:
            return "MS_SPLICING_EVENT_MISSED";
        case MS_SPLICING_EVENT_TOO_LATE:
            return "MS_SPLICING_EVENT_TOO_LATE";
        case MS_SPLICING_EVENT_TOO_CLOSE_TO_LIVE:
            return "MS_SPLICING_EVENT_TOO_CLOSE_TO_LIVE";
        case MS_SPLICING_EVENT_SUBSTITUTION_RESET_COMPLETE:
            return "MS_SPLICING_EVENT_SUBSTITUTION_RESET_COMPLETE";
    }

    return "UNKNOWN SPLICER EVENT TYPE";
}
#endif
#endif  /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#ifdef HIJACK_CONNECTION_FOR_TESTING
void MS_MOR::HijackConnectionIfNeeded(MS_XCON_TYPE *p_xcon_type,
				      char **p_extra_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HijackConnectionIfNeeded");

    static char overriden_extra_params[MAX_EXTENDED_INFO_LENGTH];
    static char address[1024];
    static char port[1024];
    int val_len = 0;

    XDEBUG_TRACE1_0("IN");

    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_HIJACK_PLAYBACK_CONNECTION,
			       &ms_test_should_hijack_playback);

    if (ms_test_should_hijack_playback)
    {
	if (*p_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
	{
	    XDEBUG_TRACE1_0("Hijacking PB");
	    char *p_url;

	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_XCON_TYPE_TO_HIJACK,
				       &ms_test_con_type_to_hijack);

	    if ((ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT) ||
		(ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_TO_DEMUX))
	    {
		*p_xcon_type = (MS_XCON_TYPE)ms_test_con_type_to_hijack;

		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_URL,
					   (int*)&p_url);
		/* "udp://233.10.47.11:8090"; "http://10.45.5.161:80/msl-server"; */

		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV,
					   &ms_test_enable_av);
		MS_COMMON::ParseUDPAddressAndPort(p_url, address, port,strlen(p_url));

		val_len = strlen(address);

		if ((val_len < IP4_ADDR_LEN) && (val_len > 0))
		{
		sprintf(overriden_extra_params,
			"udp_bind_address=\"%s\" udp_bind_port=\"%s\" average_bitrate_in_bps=\"%d\"",
			address,
			port,
			1024*1024);
	    }
		else
		{
			sprintf(overriden_extra_params,
			"udp_bind_port=\"%s\" average_bitrate_in_bps=\"%d\"",
			port,
			1024*1024);
		}

	    }
	    else if (ms_test_con_type_to_hijack == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
	    {
		XDEBUG_TRACE1_0("Hijacking PB to mediashare");
		*p_xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;

		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_URL,
					   (int*)&p_url);

		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV,
					   &ms_test_enable_av);

		sprintf(overriden_extra_params,
			"src_url=\"%s\"  last_viewed_time_position=\"0\" server_timeout=\"500\"",
			p_url);

	    }
	    else if(ms_test_con_type_to_hijack == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX)
	    {
		XDEBUG_TRACE1_0("Hijacking PB to DTT");
		*p_xcon_type = MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX;
		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV,
					   &ms_test_enable_av);
	    }

	    *p_extra_params=overriden_extra_params;
	}
    }
}

 XBOOL MS_MOR::HijackSetSpeedIfNeeded(_in_ XCONNECTION     xcon,
				     _in_ XLONG          speed)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HijackSetSpeedIfNeeded");

    MS_MULTICAST_ACTION   multicast_action = MS_MULTICAST_ACTION_INVALID;
    MS_MULTICAST_ADDR     multicast_addr_array;
    unsigned int          multicast_addr_array_size = 0;
    unsigned short        multicast_port = 0;
    XBOOL                 did_hijack = XFALSE;
    int                   speed_to_hijack = 0;


    /* get the flag value from MS_TEST - detarmine if we need to chack for setSpeed hijack */
    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_HIJACK_SET_SPEED,
			       &ms_test_should_hijack_this_set_speed);


    if (ms_test_should_hijack_this_set_speed)
    {
	MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK,
				   &speed_to_hijack);

	if(speed_to_hijack == speed)
	{

	    did_hijack = XTRUE;

	    /* get value from MS_TEST*/
	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ACTION,
				       (int*)&multicast_action);

	    memset(multicast_addr_array.ip_address,0,IP4_ADDR_LEN+1);
	    /* get value from MS_TEST*/
	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY,
				       (int*)(multicast_addr_array.ip_address));

	    /* get value from MS_TEST*/
	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY_SIZE,
				       (int*)&multicast_addr_array_size);

	    /* get value from MS_TEST*/
	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_PORT,
				       (int*)&multicast_port);

	    /* ADD Multicast Address 1 */
	    MS_UpdateMulticastAddresses (xcon,
					 multicast_action,
					 &multicast_addr_array,
					 multicast_addr_array_size,
					 multicast_port);
	}
    }

    return did_hijack;
}

#endif

