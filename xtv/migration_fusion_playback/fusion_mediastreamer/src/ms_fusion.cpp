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

/* ms_fusion.c
 * Author: Gal Moshitch
 * Date :  18-June-2006
 *
 * This source file implements the methods outlined in ms_deviceman.h and
 * in ms_sp.h
 *
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/


#include <string.h> /* memset, memcpy, strlen */
#include <stdlib.h>       /* for atoi */
#include <ctype.h>

#include "item.hpp"
#ifdef MS_ENABLE_DRM_WITH_GPDMA
#include "drm_gpdma_client.hpp"
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
#if defined(MS_ENABLE_DRM) || defined(DRM_MS_PLAYREADY)
#include "cmd_manager.hpp"
#endif
#ifdef ENABLE_DYNAMIC
#include "splicer_mgr.hpp"
#include "splicer.hpp"
#include "net_layer.hpp" /*for network headers*/
#endif /*ENABLE_DYNAMIC*/
#include "event_mgr.hpp"
#include "item_mgr.hpp"
#include "ms_common.hpp"
#include "ms_fusion.hpp"
#include "session_mgr.hpp"
#include "session.hpp"
#include "ms_fusion_live_to_net.hpp"
#include <unistd.h>
#include "memory_mgr.hpp"


extern "C"
{
#include "xi64_conversion.h"
#include "ms_deviceman.h"
#include "ms_sp.h"
#include "ms_types.h"
#include "ms_system_defs.h"
#include "ms_export_internal.h"

#if defined (MS_STREAM_EXPORT_FUSION) || defined (MS_STREAM_IMPORT_FUSION)
#include "net_manager.hpp"
#ifdef MS_STREAM_EXPORT_SIM
#include "sp_srv_sim.h"
#endif
#endif /* MS_STREAM_EXPORT_FUSION || MS_STREAM_IMPORT_FUSION*/
#include "ms_error.h"
#include "ms_xdebug.h"
#include "config_mgr.h"
#include "watchdog.hpp"
#include "frontend_server.h"
#include "device_resolver.h"
#include "systemobject.h"
#ifdef ENABLE_ABR
#include "systemobject_msri.h" /* object for raising exception */
#include "systemobject_eabr.h"
#include "systemobject_capi.h"
#endif
#include "system_exception.h"  /* playback/record exceptions  */
#include "systemobject_mssi.h" /* object for raising exception */
#include "systemobject_spi.h" /* speed position information object */
#include "systemobject_eoci.h" /* end of content information */
#include "systemobject_nsi.h" /* network status information */
#include "systemobject_esi.h" /* elementary stream information */
#include "systemobject_scsi.h"
#include "systemobject_msci.h"
#include "systemobject_drmsi.h"
#include "systemobject_dti.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemlang.h"
#include "ms_vgc.hpp"
#include "fusion_connection_parameters.h"
#include "mcm_common.h"
#include "system_stream_types.h"
#include "systemobject_msti.h"
#include "systemobject_pcmi.h"
#include "systemutil_json.h"

#include "net_layer.hpp" /*for network headers*/
#ifdef ENABLE_STREAM_TO_NETWORK
#include <stdlib.h>
#include "http_net_layer.hpp" /*for sending immediate http error response */
#include "net_requests_mgr.hpp" /* for caching horizontal http requests before a media-connection is created for them */
#include "systemconfig.h"   /* Fusion system config file. */
#include "msm_network.h" /* Note: ms_export_imp implements the API defined in msm_network.h when MS_STREAM_EXPORT_FUSION is defined.
			    Otherwise - ms_fusion implements this API for the sake of horizontal clients (transcoding / pure-DLNA / etc.) */
#ifdef ENABLE_TRANSCODING
#include "msm_transcoding.h"
#endif /*ENABLE_TRANSCODING*/
#ifndef ENABLE_HTTP_SERVER_SIMULATOR
#ifdef MS_TEST_HOOKS_ENABLED
#include "scm_streaming.h"
#endif
#include "httpserver_api.h"
#endif /* ENABLE_HTTP_SERVER_SIMULATOR */
#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_DYNAMIC
#include "ms_splicer.h"
#endif

#ifdef ENABLE_IPTV_LIVE
#include "ms_mdm_registration.hpp"
#endif /* ENABLE_IPTV_LIVE */

#ifdef ENABLE_IPTV_VQE
#include "vqe.h"
#endif /* ENABLE_IPTV_VQE */


#ifdef MS_TEST_HOOKS_ENABLED
#define HIJACK_CONNECTION_FOR_TESTING
#endif

#ifdef HIJACK_CONNECTION_FOR_TESTING
#include "systemobject_sci.h"
#include "meta_mst.h"
#include "meta_prp.h"
#include "meta_rpl.h"
#include "meta_mst.h"
#endif /* HIJACK_CONNECTION_FOR_TESTING */
#include "real_systemlocator.h"


}
/* #define HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK */
/* #define HIJACK_CONNECTION_FOR_TESTING_TO_SP_FROM_NETWORK */


#if defined HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK || defined HIJACK_CONNECTION_FOR_TESTING_TO_SP_FROM_NETWORK
/* we are taking the current xconn and using it in the sp_srv_sim.c file */
extern MCM_MEDIACONN_HANDLE sp_server_current_xconn;
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef ENABLE_STREAM_TO_NETWORK
#define MAX_HTTP_PATH_PREFIX  100
#define MAX_METHOD_STRING_LEN    256U
#endif

/*
  The name of the stream file name. MS is given the directory and appends
  the name of the file
*/
#define STREAM_FILE_NAME "1.str"

/* video, audio, subtitles + one for luck */
#define MAX_SELECTED_COMPONENTS (4)

#define ASSIGN_CHAR            '='
#define VAL_QUOTE              '"'


#ifdef MS_STREAM_IMPORT_FUSION
typedef struct _MS_REQUEST_SP_PLAY_INFO
{
    XI64                  stream_offset;
    SYSTEMLOCATOR_Handle  vfile_locator;
} MS_REQUEST_SP_PLAY_INFO;
#endif

#ifdef MS_STREAM_IMPORT_FUSION
	MS_REQUEST_SP_PLAY_INFO   sp_play_info;
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FUSION_API_FILE_ID, "MS_FUSION_API");

/*****************************************************************************\
  \Static Variables
\*****************************************************************************/


MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER MS_FUSION::ActivityResponseListener = NULL;
MSNFY_ConfigComponent                   MS_FUSION::NfyConfigComponent = NULL;
MSNFY_ControlComponent                  MS_FUSION::NfyControlComponent = NULL;
MS_DEVICEMAN_TRUNCATE_SEGMENTED_DOWNLOAD_LISTENER MS_FUSION::SegmentedDownloadTruncateListener = NULL ;
MS_DEVICEMAN_MSO_LISTENER               MS_FUSION::MsoListener = NULL;
MS_SP_SPEED_LISTENER         	        MS_FUSION::SpeedListener = NULL;
MS_SP_POSITION_LISTENER    	        MS_FUSION::PositionListener = NULL;
MS_SP_DURATION_LISTENER             MS_FUSION::DurationListener = NULL;
MS_SP_FRAMES_ADVANCED_LISTENER          MS_FUSION::FramesAdvancedListener = NULL;
#ifdef ENABLE_DYNAMIC
MSM_SPLICER_EVENT_LISTENER              MS_FUSION::SplicerEventsListener = NULL;
#endif
int                                     MS_FUSION::WasInitialized = 0;
int                                     MS_FUSION::WereExternalPVRInitialized = 0 ;
int                                     MS_FUSION::WereExternalActiveInitialized = 0 ;
XLONG                                   MS_FUSION::AudioChangeReinjectionSkip = 0;
XBOOL 	                                MS_FUSION::IsInAudioPIDChange = XFALSE;
XBOOL 	                                MS_FUSION::IsInVideoPIDChange = XFALSE;
XBOOL                                   MS_FUSION::IsPlaybackRunning = XFALSE;
XBOOL 	                                MS_FUSION::WasDisplayPositionSaved = XFALSE;
XI64 	                                MS_FUSION::CurrentDisplayPosition64 = ms_zero64;
XBOOL                                   MS_FUSION::PlayIsStoppedAndPositionSaved = XFALSE;
#ifdef HIJACK_PB_CHAIN
int                                     MS_FUSION::ms_test_should_hijack_playback = 0;
int                                     MS_FUSION::ms_test_enable_av = 0;
int                                     MS_FUSION::ms_test_con_type_to_hijack = 0;
XLONG                                   MS_FUSION::VideoPidForTestApp = 0;
XLONG                                   MS_FUSION::AudioPidForTestApp = 0;
int                                     MS_FUSION::ms_test_should_hijack_recording = 0;
int                                     MS_FUSION::ms_test_should_override_pids = 0;
int                                     MS_FUSION::ms_test_video_pid_override = 0;
int                                     MS_FUSION::ms_test_audio_pid_override = 0;
int                                     MS_FUSION::ms_test_video_encoding_override;
int                                     MS_FUSION::ms_test_audio_encoding_override;
int                                     MS_FUSION::ms_test_is_abr_vod;
#endif

#ifdef ENABLE_STREAM_TO_NETWORK
char                                    MS_FUSION::transcoding_uri_str[MAX_HTTP_PATH_PREFIX] = {0};
uint16_t                                MS_FUSION::transcoding_port_number;
#endif

#ifdef ENABLE_SMOOTH_STREAMING
MS_HSS_PROXY_INFO                       MS_FUSION::HSSProxyInfo;
#endif

#ifdef HIJACK_CONNECTION_FOR_TESTING_TO_SP_FROM_NETWORK
SYSTEMLOCATOR_Handle g_vfile_locator;
XBOOL g_isPlayInfoUpdated = XFALSE;
#endif
#ifdef HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK
extern "C"
{
    extern PUBFUNC void SP_SIM_SERVER_GENERATE_MSM_CALL(void);
    extern PUBFUNC void SP_SIM_SERVER_STOP_MSM_CALL(void);
}
#endif


/***************************************************************************** \
  \Functions bodies
\*****************************************************************************/

/*============================================================================*/
MS_STATUS MS_FUSION::InitInternal(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Init");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_WARN1_2("-MS_API- init called, version: %s, profile = %s\n",
		    MS_COMMON::GetVersionString(),
		    MS_COMMON::GetProfileString());

    if (!WasInitialized)
    {
	WasInitialized = 1;
	ms_status = MS_COMMON::Init();
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	/* Load AudioChangeReinjectionSkip */
	ms_status = CONFIG_MGR_GetValueSignedInt32("AudioChangeReinjectionSkip",
						   &AudioChangeReinjectionSkip);

	MS_XERR_AB(ms_status == MS_STATUS_OK);
	/* Skip should be no more than +/- 2 seconds */
	MS_ASSERT((AudioChangeReinjectionSkip >= -2000) &&
		  (AudioChangeReinjectionSkip <= 2000));
	/* Skip should be no more than +/- 2 seconds */

	/* initialize the fusion connection parameters container */
	FCP_Init();
    }
    else /* was already initialized */
    {
	MS_ASSERT_ZERO("Did not know that we have more than one client!?");
    }


XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_API- Init Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;
}

/*============================================================================*/
MS_STATUS MS_FUSION::InitExternalActiveLevel()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_InitExternalActiveLevel");

    XDEBUG_WARN1_2("-MS_API- init called, version: %s, profile = %s\n",
		   MS_COMMON::GetVersionString(),
		   MS_COMMON::GetProfileString());

    if(!WereExternalActiveInitialized)
    {
	WereExternalActiveInitialized = 1;

#ifdef ENABLE_VGC
	MS_VGC::AbrInit();
#endif

#ifdef ENABLE_ABR
	MS_VGC::RegisterNfyFunc(MsVgcActionDoneCallback);
	MS_VGC::AbrVodInit();
#endif /*#ifdef ENABLE_ABR*/

/* if PVR is enabled, the watxhdog will be started in the MS_FUSION_InitExternalPVRLevel function*/
#ifndef ENABLE_PVR
	FinalizeInit();
#endif
    }
    else /* was already initialized */
    {
	MS_ASSERT_ZERO("Did not know that we have more than one client!?");
    }
    XDEBUG_TRACE1_1("-MS_API- Init external active level  Done. return status = %s",
		    MS_COMMON::StatusToString(MS_STATUS_OK));
    return MS_STATUS_OK;
}

/*============================================================================*/
MS_STATUS MS_FUSION::InitExternalPVRLevel(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_InitExternalPVRLevel");

    MS_STATUS ms_status = MS_STATUS_OK;

#if defined (ENABLE_STREAM_TO_NETWORK) || defined (MS_STREAM_EXPORT_FUSION)
    SYSTEM_STATUS status;
#endif
#ifdef ENABLE_STREAM_TO_NETWORK
    char str_path[MAX_HTTP_PATH_PREFIX] ={'\0'};
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    XULONG value;
#endif

#ifdef ENABLE_IPTV_VQE
    XULONG max_local_iptv_live_inputs = 0;
    VQE_MODULE_STATUS vqe_status = VQE_MODULE_STATUS_OK;
#endif


    XDEBUG_WARN1_2("-MS_API- InitExternalPVRLevel called, version: %s, profile = %s\n",
		    MS_COMMON::GetVersionString(),
		    MS_COMMON::GetProfileString());


    if (!WereExternalPVRInitialized)
    {
	WereExternalPVRInitialized = 1;

#if defined (ENABLE_STREAM_TO_NETWORK) || defined (MS_STREAM_EXPORT_FUSION)
/* init http deamon */
	status = HTTPSERVER_API_Init();

	if(status != HTTPSERVER_API_STATUS_OK )
	{
	    MS_ASSERT_ZERO("Failed to initialize http server. ");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
#endif /* ENABLE_STREAM_TO_NETWORK || MS_STREAM_EXPORT_FUSION*/


#ifdef ENABLE_IPTV_VQE

	ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxLocalIPTVLiveInputs",
						     &max_local_iptv_live_inputs);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	vqe_status = VQEC_Init(max_local_iptv_live_inputs);
	MS_XERR_AB(vqe_status == VQE_MODULE_STATUS_OK);
#endif /* ENABLE_IPTV_VQE */

#ifdef ENABLE_PVR

	/* Watchdog should be started after all initialization including external ones were made..*/
	FinalizeInit();

#endif
    }
    else /* was already initialized */
    {
	MS_ASSERT_ZERO("Did not know that we have more than one client!?");
    }

#if defined (ENABLE_STREAM_TO_NETWORK) || defined (MS_STREAM_EXPORT_FUSION)
XDEBUG_EXIT_POINT:
#endif
    XDEBUG_TRACE1_1("-MS_API- Init external PVR level  Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));

    return ms_status;
}
/*============================================================================*/
MS_STATUS MS_FUSION::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Term");

    MS_STATUS ms_status = MS_STATUS_OK;

    if (WasInitialized)
    {
#ifdef ENABLE_IPTV_VQE
	VQEC_Term();
#endif /* ENABLE_IPTV_VQE */

#ifdef MS_ENABLE_DRM_WITH_GPDMA
	DRM_GPDMA_CLIENT::Term();
#endif

#if defined(MS_ENABLE_DRM)|| defined(DRM_MS_PLAYREADY)
    /* stop the CMD manager before stoping the watchdog*/
	CMDManager::Term();
#endif
#if defined MS_STREAM_IMPORT_FUSION
     MS_IMPORT_Term();
#endif /* MS_STREAM_IMPORT_FUSION */
#ifdef MS_STREAM_EXPORT_FUSION
#ifdef  MS_STREAM_EXPORT_SIM
    SP_SIM_SERVER_Term();
#endif
    MS_EXPORT_Term();
#endif /* MS_STREAM_EXPORT_FUSION */





#if defined (MS_STREAM_EXPORT_FUSION) || defined (MS_STREAM_IMPORT_FUSION)
    NET_MANAGER_Term();
#endif /* MS_STREAM_EXPORT_FUSION || MS_STREAM_IMPORT_FUSION*/

	/* before stopping threads, stop the watchdog */
    WATCHDOG::Stop();

	/*terminate the fusion connection parameters container */
	FCP_Term();

	/* terminate rest of media streamer */
	ms_status = MS_COMMON::Term();
	MS_ASSERT(ms_status == MS_STATUS_OK);

	/* Unregsiter any callback if there are any */
	ActivityResponseListener = NULL;
	MsoListener = NULL;
	SpeedListener = NULL;
	PositionListener = NULL;
	DurationListener = NULL;
	FramesAdvancedListener = NULL;

	/* mark that we are not initialized any more */
	WasInitialized = 0;
    }
    else
    {
	MS_ASSERT_ZERO("Did not we have more than one client");
    }


    XDEBUG_TRACE1_1("-MS_API- Term Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;
}



/*============================================================================*/
void MS_FUSION::SetStreamPlayInfo(
    _in_ MCM_MEDIACONN_HANDLE 	 h_media_connection,
    _in_ XI64                    stream_offset,
    _in_ SYSTEMLOCATOR_Handle    vfile_locator)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::SetStreamPlayInfo");
#ifdef MS_STREAM_IMPORT_FUSION
    MS_REQUEST req;
#endif
    MS_MIL_DBG_2("-MS_API- hMC=0x%x, stream_offset in NFF file =%s",
		    h_media_connection,
		    XI64ToChar(&stream_offset));

#ifdef MS_STREAM_IMPORT_FUSION


    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_SP_PLAY_INFO;
    req.h_media_connection = h_media_connection;
    XI64Set(&req.u.sp_play_info.stream_offset, &stream_offset);
    req.u.sp_play_info.vfile_locator = vfile_locator;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

#endif
    return;
}


/*============================================================================*/
 MS_STATUS MS_FUSION::ParseFullFileNameFromShrecLocator(
    _in_ SYSTEMLOCATOR_Handle  locator,
    _in_ unsigned int          buf_size,
    _out_ char                 *file_name)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::ParseFullFileNameFromShrecLocator");

    SYSTEMLOCATOR_Type locator_type;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(locator, &locator_type)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure we have a shrec locator */
    if (locator_type != SYSTEMLOCATOR_TYPE_SHREC)
    {
	MS_ASSERT_ZERO("Locator type not valid for shrec");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* get the directory name */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(
				 locator,
				 SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,
				 buf_size,
				 (unsigned char*)file_name)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* TODO: Improve this hack */
    /* if dir - add the file name */
    if (file_name[strlen(file_name)-1] == '\\')
    {
	MS_ASSERT(buf_size > (strlen(file_name)+strlen(STREAM_FILE_NAME)));
	strcat(file_name, STREAM_FILE_NAME);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}



/*============================================================================*/
SYSTEM_STATUS MS_FUSION::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Init");

    XDEBUG_TRACE1_0("-MS_API- MS_FUSION::Init");
    return MSM_DEVICEMAN_STATUS_OK;
}


/*===========================================================================*/
#if 0
MS_CONNECTION_ENCRYPTION_TYPE MS_FUSION::ParseConnectionEncryptionType(MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseConnectionEncryptionType");

    /* the default encryption type is CA. this will be true for all connections, but we use it only in playback.
       It should be the default for all connections as CA is older.
     */
    MS_CONNECTION_ENCRYPTION_TYPE return_value_connection_type = MS_CONNECTION_ENCRYPTION_TYPE_CA ;

    if (p_ms_media_connection_pbag->protection_type == MSM_PARAMS_BAG_PROTECTION_TYPE_CA)
    {
	return_value_connection_type = MS_CONNECTION_ENCRYPTION_TYPE_CA ;
    }
    else if (p_ms_media_connection_pbag->protection_type == MSM_PARAMS_BAG_PROTECTION_TYPE_DRM)
    {
	return_value_connection_type = MS_CONNECTION_ENCRYPTION_TYPE_DRM ;
    }
    else
    {
        /* comment for klocwork */
	XDEBUG_TRACE1_0("undefined encryption type");
    }
    return return_value_connection_type ;
}
#endif

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::Open(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MCM_MEDIACONN_HANDLE h_replace_mc,
    MCM_MEDIACONN_TYPE mc_type,
    SYSTEMLOCATOR_Handle source_locator,
    SYSTEMLOCATOR_Handle destination_locator/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Open");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_PARAMS	*p_params;
    MS_REQUEST req;

    const char *connection_string="unknown connection";
    const char *source_string="unknown source";
    const char *dest_string="unknown destination";
    XBOOL do_alloc_dlna_content_format = XFALSE;
#ifdef ENABLE_STREAM_TO_NETWORK
    NET_REQUESTS_MGR* p_net_request_mgr;
    MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_net_request;
    int net_request_index;
    p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
#endif

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    SYSTEM_STATUS system_status;
    int current_location;
    int max_url_allocated_size;
    xuint64_t res_size;
    uint32_t res_duration;
#endif
#ifdef ENABLE_UDP_CLIENT
    char      tmp_multicast_port[PORT_LEN];
    char      tmp_source_port[PORT_LEN];
#endif


    if (mc_type == MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE)
    {
	do_alloc_dlna_content_format = XTRUE;
    }

    memset((void*)&req, 0, sizeof(req));

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_OPEN;
    req.h_media_connection = h_media_connection;
    req.h_replace_mcon = h_replace_mc;
    req.u.open.mc_type = mc_type;
    req.u.open.p_associated_client_request = (NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY*)XNULL;
	req.u.open.encryption_type = MS_CONNECTION_ENCRYPTION_TYPE_CA;
	//megha: commenting below and hardcoding the encryption
    //req.u.open.encryption_type = ParseConnectionEncryptionType(p_ms_media_connection_pbag);

    p_params = &req.u.open.item_param;

    /* allocate memory for item param data structure */
    ms_status = MS_COMMON::AllocItemParamBuf(
	h_media_connection,
	&p_params->dest.file_dest.p_file_name,
	&p_params->source.file_source.p_file_name,
	&p_params->ft_info.data.http_url.url,
	do_alloc_dlna_content_format,
	&p_params->uc_params.p_dlna_content_format);
    XERR_GO(ms_status == MS_STATUS_OK);

    /* fill in item param data structure */
    switch (mc_type)
    {
	case MCM_MEDIACONN_TYPE_PLAYBACK:
	    connection_string = "for playback";
#ifdef ENABLE_DYNAMIC
	case MCM_MEDIACONN_TYPE_SUBSTITUTION:
	    if (MCM_MEDIACONN_TYPE_SUBSTITUTION == mc_type)
	    {
		connection_string = "for substitution";
		p_params->video_pid = ITEM_INVALID_PID; /* support WP1795 disallowing updates on subst*/
	    }
#endif
            /* parse source file name */
	    ms_status = ParseFullFileNameFromVFileLocator(
		source_locator,
		p_params->source.file_source.p_file_name,
		MS_MAX_FILE_NAME);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    source_string = p_params->source.file_source.p_file_name;


	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;

	    /* Set defaults */
	    p_params->packet_size = 188;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
	    XDEBUG_TRACE1_0("AKATZ - setting drm_identifier_info");
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
	    static const uint8_t drm_id[]= {0,0,0,5};
	    memcpy((char*)p_params->drm_identifier_info.license_identifier, drm_id, sizeof(drm_id));
	    p_params->drm_identifier_info.license_identifier_len = sizeof(drm_id);
#endif
	    break;

	/*case MCM_MEDIACONN_TYPE_RECORDING:
	    connection_string = "for recording";

	    ms_status = PrepareRecordParams(p_params,
					    destination_locator,
					    p_ms_media_connection_pbag,
					    dest_string);
            XERR_GO(ms_status == MS_STATUS_OK);
	    break;*/

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	case MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE:
	    connection_string = "for play from horizontal";
	    /* parse source file name */
	    ms_status = MS_STATUS_ERROR;

	    max_url_allocated_size = MS_COMMON::GetMaxSourceLength();

	    system_status = SYSTEMLOCATOR_GetStringProperty(
		source_locator,
		SYSTEMLOCATOR_PROPID_S_URI,
		max_url_allocated_size,
		(unsigned char*)p_params->source.user_content_src.p_uri);
	    XERR_GO(SYSTEM_STATUS_IS_OK(system_status));

	    current_location=strlen(p_params->source.user_content_src.p_uri);
	    XERR_GO(current_location<max_url_allocated_size);

	    strncpy(p_params->source.user_content_src.p_uri+current_location,URI_CONTENT_FORMAT_EXTENSION,max_url_allocated_size-current_location);
	    current_location+=strlen(URI_CONTENT_FORMAT_EXTENSION);
	    XERR_GO(current_location<max_url_allocated_size);

	    system_status = SYSTEMLOCATOR_GetStringProperty(
 		source_locator,
		SYSTEMLOCATOR_PROPID_S_CONTENT_FORMAT,
		max_url_allocated_size-current_location,
		(unsigned char*)((p_params->source.user_content_src.p_uri)+current_location));
	    XERR_GO(SYSTEM_STATUS_IS_OK(system_status));

	    current_location=strlen(p_params->source.user_content_src.p_uri);
	    XERR_GO(current_location<max_url_allocated_size);

	    strncpy(p_params->source.user_content_src.p_uri+current_location,URI_ADDITINAL_INFO_EXTENSION,max_url_allocated_size-current_location);
	    current_location+=strlen(URI_ADDITINAL_INFO_EXTENSION);
	    XERR_GO(current_location<max_url_allocated_size);

	    system_status = SYSTEMLOCATOR_GetStringProperty(
		source_locator,
		SYSTEMLOCATOR_PROPID_S_ADDITIONAL_INFO,
		max_url_allocated_size-current_location,
		(unsigned char*)((p_params->source.user_content_src.p_uri)+current_location));
	    XERR_GO(SYSTEM_STATUS_IS_OK(system_status));

	    current_location=strlen(p_params->source.user_content_src.p_uri);
	    XERR_GO(current_location<max_url_allocated_size);
	    strncpy(p_params->source.user_content_src.p_uri+current_location,URI_RES_SIZE_EXTENSION,max_url_allocated_size-current_location);
	    current_location+=strlen(URI_RES_SIZE_EXTENSION);
	    XERR_GO(current_location<max_url_allocated_size);
	    system_status = SYSTEMLOCATOR_GetInt64Property(
		source_locator,
		SYSTEMLOCATOR_PROPID_I64_RES_SIZE,
		&res_size);
	    XERR_GO(SYSTEM_STATUS_IS_OK(system_status));
	    sprintf(p_params->source.user_content_src.p_uri+current_location,"%llu",res_size);
	    current_location=strlen(p_params->source.user_content_src.p_uri);
	    XERR_GO(current_location<max_url_allocated_size);
	    strncpy(p_params->source.user_content_src.p_uri+current_location,URI_RES_DURATION_EXTENSION,max_url_allocated_size-current_location);
	    current_location+=strlen(URI_RES_DURATION_EXTENSION);
	    XERR_GO(current_location<max_url_allocated_size);
	    system_status = SYSTEMLOCATOR_GetIntegerProperty(
		source_locator,
		SYSTEMLOCATOR_PROPID_I_RES_DURATION,
		&res_duration);
	    XERR_GO(SYSTEM_STATUS_IS_OK(system_status));
	    sprintf(p_params->source.user_content_src.p_uri+current_location,"%d",res_duration);
	    current_location=strlen(p_params->source.user_content_src.p_uri);
	    XERR_GO(current_location<max_url_allocated_size);
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_USER_CONTENT_SOURCE;

	    source_string = p_params->source.user_content_src.p_uri; /* used for printing*/

	    XDEBUG_WARN1_1("url after concating the all the added values is: %s",source_string);

	    break;
#endif

#ifdef ENABLE_STREAM_TO_NETWORK
	case MCM_MEDIACONN_TYPE_PLAY_TO_HTTP:

	    connection_string = "for play to http";
	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_PLAY_TO_HTTP");
	    /* parse source file name */
	    ms_status = ParseFullFileNameFromVFileLocator(
		source_locator,
		p_params->source.file_source.p_file_name,
		MS_MAX_FILE_NAME);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    source_string = p_params->source.file_source.p_file_name;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;

	    /* Set defaults */
	    p_params->packet_size = 188;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

	    ParseDestIpAndUriFromSystemLocator(destination_locator, p_params->net_descriptors.source_url, p_params->net_descriptors.destination_ip);

	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_DESTINATION_IP;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_SOURCE_URL;

	    XDEBUG_TRACE3_3("xcon %d, got client-ip = %s, source-url = %s",
			    h_media_connection,
			    p_params->net_descriptors.destination_ip,
			    p_params->net_descriptors.source_url);

	    /* check if a request with the same identifiers exists */
	    ms_status = p_net_request_mgr->GetRequestByIpUri(
		&p_net_request,
		&net_request_index,
		p_params->net_descriptors.destination_ip,
		p_params->net_descriptors.source_url);
	    if (ms_status == MS_STATUS_OK) /* DLNA client (horizontal)*/
	    {
		XDEBUG_TRACE1_2("open connection for DLNA client , index_in_cache=%d, pointer=0x%x", net_request_index, p_net_request);
		HorizontalClientInitItemParams(p_params);

		/* mtanami - for WP2554 (where RTI object is still not suppoted) set by default recording of live viewing */
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_RECORD_TARGET_INFO;
		p_params->net_descriptors.is_rb_recording = 1;
		/* send a pointer to the request-entry in the "open" message,
		   so after creating the relevant ITEM, the xcon field inside the request will be set accordingly */
		req.u.open.p_associated_client_request = p_net_request;
	    }
	    else /* extended client (vertical)*/
	    {

	    /* parse CM id and cb identifier */
	    ms_status = ParseCMidAndCBIdentifierFromNetworkLocator(
		destination_locator,
		&p_params->net_descriptors.cm_connection,
		&p_params->net_descriptors.http_callback_identifier);
	    XERR_GO(ms_status == MS_STATUS_OK);

            ms_status = ParseDestUDNFromNetworkLocator(
                destination_locator,
		p_params->net_descriptors.dest_id_info_data.dest_UDN);
            XERR_GO(ms_status == MS_STATUS_OK);

	    XDEBUG_TRACE1_4("xcon %d, got cmid = %d, identifier = %d, dest_UDN=%s",
			    h_media_connection,
			    p_params->net_descriptors.cm_connection,
			    p_params->net_descriptors.http_callback_identifier,
			    p_params->net_descriptors.dest_id_info_data.dest_UDN);

            p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_HTTP_CALLBACK_IDENTIFIER;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION;
	    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;

	/* @hack should be done under the case of LIVE_TO_NET new connection type */
	    p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
	    p_params->pos.from_where = MS_REF_POINT_START;
	    XI64SetLong(&p_params->pos.time_pos, 0, 0);
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;

#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
	    XDEBUG_TRACE1_0("AKATZ - setting drm_identifier_info");
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
	    strncpy((char*)p_params->drm_identifier_info.license_identifier, "adi_katz",strlen("adi_katz"));
	    p_params->drm_identifier_info.license_identifier_len = strlen("adi_katz");
#endif
	    }
	    break;

	/*case MCM_MEDIACONN_TYPE_LIVE_TO_HTTP:
	    connection_string = "for live to http";

	    ms_status = MS_FUSION_LIVE_TO_NET::Open(h_media_connection,
						    h_replace_mc,
						    mc_type,
						    source_locator,
						    destination_locator,
						    p_ms_media_connection_pbag,
						    p_params);

	    XERR_GO(MS_STATUS_OK == ms_status);
	    break;*/
	case MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP:

	    connection_string = "for transcoding play to http";
	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP");
	    /* parse source file name */
	    ms_status = ParseFullFileNameFromVFileLocator(
		source_locator,
		p_params->source.file_source.p_file_name,
		MS_MAX_FILE_NAME);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    source_string = p_params->source.file_source.p_file_name;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;

	    /* Set defaults */
	    p_params->packet_size = 188;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

	    ParseDestIpAndUriFromSystemLocator(destination_locator, p_params->net_descriptors.source_url, p_params->net_descriptors.destination_ip);

	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_DESTINATION_IP;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_SOURCE_URL;

	    XDEBUG_TRACE3_3("xcon %d, got client-ip = %s, source-url = %s",
			    h_media_connection,
			    p_params->net_descriptors.destination_ip,
			    p_params->net_descriptors.source_url);

	    /* check if a request with the same identifiers exists */
	    ms_status = p_net_request_mgr->GetRequestByIpUri(
		&p_net_request,
		&net_request_index,
		p_params->net_descriptors.destination_ip,
		p_params->net_descriptors.source_url);
	    /* If no matched request found - return error */
	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_ERR1_0("No matching client's request was found. returning error");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	    }
	    XDEBUG_TRACE1_2("open connection for TRANSCODING client , index_in_cache=%d, pointer=0x%x", net_request_index, p_net_request);
	    HorizontalClientInitItemParams(p_params);

	    /* Create a fusion connection parameters container,
	       will be needed for caching SCI/SCSI objects for detection PMT change */
	    FCP_AddConnection(h_media_connection);
	    /* send a pointer to the request-entry in the "open" message,
	       so after creating the relevant ITEM, the xcon field inside the request will be set accordingly */
	    req.u.open.p_associated_client_request = p_net_request;

	    break;
#endif /*ENABLE_STREAM_TO_NETWORK*/

#ifdef ENABLE_UDP_CLIENT
	case MCM_MEDIACONN_TYPE_MP2TS_IP_CAPTURE:
            connection_string = "for stream from udp multicast";

	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_MP2TS_IP_CAPTURE");

	    /* parse source url path */
	    ms_status = ParseURLFromNetworkLocator(
		source_locator,
		p_params->source.path_source.p_path,
		MS_MAX_HTTP_URL_LEN_FUSION);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    source_string=p_params->source.path_source.p_path;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_UDP;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;

	    /* parse mcast adress and source for ssm */
	    MS_COMMON::ParseMulticasetandSourceUDPAddressesAndPorts(p_params->source.path_source.p_path,
								    p_params->net_descriptors.udp_info.address.ip,
								    tmp_multicast_port,
								    p_params->net_descriptors.udp_info.server_address.ip,
								    tmp_source_port);
	    /*@note currently the source port is not in use and is not passed in the network locator */
	    XDEBUG_TRACE1_3("got the following params from the source locator source ip=%s, multicast address=%s, multicast port=%s",
			    p_params->net_descriptors.udp_info.server_address.ip,
			    p_params->net_descriptors.udp_info.address.ip,
			    tmp_multicast_port);

	    MS_ASSERT((p_params->net_descriptors.udp_info.address.ip != NULL) &&  (tmp_multicast_port != NULL));
	    /*  mark it in the params bit mask */
	    p_params->net_descriptors.udp_info.port = atoi(tmp_multicast_port);
	    p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_PORT;
	    p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_IP;
	    if(p_params->net_descriptors.udp_info.server_address.ip != NULL)
	    {
		p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_SERVER_ADDRESS;
	    }
	    /* Set defaults */
	    p_params->packet_size = 188;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
        break;
#endif /* ENABLE_UDP_CLIENT */

#ifdef ENABLE_IPTV_LIVE
        case MCM_MEDIACONN_TYPE_IPTV_LIVE:
            connection_string = "for stream from udp multicast IPTV Live";
            XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_IPTV_LIVE");

	    ms_status = PrepareIptvLiveParams(p_params);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    break;

	case MCM_MEDIACONN_TYPE_IPTV_RECORDING:
           /* connection_string = "for record of udp multicast stream";
            XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_IPTV_RECORDING");

	    ms_status = PrepareRecordParams(p_params,
					    destination_locator,
					    p_ms_media_connection_pbag,
					    dest_string);
            XERR_GO(ms_status == MS_STATUS_OK);

            ms_status = PrepareIptvLiveParams(p_params);
            XERR_GO(ms_status == MS_STATUS_OK);
            break;*/

#endif /* ENABLE_IPTV_LIVE */

#ifdef ENABLE_STREAM_FROM_NETWORK
	case MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP:
         connection_string = "for stream from http";

	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP");

	    /* parse source url path */
	    ms_status = ParseURLFromNetworkLocator(
		source_locator,
		p_params->source.path_source.p_path,
		MS_MAX_HTTP_URL_LEN_FUSION);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    source_string=p_params->source.path_source.p_path;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    /* parse CM id and cb identifier */
	    ms_status = ParseCMidAndCBIdentifierFromNetworkLocator(
		source_locator,
		&p_params->net_descriptors.cm_connection,
		&p_params->net_descriptors.http_callback_identifier);
	    XERR_GO(ms_status == MS_STATUS_OK);

		XDEBUG_TRACE3_3("xcon %d, got cmid = %d, identifier = %d",
			    h_media_connection,
			    p_params->net_descriptors.cm_connection,
			    p_params->net_descriptors.http_callback_identifier);

        p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_HTTP_CALLBACK_IDENTIFIER;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION;
	    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;

	    /* Set defaults */
	    p_params->packet_size = 188;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;

#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
	    XDEBUG_TRACE1_0("AKATZ - setting drm_identifier_info");
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
	    strncpy((char*)p_params->drm_identifier_info.license_identifier, "adi_katz",strlen("adi_katz"));
	    p_params->drm_identifier_info.license_identifier_len = strlen("adi_katz");
#endif

        break;
#endif /* ENABLE_STREAM_FROM_NETWORK */

#if 0
#ifdef ENABLE_BDL
    /*case MCM_MEDIACONN_TYPE_BDL_RECORDING:
	connection_string= "for bdl recording";

	 /* In BDL there is no need to parse the filename from the locator as in a regular recording
	      the locator will be NULL in BDL recording*/

        /* update record params from params bag to item params */
        ParseRecordConnParamsBag(p_params, p_ms_media_connection_pbag);

        /* TODO: Decide how we pass packet size in recording in Fusion */
        p_params->packet_size = 188;
        p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
        break;
#endif /* ENABLE_BDL */
#endif
    case MCM_MEDIACONN_TYPE_IP_VODPLAYBACK:
        /* client vod has temporarily been removed from Fusion see CQ: */
        MS_ASSERT_ZERO("Client VOD is not supported in Fusion");
        XERR_RAISE(ms_status, MS_STATUS_NOT_IMPLEMENTED);
#ifdef NOT_DEFINED

        /* parse net sources */
        ms_status = ParseNetSrcFromSystemLocator(
        source_locator,
        p_params->source.net_sources.p_netsrcs);
        XERR_GO(ms_status == MS_STATUS_OK);
        /* TODO: Decide how we parse more then one network source in Fusion */
        p_params->source.net_sources.num_netsrcs = 1;
        p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES;

        /* set packet size TODO: get packet size from DSI */
        p_params->packet_size = 188;
        p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
#endif
        break;
#ifdef ENABLE_ABR
	case MCM_MEDIACONN_TYPE_OTT_ABR_LIVE:
	case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    if(mc_type == MCM_MEDIACONN_TYPE_OTT_ABR_LIVE)
	    {
		connection_string= "for MCM_MEDIACONN_TYPE_OTT_ABR_LIVE";
	    }
	    else
	    {
		connection_string= "for MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE";
	    }
	    ms_status = ParseABRURLFromNetworkLocator(
		source_locator,
		p_params->source.path_source.p_path,
		MS_MAX_HTTP_URL_LEN,
		p_params,
		mc_type);

	    XERR_GO((ms_status == MS_STATUS_OK) || (ms_status == MS_STATUS_NETWORK_IP_ERR_INVALID_URL));

	    /* we're setting the url param only if there is valid url in that locator,
	       up to WP1709, it's a valid case to not get the URL here in ABR live connection,
	       but to get it bu a ABRDSI MSO later (before the buffer_stream prepare */

	    if(ms_status == MS_STATUS_OK)
	    {
		XDEBUG_TRACE1_1("URL from the locator is %s", p_params->source.path_source.p_path);
		p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;
	    }

        break;
	case MCM_MEDIACONN_TYPE_OTT_ABR_VOD:
	case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD:
	    if(mc_type == MCM_MEDIACONN_TYPE_OTT_ABR_VOD)
            {
		connection_string= "MCM_MEDIACONN_TYPE_OTT_ABR_VOD";
            }
            else
            {
                connection_string= "MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD";
            }
	    ms_status = ParseABRURLFromNetworkLocator(
		source_locator,
		p_params->source.path_source.p_path,
		MS_MAX_HTTP_URL_LEN,
		p_params,
		mc_type);

	    MS_ASSERT(ms_status == MS_STATUS_OK);

	    XDEBUG_TRACE1_1("VOD source_locator=%lu", source_locator);
	    p_params->abr_vod_locator_handle = source_locator; /* needed only in case of OTT_ABR_VOD (to be poassed to VGC)*/

	    XERR_GO(ms_status == MS_STATUS_OK);
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;

	    break;
	case MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD:
	    connection_string="for segmented download";

	    ms_status = ParseFullFileNameFromVFileLocator(
		destination_locator,
		p_params->dest.file_dest.p_file_name,
		MS_MAX_FILE_NAME);

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST;
	    source_string = p_params->dest.file_dest.p_file_name ;

	    /* we always perform append for segmented download, no need to do anything else */
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_APPEND_FILE;
	    p_params->dest.file_dest.append_to_file = XTRUE ;
	    XDEBUG_TRACE1_1("Segmented Download destination filename=%s", p_params->dest.file_dest.p_file_name);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    ms_status = ParseABRURLFromNetworkLocator(
		source_locator,
		p_params->source.path_source.p_path,
		MS_MAX_HTTP_URL_LEN,
		p_params,
		mc_type);


	    XDEBUG_TRACE1_1("Segmented Download source URL=%s", p_params->source.path_source.p_path);
	    XERR_GO(ms_status == MS_STATUS_OK);

            p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;
	    dest_string = p_params->source.path_source.p_path;

            /* as we download non ts content, we set packet size to 1 so disk dest will behave properly*/
	    p_params->packet_size = 1;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;

	    break;

#endif

	case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP: /* playing local smooth streaming asset behave on the server side like export streaming */
	case MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP:
#ifdef MS_STREAM_EXPORT_FUSION
        /* parse source file name */
        ms_status = ParseFullFileNameFromVFileLocator(
	    source_locator,
	    p_params->source.file_source.p_file_name,
	    MS_MAX_FILE_NAME);
        XERR_GO(ms_status == MS_STATUS_OK);

        source_string = p_params->source.file_source.p_file_name;

        p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;

        /* Set defaults */
        p_params->packet_size = 1; /*
				      setting packet size to 1 as we get
				      the requested range already in bytes,
				      and there is no need to convert it into bytes
				   */
        p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;


        ParseDestIpAndUriFromSystemLocator(destination_locator, p_params->net_descriptors.source_url, p_params->net_descriptors.destination_ip);

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

        p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_DESTINATION_IP;
        p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_SOURCE_URL;

#else
	MS_ASSERT_ZERO("MS_STREAM_EXPORT_FUSION must be defined to support 'export' mcon types 'MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP'");
#endif
        break;

#ifdef MS_STREAM_IMPORT_FUSION
	case MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP:
            connection_string = "for NFF stream from http";

	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP");

	    /* parse source url path */
	    ms_status = ParseURLFromNetworkLocator(
		source_locator,
		p_params->source.path_source.p_path,
		MS_MAX_HTTP_URL_LEN_FUSION);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    source_string=p_params->source.path_source.p_path;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;

	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

	    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;

	    /* Set defaults */
	    p_params->packet_size = 188;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;

#ifdef HIJACK_CONNECTION_FOR_TESTING_TO_SP_FROM_NETWORK
	    /* parse source file name. This is needed in testing in order to get file-size (for EOF logic / end-time-conversion etc.)
	       In real env - we will get vfile-locator from MSM in a later API call */
/*
	    ms_status = ParseFullFileNameFromVFileLocator(
		g_vfile_locator,
		p_params->sp_play_info.vfile_name,
		MS_MAX_FILE_NAME);
	    XERR_GO(ms_status == MS_STATUS_OK);

            params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_EXT_PARAMS;
	    p_params->ext_params_bit_mask |= (uint32_t)E_ITEM_EXT_PARAM_TYPE_CLIENT_IMPORT_PLAY_INFO;
*/
#endif
        break;
#endif
	case MCM_MEDIACONN_TYPE_LIVEVIEWING:
	    req.u.open.mc_type = MCM_MEDIACONN_TYPE_LIVEVIEWING;
	    break;
    default:
        MS_ASSERT_ZERO("Media connection type is not supported");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
	break;
    }


MS_MIL_DBG_4(
	"-MS_API- hMC=0x%x open %s, "
	"source=%s, destination=%s\n",
	h_media_connection,
	connection_string,
	source_string,
	dest_string);

    /* copy the param bag to the request, if needed */
   // CheckCloneConnParamsBag(p_ms_media_connection_pbag,
	//		    &(req.ms_media_connection_pbag));

    /* for relevant connections - fill the sharing criteria in the given item param */
   /* ms_status = GetSharingCriteria(mc_type,
				   h_media_connection,
				   p_params);*/

    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    ms_status = MS_STATUS_OK;
    XDEBUG_EXIT_POINT:
    if((ms_status == MS_STATUS_NO_MEMORY) ||
       /* Failed to get more then 0 LAN interface addresses */
       (ms_status == MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR) ||
       (ms_status == MS_STATUS_INVALID_ITEM))
    {
        /*
          We will return an error in case the memory allocation
          have been failed, which meens we have reached system limitaion.
	  And in case LAN interface addresses resolve has failed.
        */
        return MSM_DEVICEMAN_STATUS_ERROR;
    }
    else
    {
        return MSM_DEVICEMAN_STATUS_OK;
    }
}

#if 0
/*===========================================================================*/
MS_STATUS MS_FUSION::GetSharingCriteria(MCM_MEDIACONN_TYPE mc_type,
					MCM_MEDIACONN_HANDLE h_media_connection,
					ITEM_PARAMS *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::GetSharingCriteria");
    MS_STATUS ms_status = MS_STATUS_ERROR;
    /*in case we are in live to net or record conection type we need to get the remux name from mdm synchronously
      this remux name is currently saved in the src param in ITEM*/
    if((mc_type == MCM_MEDIACONN_TYPE_RECORDING))
    {
	XDEBUG_TRACE1_0("This a live to net /record xcon - calling Dev resolver to resolve remux for sharing");
	ms_status =  DEVRESOLVER_ResolveDeviceImmediate(h_media_connection,
	    E_MS_DEV_TYPE_REMUX,
	    p_params->source.file_source.p_file_name);
	XERR_GO(ms_status == MS_STATUS_OK);
	XDEBUG_TRACE1_1("MDM returned remux name = %s",p_params->source.file_source.p_file_name);
    }
    else if((mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE)||
	    (mc_type == MCM_MEDIACONN_TYPE_IPTV_RECORDING))
    {
	XDEBUG_TRACE1_0("This a IPTV Live /record xcon - calling Dev resolver to resolve IPTVInput for sharing");
        ms_status =  DEVRESOLVER_ResolveDeviceImmediate(h_media_connection,
							E_MS_DEV_TYPE_IPTV_INPUT,
							p_params->net_descriptors.iptv_input_dev_name);
	XERR_GO(ms_status == MS_STATUS_OK);

        XDEBUG_TRACE1_1("MDM returned IPTVInput name = %s",p_params->net_descriptors.iptv_input_dev_name);
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
        p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_IPTV_INPUT_DEV_NAME;
    }
    else
    {
	/* else case for KW */
    }
    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif


/*---------------------------------------------------------------------------*/
const char* MS_FUSION::SkipWhitespace(_in_ const char *string_begin)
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
MS_STATUS MS_FUSION::GetNextVal(_in_  const char 	 *extra_params,
			     _in_  const char 	 *var,
			     _out_ const char 	**p_val,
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


void MS_FUSION::ParseParams(
    _in_ const char    *p_params_string,
    _in_ ITEM_PARAMS   *p_params)
{
    const  char 	*p_val;
    char  		*p_temp;
    unsigned int    	 val_len;
    long int 		 long_val;

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseParams");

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
}



/*---------------------------------------------------------------------------*/
void MS_FUSION::ParseVideoEncoding(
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

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::Prepare(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity,
    const char *item_ext_info/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Prepare");
    MS_REQUEST req;
    ITEM_PARAMS       *p_params = NULL;

    MS_MIL_DBG_2("-MS_API- hMC=0x%x activity=%s",
		    h_media_connection,
		    MsmActivityToString(activity));

    memset((void*)&req, 0, sizeof(req));

	/*For the first prepare activity ; open index files params need to be parsed for position
	and speed*/
	if(activity == MSM_MC_ACT_OPEN_INDEX_FILES)
	{
		p_params = &req.u.prepare.item_param;

		ParseParams(item_ext_info, p_params);
	}
    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_PREPARE;
    req.h_media_connection = h_media_connection;
    req.u.prepare.activity = activity;

    /*CheckCloneConnParamsBag(p_ms_media_connection_pbag,
			    &(req.ms_media_connection_pbag));*/

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
}
/*============================================================================*/

SYSTEM_STATUS MS_FUSION::ItemConfigComponent (
    MCM_MEDIACONN_HANDLE              h_media_connection,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE                 component,
    MS_COMPONENT_PARAMS_BAG          *p_component_params_bag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::ItemConfigComponent");
    MS_REQUEST req;

    XDEBUG_TRACE1_6("-MS_API- xcon = %d, operation=%d, component=%d, "
            "params_bag: bitmask=0x%x, enc_type=%d, pid=%d.",
            h_media_connection,
            operation,
            component,
            (p_component_params_bag ?
             p_component_params_bag->available_params_bitmask : 0xFFFF),
            (p_component_params_bag ?
             p_component_params_bag->enc_type : MS_COMPONENT_ENC_TYPE_INVALID),
            (p_component_params_bag ?
             p_component_params_bag->pid : MS_INVALID_PID));

    memset((void*)&req, 0, sizeof(req));

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_ITEM_CONFIG_COMPONENT;
    req.h_media_connection = h_media_connection;
    req.u.item_config_component.operation = operation;
    req.u.item_config_component.component = component;
    /* Initiate the optional params with default values.
       If the params bag include other valid values, it will be overidden later */
    req.u.item_config_component.enc_type = MS_COMPONENT_ENC_TYPE_INVALID;
    req.u.item_config_component.pid = MS_INVALID_PID;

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
            req.u.item_config_component.enc_type = p_component_params_bag->enc_type;
        }

        if ((p_component_params_bag->available_params_bitmask &
             MS_COMPONENT_PARAM_TYPE_PID) != 0)
        {
            req.u.item_config_component.pid = p_component_params_bag->pid;
        }
    }

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
}
/*============================================================================*/

SYSTEM_STATUS MS_FUSION::ItemControlComponent (
    MCM_MEDIACONN_HANDLE    h_media_connection,
    XBOOL                   is_enabled,
    MS_COMPONENT_TYPE       component)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::ItemControlComponent");
    MS_REQUEST req;

    MS_MIL_DBG_3("-MS_API- hMC=0x%x is_enabled=%d component=%d",
            h_media_connection,
            is_enabled,
            component);

    memset((void*)&req, 0, sizeof(req));

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_ITEM_CONTROL_COMPONENT;
    req.h_media_connection = h_media_connection;
    req.u.item_control_component.is_enabled = is_enabled;
    req.u.item_control_component.component = component;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
}

/*============================================================================*/
SYSTEM_STATUS MS_FUSION::Run(
    MCM_MEDIACONN_HANDLE h_media_connection/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Run");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_API- hMC=0x%x", h_media_connection);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_RUN;
    req.h_media_connection = h_media_connection;

    /*CheckCloneConnParamsBag(p_ms_media_connection_pbag,
			    &req.ms_media_connection_pbag);*/

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
}


/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::Stop(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Stop");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_API- hMC=0x%x", h_media_connection);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_STOP;
    req.h_media_connection = h_media_connection;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
}

/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::Free(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Free");
    MS_REQUEST req;

    MS_MIL_DBG_2("-MS_API- hMC=0x%x activity=%s",
		    h_media_connection,
		    MsmActivityToString(activity));

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_FREE;
    req.h_media_connection = h_media_connection;
    req.u.free.activity = activity;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
}

/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::Close(MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::Close");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_API- hMC=0x%x", h_media_connection);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_CLOSE;
    req.h_media_connection = h_media_connection;

    /*Ohad - WE need to ensure that the memoty have been allocated is not in use
    while event manager closing the connection*/
    MS_COMMON::FreeItemParamBuf(h_media_connection);

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
}

MSM_DEVICEMAN_STATUS MS_FUSION::TruncateSegmentedDownload(MCM_MEDIACONN_HANDLE h_media_connection, MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE truncate_type)
{
#ifdef ENABLE_SMOOTH_STREAMING
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::TruncateSegmentedDownload");
    MS_REQUEST req;

    MS_MIL_DBG_1("-MS_API- hMC=0x%x", h_media_connection);
    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_TRUNCATE_SEGMENTED_DOWNLOAD;
    req.h_media_connection = h_media_connection;
    req.u.truncate_segmented_download.truncate_type = truncate_type;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
#else
    return MSM_DEVICEMAN_STATUS_ERROR;
#endif

}



/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::RegisterActivityResponseListener(
    MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterActivityResponseListener");

    XDEBUG_TRACE1_1("-MS_API- func =%p" , listener);

    if (ActivityResponseListener == NULL)
    {
	XDEBUG_TRACE2_0("Registered activity response listener");
	ActivityResponseListener = listener;
    }
    else
      {

      MS_ASSERT_ZERO(
      "There already is a registered activity response listener");
      return MSM_DEVICEMAN_STATUS_ERROR;
      }
    return MSM_DEVICEMAN_STATUS_OK;
}

/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterNfyConfigComponent");

    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyConfigComponent == NULL)
    {
        NfyConfigComponent = func;
        return MSM_DEVICEMAN_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyConfigComponent already been registered");
    return MSM_DEVICEMAN_STATUS_ERROR;
}

/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterNfyControlComponent");

    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyControlComponent == NULL)
    {
        NfyControlComponent = func;
        return MSM_DEVICEMAN_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyControlComponent already been registered");
    return MSM_DEVICEMAN_STATUS_ERROR;
}

/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::UnRegisterActivityResponseListener(
    MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::UnRegisterActivityResponseListener");

    XDEBUG_TRACE1_1("-MS_API- func =%p",  listener);

    if (ActivityResponseListener != NULL)
    {
	XDEBUG_TRACE2_0("Unregistered activity response listener");
	ActivityResponseListener = NULL;
    }
    else
    {
	MS_ASSERT_ZERO("There no activity response listener to unregister");
	return MSM_DEVICEMAN_STATUS_ERROR;
    }
    return MSM_DEVICEMAN_STATUS_OK;
}

/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::RegisterListenerMso(
    MS_DEVICEMAN_MSO_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterListenerMso");

    XDEBUG_TRACE1_1("-MS_API- func =%p",  listener);

    if (MsoListener == NULL)
    {
	XDEBUG_TRACE2_0("Registered MSO listener");
	MsoListener = listener;
    }
    else
    {
	MS_ASSERT_ZERO("There already is a registered MSO listener");
	return MSM_DEVICEMAN_STATUS_ERROR;
    }
    return MSM_DEVICEMAN_STATUS_OK;
}


/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::UnRegisterListenerMso(
    MS_DEVICEMAN_MSO_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::UnRegisterListenerMso");

    XDEBUG_TRACE1_1("-MS_API- func =%p",  listener);

    if (MsoListener != NULL)
    {
	XDEBUG_TRACE2_0("Unregistered MSO listener");
	MsoListener = NULL;
    }
    else
    {
	MS_ASSERT_ZERO("There no MSO listener to unregister");
	return MSM_DEVICEMAN_STATUS_ERROR;
    }
    return MSM_DEVICEMAN_STATUS_OK;
}

/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::RegisterListenerSegmentedDownloadTruncate(
    MS_DEVICEMAN_TRUNCATE_SEGMENTED_DOWNLOAD_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterListenerSegmentedDownloadTruncate");

    XDEBUG_TRACE1_1("-MS_API- func =%p",  listener);

    if (SegmentedDownloadTruncateListener == NULL)
    {
	XDEBUG_TRACE2_0("Registered Segmented Download truncate listener");
	SegmentedDownloadTruncateListener = listener;
    }
    else
    {
	MS_ASSERT_ZERO("There already is a registered Segmented Download truncate listener");
	return MSM_DEVICEMAN_STATUS_ERROR;
    }
    return MSM_DEVICEMAN_STATUS_OK;
}


/*===========================================================================*/
MSM_DEVICEMAN_STATUS MS_FUSION::UnRegisterListenerSegmentedDownloadTruncate()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::UnRegisterListenerSegmentedDownloadTruncate");

    XDEBUG_TRACE1_0("-MS_API- ");

    if (SegmentedDownloadTruncateListener != NULL)
    {
	XDEBUG_TRACE2_0("Unregistered Segmented download truncate listener");
	SegmentedDownloadTruncateListener = NULL;
    }
    else
    {
	MS_ASSERT_ZERO("There no Segmented Download truncate listener to unregister");
	return MSM_DEVICEMAN_STATUS_ERROR;
    }
    return MSM_DEVICEMAN_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::UpdateMediaSelectionObject(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE mso_handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::UpdateMediaSelectionObject");

    MS_REQUEST req;

    MS_MIL_DBG_2("-MS_API_MSO- hMC=0x%x mso_handle=%d",
		    h_media_connection,
		    mso_handle);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_UPDATE_MSO;
    req.h_media_connection = h_media_connection;
    req.u.update_mso.mso_handle = mso_handle;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_DEVICEMAN_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t       speed)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::SetSpeed");
    MS_REQUEST req;

    MS_MIL_DBG_2("-MS_API- hMC=0x%x speed=%d",
		    h_media_connection,
		    speed);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_SET_SPEED;
    req.h_media_connection = h_media_connection;
    req.u.set_speed.speed = speed;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_SP_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::GetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::GetSpeed");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- hMC=0x%x",
		    h_media_connection);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_GET_SPEED;
    req.h_media_connection = h_media_connection;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_SP_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MS_SP_REF_POINT     reference_point,
    xint64_t             offset_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::SetPosition");
    MS_REQUEST req;

    MS_MIL_DBG_4("-MS_API- hMC=0x%x reference_point=%s "
		    "offset_in_milli=(%d,%d)",
		    h_media_connection,
		    ReferencePointToString(reference_point),
		    xint64_t_high(&offset_in_milli),
		    xint64_t_low(&offset_in_milli));

    if ((reference_point <= MS_SP_REF_POINT_INVALID)||
	(reference_point >= MS_SP_REF_POINT_LAST))
    {
	return MSM_SP_STATUS_ERROR;
    }
    else
    {
	/* bulid request and send it to the reactor thread */
	req.type = E_MS_REQ_TYPE_SET_POSITION;
	req.h_media_connection = h_media_connection;
	req.u.set_position.reference_point = reference_point;
	req.u.set_position.offset_in_milli = offset_in_milli;
	EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

	return MSM_SP_STATUS_OK;
    }
}


/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::GetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::GetPosition");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- hMC=0x%x", h_media_connection);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_GET_POSITION;
    req.h_media_connection = h_media_connection;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_SP_STATUS_OK;
}


SYSTEM_STATUS MS_FUSION::GetDuration(MCM_MEDIACONN_HANDLE h_media_connection)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::GetDuration");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- hMC=0x%x", h_media_connection);

    MS_ASSERT(MS_FUSION::DurationListener != NULL);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_GET_DURATION;
    req.h_media_connection = h_media_connection;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_SP_STATUS_OK;

}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::AdvaceFrames(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t              num_frames)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::AdvaceFrames");
    MS_REQUEST req;

    XDEBUG_TRACE1_2("-MS_API- hMC=0x%x num_frames=%d",
		    h_media_connection,
		    num_frames);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_ADVANCE_FRAMES;
    req.h_media_connection = h_media_connection;
    req.u.advance_frames.num_frames = num_frames;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_SP_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::CreateMonitor(
    MCM_MEDIACONN_HANDLE          h_media_connection,
    MS_SP_MONITOR_EVENT_LISTENER  callback,
    MS_SP_MONITOR                *p_monitor,
    uint32_t                  	  user_data,
    uint32_t                  	 *p_monitor_id)
{
    return MSM_SP_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::StartMonitor(
    uint32_t             monitor_id)
{
    return MSM_SP_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::StopMonitor(
    uint32_t             monitor_id)
{
    return MSM_SP_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::DestroyMonitor(
    uint32_t             monitor_id)
{
    return MSM_SP_STATUS_NOT_IMPLEMENTED;
}


/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::RegisterSpeedListener(
    MS_SP_SPEED_LISTENER speed_listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterSpeedListener");

    XDEBUG_TRACE1_1("-MS_API- func = %p", speed_listener);

    if (SpeedListener == NULL)
    {
	XDEBUG_TRACE2_0("Registered speed listener");
	SpeedListener = speed_listener;
    }
    else
    {
	MS_ASSERT_ZERO("There already is a registered speed listener");
	return MSM_SP_STATUS_ERROR;
    }
   return MSM_SP_STATUS_OK;
}

#ifdef ENABLE_TRANSCODING
/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::RegisterTranscodeOutputTimingHandler(
	MCM_MEDIACONN_HANDLE hMC,
	MSM_TIMING_NOTIFY_FUNC pfn_transcode_timing)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterTranscodeOutputTimingHandler");
    MS_REQUEST req;
    XDEBUG_TRACE1_2("-MS_API- hMC = %d, func = %p", hMC, pfn_transcode_timing);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER;
    req.h_media_connection = hMC;
    req.u.register_transcoder_output_timing_handler.listener_func = (void *)pfn_transcode_timing;


    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));


    return MSM_TRANSCODING_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::UnregisterTranscodeOutputTimingHandler(MCM_MEDIACONN_HANDLE hMC)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::UnregisterTranscodeOutputTimingHandler");
    MS_REQUEST req;
    XDEBUG_TRACE1_1("-MS_API- hMC = %d", hMC);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_UNREGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER;
    req.h_media_connection = hMC;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_TRANSCODING_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::GetNextDRMSubLicense(
	MCM_MEDIACONN_HANDLE			h_media_connection,
	MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC  pfn_next_sublicense)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::GetNextDRMSubLicense");

    MS_REQUEST req;
    XDEBUG_TRACE1_1("-MS_API- hMC = %d", h_media_connection);

    /* build request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_GET_NEXT_DRM_SUBLICENSE;
    req.h_media_connection = h_media_connection;
    req.u.next_drm_sublicense.listener_func = (void *)pfn_next_sublicense;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_TRANSCODING_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SetTranscoderSourceGrowingStatus(
    MCM_MEDIACONN_HANDLE hMC,
    bool is_growing)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::SetTranscoderSourceGrowingStatus");
    MS_REQUEST req;
    XDEBUG_TRACE1_2("-MS_API- hMC = %d, is_growing = %d", hMC, is_growing ? 1 : 0);

    /* build request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_SET_TRANSCODER_SOURCE_GROWING_STATUS;
    req.h_media_connection = hMC;
    req.u.set_transcoder_source_growing_status.is_growing = is_growing;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_TRANSCODING_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::UpdateAppInfo(
    MCM_MEDIACONN_HANDLE hMC,
    MS_APP_INFO*  p_AppInfo)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateAppInfo");
    MS_REQUEST req;
    XDEBUG_TRACE1_1("-MS_API- hMC = %d", hMC);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_UPDATE_APP_INFO;
    req.h_media_connection = hMC;
    req.u.update_app_info.app_info = *p_AppInfo;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_TRANSCODING_STATUS_OK;
}
#endif /*ENABLE_TRANSCODING*/

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::UnregisterSpeedListener(
    MS_SP_SPEED_LISTENER speed_listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::UnregisterSpeedListener");

    XDEBUG_TRACE1_1("-MS_API- func = %p", speed_listener);

    if (SpeedListener != NULL)
    {
	XDEBUG_TRACE2_0("Unregistered speed listener");
	SpeedListener = NULL;
    }
    else
    {
	MS_ASSERT_ZERO("There is no speed listener registered");
	return MSM_SP_STATUS_ERROR;
    }

    return MSM_SP_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::RegisterPositionListener(
    MS_SP_POSITION_LISTENER position_listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterPositionListener");

    XDEBUG_TRACE1_1("-MS_API- func = %p", position_listener);
    if (PositionListener == NULL)
    {
	XDEBUG_TRACE2_0("Registered position listener");
	PositionListener = position_listener;
    }
    else
    {
	MS_ASSERT_ZERO("There already is a registered position listener");
	return MSM_SP_STATUS_ERROR;
    }
    return MSM_SP_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::UnregisterPositionListener(
    MS_SP_POSITION_LISTENER position_listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::UnregisterPositionListener");

    XDEBUG_TRACE1_1("-MS_API- func = %p", position_listener);
    if (PositionListener != NULL)
    {
	XDEBUG_TRACE2_0("Unregistered position listener");
	PositionListener = NULL;
    }
    else
    {
	MS_ASSERT_ZERO("There is no position listener registered");
	return MSM_SP_STATUS_ERROR;
    }

    return MSM_SP_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::RegisterDurationListener(
    MS_SP_DURATION_LISTENER duration_listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SP_RegisterDurationListener");
    XDEBUG_TRACE1_1("-MS_API- func = %p", duration_listener);
    if (DurationListener == NULL)
    {
	XDEBUG_TRACE2_0("Registered duration listener");
	DurationListener = duration_listener;
    }
    else
    {
	MS_ASSERT_ZERO("There already is a registered duration listener");
	return MSM_SP_STATUS_ERROR;
    }
    return MSM_SP_STATUS_OK;
}
SYSTEM_STATUS MS_FUSION::UnregisterDurationListener(
    MS_SP_DURATION_LISTENER duration_listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SP_UnregisterDurationListener");
    XDEBUG_TRACE1_1("-MS_API- func = %p", duration_listener);
    if (DurationListener != NULL)
    {
	XDEBUG_TRACE2_0("Unregistered duration listener");
	DurationListener = NULL;
    }
    else
    {
	MS_ASSERT_ZERO("There is no duration listener registered");
	return MSM_SP_STATUS_ERROR;
    }
    return MSM_SP_STATUS_OK;
}
SYSTEM_STATUS MS_FUSION::RegisterFramesAdvancedListener(
    MS_SP_FRAMES_ADVANCED_LISTENER frames_advanced_listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::RegisterFramesAdvancedListener");

    XDEBUG_TRACE1_1("-MS_API- func = %p", frames_advanced_listener);

    if (FramesAdvancedListener == NULL)
    {
	XDEBUG_TRACE2_0("Registered frames advanced listener");
	FramesAdvancedListener = frames_advanced_listener;
    }
    else
    {
	MS_ASSERT_ZERO("There already is a registered frames advanced listener");
	return MSM_SP_STATUS_ERROR;
    }
    return MSM_SP_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::UnregisterFramesAdvancedListener(
    MS_SP_FRAMES_ADVANCED_LISTENER frames_advanced_listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::UnregisterFramesAdvancedListener");

    XDEBUG_TRACE1_1("-MS_API- func = %p", frames_advanced_listener);

    if (FramesAdvancedListener == frames_advanced_listener)
    {
	XDEBUG_TRACE2_0("Unregistered frames advanced listener");
	FramesAdvancedListener = NULL;
    }
    else if (FramesAdvancedListener == NULL)
    {
	MS_ASSERT_ZERO("There is no frames advanced listener registered");
	return MSM_SP_STATUS_ERROR;
    }
    else
    {
	MS_ASSERT_ZERO("There is a different frames advanced listener registered");
	return MSM_SP_STATUS_ERROR;
    }
    return MSM_SP_STATUS_OK;
}

/*===========================================================================*/
void MS_FUSION::NfyFatalError(_in_ MS_STATUS   status,
			      _in_ const char *explanation)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_ERROR_NfyFatalError");

    MS_ASSERT_ZERO("Fatal error in MediaStreamer");
}
#ifdef ENABLE_DYNAMIC
/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_SwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon,
					MSM_SPLICER_SWITCH_DEFINITION *p_switch_point_def)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_SwitchPointDef");
	MS_REQUEST req;

	XDEBUG_TRACE1_1("-MS_API- h_media_connection=%d",
			main_asset_mcon);

	/* bulid request and send it to the reactor thread */
	req.type = E_MS_REQ_TYPE_SWITCH_DEF;
	req.h_media_connection = main_asset_mcon;
	req.u.switch_point_def.switch_point_def = *p_switch_point_def;

	EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

	return MSM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_IsSwitchPointDefTooLate(MCM_MEDIACONN_HANDLE             main_asset_mcon,
							 uint32_t                         from_playlist_entry_id,
							 uint32_t                         to_playlist_entry_id,
							 MSM_SHREC_POSITION_MSEC          shrec_msec_position,
							 MSM_SHREC_POSITION_PACKET_NUM    shrec_packet_number,
							 MSM_SPLICER_IS_TOO_LATE_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER_IsSwitchPointDefTooLate");
    MS_REQUEST req;

    XDEBUG_TRACE1_6("-MS_API- h_media_connection=%d,from_playlist_entry_id=%lu,to_playlist_entry_id=%lu,shrec_msec_position=%ll,shrec_packet_number=%ll,callback=%p",
		    main_asset_mcon,
		    from_playlist_entry_id,
		    to_playlist_entry_id,
		    shrec_msec_position,
		    shrec_packet_number,
		    callback);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_IS_SWITCH_POINT_DEF_TOO_LATE;
    req.h_media_connection = main_asset_mcon;
    req.u.is_switch_point_def_too_late.from_playlist_entry_id = from_playlist_entry_id;
    req.u.is_switch_point_def_too_late.to_playlist_entry_id   = to_playlist_entry_id;
    req.u.is_switch_point_def_too_late.shrec_msec_position    = shrec_msec_position;
    req.u.is_switch_point_def_too_late.shrec_packet_number    = shrec_packet_number;
    req.u.is_switch_point_def_too_late.callback               = callback;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_STATUS_OK;


}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_CancelSwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon,
						      uint32_t             from_playlist_entry_id,
						      uint32_t             to_playlist_entry_id)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_CancelSwitchPointDef");
    MS_REQUEST req;

    XDEBUG_TRACE1_3("-MS_API- h_media_connection=%d,from_playlist_entry_id=%lu,to_playlist_entry_id=%lu",
		    main_asset_mcon,
		    from_playlist_entry_id,
		    to_playlist_entry_id);

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_CANCEL_SWITCH_DEF;
    req.h_media_connection = main_asset_mcon;
    req.u.cancel_switch_point_def.from_playlist_entry_id = from_playlist_entry_id;
    req.u.cancel_switch_point_def.to_playlist_entry_id = to_playlist_entry_id;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_Halt(MCM_MEDIACONN_HANDLE main_asset_mcon,
				      MSM_SPLICER_HALT_CALLBACK halt_callback,
				      const void *p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_Halt");
    MS_REQUEST req;

    XDEBUG_TRACE1_3("-MS_API- h_media_connection=%d,halt_callback=0x%x,p_private_data=0x%x",
		    main_asset_mcon,
		    halt_callback,
		    p_private_data);

    memset((void*)&req, 0, sizeof(req));
    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_HALT;
    req.h_media_connection = main_asset_mcon;
    req.u.halt.halt_callback = halt_callback;
    req.u.halt.p_private_data = p_private_data;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_Resume(MCM_MEDIACONN_HANDLE main_asset_mcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_Resume");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_API- h_media_connection=%d",
		    main_asset_mcon);

    memset((void*)&req, 0, sizeof(req));
    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_RESUME;
    req.h_media_connection = main_asset_mcon;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_SubstitutionReset(MCM_MEDIACONN_HANDLE main_asset_mcon)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_SubstitutionReset");
	MS_REQUEST req;

	XDEBUG_TRACE1_1("-MS_API- h_media_connection=%d",
			        main_asset_mcon);

	/* bulid request and send it to the reactor thread */
	req.type = E_MS_REQ_TYPE_SUBSTITUTION_RESET;
	req.h_media_connection = main_asset_mcon;
	EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

	return MSM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_Init(void)
{
	return MSM_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_Term(void)
{
	return MSM_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS MS_FUSION::SPLICER_RegisterEventListener(MSM_SPLICER_EVENT_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_RegisterEventListener");

    XDEBUG_TRACE1_1("-MS_API- func=%p" , listener);

    if (SplicerEventsListener == NULL)
    {
	XDEBUG_TRACE2_0("Registered activity response listener");
	SplicerEventsListener = listener;
    }
    else
    {
	MS_ASSERT_ZERO("There already is a registered activity response listener");
	return MSM_DEVICEMAN_STATUS_ERROR;
    }
    return MSM_DEVICEMAN_STATUS_OK;
}

SYSTEM_STATUS MS_FUSION::SPLICER_SetStartLiveInSubstitionParameters(MCM_MEDIACONN_HANDLE     main_asset_mcon,
								    uint32_t                 starting_subst_entry_id,
								    XBOOL                    is_start_subst_offset_valid,
								    MSM_SHREC_POSITION_MSEC  shrec_msec_position)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_SetStartLiveInSubstitionParameters");
    MS_REQUEST req;

    XDEBUG_TRACE1_4("-MS_API- h_media_connection=%d, starting_entry_id=%d, is_offset_valid=%d,shrec_msec_pos=%ll",
		    main_asset_mcon,
		    starting_subst_entry_id,
		    is_start_subst_offset_valid,
		    shrec_msec_position);

    memset((void*)&req, 0, sizeof(req));
    /* bulid request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS;
    req.h_media_connection = main_asset_mcon;
    req.u.set_start_live_params.starting_subst_entry_id = starting_subst_entry_id;
    req.u.set_start_live_params.is_start_subst_offset_valid = is_start_subst_offset_valid;
    xint64_t_to_XI64(&shrec_msec_position,&req.u.set_start_live_params.shrec_msec_position);

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_STATUS_OK;
}
#endif
/* ************************* Private functions ******************************* */

/*---------------------------------------------------------------------------*/
void MS_FUSION::FinalizeInit()
/*!<
  \Description: This function should be called in the end of the init actions
   to perform actions that should be dome only after all of the init actions are done
  \Parameters:
  \- nfy_data  :  data specific for each request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FinalizeInit");

    /* Watchdog should be started after all initialization including external ones were made..*/
    WATCHDOG::Run();

#ifdef MS_ENABLE_DRM_WITH_GPDMA
/* including calls to CDI server so want to be only after the watchdog is active */
    DRM_GPDMA_CLIENT::Init();
#endif

#if defined(MS_ENABLE_DRM)|| defined(DRM_MS_PLAYREADY)
/* including calls to CDI server so want to be only after the watchdog is active */
    CMDManager::Init();
#endif


#if defined (MS_STREAM_EXPORT_FUSION) || defined (MS_STREAM_IMPORT_FUSION)
    NET_MANAGER_Init();

#endif /* MS_STREAM_EXPORT_FUSION || MS_STREAM_IMPORT_FUSION*/
#ifdef MS_STREAM_EXPORT_FUSION

    MS_EXPORT_Init();

#ifdef  MS_STREAM_EXPORT_SIM

    SP_SIM_SERVER_Init();

#endif
#endif /* MS_STREAM_EXPORT_FUSION */
#ifdef MS_STREAM_IMPORT_FUSION
    MS_IMPORT_Init();

#endif /* MS_STREAM_IMPORT_FUSION */

#ifdef ENABLE_IPTV_LIVE
    MDMRegistration::Init();
#endif /* ENABLE_IPTV_LIVE */
#ifdef ENABLE_STREAM_TO_NETWORK
    NET_REQUESTS_MGR::Init();
#endif

    /* terminate configuration manager */
    XDEBUG_TRACE1_0("Close config manager. "
		    "CFG shouldn't be used after that point!");
    CONFIG_MGR_Term();
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::FusionAPIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: This function runs on the event_mgr callback, and passes user
  requests down to the items.
  \Parameters:
  \- nfy_data  :  data specific for each request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FusionAPIEventMgrCallback");
    MS_REQUEST  *p_req = NULL;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(MS_REQUEST));

    p_req = (MS_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_req->type >= E_MS_REQ_TYPE_INVALID) &&
	      (p_req->type <= E_MS_REQ_TYPE_LAST));

    switch (p_req->type)
    {
        case E_MS_REQ_TYPE_OPEN:
	    HandleOpen(p_req->h_media_connection,
		       p_req->h_replace_mcon,
		       p_req->u.open.mc_type,
		       p_req->u.open.p_associated_client_request,
		       p_req->u.open.encryption_type,
		       &(p_req->u.open.item_param)/*,
		       &(p_req->ms_media_connection_pbag)*/);
	    break;
	case E_MS_REQ_TYPE_PREPARE:
	    HandlePrepare(p_req->h_media_connection,
			  p_req->u.prepare.activity,
			  p_req->u.prepare.item_param
			  /*,
			  &(p_req->ms_media_connection_pbag)*/);
	    break;

    case E_MS_REQ_ITEM_CONFIG_COMPONENT:
        HandleItemConfigComponent(p_req->h_media_connection,
            p_req->u.item_config_component.operation,
            p_req->u.item_config_component.component,
            p_req->u.item_config_component.pid,
            p_req->u.item_config_component.enc_type);
        break;

    case E_MS_REQ_ITEM_CONTROL_COMPONENT:
        HandleItemControlComponent(p_req->h_media_connection,
            p_req->u.item_control_component.is_enabled,
            p_req->u.item_control_component.component);
        break;

	case E_MS_REQ_TYPE_RUN:
	    HandleRun(p_req->h_media_connection/*,
		      &(p_req->ms_media_connection_pbag)*/);
	    break;

        case E_MS_REQ_TYPE_STOP:
	    HandleStop(p_req->h_media_connection);
	    break;

        case E_MS_REQ_TYPE_FREE:
	    HandleFree(p_req->h_media_connection,
		       p_req->u.free.activity);
	    break;

        case E_MS_REQ_TYPE_CLOSE:
	    HandleClose(p_req->h_media_connection);
	    break;

        case E_MS_REQ_TYPE_TRUNCATE_SEGMENTED_DOWNLOAD:
	    HandleTruncateSegmentedDownload(p_req->h_media_connection,
					    p_req->u.truncate_segmented_download.truncate_type);
	    break;

        case E_MS_REQ_TYPE_UPDATE_MSO:
	    HandleUpdateMSO(p_req->h_media_connection,
			    p_req->u.update_mso.mso_handle);
	    break;

	case E_MS_REQ_TYPE_SET_SPEED:
	    HandleSetSpeed(p_req->h_media_connection,
			   p_req->u.set_speed.speed);
	    break;

	case E_MS_REQ_TYPE_GET_SPEED:
	    HandleGetSpeed(p_req->h_media_connection);
	    break;

	case E_MS_REQ_TYPE_SET_POSITION:
	    HandleSetPosition(p_req->h_media_connection,
			      p_req->u.set_position.reference_point,
			      p_req->u.set_position.offset_in_milli);
	    break;

	case E_MS_REQ_TYPE_GET_POSITION:
	    HandleGetPosition(p_req->h_media_connection);
	    break;

	case E_MS_REQ_TYPE_GET_DURATION:
	    HandleGetDuration(p_req->h_media_connection);
	    break;
	case E_MS_REQ_TYPE_ADVANCE_FRAMES:
	    HandleAdvanceFrames(p_req->h_media_connection,
				p_req->u.advance_frames.num_frames);
	    break;

	case E_MS_REQ_TYPE_VERTICAL_HTTP_GET:
#ifdef ENABLE_STREAM_TO_NETWORK
	    HandleVerticalHttpRequestCallback(&p_req->u.http_get_request.socket_fd,
					      &p_req->u.http_get_request.http_server_conn);
	    break;
#endif /* ENABLE_STREAM_TO_NETWORK */
	case E_MS_REQ_TYPE_HORIZONTAL_HTTP_GET:
#ifdef ENABLE_STREAM_TO_NETWORK
	    HandleHorizontalHttpRequestCallback(&p_req->u.http_get_request.socket_fd,
						 &p_req->u.http_get_request.http_server_conn);
	    break;
#endif /* ENABLE_STREAM_TO_NETWORK */
	case E_MS_REQ_TYPE_HTTP_REQ_STATUS:
#ifdef ENABLE_STREAM_TO_NETWORK
	    HandleHttpReqStatus(p_req->u.http_req_status);
	    break;
#endif
	case E_MS_REQ_TYPE_SP_PLAY_INFO:
#ifdef MS_STREAM_IMPORT_FUSION
	    HandleUpdateSpPlayInfo(p_req->h_media_connection,
				   &p_req->u.sp_play_info.stream_offset,
				   p_req->u.sp_play_info.vfile_locator);
#endif
	    break;
	case E_MS_REQ_TYPE_SWITCH_DEF:
#ifdef ENABLE_DYNAMIC
		HandleSwitchPointDef(p_req->h_media_connection,
				     &(p_req->u.switch_point_def.switch_point_def));
#endif
		break;

		case E_MS_REQ_TYPE_CANCEL_SWITCH_DEF:
#ifdef ENABLE_DYNAMIC
	    HandleCancelSwitchPointDef(p_req->h_media_connection,
				       p_req->u.cancel_switch_point_def.from_playlist_entry_id,
				       p_req->u.cancel_switch_point_def.to_playlist_entry_id);
#endif
	    break ;
	case E_MS_REQ_TYPE_HALT:
#ifdef ENABLE_DYNAMIC
	    HandleHalt(p_req->h_media_connection,
		       p_req->u.halt.halt_callback,
		       &p_req->u.halt.item_params,
		       p_req->u.halt.p_private_data);
#endif
	    break ;
	case E_MS_REQ_TYPE_RESUME:
#ifdef ENABLE_DYNAMIC
	    HandleResume(p_req->h_media_connection,
			 &p_req->u.resume.item_params);
#endif
	    break ;
	case E_MS_REQ_TYPE_SUBSTITUTION_RESET:
#ifdef ENABLE_DYNAMIC
	    HandleSubstitutionReset(p_req->h_media_connection);
#endif
	    break ;
	case E_MS_REQ_TYPE_IS_SWITCH_POINT_DEF_TOO_LATE:
#ifdef ENABLE_DYNAMIC
	    HandleIsSwitchPointDefTooLate(p_req->h_media_connection,
					  p_req->u.is_switch_point_def_too_late.from_playlist_entry_id,
					  p_req->u.is_switch_point_def_too_late.to_playlist_entry_id,
					  p_req->u.is_switch_point_def_too_late.shrec_msec_position,
					  p_req->u.is_switch_point_def_too_late.shrec_packet_number,
					  p_req->u.is_switch_point_def_too_late.callback);
#endif
	    break;
	case E_MS_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS:
#ifdef ENABLE_DYNAMIC
	    HandleSetStartLiveInSubstParams(p_req->h_media_connection,
					    p_req->u.set_start_live_params.starting_subst_entry_id,
					    p_req->u.set_start_live_params.is_start_subst_offset_valid,
					    p_req->u.set_start_live_params.shrec_msec_position);
#endif
	    break ;
        case E_MS_REQ_TYPE_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER:
#ifdef ENABLE_TRANSCODING
            HandleRegisterTranscoderOutputTimingHandler(p_req->h_media_connection,
                                                        p_req->u.register_transcoder_output_timing_handler.listener_func);
#endif
            break;
        case E_MS_REQ_TYPE_UNREGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER:
#ifdef ENABLE_TRANSCODING
            HandleUnregisterTranscoderOutputTimingHandler(p_req->h_media_connection);
#endif
            break;
        case E_MS_REQ_TYPE_GET_NEXT_DRM_SUBLICENSE:
#ifdef ENABLE_TRANSCODING
            HandleGetNextDRMSubLicense(p_req->h_media_connection,
                                       p_req->u.next_drm_sublicense.listener_func);
#endif
            break;
        case E_MS_REQ_TYPE_UPDATE_APP_INFO:
#ifdef ENABLE_TRANSCODING
            HandleUpdateAppInfo(p_req->h_media_connection,
                                &p_req->u.update_app_info.app_info);
#endif
            break;

        case E_MS_REQ_TYPE_UPDATE_HSS_PROXY_INFO:
#ifdef ENABLE_SMOOTH_STREAMING
            HandleUpdateHSSProxyInfo(&p_req->u.update_hss_proxy_info.hss_proxy_info);
#endif
            break;
        case E_MS_REQ_TYPE_SET_TRANSCODER_SOURCE_GROWING_STATUS:
#ifdef ENABLE_TRANSCODING
            HandleSetTranscoderSourceGrowingStatus(p_req->h_media_connection,
                                                   p_req->u.set_transcoder_source_growing_status.is_growing);
#endif
            break;
	case E_MS_REQ_TYPE_INVALID:
	case E_MS_REQ_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid request");
	    break;
    }
}

/**
 * @brief update the params bag from input to the internal MS request
 *
 * @param p_ms_media_connection_pbag pointer to input params bag
 * @param p_req out param - the request after updating the param bag
 *
 * @temporal synchronous, immediate
 */
 #if 0
void MS_FUSION::CheckCloneConnParamsBag(const MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag,
				     MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_clone_bag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckCloneConnParamsBag");

    if (p_ms_media_connection_pbag != MSM_PARAMS_BAG_CONN_PARAMS_NULL_HANDLE)
    {
	MS_ASSERT(p_ms_media_connection_pbag->params_bit_mask <
		  MSM_PARAMS_BAG_CONN_PARAM_TYPE_LAST);

	p_clone_bag->params_bit_mask =
	    p_ms_media_connection_pbag->params_bit_mask;
	p_clone_bag->record_open_type =
	    p_ms_media_connection_pbag->record_open_type;
    }
    else
    {
	/* if given NULL param bag, use defaults */
	p_clone_bag->params_bit_mask =
	    (uint32_t)MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;
	p_clone_bag->record_open_type =
	    MSM_PARAMS_BAG_RECORD_OPEN_TYPE_UNDEFINED;
    }

    return;
}
#endif
/**
 * @brief
 * @pre item should be created
 *
 * @param p_item
 * @param p_ms_media_connection_pbag
 *
 * @temporal synchronous, immediate
 */
 #if 0
void MS_FUSION::HandleParseConnParamsBagToItem(
    ITEM *p_item,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleParseConnParamsBagToItem");

    ITEM_PARAMS params;
    SESSION *p_session = NULL;

    /* if params bag defined and the params bitmask is not NONE -
       need to update the parameters to item */
    if ((p_ms_media_connection_pbag != MSM_PARAMS_BAG_CONN_PARAMS_NULL_HANDLE) &&
	(p_ms_media_connection_pbag->params_bit_mask !=
	 (uint32_t)MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE))
    {
	/* create the param bag */
	memset(&params, 0, sizeof(params));

	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_IPTV_RECORD:
		/* parse pbag for record params */
		ParseRecordConnParamsBag(&params,
					 p_ms_media_connection_pbag);
		break;
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
		MS_ASSERT_ZERO("Media connection type is not supported");
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid Media connection type");
		break;
	}

	/* pass to item to keep, if anything changed */
	if (params.params_bit_mask != 0)
	{
	    if((p_item->GetXconType() == MS_XCON_TYPE_IPTV_RECORD) ||
	       (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_RECORD))
	    {
		p_session = SESSION_MGR::GetSessionByXcon(p_item->GetXconnection());
		MS_ASSERT(p_session != NULL);
		p_session->UpdateParams(p_item->GetXconnection(), &params);
	    }
	    else
	    {
		p_item->UpdateParams(&params);
	    }
	}
    }

    return;
}

/**
 * @brief parse record params bag to item paramt
 * @pre item should be created and should be of record type.
 *
 * @param p_item_params pointer to item
 * @param p_ms_media_connection_pbag pointer to parameter bag
 *
 * @temporal synchronous, immediate
 */
void MS_FUSION::ParseRecordConnParamsBag(ITEM_PARAMS *p_item_params,
				      MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseRecordConnParamsBag");

    /* Set the open mode of record file: new / append, according to input params */
    if ((p_ms_media_connection_pbag->params_bit_mask &
	 (uint32_t)MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE) != 0)
    {
	switch(p_ms_media_connection_pbag->record_open_type)
	{
	    case MSM_PARAMS_BAG_RECORD_OPEN_TYPE_NEW:
		p_item_params->dest.file_dest.append_to_file = XFALSE;
		/* open_new_file variable is introduce to handle BDL recording file open mode,it should not be append and truncate*/
		p_item_params->dest.file_dest.open_new_file = XTRUE;
		p_item_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NEW_FILE;
		break;
	    case MSM_PARAMS_BAG_RECORD_OPEN_TYPE_APPEND:
	    case MSM_PARAMS_BAG_RECORD_OPEN_TYPE_AFTER_EXCEPTION:
		p_item_params->dest.file_dest.append_to_file = XTRUE;
		p_item_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_APPEND_FILE;
		p_item_params->dest.file_dest.open_new_file = XFALSE;
		p_item_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NEW_FILE;
		break;
	    case MSM_PARAMS_BAG_RECORD_OPEN_TYPE_UNDEFINED:
		XDEBUG_WARN1_0("open type undefined is valid only for BDL");
		p_item_params->dest.file_dest.append_to_file = XFALSE;
		p_item_params->dest.file_dest.open_new_file = XFALSE;
		break ;
	    case MSM_PARAMS_BAG_RECORD_OPEN_TYPE_LAST:
		XDEBUG_ASSERT_ZERO("OPEN_TYPE_LAST is not a valid open type");
		break;
	}
    }
    else /* append and new file values was not set by the user */
    {
		p_item_params->dest.file_dest.append_to_file = XFALSE;
		p_item_params->dest.file_dest.open_new_file = XFALSE;
    }
    return;
}
#endif

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleOpen(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MCM_MEDIACONN_HANDLE h_replace_mcon,
    MCM_MEDIACONN_TYPE mc_type,
    NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY *p_associated_client_request,
    MS_CONNECTION_ENCRYPTION_TYPE           encryption_type,
    ITEM_PARAMS *p_params/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
/*!<
  \Description: Handle MS_FUSION::Open on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mc_type : Media Connection type
  \- source_locator : The media source information for this media locator.
  \- destination_locator The media source information for this media locator.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpen");

    MS_STATUS     ms_status = MS_STATUS_OK;
    ITEM         *p_item    = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_XCON_TYPE  xcon_type = MS_XCON_TYPE_INVALID;

    if (p_item != NULL)
    {
	MS_ASSERT_ZERO("item with that xcon already exists");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

#ifdef ENABLE_SMOOTH_STREAMING
    p_params->net_descriptors.hss_proxy_info = HSSProxyInfo;
#endif

    switch (mc_type)
    {
	case MCM_MEDIACONN_TYPE_PLAYBACK:
	    xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK ;
	    break;

	case MCM_MEDIACONN_TYPE_RECORDING:
	    xcon_type = MS_XCON_TYPE_LOCAL_RECORD ;
	    break;
#ifdef ENABLE_BDL
	case MCM_MEDIACONN_TYPE_BDL_RECORDING:
	    xcon_type = MS_XCON_TYPE_LOCAL_BDL_RECORD;
	    break;
#endif /* ENABLE_BDL */

#ifdef ENABLE_STREAM_TO_NETWORK
	case MCM_MEDIACONN_TYPE_PLAY_TO_HTTP:
	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_PLAY_TO_HTTP");
#ifdef FUSION_LEGACY_SUPPORTED
            if (MS_CONNECTION_ENCRYPTION_TYPE_CA == encryption_type)
            {
	        xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
            }
            else
#endif
            {
	        xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
            }
	    break;
	case MCM_MEDIACONN_TYPE_LIVE_TO_HTTP:
	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_LIVE_TO_HTTP");
	    xcon_type = MS_XCON_TYPE_LIVE_TO_NET;
	    break;
	case MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP:
	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP");
	    xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    break;
#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_STREAM_FROM_NETWORK
	case MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP:
	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP");
	    xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
	    break;
#endif /* ENABLE_STREAM_FROM_NETWORK */
#ifdef ENABLE_UDP_CLIENT
	case MCM_MEDIACONN_TYPE_MP2TS_IP_CAPTURE:
	    XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_MP2TS_IP_CAPTURE");
	    xcon_type = MS_XCON_TYPE_UDP_CLIENT;
	    break;
#endif /* ENABLE_UDP_CLIENT */

#ifdef ENABLE_IPTV_LIVE
        case MCM_MEDIACONN_TYPE_IPTV_LIVE:
            XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_IPTV_LIVE");
            xcon_type = MS_XCON_TYPE_IPTV_LIVE;
            break;
	case MCM_MEDIACONN_TYPE_IPTV_RECORDING:
            XDEBUG_TRACE1_0("In case MCM_MEDIACONN_TYPE_IPTV_RECORDING");
            xcon_type = MS_XCON_TYPE_IPTV_RECORD;
            break;
#endif /* ENABLE_IPTV_LIVE */

	case MCM_MEDIACONN_TYPE_IP_VODPLAYBACK:
	    /* client vod has temporarily been removed from Fusion see CQ: */
	    MS_ASSERT_ZERO("Client VOD is not supported in Fusion");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_IMPLEMENTED);
#ifdef NOT_DEFINED
	    xcon_type = MS_XCON_TYPE_CLIENT_VOD;
#endif
	    break;

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	case MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE:
	    xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
	    break;
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
#ifdef ENABLE_ABR
	case MCM_MEDIACONN_TYPE_OTT_ABR_LIVE:
 	    xcon_type = MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE;
	    break;
        case MCM_MEDIACONN_TYPE_OTT_ABR_VOD:
 	    xcon_type = MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD;
	    break;
        case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD:
 	    xcon_type = MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD;
	    break;
	case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    xcon_type = MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE;
            break;
	case MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD:
	    xcon_type = MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD;
	    break ;
#endif

#ifdef MS_STREAM_EXPORT_FUSION
	case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP:
	    /* playing local smooth streaming asset behave on the server side like export streaming */
	    XDEBUG_TRACE1_0("converting 'MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP' to 'MS_XCON_TYPE_SERVER_EXPORT'");
	    /********  NO NEED FOR 'break;' HERE!!! *******/
	case MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP:

                         xcon_type = MS_XCON_TYPE_SERVER_EXPORT;

	    /* Add entry in ms_export for this connection */

        MS_ASSERT(p_params->params_bit_mask | (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS);
        MS_ASSERT(p_params->net_descriptors.net_params_bit_mask | (uint32_t)E_ITEM_NET_PARAM_TYPE_DESTINATION_IP);
        MS_ASSERT(p_params->net_descriptors.net_params_bit_mask | (uint32_t)E_ITEM_NET_PARAM_TYPE_SOURCE_URL);

	    ms_status = MS_EXPORT_AddConnEntry(h_media_connection,
					       p_params->net_descriptors.destination_ip,
					       p_params->net_descriptors.source_url);

	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    break;

#endif

#ifdef MS_STREAM_IMPORT_FUSION
	case MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP:

        xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;

	    /* Add entry in ms_import for this connection */
	    ms_status = MS_IMPORT_AddConnEntry(h_media_connection,
					       p_params->net_descriptors.cm_connection,
					       p_params->source.path_source.p_path);

	    MS_XERR_AB(ms_status == MS_STATUS_OK);
                      break ;
#endif
#ifdef ENABLE_DYNAMIC
	case MCM_MEDIACONN_TYPE_LIVEVIEWING:
	case MCM_MEDIACONN_TYPE_SUBSTITUTION:
	    break;
#endif
	default:
	    MS_ASSERT_ZERO("Media connection type is not supported");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }
#if 0
    if (MS_XCON_TYPE_LIVE_TO_NET == xcon_type)
    {
	ms_status = MS_FUSION_LIVE_TO_NET::HandleOpen(h_media_connection,
						      h_replace_mcon,
						      xcon_type,
						      encryption_type,
						      p_associated_client_request,
						      p_params,
						      p_ms_media_connection_pbag);
	XERR_GO(MS_STATUS_OK == ms_status);
    }
    /*we need to share dnd use session */
    else

#endif
		if ((MS_XCON_TYPE_LOCAL_RECORD == xcon_type) 	||
	(MS_XCON_TYPE_IPTV_RECORD  == xcon_type) 	||
	(MS_XCON_TYPE_IPTV_LIVE    == xcon_type))
    {
	CreateItemInSession(xcon_type,
			    encryption_type,
			    h_media_connection,
			    p_params);
    }
#ifdef ENABLE_DYNAMIC
    else if((MCM_MEDIACONN_TYPE_LIVEVIEWING != mc_type)
	    &&(MCM_MEDIACONN_TYPE_PLAYBACK != mc_type)
	    &&(MCM_MEDIACONN_TYPE_SUBSTITUTION != mc_type))
    {
	/* allocate new item */
	ms_status = ITEM_MGR::NewItem(&p_item);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	new(p_item) ITEM(
	    h_media_connection,
	    xcon_type,
	    encryption_type,
	    p_params,
	    ItemEventCallback);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

        if (p_associated_client_request != XNULL)
        {
            /* set a pointer to the new item inside the associated client-request */
            XDEBUG_TRACE1_2("Setting pointer to item inside the client's request (ip=%s, url=%s)",
                            p_associated_client_request->destination_ip, p_associated_client_request->source_url);
            p_associated_client_request->xcon = p_item->GetXconnection();
        }
    }
    else
    {
	MS_FUSION::HandleOpenDynamic(h_media_connection, h_replace_mcon, mc_type, encryption_type, p_params);
    }
#else /* ENABLE_DYNAMIC */
    else
    {
	/* allocate new item */
	ms_status = ITEM_MGR::NewItem(&p_item);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	new(p_item) ITEM(
	    h_media_connection,
	    xcon_type,
	    encryption_type,
	    p_params,
	    ItemEventCallback);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	if (p_associated_client_request != XNULL)
	{
	    /* set a pointer to the new item inside the associated client-request */
	    XDEBUG_TRACE1_2("Setting pointer to item inside the client's request (ip=%s, url=%s)",
			    p_associated_client_request->destination_ip, p_associated_client_request->source_url);
	    p_associated_client_request->xcon = p_item->GetXconnection();
	}

    }

#endif /* ENABLE_DYNAMIC */


XDEBUG_EXIT_POINT:

    if (ms_status != MS_STATUS_OK)
    {
	/*
	  @todo MS has no way of reporting errors in Open, as open in
	  fusion is a synchronous call, that should return a value immediately.
	  2 options:
	  take a synchronization semaphore to make MS_DEVICEAN_Open()
	  synchronous, or fail the first activity.
	  Anyway, this is not part of WP85 (PVR exceptions).
	*/
	SendActivityResponseNfy(
	    h_media_connection,
	    MCM_MEDIACONN_ACTIVITY_TYPE_BASE,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(ms_status));
    }
	else
	{
		SendActivityResponseNfy(
			h_media_connection,
			MCM_MEDIACONN_ACTIVITY_TYPE_BASE,
			MSM_MC_ACT_UNDEF,
			Convert2MSMDevicemanStatus(ms_status));
	}
}


/*---------------------------------------------------------------------------*/
void MS_FUSION::CreateItemInSession(MS_XCON_TYPE  xcon_type,
				    MS_CONNECTION_ENCRYPTION_TYPE    encryption_type,
				     MCM_MEDIACONN_HANDLE h_media_connection,
				     ITEM_PARAMS *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateItemInSession");

    SESSION      *p_session = NULL;
    SESSION_PROPERTY session_property;

    if (MS_XCON_TYPE_LOCAL_RECORD  == xcon_type)
    {
	/*look for the session of the given remux [which is found in the source param]  */
	session_property.type = E_SESSION_PROPERTY_TYPE_INPUT_DEVICE_NAME;
	session_property.u.input_device_name = p_params->source.file_source.p_file_name;
    }
    else if ((MS_XCON_TYPE_IPTV_RECORD == xcon_type)  ||
	     (MS_XCON_TYPE_IPTV_LIVE      == xcon_type))
    {

/* 	@todo Iharush: for the first stage we do not want sharing in IPTV connections. */
/* 	currently not all the chain supports sharing. */
/* 	once all the sharing work is done , we will need to remove the comment of session_property.type*/

	/*look for the session of the given IPTVInput [which is found in the item param]  */
/* 	session_property.type = E_SESSION_PROPERTY_TYPE_INPUT_DEVICE_NAME;	 */

	session_property.type = E_SESSION_PROPERTY_ALWAYS_NEW_SESSION;
	session_property.u.input_device_name = p_params->net_descriptors.iptv_input_dev_name;
    }

    p_session = SESSION_MGR::GetSessionByProperty(&session_property);
    /* the pointer we got is null than we need to create a new session*/
    if(p_session == NULL)
    {
	XDEBUG_TRACE1_1("a session with input_device name = %s was not found - creating new session with this input_device name",session_property.u.input_device_name);
	SESSION_MGR::NewSession(session_property.u.input_device_name, session_property.type, &p_session);
    }
    else
    {
	XDEBUG_TRACE1_1("a session with input_device name = %s was found ",session_property.u.input_device_name);
    }
    MS_ASSERT(p_session != NULL);
    p_session->CreateItem(h_media_connection,
			  xcon_type,
			  encryption_type,
			  p_params,
			  ItemEventCallback);
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandlePrepare(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity,
    ITEM_PARAMS	        item_param/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
/*!<
  \Description: Handle MS_FUSION::Prepare on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepare");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    /* parse the params bag and update it to item */
    //HandleParseConnParamsBagToItem(p_item, p_ms_media_connection_pbag);

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    ms_status = HandlePreparePlayback(h_media_connection,
					      activity, item_param);
	    break;

	case MS_XCON_TYPE_LOCAL_RECORD:
	    ms_status = HandlePrepareRecord(h_media_connection,
					    activity);
	    break;

   	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
#ifdef ENABLE_BDL
	    ms_status = HandlePrepareBDLRecord(p_item,
					    activity);
#else
		MS_ASSERT_ZERO("BDL connection type is not supported");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /* ENABLE_BDL */
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    ms_status = HandlePreparePlaybackToNet(p_item,
						   activity);
	    break;

        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
#if (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))
	    ms_status = HandlePreparePlaybackCAToNet(p_item,
						   activity);
#else
	    MS_ASSERT_ZERO("PLAYBACK_CA_TO_NETWORK connection type is not supported");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED) */
	    break;

	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    ms_status = HandlePrepareTranscodePlayToNet(p_item,
							activity);
	    break;

	case MS_XCON_TYPE_CLIENT_VOD:
	    ms_status = HandlePrepareVOD(p_item,
					 activity);
	    break;

	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
#ifdef ENABLE_ABR
	    ms_status = HandlePrepareAdaptiveBitrateStreaming(p_item,
							 activity);
#endif
	    break;

	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    ms_status = HandlePrepareStreamFromNet(p_item,
						     activity);
	    break;

	case MS_XCON_TYPE_UDP_CLIENT:
	    ms_status = HandlePrepareUDPClient(p_item, activity);
	    break;

	case MS_XCON_TYPE_IPTV_LIVE:
            ms_status = HandlePrepareIPTVLive(p_item, activity);
            break;

	case MS_XCON_TYPE_IPTV_RECORD:
            ms_status = HandlePrepareIPTVRecord(p_item, activity);
            break;

	case MS_XCON_TYPE_SERVER_EXPORT:
	    ms_status = HandlePrepareServerExport(p_item,
						  activity);
	    break;
	case MS_XCON_TYPE_CLIENT_IMPORT:
	    ms_status = HandlePrepareClientImport(p_item,
						  activity);
	    break;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    ms_status = HandlePreparePlayUserContent(p_item,
						activity);
#else
	    MS_ASSERT_ZERO("MS_ENABLE_PLAY_FROM_NON_TS not defined but MS_XCON_TYPE_PLAY_USER_CONTENT case reached");
#endif
	    break;


	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during prepare. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    h_media_connection,
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    activity,
	    Convert2MSMDevicemanStatus(ms_status));
    }
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePreparePlayback(MCM_MEDIACONN_HANDLE h_media_connection,
                                        MSM_DEVICEMAN_Activity  activity,
                                        ITEM_PARAMS	        item_param)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of playback on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The connection id to prepare the playback
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePreparePlayback");

    MS_STATUS         ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST  action_list;
    MS_DEVICE_TYPE devs[] = { E_MS_DEV_TYPE_CHUNK_INPUT };

#ifdef ENABLE_DYNAMIC
    SPLICER   	      *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);
    if (NULL == p_splicer)
    {
	MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
#else
    ITEM              *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

    if (NULL == p_item)
    {
	MS_ASSERT_ZERO("item with that playback xcon does not exist");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
#endif

    memset(&action_list, 0, sizeof(action_list));

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY;
#ifdef ENABLE_DYNAMIC
	    if (p_splicer->IsMainAsset(h_media_connection))
	    {
		DEVRESOLVER_ResolveDevice(
		    h_media_connection,
		    devs,
		    1,
		    p_splicer,
		    HandlePrepareOpenChunkInputResolvedDevice_Playback);
	    }
	    else
	    {
		XDEBUG_TRACE3_1("Subst xcon (%d), no demux chunk input conflict expected", xconn);
		p_splicer->ItemDoActionList( h_media_connection,
					    &action_list,
					    &item_param,
					    SplicerConnectionPreparedOpenedChunkInput);
	    }
#else

	    DEVRESOLVER_ResolveDevice(
		p_item->GetXconnection(),
		devs,
		1,
		p_item,
		HandlePrepareOpenChunkInputResolvedDevice_Playback);

#endif
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    /* before ITEM_DoActionList we retrieve the audio/video
	       info so that we know whether to prepare and start the decoders */
#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemGetParams(h_media_connection,
				     SplicerHandlePrepareBufferStreamWithItemParams);
#else
	    p_item->GetParams(HandlePrepareBufferStreamWithItemParams);
#endif
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_MDI;
#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemDoActionList(h_media_connection,
					&action_list,
					NULL,
					SplicerConnectionPreparedOpenMDI);
#else
	    p_item->DoActionList(
			      &action_list,
			      &item_param,
			      ConnectionPreparedOpenMDI);
#endif
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
		MS_ASSERT_ZERO("Make sure that E_ITEM_LOCAL_REC_ACT_PREPARE_DRM was not performed yet");
#endif
#ifndef MS_ENABLE_DRM
		MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_DRM;

#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemDoActionList(h_media_connection,
					&action_list,
					NULL,
					SplicerConnectionPreparedOpenedDRMDevices);
#else
	    p_item->DoActionList(
			      &action_list,
			      NULL,
			      ConnectionPreparedOpenedDRMDevices);
#endif

	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareStreamFromNet(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of playback from network
  on the reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareStreamFromNet");

    MS_STATUS         ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST  action_list;
    MS_DEVICE_TYPE devs[] = { E_MS_DEV_TYPE_CHUNK_INPUT };


    memset(&action_list, 0, sizeof(action_list));

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    /* first need to resolve the chunk input device name for this connection */
	    DEVRESOLVER_ResolveDevice(
		p_item->GetXconnection(),
		devs,
		1,
		p_item,
		HandlePrepareOpenChunkInputResolvedDevice_StreamFromNet);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    /* before ITEM_DoActionList we retrieve the audio/video
	       info so that we know whether to prepare and start the decoders */
	    p_item->GetParams(HandlePrepareBufferStreamWithItemParams_StreamFromNet);
	    break;

        case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
		MS_ASSERT_ZERO("Make sure that E_ITEM_LOCAL_REC_ACT_PREPARE_DRM was not performed yet");
#endif
#ifndef MS_ENABLE_DRM
		MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM;
	    p_item->DoActionList(&action_list,
				 NULL,
				 ConnectionPreparedOpenedDRMDevices);
	    break;
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not relevant for client side (there is no MDI)"
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareUDPClient(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_DEVICEMAN_Prepare in the case of udp client
  on the reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareUDPClient");

    MS_STATUS         ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_UDP_CLIENT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM;
	    p_item->DoActionList(
			      &action_list,
			      NULL,
			      ConnectionPreparedOpenedChunkInput);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    /* before ITEM_DoActionList we retrieve the audio/video
	       info so that we know whether to prepare and start the decoders */
	    action_list.xcon_type = MS_XCON_TYPE_UDP_CLIENT;
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING ;

#ifdef HIJACK_CONNECTION_FOR_TESTING
	    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT && ms_test_enable_av == 1)
	    {
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
#endif

    p_item->DoActionList(
		      &action_list,
		      NULL,
		      ConnectionPreparedBufferStream);
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not relevant for client side (there is no MDI)"
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareIPTVLive(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_DEVICEMAN_Prepare in the case of udp client
  \on the reactor thread.
  \MS_XCON_TYPE_IPTV_LIVE  and MS_XCON_TYPE_IPTV_RECORD xconn
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareIPTVLive");

    MS_STATUS         ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST  action_list;
    MS_DEVICE_TYPE       devs[]    = { E_MS_DEV_TYPE_CHUNK_INPUT };
    XCONNECTION          xcon 	   = p_item->GetXconnection();
    SESSION             *p_session = SESSION_MGR::GetSessionByXcon(xcon);

    XDEBUG_TRACE1_0("in");

    /* sanity */
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_IPTV_LIVE);
    if(p_session == NULL)
    {
	MS_ASSERT_ZERO("a session for this xcon was not found");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    memset(&action_list, 0, sizeof(action_list));
    action_list.xcon_type = MS_XCON_TYPE_IPTV_LIVE;
    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    XDEBUG_TRACE1_1("calling DEVRESOLVER_ResolveDevice for xcon=%d",xcon);
	    /* first need to resolve the chunk input device name for this connection */
	    DEVRESOLVER_ResolveDevice(
		xcon,
		devs,
		1,
		p_item,
		HandlePrepareOpenChunkInputResolvedDevice_IPTV);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
#ifdef ENABLE_VGC
	    /* create and configure session of VGC ABR, to be use for ECM blob passing from MS to verifier */
	    ms_status = MS_VGC::AbrCreatAdnConfigureSession(
		p_item, MS_VGC::E_VGC_ABR_INJECTION_MODE_SINGLE_SHOT);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT     |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING      |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_FINISH_PREPARE ;
#ifdef HIJACK_CONNECTION_FOR_TESTING
	    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_IPTV_LIVE && ms_test_enable_av == 1)
	    {
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
#endif
	    p_session->DoActionList(xcon,
		&action_list,
		NULL,
		ConnectionPreparedBufferStreamIPTV);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in IPTV Local Live");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not relevant for client side (there is no MDI)"
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareIPTVRecord(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_DEVICEMAN_Prepare in the case of udp client
  \on the reactor thread.
  \MS_XCON_TYPE_IPTV_LIVE  and MS_XCON_TYPE_IPTV_RECORD xconn
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareIPTVrecord");
    MS_STATUS         	 ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST  	 action_list;
    MS_DEVICE_TYPE       devs[]    = { E_MS_DEV_TYPE_CHUNK_INPUT };
    XCONNECTION          xcon 	   = p_item->GetXconnection();
    SESSION             *p_session = SESSION_MGR::GetSessionByXcon(xcon);

    XDEBUG_TRACE1_0("in");

    /* sanity */
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_IPTV_RECORD);
    if(p_session == NULL)
    {
        MS_ASSERT_ZERO("a session for this xcon was not found");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    memset(&action_list, 0, sizeof(action_list));

    action_list.xcon_type = MS_XCON_TYPE_IPTV_RECORD;
    switch (activity)
    {
	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    /* MSM is calling MS with this activity,
	       but in live to net, MS should do nothing with it,
	       so just returning an 'OK' callback */
	    SendActivityResponseNfy(
		(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
		MSM_MC_ACT_OPEN_INDEX_FILES,
		Convert2MSMDevicemanStatus(MS_STATUS_OK));
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_IPTV_REC_ACT_PREPARE_TO_RECORD;
	    p_session->DoActionList(xcon,
                                    &action_list,
				 NULL,
				 ConnectionPreparedOpenedDemuxOutput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    XDEBUG_TRACE1_1("calling DEVRESOLVER_ResolveDevice for xcon=%d",p_item->GetXconnection());
	    /* first need to resolve the chunk input device name for this connection */
	    DEVRESOLVER_ResolveDevice(
		xcon,
		devs,
		1,
		p_item,
		HandlePrepareOpenChunkInputResolvedDevice_IPTV);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_IPTV_REC_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_IPTV_REC_ACT_START_BUFFERING  |
		(uint32_t)E_ITEM_IPTV_REC_ACT_START_STREAMING ;
	    p_session->DoActionList(xcon,
		&action_list,
		NULL,
		ConnectionPreparedBufferStreamIPTV);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:

#ifndef MS_ENABLE_DRM
	    MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.actions_bit_map = E_ITEM_IPTV_REC_ACT_ACT_PREPARE_DRM;
	    p_session->DoActionList(xcon,
		&action_list,
		NULL,
		ConnectionPreparedOpenedDRMDevices);
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in IPTV Local Live");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareClientImport(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_DEVICEMAN_Prepare in the case of Shared-planner-playback from network
  on the reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareClientImport");

    MS_STATUS         ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST  action_list;
    XDEBUG_TRACE1_0("in");
    memset(&action_list, 0, sizeof(action_list));

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_TO_PLAY;
	    p_item->DoActionList(
			      &action_list,
			      NULL,
			      ConnectionPreparedOpenedChunkInput);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    /* before ITEM_DoActionList we retrieve the audio/video
	       info so that we know whether to prepare and start the decoders */
	    p_item->GetParams(HandlePrepareBufferStreamWithItemParams_ClientImport);
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in client import");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_MDI;
	    p_item->DoActionList(
			      &action_list,
			      NULL,
			      ConnectionPreparedOpenMDI);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:

	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareRecord(
    XCONNECTION 		xcon,
    MSM_DEVICEMAN_Activity  	activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of recording on the
  reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareRecord");

    MS_STATUS 		 ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST 	 action_list;
    SESSION 		*p_session = SESSION_MGR::GetSessionByXcon(xcon);
    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_RECORD;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD;
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
	    action_list.actions_bit_map += (uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_DRM;
#endif/*  defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM) */
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->DoActionList(xcon,
				    &action_list,
				    NULL,
				    ConnectionPreparedOpenedDemuxOutput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in record");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    /* MSM is calling MS with this activity,
	       but in record MS should do nothing with it,
	       so calling item with an empty action-list */
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_RECORD;
	    action_list.actions_bit_map = 0;
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->DoActionList(xcon,
				    &action_list,
				    NULL,
				    ConnectionPreparedOpenMDI);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
		MS_ASSERT_ZERO("Make sure that E_ITEM_LOCAL_REC_ACT_PREPARE_DRM was not performed yet");
#endif
#ifndef MS_ENABLE_DRM
		MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_RECORD;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_DRM;
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->DoActionList(xcon,
				    &action_list,
				    NULL,
				    ConnectionPreparedOpenedDRMDevices);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePreparePlaybackToNet(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of PlayBack To Net on the
  reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePreparePlaybackToNet");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    ITEM *p_prepared_item = NULL;
    bool    can_do_activity = true;
    ITEM_PARAMS       params_for_action_list;
    ITEM_VARIABLE    item_var ;

    memset(&params_for_action_list, 0, sizeof(params_for_action_list));
    memset(&action_list,0,sizeof(action_list));

    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:

	    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
	    /* in DLNA client (horizontal client),where the only resource is socket, DEVICE_IN_USE restriction is ignored */
            if (item_var.u.is_horizontal_client.value == false)
	    {
/* currently in cunit tests we dont have DTI object and UDN in network locator so ignore it */
#ifndef HIJACK_CONNECTION_FOR_TESTING
		p_item->GetVariable(E_ITEM_VAR_TYPE_DEST_ID_INFO, &item_var);
		if(item_var.u.dest_id_info_data.dest_UDN == NULL ||
		   item_var.u.dest_id_info_data.dest_display_target == 0)
		{
		    MS_ASSERT_ZERO("The dest UDN is not set (part of network locator) "
				   "OR the dest display target is not set (part of DTI object)");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
		/*we need to check if there is prepared item with the same dest_id_info(UDN,display_target) if so to return device in use */
		p_prepared_item = ITEM_MGR::GetPreparedItemByDestIdInfo(item_var.u.dest_id_info_data);
#endif
	    MS_ASSERT(p_prepared_item != p_item);

		if(p_prepared_item != XNULL)
		{
		    XDEBUG_TRACE1_1("found another item [xcon = %d ] with the same dest_id_info(UDN,display_target) "
				    "which is in prepared state, returning DEVICE_IN_USE",p_prepared_item->GetXconnection());
		    can_do_activity = false;
		    SendActivityResponseNfy(
			(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
			MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
			MSM_MC_ACT_BUFFER_STREAM,
			Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
		}
	    }
	    if (can_do_activity)
	    {
		action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_BUFFERING |
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined(SYSTEM_TYPE_FUSION)
		                              (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_DRM_BUFFERS |
#endif
		                              (uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING;
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
		action_list.actions_bit_map += (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_DRM;
#endif/*  defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) */

		p_item->DoActionList(&action_list,
				  NULL,
				  ConnectionPreparedBufferStream);
	    }
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_DRM;
	    p_item->DoActionList(&action_list,
				 NULL,
				 ConnectionPreparedOpenedDRMDevices);
#elif defined (MS_ENABLE_DRM_WITH_GPDMA)
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
	Convert2MSMDevicemanStatus(MS_STATUS_OK));
#else
    /* MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected to be called in other cases (i.e. other than DRM/GPDMA) */
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
	Convert2MSMDevicemanStatus(MS_STATUS_ERROR));
#endif
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback to net");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_MDI;
	    action_list.actions_bit_map |= (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_PLAY_TO_NET;

            /* on HandleFreePlaybackToNet, we set SHOULD_REJECT_CLIENT_REQUEST to true.
               In case Prepare follows Free (and not Close), the flag should be reset. */
            SetItemParamShouldRejectClientRequest(&params_for_action_list, false);

	    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
	    if (item_var.u.is_horizontal_client.value == true)/* DLNA client */
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
		HorizontalClientPrepareItemParamsWithRequest(p_item->GetXconnection(),
							     &params_for_action_list);
#endif
		if (params_for_action_list.net_descriptors.net_params_bit_mask &
		    (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO)
		{
		    action_list.actions_bit_map |= (uint32_t) E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST;
		}
	    }
	    p_item->DoActionList(&action_list,
				 &params_for_action_list,
			      ConnectionPreparedOpenMDI);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

void MS_FUSION::SetItemParamShouldRejectClientRequest(
    ITEM_PARAMS      *p_params,
    bool             should_reject)
{
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_SHOULD_REJECT_CLIENT_REQUEST;
    p_params->net_descriptors.should_reject_client_request = should_reject;
}

#if (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))
/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePreparePlaybackCAToNet(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of PlayBack CA To Net on the
  reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePreparePlaybackCAToNet");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    ITEM *p_prepared_item = NULL;
    ITEM_PARAMS       params_for_action_list;
#ifndef HIJACK_CONNECTION_FOR_TESTING
    ITEM_VARIABLE    item_var ;
#endif
    MS_DEVICE_TYPE chunk_input_to_resolve[] = { E_MS_DEV_TYPE_CHUNK_INPUT };
    MS_DEVICE_TYPE demux_output_to_resolve[] = { E_MS_DEV_TYPE_DEMUX_OUTPUT };


    memset(&params_for_action_list, 0, sizeof(params_for_action_list));
    memset(&action_list,0,sizeof(action_list));

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_MDI;
	    p_item->DoActionList(&action_list,
				 &params_for_action_list,
			         ConnectionPreparedOpenMDI);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    /* first need to resolve the chunk input device name for this connection */
	    DEVRESOLVER_ResolveDevice(
		p_item->GetXconnection(),
		chunk_input_to_resolve,
		1,
		p_item,
		HandlePrepareOpenChunkInputResolvedDevice_PlaybackCAToNet);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    /* first need to resolve the demux output device name for this connection */
	    DEVRESOLVER_ResolveDevice(
		p_item->GetXconnection(),
		demux_output_to_resolve,
		1,
		p_item,
		HandlePrepareDemuxOutputResolvedDevice_PlaybackCAToNet);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:

/* currently in cunit tests we dont have DTI object and UDN in network locator so ignore it */
#ifndef HIJACK_CONNECTION_FOR_TESTING
	    p_item->GetVariable(E_ITEM_VAR_TYPE_DEST_ID_INFO, &item_var);
	    if(item_var.u.dest_id_info_data.dest_UDN == NULL ||
	       item_var.u.dest_id_info_data.dest_display_target == 0)
	    {
	        MS_ASSERT_ZERO("The dest UDN is not set (part of network locator) "
	                       "OR the dest display target is not set (part of DTI object)");
	        XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    /*we need to check if there is prepared item with the same dest_id_info(UDN,display_target) if so to return device in use */
	    p_prepared_item = ITEM_MGR::GetPreparedItemByDestIdInfo(item_var.u.dest_id_info_data);
#endif
            MS_ASSERT(p_prepared_item != p_item);

	    if(p_prepared_item != XNULL)
	    {
	        XDEBUG_TRACE1_1("found another item [xcon = %d ] with the same dest_id_info(UDN,display_target) "
	                        "which is in prepared state, returning DEVICE_IN_USE",p_prepared_item->GetXconnection());
	        SendActivityResponseNfy(
		    (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
		    MSM_MC_ACT_BUFFER_STREAM,
		    Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
	    }
            else
	    {
		action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_MMAP_CHUNK_INPUT |
		                              (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_BUFFERING |
		                              (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_BUFFERING ;

		p_item->DoActionList(&action_list,
				  NULL,
				  ConnectionPreparedBufferStream);
	    }
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DRM |
                                          (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_DRM_BUFFERS;
	    p_item->DoActionList(&action_list,
				 NULL,
				 ConnectionPreparedOpenedDRMDevices);
#else
    /* MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected to be called in other cases (i.e. other than DRM/GPDMA) */
            SendActivityResponseNfy(
        	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	        MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
        	MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
        	Convert2MSMDevicemanStatus(MS_STATUS_ERROR));
#endif
	    break;
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback to net");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED) */


/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareTranscodePlayToNet(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of Transcode PlayBack To Net on the
  reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareTranscodePlayToNet");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS       params_for_action_list;

    memset(&params_for_action_list, 0, sizeof(params_for_action_list));
    memset(&action_list,0,sizeof(action_list));
    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY;
	    p_item->DoActionList(
			      &action_list,
			      NULL,
			      ConnectionPreparedOpenedChunkInput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING;
	    p_item->DoActionList(
			      &action_list,
			      NULL,
			      ConnectionPreparedOpenedTranscodeOutputBuffer);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    p_item->GetParams(HandlePrepareBufferStreamWithItemParams_Transcoding);
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	    MS_ASSERT_ZERO("This activity cannot be used in transcode_playback");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI;
#ifdef ENABLE_STREAM_TO_NETWORK
	    HorizontalClientPrepareItemParamsWithRequest(p_item->GetXconnection(),
							 &params_for_action_list);
#endif
	    if (params_for_action_list.net_descriptors.net_params_bit_mask &
		(uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO)
	    {
		action_list.actions_bit_map |= (uint32_t) E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST;
	    }
	    p_item->DoActionList(
			      &action_list,
			      &params_for_action_list,
			      ConnectionPreparedOpenMDI);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM;
            if (p_item->GetConnectionEncryptionType() == MS_CONNECTION_ENCRYPTION_TYPE_CA)
            {
	        action_list.actions_bit_map |= (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_DRM_BUFFERS;
            }
	    p_item->DoActionList(
			      &action_list,
			      NULL,
			      ConnectionPreparedOpenedDRMDevices);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareServerExport(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of stream export on the
  reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareServerExport");

    MS_STATUS         ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));
#ifdef HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK
    if (activity == MSM_MC_ACT_OPEN_INDEX_FILES || activity == MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT)
    {
        XDEBUG_WARN1_0("HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK is set, ignoring activity");
        SendActivityResponseNfy(
        (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
        MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
        activity,
        Convert2MSMDevicemanStatus(MS_STATUS_OK));
        return MS_STATUS_OK;
    }
#endif /* HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK */

    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
#ifdef MS_STREAM_EXPORT_FUSION
	    action_list.xcon_type = MS_XCON_TYPE_SERVER_EXPORT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT;

	    p_item->DoActionList(&action_list,
			      NULL,
			      ConnectionPreparedExportToNetwork);
#else
        MS_ASSERT_ZERO("This activity cannot be used in server export");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /* MS_STREAM_EXPORT_FUSION*/
        break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in server export");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

#ifdef ENABLE_BDL
/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareBDLRecord(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of BDL recording on the
  reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBDLRecord");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;


    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_BDL_RECORD;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD;
	    p_item->DoActionList(&action_list,
			      NULL,
			      ConnectionPreparedOpenedDemuxOutput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in BDL record");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:

	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

#endif /* ENABLE_BDL */
/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePrepareVOD(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of VOD on the
  reactor thread.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareVOD");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;


    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_VOD;
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_BUFFERING;
	    p_item->DoActionList(&action_list,
			      NULL,
			      ConnectionPreparedOpenedChunkInput);
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_VOD;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_VOD_ACT_START_STREAMING;
	    p_item->DoActionList(&action_list,
			      NULL,
			      ConnectionPreparedStartedSIStreaming);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in VOD");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    /* MSM is calling MS with this activity,
	       but in  client VOD, MS should do nothing with it,
	       so just returning an 'OK' callback */
	    SendActivityResponseNfy(
		(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
		MSM_MC_ACT_OPEN_INDEX_FILES,
		Convert2MSMDevicemanStatus(MS_STATUS_OK));
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:

	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

#ifdef ENABLE_ABR
MS_STATUS MS_FUSION::HandlePrepareAdaptiveBitrateStreaming(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareAdaptiveBitrateStreaming");

    MS_STATUS         ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));
    action_list.xcon_type = p_item->GetXconType();

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    if(action_list.xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
	    {
		XDEBUG_TRACE1_0("xcon_type = MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE");
		action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY;
		p_item->DoActionList(&action_list,
				  NULL,
				  ConnectionPreparedOpenedChunkInput);
		/* create and configure session of VGC ABR, to be use for ECM blob passing from MS to verifier */
		ms_status = MS_VGC::AbrCreatAdnConfigureSession(p_item);
		MS_XERR_AB(ms_status == MS_STATUS_OK);
	    }
	    else if(action_list.xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
	    {
		XDEBUG_TRACE1_0("xcon_type = MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD");
		action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY;
		p_item->DoActionList(&action_list,
				  NULL,
				  ConfigVgcAbrVodSession);
	    }
	    else /* currently in Smooth Streaming data is being copied directly into the decoders,
		    there is no demux and chunk input, so this activity is not relevant */
	    {
		/* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
		MS_ASSERT_ZERO("invalid xcon_type");
	    }

	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    /* before ITEM_DoActionList we retrieve the audio/video
	       info so that we know whether to prepare and start the decoders */
	    HandlePrepareBufferStream_Abr(p_item);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	    HandlePrepareDRM_Abr(p_item);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    MS_ASSERT_ZERO("This activity sholdn't be called in adaptive bitrate live");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in adaptive bitrate live");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
void MS_FUSION::ConfigVgcAbrVodSession(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConfigVgcAbrVodSession");

    MS_STATUS   ms_status = MS_STATUS_OK;

    if(result != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT prepare activity was ailed");

        SendActivityResponseNfy(
            (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
            MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
            MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
            Convert2MSMDevicemanStatus(result));
    }
    else
    {
        /* create and configure session of VGC ABR, to be use for ECM blob passing from MS to verifier */
        ms_status = MS_VGC::AbrCreatAdnConfigureSession(p_item);
        MS_ASSERT(ms_status == MS_STATUS_OK);

        /* performing session initialize process against VGC_PEC (verifier) for ABR VOD session */
        /* this call will trig the MsVgcActionDoneCallback call */
        ms_status = MS_VGC::AbrVodCreateAndConfigureSession(p_item);
        MS_ASSERT(ms_status == MS_STATUS_OK);
    }
}
/*---------------------------------------------------------------------------*/
void MS_FUSION::MsVgcActionDoneCallback(
    ITEM                   	*p_item,
    int                  	 action_type)
{


    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsVgcActionDoneCallback");
    ITEM_VARIABLE item_var;
    XI64   zero_position64;

    switch(action_type)
    {
	case MS_VGC_ACTION_TYPE_INVALID:
	case MS_VGC_ACTION_TYPE_LAST:
	    MS_ASSERT_ZERO("invlid MS_VGC_ACTION_TYPE");
	    break;
	case MS_VGC_ACTION_TYPE_CREATE_VOD_SESSION_DONE:

	    XDEBUG_TRACE1_0("got MS_VGC_ACTION_TYPE_CREATE_VOD_SESSION_DONE msg");
	    p_item->GetVariable(E_ITEM_VAR_TYPE_VGC_ABR_VOD_ASSET_DESCRIPTOR,
			     &item_var);

	    MS_VGC::StartVodSession(p_item,
				   item_var.u.vod_asset_descriptor.abr_vod_locator_handle);

	    break;
	case MS_VGC_ACTION_TYPE_START_VOD_SESSION_DONE:
	    XDEBUG_TRACE1_0("MS_VGC_ACTION_TYPE_START_VOD_SESSION_DONE msg");

	    XI64Set(&zero_position64, &ms_zero64);

	    MS_VGC::AbrVodSetPlaySpeedPosition(p_item,
					      &zero_position64,/*position=0*/
					      1, /*speed=1*/
					      0 /*play_direction = forward*/,
					      XTRUE /* callback is needed */);
	    break;
	case MS_VGC_ACTION_TYPE_SET_VOD_PLAY_POSITION_DONE:
	    XDEBUG_TRACE1_0("MS_VGC_ACTION_TYPE_SET_VOD_PLAY_POSITION_DONE msg");
	    /* onnly after all of the sequence against VGC is done, we can report prepared for the
	       OPEN_CONFIGURE_CHUNK_INPUT activity */
	    SendActivityResponseNfy(
		(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
		MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
		Convert2MSMDevicemanStatus(MS_STATUS_OK));
	    break;
    }

    return;
}
#endif /*#ifdef ENABLE_ABR */

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleRun(MCM_MEDIACONN_HANDLE h_media_connection/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
/*!<
  \Description: Handle MS_FUSION::Run on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRun");
    ITEM_ACTION_LIST 	 action_list;
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    ITEM 		*p_item    = ITEM_MGR::GetItemByXcon(h_media_connection);
    SESSION 		*p_session = NULL;
    XCONNECTION 	 xcon 	   = p_item->GetXconnection();
    ITEM_VARIABLE    item_var ;

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
    memset(&action_list,0,sizeof(action_list));
    /* parse the params bag and update it to item */
    //HandleParseConnParamsBagToItem(p_item, p_ms_media_connection_pbag);

    action_list.xcon_type = p_item->GetXconType();

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    IsPlaybackRunning = XTRUE;
	    HandleRunWithSetPosition(h_media_connection);
	    break;

	case MS_XCON_TYPE_LOCAL_RECORD:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_SET_DRM_BUFFERS |
		(uint32_t)E_ITEM_LOCAL_REC_ACT_START_RECORDING;
#ifndef ENABLE_STREAM_TO_NETWORK
	    /* in case, stream to net isn't define - we don'e have hub & indexing sync to take care for writing the last buffer,
	       so we do it through the old job */
	    action_list.actions_bit_map += (uint32_t)E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER;

#else /* means ENABLE_STREAM_TO_NETWORK is defined */

	    /* in case of record when 'stream to net' is defined there are cases that data from a stpopped recording connection
	       is being remained in the buffer and effects an up coming live to net connection (and via versa [live and then record]).
	       so we want to totaly clear the buffer */
	    action_list.actions_bit_map += (uint32_t)E_ITEM_LOCAL_REC_ACT_CLEAN_DEMUX_OUTPUT_BUFFER;

#endif
	    p_session = SESSION_MGR::GetSessionByXcon(xcon);
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->DoActionList(xcon, &action_list, NULL, ConnectionRunning);
	    break;

	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
#ifdef ENABLE_BDL
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING;
	    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
#else
		MS_ASSERT_ZERO("BDL connection type is not supported");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /* ENABLE_BDL */
	    break;

	case MS_XCON_TYPE_LIVE_TO_NET:
	    ms_status = MS_FUSION_LIVE_TO_NET::HandleRun(h_media_connection);
	    XERR_GO(MS_STATUS_OK == ms_status);
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    action_list.actions_bit_map =
                (uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
	    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
	    if (item_var.u.is_horizontal_client.value == true) /* DLNA project */
	    {
		p_item->DoActionList(&action_list, NULL, ConnectionRunning);
	    }
	    else
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
	    p_item->DoActionList(&action_list, NULL, RunStreamToNetCallback);
#endif
	    }
	    break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
#ifdef ENABLE_STREAM_TO_NETWORK
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_PLAY;
	    p_item->DoActionList(&action_list, NULL, RunStreamToNetCallback);
#endif
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_STREAM_TO_NETWORK
/*@TODO with Params!!!!!*/
	    action_list.actions_bit_map =
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY;

	    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
#endif
	    break;

	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    p_item->GetParams(HandleRunWithItemParams_StreamFromNet);
	    break;

	case MS_XCON_TYPE_UDP_CLIENT:
	    action_list.xcon_type = MS_XCON_TYPE_UDP_CLIENT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_STREAMING;

#ifdef HIJACK_CONNECTION_FOR_TESTING
	    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT && ms_test_enable_av == 1)
	    {
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO;
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO;
	    }
#endif
	    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
	    break;

	case MS_XCON_TYPE_IPTV_LIVE:
	    action_list.xcon_type = MS_XCON_TYPE_IPTV_LIVE;
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_RUNNING;

#ifdef HIJACK_CONNECTION_FOR_TESTING
	    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_IPTV_LIVE && ms_test_enable_av == 1)
            {
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO;
	    }
#endif

	    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
            break;

	case MS_XCON_TYPE_IPTV_RECORD:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_IPTV_REC_ACT_SET_DRM_BUFFERS |
		(uint32_t)E_ITEM_IPTV_REC_ACT_START_RECORDING;

	    p_session = SESSION_MGR::GetSessionByXcon(xcon);
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->DoActionList(xcon, &action_list, NULL, ConnectionRunning);
	    break;

	case MS_XCON_TYPE_CLIENT_VOD:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_DECODING_AUDIO |
        (uint32_t)E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;
	    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
	    break;

	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    p_item->GetParams(HandleRunWithItemParams_Abr);
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
#ifdef ENABLE_SMOOTH_STREAMING
	    HandleRunWithSetPosition_SmoothStreaming(p_item);
#endif
	    break;

	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
#ifdef ENABLE_SMOOTH_STREAMING
	    p_item->GetParams(HandleRunWithItemParams_SmoothStreaming);
#endif
	    break;

	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
#ifdef ENABLE_SMOOTH_STREAMING
	    action_list.actions_bit_map = (uint32_t) E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_START_DOWNLOAD;
            p_item->DoActionList(&action_list, NULL, ConnectionRunning);
#endif
	    break ;
	case MS_XCON_TYPE_SERVER_EXPORT:
#ifdef MS_STREAM_EXPORT_FUSION

       action_list.actions_bit_map =
            (uint32_t)E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING;
            p_item->DoActionList(&action_list, NULL, ConnectionRunning);

#ifdef HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK
        SP_SIM_SERVER_GENERATE_MSM_CALL();
#endif


#else
        MS_ASSERT_ZERO("MS_XCON_TYPE_SERVER_EXPORT type is not supported");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /* MS_STREAM_EXPORT_FUSION */
	    break;

	case MS_XCON_TYPE_CLIENT_IMPORT:
	    IsPlaybackRunning = XTRUE;
	    ClientImportHandleRunWithSetPosition(p_item);
	    break;

	case MS_XCON_TYPE_PLAY_USER_CONTENT:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    UserContentHandleRunWithSetPosition(p_item);
#endif
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:

	    MS_ASSERT_ZERO("Media connection type is not supported");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during run. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    h_media_connection,
	    MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(ms_status));
    }
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleStop(
    MCM_MEDIACONN_HANDLE h_media_connection)
/*!<
  \Description: Handle MS_FUSION::Stop on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStop");
    ITEM_ACTION_LIST 	 action_list;
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    ITEM 		*p_item    = ITEM_MGR::GetItemByXcon(h_media_connection);
    SESSION 		*p_session = NULL;
    ITEM_VARIABLE                item_var ;

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    action_list.xcon_type = p_item->GetXconType();

    switch (p_item->GetXconType())
     {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	{
	    #ifdef ENABLE_DYNAMIC
	    SPLICER			  *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);

	    if (NULL == p_splicer)
	    {
		MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	    }
	    if (XFALSE == IsSubstitutionMCon(h_media_connection))
	    {
		IsPlaybackRunning = XFALSE;
		action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;
		p_splicer->ItemDoActionList(h_media_connection, &action_list, NULL, SplicerGetPositionDoneB4StoppingPlayback);
	    }
	    else
	    {
		action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
		action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY |
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO |
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO ;

		p_splicer->ItemUndoActionList(h_media_connection, &action_list, SplicerConnectionStopped);
	    }
#else
	    IsPlaybackRunning = XFALSE;
	    /*
	      @hack CQ416431
	      When stopping playback we first store the playback position. This is a workaround.

	      This is required in case we run the connection again, since after run we should start
	      the injection from the current viewing position. This is the way audio langauge
	      change is implemented - the new audio PID is set and the content is reinjected.

	      The reason we first store the playback position and not just stop the connection
	      and call set position relative to current, is that the drivers have a problem.
	      Stopping the connection causes a chunk input flush which cause a stop the video ES
	      filter. The bug is that stopping the video ES filter causes the clock sync to
	      return PTS 0. Therefore from that point, get position using TPID monitoring will
	      not work and MS will revert to the heurisitic. This causes get position to
	      be inaccurate.

	      To avoid this, we first save the position and use it to set the position after
	      the connection is stopped
	    */
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;
	    p_item->DoActionList(&action_list, NULL, GetPositionDoneB4StoppingPlayback);
#endif
	    break;
	}

	case MS_XCON_TYPE_CLIENT_IMPORT:
	    IsPlaybackRunning = XFALSE;
	    /*
	      @hack CQ416431
	      When stopping playback we first store the playback position. This is a workaround.

	      This is required in case we run the connection again, since after run we should start
	      the injection from the current viewing position. This is the way audio langauge
	      change is implemented - the new audio PID is set and the content is reinjected.

	      The reason we first store the playback position and not just stop the connection
	      and call set position relative to current, is that the drivers have a problem.
	      Stopping the connection causes a chunk input flush which cause a stop the video ES
	      filter. The bug is that stopping the video ES filter causes the clock sync to
	      return PTS 0. Therefore from that point, get position using TPID monitoring will
	      not work and MS will revert to the heurisitic. This causes get position to
	      be inaccurate.

	      To avoid this, we first save the position and use it to set the position after
	      the connection is stopped
	    */
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_GET_SPEED_POSITION;
	    p_item->DoActionList(&action_list, NULL, GetPositionDoneB4StoppingClientImport);
	    break;

	case MS_XCON_TYPE_LOCAL_RECORD:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_START_RECORDING;
#ifndef ENABLE_STREAM_TO_NETWORK
	    /* in case, stream to net isn't define - we don'e have hub & indexing sync to take care for writing the last buffer,
	       so we do it through the old job */
	    action_list.actions_bit_map += (uint32_t)E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER;
#else /* means ENABLE_STREAM_TO_NETWORK is defined */

	    /* in case of record when to net is defined there are cases that data from a stpopped recording connection
	       is being remained in the buffer and effects an up coming live to net connection.
	       so we want to totaly clear the buffer */
	    action_list.actions_bit_map += (uint32_t)E_ITEM_LOCAL_REC_ACT_CLEAN_DEMUX_OUTPUT_BUFFER;
#endif

	    p_session = SESSION_MGR::GetSessionByXcon(h_media_connection);
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->UndoActionList(h_media_connection, &action_list,ConnectionStopped);
	    break;

	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
#ifdef ENABLE_BDL
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING;
	    p_item->UndoActionList(&action_list, ConnectionStopped);
#else
		MS_ASSERT_ZERO("BDL connection type is not supported");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /* ENABLE_BDL */
	    break;

	case MS_XCON_TYPE_SERVER_EXPORT:
#ifdef HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK
	    SP_SIM_SERVER_STOP_MSM_CALL();
#endif
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING;
	    p_item->UndoActionList(&action_list, ConnectionStopped);
	    break;
	case MS_XCON_TYPE_LIVE_TO_NET:
	    ms_status = MS_FUSION_LIVE_TO_NET::HandleStop(h_media_connection);
	    XERR_GO(MS_STATUS_OK == ms_status);
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
            if (item_var.u.is_horizontal_client.value == true) /* DLNA client */
            {
#ifdef ENABLE_STREAM_TO_NETWORK
		/* update the client request state to STOPPED */
		HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_STOPPED);
#endif
            }

	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
	    p_item->UndoActionList(&action_list, ConnectionStopped);
	    break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_PLAY;
	    p_item->UndoActionList(&action_list,
                                   ConnectionStopped);
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_STREAM_TO_NETWORK
	    /* update the client request state to STOPPED */
	    HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_STOPPED);

	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO |
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO |
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER |
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER |
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY;

	    p_item->UndoActionList(&action_list, ConnectionStopped);
#endif
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_DECODING_AUDIO |
        (uint32_t)E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;
	    p_item->UndoActionList(&action_list, ConnectionStopped);
	    break;

	 case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	 case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	     action_list.actions_bit_map =
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		 (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER |
		 (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		 (uint32_t)E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO |
		 (uint32_t)E_ITEM_ABR_LIVE_ACT_START_DECODING_AUDIO |
		 (uint32_t)E_ITEM_ABR_LIVE_ACT_START_PLAY;
	     p_item->UndoActionList(&action_list, ConnectionStopped);
	     break;
	 case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
#ifdef ENABLE_ABR
	     action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION;
	     p_item->DoActionList(&action_list, NULL, SmoothStreamingGetPositionBeforeStopCallback);
#endif
	     break;

	 case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
#ifdef ENABLE_SMOOTH_STREAMING
	     p_item->GetParams(SmoothStreamingHandleStop);
#endif
	     break;
	 case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
#ifdef ENABLE_SMOOTH_STREAMING
	     action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_START_DOWNLOAD ;
	     p_item->UndoActionList(&action_list, ConnectionStopped);
#endif

	     break ;
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_PLAY |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_AUDIO;
	    p_item->UndoActionList(&action_list, ConnectionStopped);
	    break;

	case MS_XCON_TYPE_UDP_CLIENT:
	    action_list.xcon_type = MS_XCON_TYPE_UDP_CLIENT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_STREAMING;
#ifdef HIJACK_CONNECTION_FOR_TESTING
	    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT && ms_test_enable_av == 1)
	    {
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO;
	    }
#endif
	    p_item->UndoActionList(&action_list, ConnectionStopped);
	    break;

	 case MS_XCON_TYPE_IPTV_LIVE:
	     action_list.xcon_type = MS_XCON_TYPE_IPTV_LIVE;
	     action_list.actions_bit_map =
		 (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_RUNNING;

#ifdef HIJACK_CONNECTION_FOR_TESTING
	     if (ms_test_con_type_to_hijack == MS_XCON_TYPE_IPTV_LIVE && ms_test_enable_av == 1)
	     {
		 action_list.actions_bit_map |=
		     (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO |
		     (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO;
	     }
#endif

	     p_item->UndoActionList(&action_list, ConnectionStopped);
	     break;


	 case MS_XCON_TYPE_IPTV_RECORD:
	     action_list.actions_bit_map = (uint32_t)E_ITEM_IPTV_REC_ACT_START_RECORDING;
	     p_session = SESSION_MGR::GetSessionByXcon(h_media_connection);
	     if(p_session == NULL)
	     {
		 MS_ASSERT_ZERO("a session for this xcon was not found");
		 XERR_RAISE(ms_status, MS_STATUS_ERROR);
	     }
	     p_session->UndoActionList(h_media_connection, &action_list,ConnectionStopped);
	     break;

	 case MS_XCON_TYPE_PLAY_USER_CONTENT:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	     action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION;
	     p_item->DoActionList(&action_list, NULL, UserContentGetPositionBeforeStopCallback);
#endif
	     break;
	 case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	 case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	 case MS_XCON_TYPE_LOCAL_LIVE:
	 case MS_XCON_TYPE_SERVER_LIVE:
	 case MS_XCON_TYPE_SERVER_PLAYBACK:
	 case MS_XCON_TYPE_DISK_COPY:
	 case MS_XCON_TYPE_FILE_TRANSFER:
	 case MS_XCON_TYPE_IP_CLIENT_VOD:
	 case MS_XCON_TYPE_UDP_TO_DEMUX:
	     MS_ASSERT_ZERO("Media connection type is not supported");
	     XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during stop. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    h_media_connection,
	    MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(ms_status));
    }
}


/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleFree(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_DEVICEMAN_Activity activity)
/*!<
  \Description: Handle MS_FUSION::Free on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFree");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    /* clear the flag, as we didn't moved from stop to run */
	    ClearPositionFlags();
	    ms_status = HandleFreePlayback(h_media_connection, activity);
	    break;

	case MS_XCON_TYPE_LOCAL_RECORD:
	    ms_status = HandleFreeRecord(h_media_connection, activity);
	    break;

	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
#ifdef ENABLE_BDL
	    ms_status = HandleFreeBDLRecord(p_item, activity);
#else
		MS_ASSERT_ZERO("BDL connection type is not supported");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /* ENABLE_BDL */
	    break;

	case MS_XCON_TYPE_LIVE_TO_NET:
	    ms_status = MS_FUSION_LIVE_TO_NET::HandleFree(h_media_connection, activity);
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    ms_status = HandleFreePlaybackToNet(p_item, activity);
	    break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
#if (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))
	    ms_status = HandleFreePlaybackCAToNet(p_item, activity);
#else
	    MS_ASSERT_ZERO("PLAYBACK_CA_TO_NETWORK connection type is not supported");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    ms_status = HandleFreeTranscodePlayToNet(p_item, activity);
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    ms_status = HandleFreeVOD(p_item, activity);
	    break;
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
#ifdef ENABLE_ABR
	    ms_status = HandleFreeAbrLive(p_item, activity);
#endif
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
#ifdef ENABLE_SMOOTH_STREAMING
	    /* clear the flag, as we didn't moved from stop to run */
	    ClearPositionFlags();
	    HandleFreeSmoothStreaming(p_item, activity);
#endif
	    break;
	case MS_XCON_TYPE_SERVER_EXPORT:
	    ms_status = HandleFreeServerExport(p_item, activity);
	    break;
	case MS_XCON_TYPE_CLIENT_IMPORT:
	    /* clear the flag, as we didn't moved from stop to run */
	    ClearPositionFlags();
	    ms_status = HandleFreeClientImport(p_item, activity);
	    break;

	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    ms_status = HandleFreeStreamFromNet(p_item, activity);
	    break;

	case MS_XCON_TYPE_UDP_CLIENT:
	    ms_status = HandleFreeUDPClient(p_item, activity);
	    break;

	case MS_XCON_TYPE_IPTV_LIVE:
            ms_status = HandleFreeIPTVLive(p_item, activity);
            break;
	case MS_XCON_TYPE_IPTV_RECORD:
            ms_status = HandleFreeIPTVRecord(p_item, activity);
            break;

	case MS_XCON_TYPE_PLAY_USER_CONTENT:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    ClearPositionFlags();
	    ms_status = HandleFreePlayUserContent(p_item, activity);
#else
	    MS_ASSERT_ZERO("MS_ENABLE_PLAY_FROM_NON_TS not defined but MS_XCON_TYPE_PLAY_USER_CONTENT case reached");
#endif
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    MS_ASSERT_ZERO("Media connection type is not supported");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during free. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    h_media_connection,
	    MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	    activity,
	    Convert2MSMDevicemanStatus(ms_status));
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreePlayback(MCM_MEDIACONN_HANDLE h_media_connection,
                                     MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of playback on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreePlayback");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
#ifdef ENABLE_DYNAMIC
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);

#endif

    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

    if (NULL == p_item)
    {
	MS_ASSERT_ZERO("item with that playback xcon does not exist");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
#ifdef ENABLE_DYNAMIC

    if (NULL == p_splicer)
    {
	MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
#endif

    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
		/*(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID|
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		(uint32_t)E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |*/
		(uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING;

	    if (p_item->GetConnectionEncryptionType() == MS_CONNECTION_ENCRYPTION_TYPE_DRM)
	    {
		action_list.actions_bit_map |= (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_DRM_BUFFERS  ;
	    }

#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemUndoActionList(h_media_connection,
					  &action_list,
					  SplicerConnectionFreedBufferStream);
#else
	    p_item->UndoActionList(&action_list,
				ConnectionFreedBufferStream);
#endif
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY;
#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemUndoActionList(h_media_connection,
				       &action_list,
				       SplicerConnectionFreedClosedChunkInput);
#else

	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedChunkInput);
#endif
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_MDI;
#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemUndoActionList(h_media_connection,
					  &action_list,
					  SplicerConnectionFreedOpenMDI);
#else
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedOpenMDI);
#endif
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
		MS_ASSERT_ZERO("Make sure that E_ITEM_LOCAL_REC_ACT_PREPARE_DRM was not performed yet");
#endif
#ifndef MS_ENABLE_DRM
		MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_DRM;
#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemUndoActionList(h_media_connection,
					  &action_list,
					  SplicerConnectionFreedClosedDRMDevices);
#else
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedDRMDevices);
#endif
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeClientImport(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_DEVICEMAN_Free in the case of client-import on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeClientImport");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;


    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID|
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_FLUSH_BUFFERS |
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_BUFFERING;

	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedBufferStream);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_TO_PLAY;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedChunkInput);
	    break;


	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_MDI;
	    p_item ->UndoActionList(
				&action_list,
				ConnectionFreedOpenMDI);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeStreamFromNet(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of playback from network
  on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeStreamFromNet");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;


    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT|
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING;

#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
	    action_list.actions_bit_map += (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM;
#endif/*  defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM) */

	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedBufferStream);

	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedChunkInput);

	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
		MS_ASSERT_ZERO("Make sure that E_ITEM_LOCAL_REC_ACT_PREPARE_DRM was not performed yet");
#endif
#ifndef MS_ENABLE_DRM
		MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM;

	    p_item->UndoActionList(&action_list,
				   ConnectionFreedClosedDRMDevices);

	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback from net");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
#ifdef HIJACK_CONNECTION_FOR_TESTING
	    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_STREAM_FROM_NETWORK)
	    {
		/* the current hijack for stream from net is to use the regular
		   local playback MCM-MSM flow so this activity will be called,
		   so we just return a 'ok' playback */
		SendActivityResponseNfy(
		    (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		    MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
		    MSM_MC_ACT_OPEN_INDEX_FILES,
		    Convert2MSMDevicemanStatus(MS_STATUS_OK));
	    }
	    break;
#endif
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not relevant for the client side (there is no MDI)");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeUDPClient(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_DEVICEMAN_Free in the case of UDP client
  on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeUDPClient");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;


    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.xcon_type = MS_XCON_TYPE_UDP_CLIENT;
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING;

#ifdef HIJACK_CONNECTION_FOR_TESTING
	    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT && ms_test_enable_av == 1)
	    {
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
#endif
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedBufferStream);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_UDP_CLIENT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedChunkInput);
	    break;


	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in udp client ");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
#ifdef HIJACK_CONNECTION_FOR_TESTING
	if (ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT)
	{
	    /* the current hijack for stream from net is to use the regular
	       local playback MCM-MSM flow so this activity will be called,
	       so we just return a 'ok' playback */
	    SendActivityResponseNfy(
		(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
		MSM_MC_ACT_OPEN_INDEX_FILES,
		Convert2MSMDevicemanStatus(MS_STATUS_OK));
	}
	break;
#endif
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not relevant for the client side (there is no MDI)");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}
/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeIPTVLive(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_DEVICEMAN_Free in the case of UDP client
  on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeIPTVLive");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    XCONNECTION 	 xcon 	   = p_item->GetXconnection();
    SESSION 		*p_session = SESSION_MGR::GetSessionByXcon(xcon);

    /* sanity */
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_IPTV_LIVE);
    if(p_session == NULL)
    {
	MS_ASSERT_ZERO("a session for this xcon was not found");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    action_list.xcon_type = MS_XCON_TYPE_IPTV_LIVE;
    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING  |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_FINISH_PREPARE;

#ifdef HIJACK_CONNECTION_FOR_TESTING
	    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_IPTV_LIVE && ms_test_enable_av == 1)
	    {
		action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
#endif
	    p_session->UndoActionList(xcon,
		&action_list,
		ConnectionFreedBufferStream);

#ifdef ENABLE_VGC
	    /* Destrroy session of VGC ABR */
	    ms_status = MS_VGC::AbrSessionDestrroyObject(p_item);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC;

	    p_session->UndoActionList(xcon,
		&action_list,
		ConnectionFreedClosedChunkInput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in IPTV Live");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeIPTVRecord(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_DEVICEMAN_Free in the case of UDP client
  on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFreeIPTVRecord");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    XCONNECTION 	 xcon 	   = p_item->GetXconnection();
    SESSION 		*p_session = SESSION_MGR::GetSessionByXcon(xcon);
    /* sanity */
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_IPTV_RECORD);
    if(p_session == NULL)
    {
	MS_ASSERT_ZERO("a session for this xcon was not found");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    action_list.xcon_type = MS_XCON_TYPE_IPTV_RECORD;
    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_IPTV_REC_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_IPTV_REC_ACT_START_BUFFERING  |
		(uint32_t)E_ITEM_IPTV_REC_ACT_START_STREAMING ;

	    p_session->UndoActionList(xcon,
				      &action_list,
				      ConnectionFreedBufferStream);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_IPTV_REC_ACT_PREPARE_TO_STREAM;

	    p_session->UndoActionList(xcon,
				      &action_list,
				      ConnectionFreedClosedChunkInput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_IPTV_REC_ACT_PREPARE_TO_RECORD;

	    p_session->UndoActionList(xcon,
				      &action_list,
				   ConnectionFreedClosedDemuxOutput);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    /* MSM will call MS with this activity, in IPTV_RECORD we should do nothing, just returning an 'OK'callback */
	    SendActivityResponseNfy(
		(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
		MSM_MC_ACT_OPEN_INDEX_FILES,
		Convert2MSMDevicemanStatus(MS_STATUS_OK));
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#ifndef MS_ENABLE_DRM
	    MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.actions_bit_map = E_ITEM_IPTV_REC_ACT_ACT_PREPARE_DRM;

	    p_session->UndoActionList(xcon,
				      &action_list,
				   ConnectionFreedClosedDRMDevices);
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in IPTV Record");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeRecord(
    XCONNECTION 		xcon,
    MSM_DEVICEMAN_Activity  	activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of recording on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeRecord");

    MS_STATUS 		 ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST 	 action_list;
    SESSION 		*p_session = SESSION_MGR::GetSessionByXcon(xcon);

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_RECORD;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD;
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
	    action_list.actions_bit_map += (uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_DRM;
#endif/*  defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM) */

	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->UndoActionList(xcon, &action_list,ConnectionFreedClosedDemuxOutput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in record");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    /* MSM will call MS with this activity, in record we should do nothing, just returning an 'OK'callback */
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_RECORD;
	    action_list.actions_bit_map = 0;
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->UndoActionList(xcon, &action_list,ConnectionFreedOpenMDI);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
		MS_ASSERT_ZERO("Make sure that E_ITEM_LOCAL_REC_ACT_PREPARE_DRM was not performed yet");
#endif
#ifndef MS_ENABLE_DRM
		MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_RECORD;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_DRM;
	    if(p_session == NULL)
	    {
		MS_ASSERT_ZERO("a session for this xcon was not found");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    p_session->UndoActionList(xcon,
				      &action_list,
				      ConnectionFreedClosedDRMDevices);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

MS_STATUS MS_FUSION::HandleFreePlaybackToNet(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of playback_to_net on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreePlaybackToNet");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS          params;

    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.xcon_type 	= MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_BUFFERING |
		(uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING;

#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
	    action_list.actions_bit_map += (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_DRM;
#endif/*  defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) */
	    p_item->UndoActionList(&action_list,
				   ConnectionFreedBufferStream);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
		MS_ASSERT_ZERO("Make sure that E_ITEM_LOCAL_REC_ACT_PREPARE_DRM was not performed yet");
#endif

#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
	    action_list.xcon_type 	= MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_DRM;
	    p_item->UndoActionList(&action_list,
				   ConnectionFreedClosedDRMDevices);
#elif defined (MS_ENABLE_DRM_WITH_GPDMA)
	    SendActivityResponseNfy(
                (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
                MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
                MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
                Convert2MSMDevicemanStatus(MS_STATUS_OK));
#else
	    MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
	    SendActivityResponseNfy(
                (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
                MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
                MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
                Convert2MSMDevicemanStatus(MS_STATUS_ERROR));
#endif
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback to network");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:

	    /* in order to avoid race condition, where http request from
               the client arrives just before Close API, we'll reject client requests after Free */
            memset(&params, 0, sizeof(params));
	    SetItemParamShouldRejectClientRequest(&params, true);
	    p_item->UpdateParams(&params);

	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_MDI;
	    action_list.actions_bit_map |= (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_PLAY_TO_NET;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedOpenMDI);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

#if (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))
MS_STATUS MS_FUSION::HandleFreePlaybackCAToNet(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of playback_ca_to_net on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreePlaybackToNet");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_MDI;
	    p_item->UndoActionList(&action_list,
				   ConnectionFreedOpenMDI);

	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXIN;
	    p_item->UndoActionList(&action_list,
				   ConnectionFreedClosedChunkInput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXOUT;
	    p_item->UndoActionList(&action_list,
				   ConnectionFreedClosedDemuxOutput);
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.xcon_type 	= MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_MMAP_CHUNK_INPUT |
		                          (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_BUFFERING |
		                          (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_BUFFERING ;
	    p_item->UndoActionList(&action_list,
				   ConnectionFreedBufferStream);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DRM |
                                          (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_DRM_BUFFERS;
	    p_item->UndoActionList(&action_list,
				   ConnectionFreedClosedDRMDevices);
#else
	    MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
	    SendActivityResponseNfy(
                (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
                MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
                MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
                Convert2MSMDevicemanStatus(MS_STATUS_ERROR));
#endif
	    break;
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in playback to network");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;


	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif /* (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED)) */

MS_STATUS MS_FUSION::HandleFreeTranscodePlayToNet(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of transcode_playback_to_net on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeTranscodePlayToNet");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;

    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map =
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_BUFFERING |
		        (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedBufferStream);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedTranscodeOutputBuffer);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedChunkInput);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedOpenMDI);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedDRMDevices);
	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	    MS_ASSERT_ZERO("This activity cannot be used in transcode_playback_to_net");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeServerExport(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of stream export on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeServerExport");

    MS_STATUS ms_status = MS_STATUS_OK;
#ifdef MS_STREAM_EXPORT_FUSION
    ITEM_ACTION_LIST action_list;
#endif /*MS_STREAM_EXPORT_FUSION*/

    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
#ifdef MS_STREAM_EXPORT_FUSION
	    action_list.xcon_type = MS_XCON_TYPE_SERVER_EXPORT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedExportToNetwork);

#else
        MS_ASSERT_ZERO("This activity cannot be used in stream export");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /*MS_STREAM_EXPORT_FUSION*/
        break;
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in stream export");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


#ifdef ENABLE_BDL
/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeBDLRecord(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of recording on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeBDLRecord");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;


    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_BDL_RECORD;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedDemuxOutput);

	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in BDL record");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
        case MSM_MC_ACT_OPEN_CONTENT_FILE:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif /* ENABLE_BDL */

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeVOD(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Free in the case of VOD on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- activity : The current stage of the 'Free' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeVOD");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;


    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_VOD;
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_BUFFERING |
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedChunkInput);

	    break;

	case MSM_MC_ACT_PLAY_STREAM:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_VOD;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_VOD_ACT_START_STREAMING;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedStoppedSIStreaming);

	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    /* MSM will call MS with this activity, in client VOD to net we should do nothing, just returning an 'OK'callback */
	    SendActivityResponseNfy(
		(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
		MSM_MC_ACT_OPEN_INDEX_FILES,
		Convert2MSMDevicemanStatus(MS_STATUS_OK));
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be freed in VOD");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

#ifdef ENABLE_ABR
MS_STATUS MS_FUSION::HandleFreeAbrLive(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeAbrLive");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    action_list.xcon_type = p_item->GetXconType();

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedChunkInput);

	    /* Destrroy session of VGC ABR */
	    ms_status = MS_VGC::AbrSessionDestrroyObject(p_item);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* in ABR VOD need also to destroy tyhe VGC_PEC VOD session */
	    if(action_list.xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
            {
		ms_status = MS_VGC::AbrVodSessionDestrroyObject(p_item);
                MS_XERR_AB(ms_status == MS_STATUS_OK);
            }
	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE |
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING;

	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedBufferStream);

	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM;
	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedDRMDevices);
	    break;
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_INDEX_FILES:
#ifdef HIJACK_CONNECTION_FOR_TESTING
	    /* in MS testing env this activity will called to be freed in ABR live as we're hijackoinhg playback
	     so jus report OK status*/
	    SendActivityResponseNfy(
		(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
		MSM_MC_ACT_OPEN_INDEX_FILES,
		Convert2MSMDevicemanStatus(MS_STATUS_OK));
	    break;
#endif

	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be freed in ABR live");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandleFreeSmoothStreaming(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeSmoothStreaming");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;

    memset(&action_list, 0, sizeof(action_list));

    action_list.xcon_type = p_item->GetXconType();

    switch (activity)
    {
	case MSM_MC_ACT_BUFFER_STREAM:
	    if ((action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) ||
		(action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
	    {
		action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE |
		    E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_BUFFERING;
	    }
	    else if (action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
	    {
		action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_ABR_MODE |
		    E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_PREPARE;
	    }
	    else
	    {
		XDEBUG_ASSERT_ZERO("invalid connection type");
	    }

	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedBufferStream);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	    if ((action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) ||
		(action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
	    {
		action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM;
	    }
	    else
	    {
		MS_ASSERT_ZERO("invalid ABR-DRM connection");
	    }

	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedClosedDRMDevices);
	    break;
	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be freed in ABR live");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::SmoothStreamingHandleStop(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SmoothStreamingHandleStop");

    ITEM_ACTION_LIST action_list;

    memset(&action_list, 0, sizeof(action_list));

    action_list.xcon_type = p_item->GetXconType();

    if (XBOOLIFY(p_out_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_out_params->is_video_added)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER;
    }

    if (XBOOLIFY(p_out_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_out_params->is_audio_added)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER;
    }

    if (XBOOLIFY(p_out_params->uc_params.uc_params_bitmask &
                 (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED) &&
	p_out_params->uc_params.is_subs_added)
    {
        action_list.actions_bit_map |= (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_SUBTITLES;
    }

    if(action_list.actions_bit_map == 0 )
    {
	XDEBUG_WARN1_0("No audio,video or subtitles in stream ??? ");
    }

    action_list.actions_bit_map |=
	(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_PLAY;

    p_item->UndoActionList(&action_list, ConnectionStopped);

}

/*---------------------------------------------------------------------------*/
void MS_FUSION:: SmoothStreamingGetPositionBeforeStopCallback(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("SmoothStreamingGetPositionBeforeStopCallback");

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    PlayIsStoppedAndPositionSaved = XTRUE;
    CurrentDisplayPosition64 = p_out_params->pos.time_pos;

    SmoothStreamingHandleStop(p_item,p_out_params,result);
}

#endif
/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleClose(
    MCM_MEDIACONN_HANDLE h_media_connection)
/*!<
  \Description: Handle MS_FUSION::Close on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleClose");

    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_XCON_TYPE xcon_type;
    SESSION *p_session;
#ifdef ENABLE_STREAM_TO_NETWORK
    NET_REQUESTS_MGR* p_net_request_mgr;
#endif

#if defined(MS_STREAM_EXPORT_FUSION) || defined(MS_STREAM_IMPORT_FUSION)
    MS_STATUS status;
#endif /* MS_STREAM_EXPORT_FUSION || MS_STREAM_IMPORT_FUSION */

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
    }
    else  /* item exists  */
    {
	xcon_type = p_item->GetXconType();

	/* close shared planner resource */
#ifdef MS_STREAM_EXPORT_FUSION
    if (p_item->GetXconType() == MS_XCON_TYPE_SERVER_EXPORT)
    {
        XDEBUG_TRACE1_1("Closing server entry within ms_export. xconn=%d", h_media_connection);
	status = MS_EXPORT_RemoveConnEntry(h_media_connection);
        MS_ASSERT(status == MS_STATUS_OK);
    }
#endif /* MS_STREAM_EXPORT_FUSION */

#ifdef MS_STREAM_IMPORT_FUSION
    if (p_item->GetXconType() == MS_XCON_TYPE_CLIENT_IMPORT)
    {
        XDEBUG_TRACE1_1("Closing client entry within ms_export. xconn=%d", h_media_connection);
	status = MS_IMPORT_RemoveConnEntry(h_media_connection);
        MS_ASSERT(status == MS_STATUS_OK);
    }
#endif /* MS_STREAM_IMPORT_FUSION */

#ifdef ENABLE_STREAM_TO_NETWORK
    /* if there is a network-request entry, remove it */
    p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    p_net_request_mgr->RemoveRequestByXcon(p_item->GetXconnection());
    if(xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
    {
        MSM_SCI_SCSI_CACHE    sci_scsi_cache;

        /* Delete the fusion connection parameters container and any system object it may contain.
        This was needed for caching SCI/SCSI objects for detection PMT change */

        if (MS_STATUS_OK !=
                FCP_GetSciScsiCachedHandles(h_media_connection, &sci_scsi_cache))
        {
            XDEBUG_ERR1_0("FCP_GetSciScsiCachedHandles failed");
        }
        else
        {
            /* destroy cached objects */
            if (SYSTEMOBJECT_HANDLE_INVALID != sci_scsi_cache.active_sci)
            {
                (void) SYSTEMOBJECT_Delete(sci_scsi_cache.active_sci);
            }
            if (SYSTEMOBJECT_HANDLE_INVALID != sci_scsi_cache.active_scsi)
            {
                (void) SYSTEMOBJECT_Delete(sci_scsi_cache.active_scsi);
            }
            if (SYSTEMOBJECT_HANDLE_INVALID != sci_scsi_cache.unprocessed_sci)
            {
                (void) SYSTEMOBJECT_Delete(sci_scsi_cache.unprocessed_sci);
            }
        }


        FCP_DeleteConnection(h_media_connection);
    }
#endif
	if (xcon_type == MS_XCON_TYPE_LIVE_TO_NET)
	{
	    MS_FUSION_LIVE_TO_NET::HandleClose(h_media_connection);
	}
	/*handle closing of record/live to net through session  */
	else if((xcon_type == MS_XCON_TYPE_LOCAL_RECORD) ||
	   (xcon_type == MS_XCON_TYPE_IPTV_RECORD)      ||
	   (xcon_type == MS_XCON_TYPE_IPTV_LIVE))
	{
	    XDEBUG_TRACE1_0("closing item through session");
	    p_session = SESSION_MGR::GetSessionByXcon(h_media_connection);
	    MS_ASSERT(p_session != NULL);
	    p_session->DestroyItem(h_media_connection);
	    /*check if session is empty and destroy it*/
	    if(p_session->IsEmpty())
	    {
		XDEBUG_TRACE1_0("session is empty after destroying item - destroying session");
		SESSION_MGR::DeleteSession(p_session);
	    }
	}
	else /* close through item/splicer  */
	{
#ifdef ENABLE_DYNAMIC
	    MS_FUSION::HandleCloseDynamic(h_media_connection);
#else
	    p_item->ITEM::~ITEM();

	    if (ITEM_MGR::DeleteItem(p_item) != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("failed to delete item");
	    }

#endif
	}
    }

}

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleTruncateSegmentedDownload(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE truncate_type)
/*!<
  \Description: Handle MS_FUSION::HandleTruncateSegmentedDownload on the reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \*---------------------------------------------------------------------------*/
{
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_ACTION_LIST action_list ;

    /* Call item to perform truncate on the segmented download */
    action_list.xcon_type = MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD ;
    action_list.actions_bit_map = E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_TRUNCATE;
    if (truncate_type == MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE_POWER_CUT)
    {
	p_item->SetIsTruncateSegmenedDownloadInPowerCutState(XTRUE);
    }
    else
    {
	p_item->SetIsTruncateSegmenedDownloadInPowerCutState(XFALSE);
    }
    p_item->DoActionList(&action_list, NULL, TruncateSegmentedDownloadCB);
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleUpdateMSO(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE mso_handle)
/*!<
  \Description: Handle MS_FUSION::UpdateMediaSelectionObject on the
  reactor thread.
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mso_handle : handle to the media selection object.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUpdateMSO");

    XBOOL should_delete_systemobject = XTRUE ;
    SYSTEM_STATUS sys_stat;
    SYSTEMOBJECT_TYPE mso_type;
    MSM_DEVICEMAN_STATUS msm_devman_status = MSM_DEVICEMAN_STATUS_OK;

    sys_stat = SYSTEMOBJECT_GetType(mso_handle, &mso_type);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
	MS_ASSERT_ZERO("Unable to get system object type");
	XMSMERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

    /* handle object accroding to its type */
    switch (mso_type)
    {
	case SYSTEMOBJECT_TYPE_SPI: /* speed position info */
	case SYSTEMOBJECT_TYPE_AVI: /* advance frames */
	    MS_ASSERT_ZERO("-MS_API_MSO- This object type is obsolete. Please use ms_sp.h");
	    msm_devman_status = MSM_DEVICEMAN_STATUS_NOT_SUPPORTED;
	    break;

	case SYSTEMOBJECT_TYPE_SCI: /* service component info
				       (contains elementary streams info) */
 	    msm_devman_status = HandleSCIUpdateRequest(h_media_connection, mso_handle, &should_delete_systemobject);
	    break;

	case SYSTEMOBJECT_TYPE_DSI: /* delivery status (packet size) */
	case SYSTEMOBJECT_TYPE_ABRDSI: /* need to get the URL from this object if we don't have it yet */
	case SYSTEMOBJECT_TYPE_IPTVDSI: /* get the sorce,dest,and port of the udp multicast stream */
	    msm_devman_status = HandleDSIUpdateRequest(h_media_connection, mso_handle);
	    break;

	case SYSTEMOBJECT_TYPE_SCSI:
	    msm_devman_status = HandleSCSIUpdateRequest(h_media_connection, mso_handle, &should_delete_systemobject);
	    break;
	case SYSTEMOBJECT_TYPE_CASI:
	    msm_devman_status = HandleCASIUpdateRequest(h_media_connection, mso_handle);
	    break;
	case SYSTEMOBJECT_TYPE_DTI:	    /* DTI(Display target Info) */
	    msm_devman_status = HandleDTIUpdateRequest(h_media_connection, mso_handle);
            break;
	case SYSTEMOBJECT_TYPE_PSI:	    /*PAT and PMT Info */
	    msm_devman_status = HandlePSIUpdateRequest(h_media_connection, mso_handle, &should_delete_systemobject);
            break;
	case SYSTEMOBJECT_TYPE_RTI:
	    msm_devman_status = HandleRTIUpdateRequest(h_media_connection, mso_handle);
	    break;
	case SYSTEMOBJECT_TYPE_CONTI:
	    msm_devman_status = HandleCONTIUpdateRequest(h_media_connection, mso_handle, &should_delete_systemobject);
	    break;
#if  defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (ENABLE_ABR)
    case SYSTEMOBJECT_TYPE_CAPI:
        msm_devman_status = HandleCAPIUpdateRequest(h_media_connection, mso_handle);
        break;
#endif
	default:
	    XDEBUG_WARN1_2("-MS_API_MSO- hMC=0x%x media streamer is ignoring system object with type=%x",
			   h_media_connection,
			   mso_type);
	    /* no need to raise error */
	    break;
    }

XDEBUG_EXIT_POINT:
    /*
      it is the responsibility of the recipient of the system object to
      delete it - we therefore now delete the object
    */
    if (XTRUE == should_delete_systemobject)
    {
    SYSTEMOBJECT_Delete(mso_handle);
    }
    if (msm_devman_status != MSM_DEVICEMAN_STATUS_OK)
    {
	/* If the object we receive is erroneous, there is not much we can
	   do about it - asserting and ignoring */
	XDEBUG_ERR1_0("Received erroneous Media Status Object");
	MS_ASSERT_ZERO("Received erroneous Media Status Object");
    }
}

#ifdef ENABLE_TRANSCODING
/*---------------------------------------------------------------------------*/
bool MS_FUSION::IsAffectedByPmtChange(
        _in_ MCM_MEDIACONN_HANDLE h_media_connection,
        _in_ MSM_SCI_SCSI_CACHE   sci_scsi_cache,
        _in_ uint32_t             *new_esi_ids_array,
        _in_ uint32_t             new_esi_ids_array_length)
{
    bool                  is_affected_by_pmt_change = false;
    VIDEO_AUDIO_INFO      current_video_audio_info;
    uint32_t              current_esi_ids_array[MAX_SELECTED_COMPONENTS];
    uint32_t              current_esi_ids_array_length = MAX_SELECTED_COMPONENTS;
    VIDEO_AUDIO_INFO      new_video_audio_info;
    MSM_DEVICEMAN_STATUS  msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("IsAffectedByPmtChange");

    /* checks if first SCI */
    if (SYSTEMOBJECT_HANDLE_INVALID == sci_scsi_cache.active_sci)
    {
        XDEBUG_TRACE1_2("-MS_API_MSO- hMC=0x%x first SCI object received - object handle 0x%x",
                        h_media_connection,
                        sci_scsi_cache.unprocessed_sci);

        is_affected_by_pmt_change = false;
    }

    /* parse info from new SCI */
    else if (!SYSTEM_STATUS_IS_OK(
		 GetVideoAudioInfoFromSciObject(sci_scsi_cache.unprocessed_sci,
						new_esi_ids_array,
						new_esi_ids_array_length,
						&new_video_audio_info)))
    {
        MS_ASSERT_ZERO("-MS_API_MSO- Failed to parse SCI object");
        XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

    /* parse info from current active SCI&SCSI */
    else if (SYSTEMOBJECT_STATUS_OK !=
                SYSTEMOBJECT_GetIntegerArray(sci_scsi_cache.active_scsi,
                                             SYSTEMOBJECT_SCSI_PROPID_IA_COMPONENT_IDS,
                                             current_esi_ids_array,
                                             &current_esi_ids_array_length))
    {
        XMSMERR_RAISE(msm_deviceman_status,MSM_DEVICEMAN_STATUS_ERROR);
    }
    else if (!SYSTEM_STATUS_IS_OK(
                    GetVideoAudioInfoFromSciObject(sci_scsi_cache.active_sci,
                                                   current_esi_ids_array,
                                                   current_esi_ids_array_length,
						   &current_video_audio_info)))
    {
        MS_ASSERT_ZERO("-MS_API_MSO- Failed to parse SCI object");
        XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

    else
    {
	XDEBUG_TRACE1_9("-MS_API_MSO- hMC=0x%x currently active SCI object info: "
                        "video_found=%s, audio_found=%s, pcr_found=%s, "
                        "video_pid=%d, audio_pid=%d, pcr_pid=%d, video_enc_type=%s, audio_enc_type=0x%x ",
                        h_media_connection,
                        XBOOL_TO_STRING(current_video_audio_info.video_found),
                        XBOOL_TO_STRING(current_video_audio_info.audio_found),
                        XBOOL_TO_STRING(current_video_audio_info.pcr_found),
                        current_video_audio_info.video_pid,
                        current_video_audio_info.audio_pid,
                        current_video_audio_info.pcr_pid,
                        (current_video_audio_info.video_enc_type == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO ?
			 "SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO" :
			 "SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO"),
                        current_video_audio_info.audio_enc_type);

        XDEBUG_TRACE1_9("-MS_API_MSO- hMC=0x%x new SCI object info: "
                        "video_found=%s, audio_found=%s, pcr_found=%s, "
                        "video_pid=%d, audio_pid=%d, pcr_pid=%d, video_enc_type=%s, audio_enc_type=0x%x ",
                        h_media_connection,
                        XBOOL_TO_STRING(new_video_audio_info.video_found),
                        XBOOL_TO_STRING(new_video_audio_info.audio_found),
                        XBOOL_TO_STRING(new_video_audio_info.pcr_found),
                        new_video_audio_info.video_pid,
                        new_video_audio_info.audio_pid,
                        new_video_audio_info.pcr_pid,
                        (new_video_audio_info.video_enc_type == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO ?
                                "SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO" :
                                "SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO"),
                        new_video_audio_info.audio_enc_type);

        /* *
         * PMT change will effect MS behavior, in the following cases:
         *  - Number of Elementray Streams changed.
         *  - The audio, video or PCR PID of the currently selected ES changed.
         *  - The audio or video format of currently selected ES changed.
         *
	 */
        if (current_esi_ids_array_length != new_esi_ids_array_length)
        {
            XDEBUG_TRACE1_2("-MS_API_MSO- hMC=0x%x new SCI object has different number of Elementary Streams",
                            h_media_connection,
                            sci_scsi_cache.unprocessed_sci);

            is_affected_by_pmt_change = true;
        }
        /* audio PIDs */
        else if ((new_video_audio_info.audio_found != current_video_audio_info.audio_found) ||
		 (new_video_audio_info.audio_pid != current_video_audio_info.audio_pid))
        {
            XDEBUG_TRACE1_1("-MS_API_MSO- hMC=0x%x new SCI object has different audio PID selected",
                            h_media_connection);

            is_affected_by_pmt_change = true;
        }
        /* video PIDs */
        else if ((new_video_audio_info.video_found != current_video_audio_info.video_found) ||
		 (new_video_audio_info.video_pid != current_video_audio_info.video_pid))
        {
            XDEBUG_TRACE1_1("-MS_API_MSO- hMC=0x%x new SCI object has different video PID selected",
                            h_media_connection);

            is_affected_by_pmt_change = true;
        }
        /* PCR PIDs */
        else if ((new_video_audio_info.pcr_found != current_video_audio_info.pcr_found) ||
		 (new_video_audio_info.pcr_pid != current_video_audio_info.pcr_pid))
        {
            XDEBUG_TRACE1_1("-MS_API_MSO- hMC=0x%x new SCI object has different PCR PID selected",
                            h_media_connection);

            is_affected_by_pmt_change = true;
        }
        else if ((new_video_audio_info.video_enc_type != current_video_audio_info.video_enc_type) ||
		 (new_video_audio_info.audio_enc_type != current_video_audio_info.audio_enc_type))
        {
            XDEBUG_TRACE1_1("-MS_API_MSO- hMC=0x%x new SCI object has different audio or video encoding format",
                            h_media_connection);

            is_affected_by_pmt_change = true;
        }
        else
        {
            /* PMT change has no effect (e.g: a pid change happened in a non selected ES) */
            XDEBUG_TRACE1_1("-MS_API_MSO- hMC=0x%x not affected by PMT change",
                            h_media_connection);

            is_affected_by_pmt_change = false;
        }
    }
XDEBUG_EXIT_POINT:
    if (SYSTEM_STATUS_IS_OK(msm_deviceman_status) == false)
    {
	is_affected_by_pmt_change = false;
    }
    return is_affected_by_pmt_change;
}

/*---------------------------------------------------------------------------*/
#undef STAT
#define  STAT Static
MSM_DEVICEMAN_STATUS MS_FUSION::HandleSCSIForTranscoding(
        MCM_MEDIACONN_HANDLE h_media_connection,
        SYSTEMOBJECT_HANDLE  scsi_handle,
	XBOOL                *p_should_delete_object)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSCSIForTranscoding");

    MSM_SCI_SCSI_CACHE    sci_scsi_cache;
    MSM_DEVICEMAN_STATUS  msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    uint32_t              sci_version;
    uint32_t              scsi_version;
    uint32_t              components_array[MAX_SELECTED_COMPONENTS];
    uint32_t              num_elems = MAX_SELECTED_COMPONENTS;
    ITEM_ACTION_LIST      action_list;
    ITEM                  *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

    XDEBUG_TRACE1_0("IN");

    *p_should_delete_object = XTRUE;

    /* retreive cached SCI&SCSI objects */
    if (MS_STATUS_OK !=
            FCP_GetSciScsiCachedHandles(h_media_connection, &sci_scsi_cache))
    {
        XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    /* version check between SCI and SCSI objects*/
    if (SYSTEMOBJECT_STATUS_OK !=
            SYSTEMOBJECT_GetInteger(sci_scsi_cache.unprocessed_sci,
                                    SYSTEMOBJECT_SCI_PROPID_I_VERSION,
                                    &sci_version))
    {
        XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    else if (SYSTEMOBJECT_STATUS_OK !=
            SYSTEMOBJECT_GetInteger(scsi_handle,
                                    SYSTEMOBJECT_SCSI_PROPID_I_VERSION,
                                    &scsi_version))
    {
        XMSMERR_RAISE(msm_deviceman_status,MSM_DEVICEMAN_STATUS_ERROR);
    }
    else if (sci_version != scsi_version)
    {
        /* this is not an error situation */
        XDEBUG_TRACE1_0("-MS_API_MSO- SCI and SCSI versions don't match - ignoring SCSI object");
    }


    /* get selected component IDs from scsi (identify selected Elementary Streams)*/
    else if (SYSTEMOBJECT_STATUS_OK !=
                SYSTEMOBJECT_GetIntegerArray(scsi_handle,
                                             SYSTEMOBJECT_SCSI_PROPID_IA_COMPONENT_IDS,
                                             components_array,
                                             &num_elems))
    {
        XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

    /* check whether MS should be affected by the PMT change */
    else if (IsAffectedByPmtChange(h_media_connection, sci_scsi_cache, components_array, num_elems))
    {
        XDEBUG_TRACE1_0("-MS_API_MSO- PMT change has effect. do action");

        /* trigger action list to handle it */
        action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
        action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_PMT_CHANGE;
        p_item->DoActionList(&action_list, NULL, ObjectHanldeDone);
    }
    else
    {
        XDEBUG_TRACE1_2("-MS_API_MSO- hMC=0x%x ignore PMT change. cache SCSI object handle (0x%x) "
                "for detecting further PMT change", h_media_connection, scsi_handle);

        /* destroy old objects */
        (void) SYSTEMOBJECT_Delete(sci_scsi_cache.active_sci);
        (void) SYSTEMOBJECT_Delete(sci_scsi_cache.active_scsi);

        /* update cached objects */
        sci_scsi_cache.active_sci  = sci_scsi_cache.unprocessed_sci;
        sci_scsi_cache.active_scsi = scsi_handle;
        sci_scsi_cache.unprocessed_sci =  SYSTEMOBJECT_HANDLE_INVALID;

        FCP_SetSciScsiCachedHandles(h_media_connection, sci_scsi_cache);
        *p_should_delete_object = XFALSE;
    }


    XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}
#undef STAT
#define  STAT

#endif /* ENABLE_TRANSCODING */

/*---------------------------------------------------------------------------*/
#undef STAT
#define  STAT Static
MSM_DEVICEMAN_STATUS MS_FUSION::UpdateItemFromSCIObject(
    _in_ MCM_MEDIACONN_HANDLE h_media_connection,
    _in_ SYSTEMOBJECT_HANDLE  mso_handle,
    _in_ uint32_t *p_esi_ids_array,
    _in_ int esi_ids_array_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateItemFromSCIObject");

    SYSTEM_STATUS         sys_stat;
    VIDEO_AUDIO_INFO      video_audio_info;
    ITEM_VARIABLE    	  item_var;
    uint32_t              current_video_pid = MS_INVALID_PID;
    uint32_t              current_audio_pid = MS_INVALID_PID;
    ITEM_PARAMS           params;
    ITEM                 *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MSM_DEVICEMAN_STATUS  msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;

    /* create the param bag */
    memset(&params, 0, sizeof(params));

    /* retrieve audio and video info */
    sys_stat = GetVideoAudioInfoFromSciObject(mso_handle,
	p_esi_ids_array,
	esi_ids_array_length,
					      &video_audio_info);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
	MS_ASSERT_ZERO("-MS_API_MSO- Failed to parse SCI object");
	XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    XDEBUG_TRACE1_6("-MS_API_MSO- hMC=0x%x SCI object received: "
		    "video_found=%s, audio_found=%s, "
		    "video_pid=%d, audio_pid=%d, enc_type=%s ",
		    h_media_connection,
		    XBOOL_TO_STRING(video_audio_info.video_found),
		    XBOOL_TO_STRING(video_audio_info.audio_found),video_audio_info.video_pid,
		    video_audio_info.audio_pid,
		    (video_audio_info.video_enc_type ==
		     SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO ?
		     "SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO" :
		     "SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO"));

    /* get rthe current pids in order to check ifthere was pids
       change */
	    p_item->GetVariable(
		     E_ITEM_VAR_TYPE_VIDEO_PID,
		     &item_var);
    current_video_pid = item_var.u.video_pid.pid;

	    p_item->GetVariable(
		     E_ITEM_VAR_TYPE_AUDIO_PID,
		     &item_var);
    current_audio_pid = item_var.u.audio_pid.pid;

    if ((IsInVideoPIDChange == XTRUE) ||
	(IsInAudioPIDChange == XTRUE))
    {
	/* do not clear the flags of video/audio PID change.
	   If we got few changes, one after another, we want to remember that
	   there was a change and we want to make the change for the last PID
	   that was given.
	   The only wierd scenario will be if we got 3 SCI objects, with:
	   PID X, then PID Y, then PID X again - in this case we will perform a
	   PID change (jump at Run), but maybe this jump shouldn't happen - since
	   we're really back to the original PID. */
	XDEBUG_WARN1_4("Got another SCI object when already at PMT change!!! "
		       "IsInVideoPIDChange=%s, IsInAudioPIDChange=%s, current_video=%d, "
		       "current_audio=%d.",
		       XBOOL_TO_STRING(IsInVideoPIDChange),
		       XBOOL_TO_STRING(IsInAudioPIDChange),
		       current_video_pid,
		       current_audio_pid);
    }

    /* initialize video params */
    if (video_audio_info.video_found == XTRUE)
    {
	/* if there was another valid video pid - consider it as
	   video pid change.

	   Note that if video was ADDED, there is no video PID change, because
	   On start playback we will always have Video PID added, and we should
	   not jump at this case! */
	if ((current_video_pid != MS_INVALID_PID) &&
                (video_audio_info.video_pid != current_video_pid))
	{
	    /* do not allow video PID change if we're not at
	       stop playback.
	       In this case, don't even change the PID's at item:
	       a. in order to support case that we get the SCI with video PID change
	       twice: once before the connection stop, and one after.
	       b. we are not allowed to change the Video PID while running, since all
	       the ranges from CA Range are on the old PID, and we do not call refresh
	       when running. */
	    if (IsPlaybackRunning == XTRUE)
	    {
		MS_ASSERT_ZERO("WP895.3: Got Video PID change when playback is not stopped! "
			       "cannot handle the PID change!");
		XERR_GO(IsPlaybackRunning != XTRUE);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("In video PID change!");
		IsInVideoPIDChange = XTRUE;
	    }
	}

	/* add encoding and pid. */
	params.params_bit_mask |=
	    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED |
	    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING |
	    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;

	params.is_video_added = XTRUE;
        switch (video_audio_info.video_enc_type)
	{
	    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO:
		params.video_enc_type = E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
		break;
	    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO:
		params.video_enc_type = E_ITEM_VIDEO_ENCODING_TYPE_MPEG4;
		break;
	    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_VIDEO:
	    default:
		MS_ASSERT_ZERO("Illegal video encoding (MPEG1)");
		params.video_enc_type = E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
		break;
	}
        params.video_pid = (uint16_t)video_audio_info.video_pid;
    }
    else /* video not found */
    {
	if (current_video_pid != MS_INVALID_PID)
	{
	    /* we have a video pid, that does not exist any more
	       in the new SCI object - remove the video from item
	       and mark it as video pid change */

	    params.params_bit_mask |=
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED |
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;
	    params.is_video_added = XFALSE;
	    params.video_pid = ITEM_INVALID_PID;

	    if (IsPlaybackRunning == XTRUE)
	    {
		MS_ASSERT_ZERO("WP895.1: Video PID removed when playback is not stopped! "
			       "cannot handle the PID change!");
		XERR_GO(IsPlaybackRunning != XTRUE);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("video PID removed. consider it video PID change");
		IsInVideoPIDChange = XTRUE;
	    }
	}
    } /* video found */

    /* initialize audio params */
    if (video_audio_info.audio_found == XTRUE)
    {
	/* if there was another
	   audio pid - consider it as video pid change
	   @note if audio was added, this is not audio change
	   since at start playback we should not jump (and do not
	   have the position) */
	if ((current_audio_pid != MS_INVALID_PID) &&
                (video_audio_info.audio_pid != current_audio_pid))
	{
	    IsInAudioPIDChange = XTRUE;
	}

	/* add pid */
	params.params_bit_mask |=
	    (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED |
	    (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
	params.is_audio_added = XTRUE;
        params.audio_pid = (uint16_t)video_audio_info.audio_pid;
    }
    else  /* audio not found */
    {
	if (current_audio_pid != MS_INVALID_PID)
	{
	    params.params_bit_mask |=
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED |
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
	    params.is_audio_added = XFALSE;
	    params.audio_pid = ITEM_INVALID_PID;

	    IsInAudioPIDChange = XTRUE;
	}
    }  /* video found */

    if ((params.video_pid == ITEM_INVALID_PID) &&
	(params.audio_pid == ITEM_INVALID_PID))
    {
	XDEBUG_WARN1_0("SCI object with no Audio and no Video!!");
    }

    /* pass to item to keep, if anything changed */
    if (params.params_bit_mask != 0)
    {
	XDEBUG_TRACE1_0("SCI Object parsed: going to update changes.");
		p_item->UpdateParams(&params);
    }
    else
    {
	XDEBUG_TRACE1_0("SCI Object parsed, but there are no changes.");
    }

    msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

/*---------------------------------------------------------------------------*/
MSM_DEVICEMAN_STATUS MS_FUSION::HandleSCIUpdateRequest(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE  mso_handle,
    XBOOL * should_delete_object)
/*!<
  \Description: Handle MS_DEVICEMAN_UpdateMediaSelectionObject on the
  reactor thread in the case that the object type is SCI
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mso_handle : handle to the media selection object.
  \- should_delete_object : tells the upper level if it should delete the object
     or not.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSCIUpdateRequest");

    ITEM                 *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MSM_DEVICEMAN_STATUS  msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    MSM_SCI_SCSI_CACHE    sci_scsi_cache;

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
#ifdef ENABLE_DYNAMIC
    if (XTRUE == IsSubstitutionMCon(h_media_connection))
    {
	FCP_SetMSOHandle(h_media_connection,mso_handle);
	*should_delete_object = XFALSE ;
    }
    else
#endif
    {
	*should_delete_object = XTRUE ;

	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
            case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
            case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_SERVER_EXPORT:
		msm_deviceman_status = UpdateItemFromSCIObject(h_media_connection,mso_handle, NULL, 0);
		XERR_GO(MSM_DEVICEMAN_STATUS_OK == msm_deviceman_status) ;
            break;

        case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:

	    msm_deviceman_status = UpdateItemFromSCIObject(h_media_connection,mso_handle, NULL, 0);
            XERR_GO(MSM_DEVICEMAN_STATUS_OK == msm_deviceman_status);

	    /* cache the SCI object for detection influential PMT change */
            FCP_GetSciScsiCachedHandles(h_media_connection, &sci_scsi_cache);
            sci_scsi_cache.unprocessed_sci = mso_handle;
            FCP_SetSciScsiCachedHandles(h_media_connection, sci_scsi_cache);
            XDEBUG_TRACE1_2("-MS_API_MSO- hMC=0x%x SCI cached for detecting PMT change - object handle 0x%x",
                            h_media_connection,
                            mso_handle);
	    *should_delete_object = XFALSE;
		break;

	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LIVE_TO_NET:
            case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
		XDEBUG_TRACE1_0("-MS_API_MSO- Ignoring SCI object");
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid Media connection type");
		XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
		break;
	}
    }
    msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

/*---------------------------------------------------------------------------*/
MSM_DEVICEMAN_STATUS MS_FUSION::HandleDTIUpdateRequest(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE  mso_handle)
/*!<
  \Description: Handle MS_DEVICEMAN_UpdateMediaSelectionObject on the
  reactor thread in the case that the object type is DTI(Display target Info)
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mso_handle : handle to the media selection object.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDTIUpdateRequest");

    ITEM                 	*p_item 	      = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_PARAMS                  params;
    MSM_DEVICEMAN_STATUS  	 msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    MS_STATUS                    ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST    	 action_list;

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

    memset(&params, 0, sizeof(params));
    action_list.actions_bit_map = 0;
    action_list.xcon_type 	= p_item->GetXconType();

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LIVE_TO_NET:
	    /* we must pass the params here in order to avoid allocation on the stack twice item params */
	    ms_status = MS_FUSION_LIVE_TO_NET::HandleDTIUpdateRequest(h_media_connection, mso_handle, &params);
	    if (ms_status != MS_STATUS_OK)
	    {
		XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_SOCKET_PRIORITY;

	    ms_status = ParseDtiObject(mso_handle,
				       p_item,
				       &params);
	    if (ms_status != MS_STATUS_OK)
	    {
		XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }
	    break;

        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_SOCKET_PRIORITY;

	    ms_status = ParseDtiObject(mso_handle,
				       p_item,
				       &params);
	    if (ms_status != MS_STATUS_OK)
	    {
		XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }
	    break;

	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_SOCKET_PRIORITY;

	    ms_status = ParseDtiObject(mso_handle,
				       p_item,
				       &params);
	    if (ms_status != MS_STATUS_OK)
	    {
		XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }
	    break;

	    break;
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    XDEBUG_WARN1_0("-MS_API_MSO- Ignoring DTI object");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    break;
    }

    /* update the param here immidiatey even that we arte going to pass them in the action list below,
       that in order to avoid some reaise condition that in some cases these param asre used by APIs (PrepareLiveToNet).
       so we need them to be updated without waiting the item action list Q*/
    if (p_item->GetXconType() != MS_XCON_TYPE_LIVE_TO_NET)
    {
    p_item->UpdateParams(&params);

    if (action_list.actions_bit_map != 0)
	{
	    p_item->DoActionList(&action_list, &params, ObjectHanldeDone);
	}
    }

XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

/*---------------------------------------------------------------------------*/
MSM_DEVICEMAN_STATUS MS_FUSION::HandleRTIUpdateRequest(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE  mso_handle)
/*!<
  \Description: Handle MS_DEVICEMAN_UpdateMediaSelectionObject on the
  reactor thread in the case that the object type is RTI(Record target Info)
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mso_handle : handle to the media selection object.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRTIUpdateRequest");

    ITEM                 	*p_item 	      = ITEM_MGR::GetItemByXcon(h_media_connection);
    MSM_DEVICEMAN_STATUS  	 msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    ITEM_VARIABLE                item_var ;

    XDEBUG_TRACE1_1("mso_handle = %d", mso_handle);

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    msm_deviceman_status = GetRecordTargetInfoAndUpdateItemParams(mso_handle, p_item);
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
	    if (item_var.u.is_horizontal_client.value == true) /* DLNA client */
	    {
		msm_deviceman_status = GetRecordTargetInfoAndUpdateItemParams(mso_handle, p_item);
	    }
	    else
	    {
		XDEBUG_WARN1_0("-MS_API_MSO- Ignoring RTI object");
            }
	    break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    XDEBUG_WARN1_0("-MS_API_MSO- Ignoring RTI object");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    break;
    }
XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

MSM_DEVICEMAN_STATUS MS_FUSION::GetRecordTargetInfoAndUpdateItemParams(
    SYSTEMOBJECT_HANDLE  mso_handle,
    ITEM                *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("GetRecordTargetInfoAndUpdateItemParams");
    ITEM_PARAMS                  params;
    uint32_t  			 is_rb_recording       = 0;
    MSM_DEVICEMAN_STATUS  	 msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    SYSTEM_STATUS                sys_stat;

    memset(&params, 0, sizeof(params));
	    /* extract record target from RTI object */
	    sys_stat = SYSTEMOBJECT_GetInteger(mso_handle,
					       SYSTEMOBJECT_RTI_PROPID_I_REVIEW_BUFFER,
					       &is_rb_recording);
	    if (!SYSTEM_STATUS_IS_OK(sys_stat))
	    {
		MS_ASSERT_ZERO("Failed to parse record_target from RTI object");
		XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }

	    XDEBUG_TRACE1_1("Got record_target. is_rb_recording=%d",is_rb_recording);
	    params.net_descriptors.is_rb_recording = is_rb_recording;
	    /* update the params on event manager thread */
	    params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_RECORD_TARGET_INFO;
	    p_item->UpdateParams(&params);

XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

/*---------------------------------------------------------------------------*/
MSM_DEVICEMAN_STATUS MS_FUSION::HandlePSIUpdateRequest(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE    mso_handle,
    XBOOL                 *should_delete_object)
/*!<
  \Description: Handle MS_DEVICEMAN_UpdateMediaSelectionObject on the
  reactor thread in the case that the object type is PSI
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mso_handle : handle to the media selection object.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePSIUpdateRequest");

    ITEM                 	*p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_PARAMS                  params;
    ITEM_ACTION_LIST    	 action_list;
    MSM_DEVICEMAN_STATUS  	 msm_deviceman_status = MSM_DEVICEMAN_STATUS_ERROR;
    ITEM_VARIABLE                item_var ;

    XDEBUG_TRACE1_1("mso_handle = %d", mso_handle);
    *should_delete_object = XTRUE; /* by default */
    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    memset(&params, 0, sizeof(params));
    action_list.actions_bit_map = 0;

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    *should_delete_object = XFALSE; /* will be done by item */
	    SetPatPmtObjParam(mso_handle, &params);
	    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_PAT_PMT;

	    p_item->DoActionList(&action_list, &params, ObjectHanldeDone);

	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
            if (item_var.u.is_horizontal_client.value == true) /* DLNA client */
	    {
		*should_delete_object = XFALSE; /* will be done by item */
		SetPatPmtObjParam(mso_handle, &params);
		action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_UPDATE_PAT_PMT;

		p_item->DoActionList(&action_list, &params, ObjectHanldeDone);
	    }
	    else
	    {
		XDEBUG_WARN1_0("-MS_API_MSO- Ignoring PSI object");
	    }
            break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    XDEBUG_WARN1_0("-MS_API_MSO- Ignoring PSI object");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    break;
    }
    msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;

XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

void MS_FUSION::SetPatPmtObjParam(
    SYSTEMOBJECT_HANDLE  mso_handle,
    ITEM_PARAMS * p_params)
{
    /* extraction of the PAT and PMT sections will be done by item via the callback function */
    p_params->net_descriptors.pat_pmt_obj.handle = mso_handle;
    p_params->net_descriptors.pat_pmt_obj.extract_data_cb = ExtractPatPmtFromHandleCallback;
    p_params->net_descriptors.pat_pmt_obj.delete_handle_cb = DeleteObjHandleCallback;
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_PAT_PMT_OBJ;
}

MS_STATUS MS_FUSION::ExtractPatPmtFromHandleCallback(
    _in_ int            handle,
    _out_ char			*pat_data,
    _in_out_ XULONG		*pat_section_size,
    _out_ char			*pmt_data,
    _in_out_ XULONG		*pmt_section_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ExtractPatPmtFromHandleCallback");
    MS_STATUS 			ms_status = MS_STATUS_ERROR;
    SYSTEM_STATUS		sys_stat;

    XDEBUG_TRACE1_1("handle = %d", handle);
    sys_stat = SYSTEMOBJECT_GetByteArray(handle,
					 SYSTEMOBJECT_PSI_PROPID_BA_PAT,
					 (uint8_t*)pat_data,
					 (uint32_t*)pat_section_size);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    sys_stat = SYSTEMOBJECT_GetByteArray (handle,
					  SYSTEMOBJECT_PSI_PROPID_BA_PMT,
					  (uint8_t*)pmt_data,
					  (uint32_t*)pmt_section_size);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    return ms_status;
}

void MS_FUSION::DeleteObjHandleCallback(
    _in_ int            handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DeleteObjHandleCallback");
    XDEBUG_TRACE1_1("handle = %d", handle);
    SYSTEMOBJECT_Delete(handle);
}







/*---------------------------------------------------------------------------*/
MSM_DEVICEMAN_STATUS MS_FUSION::HandleCONTIUpdateRequest(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE    mso_handle,
    XBOOL                 *should_delete_object)
/*!<
  \Description: Handle MS_DEVICEMAN_UpdateMediaSelectionObject on the
  reactor thread in the case that the object type is CONTI(Content Information -
  contentFormat (MIME type) and additionalInfo (DLNA flags))
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mso_handle : handle to the media selection object.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCONTIUpdateRequest");

    ITEM                 	*p_item 	      = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_PARAMS                  params;
    ITEM_ACTION_LIST    	 action_list;
    MSM_DEVICEMAN_STATUS  	 msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    memset(&params, 0, sizeof(params));
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    /* need to add if of horizontal_client */
	    /* extract content format and features will be done by item via the callback function */
	    params.net_descriptors.content_info_obj.handle = mso_handle;
	    params.net_descriptors.content_info_obj.extract_data_cb = ExtractContentInfoFromHandleCallback;
	    params.net_descriptors.content_info_obj.delete_handle_cb = DeleteObjHandleCallback;
	    params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_CONTENT_INFO_OBJ;

	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_UPDATE_CONTENT_INFO;

	    *should_delete_object = XFALSE; /* will be deleted by item */
	    p_item->DoActionList(&action_list, &params, ObjectHanldeDone);

	    break;

    case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    XDEBUG_WARN1_0("-MS_API- Ignoring CONTI object");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    break;
    }
XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

#if  defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (ENABLE_ABR)
/*---------------------------------------------------------------------------*/
MSM_DEVICEMAN_STATUS MS_FUSION::HandleCAPIUpdateRequest(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE  mso_handle)
/*!<
  \Description: Handle MS_FUSION::UpdateMediaSelectionObject on the
  reactor thread in the case that the object type is CAPI
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mso_handle : handle to the media selection object.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCAPIUpdateRequest");

    SYSTEM_STATUS        sys_stat;
    ITEM_PARAMS          params;
    ITEM                 *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_STATUS            ms_status = MS_STATUS_OK;
    MSM_DEVICEMAN_STATUS msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    char hfecm_packet_title[64];

    if (p_item == NULL)
    {
        MS_ASSERT_ZERO("item with that xcon does not exist");
        XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    memset(&params, 0, sizeof(params));
    switch (p_item->GetXconType())
    {
        case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
        case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
            /* We only expect a CAPI object for LIVE or VOD ABR connections */
            /* From the CAPI we will take the ASSET_ID, HFECM, SECURITY_TOKEN and CONTENT_PROTECTION fields, and store them
             * until the DSI object is received for the connection. */

            /* get the ASSET_ID from the CAPI and put it on the param to pass to item - This is a blob*/
            params.drm_identifier_info.asset_identifier_len = DRM_CLIENT_LICENSE_IDENTIFIER_LEN;
            sys_stat = SYSTEMOBJECT_GetBlob(mso_handle,
                    SYSTEMOBJECT_CAPI_PROPID_BLOB_ASSET_ID,
                    (uint8_t*)params.drm_identifier_info.asset_identifier,
                    (uint32_t*)&params.drm_identifier_info.asset_identifier_len);

            if (!SYSTEM_STATUS_IS_OK(sys_stat))
            {
                MS_ASSERT_ZERO("Failed to get the asset id from the CAPI object");
                XERR_RAISE(ms_status, MS_STATUS_ERROR);
            }
            else
            {
                /* adding null terminator to the asset id. this is neccesary otherwise some other component will fail to get it correctly */
                params.drm_identifier_info.asset_identifier[params.drm_identifier_info.asset_identifier_len] = 0;
                params.drm_identifier_info.asset_identifier_len += 1; /* taking the null terminator into acount in the length*/

                XDEBUG_TRACE1_2("DRM asset id retrived from CAPI obj is %s, asset_id length(including null tertminator)=%d ",
                        params.drm_identifier_info.asset_identifier,
                        params.drm_identifier_info.asset_identifier_len);
            }

            /* Get the HFECM from the CAPI - This is a blob*/
            params.drm_identifier_info.hfecm_len = MAX_HFECM_SIZE;
            sys_stat = SYSTEMOBJECT_GetBlob(mso_handle,
                    SYSTEMOBJECT_CAPI_PROPID_BLOB_HFECM,
                    (uint8_t*)params.drm_identifier_info.hfecm,
                    (uint32_t*)&params.drm_identifier_info.hfecm_len);

            if (!SYSTEM_STATUS_IS_OK(sys_stat))
            {
                MS_ASSERT_ZERO("Failed to get the hfecm from the CAPI object");
                XERR_RAISE(ms_status, MS_STATUS_ERROR);
            }
            else
            {
                sprintf(hfecm_packet_title, "HFECM byte array");

                MSUTILS_PrintPacket(hfecm_packet_title,
                        (char*)params.drm_identifier_info.hfecm,
                        params.drm_identifier_info.hfecm_len);
            }

            /* Get the SECURITY_TOKEN from the CAPI  - This is a blob*/
            params.drm_identifier_info.security_token_len = DRM_CLIENT_LICENSE_IDENTIFIER_LEN;
            sys_stat = SYSTEMOBJECT_GetBlob(mso_handle,
                    SYSTEMOBJECT_CAPI_PROPID_BLOB_SECURITY_TOKEN,
                    (uint8_t*)params.drm_identifier_info.security_token,
                    (uint32_t*)&params.drm_identifier_info.security_token_len);

            if (!SYSTEM_STATUS_IS_OK(sys_stat))
            {
                XDEBUG_WARN1_0("Failed to get the security token from the CAPI object");
            }
            else
            {
                 /* adding null terminator to the asset id. this is neccesary otherwise some other component will fail to get it correctly */
                params.drm_identifier_info.security_token[params.drm_identifier_info.security_token_len] = 0;
                params.drm_identifier_info.security_token_len += 1; /* taking the null terminator into acount in the length*/

                XDEBUG_TRACE1_2("DRM security token retrived from CAPI obj is %s, asset_id length(including null tertminator)=%d ",
                        params.drm_identifier_info.security_token,
                        params.drm_identifier_info.security_token_len );

            }

            /* Get the CONTENT_PROTECTION from the CAPI - This is an integer*/
            sys_stat = SYSTEMOBJECT_GetInteger(mso_handle,
                    SYSTEMOBJECT_CAPI_PROPID_I_CONTENT_PROTECTION_TYPE,
                    &params.drm_identifier_info.content_protection_type);

            if (!SYSTEM_STATUS_IS_OK(sys_stat))
            {
                XDEBUG_WARN1_0("Failed to get the content protection type from the CAPI object");
            }
            else
            {
                XDEBUG_TRACE1_1("DRM content protection type retrived from CAPI obj is %d",
                        params.drm_identifier_info.content_protection_type);

            }

            /* update item params with the data we parsed from the CAPI */
            params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
            p_item->UpdateParams(&params);

            break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
        case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
        case MS_XCON_TYPE_IPTV_LIVE:
        case MS_XCON_TYPE_IPTV_RECORD:
        case MS_XCON_TYPE_LOCAL_RECORD:
        case MS_XCON_TYPE_LOCAL_BDL_RECORD:
        case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
        case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
        case MS_XCON_TYPE_SERVER_EXPORT:
        case MS_XCON_TYPE_CLIENT_IMPORT:
        case MS_XCON_TYPE_LOCAL_PLAYBACK:
        case MS_XCON_TYPE_STREAM_FROM_NETWORK:
        case MS_XCON_TYPE_CLIENT_VOD:
        case MS_XCON_TYPE_UDP_CLIENT:
        case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
        case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
        case MS_XCON_TYPE_LOCAL_LIVE:
        case MS_XCON_TYPE_SERVER_LIVE:
        case MS_XCON_TYPE_SERVER_PLAYBACK:
        case MS_XCON_TYPE_DISK_COPY:
        case MS_XCON_TYPE_FILE_TRANSFER:
        case MS_XCON_TYPE_LIVE_TO_NET:
        case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
        case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
        case MS_XCON_TYPE_PLAY_USER_CONTENT:
        case MS_XCON_TYPE_IP_CLIENT_VOD:
        case MS_XCON_TYPE_UDP_TO_DEMUX:
            XDEBUG_WARN1_0("-MS_API- Ignoring CAPI object");
            break;
        case MS_XCON_TYPE_INVALID:
        case MS_XCON_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid Media connection type");
            XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
            break;
    }

XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

#endif

MS_STATUS MS_FUSION::ExtractContentInfoFromHandleCallback(
    _in_ int            handle,
    _out_ char			*content_format_data,
    _in_out_ XULONG		*content_format_size,
    _out_ char			*content_feature_data,
    _in_out_ XULONG		*content_feature_size)
{
    XDEBUG_DEFINE_FUNC_INFO("ExtractContentInfoFromHandleCallback");
    MS_STATUS 			ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("handle = %d", handle);

    /* get content format */
    ms_status = GetStringFromSystemObject(handle, SYSTEMOBJECT_CONTI_PROPID_S_CONTENT_FORMAT,
					  content_format_data, content_format_size);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* get content features */
    ms_status = GetStringFromSystemObject(handle, SYSTEMOBJECT_CONTI_PROPID_S_ADDITIONAL_INFO,
					  content_feature_data, content_feature_size);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

MS_STATUS MS_FUSION::GetStringFromSystemObject(
    _in_ int                    handle,
    _in_ SYSTEMOBJECT_PROPID    property_id,
    _out_ char			*p_buff,
    _in_out_ XULONG		*length /* In - buff Length, Out - actual Length */)
{
    XDEBUG_DEFINE_FUNC_INFO("GetStringFromSystemObject");
    MS_STATUS 			ms_status = MS_STATUS_OK;
    SYSTEM_STATUS		sys_stat;
    SYSTEMSTRING_Handle         string_handle = NULL;
    uint32_t                    actual_len;

    sys_stat = SYSTEMOBJECT_GetString(handle, property_id, &string_handle);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
	MS_ASSERT_ZERO("SYSTEMOBJECT_GetString failed.");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (string_handle != SYSTEMSTRING_NULL_HANDLE)
    {
	/* note: systemstring does not have to be null terminated and we should add it when extracting the strings */
	sys_stat = SYSTEMSTRING_GetBytes(string_handle, SYSTEMSTRING_ENCODING_UTF8,
					 (*length)- 1 /* save byte for '\0' */, &actual_len, (uint8_t*)p_buff);
	if (sys_stat != SYSTEMSTRING_STATUS_OK)
	{
	    MS_ASSERT_ZERO("SYSTEMSTRING_GetBytes failed.");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	/* add null terminated (if missing) */
	if (p_buff[actual_len] != '\0')
	{
	    p_buff[actual_len] = '\0';
	    actual_len++;
	}
	/* set return value */
	*length = actual_len;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}



MS_STATUS MS_FUSION::GetStringFromDSIObject(SYSTEMOBJECT_HANDLE sys_object_handle,
					    SYSTEMOBJECT_PROPID prop_id,
					    char*    p_buffer,
					    uint32_t buffer_len)
{

    XDEBUG_DEFINE_FUNC_INFO("GetStringFromDSIObject");

    SYSTEMSTRING_Handle stringHandle = NULL;
    uint32_t            length;
    MS_STATUS           ms_status    = MS_STATUS_OK;
    SYSTEM_STATUS       sys_stat;

    memset(p_buffer, 0, buffer_len);
    sys_stat = SYSTEMOBJECT_GetString(sys_object_handle,
				      prop_id,
				      &stringHandle);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
	MS_ASSERT_ZERO("SYSTEMOBJECT_GetString failed.");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    if (stringHandle != SYSTEMSTRING_NULL_HANDLE)
    {
	if (SYSTEMSTRING_GetBytes(stringHandle,
				  SYSTEMSTRING_ENCODING_UNCHANGED,
				  buffer_len,
				  &length,
				  (uint8_t*)p_buffer) != SYSTEMSTRING_STATUS_OK)
	{
	    MS_ASSERT_ZERO("SYSTEMSTRING_GetBytes failed.");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
    }
XDEBUG_EXIT_POINT:
    return ms_status;
}
/*---------------------------------------------------------------------------*/
MSM_DEVICEMAN_STATUS MS_FUSION::HandleDSIUpdateRequest(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE  mso_handle)
/*!<
  \Description: Handle MS_FUSION::UpdateMediaSelectionObject on the
  reactor thread in the case that the object type is DSI
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- mso_handle : handle to the media selection object.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDSIUpdateRequest");

    SYSTEM_STATUS 		 sys_stat;
    ITEM_PARAMS 		 params;
    ITEM                        *p_item              = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_VARIABLE    		 item_var;
    uint32_t      		 abr_url_lenght;
    MS_STATUS ms_status = MS_STATUS_OK;
    uint32_t 			 packet_size;
    MSM_DEVICEMAN_STATUS 	 msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("item with that xcon does not exist");
	XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    memset(&params, 0, sizeof(params));
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    /* create the param bag */
	    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
	    sys_stat = SYSTEMOBJECT_GetInteger(
		mso_handle,
		SYSTEMOBJECT_DSI_PROPID_I_TS_PACKET_SIZE,
		&packet_size);
	    if (!SYSTEM_STATUS_IS_OK(sys_stat))
	    {
		MS_ASSERT_ZERO("Failed to parse DSI object");
		XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }
	    params.packet_size = (XUSHORT)packet_size;

	    p_item->UpdateParams(&params);
	    break;

	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    p_item->GetVariable(
		E_ITEM_VAR_TYPE_HAS_ABR_SRC_URI,
		&item_var);
	    if(item_var.u.has_abr_uri.has_uri == XFALSE)
	    {
		/* we don't have URL for ABR yet, we should parse if from the DSI object and update the Item params */
		params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;

		ms_status = MS_COMMON::AllocItemParamBuf(
		    h_media_connection,
		    &params.dest.file_dest.p_file_name,
		    &params.source.path_source.p_path,
		    &params.ft_info.data.http_url.url,
		    XFALSE, /* don't allocate dlna content format */
		    &params.uc_params.p_dlna_content_format);
		XERR_GO(ms_status == MS_STATUS_OK);

		abr_url_lenght = MS_MAX_HTTP_URL_LEN_FUSION;
		sys_stat = SYSTEMOBJECT_GetByteArray(mso_handle,
					  SYSTEMOBJECT_ABRDSI_PROPID_BA_URI,
					  (uint8_t*)params.source.path_source.p_path,
					  (uint32_t*)&abr_url_lenght);

		if (!SYSTEM_STATUS_IS_OK(sys_stat))
		{
		    MS_ASSERT_ZERO("Failed to parse DSI object");
		    XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
		}

		XDEBUG_TRACE1_1("ABR URI retrived from DSI obj is %s", params.source.path_source.p_path);

		p_item->UpdateParams(&params);

	    }
	    else
	    {
		XDEBUG_TRACE1_0("Got ABRDSI object but URL is already set (probably url already parsed from locator so it should be OK)");
	    }

#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (ENABLE_ABR)
	    ms_status = ParseAssetIdFromDsiAndRaisEaAbrMSO(p_item,
							   (XBOOL)(!(item_var.u.has_abr_uri.has_uri)), /* need to parse the asset id from the dsi only in case the uri **was NOT** parsed yet from the locator */
							   mso_handle, /* the dsi handle */
							   &params);
	    XERR_GO(ms_status == MS_STATUS_OK);

#endif

	    break;
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
            /* Get SYSTEMOBJECT_IPTVDSI_PROPID_I_PORT_NUMBER */
	    sys_stat = SYSTEMOBJECT_GetInteger(mso_handle,
					       SYSTEMOBJECT_IPTVDSI_PROPID_I_PORT_NUMBER,
					       &(params.net_descriptors.udp_info.port));
	    if (!SYSTEM_STATUS_IS_OK(sys_stat))
	    {
		MS_ASSERT_ZERO("Failed to parse port in IPTV DSI object");
		XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }
	    XDEBUG_TRACE1_1("IPTVDSI port=%d",params.net_descriptors.udp_info.port);

	    /* Get SYSTEMOBJECT_IPTVDSI_PROPID_S_SOURCE_IP_ADDRESS multicast server*/
	    if(GetStringFromDSIObject(mso_handle,
				      SYSTEMOBJECT_IPTVDSI_PROPID_S_SOURCE_IP_ADDRESS,
				      params.net_descriptors.udp_info.server_address.ip,
				      sizeof(params.net_descriptors.udp_info.server_address.ip)) != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Failed to parse SOURCE (server) address in IPTV DSI object");
                XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }
	    XDEBUG_TRACE1_1("IPTVDSI server_address=%s",params.net_descriptors.udp_info.server_address.ip);

	    /* Get SYSTEMOBJECT_IPTVDSI_PROPID_S_DESTINATION_IP_ADDRESS multicast group*/
	    if(GetStringFromDSIObject(mso_handle,
				      SYSTEMOBJECT_IPTVDSI_PROPID_S_DESTINATION_IP_ADDRESS,
                                      params.net_descriptors.udp_info.address.ip,
				      sizeof(params.net_descriptors.udp_info.address.ip)) != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Failed to parse DESTINATION (group) address in IPTV DSI object");
                XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
            }
	    XDEBUG_TRACE1_1("IPTVDSI group_address=%s",params.net_descriptors.udp_info.address.ip);

	    params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

	    params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_PORT;
	    params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_IP;
	    params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_SERVER_ADDRESS;

	    p_item->UpdateParams(&params);
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
case MS_XCON_TYPE_UDP_TO_DEMUX:

	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid Media connection type");
	    XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}


#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (ENABLE_ABR)
MS_STATUS  MS_FUSION::ParseAssetIdFromDsiAndRaisEaAbrMSO(ITEM    *p_item,
							 XBOOL  should_parse_asset_id_from_dsi,
							 SYSTEMOBJECT_HANDLE  mso_handle,
							 ITEM_PARAMS    *p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseAssetIdFromDsiAndRaisEaAbrMSO");

    ITEM_VARIABLE   	item_var;
    SYSTEMOBJECT_HANDLE eabr_handle;
    SYSTEM_STATUS 	    sys_stat;
    MS_STATUS           ms_status = MS_STATUS_OK;
    uint32_t            content_protection_type;

    /* If we already have received a CAPI we will have set the relevant information in ITEM so
     * don't need to get the asset ID from the ABRDSI. */
    p_item->GetVariable(
            E_ITEM_VAR_TYPE_DRM_IDENTIFIER,
            &item_var);

    if((should_parse_asset_id_from_dsi == XTRUE) && (item_var.u.drm_identifier.asset_identifier_len == 0))
    {
        /* get the asset id from the DSI and put it on the param to pass to item */
        p_item_params->drm_identifier_info.asset_identifier_len = DRM_CLIENT_LICENSE_IDENTIFIER_LEN;

        sys_stat = SYSTEMOBJECT_GetByteArray(mso_handle,
                SYSTEMOBJECT_ABRDSI_PROPID_BA_ASSET_ID,
                (uint8_t*)p_item_params->drm_identifier_info.asset_identifier,
                (uint32_t*)&p_item_params->drm_identifier_info.asset_identifier_len);

        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            MS_ASSERT_ZERO("Failed to get the asset id from the ABRDSI object");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }

        /* adding null terminator to the asset id. this is necasery otherwise some other component will faile to get it correctly */
        if (p_item_params->drm_identifier_info.asset_identifier_len < DRM_CLIENT_LICENSE_IDENTIFIER_LEN) {
            p_item_params->drm_identifier_info.asset_identifier[p_item_params->drm_identifier_info.asset_identifier_len] = 0;
            p_item_params->drm_identifier_info.asset_identifier_len += 1; /* taking the null terminator into acount in the length*/
        } else {
            XDEBUG_WARN1_1("asset_id has been clipped to %d bytes - some data may have been lost", DRM_CLIENT_LICENSE_IDENTIFIER_LEN);
            p_item_params->drm_identifier_info.asset_identifier[DRM_CLIENT_LICENSE_IDENTIFIER_LEN-1] = 0;
        }

        p_item_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;


        XDEBUG_TRACE1_2("DRM asset id retrived from DSI obj is %s, asset_id length(including null tertminator)=%d ",
                p_item_params->drm_identifier_info.asset_identifier,
                p_item_params->drm_identifier_info.asset_identifier_len);

        /* update item params with the asset id we parsed from the DSI */
        p_item->UpdateParams(p_item_params);

        /* and ensure our local version is in sync */
        p_item->GetVariable(
                E_ITEM_VAR_TYPE_DRM_IDENTIFIER,
                &item_var);
    }
    else
    {
        XDEBUG_TRACE1_0("no need to pasre asset_id from DSI, probably it was already parsed from the src locator");
    }

    XDEBUG_TRACE1_0("going to raise EABR MSO");

    sys_stat = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_EABR, &eabr_handle);

    MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));

    if(item_var.u.drm_identifier.asset_identifier_len != 0)
    {
        XDEBUG_TRACE1_1("asset_id in EABR is %s", item_var.u.drm_identifier.asset_identifier);

        sys_stat = SYSTEMOBJECT_SetByteArray (eabr_handle,
                SYSTEMOBJECT_EABR_PROPID_BA_ASSET_ID,
                (const uint8_t*)item_var.u.drm_identifier.asset_identifier,
                item_var.u.drm_identifier.asset_identifier_len);

        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            MS_ASSERT_ZERO("Failed to set the asset id in the eabr object");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }
    }
    else
    {
        XDEBUG_TRACE1_0("asset_id wasn't included in the URL, not including asset_id property in the EABR");
    }

    if(item_var.u.drm_identifier.hfecm_len != 0)
    {
        XDEBUG_TRACE1_1("hfecm in EABR is %s", item_var.u.drm_identifier.hfecm);

        sys_stat = SYSTEMOBJECT_SetByteArray(eabr_handle,
                SYSTEMOBJECT_EABR_PROPID_BA_HFECM,
                (const uint8_t*)item_var.u.drm_identifier.hfecm,
                item_var.u.drm_identifier.hfecm_len);

        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            MS_ASSERT_ZERO("Failed to set the hfecm in the eabr object");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }
    }
    else
    {
        XDEBUG_TRACE1_0("HFECM wasn't included in the URL, not including HFECM property in the EABR");
    }

    if(item_var.u.drm_identifier.security_token_len != 0)
    {
        XDEBUG_TRACE1_1("security token in EABR is %s", item_var.u.drm_identifier.security_token);

        sys_stat = SYSTEMOBJECT_SetBlob(eabr_handle,
                SYSTEMOBJECT_EABR_PROPID_BLOB_SECURITY_TOKEN,
                (const uint8_t*)item_var.u.drm_identifier.security_token,
                item_var.u.drm_identifier.security_token_len );

        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            MS_ASSERT_ZERO("Failed to set the security token in the eabr object");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }
    }
    else
    {
        XDEBUG_TRACE1_0("SECURITY_TOKEN wasn't included in the CAPI, not including SECURITY_TOKEN property in the EABR");
    }

    if(item_var.u.drm_identifier.content_protection_type != 0)
    {
        XDEBUG_TRACE1_1("content protection type in EABR is %s", item_var.u.drm_identifier.content_protection_type);

        /* We get the content protection type from the CAPI object, so we now have to translate it to the
         * equivalent content protection type for the EABR object. */
        switch (item_var.u.drm_identifier.content_protection_type)
        {
            case SYSTEMOBJECT_CAPI_CONTENT_PROTECTION_TYPE_CA:
                content_protection_type = SYSTEMOBJECT_EABR_CONTENT_PROTECTION_TYPE_CA;
                break;
            case SYSTEMOBJECT_CAPI_CONTENT_PROTECTION_TYPE_DRM:
                content_protection_type = SYSTEMOBJECT_EABR_CONTENT_PROTECTION_TYPE_DRM;
                break;
            case SYSTEMOBJECT_CAPI_CONTENT_PROTECTION_TYPE_HLS:
                content_protection_type = SYSTEMOBJECT_EABR_CONTENT_PROTECTION_TYPE_HLS;
                break;
            default:
                XDEBUG_WARN1_1("Unrecognised CONTENT_PROTECTION_TYPE %d - Unable to translate to EABR type correctly", item_var.u.drm_identifier.content_protection_type);
                content_protection_type = item_var.u.drm_identifier.content_protection_type;
                break;
        }
        sys_stat = SYSTEMOBJECT_SetInteger(eabr_handle,
                SYSTEMOBJECT_EABR_PROPID_I_CONTENT_PROTECTION_TYPE,
                content_protection_type);

        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            MS_ASSERT_ZERO("Failed to set the security token in the eabr object");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }
    }
    else
    {
        XDEBUG_TRACE1_0("SECURITY_TOKEN wasn't included in the CAPI, not including SECURITY_TOKEN property in the EABR");
    }

    SendMSONfy((MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	       SYSTEMOBJECT_TYPE_EABR,
	       SYSTEMOBJECT_STATUS_OK,
	       eabr_handle);

XDEBUG_EXIT_POINT:
    return ms_status;

}
#endif /*(MS_ENABLE_DRM_WITH_CRYPTO_DMA) && (ENABLE_ABR) */

MSM_DEVICEMAN_STATUS MS_FUSION::HandleSCSIUpdateRequest(MCM_MEDIACONN_HANDLE h_media_connection,
							SYSTEMOBJECT_HANDLE  scsi_handle,
							XBOOL * p_should_delete_object)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSCSIUpdateRequest");

    MSM_DEVICEMAN_STATUS         msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    ITEM                  *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    bool  			 SCSI_handled 	     = false;
    SYSTEM_STATUS         	 status;
    ITEM_ACTION_LIST    	 action_list;
    uint32_t                     change_reason 	      = 0;

#ifdef ENABLE_DYNAMIC
    SYSTEMOBJECT_HANDLE   sci_mso_handle ;
    MS_STATUS             ms_status ;
    VIDEO_AUDIO_INFO      video_audio_info;
    SPLICER               *p_splicer;
    uint32_t            components_array[MAX_SELECTED_COMPONENTS];
    uint32_t            num_elems = MAX_SELECTED_COMPONENTS;
#endif /* ENABLE_DYNAMIC */

    XDEBUG_TRACE1_0("IN");
    MS_XERR_AB(p_item != NULL);

    *p_should_delete_object = XTRUE;

    switch(p_item->GetXconType())
    {
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    XDEBUG_TRACE1_0("-MS_NETWORK_CLIENT- SCSI object's Received.....");

	    SCSI_handled = true;
	    status = SYSTEMOBJECT_GetInteger(scsi_handle,
					     SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_STREAM_CHANGE_REASON ,
					     &change_reason);

	    /* Currently - action is needed only in user-initiated-PMT-change */
	    if (change_reason == SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_USER_CHANGE)
	    {
		XDEBUG_TRACE1_0("-MS_NETWORK_CLIENT- SCSI object's reason is USER_CHANGE. Calling ITEM to handle...");
		action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
		action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_UPDATE_SELECTION;

		/* currently params are not needed */
		p_item->DoActionList(&action_list, NULL, UpdateSelectionDone);
	    }
	    break;
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
#ifdef ENABLE_DYNAMIC
    if (XTRUE == IsSubstitutionMCon(h_media_connection))
    {
	SCSI_handled = true;
	ms_status = FCP_GetMSOHandle(h_media_connection, &sci_mso_handle);
	if (MS_STATUS_OK != ms_status)
	{
	    XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR) ;
	}
	/* get ESI from scsi, and give it to update item from sci object */
	status = SYSTEMOBJECT_GetIntegerArray(scsi_handle,
					      SYSTEMOBJECT_SCSI_PROPID_IA_COMPONENT_IDS,
					      components_array,
					      &num_elems);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
	    XMSMERR_RAISE(msm_deviceman_status,MSM_DEVICEMAN_STATUS_ERROR);
	}


            status = GetVideoAudioInfoFromSciObject(sci_mso_handle,
						      components_array,
	    num_elems,
						    &video_audio_info);
        if (!SYSTEM_STATUS_IS_OK(status))
	{
	    MS_ASSERT_ZERO("-MS_API_MSO- Failed to parse SCI object");
	    XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR) ;
	}

	p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);
            MS_ASSERT(video_audio_info.video_enc_type == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO||
                    video_audio_info.video_enc_type == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO);

            video_audio_info.video_enc_type = (video_audio_info.video_enc_type == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO)?
	    E_ITEM_VIDEO_ENCODING_TYPE_MPEG4:	    E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
	ms_status = p_splicer->UpdateItemPIDsAndEncoding(h_media_connection,
                                                             video_audio_info.video_pid,
                                                             video_audio_info.audio_pid,
                                                             video_audio_info.video_enc_type);
	XERR_GO(MS_STATUS_OK == ms_status);

    }
#endif /* ENABLE_DYNAMIC */
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
             case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    SCSI_handled = true;
	    msm_deviceman_status = HandleScsiForNonTs(p_item,
						      scsi_handle);
	    break;

    case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_TRANSCODING
        SCSI_handled = true;
        msm_deviceman_status = HandleSCSIForTranscoding(h_media_connection, scsi_handle, p_should_delete_object);
        XERR_GO(MSM_DEVICEMAN_STATUS_OK == msm_deviceman_status);
#endif
        break;


    case MS_XCON_TYPE_LIVE_TO_NET:
    case MS_XCON_TYPE_LOCAL_LIVE:
    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
    case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    XDEBUG_WARN1_1("-MS_API_MSO- Ignoring SCSI object Xcon=0x%x",
			   p_item->GetXconnection());
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("INVALID connection type");
	    break;

    }

    if( SCSI_handled == false )
    {
	XDEBUG_WARN1_0("-MS_API_MSO- Ignoring SCSI object");
    }

XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}


MSM_DEVICEMAN_STATUS MS_FUSION::HandleScsiForNonTs(ITEM              		*p_item,
						   SYSTEMOBJECT_HANDLE  	 scsi_handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleScsiForNonTs");

    MSM_DEVICEMAN_STATUS         		 msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    ITEM_ACTION_LIST    	 		 action_list;
    SYSTEM_STATUS         	 		 status;
    uint32_t                               	 components_array[MAX_SELECTED_COMPONENTS];
    uint32_t                               	 num_elems 	      = MAX_SELECTED_COMPONENTS;
    uint32_t                 			 i;
    uint32_t                               	 audio_offset 	      = 0;
    uint32_t                               	 subs_offset 	      = 0;
    MS_USER_CONTENT_COMPONENT_DESCRIPTION 	*p_component;
    ITEM_PARAMS                  		 item_params;

    XDEBUG_TRACE1_0("IN");

        memset(&item_params, 0, sizeof(item_params));
        /* bitmasks and defaults are set since SCSI may arrive both the first time
        and for updates. In the second case, we need to account also for the case of removal. */
        item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
        item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;
        item_params.is_video_added = XFALSE;
        item_params.video_pid = ITEM_INVALID_PID;

        item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
        item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
        item_params.is_audio_added = XFALSE;
        item_params.audio_pid = ITEM_INVALID_PID;

        item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

        item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED;
        item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_PID;
        item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_SUBS_OFFSET;
        item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_AUDIO_OFFSET;

        item_params.uc_params.is_subs_added = XFALSE;
        item_params.uc_params.subs_pid = ITEM_INVALID_PID;
        item_params.uc_params.subs_offset = subs_offset;
        item_params.uc_params.audio_offset = audio_offset;
    item_params.uc_params.bitrate = 0;
    item_params.uc_params.resolution = 0;

	    /* TBD: consider adding checks for multiple vid/aud */

	    status = SYSTEMOBJECT_GetIntegerArray(scsi_handle,
	  					  SYSTEMOBJECT_SCSI_PROPID_IA_COMPONENT_IDS,
						  components_array,
						  &num_elems);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
	XMSMERR_RAISE(msm_deviceman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

	    status = SYSTEMOBJECT_GetInteger(scsi_handle,
					     SYSTEMOBJECT_SCSI_PROPID_I_SUBTITLES_OFFSET,
					     &subs_offset);
	    /* don't check status. Does not have to be set */

	    status = SYSTEMOBJECT_GetInteger(scsi_handle,
					     SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_OFFSET,
					     &audio_offset);
 	    /* don't check status. Does not have to be set */

	for(i=0; i<num_elems; i++)
	{
	p_component = GetMsNonTsComponentFromStreamId(p_item,
						       components_array[i]);
	    MS_ASSERT(p_component != NULL);

	    switch(p_component->m_type)
	    {
		case MS_COMPONENT_VIDEO:
		    item_params.is_video_added = XTRUE;
		    item_params.video_pid = components_array[i];

		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING;
		    item_params.video_enc_type = MsEncodingTypeToItemEncodingType(p_component->m_encoding);
		    break;

		case MS_COMPONENT_AUDIO:
		    item_params.is_audio_added = XTRUE;
		    item_params.audio_pid = components_array[i];
		        item_params.uc_params.audio_offset = audio_offset;
		    break;

		case MS_COMPONENT_SUBTITLES:
		        item_params.uc_params.is_subs_added = XTRUE;
		        item_params.uc_params.subs_pid = components_array[i];
   	                item_params.uc_params.subs_offset = subs_offset;
		    break;

		default:
		    MS_ASSERT_ZERO("illegal stream type");
		    break;
	    }
	}

    if ((p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD) ||
	(p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD))
    {
	uint32_t              num_child_objects;
	SYSTEMOBJECT_HANDLE   child_handle;
	SYSTEMOBJECT_TYPE     child_type;

	XDEBUG_WARN1_0("before going over all childs ");

	msm_deviceman_status = MSM_DEVICEMAN_STATUS_ERROR ;
	status = SYSTEMOBJECT_GetNumChildObjects(scsi_handle, &num_child_objects);
	XERR_GO(SYSTEM_STATUS_IS_OK(status));

	for (i = 0; i < num_child_objects; i++)
	{
	    XDEBUG_WARN1_0("inside child loop ");

	    status = SYSTEMOBJECT_GetChildObjectHandle(scsi_handle,
						       i,
						       &child_handle);
	    XERR_GO(SYSTEM_STATUS_IS_OK(status));

	    status = SYSTEMOBJECT_GetType(child_handle, &child_type);
	    XERR_GO(SYSTEM_STATUS_IS_OK(status));

	    if (child_type == SYSTEMOBJECT_TYPE_BRI)
	    {
		XDEBUG_WARN1_0("found a BRI child ");

		item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_BITRATE;

		status = SYSTEMOBJECT_GetInteger(child_handle, SYSTEMOBJECT_BRI_PROPID_I_BITRATE, &item_params.uc_params.bitrate);
		XERR_GO(SYSTEM_STATUS_IS_OK(status));
		item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_BITRATE;

		status = SYSTEMOBJECT_GetInteger(child_handle, SYSTEMOBJECT_BRI_PROPID_I_RESOLUTION, &item_params.uc_params.resolution);
		XERR_GO(SYSTEM_STATUS_IS_OK(status));
		item_params.uc_params.uc_params_bitmask |= (uint32_t)E_UC_PARAM_TYPE_RESOLUTION;

		break ;
	    } /* end of if BRI*/
	} /* end of for all child objects */
    } /* end of if segmented download connection */


    MS_MIL_DBG_9("-MS_API_MSO- hMC=0x%x video [%d], audio [%d], subs [%d], audio offset [%d], subs offset [%d], video_enc_type=%d, bitrate=%d, resolution=%d",
		 p_item->GetXconnection(),
		     item_params.video_pid,
		     item_params.audio_pid,
		     item_params.uc_params.subs_pid,
		     audio_offset,
		     subs_offset,
		 item_params.video_enc_type,
		 item_params.uc_params.bitrate,
		 item_params.uc_params.resolution);

    if(p_item->GetXconType() == MS_XCON_TYPE_PLAY_USER_CONTENT)
    {
	action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
	action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION;
    }
    else if((p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) ||
	    (p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
    {
	action_list.xcon_type = p_item->GetXconType();
	action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_UPDATE_SELECTION;
    }
    else if (p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
    {
	action_list.xcon_type = MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD;
	action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_UPDATE_SELECTION;
    }
    else
    {
	/* currently only the smooth streaming and the user content connections are dealing with non TS content,
	   once additional connection added to use non TS content, it should be added to the 'if' above */
	MS_ASSERT_ZERO("unexpected 'non-ts' media connection type");
    }

    p_item->DoActionList(&action_list, &item_params, UpdateSelectionDone);

    msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return msm_deviceman_status;
}

void MS_FUSION::ParseCASIObject(_in_ SYSTEMOBJECT_HANDLE 	 mso_handle,
				_out_ bool 			*p_should_not_encrypt,
				_out_ bool                      *p_drm_error,
				_out_ ITEM_PARAMS 		*p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseCASIObject");

    SYSTEMOBJECT_HANDLE child_handle;
    SYSTEMOBJECT_TYPE   child_type;
    SYSTEM_STATUS       msm_devman_status = MSM_DEVICEMAN_STATUS_OK;
    SYSTEM_STATUS       sys_stat;
    uint32_t            num_child_objects ;
    uint32_t            i;
    uint32_t            enc_flag;
    uint32_t drm_status;
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) ||defined(DRM_MS_PLAYREADY)
    uint32_t 		drm_license_length;
#endif  /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */

    sys_stat = SYSTEMOBJECT_GetNumChildObjects(mso_handle, &num_child_objects);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
 	XMSMERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

    XDEBUG_TRACE1_1("num_child_objects=%d", num_child_objects);

    for (i = 0; i < num_child_objects; i++)
    {
	sys_stat = SYSTEMOBJECT_GetChildObjectHandle(mso_handle,
						     i,
						     &child_handle);
	if ((!SYSTEM_STATUS_IS_OK(sys_stat)) ||
	    (child_handle == 0))
	{
	    XMSMERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
	}

	/* look for DRMSI child objects */
	sys_stat = SYSTEMOBJECT_GetType(child_handle, &child_type);
	if (!SYSTEM_STATUS_IS_OK(sys_stat))
	{
	    XMSMERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
	}
	if  (child_type == SYSTEMOBJECT_TYPE_DRMSI)
	{
/*################### Look for DRM encryption flag ###################*/
	    sys_stat = SYSTEMOBJECT_GetInteger(child_handle,
					       SYSTEMOBJECT_DRMSI_PROPID_I_NO_ENCRYPTION_FLAG,
					       &enc_flag);
	    if ((SYSTEM_STATUS_IS_OK(sys_stat)))
	    {
	    if (enc_flag)
	    {
		    XDEBUG_WARN1_0("SYSTEMOBJECT_DRMSI_PROPID_I_NO_ENCRYPTION_FLAG is set to true");
		*p_should_not_encrypt = true;
	    }
		else
		{
		    XDEBUG_WARN1_0("SYSTEMOBJECT_DRMSI_PROPID_I_NO_ENCRYPTION_FLAG is set to false");
		    *p_should_not_encrypt = false;
		}
	    }

/*################### Look for DRM status flag ###################*/
	    /* No DRM error as default behvior */
	    *p_drm_error = false;

	    sys_stat = SYSTEMOBJECT_GetInteger(child_handle,
					       SYSTEMOBJECT_DRMSI_PROPID_I_DRM_STATUS,
					       &drm_status);

	    if ((SYSTEM_STATUS_IS_OK(sys_stat)))
	    {
		switch(drm_status)
		{
		    case SYSTEMOBJECT_DRMSI_STATUS_OK:
			*p_drm_error = false;
			break;
		    case SYSTEMOBJECT_DRMSI_STATUS_ERROR:
			*p_drm_error = true;
			break;
		    case SYSTEMOBJECT_DRMSI_STATUS_UNDEF:
		    default:
			XDEBUG_ERR1_1("Unknown DRMSI status: %d", drm_status);
			*p_drm_error = false;
			break;
		}
	    }

/*################### Look for DRM blob flag ###################*/
	    /* should get num_blobs first?? */
	    /* should I get the license size first ?*/
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined(DRM_MS_PLAYREADY)
	    drm_license_length = DRM_CLIENT_LICENSE_IDENTIFIER_LEN;
	    sys_stat = SYSTEMOBJECT_GetBlob(child_handle,
					    SYSTEMOBJECT_DRMSI_PROPID_BLOB_LICENSE,
					    (uint8_t*)&p_params->drm_identifier_info.license_identifier,
					    &drm_license_length);
	    if (!(SYSTEM_STATUS_IS_OK(sys_stat)))
	    {
		XMSMERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
	    }
	    if ((drm_license_length > 0) && (drm_license_length < DRM_CLIENT_LICENSE_IDENTIFIER_LEN))
	    {
		XDEBUG_WARN1_0("got drm_license_identifier, save into item param");
		p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
		p_params->drm_identifier_info.license_identifier_len = drm_license_length ;

		XDEBUG_TRACE1_2("saving in item param, drm_identifier = '%s', len = %d",
				p_params->drm_identifier_info.license_identifier,
				p_params->drm_identifier_info.license_identifier_len);

		uint32_t j;
		for (j=0; j< p_params->drm_identifier_info.license_identifier_len; j++)
		{
		    XDEBUG_TRACE1_1("\t0x%02X",p_params->drm_identifier_info.license_identifier[j]);
		}
		XDEBUG_TRACE1_0("done printing");

	    }
	    else
	    {
		XDEBUG_WARN1_1("drm_license_length isn't as expected, drm_license_length = %d",
			       drm_license_length);
	    }
#endif /* (MS_ENABLE_DRM_WITH_CRYPTO_DMA) ||(DRM_MS_PLAYREADY) */
	}

    }

    msm_devman_status = MSM_DEVICEMAN_STATUS_OK;

XDEBUG_EXIT_POINT:
    if (MSM_DEVICEMAN_STATUS_OK != msm_devman_status)
    {
	XDEBUG_ASSERT_ZERO("something is wrong with the CASI object");
    }

    return ;
}
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::ParseDtiObject(_in_ SYSTEMOBJECT_HANDLE  mso_handle,
				    _in_ ITEM                *p_item,
				    _out_ ITEM_PARAMS 	*p_params)
{

    XDEBUG_DEFINE_FUNC_INFO("ParseDtiObject");

    ITEM_VARIABLE                item_var;
    uint32_t  			 display_target       = 0;
    MS_STATUS  	                 ms_status = MS_STATUS_OK;
    SYSTEM_STATUS                sys_stat;

    XDEBUG_TRACE1_0("Querying current UDN");

    /* query the current UDN
       (the UDN comes from the destiantion locator during mcon OPEN stage)*/
    p_item->GetVariable(E_ITEM_VAR_TYPE_DEST_ID_INFO, &item_var);

    /* UDN is not expected in steaming from net */
    if(item_var.u.dest_id_info_data.dest_UDN != NULL)
    {
	/* store the current UDN */
	memcpy(p_params->net_descriptors.dest_id_info_data.dest_UDN,
	       item_var.u.dest_id_info_data.dest_UDN,
	       MS_MAX_UDN_LENGTH);
    }

    /* extract dipsplay target from DTI object */
    sys_stat = SYSTEMOBJECT_GetInteger(mso_handle,
				       SYSTEMOBJECT_DTI_PROPID_I_MC_DISPLAY_TARGET,
				       &display_target);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
	MS_ASSERT_ZERO("Failed to parse display_target from DTI object");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_1("Got display_target=%d",display_target);
    p_params->net_descriptors.dest_id_info_data.dest_display_target = display_target;

    switch (display_target)
    {
	case SYSTEMOBJECT_DTI_DISPLAY_TARGET_MAIN_SCREEN:
	    XDEBUG_TRACE1_0("mapping the display_target to SOCKET_PRIORITY_AV");
	    p_params->net_descriptors.socket_priority = NET_LAYER::SOCKET_PRIORITY_AV;
	    break;
	case SYSTEMOBJECT_DTI_DISPLAY_TARGET_FAST_ZAPPING:
	case SYSTEMOBJECT_DTI_DISPLAY_TARGET_PIP:
	    XDEBUG_TRACE1_0("mapping the display_target to SOCKET_PRIORITY_DEFAULT");
	    p_params->net_descriptors.socket_priority = NET_LAYER::SOCKET_PRIORITY_DEFAULT;
	    break;
    }



    /* update the params on event manager thread */
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_DEST_ID_INFO;

XDEBUG_EXIT_POINT:
    return ms_status;
}

MSM_DEVICEMAN_STATUS MS_FUSION::HandleCASIUpdateRequest(MCM_MEDIACONN_HANDLE h_media_connection,
							SYSTEMOBJECT_HANDLE  casi_handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCASIUpdateRequest");
    MSM_DEVICEMAN_STATUS         msm_deviceman_status = MSM_DEVICEMAN_STATUS_OK;
    ITEM 			*p_item 	     = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_ACTION_LIST             action_list 	     ;
    ITEM_PARAMS 		 params;
    SESSION 			*p_session 	     = NULL;
    MS_STATUS  			 ms_status 	     = MS_STATUS_OK;
    bool 			 should_not_encrypt = false; /* by defualt, should encrypt */
    bool                         drm_error = false;

    /* no special params are reqiuered for this action*/
    memset(&params, 0, sizeof(params));
    action_list.actions_bit_map = 0;

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);

	    XDEBUG_TRACE1_0("got CASI object informing MS ABR low level");
	    action_list.xcon_type = p_item->GetXconType();
	    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_CW_READY_INDICATION;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);
	    break;
	case MS_XCON_TYPE_LOCAL_RECORD:
	    action_list.xcon_type = p_item->GetXconType();
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);
	    if (should_not_encrypt)
	    {
		action_list.actions_bit_map |= E_ITEM_LOCAL_REC_ACT_SET_NO_ENCRYPTION ;
	    }
	    break ;
	case MS_XCON_TYPE_IPTV_RECORD:
	    action_list.xcon_type = p_item->GetXconType();
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);
	    if (should_not_encrypt)
	    {
		action_list.actions_bit_map |= E_ITEM_IPTV_REC_ACT_SET_NO_ENCRYPTION ;
	    }
	    break ;
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    action_list.xcon_type = p_item->GetXconType();
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);
	    if (should_not_encrypt)
	    {
		action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_NO_ENCRYPTION ;
	    }
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	    /* When using NDS DRM the CASI object might pull the media-connection out of
	       DRM authorization error. In such case, item will start buffering again */
	    action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_HANDLE_SYSTEM_OBJECT;
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
	    break;
	case MS_XCON_TYPE_LIVE_TO_NET:
	    MS_FUSION_LIVE_TO_NET::HandleCASIUpdateRequest(h_media_connection,casi_handle, &params);
	    break ;
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    action_list.xcon_type = p_item->GetXconType();
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);
	    if (should_not_encrypt)
	    {
		action_list.actions_bit_map |= E_ITEM_STREAM_FROM_NET_ACT_SET_NO_ENCRYPTION ;
	    }
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	    /* When using NDS DRM the CASI object might pull the media-connection out of
	       DRM authorization error. In such case, item will start buffering again */
	    action_list.actions_bit_map |= E_ITEM_STREAM_FROM_NET_ACT_HANDLE_SYSTEM_OBJECT;
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
	    break ;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    action_list.xcon_type = p_item->GetXconType();
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);
	    if (should_not_encrypt)
	    {
		action_list.actions_bit_map |= E_ITEM_PB_TO_NET_ACT_SET_NO_ENCRYPTION ;
	    }
	    break ;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    action_list.xcon_type = p_item->GetXconType();
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);
	    if (should_not_encrypt)
	    {
		action_list.actions_bit_map |= E_ITEM_PB_CA_TO_NET_ACT_SET_NO_ENCRYPTION ;
	    }
	    break ;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:

	    action_list.xcon_type = p_item->GetXconType();
	    ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, &params);
	    if (should_not_encrypt)
	    {
                action_list.actions_bit_map |= E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_NO_ENCRYPTION;
	    }
	    if (drm_error)
	    {
		if (p_item->IsDrmPrepared())
		{
		    action_list.actions_bit_map |= (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR;
		    p_item->DoActionList(&action_list, &params, ObjectHanldeDone);
		}
		else /* we need to prepare DRM internally */
		{
		    ITEM_ACTION_LIST    prepare_action_list;
		    prepare_action_list.xcon_type = p_item->GetXconType();
		    prepare_action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM;
		    if (p_item->IsMdiPrepared() != true)
		    {
			prepare_action_list.actions_bit_map |= (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI;
		    }

		    XDEBUG_TRACE1_0("Doing internal Prepare of DRM in order to handle DRM error");
		    p_item->DoActionList(&prepare_action_list, &params, PrepareTranscodingDrmInternallyDone);

		    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR;
		    p_item->DoActionList(&action_list, NULL, ObjectHanldeDone);

		    XDEBUG_TRACE1_0("Doing internal Free of DRM after handling DRM error");
		    p_item->UndoActionList(&prepare_action_list, FreeTranscodingDrmInternallyDone);
		}

		/* clean var so no action will be performed in the end of the function */
		memset(&params, 0, sizeof(params));
		action_list.actions_bit_map = 0;
	    }
	    break;

	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    XDEBUG_WARN1_0("Note the CASI request with no encryption flag is handled only for local playback and local record");
	    MS_ASSERT_ZERO("CASI object is not supported at this xcon_type");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	    break;
    }
    if (p_item->GetXconType() != MS_XCON_TYPE_LIVE_TO_NET)
    {
    if (action_list.actions_bit_map != 0)
    {
	if(p_item->GetXconType() == MS_XCON_TYPE_LOCAL_RECORD)
	{
	    p_session = SESSION_MGR::GetSessionByXcon(p_item->GetXconnection());
	    MS_ASSERT(p_session != NULL);
	    p_session->DoActionList(p_item->GetXconnection(),
				    &action_list,
				    &params,
				    ObjectHanldeDone);
	}
	else
	{
	    p_item->DoActionList(&action_list, &params, ObjectHanldeDone);
	}
    }
    else if (params.params_bit_mask != 0)
    {
	p_item->UpdateParams(&params);
    }
    else
    {
	/* do nothing */
    }
    }
XDEBUG_EXIT_POINT:

    return msm_deviceman_status;
}


/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleSetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t       speed)
/*!<
  \Description: Handle MS_FUSION::SetSpeed request on the reactor thread
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- speed : The speed to change to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetSpeed");

    ITEM_PARAMS params;
    ITEM_ACTION_LIST action_list;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_STATUS 	 ms_status = MS_STATUS_OK;
    MS_MSG msg;

    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
    params.speed = speed;

#ifdef HIJACK_CONNECTION_FOR_TESTING
    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_STREAM_FROM_NETWORK ||
	ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT ||
	ms_test_con_type_to_hijack == MS_XCON_TYPE_IPTV_LIVE)
    {
	/* send the response, as there is no set speed on playabck to network */
	msg.type = E_MS_MSG_TYPE_NFY_SPEED;
	msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
	msg.u.nfy_speed.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
	msg.u.nfy_speed.status = Convert2MSMSpStatus(MS_STATUS_OK);
	msg.u.nfy_speed.speed = speed;
	FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
	return;
    }
#endif /* HIJACK_CONNECTION_FOR_TESTING */

#ifdef HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK
    /* send the response, as there is no set speed on playabck to network */
    msg.type = E_MS_MSG_TYPE_NFY_SPEED;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_speed.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
    msg.u.nfy_speed.status = Convert2MSMSpStatus(MS_STATUS_OK);
    msg.u.nfy_speed.speed = speed;
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    return;
#endif /* HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK */


    action_list.xcon_type = p_item->GetXconType();

    /* do the set speed action */
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_SPEED;
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    /* EOF from client is signaled via unique set speed. */
	    if(speed == HOME_NETWORK_EOF_SPEED_HINT)
	    {
		/* No speed should be sent as item relys on the previous speed to signal EOF/BOF direction. */
		params.params_bit_mask = 0;
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_CHECK_EOF;
		XDEBUG_TRACE1_0("IN playback to net , received EOF speed. (0x5000) ");
	    }
	    else
	    {
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_SPEED;
	    }
	    break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    /* EOF from client is signaled via unique set speed. */
	    if(speed == HOME_NETWORK_EOF_SPEED_HINT)
	    {
		/* No speed should be sent as item relys on the previous speed to signal EOF/BOF direction. */
		params.params_bit_mask = 0;
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_CHECK_EOF;
		XDEBUG_TRACE1_0("IN playback to net , received EOF speed. (0x5000) ");
	    }
	    else
	    {
	        action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_SPEED;
	    }
	    break;
        case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_SPEED;
            break;
	case MS_XCON_TYPE_CLIENT_IMPORT:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_SET_SPEED;
	    break;
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_SPEED;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_SPEED;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    MS_ASSERT_ZERO("SetSpeed is not supported at this xcon_type");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	    break;
    }
#ifdef ENABLE_DYNAMIC
    if (MS_XCON_TYPE_LOCAL_PLAYBACK == p_item->GetXconType())
    {
	SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);

	if (p_splicer == NULL)
	{
	    MS_ASSERT_ZERO("splicer with that xcon does not exist");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	p_splicer->ItemDoActionList(h_media_connection, &action_list, &params, SplicerSpeedSet);
    }
    else
    {
	p_item->DoActionList(&action_list, &params, SpeedSet);
    }
#else
    p_item->DoActionList(&action_list, &params, SpeedSet);
#endif

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	/* raise failure cb */
	msg.type = E_MS_MSG_TYPE_NFY_SPEED;
	msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
	msg.u.nfy_speed.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
	msg.u.nfy_speed.status = Convert2MSMSpStatus(ms_status);
	FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }

}


/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleGetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection)
/*!<
  \Description: Handle MS_FUSION::GetSpeed request on the reactor thread
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetSpeed");
    ITEM_ACTION_LIST action_list;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_STATUS 	 	 ms_status = MS_STATUS_OK;
    MS_MSG msg;

    action_list.xcon_type = p_item->GetXconType();

    /* do the set speed action */
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION;
/* 	    MS_ASSERT_ZERO("GetSpeed is not yet supported at playback_to_net"); */
/* 	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED); */
	    break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_GET_SPEED_POSITION;
	    break;
	case MS_XCON_TYPE_CLIENT_IMPORT:
	    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_GET_SPEED_POSITION;
	    break;
        case MS_XCON_TYPE_PLAY_USER_CONTENT:
            MS_ASSERT_ZERO("get speed for MS_XCON_TYPE_PLAY_USER_CONTENT not supported yet");
            break;
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_GET_SPEED;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_SPEED;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("GetSpeed is not supported at this xcon_type");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	    break;
    }
#ifdef ENABLE_DYNAMIC
    if (MS_XCON_TYPE_LOCAL_PLAYBACK == action_list.xcon_type)
    {
	SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);

	if (p_splicer == NULL)
	{
	    MS_ASSERT_ZERO("splicer with that xcon does not exist");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	p_splicer->ItemDoActionList(h_media_connection, &action_list, NULL, SplicerSpeedRetrieved);
    }
    else
    {
    p_item->DoActionList(&action_list, NULL, SpeedRetrieved);
    }
#else
    p_item->DoActionList(&action_list, NULL, SpeedRetrieved);
#endif
XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	/* raise failure cb */
	msg.type = E_MS_MSG_TYPE_NFY_SPEED;
	msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
	msg.u.nfy_speed.nfy_reason = MSM_SP_NFY_REASON_QUERY;
	msg.u.nfy_speed.status = Convert2MSMSpStatus(ms_status);
	FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }

}

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleSetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MS_SP_REF_POINT     reference_point,
    xint64_t             offset_in_milli)
/*!<
  \Description: Handle MS_FUSION::SetPosition request on the reactor thread
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- reference_point : Defines whether the position change is relative
  to the beginning, end or current position in the V-file.
  \- offset_in_milli : The offset in milliseconds from the reference point
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetPosition");

    ITEM_PARAMS params;
    ITEM_ACTION_LIST action_list;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    MS_MSG msg;


    memset(&params, 0, sizeof(params));
    params.params_bit_mask =
	(uint32_t)E_ITEM_PARAM_TYPE_POSITION;

    switch (reference_point)
    {
	case MS_SP_REF_POINT_ABS_START:
	    params.pos.from_where = MS_REF_POINT_START;
	    break;
	case MS_SP_REF_POINT_ABS_END:
	    params.pos.from_where = MS_REF_POINT_END;
	    break;
	case MS_SP_REF_POINT_CURRENT:
	    XDEBUG_WARN1_0("Reference point current not supported in Fusion! "
			   "there might be problems when handling EOF or jump over GC hole.");
	    params.pos.from_where = MS_REF_POINT_CURRENT;
	    break;
	case MS_SP_REF_POINT_INVALID:
	case MS_SP_REF_POINT_LAST:
	    MS_ASSERT_ZERO("Invalid reference point");
	    break;
    }

    xint64_t_to_XI64(&offset_in_milli, &params.pos.time_pos);

    /* set position from the user is always by time */
    params.pos.type = MS_POSITION_TYPE_BY_TIME;

#ifdef HIJACK_CONNECTION_FOR_TESTING
    if (ms_test_con_type_to_hijack == MS_XCON_TYPE_STREAM_FROM_NETWORK ||
	ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT ||
	ms_test_con_type_to_hijack == MS_XCON_TYPE_IPTV_LIVE)
    {
	/* send the response, as there is no set position in playback to network */
	msg.type = E_MS_MSG_TYPE_NFY_POSITION;
	msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
	msg.u.nfy_position.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
	msg.u.nfy_position.status = Convert2MSMSpStatus(MS_STATUS_OK);
	msg.u.nfy_position.position_in_milli = offset_in_milli;
	FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
	return;
    }
#endif /* HIJACK_CONNECTION_FOR_TESTING */
#ifdef HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK
    /* send the response, as there is no set position in playback to network */
    msg.type = E_MS_MSG_TYPE_NFY_POSITION;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_position.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
    msg.u.nfy_position.status = Convert2MSMSpStatus(MS_STATUS_OK);
    msg.u.nfy_position.position_in_milli = offset_in_milli;
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    return;
#endif /* HIJACK_CONNECTION_FOR_TESTING_TO_SP_TO_NETWORK */
/* do the set position action */
    action_list.xcon_type = p_item->GetXconType();
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_POSITION;
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_POSITION;
	    break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_POSITION;
	    break;
	case MS_XCON_TYPE_CLIENT_IMPORT:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_SET_POSITION;
	    break;
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_POSITION;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_POSITION;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_POSITION;
	    break ;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_POSITION;
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    MS_ASSERT_ZERO("SetPosition is not supported at this xcon_type");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	    break;
    }

#ifdef ENABLE_DYNAMIC
    if (MS_XCON_TYPE_LOCAL_PLAYBACK == action_list.xcon_type)
    {
	SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);

	if (p_splicer == NULL)
	{
	    MS_ASSERT_ZERO("splicer with that xcon does not exist");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	p_splicer->ItemDoActionList(h_media_connection, &action_list, &params, SplicerPositionSet);
    }
    else
    {
	p_item->DoActionList(&action_list, &params, PositionSet);
    }
#else
    p_item->DoActionList(&action_list, &params, PositionSet);
#endif

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	/* raise failure cb */
	msg.type = E_MS_MSG_TYPE_NFY_POSITION;
	msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
	msg.u.nfy_position.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
	msg.u.nfy_position.status = Convert2MSMSpStatus(ms_status);
	FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }
}


/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleGetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection)
/*!<
  \Description: Handle MS_FUSION::GetPosition request on the reactor thread
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetPosition");
    ITEM_ACTION_LIST action_list;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_STATUS 	 	 ms_status = MS_STATUS_OK;
    MS_MSG 		 msg;

    /* do the set speed action */
    action_list.xcon_type = p_item->GetXconType();
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION;
           /*  MS_ASSERT_ZERO("GetPosition is not yet supported at playback_to_net"); */
           /*  XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED); */
	    break;
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_GET_SPEED_POSITION;
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_SPEED_POSITION;
	    break;
        case MS_XCON_TYPE_PLAY_USER_CONTENT:
            action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION;
            break;

	case MS_XCON_TYPE_CLIENT_IMPORT:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_GET_SPEED_POSITION;
	    break;

	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_GET_POSITION;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION;
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("GetPosition is not supported at this xcon_type");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	    break;
    }
#ifdef ENABLE_DYNAMIC
    if (MS_XCON_TYPE_LOCAL_PLAYBACK == action_list.xcon_type)
    {
	SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);

	if (p_splicer == NULL)
	{
	    MS_ASSERT_ZERO("splicer with that xcon does not exist");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	p_splicer->ItemDoActionList(h_media_connection, &action_list, NULL, SplicerPositionRetrieved);
    }
    else
    {
    p_item->DoActionList(&action_list, NULL, PositionRetrieved);
    }
#else
    p_item->DoActionList(&action_list, NULL, PositionRetrieved);
#endif

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	/* raise failure cb */
	msg.type = E_MS_MSG_TYPE_NFY_POSITION;
	msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
	msg.u.nfy_position.nfy_reason = MSM_SP_NFY_REASON_QUERY;
	msg.u.nfy_position.status = Convert2MSMSpStatus(ms_status);
	FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }

}

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleGetDuration(
    MCM_MEDIACONN_HANDLE h_media_connection)
/*!<
  \Description: Handle MS_SP_GetDuration request on the reactor thread
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetDuration");
    ITEM_ACTION_LIST action_list;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_STATUS 	 	 ms_status = MS_STATUS_OK;
    MS_MSG 		 msg;

    MS_ASSERT (p_item != NULL);

    /* do the get duration action */
    action_list.xcon_type = p_item->GetXconType();
    switch (p_item->GetXconType())
    {
    case MS_XCON_TYPE_PLAY_USER_CONTENT:
            action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_DURATION;
            break;
    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
            action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_GET_DURATION;
            break;
    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
            action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_DURATION;
            break;
	default:
	    XDEBUG_ERR1_1("get duration is not supported for xcon type: %d",p_item->GetXconType());
	    MS_ASSERT_ZERO("GetDuration is not supported at this xcon_type");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	    break;
    }

    p_item->DoActionList(&action_list, NULL, DurationRetrieved);


XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	/* raise failure cb */
	msg.type = E_MS_MSG_TYPE_NFY_DURATION;
	msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
	msg.u.nfy_duration.nfy_reason = MSM_SP_NFY_REASON_QUERY;
	msg.u.nfy_duration.status = Convert2MSMSpStatus(ms_status);
	FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }

}

/*---------------------------------------------------------------------------*/
void MS_FUSION::HandleAdvanceFrames(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t              num_frames)
/*!<
  \Description: Handle MS_FUSION::AdvaceFrames request on the reactor thread
  \Parameters:
  \- h_media_connection : The Media Connection Handle.
  \- num_frames : The number of frames to advance. Positive values mean advance
  forward, negative values mean advance in reverse direction.
  Note: Only '1' is currently supported (one)
  \*---------------------------------------------------------------------------*/
{
    ITEM_PARAMS params;
    ITEM_ACTION_LIST action_list;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_ADVANCE_FRAMES;

    if (num_frames >= 0)
    {
	params.advance_frames.is_forward = XTRUE;
	params.advance_frames.num_of_frames = num_frames;
    }
    else
    {
	params.advance_frames.is_forward = XFALSE;
	params.advance_frames.num_of_frames = (XULONG) (-1*num_frames);
    }

    /* do the set position action */
    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_ADVANCE_FRAMES;
    p_item->DoActionList(&action_list, NULL, FramesAdvanced);
}
/*---------------------------------------------------------------------------*/
#ifdef MS_STREAM_IMPORT_FUSION
void MS_FUSION::HandleUpdateSpPlayInfo(
    MCM_MEDIACONN_HANDLE h_media_connection,
    const XI64*          stream_offset,
    SYSTEMLOCATOR_Handle vfile_locator)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::HandleUpdateSpPlayInfo");

    ITEM_PARAMS           params;
    ITEM                 *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_STATUS             ms_status;

    /* reset the param bag */
    memset(&params, 0, sizeof(params));

    ms_status = ParseFullFileNameFromVFileLocator(
	vfile_locator,
	params.sp_play_info.vfile_name,
	MS_MAX_FILE_NAME);
    XERR_GO(ms_status == MS_STATUS_OK);

    XI64Set(&params.sp_play_info.stream_offset, stream_offset);

    params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_EXT_PARAMS;
    params.ext_params_bit_mask |= (uint32_t)E_ITEM_EXT_PARAM_TYPE_CLIENT_IMPORT_PLAY_INFO;

    XDEBUG_TRACE1_2("Updating Item-params: NFF-stream_offset=%s, vfile_name=%s",
		    XI64ToChar(&params.sp_play_info.stream_offset), params.sp_play_info.vfile_name);
    p_item->UpdateParams(&params);

XDEBUG_EXIT_POINT:
    return;
}
#endif /* MS_STREAM_IMPORT_FUSION */

/******************************************************************************/
/*        Callback functions from MS core to the high level API               */
/******************************************************************************/

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ConnectionPreparedOpenMDI(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConnectionPreparedOpenMDI");

   /* if the action-list included action of HEAD request - update the
      state of the head request in the request entry from RUNNING to INVALID */
    if (  ( (p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) &&
            (p_action_list->actions_bit_map & (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)) ||
          ( (p_action_list->xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
            (p_action_list->actions_bit_map & (uint32_t)E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)))
    {
        XDEBUG_TRACE1_0("Since a head request is completed - updating its state");
#ifdef ENABLE_STREAM_TO_NETWORK
        HorizontalClientUpdateRequestState(p_item, "HEAD", E_NET_REQUEST_STATE_INVALID);
#endif
    }

    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_INDEX_FILES,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ConnectionPreparedOpenedChunkInput(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ConnectionPreparedOpenedTranscodeOutputBuffer(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS,
	Convert2MSMDevicemanStatus(result));
}


/**
 * @brief Recieves the params, and starts the buffering accordingly
 * (i.e. with or without video and audio actions).
 *
 * @param[in] p_item
 * @param[in] p_params
 * @param[in] result
 * @return none
 */
void MS_FUSION::HandlePrepareBufferStreamWithItemParams(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferStreamWithItemParams");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));


    XDEBUG_TRACE1_5("result=%d, got params: %s, %s, video_added=%s, audio_added=%s",
		    result,
		    XBOOL_TO_STRING(p_params->params_bit_mask &
				    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED),
		    XBOOL_TO_STRING(p_params->params_bit_mask &
				    (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED),
		    XBOOL_TO_STRING(p_params->is_video_added),
		    XBOOL_TO_STRING(p_params->is_audio_added));

    /* start buffering -  relevant actions: */
    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;

    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
                                     (uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING ;
#if 0
    action_list.actions_bit_map =(uint32_t)E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS;

    if (p_item->GetConnectionEncryptionType() == MS_CONNECTION_ENCRYPTION_TYPE_DRM)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_DRM_BUFFERS  ;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
    }

#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
    action_list.actions_bit_map += (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_DRM;
#endif/*  defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) */
#endif
    p_item->DoActionList(&action_list,
		      NULL,
		      ConnectionPreparedBufferStream);
}

/**
 * @brief Recieves the params, and starts the buffering accordingly
 * (i.e. with or without video and audio actions).
 *
 * @param[in] p_item
 * @param[in] p_params
 * @param[in] result
 * @return none
 */

void MS_FUSION::HandleItemConfigComponent (
            MCM_MEDIACONN_HANDLE              h_media_connection,
            MS_COMPONENT_CONFIG_OPERATION     operation,
            MS_COMPONENT_TYPE                 component,
            uint32_t                          pid,
            MS_COMPONENT_ENCODING_TYPE        enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponent");

    ITEM_ACTION_LIST  action_list;
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_PARAMS item_params;
    MS_XCON_TYPE xcon_type;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

    if (p_item == NULL)
    {
        MS_ASSERT_ZERO("item with that xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    XDEBUG_TRACE1_3("h_media_connection: %d, operation: %d, component: %d",
       h_media_connection,operation,component );

    memset(&action_list, 0, sizeof(action_list));
    memset(&item_params, 0, sizeof(item_params));

    xcon_type = p_item->GetXconType();

    if(xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
        /* start buffering -  relevant actions: */
        action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
        action_list.actions_bit_map =(uint32_t)E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS;

        switch(operation)
        {
        case MS_COMPONENT_OPERATION_ADD:
            switch(component)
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

                action_list.actions_bit_map |=
                    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
                    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
                break;

            case MS_COMPONENT_AUDIO:
                /* set "has audio" param to true. No need to update params
                   as they are passed along with the action list. */
                item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
                item_params.is_audio_added = XTRUE;
                item_params.params_bit_mask |=
                (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
                item_params.audio_pid = pid;

                action_list.actions_bit_map |=
                    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
                    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
                break;
            default:
                XDEBUG_ERR1_1("unhandled component:%d", component);
                break;
            }

            p_item->DoActionList(&action_list,
                      &item_params,
                      ComponentConfigured);
            break;

        case MS_COMPONENT_OPERATION_REMOVE:
            switch(component)
            {
            case MS_COMPONENT_VIDEO:
                item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
                item_params.is_video_added = XFALSE;

                action_list.actions_bit_map |=
                    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
                    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
                break;

            case MS_COMPONENT_AUDIO:
                item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;;
                item_params.is_audio_added = XFALSE;

                action_list.actions_bit_map |=
                    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
                    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
                break;
            default:
                XDEBUG_ERR1_1("unhandled component:%d", component);
                break;
            }

            p_item->UndoActionList(&action_list, ComponentUnconfigured);

            /* update the video/audio added params */
            p_item->UpdateParams(&item_params);

            break;

        case MS_COMPONENT_OPERATION_REMOVE_ALL:
            action_list.actions_bit_map |=
                (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
                (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
                (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
                (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;

            /* set "has audio/video" param to false. Update Params. */
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
            item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
            item_params.is_audio_added = XFALSE;
            item_params.is_video_added = XFALSE;

            p_item->UndoActionList(&action_list, ComponentUnconfigured);

            /* update the video/audio added params */
            p_item->UpdateParams(&item_params);

            break;

        default:
            XDEBUG_ERR1_1("unhandled operation:%d", operation);
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
        }
    }
    else
    {
        ms_status = MS_STATUS_NOT_ALLOWED;
        XDEBUG_ERR1_1("config component is not handled for xcon_type:%d", xcon_type);
        MS_ASSERT_ZERO("config component not handled");
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        SendNfyConfigComponent(h_media_connection,
                       operation,
                       component,
                       ms_status);
    }
}

void MS_FUSION::HandleItemControlComponent(
        MCM_MEDIACONN_HANDLE    h_media_connection,
        XBOOL                   is_enabled,
        MS_COMPONENT_TYPE       component)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemControlComponent");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    MS_XCON_TYPE xcon_type;
    ITEM_PARAMS * p_params;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

	memset(&action_list, 0, sizeof(action_list));

    if (p_item == NULL)
    {
        MS_ASSERT_ZERO("item with that xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    p_params = p_item->GetParams();
    xcon_type = p_item->GetXconType();

    if(xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
        action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
        switch (component)
        {
            case MS_COMPONENT_VIDEO:
                if (XBOOLIFY(p_params->params_bit_mask &
                     (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
                    p_params->is_video_added)
                {
                    action_list.actions_bit_map |=
                        (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO;
                }
                break;

            case MS_COMPONENT_AUDIO:
                if (XBOOLIFY(p_params->params_bit_mask &
                     (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
                    p_params->is_audio_added)
                {
                    action_list.actions_bit_map |=
                        (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO;
                }
                break;

            default:
                XDEBUG_ERR1_1("unhandled component:%d", component);
                break;
        } /* end of switch on component */
    }
    else
    {
        ms_status = MS_STATUS_NOT_ALLOWED;
        XDEBUG_ERR1_1("config component is not handled for xcon_type:%d", xcon_type);
        MS_ASSERT_ZERO("config component not handled");
    }

    if(action_list.actions_bit_map == 0 )
    {
        XDEBUG_WARN1_0("No audio or video in stream ??? ");
    }

    if (is_enabled)
    {
        p_item->DoActionList(&action_list, NULL, ComponentEnabled);
    }
    else
    {
        p_item->UndoActionList(&action_list, ComponentDisabled);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
    MS_ASSERT_ZERO("item control component failed");
    SendNfyControlComponent(h_media_connection,
                    is_enabled,
                    component,
                    ms_status);

    }
}

/**
 * @brief Recieves the params, and starts the buffering accordingly
 * (i.e. with or without video and audio actions).
 *
 * @param[in] p_item
 * @param[in] p_params
 * @param[in] result
 * @return none
 */
void MS_FUSION::HandlePrepareBufferStreamWithItemParams_Transcoding(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferStreamWithItemParams_Transcoding");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));


    XDEBUG_TRACE1_5("result=%d, got params: %s, %s, video_added=%s, audio_added=%s",
					result,
					XBOOL_TO_STRING(p_params->params_bit_mask &
									(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED),
					XBOOL_TO_STRING(p_params->params_bit_mask &
									(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED),
					XBOOL_TO_STRING(p_params->is_video_added),
					XBOOL_TO_STRING(p_params->is_audio_added));

    /* start buffering -  relevant actions: */
	action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;

	action_list.actions_bit_map = (uint32_t) E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT |
	(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_BUFFERING |
	(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST;

    if (p_item->GetConnectionEncryptionType() == MS_CONNECTION_ENCRYPTION_TYPE_DRM)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_DRM_BUFFERS  ;
    }

	if (XBOOLIFY(p_params->params_bit_mask &
					 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
		p_params->is_video_added)
	{
		action_list.actions_bit_map |=
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER;
		}

    if (XBOOLIFY(p_params->params_bit_mask &
				 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
		p_params->is_audio_added)
    {
		action_list.actions_bit_map |=
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER;
    }

    p_item->DoActionList(&action_list,
			 NULL,
		      ConnectionPreparedBufferStream);
}

/**
 * @brief Recieves the params, and starts the buffering accordingly
 * (i.e. with or without video and audio actions).
 *
 * @param[in] p_item
 * @param[in] p_params
 * @param[in] result
 * @return none
 */
void MS_FUSION::HandlePrepareBufferStreamWithItemParams_StreamFromNet(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    /* @todo do I really want to duplicate this function for a diff xcon & bit map, or there is a batter way? */
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferStreamWithItemParams_StreamFromNet");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));


    XDEBUG_TRACE1_5("result=%d, got params: %s, %s, video_added=%s, audio_added=%s",
		    result,
		    XBOOL_TO_STRING(p_params->params_bit_mask &
				    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED),
		    XBOOL_TO_STRING(p_params->params_bit_mask &
				    (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED),
		    XBOOL_TO_STRING(p_params->is_video_added),
		    XBOOL_TO_STRING(p_params->is_audio_added));

    /* start buffering -  relevant actions: */
    action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
    action_list.actions_bit_map =  (uint32_t) E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT |
	(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_DRM_BUFFERS |
	(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING ;

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
    }

    action_list.actions_bit_map |=
           (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;

#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM)
    action_list.actions_bit_map += (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM;
#endif/*  defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM) */

    p_item->DoActionList(&action_list,
		      NULL,
		      ConnectionPreparedBufferStream);
}

/*
 * @brief Recieves the device param, and prepare the chunk input accordingly if needed
 * (i.e. replay device in use, or call ITEM_DoActionList).
 *
 * @param[in] *p_user_data
 * @param[in] xconn
 * @param[in] *p_results
 * @param[in] num_results

 * @return none
 */
void MS_FUSION::HandlePrepareOpenChunkInputResolvedDevice_StreamFromNet(
    _in_ void                  *p_user_data,
    _in_ XCONNECTION            xconn,
    _in_ RESOLVE_DEVICE_RESULT *p_results,
    _in_ int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareOpenChunkInputResolvedDevice_StreamFromNet");
    ITEM     *p_item = (ITEM*)p_user_data;
    ITEM *p_other_item;
    ITEM_ACTION_LIST   action_list;
    MS_STATUS  ms_status = MS_STATUS_OK;

    memset(&action_list, 0, sizeof(action_list));

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_CHUNK_INPUT));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_CHUNK_INPUT))
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(ms_status, p_results[0].resolve_status);
    }

    XDEBUG_TRACE1_1("Resolved demux chunk input is %s",
		    p_results[0].dev_path);

    p_other_item = ITEM_MGR::GetItemByChunkInputName(p_results[0].dev_path);

    if (p_other_item == NULL)
    {
	XDEBUG_TRACE1_0("There is no other item using this chunk input, can perform the action list");
	action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
	action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY;
	p_item->DoActionList(&action_list,
			  NULL,
			  ConnectionPreparedOpenedChunkInput);
    }
    else
    {
	XDEBUG_TRACE1_1("There is another connection (%d) using this chunk input, reply device in use", p_other_item->GetXconnection());
	SendActivityResponseNfy(
	    p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	    Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during prepare. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	    Convert2MSMDevicemanStatus(ms_status));
    }

}

#if (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))
/*
 * @brief Recieves the device param, and prepare the chunk input accordingly if needed
 * (i.e. replay device in use, or call ITEM_DoActionList).
 *
 * @param[in] *p_user_data
 * @param[in] xconn
 * @param[in] *p_results
 * @param[in] num_results

 * @return none
 */
void MS_FUSION::HandlePrepareOpenChunkInputResolvedDevice_PlaybackCAToNet(
    _in_ void                  *p_user_data,
    _in_ XCONNECTION            xconn,
    _in_ RESOLVE_DEVICE_RESULT *p_results,
    _in_ int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareOpenChunkInputResolvedDevice_PlaybackCAToNet");
    ITEM     *p_item = (ITEM*)p_user_data;
    ITEM *p_other_item;
    ITEM_ACTION_LIST   action_list;
    MS_STATUS  ms_status = MS_STATUS_OK;

    memset(&action_list, 0, sizeof(action_list));

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_CHUNK_INPUT));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_CHUNK_INPUT))
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(ms_status, p_results[0].resolve_status);
    }

    XDEBUG_TRACE1_1("Resolved demux chunk input is %s",
		    p_results[0].dev_path);

    p_other_item = ITEM_MGR::GetItemByChunkInputName(p_results[0].dev_path);

    if (p_other_item == NULL)
    {
	XDEBUG_TRACE1_0("There is no other item using this chunk input, can perform the action list");
        action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
        action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXIN;
	p_item->DoActionList(&action_list,
			     NULL,
			     ConnectionPreparedOpenedChunkInput);
    }
    else
    {
	XDEBUG_TRACE1_1("There is another connection (%d) using this chunk input, reply device in use", p_other_item->GetXconnection());
	SendActivityResponseNfy(
	    p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	    Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during prepare. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	    Convert2MSMDevicemanStatus(ms_status));
    }

}


/*
 * @brief Recieves the device param, and prepare the demux out accordingly if needed
 * (i.e. reply device in use, or call ITEM_DoActionList).
 *
 * @param[in] *p_user_data
 * @param[in] xconn
 * @param[in] *p_results
 * @param[in] num_results

 * @return none
 */
void MS_FUSION::HandlePrepareDemuxOutputResolvedDevice_PlaybackCAToNet(
    _in_ void                  *p_user_data,
    _in_ XCONNECTION            xconn,
    _in_ RESOLVE_DEVICE_RESULT *p_results,
    _in_ int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareDemuxOutputResolvedDevice_PlaybackCAToNet");
    ITEM     *p_item = (ITEM*)p_user_data;
    ITEM *p_other_item;
    ITEM_ACTION_LIST   action_list;
    MS_STATUS  ms_status = MS_STATUS_OK;

    memset(&action_list, 0, sizeof(action_list));

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_DEMUX_OUTPUT));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_DEMUX_OUTPUT))
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(ms_status, p_results[0].resolve_status);
    }

    XDEBUG_TRACE1_1("Resolved demux output is %s",
		    p_results[0].dev_path);

    p_other_item = ITEM_MGR::GetItemByDemuxOutputName(p_results[0].dev_path);

    if (p_other_item == NULL)
    {
	XDEBUG_TRACE1_0("There is no other item using this demux output, can perform the action list");
	action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK;
	action_list.actions_bit_map = (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXOUT;
	p_item->DoActionList(&action_list,
	                     NULL,
			     ConnectionPreparedOpenedDemuxOutput);
    }
    else
    {
	XDEBUG_TRACE1_1("There is another connection (%d) using this demux output, reply device in use", p_other_item->GetXconnection());
	SendActivityResponseNfy(
	    p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT,
	    Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during prepare. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT,
	    Convert2MSMDevicemanStatus(ms_status));
    }

}
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED) */

/*
 * @brief Recieves the device param, and prepare the chunk input accordingly if needed
 * (i.e. replay device in use, or call ITEM_DoActionList).
 *
 * @param[in] *p_user_data
 * @param[in] xconn
 * @param[in] *p_results
 * @param[in] num_results

 * @return none
 */
void MS_FUSION::HandlePrepareOpenChunkInputResolvedDevice_IPTV(
    _in_ void                  *p_user_data,
    _in_ XCONNECTION            xconn,
    _in_ RESOLVE_DEVICE_RESULT *p_results,
    _in_ int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareOpenChunkInputResolvedDevice_IPTV");
    ITEM     		*p_item        = (ITEM*)p_user_data;
    ITEM 		*p_other_item;
    ITEM_ACTION_LIST   	 action_list;
    MS_STATUS  		 ms_status     = MS_STATUS_OK;
    XBOOL 		 device_in_use = XFALSE;
    XCONNECTION          xcon 	       = p_item->GetXconnection();
    SESSION             *p_session     = SESSION_MGR::GetSessionByXcon(xcon);
    ITEM_VARIABLE         item_var;

    memset(&action_list, 0, sizeof(action_list));

    MS_ASSERT((num_results == 1) &&
	      (p_results[0].dev_type == E_MS_DEV_TYPE_CHUNK_INPUT) );

    if ((num_results != 1) ||
	(p_results[0].dev_type != E_MS_DEV_TYPE_CHUNK_INPUT))
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(ms_status, p_results[0].resolve_status);
    }

    XDEBUG_TRACE1_1("Resolved demux chunk input is %s",
                    p_results[1].dev_path);

    p_item->GetVariable(
	E_ITEM_VAR_TYPE_IPTV_INPUT_DEV_NAME,
	&item_var);

    p_other_item = ITEM_MGR::GetPreparedItemByIPTVInputName(item_var.u.iptv_input_dev_name.iptv_input_dev_name);
    if (p_other_item != NULL)
    {
	XDEBUG_TRACE1_1("There is another connection (%d) using this IPTVInput", p_other_item->GetXconnection());
	if(p_item->IsIPTVInputIdetical(p_other_item) == XTRUE)
	{
	    /* IPTV Input tuning params identical. continue with the prepare.  */
            /* this can be the case if we open a new recording on a channel that we already see in live. */
	    XDEBUG_TRACE1_0("IPTV Input tuning params identical. can perform the action list.");
	    device_in_use = XFALSE;
	}
	else
	{
	    /* different IPTV Inputs */
	    XDEBUG_TRACE1_0("IPTV Input tuning params different. return device in use.");
	    device_in_use = XTRUE;
	}
    }
    else
    {
	XDEBUG_TRACE1_0("There is no other item using this IPTVInput");
	device_in_use = XFALSE;
    }

    if(device_in_use == XFALSE)
    {
	p_other_item = ITEM_MGR::GetItemByChunkInputName(p_results[0].dev_path);
	if (p_other_item != NULL)
	{
            XDEBUG_TRACE1_1("There is another connection id=%d using this Chunk Input.",p_other_item->GetXconnection());
	    device_in_use = XTRUE;
	}
	else
	{
	    XDEBUG_TRACE1_0("There is no other item using this Chunk Input.");
	    device_in_use = XFALSE;
	}
    }

    if (device_in_use == XTRUE)
    {
	XDEBUG_TRACE1_0("Reply DEVICE_IN_USE.");
	SendActivityResponseNfy(
	    xcon,
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	    Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
    }
    else
    {
	XDEBUG_TRACE1_0("Can continue with preparation.");

        action_list.xcon_type = p_item->GetXconType();
	if(p_item->GetXconType() == MS_XCON_TYPE_IPTV_LIVE)
	{
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM;
	}
	else if(p_item->GetXconType() == MS_XCON_TYPE_IPTV_RECORD)
	{
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_IPTV_REC_ACT_PREPARE_TO_STREAM;
	}
	else
	{
	    MS_ASSERT_ZERO("This activity cannot be used in this xcon");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	p_session->DoActionList(xcon,
				&action_list,
				NULL,
				ConnectionPreparedOpenedChunkInput);

    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during prepare. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    xcon,
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	    Convert2MSMDevicemanStatus(ms_status));
    }
}


void MS_FUSION::HandlePrepareBufferStreamWithItemParams_ClientImport(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferStreamWithItemParams_ClientImport");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));


    XDEBUG_TRACE1_5("result=%s, got params: %s, %s, video_added=%s, audio_added=%s",
		    MS_COMMON::StatusToString(result),
		    XBOOL_TO_STRING(p_params->params_bit_mask &
				    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED),
		    XBOOL_TO_STRING(p_params->params_bit_mask &
				    (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED),
		    XBOOL_TO_STRING(p_params->is_video_added),
		    XBOOL_TO_STRING(p_params->is_audio_added));

    /* start buffering -  relevant actions: */
    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
    action_list.actions_bit_map = (uint32_t) E_ITEM_CLIENT_IMPORT_ACT_MMAP_CHUNK_INPUT |
	(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_BUFFERING;

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_DECODER |
	    (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
    }

    action_list.actions_bit_map |=
           (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_FLUSH_BUFFERS;

    p_item->DoActionList(
		      &action_list,
		      NULL,
		      ConnectionPreparedBufferStream);
}
#ifdef ENABLE_ABR
/**
 * @brief Recieves the params, and starts the buffering accordingly
 * (i.e. with or without video and audio actions).
 *
 * @param[in] p_item
 * @param[in] p_params
 * @param[in] result
 * @return none
 */
void MS_FUSION::HandlePrepareBufferStream_Abr(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferStream_Abr");

    ITEM_ACTION_LIST  action_list;

    XDEBUG_TRACE1_0("in");

    memset(&action_list, 0, sizeof(action_list));

    /* start buffering -  relevant actions: */
    action_list.xcon_type = p_item->GetXconType();

    if((action_list.xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE) || (action_list.xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
    {

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	/* in case of DRM the mmap of chunk input has happened in the "open configure DRM devices"
		stage */
	action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING |
   E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE;
#else
    /* this action list have to run before the start buffering as it performs the mmap for the cunk input device */
    action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT |
	    E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE |
	E_ITEM_ABR_LIVE_ACT_START_BUFFERING;
#endif
    }
    else if((action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) ||
	    (action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
    {
	action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE |
	    E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_BUFFERING;
    }
    else if (action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
    {
	action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_ABR_MODE |
	    E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_PREPARE;
    }
    else
    {
	/* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	MS_ASSERT_ZERO("invalid ABR connection");
    }

    p_item->DoActionList(&action_list,
		      NULL,
		      ConnectionPreparedBufferStream);
}


/**
 * @brief
 *
 * @param[in] p_item

 * @return none
 */
void MS_FUSION::HandlePrepareDRM_Abr(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareDRM_Abr");

    ITEM_ACTION_LIST  action_list;

    XDEBUG_TRACE1_0("in");

    memset(&action_list, 0, sizeof(action_list));

    /* start buffering -  relevant actions: */
    action_list.xcon_type = p_item->GetXconType();

    if((action_list.xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE) ||
       (action_list.xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
    {
	action_list.actions_bit_map = (uint32_t)
	    E_ITEM_ABR_LIVE_ACT_PREPARE_DRM;

	/* We want the mmap chunk input to happen before the configure DRM operation so we can
	   pass "device instance" of chunk input to drm */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT;
#endif

    }
    else if((action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) ||
	    (action_list.xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
    {
	action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM;
    }
    else
    {
	/* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	MS_ASSERT_ZERO("invalid ABR-DRM connection");
    }

    p_item->DoActionList(&action_list,
			 NULL,
			 ConnectionPreparedOpenedDRMDevices);

    return;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::createABRIassetType(_in_ ABR_ASSET_TYPE asset_type,uint32_t *sys_object_asset_type)
/*!<
  \Description: Convets a ABR asset type to system object ABRI asset type
  \Parameters:
  \- asset type - the ABR asset type to convert to system object asset type
  \Returns: a system oebject type representing the given ABR asset type
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS ms_status = MS_STATUS_OK;
    switch(asset_type)
    {
    case ABR_ASSET_TYPE_LIVE:
        *sys_object_asset_type = SYSTEMOBJECT_ABRI_CURRENT_ASSET_TYPE_LIVE;
		break;
    case ABR_ASSET_TYPE_VOD:
        *sys_object_asset_type = SYSTEMOBJECT_ABRI_CURRENT_ASSET_TYPE_VOD;
		break;
    case ABR_ASSET_TYPE_GROWING_VOD:
        *sys_object_asset_type = SYSTEMOBJECT_ABRI_CURRENT_ASSET_TYPE_VOD_GROWING;
		break;
    default:
        ms_status = MS_STATUS_ERROR;
    }
    return ms_status;
}

/**
 * @brief create a new ABRI object and send it.
 * @param p_item  - the item on which the asset length is updated
 * @param p_event - all of the info needed about the event of type E_ITEM_EVENT_TYPE_ABR_ABRI
*/
void MS_FUSION::CreateAndSendABRIObject(ITEM *p_item, ITEM_EVENT_ABR_ABRI *p_event)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateAndSendABRIObject");

    SYSTEMOBJECT_HANDLE abri_handle = SYSTEMOBJECT_HANDLE_INVALID;
    SYSTEM_STATUS       sys_stat = SYSTEMOBJECT_STATUS_OK;
    MS_STATUS           ms_status = MS_STATUS_OK;
    uint32_t	        asset_type = 0;

    XDEBUG_TRACE1_0("in");

    MS_XERR_AB(p_item != NULL);
    MS_XERR_AB(p_event != NULL);

    /* create a system object to raise */
    sys_stat =  SYSTEMOBJECT_Create (SYSTEMOBJECT_TYPE_ABRI, &abri_handle);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);

    ms_status = createABRIassetType(p_event->asset_type,&asset_type);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* set MSRI type to diagnostics */
    sys_stat = SYSTEMOBJECT_SetInteger (abri_handle,
                                        SYSTEMOBJECT_ABRI_PROPID_I_CURRENT_ASSET_TYPE,
                                        asset_type);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);

    sys_stat = SYSTEMOBJECT_SetInteger (abri_handle,
                                        SYSTEMOBJECT_ABRI_PROPID_I_ASSET_SIZE ,
                                        p_event->asset_duration);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);



    SendMSONfy((MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
               SYSTEMOBJECT_TYPE_ABRI,
               sys_stat, /* will always be ok */
               abri_handle);


    XDEBUG_EXIT_POINT:
    if (sys_stat != SYSTEMOBJECT_STATUS_OK)
    {
        if (abri_handle == SYSTEMOBJECT_HANDLE_INVALID)
        {
            SYSTEMOBJECT_Delete(abri_handle);
        }
        MS_ASSERT_ZERO("failed to create/set abri system object");
    }

    XDEBUG_TRACE1_0("out");
    return;
}

#endif /* ENABLE_ABR*/


/**
 * @brief
 * @param p_item
 * @param p_params
 * @param result
 *
 * @sa
 */
void MS_FUSION::HandleRunWithItemParams(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithItemParams");

    ITEM_ACTION_LIST  action_list;

    PrepareRunPlaybackActionListByItemParams(&action_list,p_params);

    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
}

void MS_FUSION::PrepareRunPlaybackActionListByItemParams(ITEM_ACTION_LIST *p_action_list, ITEM_PARAMS  *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareRunPlaybackActionListByItemParams");

    memset(p_action_list, 0, sizeof(ITEM_ACTION_LIST));

    p_action_list->xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;

    /* run -  relevant actions: */
    p_action_list->actions_bit_map = /*(uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
                                     (uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING |*/
                                     (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY;
}

void MS_FUSION::HandleRunWithItemParams_ClientImport(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithItemParams_ClientImport");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));

    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;

    /* run -  relevant actions: */

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map =
	    (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_VIDEO;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_AUDIO;
    }
    if(action_list.actions_bit_map == 0 )
    {
	XDEBUG_WARN1_0("No audio or video in stream ??? ");
    }

    action_list.actions_bit_map |= (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_PLAY;

    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
}

void MS_FUSION::HandleRunWithItemParams_StreamFromNet(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithItemParams_StreamFromNet");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));

    action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;

    /* run -  relevant actions: */

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map =
	    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_AUDIO;
    }
    if(action_list.actions_bit_map == 0 )
    {
	XDEBUG_WARN1_0("No audio or video in stream ??? ");
    }

    action_list.actions_bit_map |= (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_PLAY;

    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
}


/**
 * @brief
 * @param p_item
 * @param p_params
 * @param result
 *
 * @sa
 */
void MS_FUSION::HandleRunWithItemParams_Abr(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithItemParams_Abr");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));

    /* this function supports both Live and VOD ABR connections */
    action_list.xcon_type = p_item->GetXconType();

	/* run the action lists to prepare the AV devices */
    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
    }


    /* run the action lists to start the AV devices */
    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
		    (uint32_t)E_ITEM_ABR_LIVE_ACT_START_DECODING_AUDIO;
    }
    if(action_list.actions_bit_map == 0 )
    {
	XDEBUG_WARN1_0("No audio or video in stream ??? ");
    }

    /* run the action list to start the actual injection */
    action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_START_PLAY;

    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
}

#ifdef ENABLE_SMOOTH_STREAMING
/* ---------------------------------------------------------------------------------- */
void MS_FUSION::HandleRunWithSetPosition_SmoothStreaming(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithSetPosition_SmoothStreaming");

    ITEM_PARAMS params;
    ITEM_ACTION_LIST  action_list;

    XDEBUG_TRACE1_0("in");



    if (PlayIsStoppedAndPositionSaved == XTRUE)
    {
	XDEBUG_TRACE1_0("setting position before run");

	memset(&action_list, 0, sizeof(action_list));
	memset(&params, 0, sizeof(params));
	/* this function supports both Live and VOD ABR connections */
	action_list.xcon_type = p_item->GetXconType();

	params.pos.from_where = MS_REF_POINT_START;
	params.pos.type = MS_POSITION_TYPE_BY_TIME;
	params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	XI64Set(&params.pos.time_pos, &CurrentDisplayPosition64);

	action_list.actions_bit_map = (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_POSITION;
	p_item->DoActionList(&action_list, &params, SmoothStreamingPositionSetBeforeRunningConnection);
    }
    else /* otherwise, no PMT change, just do regular run */
    {
	p_item->GetParams(HandleRunWithItemParams_SmoothStreaming);
    }

    return;
}

void MS_FUSION::HandleRunWithItemParams_SmoothStreaming(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithItemParams_SmoothStreaming");

    ITEM_ACTION_LIST  action_list;

    XDEBUG_TRACE1_0("in");

    memset(&action_list, 0, sizeof(action_list));
    /* this function supports both Live and VOD ABR connections */
    action_list.xcon_type = p_item->GetXconType();


    /* run the action lists to prepare the AV/subtitles devices */
    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
   {
       action_list.actions_bit_map |=
	   (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER;
   }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	    p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER;
    }

    if (XBOOLIFY(p_params->uc_params.uc_params_bitmask &
		 (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED) &&
	p_params->uc_params.is_subs_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_SUBTITLES;
    }

    /* run the action list to start the actual injection */
    action_list.actions_bit_map |= (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_PLAY;

    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
}

void MS_FUSION::SmoothStreamingPositionSetBeforeRunningConnection(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SmoothStreamingPositionSetBeforeRunningConnection");

    /* validate position set - can be by time or by packet */
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);

    /* already set the position, remove the position flags */
    ClearPositionFlags();

    if (result == MS_STATUS_OK)
    {
	p_item->GetParams(HandleRunWithItemParams_SmoothStreaming);
    }
    else
    {
	/* otherwise, report the error */
	SendActivityResponseNfy(
	    (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(result));
    }

    return;
}

void MS_FUSION::HandleUpdateHSSProxyInfo(void *a_pHSSProxyInfo)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUpdateHSSProxyInfo");
    SYSTEM_STATUS sys_stat;

    if (HSSProxyInfo.is_proxy_uri_set)
    {
        /* destroy the SYSTEMSTRING object (cloned in ms_pbag.cpp) */
        sys_stat = SYSTEMSTRING_Destroy(HSSProxyInfo.proxy_uri);
        MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));
    }

    HSSProxyInfo = *(MS_HSS_PROXY_INFO*)a_pHSSProxyInfo;

    return;
}

SYSTEM_STATUS MS_FUSION::UpdateHSSProxyInfo(
    MS_HSS_PROXY_INFO*  p_HSSProxyInfo)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateHSSProxyInfo");
    MS_REQUEST req;

    /* build request and send it to the reactor thread */
    req.type = E_MS_REQ_TYPE_UPDATE_HSS_PROXY_INFO;
    req.u.update_hss_proxy_info.hss_proxy_info = *p_HSSProxyInfo;

    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MSM_STATUS_OK;
}

#endif /*ENABLE_SMOOTH_STREAMING*/

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ConnectionPreparedBufferStream(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_BUFFER_STREAM,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ComponentConfigured(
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
    default:
        MS_ASSERT_ZERO("Unhandled xcon type");
        break;
    }
    /* Send async result */
    SendNfyConfigComponent(p_item->GetXconnection(),
               MS_COMPONENT_OPERATION_ADD,
               component,
               result);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ComponentUnconfigured(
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
    default:
        MS_ASSERT_ZERO("Unhandled xcon type");
        break;
    }
    /* Send async result */
    SendNfyConfigComponent(p_item->GetXconnection(),
               operation,
               component,
               result);
}

void MS_FUSION::ComponentEnabled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentEnabled");
    MS_COMPONENT_TYPE component = MS_COMPONENT_TYPE_INVALID;
    switch (p_item->GetXconType())
    {
    case MS_XCON_TYPE_LOCAL_PLAYBACK:
        if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO)
        {
        component = MS_COMPONENT_VIDEO;
        }
        else
        {
        component = MS_COMPONENT_AUDIO;
        }
        break;
    default:
        MS_ASSERT_ZERO("Unhandled xcon type");
        break;
    }

    /* send the result */
    SendNfyControlComponent(
        p_item->GetXconnection(),
        XTRUE,
        component,
        result);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ComponentDisabled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentDisabled");
    MS_COMPONENT_TYPE component = MS_COMPONENT_TYPE_INVALID;
    switch (p_item->GetXconType())
    {
    case MS_XCON_TYPE_LOCAL_PLAYBACK:
        if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO)
        {
        component = MS_COMPONENT_VIDEO;
        }
        else
        {
        component = MS_COMPONENT_AUDIO;
        }
        break;
    default:
        MS_ASSERT_ZERO("Unhandled xcon type");
        break;
    }

    /* send the result */
    SendNfyControlComponent(
        p_item->GetXconnection(),
        XFALSE,
        component,
        result);
}

void MS_FUSION::ConnectionPreparedBufferStreamIPTV(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    /* convert socket error to IPTV socket error as discussed in WP2000 */
    if(result == MS_STATUS_NETWORK_SOCKET_ERROR)
    {
	result = MS_STATUS_NETWORK_IPTV_SOCKET_ERROR;
    }

    SendActivityResponseNfy(
        (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
        MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
        MSM_MC_ACT_BUFFER_STREAM,
        Convert2MSMDevicemanStatus(result));
}



/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ConnectionPreparedOpenedDemuxOutput(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT,
	Convert2MSMDevicemanStatus(result));
}



/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ConnectionPreparedOpenedDRMDevices(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
	Convert2MSMDevicemanStatus(result));
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
#ifdef MS_STREAM_EXPORT_FUSION
void MS_FUSION::ConnectionPreparedExportToNetwork(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_BUFFER_STREAM,
	Convert2MSMDevicemanStatus(result));
}
#endif /*MS_STREAM_EXPORT_FUSION*/

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ConnectionPreparedStartedSIStreaming(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_PLAY_STREAM,
	Convert2MSMDevicemanStatus(result));
}

#ifdef MS_ENABLE_PLAY_FROM_NON_TS

/**
 * @brief Recieves the params, and starts the buffering accordingly
 * (i.e. with or without video and audio actions).
 *
 * @param[in] p_item
 * @param[in] p_params
 * @param[in] result
 * @return none
 *
 * TBD: can we unify all similar functions ?
 */
void MS_FUSION::HandlePrepareBufferStreamWithItemParams_UserContent(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferStreamWithItemParams_UserContent");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));


    XDEBUG_TRACE1_7("result=%d, got params: %s, %s, %s, video_added=%s, audio_added=%s, subs_added=%s",
		    result,
		    XBOOL_TO_STRING(p_params->params_bit_mask &
				    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED),
		    XBOOL_TO_STRING(p_params->params_bit_mask &
				    (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED),
		    XBOOL_TO_STRING(p_params->uc_params.uc_params_bitmask &
				    (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED),
		    XBOOL_TO_STRING(p_params->is_video_added),
		    XBOOL_TO_STRING(p_params->is_audio_added),
		    XBOOL_TO_STRING(p_params->uc_params.is_subs_added));

    /* start buffering -  relevant actions: */
    action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
    action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING;

    action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO;
	action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO;
        action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES;



    p_item->DoActionList(
		      &action_list,
		      NULL,
		      ConnectionPreparedBufferStream);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionFreedUserContentOpenContext(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_CONTENT_FILE,
	Convert2MSMDevicemanStatus(result));
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_FUSION::HandlePreparePlayUserContent(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
/*!<
  \Description: Handle MS_FUSION::Prepare in the case of playing from USER_CONTENT.
  \Parameters:
  \- p_item : Pointer to the item that should prepare the activity
  \- activity : The current stage of the 'Prepare' sequence that must be
  performed at this time.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePreparePlayUserContent");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM_ACTION_LIST action_list;

    action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
    switch (activity)
    {

	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT |
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS;
	    p_item->DoActionList(
			      &action_list,
			      NULL,
			      ConnectionPreparedUserContentContextOpen);

	    break;

	case MSM_MC_ACT_BUFFER_STREAM:
	    p_item->GetParams(HandlePrepareBufferStreamWithItemParams_UserContent);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in USER_CONTENT");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}

MS_STATUS MS_FUSION::HandleFreePlayUserContent(
    ITEM                   *p_item,
    MSM_DEVICEMAN_Activity  activity)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreePlayUserContent");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM_ACTION_LIST action_list;
    action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;

    switch (activity)
    {

	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT |
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS;

	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedUserContentOpenContext);

	    break;

	case MSM_MC_ACT_BUFFER_STREAM:

	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO |
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO |
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES |
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING;

	    p_item->UndoActionList(
				&action_list,
				ConnectionFreedBufferStream);

	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in USER_CONTENT");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}


/**
 * TBD: consider unifying all ConnectionPrepared functions.
 */
void MS_FUSION::ConnectionPreparedUserContentContextOpen(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConnectionPreparedUserContentContextOpen");

    MS_USER_CONTENT_COMPONENTS *p_components;
    ITEM_VARIABLE    	  item_var;

    if(result == MS_STATUS_OK)
    {
	/* retrieve the components object from the item. */
	p_item->GetVariable(
	    E_ITEM_VAR_TYPE_NON_TS_COMPONENTS,
	    &item_var);

	p_components = item_var.u.uc_components.p_uc_components;

	XDEBUG_TRACE1_0("going to generate and send MSCI MSO");
	CreateAndSendMSCIObject(p_item,
				p_components,
				NULL,
				p_out_params->uc_params.stream_tm_capabilites,
				true);
    }
    else
    {
	CreateAndSendMSSIObject(p_item, SYSTEM_EXCEPTION_TYPE_FAILED_TO_READ_FROM_FILE);
    }

    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_CONTENT_FILE,
	Convert2MSMDevicemanStatus(result));
}

void MS_FUSION::UserContentHandleRunWithSetPosition(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UserContentHandleRunWithSetPosition");

    ITEM_PARAMS 	params;
    ITEM_ACTION_LIST 	action_list;

    if (PlayIsStoppedAndPositionSaved == XTRUE)
    {
	XDEBUG_TRACE1_0("setting position before run");

	memset(&params, 0, sizeof(params));
	params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	params.pos.from_where = MS_REF_POINT_START;
	params.pos.type = MS_POSITION_TYPE_BY_TIME;
	XI64Set(&params.pos.time_pos, &CurrentDisplayPosition64);

	/* do the set position action */
	action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
	action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_POSITION;
	p_item->DoActionList(&action_list, &params, UserContentPositionSetBeforeRunningConnection);
    }
    else /* otherwise, no PMT change, just do regular run */
    {
	XDEBUG_TRACE1_0("no need for setting position before run");
	p_item->GetParams(HandleRunWithItemParams_UserContent);
    }

    return;
}

void MS_FUSION::UserContentPositionSetBeforeRunningConnection(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UserContentPositionSetBeforeRunningConnection");

    /* validate position set - can be by time or by packet */
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);

    /* already set the position, remove the position flags */
    ClearPositionFlags();

    if (result == MS_STATUS_OK)
    {
        p_item->GetParams(HandleRunWithItemParams_UserContent);
    }
    else
    {
	/* otherwise, report the error */
	SendActivityResponseNfy(
	    (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(result));
    }

    return;
}

void MS_FUSION::UserContentGetPositionBeforeStopCallback(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UserContentGetPositionBeforeStopCallback");
    ITEM_ACTION_LIST action_list;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    /* Save current position and continue to stop the item */
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    PlayIsStoppedAndPositionSaved = XTRUE;
    CurrentDisplayPosition64 = p_out_params->pos.time_pos;

    action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;

    action_list.actions_bit_map =
	(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY;

    if (XBOOLIFY(p_out_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_out_params->is_video_added)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO;
    }

    if (XBOOLIFY(p_out_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_out_params->is_audio_added)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO;
    }

    if (XBOOLIFY(p_out_params->uc_params.uc_params_bitmask &
                 (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED) &&
	p_out_params->uc_params.is_subs_added)
    {
        action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_SUBTITLES;
    }
    if(action_list.actions_bit_map == 0 )
    {
	XDEBUG_WARN1_0("No audio,video or subtitles in stream ??? ");
    }


    p_item->UndoActionList(&action_list, ConnectionStopped);

}

void MS_FUSION::HandleRunWithItemParams_UserContent(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithItemParams_UserContent");

    ITEM_ACTION_LIST  action_list;

    memset(&action_list, 0, sizeof(action_list));

    action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
    action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY;

    /* run -  relevant actions: */
    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO;
    }
    if (XBOOLIFY(p_params->uc_params.uc_params_bitmask &
                 (uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED) &&
        p_params->uc_params.is_subs_added)
    {
        action_list.actions_bit_map |= (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_SUBTITLES;
    }
    if(action_list.actions_bit_map == 0 )
    {
	XDEBUG_WARN1_0("No audio,video or subtitles in stream ??? ");
    }

    p_item->DoActionList(&action_list, NULL, ConnectionRunning);
}

#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

/**
 * @brief
 * @pre
 *
 * @param ms_enc_type
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
int MS_FUSION::MsEncodingToStreamType(MS_COMPONENT_ENCODING_TYPE  ms_enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsEncodingToStreamType");

    switch(ms_enc_type)
    {
	case MS_COMPONENT_ENC_VIDEO_MPEG1:
	    return SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG1;

	case MS_COMPONENT_ENC_VIDEO_MPEG2:
	    return SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG2;

	case MS_COMPONENT_ENC_VIDEO_MPEG4:
	    return SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC;

	case MS_COMPONENT_ENC_VIDEO_VC1:
	    return SYSTEM_STREAM_TYPE_VIDEO_ENC_VC1;

	case MS_COMPONENT_ENC_VIDEO_MPEG4_P2:
	    return SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_P2;

	case MS_COMPONENT_ENC_AUDIO_MPEG_ISO:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_MPEG_ISO;

	case MS_COMPONENT_ENC_AUDIO_AAC_ADTS:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS;

    	case MS_COMPONENT_ENC_AUDIO_AAC_LOAS:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_LOAS;

	case MS_COMPONENT_ENC_AUDIO_AC3:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3;

	case MS_COMPONENT_ENC_AUDIO_DTS:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_DTS;

	case MS_COMPONENT_ENC_AUDIO_AC3_PLUS:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3_PLUS;

	case MS_COMPONENT_ENC_AUDIO_DOLBY_TRUE_HD:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_DOLBY_TRUE_HD;

	case MS_COMPONENT_ENC_AUDIO_WMA9:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA9;

	case MS_COMPONENT_ENC_AUDIO_WMA_PRO:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA_PRO;

	case MS_COMPONENT_ENC_AUDIO_PCM:
	    return SYSTEM_STREAM_TYPE_AUDIO_ENC_PCM;

	case MS_COMPONENT_ENC_SUBS_SRT:
	    return SYSTEM_STREAM_TYPE_SUBTITLE_ENC_SRT;

    case MS_COMPONENT_ENC_SUBS_TTML:
        return SYSTEM_STREAM_TYPE_SUBTITLE_ENC_TTML;

	default:
	    XDEBUG_ERR1_1("Received component encoding type %d", ms_enc_type);
	    MS_ASSERT_ZERO("unknown MS COMPONENT Encoding");
	    break;
    }
    return -1;

}


ITEM_VIDEO_ENCODING_TYPE MS_FUSION::MsEncodingTypeToItemEncodingType(MS_COMPONENT_ENCODING_TYPE ms_comp_enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsEncodingTypeToItemEncodingType");

    ITEM_VIDEO_ENCODING_TYPE item_enc_rype = E_ITEM_VIDEO_ENCODING_TYPE_INVALID;
    switch (ms_comp_enc_type)
    {
	case MS_COMPONENT_ENC_VIDEO_MPEG1:
		item_enc_rype = E_ITEM_VIDEO_ENCODING_TYPE_MPEG1;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG2:
	    item_enc_rype = E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG4:
	    item_enc_rype = E_ITEM_VIDEO_ENCODING_TYPE_MPEG4;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG4_P2:
	    item_enc_rype = E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2;
	    break;

	case MS_COMPONENT_ENC_VIDEO_VC1:
	    item_enc_rype = E_ITEM_VIDEO_ENCODING_TYPE_VC1;
	    break;

	default:
	    if(ms_comp_enc_type > MS_COMPONENT_ENC_VIDEO_LAST && ms_comp_enc_type < MS_COMPONENT_ENC_TYPE_LAST)
	    {
		MS_ASSERT_ZERO("Expected video encoding and recieved audio encoding");
	    }
	    else
	    {
		XDEBUG_WARN1_1("Received illegal encoding value %d", ms_comp_enc_type);
		MS_ASSERT_ZERO("VALUE NOT HANDLED");
	    }
	    break;
    }

    return item_enc_rype;
}

/**
 * @brief
 * @pre
 *
 * @param sample_rate
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
int MS_FUSION::SampleRateToSystemObjectDefine(uint32_t sample_rate)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SampleRateToSystemObjectDefine");

    switch (sample_rate)
    {
	case 8000:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_8;
	case 11025:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_11_025;
	case 12000:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_12;
	case 16000:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_16;
	case 22050:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_22_05;
	case 24000:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_24;
	case 32000:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_32;
	case 44100:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_44_1;
	case 48000:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_48;
	case 64000:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_64;
	case 88200:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_88_2;
	case 96000:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_RATE_96;
	default:
	    MS_ASSERT_ZERO("no matching system object sample rate");
	    XDEBUG_ERR1_1("received sample rate %d", sample_rate);
	    return -1;
    }
    return -1;
}

/**
 * @brief
 * @pre
 *
 * @param sample_size
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
int MS_FUSION::SampleSizeToSystemObjectDefine(uint32_t sample_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SampleSizeToSystemObjectDefine");
    switch (sample_size)
    {
	case 16:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_SIZE_16_16;
	case 18:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_SIZE_18_24;
	case 20:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_SIZE_20_32;
	case 24:
	    return SYSTEM_STREAM_TYPE_PCM_SAMPLE_SIZE_24_32;
	default:
	    MS_ASSERT_ZERO("no matching system object sample size");
	    XDEBUG_ERR1_1("received sample size %d", sample_size);
	    return -1;
    }
    return -1;
}

MS_USER_CONTENT_COMPONENT_DESCRIPTION* MS_FUSION::GetMsNonTsComponentFromStreamId(ITEM *p_item,
									    int stream_id)
{

    MS_USER_CONTENT_COMPONENT_DESCRIPTION* p_component = NULL;
    ITEM_VARIABLE    	  item_var;
    int i;


    /* retrieve the components object from the item. */
    p_item->GetVariable(E_ITEM_VAR_TYPE_NON_TS_COMPONENTS,
			&item_var);

    for(i=0; i<item_var.u.uc_components.p_uc_components->num_components; i++)
    {
	if (item_var.u.uc_components.p_uc_components->components[i].m_stream_id == stream_id)
	{
	    p_component = &item_var.u.uc_components.p_uc_components->components[i];
	    break;
	}
    }

    return p_component;
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ConnectionRunning(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    ITEM_VARIABLE    item_var ;
    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);

    if (item_var.u.is_horizontal_client.value == true)
    {
#ifdef ENABLE_STREAM_TO_NETWORK
	HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_RUNNING);
#endif
    }

    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	MSM_MC_ACT_UNDEF,
	Convert2MSMDevicemanStatus(result));

    if (item_var.u.is_horizontal_client.value == true)
    {
#ifdef ENABLE_STREAM_TO_NETWORK
	HorizontalClientHandlePendingGetRequest(p_item);
#endif
    }
}




/**
 * @brief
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
void MS_FUSION::PositionSetBeforeRunningConnection(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PositionSetBeforeRunningConnection");

    /* validate position set - can be by time or by packet */
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);

    /* already set the position, remove the position flags */
    ClearPositionFlags();

    if (result == MS_STATUS_OK)
    {
        p_item->GetParams(HandleRunWithItemParams);
    }
    else
    {
	/* otherwise, report the error */
	SendActivityResponseNfy(
	    (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(result));
    }

    return;
}

void MS_FUSION::ClientImpPositionSetBeforeRunningConnection(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClientImpPositionSetBeforeRunningConnection");

    /* validate position set - can be by time or by packet */
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);

    /* already set the position, remove the position flags */
    ClearPositionFlags();

    if (result == MS_STATUS_OK)
    {
        p_item->GetParams(HandleRunWithItemParams_ClientImport);
    }
    else
    {
	/* otherwise, report the error */
	SendActivityResponseNfy(
	    (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(result));
    }

    return;
}

/**
 * @brief Clear global flags for set position
 * after SCI object changes.
 * @pre GetPositionDoneB4StoppingPlayback
 *
 *
 * @temporal synchronous, immediate
 * @sa HandleRunWithSetPosition, GetPositionDoneB4StoppingPlayback
 */
void MS_FUSION::ClearPositionFlags(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClearPositionFlags");

    XDEBUG_TRACE1_3("Clearing position flags: IsInAudioPIDChange=%s, IsInVideoPIDChange=%s, "
		    "PlayIsStoppedAndPositionSaved=%s.",
		    XBOOL_TO_STRING(IsInAudioPIDChange),
		    XBOOL_TO_STRING(IsInVideoPIDChange),
		    XBOOL_TO_STRING(PlayIsStoppedAndPositionSaved));

    IsInAudioPIDChange = XFALSE;
    IsInVideoPIDChange = XFALSE;

    PlayIsStoppedAndPositionSaved = XFALSE;
}

/**
 * @brief
 *
 * @param p_item
 */
void MS_FUSION::HandleRunWithSetPosition( MCM_MEDIACONN_HANDLE h_media_connection )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithSetPosition");

    ITEM_PARAMS 	params;
    ITEM_ACTION_LIST 	action_list;
#ifdef ENABLE_DYNAMIC
    SPLICER  *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);
    MS_ASSERT(p_splicer != NULL);
#else
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_ASSERT(p_item != NULL);
#endif

    if (PlayIsStoppedAndPositionSaved == XTRUE) /* Playback was stopped after being  */
    {

	XDEBUG_TRACE1_2("running after set position: is audio pid change = %s, is video pid change = %s",
			XBOOL_TO_STRING(IsInAudioPIDChange),
			XBOOL_TO_STRING(IsInVideoPIDChange));

	memset(&params, 0, sizeof(params));
	params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;

	/*
	   In case of video, we continue from the current injection.
	   This would cause us to skip some of the content, but is necessary in order to avoid
	   triggering the old PMT change again and again.

	   In case of audio or other cases (we can't definitely identify the reason for the SCI,
	   but a possible reason is subtitles change), we inject from the point previously retrieved
	   and stored during stop.
	   The reason for storing the value stored before stopping the connection is that setting
	   position relative to current position does not work well due to a driver issue
	   (clock sync return PTS 0 after stopping the decoders).

	*/

	if (IsInVideoPIDChange == XTRUE)
	{
	    params.pos.from_where = MS_REF_POINT_CURRENT_INJECTION;
	    params.pos.packet_pos = ms_zero64;
	    params.pos.type = MS_POSITION_TYPE_BY_PACKET;
	}
	else
	{
	    params.pos.from_where = MS_REF_POINT_START;
	    params.pos.type = MS_POSITION_TYPE_BY_TIME;

	    /* skip ahead in order to avoid playing content that was already played.
	       It is better user experience to lose some content than to redisplay same content.
	     */
	    XI64SetLong(&params.pos.time_pos, 0, AudioChangeReinjectionSkip);

	    XI64Add(&params.pos.time_pos, &params.pos.time_pos, &CurrentDisplayPosition64);

	}

	/* do the set position action */
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_POSITION;
#ifdef ENABLE_DYNAMIC
	p_splicer->ItemDoActionList(h_media_connection, &action_list, &params, SplicerPositionSetBeforeRunningConnection);
#else
	p_item->DoActionList(&action_list, &params, PositionSetBeforeRunningConnection);
#endif
    }
    else /* first run */
    {
#ifdef ENABLE_DYNAMIC
	p_splicer->ItemGetParams(h_media_connection,
				 SplicerHandleRunWithItemParams);
#else
p_item->GetParams(HandleRunWithItemParams);
#endif

    }

    return;
}


void MS_FUSION::ClientImportHandleRunWithSetPosition(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClientImportHandleRunWithSetPosition");

    ITEM_PARAMS 	params;
    ITEM_ACTION_LIST 	action_list;

    /*
       If pids has changed before run - Now we need to set the position to
       current frame as we are restarting the injection.

       This is required for PID change where MCM will stop the connection
       change pids and will then ask MSM to run again.
       In this case we will need to:
       a. Video PID change - start injection from the previous injection point
       (if we start from last displayed position, we may trigger the old PMT again!)
       b. Audio PID chaneg - re-inject the data for the new PID, start injection
       from last displayed point (audio pid change does not include PMT change,
       just a different language selection).
    */

    /* If both video and audio PID were changed in the PMT - set the position
       according to video position (injection point).
       KTAL: I wonder if we'll get both PID's changes in the same SCI object.. */
    if (IsInVideoPIDChange == XTRUE)
    {
	memset(&params, 0, sizeof(params));
	params.params_bit_mask =
	    (uint32_t)E_ITEM_PARAM_TYPE_POSITION;

	params.pos.from_where = MS_REF_POINT_CURRENT_INJECTION;
	params.pos.packet_pos = ms_zero64;
	params.pos.type = MS_POSITION_TYPE_BY_PACKET;

	XDEBUG_TRACE1_0("Video PID change: Connection will be restarted soon. About to set position for reinjection");

	/* do the set position action */
	action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
	action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_SET_POSITION;
	p_item->DoActionList(&action_list, &params, ClientImpPositionSetBeforeRunningConnection);
    }
    else if ((IsInAudioPIDChange == XTRUE) && (PlayIsStoppedAndPositionSaved == XTRUE))
    {
	memset(&params, 0, sizeof(params));
	params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	/* @hack - use the value stored before stopping the connection
	   since set position relative to current position does not
	   work well due to a driver issue (clock sync return PTS 0 after
	   stopping the decoders). */
	params.pos.from_where = MS_REF_POINT_START;
	params.pos.type = MS_POSITION_TYPE_BY_TIME;
	/* We are jumping forward 1 second since it is better, from
	   user expereince point of view, to skip forward rather than see an old
	   pictures again.

	   In the future when PlayFromPts is supported in CDI, we would be able
	   to make this transition frame accurate. */
	XI64SetLong(&params.pos.time_pos, 0, AudioChangeReinjectionSkip);
	XI64Add(&params.pos.time_pos,
		&params.pos.time_pos,
		&CurrentDisplayPosition64);

	XDEBUG_TRACE1_0("Audio PID change: Connection will be restarted soon. About to set position for reinjection");

	/* do the set position action */
	action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
	action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_SET_POSITION;
	p_item->DoActionList(&action_list, &params, ClientImpPositionSetBeforeRunningConnection);
    }
    else /* otherwise, no PMT change, just do regular run */
    {
	if (IsInAudioPIDChange == XTRUE)
	{
	    /* KTAL: do we want to continue to run at this case ?
	       It means that there was audio PID change, but we do not have the
	       last position before stop the playback.
	       If we continue to run, without setting the position to current,
	       we can put stress on the system and get into some kind of
	       infinite loop of PMT changes... */
	    XDEBUG_ERR1_2("Failed to set position before run, after audio change. "
			  "IsInAudioPidChange=%d, PlayIsStoppedAndPositionSaved=%d.",
			  IsInAudioPIDChange,
			  PlayIsStoppedAndPositionSaved);
	    MS_ASSERT_ZERO("Failed to set position after audio PIDs change");
	}

	p_item->GetParams(HandleRunWithItemParams_ClientImport);
    }

    return;
}


/**
 * @brief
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
void MS_FUSION::GetPositionDoneB4StoppingPlayback(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPositionDoneB4StoppingPlayback");

    ITEM_ACTION_LIST action_list;

    MS_ASSERT(result == MS_STATUS_OK);
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);

    XDEBUG_TRACE1_2("Displayed Position before stopping playback is [%ld,%lu]",
		    MSUTILS::XI64Hi(&p_out_params->pos.time_pos),
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));

    /* Save current position and continue to stop the item */
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    /* this global data will be used if audio PID changes before running
       the connection again */
    PlayIsStoppedAndPositionSaved = XTRUE;
    CurrentDisplayPosition64 = p_out_params->pos.time_pos;

	//megha: why the change of action list
    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    action_list.actions_bit_map = /*(uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
                                  (uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING |*/
                                  (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY;

    p_item->UndoActionList(&action_list, ConnectionStopped);
}

/**
 * @brief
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
void MS_FUSION::GetPositionDoneB4StoppingClientImport(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPositionDoneB4StoppingClientImport");

    ITEM_ACTION_LIST action_list;

    MS_ASSERT(result == MS_STATUS_OK);
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);

    XDEBUG_TRACE1_2("Displayed Position before stopping playback is [%ld,%lu]",
		    MSUTILS::XI64Hi(&p_out_params->pos.time_pos),
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));

    /* Save current position and continue to stop the item */
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    /* this global data will be used if audio PID changes before running
       the connection again */
    PlayIsStoppedAndPositionSaved = XTRUE;
    CurrentDisplayPosition64 = p_out_params->pos.time_pos;

    action_list.xcon_type = MS_XCON_TYPE_CLIENT_IMPORT;
    action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_PLAY |
	(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_VIDEO |
	(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_AUDIO ;

    p_item->UndoActionList(&action_list, ConnectionStopped);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionStopped(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    /* report the appropriate status */
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
	MSM_MC_ACT_UNDEF,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionStoppedInternally(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConnectionStoppedInternally");
/* this was an internal stop-activity which should not be reported */
    XDEBUG_TRACE1_1("Connection was internally stopped. result = %s", MS_COMMON::StatusToString(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionFreedBufferStream(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_BUFFER_STREAM,
	Convert2MSMDevicemanStatus(result));
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionFreedClosedChunkInput(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionFreedClosedTranscodeOutputBuffer(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
#ifdef MS_STREAM_EXPORT_FUSION
void MS_FUSION::ConnectionFreedExportToNetwork(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConnectionFreedExportToNetwork");
    MCM_MEDIACONN_HANDLE conn = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();

    if (MS_EXPORT_ReleaseEntryResources(conn) != MS_STATUS_OK)
    {
	XDEBUG_WARN1_1("Failed to close net_layer on mconn %d", conn);
    }

    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_BUFFER_STREAM,
	Convert2MSMDevicemanStatus(result));
}
#endif /*MS_STREAM_EXPORT_FUSION*/


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionFreedClosedDemuxOutput(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionFreedOpenMDI(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_INDEX_FILES,
	Convert2MSMDevicemanStatus(result));
}




/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionFreedClosedDRMDevices(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
	Convert2MSMDevicemanStatus(result));
}



/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::ConnectionFreedStoppedSIStreaming(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    /* TODO: Add support for result in undo operations */
    SendActivityResponseNfy(
	(MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_PLAY_STREAM,
	Convert2MSMDevicemanStatus(result));
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::SpeedSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SpeedSet");

    MS_MSG msg;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_SPEED;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_speed.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
    msg.u.nfy_speed.status = Convert2MSMSpStatus(result);
    msg.u.nfy_speed.speed = p_out_params->speed;
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::SpeedRetrieved(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SpeedRetrieved");

    MS_MSG msg;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_SPEED;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_speed.nfy_reason = MSM_SP_NFY_REASON_QUERY;
    msg.u.nfy_speed.status = Convert2MSMSpStatus(result);
    msg.u.nfy_speed.speed = p_out_params->speed;
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::PositionSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PositionSet");

    MS_MSG msg;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_POSITION;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_position.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
    msg.u.nfy_position.status = Convert2MSMSpStatus(result);
    XI64_to_xint64_t(&p_out_params->pos.time_pos, &msg.u.nfy_position.position_in_milli);
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::PositionRetrieved(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PositionRetrieved");

    MS_MSG msg;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_POSITION;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_position.nfy_reason = MSM_SP_NFY_REASON_QUERY;
    msg.u.nfy_position.status = Convert2MSMSpStatus(result);
    XI64_to_xint64_t(&p_out_params->pos.time_pos, &msg.u.nfy_position.position_in_milli);
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::DurationRetrieved(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DurationRetrieved");

    MS_MSG msg;

    MS_ASSERT(p_out_params->uc_params.uc_params_bitmask & (uint32_t)E_UC_PARAM_TYPE_DURATION);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_DURATION;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_duration.nfy_reason = MSM_SP_NFY_REASON_QUERY;
    msg.u.nfy_duration.status = Convert2MSMSpStatus(result);
    msg.u.nfy_duration.duration = p_out_params->uc_params.duration;
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}



/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::FramesAdvanced(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    MS_MSG msg;

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_POSITION;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_frames_advanced.status = Convert2MSMSpStatus(result);
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::UpdateSelectionDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateSelectionDone");
    XDEBUG_TRACE1_1("update selection done with status %d", result);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::ObjectHanldeDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    /* for now do nothing */
}

void MS_FUSION::PrepareTranscodingDrmInternallyDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    /* just print */
    XDEBUG_DEFINE_FUNC_INFO("PrepareTranscodingDrmInternallyDone");
    XDEBUG_TRACE1_2("Internal preparation of DRM was completed. continue handling DRM error. xcon_type = %d. result = %s",
                    p_item->GetXconType(), MS_COMMON::StatusToString(result));
}

void MS_FUSION::FreeTranscodingDrmInternallyDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    /* just print */
    XDEBUG_DEFINE_FUNC_INFO("FreeTranscodingDrmInternallyDone");
    XDEBUG_TRACE1_2("Internal freeing of DRM was completed (after complete handling DRM error). xcon_type = %d. result = %s",
                    p_item->GetXconType(), MS_COMMON::StatusToString(result));
}

/**
 * @brief create a new NSI (Network Status Info) object and send it.
 * @param p_item - the item on which the error occured
 * @param ms_status_error the MS error that occurred
 */
void MS_FUSION::CreateAndSendNSIObject(
    _in_ ITEM                      *p_item,
    _in_ const ITEM_EVENT_NET_SRC_EVENT  *p_net_src_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateAndSendNSIObject");

    SYSTEMOBJECT_HANDLE mso_handle; /* handle of the nsi object */
    uint32_t net_status; /* network running / timed out */
    SYSTEMSTRING_Handle string_handle;
	//megha: below added for debugging purpose since there was a compilation error on XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR)
	MS_STATUS ms_status = MS_STATUS_OK;

    /* creating a Network Status Information object */
    SYSTEM_STATUS sys_stat = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_NSI,
						 &mso_handle);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    /* set network status type */
    if (p_net_src_event->is_running)
    {
	net_status = SYSTEMOBJECT_NSI_STATUS_TYPE_RUNNING;
    }
    else
    {
	net_status = SYSTEMOBJECT_NSI_STATUS_TYPE_TIMED_OUT;
    }
    sys_stat = SYSTEMOBJECT_SetInteger(mso_handle,
				       SYSTEMOBJECT_NSI_PROPID_I_STATUS_TYPE,
				       net_status);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    /* set port number */
    sys_stat = SYSTEMOBJECT_SetInteger(
	mso_handle,
	SYSTEMOBJECT_NSI_PROPID_I_SOURCE_PORT,
	p_net_src_event->net_src.port_num);

    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    /* set ip address */
    /* TODO: Check that the language and ecoding are ok.
       The tests of systemobject used SYSTEMLANG_ISO639_ENGLISH and
       SYSTEMSTRING_ENCODING_ISO_8859_1,
    */
    if (!SYSTEM_STATUS_IS_OK(
	    SYSTEMSTRING_Create(
		(uint8_t *)p_net_src_event->net_src.ip_address,
		(uint8_t)strlen(p_net_src_event->net_src.ip_address),
		SYSTEMSTRING_ENCODING_UTF8,
		SYSTEMLANG_ANY,
		true,
		&string_handle)))
    {
	/* NOTE: SYSTEMSTRING requires a prior call to MEMMAN_API_MemoryInit */
	MS_ASSERT_ZERO("Failed to create system string for IP address");
//	XERR_RAISE(sys_stat, SYSTEMOBJECT_STATUS_NOT_OK);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);

    }
    sys_stat = SYSTEMOBJECT_SetString(mso_handle,
				      SYSTEMOBJECT_NSI_PROPID_S_SOURCE_IP_ADDRESS,
				      string_handle);

    if (sys_stat != SYSTEMOBJECT_STATUS_OK)
    {
	SYSTEMSTRING_Destroy(string_handle);
    }

    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    /* send the NSI Object */
    SendMSONfy((MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	       SYSTEMOBJECT_TYPE_NSI,
	       sys_stat, /* will always be ok */
	       mso_handle);

XDEBUG_EXIT_POINT:
    if (sys_stat != SYSTEMOBJECT_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to create/set nsi system object");
    }
    return;
}


void MS_FUSION::CreateAndSendMSSIObjectWithGivenParameters(XCONNECTION           xcon,
							   SYSTEM_EXCEPTION_Type exception_type,
							   uint32_t              streaming_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateAndSendMSSIObjectWithGivenParameters");

    SYSTEMOBJECT_HANDLE   mso_handle;

    SYSTEM_STATUS sys_stat = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSSI,
						 &mso_handle);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    /* Mark streaming status */
    sys_stat = SYSTEMOBJECT_SetInteger(mso_handle,
				       SYSTEMOBJECT_MSSI_PROPID_I_TYPE,
				       streaming_status);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    /* Mark exception */
    sys_stat = SYSTEMOBJECT_SetInteger(mso_handle,
				       SYSTEMOBJECT_MSSI_PROPID_I_REASON,
				       (int)exception_type);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    XDEBUG_ERR2_2("Raising Exception: exception_type=%s, streaming status=%d",
		  SystemExceptionToString(exception_type),
		  streaming_status);
    /* raise MSSI object as with exception details */
    SendMSONfy((MCM_MEDIACONN_HANDLE) xcon,
	       SYSTEMOBJECT_TYPE_MSSI,
	       sys_stat, /* will always be ok */
	       mso_handle);

XDEBUG_EXIT_POINT:
    if (sys_stat != SYSTEMOBJECT_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to create/set mssi system object");
    }
    return  ;

}


/**
 * @brief create a new MSSI (Media Streaming Status Info) object
 *        to raise as error and send it.
 * @param p_item - the item on which the error occured
 * @param ms_status_error the MS error that occurred
 */
void MS_FUSION::CreateAndSendMSSIObject(
    _in_ ITEM                   *p_item,
    _in_ SYSTEM_EXCEPTION_Type  exception_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateAndSendMSSIObject");
    ITEM_VARIABLE    item_var ;
     /* handle of the mssi object */
    SYSTEMOBJECT_HANDLE mso_handle;

    /* can be streaming freeze or stopped */
    uint32_t streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED;

    SYSTEM_STATUS sys_stat = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSSI,
						 &mso_handle);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_UDP_CLIENT: /*for errors in SI mcon as define in WP 1800.1 */
	    streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED;
	    break;
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_FREEZED;
	    if (SYSTEM_EXCEPTION_TYPE_MISSING_AUDIO_PID==exception_type)
	    {
		streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED; /*WP1795 requirement*/
	    }
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_FREEZED;
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT, &item_var);
	    if (item_var.u.is_horizontal_client.value == true) /* DLNA client */
            {
#ifdef ENABLE_STREAM_TO_NETWORK
		streaming_status = HorizontalClientHandleCreateMSSI(p_item, exception_type);
#endif
	    }
	    else /* vertical client */
	    {
		streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_FREEZED;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_STREAM_TO_NETWORK
	    streaming_status = HorizontalClientHandleCreateMSSI(p_item, exception_type);
#endif
	    break;
	case MS_XCON_TYPE_LIVE_TO_NET:
	    MS_ASSERT_ZERO("We should not get to live to net case, as this should be done in its module");
		break;
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	    MS_ASSERT_ZERO("Exception for fusion for this xcon_type"
			   " is not supported yet");
	    XMSMERR_RAISE(sys_stat , SYSTEMOBJECT_STATUS_OK);
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    MS_ASSERT_ZERO("xcon_type is invalid or not supported");
	    XMSMERR_RAISE(sys_stat , SYSTEMOBJECT_STATUS_OK);
	    break;
    }

    /* Mark streaming status */
    sys_stat = SYSTEMOBJECT_SetInteger(mso_handle,
				       SYSTEMOBJECT_MSSI_PROPID_I_TYPE,
				       streaming_status);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    /* Mark exception */
    sys_stat = SYSTEMOBJECT_SetInteger(mso_handle,
				       SYSTEMOBJECT_MSSI_PROPID_I_REASON,
				       (int)exception_type);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    XDEBUG_ERR2_2("Raising Exception: exception_type=%s, streaming status=%d",
		  SystemExceptionToString(exception_type),
		  streaming_status);
    /* raise MSSI object as with exception details */
    SendMSONfy((MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	       SYSTEMOBJECT_TYPE_MSSI,
	       sys_stat, /* will always be ok */
	       mso_handle);

XDEBUG_EXIT_POINT:
    if (sys_stat != SYSTEMOBJECT_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to create/set mssi system object");
    }
    return;
}

/**
 * @brief create a new EOCI (Edge Of Content Info) object send it.
 * @param p_item - the item on which the edge of content occured
 * @param is_end_of_file whether bof/eof
 */
void MS_FUSION::CreateAndSendEOCIObject(_in_ ITEM    *p_item,
				     _in_ XBOOL   is_end_of_file)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateAndSendEOCIObject");

    SYSTEMOBJECT_HANDLE mso_handle; /* handle of the eoci object */
    uint32_t is_end_of_content = SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT ;     /* bof or eof */

    /* create a system object to raise */
    SYSTEM_STATUS sys_stat = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_EOCI,
						 &mso_handle);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    switch (is_end_of_file)
    {
	case XTRUE:
	    MS_PMON_PLAY_EOF(p_item->GetXconnection()) ;
	    is_end_of_content = SYSTEMOBJECT_EOCI_END_OF_CONTENT;
	    break;
	case XFALSE:
	    MS_PMON_PLAY_BOF(p_item->GetXconnection()) ;
	    is_end_of_content = SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT;
	    break;
	default:
	    /* TODO: expand api to notify when we leave EOF*/
	    MS_ASSERT_ZERO("Unknow value for isEOF");
	    XMSMERR_RAISE(sys_stat , SYSTEMOBJECT_STATUS_OK);
	    break;
    }

    /* Mark edge of file */
    sys_stat = SYSTEMOBJECT_SetInteger(mso_handle,
				       SYSTEMOBJECT_EOCI_PROPID_I_TYPE,
				       is_end_of_content);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    SendMSONfy((MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	       SYSTEMOBJECT_TYPE_EOCI,
	       sys_stat, /* will always be ok */
	       mso_handle);

XDEBUG_EXIT_POINT:
    if (sys_stat != SYSTEMOBJECT_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to create/set eoci system object");
    }
    return;
}


#if (defined(ENABLE_ABR) || defined(ENABLE_IPTV_LIVE))

void MS_FUSION::CreateAndSendPSIObject(
    _in_ ITEM    *p_item,
    _in_ ITEM_EVENT_PMT   pmt_event)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateAndSendPSIObject");

    SYSTEMOBJECT_HANDLE mso_handle; /* handle of the eoci object */
    SYSTEM_STATUS sys_stat;

    XDEBUG_TRACE1_0("in");

    MS_ASSERT((pmt_event.pat.size <= SYSTEMOBJECT_PSI_BA_MAX_BYTES) &&
	      (pmt_event.size <= SYSTEMOBJECT_PSI_BA_MAX_BYTES));

    /* create a system object to raise */
    sys_stat =  SYSTEMOBJECT_Create (SYSTEMOBJECT_TYPE_PSI, &mso_handle);
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    if (pmt_event.pat.p_data != NULL)
    {
	sys_stat = SYSTEMOBJECT_SetByteArray (mso_handle,
					      SYSTEMOBJECT_PSI_PROPID_BA_PAT,
					      (const uint8_t*)pmt_event.pat.p_data,
					      pmt_event.pat.size);
	MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);
    }

    if (pmt_event.pat.p_data != NULL)
    {
	sys_stat = SYSTEMOBJECT_SetByteArray (mso_handle,
					      SYSTEMOBJECT_PSI_PROPID_BA_PMT,
					      (const uint8_t*)pmt_event.data,
					      pmt_event.size);
	MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);
    }

    SendMSONfy((MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
	       SYSTEMOBJECT_TYPE_PSI,
	       sys_stat, /* will always be ok */
	       mso_handle);

XDEBUG_EXIT_POINT:
    if (sys_stat != SYSTEMOBJECT_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to create/set psi system object");
    }

    return;
}
#endif /* #if (defined(ENABLE_ABR) || defined(ENABLE_IPTV_LIVE)) */


#ifdef ENABLE_VGC
/**
 * @brief hanldler for rasing ECM up to verifier (being used in mcons of Live liek ABR_LIVE)
 * @param p_item item on which the ecm was raised from
 * @param ecm_event including the ecm dfata to be raised
 */
void MS_FUSION::RaiseEcmBlob(
    _in_ ITEM    	*p_item,
    _in_ ITEM_EVENT_ECM  *p_ecm_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RaiseEcmBlob");

    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("in");

    ms_status = MS_VGC::SetDataBlob(p_item,
				   p_ecm_event);

    MS_ASSERT(ms_status == MS_STATUS_OK);
    return;
}
#endif


void MS_FUSION::CreateAndSendMSCIObject(_in_ ITEM    			  *p_item,
					_in_ MS_USER_CONTENT_COMPONENTS   *p_components,
					_in_ const MS_NON_TS_RESOLUTION_BITRATE *p_bit_res,
					_in_ uint32_t                     stream_tm_caps,
					_in_ bool should_raise_stream_tm_caps)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateAndSendMSCIObject");

    SYSTEM_STATUS status;
    SYSTEMOBJECT_HANDLE msci_handle;
    SYSTEMOBJECT_HANDLE bri_handle;
    SYSTEMOBJECT_HANDLE mesi_handle;
    SYSTEMOBJECT_HANDLE msti_handle;
    SYSTEMOBJECT_HANDLE pcmi_handle;
    SYSTEMLANG_ISO639   lang;
    int                 pcm_flags;
    XULONG              msci_tm_flags = 0x0;

    MS_USER_CONTENT_COMPONENT_DESCRIPTION *p_component;
    int i;
    uint32_t j;

    MS_MIL_DBG_1("xcon=0x%x Constructing MSCI:", (MCM_MEDIACONN_HANDLE) p_item->GetXconnection());

    /* create the MSCI (Media Stream Components) */
    status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSCI, &msci_handle);
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMOBJECT_SetInteger(msci_handle,
				     SYSTEMOBJECT_MSCI_PROPID_I_VERSION,
				     1 /* User Content has fixed version -
					  streams update not possible */);

    if (should_raise_stream_tm_caps)
    {
	/* Add the stream's TM capabilities (WP2611) */
	for (j=1; (j!=0); j<<=1)
	{
	    switch(stream_tm_caps & j)
	    {
		case MS_STREAM_TM_CAPS_TM_PAUSE:
		    msci_tm_flags |= SYSTEMOBJECT_MSCI_TM_FLAGS_PAUSE;
		    break;
		case MS_STREAM_TM_CAPS_TM_FORWARD_SLOW:
		    msci_tm_flags |= SYSTEMOBJECT_MSCI_TM_FLAGS_FORWARD_SLOW;
		    break;
		case MS_STREAM_TM_CAPS_TM_FORWARD_FAST_2X:
		    msci_tm_flags |= SYSTEMOBJECT_MSCI_TM_FLAGS_FORWARD_FAST_2X;
		    break;
		case MS_STREAM_TM_CAPS_TM_FORWARD_FAST_UNLIMITED:
		    msci_tm_flags |= SYSTEMOBJECT_MSCI_TM_FLAGS_FORWARD_FAST_UNLIMITED;
		    break;
		case MS_STREAM_TM_CAPS_TM_REWIND_FAST_UNLIMITED:
		    msci_tm_flags |= SYSTEMOBJECT_MSCI_TM_FLAGS_REWIND_FAST_UNLIMITED;
		    break;
		case MS_STREAM_TM_CAPS_CONTAINER_NONE:
		case MS_STREAM_TM_CAPS_CONTAINER_SEEK:
		case MS_STREAM_TM_CAPS_HTTP_RANGE:
		case MS_STREAM_TM_CAPS_HTTP_TIME_RANGE:
		case MS_STREAM_TM_CAPS_HTTP_STALL:
		case MS_STREAM_TM_CAPS_TM_FORWARD_FAST_2X_SMOOTH:
		    XDEBUG_TRACE1_1("This capablity is not supported by SYSTEMOBJECT, cap = %d", j);
		    break;
		default:
		    MS_ASSERT_ZERO("Unknown stream TM capabilty");
		    break;
	    }
	}


	status = SYSTEMOBJECT_SetInteger(msci_handle,
					 SYSTEMOBJECT_MSCI_PROPID_I_TRICK_MODE_FLAGS,
					 msci_tm_flags);
	MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
    }

    /* Create the BRI child object */
    if (p_bit_res != NULL)
    {
	XDEBUG_WARN1_0("creating the BRIs");

	for (i=0; i < p_bit_res->num_components; i++)
	{
	    status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_BRI, &bri_handle);
	    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

	    status = SYSTEMOBJECT_SetInteger(bri_handle,
					     SYSTEMOBJECT_BRI_PROPID_I_BITRATE,
					     p_bit_res->bitrate_resolution[i].bitrate);
	    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
	    XDEBUG_WARN1_1("creating the BRIs bitrate = %d",p_bit_res->bitrate_resolution[i].bitrate );


	    status = SYSTEMOBJECT_SetInteger(bri_handle,
					     SYSTEMOBJECT_BRI_PROPID_I_RESOLUTION,
					     p_bit_res->bitrate_resolution[i].resolution);
	    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
	    XDEBUG_WARN1_1("creating the BRIs resolution = %d",p_bit_res->bitrate_resolution[i].resolution );

	    status = SYSTEMOBJECT_AddChild(msci_handle, bri_handle);
	    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}
    }

	for(i=0; i<p_components->num_components; i++)
	{

	    p_component = &(p_components->components[i]);

	    if (MsEncodingToStreamType(p_component->m_encoding) == -1)
	    {
		XDEBUG_ERR1_0("Unknown encoding type. Skipping child stream");
		continue;
	    }

	    /* Create the appropriate Media Elementary Stream Info object for this stream. */
	    status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MESI, &mesi_handle);
	    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

	    status = SYSTEMOBJECT_SetInteger(mesi_handle,
					     SYSTEMOBJECT_MESI_PROPID_I_COMPONENT_ID,
					     p_component->m_stream_id);
	    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

	    status = SYSTEMOBJECT_SetInteger(mesi_handle,
					     SYSTEMOBJECT_MESI_PROPID_I_STREAM_TYPE,
					     MsEncodingToStreamType(p_component->m_encoding));
	    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

	    if (p_component->m_language[0] == 0)
	    {
		lang = SYSTEMLANG_NONE;
	    }
	    else
	    {
		status = SYSTEMLANG_MapIso639(p_component->m_language, &lang);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
	    }

	    if (p_component->m_type == MS_COMPONENT_SUBTITLES)
	    {

		status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSTI, &msti_handle);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

		status = SYSTEMOBJECT_SetInteger(msti_handle, SYSTEMOBJECT_MSTI_PROPID_I_HEARING_TYPE, SYSTEMOBJECT_MSTI_HEARING_TYPE_STANDARD);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));


		status = SYSTEMOBJECT_SetLanguage(msti_handle, SYSTEMOBJECT_MSTI_PROPID_LANG_ISO639, lang);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

		status = SYSTEMOBJECT_AddChild(mesi_handle, msti_handle);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

	    }
	    else
	    {

		status = SYSTEMOBJECT_SetLanguage(mesi_handle, SYSTEMOBJECT_MESI_PROPID_LANG_ISO639, lang);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
	    }

	    if (p_component->m_encoding == MS_COMPONENT_ENC_AUDIO_PCM)
	    {
		status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_PCMI, &pcmi_handle);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

		status = SYSTEMOBJECT_SetInteger(pcmi_handle,
						 SYSTEMOBJECT_PCMI_PROPID_I_SAMPLE_RATE,
						 SampleRateToSystemObjectDefine(p_component->m_sample_rate));
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

		status = SYSTEMOBJECT_SetInteger(pcmi_handle,
						 SYSTEMOBJECT_PCMI_PROPID_I_SAMPLE_SIZE,
						 SampleSizeToSystemObjectDefine(p_component->m_sample_size));
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

		/* There are some limitations on supported PCM attributes. Check that combinations are valid. */
		MS_ASSERT((p_component->m_pcm_flags & MS_PCM_FLAGS_NE) == 0);
		MS_ASSERT((p_component->m_pcm_flags & MS_PCM_FLAGS_BE) ^ (p_component->m_pcm_flags & MS_PCM_FLAGS_LE));

		MS_ASSERT((p_component->m_pcm_flags & MS_PCM_FLAGS_FLOAT) == 0);
		MS_ASSERT((p_component->m_pcm_flags & MS_PCM_FLAGS_SIGNED) ^ (p_component->m_pcm_flags & MS_PCM_FLAGS_UNSIGNED));

		MS_ASSERT((p_component->m_channels_num == 1) || (p_component->m_channels_num == 2));

		pcm_flags = 0;

		if (p_component->m_pcm_flags & MS_PCM_FLAGS_BE)
		{
		    pcm_flags |= SYSTEM_STREAM_TYPE_PCM_FORMAT_BE;
		}
		else
		{
		    pcm_flags |= SYSTEM_STREAM_TYPE_PCM_FORMAT_LE;
		}

		if (p_component->m_pcm_flags & MS_PCM_FLAGS_SIGNED)
		{
		    pcm_flags |= SYSTEM_STREAM_TYPE_PCM_FORMAT_SIGNED;
		}
		else
		{
		    pcm_flags |= SYSTEM_STREAM_TYPE_PCM_FORMAT_UNSIGNED;
		}

		if (p_component->m_channels_num == 1)
		{
		    pcm_flags |= SYSTEM_STREAM_TYPE_PCM_FORMAT_MONO;
		}
		else
		{
		    pcm_flags |= SYSTEM_STREAM_TYPE_PCM_FORMAT_STEREO;
		}

		status = SYSTEMOBJECT_SetInteger(pcmi_handle, SYSTEMOBJECT_PCMI_PROPID_I_FLAGS, pcm_flags);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

		status = SYSTEMOBJECT_AddChild(mesi_handle, pcmi_handle);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

	    }

	    MS_MIL_DBG_4("msci child: xcon=0x%x, id [%d], encoding [%s], lang (systemlang 639) [%d]",
			 (MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
			 p_component->m_stream_id,
			 SystemStreamTypeToString(MsEncodingToStreamType(p_component->m_encoding)),
			 lang);

	    status = SYSTEMOBJECT_AddChild(msci_handle, mesi_handle);
	    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

	}

	SendMSONfy((MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
		   SYSTEMOBJECT_TYPE_MSCI,
		   SYSTEMOBJECT_STATUS_OK,
		   msci_handle);
	return;
}

#ifdef ENABLE_ABR
/**
 * @brief helper function to populate an MSAD object with the properties given by ABR. The properties are
 *        added in the form of a JSON document.
 *
 *
 * @param p_event - all of the info needed about the event of type E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC
*/
SYSTEM_STATUS MS_FUSION::PopulateMSADObject(SYSTEMOBJECT_HANDLE msad_handle, ITEM_EVENT_ABR_DIAGNOSTIC *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PopulateMSADObject");

    SYSTEM_STATUS sys_stat = SYSTEMOBJECT_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_segment = NULL; /* full JSON segment */
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item json_item_array = NULL;
    SYSTEMSTRING_Handle json_segment_string_handle;
    SYSTEMUTIL_CTX_Context  ms_fusion_context;
    char* json_segment_string = NULL;
    char* l_eol = NULL;
    char* l_bol = NULL;
    uint32_t l_len;
    uint32_t i;
    uint32_t json_str_len;

    XDEBUG_TRACE1_0("in");

    MS_PORT_GetContext(&ms_fusion_context);

    if (NULL ==
            (json_segment = SYSTEMUTIL_JSON_Item_CreateObject(ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->buffer_level_in_bytes, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_BUFFER_LEVEL_BYTES,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->buffer_duration_in_milli, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            sys_stat = SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                                      MSAD_JSON_LABEL_I_BUFFER_DURATION,
                                                      json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->buffer_fullness_percentage, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_BUFFER_FULLNESS_PERCENTAGE,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->observed_bitrate, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_OBSERVED_BITRATE,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->downloaded_chunk_no, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_DOWNLOADED_CHUNK_NO,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->decoded_chunk_no, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_DECODER_CHUNK_NO,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->downloaded_chunk_size, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_DOWNLOADED_CHUNK_SIZE,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->decoded_chunk_size, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_DECODER_CHUNK_SIZE,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->downloaded_chunk_bitrate, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_DOWNLOADED_CHUNK_BITRATE,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->decoded_chunk_bitrate, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_DECODER_CHUNK_BITRATE,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->downloaded_chunk_observed_bitrate, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_DOWNLOADED_CHUNK_OBSERVED_BITRATE,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->decoder_chunk_observed_bitrate, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_DECODER_CHUNK_OBSERVED_BITRATE,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->initial_buffering_amounts_ms, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_INITIAL_BUFFERING_AMOUNT_MS,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (NULL ==
            (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->acquired_byte_count, ms_fusion_context)))
    {
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }

    else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                           MSAD_JSON_LABEL_I_ACQUIRED_BYTE_COUNT,
                                           json_item)))
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        sys_stat = SYSTEMUTIL_STATUS_FAILED;
        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
    }
    else
    {

        /* create as many subchannel JSON objects as ABR subchannels */
        for (i = 0; i < p_event->num_sub_channels; i++)
        {
            SYSTEMUTIL_JSON_Item subchannel_json_item;


            /* create JSON array and add it to the segment - first iteration only */
            if (NULL == json_item_array)
            {
                if (NULL ==
                        (json_item_array = SYSTEMUTIL_JSON_Item_CreateArray(ms_fusion_context)))
                {
                    sys_stat = SYSTEMUTIL_STATUS_FAILED;
                    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
                }
                else if (!SYSTEM_STATUS_IS_OK(
                        SYSTEMUTIL_JSON_Object_AddItem(json_segment,
                                                       MSAD_JSON_LABEL_OA_SUBCHANNELS,
                                                       json_item_array)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(json_item_array);
                    sys_stat = SYSTEMUTIL_STATUS_FAILED;
                    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
                }
                else
                {
                    /* For MISRA compliance */
                }
            }

            /* create the subchannel item */
            if (NULL ==
                (subchannel_json_item = SYSTEMUTIL_JSON_Item_CreateObject(ms_fusion_context)))
            {
                sys_stat = SYSTEMUTIL_STATUS_FAILED;
                MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
            }

            /* add subchannel bitrate */
            else if (NULL ==
                    (json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(p_event->p_sub_channel_list[i], ms_fusion_context)))
            {
                SYSTEMUTIL_JSON_Item_Delete(subchannel_json_item);
                sys_stat = SYSTEMUTIL_STATUS_FAILED;
                MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
            }
            else if (!SYSTEM_STATUS_IS_OK(
                        SYSTEMUTIL_JSON_Object_AddItem(subchannel_json_item,
                                                       MSAD_JSON_LABEL_I_SUBCHANNEL_MANIFEST_BITRATE,
                                                       json_item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(json_item);
                SYSTEMUTIL_JSON_Item_Delete(subchannel_json_item);
                sys_stat = SYSTEMUTIL_STATUS_FAILED;
                MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
            }
            else
            {
                /* For MISRA compliance */
            }

            /* add subchannel name (if available) */
            if (NULL != p_event->subchannel_names[i])
            {
                XDEBUG_TRACE1_2("Subchannel (%d) Name: %s", i, p_event->subchannel_names[i]);

                if (NULL ==
                    (json_item = SYSTEMUTIL_JSON_Item_CreateString(p_event->subchannel_names[i],
                                                                   ms_fusion_context)))

                {
                    SYSTEMUTIL_JSON_Item_Delete(subchannel_json_item);
                    sys_stat = SYSTEMUTIL_STATUS_FAILED;
                    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
                }
                else if (!SYSTEM_STATUS_IS_OK(
                            SYSTEMUTIL_JSON_Object_AddItem(subchannel_json_item,
                                                      MSAD_JSON_LABEL_S_SUBCHANNEL_MANIFEST_NAME,
                                                      json_item)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(json_item);
                    SYSTEMUTIL_JSON_Item_Delete(subchannel_json_item);
                    sys_stat = SYSTEMUTIL_STATUS_FAILED;
                    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
                }
                else
                {
                    /* For MISRA compliance */
                    XDEBUG_TRACE1_2("Subchannel (%d) Name added: %s", i, p_event->subchannel_names[i]);
                }
            }
            else
            {
                XDEBUG_ERR1_1("Suchannel Manifest Name string is NULL for bitrate %u !", p_event->p_sub_channel_list[i]);
            }

            /* add manifest URI (if this is the active subchannel) */
            if (p_event->p_sub_channel_list[i] == p_event->downloaded_chunk_bitrate)
            {
                ABR_FEEDBACK_URI *p_feedback_uri;
                const char* active_subchannel_uri = NULL;

                /* find the active manifest URI */
                p_feedback_uri = p_event->p_active_subchannels_uri_list;
                while (p_feedback_uri != NULL)
                {
                    /* currently we're only looking for TS manifest URL */
                    if (p_feedback_uri->streamID == 0)
                    {
                        XDEBUG_TRACE1_1("Active Subchannel URI = %s", (NULL == p_feedback_uri->uri)? "(null)":p_feedback_uri->uri);

                        active_subchannel_uri = p_feedback_uri->uri;
                        break;
                    }
                    p_feedback_uri = p_feedback_uri->nextUriSource;
                }


                /* set string value in JSON object */
                if (NULL != active_subchannel_uri)
                {
                    if (NULL ==
                           (json_item = SYSTEMUTIL_JSON_Item_CreateString(active_subchannel_uri,
                                                                  ms_fusion_context)))
                    {
                        SYSTEMUTIL_JSON_Item_Delete(subchannel_json_item);
                        sys_stat = SYSTEMUTIL_STATUS_FAILED;
                        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
                    }
                    else if (!SYSTEM_STATUS_IS_OK(
                                SYSTEMUTIL_JSON_Object_AddItem(subchannel_json_item,
                                                               MSAD_JSON_LABEL_S_SUBCHANNEL_MANIFEST_URI,
                                                               json_item)))
                    {
                        SYSTEMUTIL_JSON_Item_Delete(json_item);
                        SYSTEMUTIL_JSON_Item_Delete(subchannel_json_item);
                        sys_stat = SYSTEMUTIL_STATUS_FAILED;
                        MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
                    }
                    else
                    {
                        /* For MISRA compliance */
                        XDEBUG_TRACE1_1("Active Subchannel URI added = %s", active_subchannel_uri);
                    }
                }
            }


            /* add the subchannel JSON object to the array */
            if (!SYSTEM_STATUS_IS_OK(
                        SYSTEMUTIL_JSON_Array_AddItem(json_item_array,
                                                      subchannel_json_item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(subchannel_json_item);
                sys_stat = SYSTEMUTIL_STATUS_FAILED;
                MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
            }
            else
            {
                XDEBUG_TRACE1_1("Subchannel (%d) Item added to JSON object", i);
            }

        }


        /* retrieve the final JSON string */
        json_segment_string = SYSTEMUTIL_JSON_Print(json_segment, ms_fusion_context);

        if (NULL == json_segment_string)
        {
            sys_stat = SYSTEMUTIL_STATUS_FAILED;
            MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
        }
        else if (!SYSTEM_STATUS_IS_OK(
                    SYSTEMSTRING_CreateLong((uint8_t *)json_segment_string,
                                            (uint16_t)strlen(json_segment_string),
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            SYSTEMLANG_ANY,
                                            true,
                                            &json_segment_string_handle)))
        {
            sys_stat = SYSTEMSTRING_STATUS_FAILED;
            MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
        }
        /* set the JSON string as a property of the MSAD system object */
        else if (!SYSTEM_STATUS_IS_OK(
                    SYSTEMOBJECT_SetString(msad_handle,
                                          SYSTEMOBJECT_MSAD_PROPID_S_DIAGNOSTICS_JSON_FRAGMENT,
                                          json_segment_string_handle)))
        {
            SYSTEMSTRING_Destroy(json_segment_string_handle);
            sys_stat = SYSTEMOBJECT_STATUS_NOT_OK;
            MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);
        }
        else
        {
            /* just print out the JSON segment for debug */

            json_str_len = strlen (json_segment_string);
            XDEBUG_TRACE1_2("JSON segment - string_ptr %p, string_len %d", json_segment_string, json_str_len);

            /* print JSON string line by line - the string will be modified */
            l_bol = json_segment_string; /* bol - beginning of line */
            l_eol = json_segment_string; /* eol - end of line */
            l_len = strlen (json_segment_string) + 1;
            while (l_len--)
            {
                if ((*l_eol == '\n') || (*l_eol == '\0'))
                {
                    *l_eol = '\0';
                    XDEBUG_TRACE1_1("%s", l_bol);
                    l_bol = (l_len == 0)? NULL : &l_eol[1];
                }
                l_eol++;
            }
        }
    }


    XDEBUG_EXIT_POINT:

    /* free string */
    if (NULL != json_segment_string)
    {
        ms_fusion_context->freeFn(json_segment_string);
    }

    /* destroy the JSON item objects and sub-elements*/
    if (json_segment != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_segment);
    }

    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
        MS_ASSERT_ZERO("failed to populate msad system object");
    }

    XDEBUG_TRACE1_0("out");

    return sys_stat;
}

/**
 * @brief create a new MSRI (Media Streaming Report Info) object and send it.
 * @param p_item  - the item on which the edge of content occured
 * @param p_event - all of the info needed about the event of type E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC
*/
void MS_FUSION::CreateAndSendMSRIObject(ITEM *p_item, ITEM_EVENT_ABR_DIAGNOSTIC *p_event)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateAndSendMSRIObject");

    SYSTEMOBJECT_HANDLE msri_handle = SYSTEMOBJECT_HANDLE_INVALID;
    SYSTEMOBJECT_HANDLE msad_handle = SYSTEMOBJECT_HANDLE_INVALID;
    SYSTEM_STATUS sys_stat = SYSTEMOBJECT_STATUS_OK;

    XDEBUG_TRACE1_0("in");

    MS_XERR_AB(p_item != NULL);
    MS_XERR_AB(p_event != NULL);


    /* create a system object to raise */
    sys_stat =  SYSTEMOBJECT_Create (SYSTEMOBJECT_TYPE_MSRI, &msri_handle);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);

    /* set MSRI type to diagnostics */
    sys_stat = SYSTEMOBJECT_SetInteger (msri_handle,
                                        SYSTEMOBJECT_MSRI_PROPID_I_TYPE,
                                        SYSTEMOBJECT_MSRI_TYPE_DIAGNOSTICS);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);

    /* create an MSAD object */
    sys_stat = SYSTEMOBJECT_Create (SYSTEMOBJECT_TYPE_MSAD, &msad_handle);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);

    /* set MSAD as child of the MSRI object */
    sys_stat = SYSTEMOBJECT_AddChild (msri_handle, msad_handle);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);

    /* populate MSAD object properties */
    sys_stat = PopulateMSADObject(msad_handle, p_event);
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_stat)!=false);



    SendMSONfy((MCM_MEDIACONN_HANDLE) p_item->GetXconnection(),
               SYSTEMOBJECT_TYPE_MSRI,
               sys_stat, /* will always be ok */
               msri_handle);


    XDEBUG_EXIT_POINT:
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
        if (msad_handle != SYSTEMOBJECT_HANDLE_INVALID)
        {
            SYSTEMOBJECT_Delete(msad_handle);
        }
        if (msri_handle != SYSTEMOBJECT_HANDLE_INVALID)
        {
            SYSTEMOBJECT_Delete(msri_handle);
        }

        MS_ASSERT_ZERO("failed to create/set msri system object");
    }

    XDEBUG_TRACE1_0("out");
    return;
}
#endif

/**
 * @brief Handler for raising item errors, according to requirements
 * @param p_item item on which the error has occurred
 * @param ms_error_status the error which occurred
 */
void MS_FUSION::RaiseItemError(
    _in_ ITEM            *p_item,
    _in_ MS_STATUS        ms_error_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RaiseItemError");
    SYSTEM_EXCEPTION_Type exception_type;
/*     ITEM_ACTION_LIST action_list; */

    XDEBUG_WARN1_2("Error %s Occured in MS on xcon=%lu. Notify Client.",
		   MS_COMMON::StatusToString(ms_error_status),
		   p_item->GetXconnection());

    /* Convert from MS_STATUS to Fusion exception */
    exception_type = Convert2SystemException(ms_error_status);


	/* Send a system exception via MSSI object */
	CreateAndSendMSSIObject(p_item, exception_type);
}


/**
 * @brief Callback for handling Item events
 * @param p_item item on which the event has occurred
 * @param p_event the event which occurred
 */
void MS_FUSION::ItemEventCallback(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemEventCallback");

    ITEM_PARAMS     item_params;
#ifdef ENABLE_TRANSCODING
    MSM_TIMING_NOTIFY_FUNC l_TranscoderTimingListenerFunc;
#endif

    MS_ASSERT((p_event->type > E_ITEM_EVENT_TYPE_INVALID) &&
	      (p_event->type < E_ITEM_EVENT_TYPE_LAST));

    switch (p_event->type)
    {
	case E_ITEM_EVENT_TYPE_ERROR:
	    RaiseItemError(p_item, p_event->u.error.status);
	    break;

	case E_ITEM_EVENT_TYPE_EDGE_REACHED:
	    /* send an EOCI object to notify edge of content */
	    CreateAndSendEOCIObject(p_item,
				    p_event->u.edge_reached.is_end_of_file);
	    break;

	case E_ITEM_EVENT_TYPE_NET_SRC_EVENT:
	    /* send NSI object to notify network information */
	    CreateAndSendNSIObject(p_item, &p_event->u.net_src_event);
	    break;

	case E_ITEM_EVENT_TYPE_PTS_TO_NPT_EVENT:
	    XDEBUG_WARN2_0("PTS to NPT is not handled through media streamer "
			   "in fusion - ignoring");
	    break;
	case E_ITEM_EVENT_TYPE_PMT:
#if (defined(ENABLE_ABR) || defined(ENABLE_IPTV_LIVE))
	    /* send an PSI object to notify the PAT and PMT content */
	    CreateAndSendPSIObject(p_item,
				   p_event->u.pmt);
#endif
	    break;
	case E_ITEM_EVENT_TYPE_ECM:
#ifdef ENABLE_VGC
	    RaiseEcmBlob(p_item,
			 &p_event->u.ecms);
#endif
	    break;
	case E_ITEM_EVENT_TYPE_NON_TS_STREAM_COMPONENTS:
	    if ( (p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD) ||
		 (p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) ||
		 (p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
	    {
	    /* saving the pointer to the non TS component struct in Item params */
	    memset(&item_params, 0, sizeof(item_params));

	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;
	    item_params.uc_params.uc_params_bitmask |= E_UC_PARAM_TYPE_COMPONENTS;

		item_params.uc_params.p_user_content_components = p_event->u.non_ts_components.p_non_ts_components;
	    p_item->UpdateParams(&item_params);
		if (p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
		{
		    XDEBUG_TRACE1_0("MSCI is going to be sent in segmented download");

		    CreateAndSendMSCIObject(p_item,
					    p_event->u.non_ts_components.p_non_ts_components,
					    p_event->u.non_ts_components.p_bit_and_res_list,
					    0x0,
					    false);
		}
		else
		{
		    CreateAndSendMSCIObject(p_item,
					    p_event->u.non_ts_components.p_non_ts_components,
					    NULL,
					    0x0,
					    false);
		}
	    }
	    else
	    {
		XDEBUG_ASSERT_ZERO("E_ITEM_EVENT_TYPE_NON_TS_STREAM_COMPONENTS event is not allowed in this connection");
	    }
	    break;
	case E_ITEM_EVENT_TYPE_SIGNAL_LOCKED:
	    XDEBUG_TRACE1_0("Got ITEM EVENT SIGNAL_LOCKED");
	    break;
	case E_ITEM_EVENT_TYPE_SIGNAL_UNLOCKED:
	    XDEBUG_TRACE1_0("Got ITEM EVENT SIGNAL_UNLOCKED");
	    CreateAndSendMSSIObject(p_item, SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR);
	    break;
	case E_ITEM_EVENT_TYPE_ABR_SEGMENTED_DOWNLOAD_FAILURE:
	    XDEBUG_WARN1_0("got E_ITEM_EVENT_TYPE_ABR_SEGMENTED_DOWNLOAD_FAILURE");
	    CreateAndSendMSSIObject(p_item, SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR);
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_ACQUISITION_FAILURE:
	    XDEBUG_WARN1_0("ABR_POINTER_FILE_ACQUISITION_FAILURE NOT YET IMPLEMENTED");
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POSITION_EXPIRED:
	    XDEBUG_WARN1_0("ABR_POSITION_EXPIRED NOT YET IMPLEMENTED");
	    break;
	case E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC:
#ifdef ENABLE_ABR
	    XDEBUG_TRACE1_0("Got E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC");
	    CreateAndSendMSRIObject(p_item, &(p_event->u.abr_diagnostic));
#endif
	    break;
	case E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE:
#ifdef ENABLE_ABR
	    MS_VGC::AbrVodSetPlaySpeedPosition(p_item,
					      &p_event->u.abr_early_position_notice.position,
					      1, /*speed=1*/
					      0 /*play_direction = forward*/,
					      XFALSE /* callback not reqiuered */);
#endif
	    break;
	case E_ITEM_EVENT_TYPE_ABR_ABRI:
#ifdef ENABLE_ABR
   	    /* send an ABRI object to update the asset duration size */
	    CreateAndSendABRIObject(p_item,
				   &p_event->u.abr_abri);
#endif
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT:
	    XDEBUG_TRACE1_0("Got E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT");
	    CreateAndSendMSSIObject(p_item, SYSTEM_EXCEPTION_TYPE_FAILED_TO_READ_FROM_FILE);
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POINTER_DOWNLOAD_NO_CONNECTION:
	    XDEBUG_TRACE1_0("Got E_ITEM_EVENT_TYPE_ABR_POINTER_DOWNLOAD_NO_CONNECTION");
            CreateAndSendMSSIObject(p_item, SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR);
            break;
	case E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE:
	    XDEBUG_WARN1_0("IP_STREAMING_SERVICE_FAILURE NOT YET IMPLEMENTED");
	    break;
	case E_ITEM_EVENT_TYPE_POSITION_PROGRESSED:
	    XDEBUG_WARN1_0("PROGRESS NOTIFICATION ARE NOT YET IMPLEMENTED");
	    break;

	case E_ITEM_EVENT_TYPE_BYTES_PROGRESSED:
	    XDEBUG_WARN1_0("PROGRESS NOTIFICATION ARE NOT YET IMPLEMENTED");
	    break;
	case E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE:
	    XDEBUG_TRACE1_0("INITIAL BUFFERING COMPLETE Ignored in Fusion");
	    break;
	case E_ITEM_EVENT_TYPE_UNDERFLOW:
	    if(p_item->GetXconType() == MS_XCON_TYPE_PLAY_USER_CONTENT)
	    {
		CreateAndSendMSSIObject(p_item, SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR);
	    }
	    else
	    {
		CreateAndSendMSSIObject(p_item, SYSTEM_EXCEPTION_TYPE_ES_NOT_AVAILABLE);
	    }

	    break;
	case E_ITEM_EVENT_TYPE_RUN_TIMER_EXPIRED:
	    /* if the run action was already partially done - we should clean up internally.
	       Hence, calling undo of the run action */
#ifdef ENABLE_STREAM_TO_NETWORK
	    UndoStreamToNet(p_item);

	    XDEBUG_TRACE1_0("notifying the upper level run graph result");
	    SendActivityResponseNfy(
		(MCM_MEDIACONN_HANDLE)p_item->GetXconnection(),
		MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
		MSM_MC_ACT_UNDEF,
		Convert2MSMDevicemanStatus(p_event->u.error.status));
#endif
	    break;
	case E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED:
#ifdef ENABLE_TRANSCODING
		MS_ASSERT(MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET==p_item->GetXconType());
                FCP_GetTranscoderTimingListener( p_item->GetXconnection(), &l_TranscoderTimingListenerFunc);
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
        		/*todo move to separate routine*/
                        MS_MSG msg;

                        msg.type = E_MS_MSG_TYPE_NFY_TRANSCODED_TIMING;
                        msg.h_media_connection = p_item->GetXconnection();
                        msg.u.nfy_transcoded_timing.status = Convert2MSMDevicemanStatus(
                                p_event->u.encoded_RAI_PTS_pair.ms_status);
                        msg.u.nfy_transcoded_timing.callback = l_TranscoderTimingListenerFunc;
                        msg.u.nfy_transcoded_timing.rx_PTS = p_event->u.encoded_RAI_PTS_pair.rx_PTS;
                        msg.u.nfy_transcoded_timing.tx_PTS = p_event->u.encoded_RAI_PTS_pair.tx_PTS;
                        msg.u.nfy_transcoded_timing.tx_offset = p_event->u.encoded_RAI_PTS_pair.tx_offset;

                        FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
                }
                else
                {
                        XDEBUG_TRACE1_1("Media Connection %d has no listener registered for Transcoder Timing events", p_item->GetXconnection());
                }
		break;
#endif /*ENABLE_TRANSCODING*/
		break;
	case E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED:
	    XDEBUG_TRACE2_0("UNDEFLOW RECOVERED IS NOT YET IMPLEMENTED");
	    break;
        case E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY:
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD:
	case E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE:
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION:
	case E_ITEM_EVENT_TYPE_DECODER_STARVATION:
	case E_ITEM_EVENT_TYPE_TRANSITION_FINISHED:
        case E_ITEM_EVENT_TYPE_SET_EOF_STATUS:
	    MS_ASSERT_ZERO("this event should not be raised from item");
	    break;
	case E_ITEM_EVENT_TYPE_OUT_PTS_TIMEOUT:
	case E_ITEM_EVENT_TYPE_IN_PTS_TIMEOUT:
	case E_ITEM_EVENT_TYPE_PTS_SEEN:
	case E_ITEM_EVENT_TYPE_INJECTION_COMPLETED:
		MS_ASSERT_ZERO("This event should be handled in SPLICER");
		break;
	case E_ITEM_EVENT_TYPE_INVALID:
	case E_ITEM_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event type");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::SendActivityResponseNfy(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
    MSM_DEVICEMAN_Activity activity,
    MSM_DEVICEMAN_STATUS msm_devman_status)
/*!<
  \Description: Send an activity response notification to the client
  nfy thread.
  \Parameters:
  \- h_media_connection - Media Connection handle which has
  undergone a state transition
  \- state - The state that the Media Connection has transitioned
  to, or in the case of an error, was trying to transition to.
  \- msm_devman_status - State transition status, usually
  MSM_DEVICEMAN_STATUS_OK indicating that the state change was
  successful, otherwise an error.
  \*---------------------------------------------------------------------------*/
{
    MS_MSG msg;

    msg.type = E_MS_MSG_TYPE_NFY_ACTIVITY_RESPONSE;
    msg.h_media_connection = h_media_connection;
    msg.u.nfy_activity_response.activity_type = activity_type;
    msg.u.nfy_activity_response.activity = activity;
    msg.u.nfy_activity_response.msm_devman_status = msm_devman_status;

    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


/*---------------------------------------------------------------------------*/
void MS_FUSION::SendNfyConfigComponent(_in_ MCM_MEDIACONN_HANDLE h_media_connection,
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
    MS_MSG   msg;

    msg.type = E_MS_MSG_TYPE_NFY_CONFIG_COMPONENT;
    msg.h_media_connection = h_media_connection;
    msg.u.nfy_config_component.operation = operation;
    msg.u.nfy_config_component.component = component;
    msg.u.nfy_config_component.ms_status = status;

    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::SendNfyControlComponent(_in_ MCM_MEDIACONN_HANDLE h_media_connection,
                        _in_ XBOOL              is_enabled,
                        _in_ MS_COMPONENT_TYPE  component,
                        _in_ MS_STATUS          status)
/*!<
  \Description: Notifies MS client that config component was complete
  \Parameters:
  \- xcon : The xconnection that defines this item
  \- is_enabled : enable/disable the component
  \- component : the component specified in the async call
  \- result : The result of the asynchronous call
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyConfigComponent");
    MS_MSG   msg;

    msg.type = E_MS_MSG_TYPE_NFY_CONTROL_COMPONENT;
    msg.h_media_connection = h_media_connection;
    msg.u.nfy_control_component.is_enabled = is_enabled;
    msg.u.nfy_control_component.component = component;
    msg.u.nfy_control_component.ms_status = status;

    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::SendMSONfy(
    _in_ MCM_MEDIACONN_HANDLE h_media_connection,
    _in_ SYSTEMOBJECT_TYPE    mso_type,
    _in_ SYSTEM_STATUS        mso_status,
    _in_ SYSTEMOBJECT_HANDLE  mso_handle)
/*!<
  \Description: Send an MSO notification to the client nfy thread
  \Parameters:
  \- h_media_connection - Media Connection handle on which the
  activity has undergone a status change.
  \- mso_type - the type of media status object.
  \- mso_status - State transition status, usually
  MS_MEDIASTATUS_UPDATE_OK indicating that the status has
  changed, otherwise an error.
  \- mso_handle - the handle to the Media Status Object.
  \*---------------------------------------------------------------------------*/
{
    MS_MSG msg;

    msg.type = E_MS_MSG_TYPE_NFY_MSO;
    msg.h_media_connection = h_media_connection;
    msg.u.nfy_mso.mso_type = mso_type;
    msg.u.nfy_mso.mso_status = mso_status;
    msg.u.nfy_mso.mso_handle = mso_handle;

    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_FUSION::SendNewClientNfy(
    _in_ HTTPSERVER_API_Connection_t h_httpserver,
    _in_ void*                cookie,
    _in_ XBOOL                is_sideloading)
/*!<
  \Description: Send an NEW_CLIENT notification to the client nfy thread
  \Parameters:
  \- h_media_connection - Media Connection handle on which the
  activity has undergone a status change.
  \*---------------------------------------------------------------------------*/
{
    MS_MSG msg;

    msg.type = E_MS_MSG_TYPE_NFY_NEW_CLIENT;
    msg.h_media_connection = MCM_MEDIACONN_HANDLE_INVALID; /* not relevant in this kind of notification, because media-connection is not yet created */
    msg.u.nfy_new_client.httpserver_handle = h_httpserver;
    msg.u.nfy_new_client.cookie = cookie;
    msg.u.nfy_new_client.is_sideloading = is_sideloading;

    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


/*---------------------------------------------------------------------------*/
void MS_FUSION::FusionAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
/*!<
  \Description: This function runs on the frontend server callback, and passes MS
  requests up to the client.
  \Parameters:
  \- nfy_data  :  data specific for each request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FusionAPIFrontEndCallback");
    MS_MSG     		*p_req = NULL;
    uint32_t       	is_edge_of_content ;
    char eoci_reason [100] 	   = {'\0'};

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_FRONTEND_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(MS_MSG));

    p_req = (MS_MSG*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_req->type >= E_MS_MSG_TYPE_INVALID) &&
	      (p_req->type <= E_MS_MSG_TYPE_LAST));

    switch (p_req->type)
    {
	case E_MS_MSG_TYPE_NFY_ACTIVITY_RESPONSE:
	    /* print trace message */
	    MS_MIL_DBG_5(
		"-MS_API- hMC=0x%x Nfy activity response, "
		"activity_type=%s, activity=%s msm_devman_status=%d [%s]",
		p_req->h_media_connection,
		McmActivityTypeToString(p_req->u.nfy_activity_response.activity_type),
		MsmActivityToString(p_req->u.nfy_activity_response.activity),
		p_req->u.nfy_activity_response.msm_devman_status,
		SYSTEM_STATUS_IS_OK(p_req->u.nfy_activity_response.msm_devman_status) ? "OK" : "BAD"
		);
	    if (ActivityResponseListener)
	    {
		ActivityResponseListener(
		    p_req->h_media_connection,
		    p_req->u.nfy_activity_response.activity_type,
		    p_req->u.nfy_activity_response.activity,
		    p_req->u.nfy_activity_response.msm_devman_status);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				"state notification");
	    }
	    break;

    case E_MS_MSG_TYPE_NFY_CONFIG_COMPONENT:
        /* print trace message */
        MS_MIL_DBG_4("-MS_API- Config component notify: xcon = %d, operation=%d,"
            "component=%d ms_status=%s",
            p_req->h_media_connection,
            p_req->u.nfy_config_component.operation,
            p_req->u.nfy_config_component.component,
            MS_COMMON::StatusToString(p_req->u.nfy_config_component.ms_status));

            if (NfyConfigComponent)
            {
                NfyConfigComponent(p_req->h_media_connection,
                    p_req->u.nfy_config_component.operation,
                    p_req->u.nfy_config_component.component,
                    p_req->u.nfy_config_component.ms_status);
            }
            else
            {
                XDEBUG_TRACE1_0("-MS_API- client isn't registered for"
                        " config component notification");
            }
        break;

    case E_MS_MSG_TYPE_NFY_CONTROL_COMPONENT:
        /* print trace message */
        MS_MIL_DBG_4("-MS_API- Control component notify: xcon = %d, is_enabled=%d,"
            "component=%d ms_status=%s",
            p_req->h_media_connection,
            p_req->u.nfy_control_component.is_enabled,
            p_req->u.nfy_control_component.component,
            MS_COMMON::StatusToString(p_req->u.nfy_control_component.ms_status));

            if (NfyControlComponent)
            {
                NfyControlComponent(p_req->h_media_connection,
                    p_req->u.nfy_control_component.is_enabled,
                    p_req->u.nfy_control_component.component,
                    p_req->u.nfy_control_component.ms_status);
            }
            else
            {
                XDEBUG_TRACE1_0("-MS_API- client isn't registered for"
                        " control component notification");
            }
        break;

	case E_MS_MSG_TYPE_NFY_MSO:
	    /* print trace message */

	    if(p_req->u.nfy_mso.mso_type == SYSTEMOBJECT_TYPE_EOCI)
	    {

		SYSTEMOBJECT_GetInteger( p_req->u.nfy_mso.mso_handle,
					 SYSTEMOBJECT_EOCI_PROPID_I_TYPE,
					 &is_edge_of_content);
		if(is_edge_of_content == SYSTEMOBJECT_EOCI_END_OF_CONTENT)
		{
		    strcpy(eoci_reason , "END_OF_CONTENT");
		}
		else if (is_edge_of_content == SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT)
		{
		    strcpy(eoci_reason , "BEGINNING_OF_CONTENT");
		}
		else
		{
		    /* comment to suppress MISRA.IF.NO_ELSE; trace is out in release */
		    XDEBUG_TRACE1_0("Error parsing the EOCI object ");
		}
		MS_MIL_DBG_2("-MS_API- hMC=0x%x Edge of file for  [%s]",
				p_req->h_media_connection,
			     eoci_reason);
	    }
	    else if(p_req->u.nfy_mso.mso_type == SYSTEMOBJECT_TYPE_NSI)
	    {
		XDEBUG_TRACE1_3("-MS_API- hMC=0x%x SYSTEMOBJECT_TYPE_NSI ,"
				"mso_status=%d, mso_handle=%d",
				p_req->h_media_connection,
				p_req->u.nfy_mso.mso_status,
				p_req->u.nfy_mso.mso_handle);

	    }
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    else if(p_req->u.nfy_mso.mso_type == SYSTEMOBJECT_TYPE_MSCI)
	    {
		XDEBUG_TRACE1_3("-MS_API- SYSTEMOBJECT_TYPE_MSCI ,hMC=0x%x,  "
				"mso_status=%d, mso_handle=%d",
				p_req->h_media_connection,
				p_req->u.nfy_mso.mso_status,
				p_req->u.nfy_mso.mso_handle);
	    }
#endif
        else if (p_req->u.nfy_mso.mso_type == SYSTEMOBJECT_TYPE_MSSI)
        {
            MS_MIL_DBG_3("-MS_API- hMC=0x%x SYSTEMOBJECT_TYPE_MSSI ,  "
                        "mso_status=%d, mso_handle=%d",
                        p_req->h_media_connection,
                        p_req->u.nfy_mso.mso_status,
                        p_req->u.nfy_mso.mso_handle);
        }
#ifdef ENABLE_ABR
        else if (p_req->u.nfy_mso.mso_type == SYSTEMOBJECT_TYPE_MSRI)
        {

            MS_MIL_DBG_3("-MS_API- hMC=0x%x SYSTEMOBJECT_TYPE_MSRI ,"
                        "mso_status=%d, mso_handle=%d",
                        p_req->h_media_connection,
                        p_req->u.nfy_mso.mso_status,
                        p_req->u.nfy_mso.mso_handle);
        }
		else if (p_req->u.nfy_mso.mso_type == SYSTEMOBJECT_TYPE_ABRI)
        {

            MS_MIL_DBG_3("-MS_API- hMC=0x%x SYSTEMOBJECT_TYPE_ABRI ,"
                        "mso_status=%d, mso_handle=%d",
                        p_req->h_media_connection,
                        p_req->u.nfy_mso.mso_status,
                        p_req->u.nfy_mso.mso_handle);
        }
#endif
        else
        {
            /* comment to suppress MISRA.IF.NO_ELSE; trace is out in release */
            XDEBUG_TRACE1_0("-MS_API- failed parsing MSO type - it's not EOCI or NSI ");

        }

	    if (MsoListener)
	    {

	        MsoListener(p_req->h_media_connection,
	                    p_req->u.nfy_mso.mso_type,
	                    p_req->u.nfy_mso.mso_status,
	                    p_req->u.nfy_mso.mso_handle);
	    }
	    else
	    {
	        XDEBUG_TRACE1_0("-MS_API- client isn't registered for"
	                " MSO notification");
	    }
	    break;

	case E_MS_MSG_TYPE_NFY_SPEED:
	    XDEBUG_TRACE1_5(
		"%s hMC=0x%x Nfy Speed nfy_reason=%d, status=%d speed=%d",
		(p_req->u.nfy_speed.nfy_reason == MSM_SP_NFY_REASON_UPDATE )
		? "-MS_API-" : "-MS_GET_API-",
		p_req->h_media_connection,
		p_req->u.nfy_speed.nfy_reason,
		p_req->u.nfy_speed.status,
		p_req->u.nfy_speed.speed);

	    if (SpeedListener)
	    {
		SpeedListener(p_req->h_media_connection,
			      p_req->u.nfy_speed.nfy_reason,
			      p_req->u.nfy_speed.status,
			      p_req->u.nfy_speed.speed);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				"speed notification");
	    }
	    break;

	case E_MS_MSG_TYPE_NFY_POSITION:
	    XDEBUG_TRACE1_6(
		"%s hMC=0x%x Nfy position nfy_reason=%d status=%d pos_in_milli=(%d,%d)",
		(p_req->u.nfy_position.nfy_reason == MSM_SP_NFY_REASON_UPDATE )
		? "-MS_API-" : "-MS_GET_API-",
		p_req->h_media_connection,
		p_req->u.nfy_position.nfy_reason,
		p_req->u.nfy_position.status,
		xint64_t_high(&p_req->u.nfy_position.position_in_milli),
		xint64_t_low(&p_req->u.nfy_position.position_in_milli));

	    if (PositionListener)
	    {
		PositionListener(p_req->h_media_connection,
				 p_req->u.nfy_position.nfy_reason,
				 p_req->u.nfy_position.status,
				 p_req->u.nfy_position.position_in_milli);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				"position notification");
	    }
	    break;

	case E_MS_MSG_TYPE_NFY_DURATION:
	    XDEBUG_TRACE1_2("-MS_API- hMC = ox%x ,duration retrieved - %d",p_req->h_media_connection,p_req->u.nfy_duration.duration);
	    if (DurationListener)
	    {
		DurationListener(p_req->h_media_connection,
				 p_req->u.nfy_duration.nfy_reason,
				 p_req->u.nfy_duration.status,
				 p_req->u.nfy_duration.duration);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				"duration notification");
	    }
	    break;
	case E_MS_MSG_TYPE_NFY_FRAMES_ADVANCED:
	    XDEBUG_TRACE1_2("-MS_API- Frames Advanced Notify: "
			    "hMC=0x%x, status=%d",
			    p_req->h_media_connection,
			    p_req->u.nfy_frames_advanced.status);
	    if (FramesAdvancedListener)
	    {
		FramesAdvancedListener(
		    p_req->h_media_connection,
		    p_req->u.nfy_frames_advanced.status);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				"frames advanced notification");
	    }
	    break;
	case E_MS_MSG_TYPE_NFY_SPLICER_EVENT_NOTIFY:
#ifdef ENABLE_DYNAMIC
	    if ( SplicerEventsListener != NULL)
	    {
		MSM_SPLICER_EVENT_MESSAGE splice_event_message;
		SetMSMSpliceEventMessage(&splice_event_message, p_req->h_media_connection, &p_req->u.nfy_splicer_event);

		XDEBUG_TRACE1_4("-MS_API- -MS_SPLICE- Splice Event Notify: "
				"event_type=%s,"
				"main_asset_media_connection=%d,"
                                 "speed=%d,"
				"event_status=%u",
				SplicerEventTypeToString(splice_event_message.event_type),
				splice_event_message.main_asset_media_connection,
				splice_event_message.speed,
				splice_event_message.event_status);
		XDEBUG_TRACE1_6("-MS_API- -MS_SPLICE- Splice Event Notify: "
				"cur_displayed_playlist_entry_id=%u,"
				"cur_media_connection=%d,"
				"position_in_cur_entry=(%d,%d)",
				splice_event_message.cur_displayed_playlist_entry_id,
				splice_event_message.cur_media_connection,
				xint64_t_high(&splice_event_message.position_in_cur_entry),
				xint64_t_low(&splice_event_message.position_in_cur_entry),
				xint64_t_high(&splice_event_message.u.stop_displaying_asset_params.current_asset.abs_main_position_in_entry),
				xint64_t_low(&splice_event_message.u.stop_displaying_asset_params.current_asset.abs_main_position_in_entry));


		XDEBUG_TRACE1_4("-MS_API- -MS_SPLICE- Splice Event Notify: "
				"previous_displayed_play_list_entry_id=%u,"
				"prev_media_connection=%d,"
				"position_in_prev_entry=(%d,%d)",
				splice_event_message.previous_displayed_play_list_entry_id,
				splice_event_message.previous_media_connection,
				xint64_t_high(&splice_event_message.position_in_prev_entry),
				xint64_t_low(&splice_event_message.position_in_prev_entry));
		XDEBUG_TRACE1_2("-MS_API- -MS_SPLICE- Splice Event Notify: "
				"[too late] from playlist entry id=%d, "
				"[too late] to playlist entry id=%d, ",
				splice_event_message.from_playlist_entry_id_too_late,
				splice_event_message.to_playlist_entry_id_too_late);
		SplicerEventsListener(splice_event_message);
	    }
	    else
	    {
		XDEBUG_ASSERT_ZERO("No event listener was registered for splice events notifications!");
	    }
#endif
		break;
		case E_MS_MSG_TYPE_NFY_HALTED:
#ifdef ENABLE_DYNAMIC
	    XDEBUG_TRACE1_3("-MS_API- Halted Notify: "
			    "h_media_connection=%d, status=%x, p_private_data=0x%x",
			    p_req->h_media_connection,
			    p_req->u.nfy_halted.status,
			    p_req->u.nfy_halted.p_private_data);
	    p_req->u.nfy_halted.halt_callback(p_req->h_media_connection,p_req->u.nfy_halted.status,p_req->u.nfy_halted.p_private_data);
#endif
		break;
	case E_MS_MSG_TYPE_NFY_IS_SWITCH_POINT_DEF_TOO_LATE:
#ifdef ENABLE_DYNAMIC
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
#endif
	    break;
	case E_MS_MSG_TYPE_NFY_SEGMENTED_DOWNLOAD_TRUNCATE_DONE:
	    XDEBUG_TRACE1_2("-MS_API- Segmented Download Truncate Done Notify: "
			    "hMC=0x%x, status=%d",
			    p_req->h_media_connection,
			    p_req->u.nfy_segmeted_download_truncate_done.status);
	    SegmentedDownloadTruncateListener(p_req->h_media_connection, p_req->u.nfy_segmeted_download_truncate_done.status);

	    break ;
	case E_MS_MSG_TYPE_NFY_NEW_CLIENT:
	    XDEBUG_TRACE1_2("-MS_API- New client notification: "
			    "httpserver_handle=%d"
			    "is_sideloading=%d",
			    p_req->u.nfy_new_client.httpserver_handle,
			    p_req->u.nfy_new_client.is_sideloading);

		MSM_NETWORK_NotifyNewConnection(p_req->u.nfy_new_client.httpserver_handle, p_req->u.nfy_new_client.cookie,
                    p_req->u.nfy_new_client.is_sideloading ? E_MS_REQUEST_TYPE_SIDELOADING : E_MS_REQUEST_TYPE_DLNA);
	    break;
	case E_MS_MSG_TYPE_NFY_TRANSCODED_TIMING:
#ifdef ENABLE_TRANSCODING
                MS_ASSERT(NULL!=p_req->u.nfy_transcoded_timing.callback);
		XDEBUG_TRACE1_4("Transcoded key frame timing data notify: %p, "
						"hMC=0x%x, status=%d, remove me offset low:",
						p_req->u.nfy_transcoded_timing.callback,
						p_req->h_media_connection,
						p_req->u.nfy_transcoded_timing.status,
						MSUTILS::XI64Low(&p_req->u.nfy_transcoded_timing.tx_offset));
		xint64_t rx, tx, offset;
		XI64_to_xint64_t(&p_req->u.nfy_transcoded_timing.rx_PTS, &rx);
		XI64_to_xint64_t(&p_req->u.nfy_transcoded_timing.tx_PTS, &tx);
		XI64_to_xint64_t(&p_req->u.nfy_transcoded_timing.tx_offset, &offset);
		p_req->u.nfy_transcoded_timing.callback(p_req->h_media_connection, rx, tx, offset);
#endif	/*ENABLE_TRANSCODING*/
		break;
	case E_MS_MSG_TYPE_NFY_NEXT_SUBLICENSE:
#ifdef ENABLE_TRANSCODING
                MSM_TRANSCODING_NEXT_SUBLICENSE next_sublicense;

                MS_ASSERT(NULL != p_req->u.nfy_next_sublicense.callback);

                /* Only going to return these units */
                next_sublicense.units = MSM_UNIT_ABS_BYTES;
                next_sublicense.ref_point = MSM_REF_POINT_POSITION;

                XI64_to_xint64_t(&p_req->u.nfy_next_sublicense.next_sublicense_position,
                                 &next_sublicense.position.abs_bytes);

                next_sublicense.sublicense_length = p_req->u.nfy_next_sublicense.sublicense_len;
                next_sublicense.p_sublicense_index = p_req->u.nfy_next_sublicense.sublicense_buffer;

                /* Notify the client of the next sublicense */
                p_req->u.nfy_next_sublicense.callback(p_req->h_media_connection,
                                                      p_req->u.nfy_next_sublicense.msm_status,
                                                      next_sublicense);
#endif	/*ENABLE_TRANSCODING*/
		break;
	case E_MS_MSG_TYPE_INVALID:
	case E_MS_MSG_TYPE_LAST:
	    MS_ASSERT_ZERO("unrecognized message tag");
	    break;
    }

    return;
}


#ifdef HIJACK_CONNECTION_FOR_TESTING

void MS_FUSION::UpdatePidsInSCI(uint8_t* SCIObj)
{
    SCIObj[32] = (unsigned char)((ms_test_video_pid_override >> 8) & 0xFF);
    SCIObj[33] = (unsigned char)((ms_test_video_pid_override) & 0xFF);

    SCIObj[40] = (unsigned char)((ms_test_video_pid_override >> 8) & 0xFF);
    SCIObj[41] = (unsigned char)((ms_test_video_pid_override) & 0xFF);

    SCIObj[65] = (unsigned char)((ms_test_audio_pid_override >> 8) & 0xFF);
    SCIObj[66] = (unsigned char)((ms_test_audio_pid_override) & 0xFF);

    SCIObj[73] = (unsigned char)((ms_test_audio_pid_override >> 8) & 0xFF);
    SCIObj[74] = (unsigned char)((ms_test_audio_pid_override) & 0xFF);
}



void MS_FUSION::raiseSCIObject(MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("raiseSCIObject");

    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS sys_stat;
    SYSTEMOBJECT_HANDLE sci_handle;
    SYSTEMOBJECT_HANDLE esi_video_handle;
    SYSTEMOBJECT_HANDLE esi_audio_handle;

    XDEBUG_TRACE1_0("creating SCI obect");

    sys_stat = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI,
				   &sci_handle);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    sys_stat = SYSTEMOBJECT_SetInteger(sci_handle,
				       SYSTEMOBJECT_SCI_PROPID_I_VERSION,
				       1);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);


    sys_stat = SYSTEMOBJECT_SetInteger(sci_handle,
				       SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS,
				       (uint32_t)4);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    sys_stat = SYSTEMOBJECT_SetInteger(sci_handle, SYSTEMOBJECT_SCI_PROPID_I_PROGID, 204);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    sys_stat = SYSTEMOBJECT_SetInteger(sci_handle, SYSTEMOBJECT_SCI_PROPID_I_PCRTPID, 203);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    sys_stat = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_ESI,
				   &esi_video_handle);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);


    sys_stat = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_ESI,
						 &esi_audio_handle);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    /* set video properties */
    switch (ms_test_video_encoding_override)
    {
	case MS_COMPONENT_ENC_VIDEO_MPEG2:
    sys_stat = SYSTEMOBJECT_SetInteger(esi_video_handle,
				       SYSTEMOBJECT_ESI_PROPID_I_TYPE,
				       SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO);
	    break;
	case MS_COMPONENT_ENC_VIDEO_MPEG4:
	    sys_stat = SYSTEMOBJECT_SetInteger(esi_video_handle,
					       SYSTEMOBJECT_ESI_PROPID_I_TYPE,
					       SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO);
	    break;
	default:
	    XDEBUG_ASSERT_ZERO("Unsupported video encoding");
	    sys_stat = SYSTEMOBJECT_STATUS_NOT_OK;
	    break;
    }
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);


    sys_stat = SYSTEMOBJECT_SetInteger(esi_video_handle,
				       SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_ID,
				       1);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);


    sys_stat = SYSTEMOBJECT_SetInteger(esi_video_handle,
				       SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
				       ms_test_video_pid_override);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    /* set audio properties */
    switch (ms_test_audio_encoding_override)
    {
	case MS_COMPONENT_ENC_AUDIO_MPEG_ISO:
    sys_stat = SYSTEMOBJECT_SetInteger(esi_audio_handle,
				       SYSTEMOBJECT_ESI_PROPID_I_TYPE,
				       SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AUDIO);
	    break;
	case MS_COMPONENT_ENC_AUDIO_AAC_ADTS:
	case MS_COMPONENT_ENC_AUDIO_AAC_LOAS:
	    sys_stat = SYSTEMOBJECT_SetInteger(esi_audio_handle,
					       SYSTEMOBJECT_ESI_PROPID_I_TYPE,
					       SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AAC);
	    break;
	default:
	    XDEBUG_ASSERT_ZERO("Unsupported audio encoding");
	    sys_stat = SYSTEMOBJECT_STATUS_NOT_OK;
	    break;
    }
    MS_XERR_AB(sys_stat==SYSTEMOBJECT_STATUS_OK);

    sys_stat = SYSTEMOBJECT_SetInteger(esi_audio_handle,
				       SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_ID,
				       2);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    sys_stat = SYSTEMOBJECT_SetInteger(esi_audio_handle,
				       SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
				       ms_test_audio_pid_override);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    /* connect objects */
    sys_stat = SYSTEMOBJECT_AddChild(sci_handle, esi_video_handle);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);
    sys_stat = SYSTEMOBJECT_AddChild(sci_handle, esi_audio_handle);
    MS_XERR_AB(sys_stat == SYSTEMOBJECT_STATUS_OK);

    MsoListener(h_media_connection, SYSTEMOBJECT_TYPE_SCI, sys_stat, sci_handle);

XDEBUG_EXIT_POINT:

    if(sys_stat != SYSTEMOBJECT_STATUS_OK)
    {
	XDEBUG_TRACE1_0("Failed to raise SCI object");
	ms_status = MS_STATUS_ERROR;
    }
}
#endif /* HIJACK_CONNECTION_FOR_TESTING */

/**
 * @brief Converts a MS_STATUS to a SYSTEM_EXCEPTIONS_Type
 * @param ms_stat - MS_STATUS to convert
 * @return a SYSTEM_EXCEPTIONS_Type matching the given MS_STATUS
 * @sa If new system exceptions are added, they should be added also
 * to SystemExceptionToString
 */
SYSTEM_EXCEPTION_Type MS_FUSION::Convert2SystemException(MS_STATUS ms_stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Convert2SystemException");
    MS_ASSERT(ms_stat < MS_STATUS_LAST);

    switch(ms_stat)
    {
	case MS_STATUS_OK:
	    /* should not happen - exeptions are always errors */
	    return SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR;

	case MS_STATUS_AVCU_IO_ERROR:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR;
	case MS_STATUS_OUT_PTS_TIMEOUT:
	case MS_STATUS_IN_PTS_TIMEOUT:
	case MS_STATUS_FILE_ERROR:
	case MS_STATUS_BUFFER_ERROR:
 	case MS_STATUS_NOT_ALLOWED:
	case MS_STATUS_OS_ERROR:
	case MS_STATUS_UNSUPPORTED_SPEED:
	case MS_STATUS_POSITION_OUT_OF_BOUNDS:
	case MS_STATUS_SET_SPEED_POSITION_ERROR:
	case MS_STATUS_TRICK_MODE_ERROR:
	case MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
	case MS_STATUS_NETWORK_ERROR:
	case MS_STATUS_RESOLVE_DEVICE_ERROR:
	case MS_STATUS_MDI_ERROR:
	case MS_STATUS_CA_RANGE_ERROR:
	case MS_STATUS_ERROR:
	case MS_STATUS_INVALID_ITEM:
	case MS_STATUS_NO_MEMORY:
	case MS_STATUS_NOT_IMPLEMENTED:
	case MS_STATUS_NO_PECM:
	case MS_STATUS_FATAL_ERROR:
	case MS_STATUS_GPDMA_ERROR:
	case MS_STATUS_CMD_ERROR:
	case MS_STATUS_OPERATION_CANCELED:
	case MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
	case MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE:
	case MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
	case MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE:
	case MS_STATUS_CLIENT_NFY_NOT_REQUIRED:
	case MS_STATUS_RASP_OVERFLOW:
	case MS_STATUS_DEVICE_IN_USE:
	case MS_STATUS_NOT_RUNNING:
	case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
	case MS_STATUS_DRM_AUTH_ERROR:
	    return SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR; /* general error */

   	case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
	    return SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_ERROR;

	case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
	case MS_STATUS_NETWORK_IP_USER_ABORT:
	case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
	case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
	case MS_STATUS_NETWORK_RESET:
	case MS_STATUS_NETWORK_PARTIAL:
	    return SYSTEM_EXCEPTION_TYPE_NETWORK_SOCKET_ERROR;

	case MS_STATUS_DECODERS_ERROR:
	case MS_STATUS_ES_FILTER_ERROR:
	case MS_STATUS_DEMUX_INPUT_ERROR:
	case MS_STATUS_DEMUX_OUTPUT_ERROR:
	case MS_STATUS_DEMUX_REMUX_ERROR:
	case MS_STATUS_OUTPUT_BUFFER_ERROR:
	case MS_STATUS_MUX_ERROR:
	case MS_STATUS_DRM_HW_ERROR:
	    return SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE; /* drivers error */

	case MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
	    return SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW;

	case MS_STATUS_FILE_READ_ERROR: /* MS/MDI file read error */
	    return SYSTEM_EXCEPTION_TYPE_FAILED_TO_READ_FROM_FILE;

	case MS_STATUS_FILE_WRITE_ERROR: /* MS/MDI file write error */
	    return SYSTEM_EXCEPTION_TYPE_DISK_WRITE_FAILURE;

	case MS_STATUS_NO_SPACE_ON_DISK: /* No space for MS/MDI file */
	    /* what a name to say that write failed due to disk being full */
	    return SYSTEM_EXCEPTION_TYPE_FS_LOW_DISK_SPACE;

	case MS_STATUS_REMUX_RESET: /*The system needs to have remux reset due to missalignment in BDL recording*/
	    /*will cause for stop, free,prepare and run */
#ifdef ENABLE_BDL
	    return SYSTEM_EXCEPTION_TYPE_REMUX_RESET_NEEDED;
#else
		MS_ASSERT_ZERO("Remux reset is invalid error");
		return SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR;
#endif /* ENABLE_BDL */

	case MS_STATUS_NETWORK_TIMED_OUT:
	case MS_STATUS_NETWORK_STREAMING_TIMEOUT:
	    return SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT;

	case MS_STATUS_NETWORK_SOCKET_ERROR:
	    return SYSTEM_EXCEPTION_TYPE_NETWORK_SOCKET_ERROR;

	case MS_STATUS_NETWORK_IPTV_SOCKET_ERROR:
	    return SYSTEM_EXCEPTION_TYPE_IPTV_SOCKET_ERROR;

	case MS_STATUS_NETWORK_IPTV_STREAMING_ERROR:
            return SYSTEM_EXCEPTION_TYPE_IPTV_STREAMING_ERROR;

	case MS_STATUS_NETWORK_STREAMING_ERROR:
	    return SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_ERROR;

	case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_400_BAD_REQUEST;

	case MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_401_UNAUTHORIZED;

	case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_403_FORBIDDEN;

	case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_404_NOT_FOUND;

	case MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_405_METHOD_NOT_ALLOWED;

	case MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_406_NOT_ACCEPTABLE;

	case MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_407_PROXY_AUTHENTICATION_REQUIRED;

	case MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_408_REQUEST_TIMEOUT;

	case MS_STATUS_NETWORK_IP_ERR_CONFLICT:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_409_CONFLICT;

	case MS_STATUS_NETWORK_IP_ERR_GONE:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_410_GONE;

	case MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_411_LENGTH_REQUIRED;

	case MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_412_PRECONDITION_FAILED;

	case MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_413_REQUEST_ENTITY_TOO_LARGE;

	case MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_414_REQUEST_URI_TOO_LONG;

	case MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_415_UNSUPPORTED_MEDIA_TYPE;

	case MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_416_REQUESTED_RANGE_NOT_SATISFIABLE;

	case MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_417_EXPECTATION_FAILED;

	case MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_501_NOT_IMPLEMENTED;

	case MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_502_BAD_GATEWAY;

	case MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_503_SERVICE_UNAVAILABLE;

	case MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_504_GATEWAY_TIMEOUT;

	case MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED:
	    return SYSTEM_EXCEPTION_TYPE_HTTP_505_HTTP_VERSION_NOT_SUPPORTED;

	case MS_STATUS_NETWORK_CONNECTION_LOST:
	    return SYSTEM_EXCEPTION_TYPE_CONNECTION_LOST;

	case MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED:
	case MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT:
	case MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED:
	case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_NO_DATA:
	case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
	case MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
	case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
	case MS_STATUS_NETWORK_IP_ERR_INTERNAL:
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
	case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
	    return SYSTEM_EXCEPTION_TYPE_NETWORK_SOCKET_ERROR;
	case MS_STATUS_NO_VALID_AUDIO:
	    return SYSTEM_EXCEPTION_TYPE_MISSING_AUDIO_PID;

	case MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED:
		return SYSTEM_EXCEPTION_TYPE_STREAM_BUFFER_THRESHOLD_CROSSED;

	case MS_STATUS_LAST:
	    MS_ASSERT_ZERO("invalid error");
	    return SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR;
    }

    return SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR;
}

/*---------------------------------------------------------------------------*/
/**  @brief
 */
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS MS_FUSION::Convert2MSMDevicemanStatus(MS_STATUS ms_stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Convert2MSMDevicemanStatus");
    MS_ASSERT(ms_stat < MS_STATUS_LAST);

    XDEBUG_TRACE1_1("ms status is %s", MS_COMMON::StatusToString(ms_stat));

    switch(ms_stat)
    {
	case MS_STATUS_OK:
	    return MSM_DEVICEMAN_STATUS_OK;

	case MS_STATUS_FILE_ERROR:
	case MS_STATUS_BUFFER_ERROR:
 	case MS_STATUS_NOT_ALLOWED:
	case MS_STATUS_OS_ERROR:
	case MS_STATUS_UNSUPPORTED_SPEED:
	case MS_STATUS_POSITION_OUT_OF_BOUNDS:
	case MS_STATUS_SET_SPEED_POSITION_ERROR:
	case MS_STATUS_TRICK_MODE_ERROR:
	case MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
	case MS_STATUS_NETWORK_ERROR:
	case MS_STATUS_RESOLVE_DEVICE_ERROR:
	case MS_STATUS_MDI_ERROR:
	case MS_STATUS_CA_RANGE_ERROR:
	case MS_STATUS_ERROR:
	case MS_STATUS_INVALID_ITEM:
	case MS_STATUS_NO_MEMORY:
	case MS_STATUS_NOT_IMPLEMENTED:
	case MS_STATUS_NO_PECM:
	case MS_STATUS_RASP_OVERFLOW:
	case MS_STATUS_FATAL_ERROR:
	case MS_STATUS_REMUX_RESET:
	case MS_STATUS_GPDMA_ERROR: /*TODO: erez-handle error properly*/
	case MS_STATUS_CMD_ERROR:
	case MS_STATUS_OPERATION_CANCELED:
	case MS_STATUS_CLIENT_NFY_NOT_REQUIRED:
	case MS_STATUS_NOT_RUNNING:
	case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
	case MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
	case MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE:
	case MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE:
	case MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
	case MS_STATUS_OUT_PTS_TIMEOUT:
	case MS_STATUS_IN_PTS_TIMEOUT:
	case MS_STATUS_AVCU_IO_ERROR:
	case MS_STATUS_NO_VALID_AUDIO:
	case MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED:
	case MS_STATUS_DRM_AUTH_ERROR:
	    return MSM_DEVICEMAN_STATUS_ERROR; /* general error */

	case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
	case MS_STATUS_NETWORK_IP_USER_ABORT:
	case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_NO_DATA:
	case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
	case MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
	case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
	case MS_STATUS_NETWORK_IP_ERR_INTERNAL:
	case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
	case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
	case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
	case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
	case MS_STATUS_NETWORK_TIMED_OUT:
	case MS_STATUS_NETWORK_RESET:
	case MS_STATUS_NETWORK_PARTIAL:
	case MS_STATUS_NETWORK_CONNECTION_LOST:
	    return MSM_DEVICEMAN_STATUS_SOCKET_ERROR;

	case MS_STATUS_DECODERS_ERROR:
	case MS_STATUS_ES_FILTER_ERROR:
	case MS_STATUS_DEMUX_OUTPUT_OVERFLOW: /* not supposed to happen */
	case MS_STATUS_DEMUX_INPUT_ERROR:
	case MS_STATUS_DEMUX_OUTPUT_ERROR:
	case MS_STATUS_DEMUX_REMUX_ERROR:
	case MS_STATUS_OUTPUT_BUFFER_ERROR:
	case MS_STATUS_MUX_ERROR:
	case MS_STATUS_DRM_HW_ERROR:
	    return MSM_DEVICEMAN_STATUS_HARDWARE_ERROR; /* drivers error */

	case MS_STATUS_FILE_READ_ERROR: /* MS/MDI file read error */
	    return MSM_DEVICEMAN_STATUS_DISK_READ_FAILURE;

	case MS_STATUS_FILE_WRITE_ERROR: /* MS/MDI file write error */
	    return MSM_DEVICEMAN_STATUS_DISK_WRITE_FAILURE;

	case MS_STATUS_NO_SPACE_ON_DISK: /* No space for MS/MDI file */
	    return MSM_DEVICEMAN_STATUS_DISK_OUT_OF_SPACE;

	case MS_STATUS_DEVICE_IN_USE:   /* the device in being used by other connection */
 	    return MSM_DEVICEMAN_STATUS_DEVICE_IN_USE;

	case MS_STATUS_NETWORK_SOCKET_ERROR:
	    return MSM_DEVICEMAN_STATUS_SOCKET_ERROR;

	case MS_STATUS_NETWORK_STREAMING_TIMEOUT:
	    return MSM_DEVICEMAN_STATUS_ERROR_NO_DATA_ON_AV_CHANNEL;

	case MS_STATUS_NETWORK_STREAMING_ERROR:
	    return MSM_DEVICEMAN_STATUS_ERROR_ERROR_RESPONSE_TO_MSM_COMMAND;

	case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_400_BAD_REQUEST;

	case MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_401_UNAUTHORIZED;

	case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_FORBIDDEN;

	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_1_CONTENT_EXPORT_RESTRICTED;

	case MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_2_RESOURCE_CONFLICT;

	case MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_3_PROXIMITY_CHECK_FAILED;

	case MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_4_AUTHENTICATION_FAILED;

	case MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_5_SERVER_ENTITLEMENT_FAILED;

	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_6_CONTENT_EXPORT_DISABLED;

	case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_404_NOT_FOUND;

	case MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_405_METHOD_NOT_ALLOWED;

	case MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_406_NOT_ACCEPTABLE;

	case MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_407_PROXY_AUTHENTICATION_REQUIRED;

	case MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
	    return MSM_DEVICEMAN_STATUS_HTTP_ERROR_408_REQUEST_TIMEOUT;

	case MS_STATUS_NETWORK_IP_ERR_CONFLICT:
	    return MSM_DEVICEMAN_STATUS_HTTP_ERROR_409_CONFLICT;

	case MS_STATUS_NETWORK_IP_ERR_GONE:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_410_GONE;

	case MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_411_LENGTH_REQUIRED;

	case MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_412_PRECONDITION_FAILED;

	case MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_413_REQUEST_ENTITY_TOO_LARGE;

	case MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_414_REQUEST_URI_TOO_LONG;

	case MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_415_UNSUPPORTED_MEDIA_TYPE;

	case MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_416_REQUESTED_RANGE_NOT_SATISFIABLE;

	case MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_417_EXPECTATION_FAILED;

	case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_500_INTERNAL_SERVER_ERROR;

	case MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_501_NOT_IMPLEMENTED;

	case MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_502_BAD_GATEWAY;

	case MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_503_SERVICE_UNAVAILABLE;

	case MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_504_GATEWAY_TIMEOUT;

	case MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED:
	    return MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_505_HTTP_ERROR_VERSION_NOT_SUPPORTED;

	case MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED:
	    return MSM_DEVICEMAN_STATUS_SOCKET_ERROR;

	case MS_STATUS_NETWORK_IPTV_SOCKET_ERROR:
	case MS_STATUS_NETWORK_IPTV_STREAMING_ERROR:
	    return MSM_DEVICEMAN_STATUS_IPTV_SOCKET_ERROR;

	case MS_STATUS_LAST:
	    MS_ASSERT_ZERO("invalid error");
	    return MSM_DEVICEMAN_STATUS_ERROR; /* illegal */
    }
    MS_ASSERT_ZERO("invalid error");
    return MSM_DEVICEMAN_STATUS_ERROR;
}


SYSTEM_STATUS MS_FUSION::Convert2MSMSpStatus(MS_STATUS ms_stat)
{
    switch (ms_stat)
    {
	case MS_STATUS_OK:
	    return MSM_SP_STATUS_OK;

	case MS_STATUS_UNSUPPORTED_SPEED:
	    return MSM_SP_STATUS_UNSUPPORTED_SPEED;

	case MS_STATUS_POSITION_OUT_OF_BOUNDS:
	    return MSM_SP_STATUS_POSITION_OUT_OF_BOUNDS;

	case MS_STATUS_NOT_ALLOWED:
	    return MSM_SP_STATUS_NOT_ALLOWED;

	case MS_STATUS_OS_ERROR:
	case MS_STATUS_SET_SPEED_POSITION_ERROR:
	case MS_STATUS_TRICK_MODE_ERROR:
	case MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
	case MS_STATUS_FILE_ERROR:
	case MS_STATUS_FILE_READ_ERROR:
	case MS_STATUS_FILE_WRITE_ERROR:
	case MS_STATUS_NO_SPACE_ON_DISK:
	case MS_STATUS_BUFFER_ERROR:
	case MS_STATUS_NETWORK_ERROR:
	case MS_STATUS_RESOLVE_DEVICE_ERROR:
	case MS_STATUS_MDI_ERROR:
	case MS_STATUS_CA_RANGE_ERROR:
	case MS_STATUS_NO_PECM:
	case MS_STATUS_ERROR:
	case MS_STATUS_INVALID_ITEM:
	case MS_STATUS_NO_MEMORY:
	case MS_STATUS_NOT_IMPLEMENTED:
	case MS_STATUS_FATAL_ERROR:
	case MS_STATUS_DECODERS_ERROR:
	case MS_STATUS_ES_FILTER_ERROR:
	case MS_STATUS_DEMUX_INPUT_ERROR:
	case MS_STATUS_DEMUX_OUTPUT_ERROR:
	case MS_STATUS_DEMUX_REMUX_ERROR:
	case MS_STATUS_OUTPUT_BUFFER_ERROR:
	case MS_STATUS_MUX_ERROR:
	case MS_STATUS_REMUX_RESET:
	case MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
	case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
	case MS_STATUS_NETWORK_IP_USER_ABORT:
	case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
	case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
	case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_NO_DATA:
	case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
	case MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
	case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
	case MS_STATUS_NETWORK_IP_ERR_INTERNAL:
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
	case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
	case MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED:
	case MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED:
	case MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT:
	case MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED:
	case MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED:
	case MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE:
	case MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
	case MS_STATUS_NETWORK_IP_ERR_CONFLICT:
	case MS_STATUS_NETWORK_IP_ERR_GONE:
	case MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED:
	case MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG:
	case MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE:
	case MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
	case MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED:
	case MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY:
	case MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE:
	case MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT:
	case MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED:
	case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
	case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
	case MS_STATUS_NETWORK_PARTIAL:
	case MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
	case MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE:
	case MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE:
	case MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
	case MS_STATUS_NETWORK_TIMED_OUT:
	case MS_STATUS_NETWORK_RESET:
	case MS_STATUS_AVCU_IO_ERROR:
	case MS_STATUS_GPDMA_ERROR: /*TODO: erez-handle error properly*/
	case MS_STATUS_CMD_ERROR:
	case MS_STATUS_OPERATION_CANCELED:
	case MS_STATUS_CLIENT_NFY_NOT_REQUIRED:
	case MS_STATUS_OUT_PTS_TIMEOUT:
	case MS_STATUS_RASP_OVERFLOW:
	case MS_STATUS_IN_PTS_TIMEOUT:
	case MS_STATUS_DEVICE_IN_USE:
	case MS_STATUS_NOT_RUNNING:
	case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
	case MS_STATUS_NETWORK_SOCKET_ERROR:
	case MS_STATUS_NETWORK_STREAMING_TIMEOUT:
	case MS_STATUS_NETWORK_STREAMING_ERROR:
	case MS_STATUS_NETWORK_CONNECTION_LOST:
	case MS_STATUS_NETWORK_IPTV_SOCKET_ERROR:
	case MS_STATUS_NETWORK_IPTV_STREAMING_ERROR:
	case MS_STATUS_NO_VALID_AUDIO:
	case MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED:
	case MS_STATUS_DRM_HW_ERROR:
	case MS_STATUS_DRM_AUTH_ERROR:
	    return MSM_SP_STATUS_ERROR;

	case MS_STATUS_LAST:
	    return MSM_SP_STATUS_ERROR;
    }
    return MSM_SP_STATUS_ERROR;
}

/**
 * @brief
 *
 * @param locator
 * @param file_name
 * @param buf_size
 */
MS_STATUS MS_FUSION::ParseFullFileNameFromVFileLocator(
    SYSTEMLOCATOR_Handle  locator,
    char                 *file_name,
    unsigned int          buf_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseFullFileNameFromVFileLocator");

    SYSTEMLOCATOR_Type locator_type;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(locator, &locator_type)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure we have a V-file locator */
    if (locator_type != SYSTEMLOCATOR_TYPE_VFILE)
    {
	MS_ASSERT_ZERO("Locator type not valid for v-file");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* get the directory name */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(
				 locator,
				 SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,
				 buf_size,
				 (unsigned char*)file_name)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* TODO: Improve this hack */
    /* if dir - add the file name */
    if (file_name[strlen(file_name)-1] == '\\')
    {
	MS_ASSERT(buf_size > (strlen(file_name)+strlen(STREAM_FILE_NAME)));
	strcat(file_name, STREAM_FILE_NAME);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

#if defined ENABLE_STREAM_FROM_NETWORK || \
    defined ENABLE_UDP_CLIENT || \
    defined MS_STREAM_IMPORT_FUSION


MS_STATUS MS_FUSION::ParseURLFromNetworkLocator(
    SYSTEMLOCATOR_Handle  locator,
    char                 *url_path,
    unsigned int          buf_size)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseURLFromNetworkLocator");

    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEMLOCATOR_Type locator_type;

    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(locator, &locator_type)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure we have a V-file locator */
    if ((locator_type != SYSTEMLOCATOR_TYPE_NETWORK_SOURCE) && (locator_type != SYSTEMLOCATOR_TYPE_URI_RESOURCE))
    {
	MS_ASSERT_ZERO("Locator type not valid for network source");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* get the directory name */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(
				 locator,
				 SYSTEMLOCATOR_PROPID_S_URI,
				 buf_size,
				 (unsigned char*)url_path)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;

}

#endif


#ifdef ENABLE_ABR
MS_STATUS MS_FUSION::ParseABRURLFromNetworkLocator(
    SYSTEMLOCATOR_Handle  	 locator,
    char                 	*url_path,
    unsigned int          	 buf_size,
    ITEM_PARAMS  		*p_item_params,
    MCM_MEDIACONN_TYPE 		 mc_type)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseABRURLFromNetworkLocator");

    MS_STATUS 		 ms_status   = MS_STATUS_OK;
    char               	*p_delimiter = NULL;
    char                 temp_asset_uri[buf_size];
    SYSTEMLOCATOR_Type locator_type;

    XDEBUG_TRACE1_0("in");

    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(locator, &locator_type)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure we have a source locator */
    if ((locator_type != SYSTEMLOCATOR_TYPE_NETWORK_SOURCE) &&
	(locator_type != SYSTEMLOCATOR_TYPE_URI_RESOURCE) &&
	(locator_type != SYSTEMLOCATOR_TYPE_SERVICE))
    {
	MS_ASSERT_ZERO("Locator type not valid for network source");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if(locator_type != SYSTEMLOCATOR_TYPE_SERVICE)
    {
	/* get the directory name */
	if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(
				     locator,
				     SYSTEMLOCATOR_PROPID_S_URI,
				     buf_size,
				     (unsigned char*)temp_asset_uri)))
	{
	    MS_ASSERT_ZERO("Failed to parse system locator");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	/* in case of working in DRM world parse the asset id from the uri and set it in item parsms*/
 	ParseDrmParamsFromAbrURL(temp_asset_uri, p_item_params, mc_type);
#endif
	if (mc_type != MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD)
	{
	    /* remove any extra params from the URL if there are any */
	    p_delimiter = strstr(temp_asset_uri, "?");

	    if (p_delimiter != NULL)
	    {
		strncpy(url_path, temp_asset_uri, p_delimiter - temp_asset_uri);
		XDEBUG_TRACE1_1("URI includes some extra params, after filtering the uri is %s",url_path);
	    }
	    else
	    {
		strcpy(url_path, temp_asset_uri);
		XDEBUG_TRACE1_1("URI doesn't include extra params, the uri is %s",url_path);
	    }
	}
	else
	{
	    strcpy(url_path, temp_asset_uri);
	    XDEBUG_TRACE1_1("Smooth Streaming mc_type. URI is passed with its included extra params, the uri is %s",url_path);
	}
    }
    else
    {
	/* here if system locator is from type SERVICE,
	   in this case up to WP1709, we should ingnor this locatore and wait for
	   ABRDSI object to get the URI from.
	   in this case we'll return MS_STATUS_NETWORK_IP_ERR_INVALID_URL status to signal the caller that there is no URI in this locator.
	this is a  valid scenario */
	ms_status = MS_STATUS_NETWORK_IP_ERR_INVALID_URL;
	XDEBUG_TRACE1_0("locator is from service type, we shouldn't extract the URL, but wait to ABRDSI MSO");
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
void MS_FUSION::ParseDrmParamsFromAbrURL(char *p_url, ITEM_PARAMS  *p_item_params, MCM_MEDIACONN_TYPE mc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseDrmParamsFromAbrURL");

    const char *p_val;
    unsigned int val_len;
    char hfecm_string_buffer[MAX_HFECM_SIZE];
    char hfecm_packet_title[64];

    /* ============ parse asset_id from the source URL =====================*/

    /* zeroing the length to for case we'll not find the asset id in the url (needed for later use in the ABRDSI parsing) */
    p_item_params->drm_identifier_info.asset_identifier_len = 0;

    GetNextUrlParam(p_url, "asset_id", &p_val, &val_len);

    if(p_val != NULL)
    {
	strncpy((char*)p_item_params->drm_identifier_info.asset_identifier,
		p_val,
		val_len);

	/* adding null terminator to the asset id. this is necasery otherwise some other component will faile to get it correctly */
	p_item_params->drm_identifier_info.asset_identifier[val_len] = 0;
	p_item_params->drm_identifier_info.asset_identifier_len = val_len + 1; /* taking the null terminator into acount in the length*/

	XDEBUG_TRACE1_2("asset_id found in the URL is %s, length(including null tertminator)=%d",
			p_item_params->drm_identifier_info.asset_identifier,
			p_item_params->drm_identifier_info.asset_identifier_len);
    }

    /* ============ parse HFECM from the source URL =====================*/
    p_item_params->drm_identifier_info.hfecm_len = 0;

    GetNextUrlParam(p_url, "HFECM", &p_val, &val_len);

    if(p_val != NULL)
    {
	strncpy(hfecm_string_buffer,
		p_val,
		val_len);

	p_item_params->drm_identifier_info.hfecm_len =  MSUTILS_AsciiToHex(hfecm_string_buffer, val_len, (char*)p_item_params->drm_identifier_info.hfecm, MAX_HFECM_SIZE);

	/* each 2 chars in the string HFECM presentation must be converted into 1 byte in the destination array*/
	MS_ASSERT(p_item_params->drm_identifier_info.hfecm_len == val_len/2);

	sprintf(hfecm_packet_title, "HFECM byte array");

	MSUTILS_PrintPacket(hfecm_packet_title,
			    (char*)p_item_params->drm_identifier_info.hfecm,
			    p_item_params->drm_identifier_info.hfecm_len);
    }
    else if((p_item_params->drm_identifier_info.asset_identifier_len != 0) && (mc_type == MCM_MEDIACONN_TYPE_OTT_ABR_LIVE))
	/*send dummy HFECM only in case of scrambled OTT live asset */
    {
	XDEBUG_TRACE1_0("generating dummy HFECM");

	p_item_params->drm_identifier_info.hfecm[0]  = 0;
	p_item_params->drm_identifier_info.hfecm[1]  = 0;
	p_item_params->drm_identifier_info.hfecm_len = 2;

    }

    /* asking only on asset_id as it should be always there in OTT DRM, while the HFECM will be there only in VOD OTT DRM*/
    if(p_item_params->drm_identifier_info.asset_identifier_len != 0)
    {
	p_item_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
    }
    else
    {
	XDEBUG_WARN1_0("didn't find both asset_id and HFECM in the URL");

    }
}

#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/

#endif /*ENABLE_ABR*/


MS_STATUS MS_FUSION::GetNextUrlParam(char 	  *p_url,
				     const char   *var,
				     const char   **p_val,
				     unsigned int *p_val_len)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetNextUrlParam");

    MS_STATUS 	 ms_status 		= MS_STATUS_OK;
    char      	*temp 			= NULL;
    char      	*p_next_parameter_mark 	= NULL;
    char      	*p_start_params_address = NULL;

    p_start_params_address = strstr(p_url, "?");

    if(p_start_params_address != NULL)
    {
	temp = (char*)strstr(p_start_params_address, var); /* search for var in string */
    }
    else
    {
	XDEBUG_WARN1_0("didn't find params in the url");
    }

    if (temp != NULL)
    {
	*p_val = temp+strlen(var);

	if (**p_val != '=')
	{
	    XDEBUG_WARN1_2("missing assignment char `%c' after variable %s",
			   '=', var);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	(*p_val)++;   /* advance to first char of value (skip the '=')*/

	p_next_parameter_mark = strstr((char*)*p_val, "&"); /* search for var in string */
	if(p_next_parameter_mark != NULL)
	{
	    *p_val_len = p_next_parameter_mark - *p_val;
	}
	else
	{
	    /* this is the last param in the url. (url should be null terminated) */
	    *p_val_len = strlen(*p_val);
	}
    }
    else
    {
	*p_val = NULL;
	*p_val_len = 0;
	XDEBUG_TRACE1_1("variable `%s' isn't present in params string",
			var);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("error while parsing extended params string");
    }
    return ms_status;

}

MS_STATUS MS_FUSION::GetStringFromNetworkLocator(_in_  SYSTEMLOCATOR_Handle locator,
						 _in_  SYSTEMLOCATOR_Propid property_id,
						 _in_  uint32_t max_size,
						 _out_ uint8_t *out_property_value)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetStringFromNetworkLocator");

    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEMLOCATOR_Type locator_type;

    XDEBUG_TRACE1_0("in");

    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(locator, &locator_type)))
{
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure we have a Network locator */
    if (locator_type != SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION)
    {
	MS_ASSERT_ZERO("Locator type not valid for network dest");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* get the string */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(
				 locator,
				 property_id,
				 max_size,
				 out_property_value)))
    {
	MS_ASSERT_ZERO("Failed to parse string from system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
XDEBUG_EXIT_POINT:
    return ms_status;

}

MS_STATUS MS_FUSION::GetIntFromNetworkLocator(_in_  SYSTEMLOCATOR_Handle locator,
					      _in_  SYSTEMLOCATOR_Propid property_id,
					      _out_ uint32_t *out_property_value)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetIntFromNetworkLocator");

    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEMLOCATOR_Type locator_type;
    XDEBUG_TRACE1_0("in");

    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(locator, &locator_type)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure we have a Network locator */
    if ((locator_type != SYSTEMLOCATOR_TYPE_NETWORK_SOURCE) &&
	(locator_type != SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION))
    {
	MS_ASSERT_ZERO("Locator type not valid for network source or dest");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetIntegerProperty(
				 locator,
				 property_id,
				 out_property_value)))
    {
	MS_ASSERT_ZERO("Failed to parse Int from system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
XDEBUG_EXIT_POINT:
    return ms_status;

}

MS_STATUS MS_FUSION::ParseCMidAndCBIdentifierFromNetworkLocator(
    SYSTEMLOCATOR_Handle  	 locator,
    XULONG              	*p_cm_id,
    int                      	*p_cb_identifier)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseCMidAndCBIdentifierFromNetworkLocator");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("in");

    if (GetIntFromNetworkLocator(locator,
				 SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID,
				 (uint32_t*)p_cm_id) != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to parse cmid from system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    if (GetIntFromNetworkLocator(locator,
				 SYSTEMLOCATOR_PROPID_I_STREAMING_URI_TAG,
				 (uint32_t*)p_cb_identifier) != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to parse cb identifier from system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
XDEBUG_EXIT_POINT:
    return ms_status;

}

MS_STATUS MS_FUSION::ParseDestUDNFromNetworkLocator(
    SYSTEMLOCATOR_Handle  	 locator,
    char                        *p_dest_UDN)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseDestUDNFromNetworkLocator");
    XDEBUG_TRACE1_0("in");
    return GetStringFromNetworkLocator(locator,
				       SYSTEMLOCATOR_PROPID_S_UDN,
				       MS_MAX_UDN_LENGTH,
				       (uint8_t*)p_dest_UDN);
}


#if defined (ENABLE_STREAM_TO_NETWORK)
MS_STATUS MS_FUSION::GetStreamingPath(char *buffer, size_t max_length)
{
#ifndef MS_TEST_HOOKS_ENABLED
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetStreamingPath");
    MS_STATUS ms_status = MS_STATUS_OK;
    /* The srteaming path format is [/][*][PATH][/][*][\0] ([] due to warnings in compilation) while PATH
       is the string from the config file. Since we get only the PATH from the config, we should accomplish
       the streaming path according to th format */
    size_t length = max_length - 4;
    buffer[0] = '/';

    ms_status = CONFIG_MGR_GetValueStr("MsStreamingPath",
				       (XULONG) length,
				       (char*)(buffer + 1),
				       (XULONG *)&length);

    if ((ms_status != MS_STATUS_OK) || (length > (max_length-4)))
    {
        XDEBUG_WARN1_0("Failed to get MsStreamingPath var from config file!");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    buffer[length+1] = '/';
    buffer[length+2] = '*';
    buffer[length+3] = '\0';

    XDEBUG_TRACE1_2("MsStreamingPath=%s (len=%d(+4))",
                    buffer,
                    length);

XDEBUG_EXIT_POINT:
    return ms_status;
#else
    return MS_STATUS_ERROR;
#endif
}

MS_STATUS MS_FUSION::GetTranscodingConfigValues(uint16_t *port, char *buffer, size_t max_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetTranscodingConfigValues");
    MS_STATUS ms_status = MS_STATUS_OK;
    XULONG    value;
    /* The transcoding path format is [/][*][PATH][/][*][\0] ([] due to warnings in compilation) while PATH
       is the string from the config file. Since we get only the PATH from the config, we should accomplish
       the transcoding path according to the format */
    size_t length = max_length - 4;
    buffer[0] = '/';

    ms_status = CONFIG_MGR_GetValueStr("MsTranscodingUriPath",
				       (XULONG) length,
				       (char*)(buffer + 1),
				       (XULONG *)&length);

    if ((ms_status != MS_STATUS_OK) || (length > (max_length-4)))
    {
        XDEBUG_WARN1_0("Failed to get string var MsTranscodingUriPath from config file!");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    buffer[length+1] = '/';
    buffer[length+2] = '*';
    buffer[length+3] = '\0';

    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MsTranscodingPortNumber",
						 &value) ;

    if (ms_status != MS_STATUS_OK)
    {
        XDEBUG_WARN1_0("Failed to get MsTranscodingPortNumber var from config file!");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    MS_ASSERT(!(0xFFFF0000 & value)); /* Make sure that the following cast is valid */
    *port = (uint16_t)value;

    XDEBUG_TRACE1_4("%s=[%s] port=%d (len=%d(+4))",
                    "MsTranscodingUriPath",
                    buffer,
		    *port,
                    length);

XDEBUG_EXIT_POINT:
    return ms_status;
}

#endif /* (ENABLE_STREAM_TO_NETWORK)*/

#if defined (MS_STREAM_EXPORT_FUSION) || defined (ENABLE_STREAM_TO_NETWORK)
MS_STATUS MS_FUSION::ParseDestIpAndUriFromSystemLocator(
    SYSTEMLOCATOR_Handle   locator,
    char *uri,
    char *ip)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::ParseDestIpAndUriFromSystemLocator");

    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEMLOCATOR_Type locator_type;

    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(locator, &locator_type)))
    {
        MS_ASSERT_ZERO("Failed to parse system locator");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure we have a Network locator */
    if (locator_type != SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION)
    {
        MS_ASSERT_ZERO("Locator type not valid for network dest");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS */
    /* SYSTEMLOCATOR_PROPID_I_DESTINATION_IP_ADDRESS */
    /* SYSTEMLOCATOR_PROPID_S_CONTENT_URI */
    /* SYSTEMLOCATOR_PROPID_S_PEER_CONNECTION_MANAGER */

    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(
				 locator,
				 SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS,
				 (uint32_t)INET6_ADDRSTRLEN+1,
				 (uint8_t*)ip)))
    {
        MS_ASSERT_ZERO("Failed to parse system locator");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }


    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(
        locator,
        SYSTEMLOCATOR_PROPID_S_CONTENT_URI,
        MS_MAX_HTTP_URL_LEN_FUSION + 1,
        (unsigned char*)uri)))
    {
         MS_ASSERT_ZERO("Failed to parse system locator");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif /* MS_STREAM_EXPORT_FUSION */


#ifdef NOT_DEFINED

/**
 * @brief
 *
 * @param ip_address
 * @param ip_address_str
 */
void MS_FUSION::IPIntToString(int ip_address, char *ip_address_str)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IPIntToString");


    char byte_str[4];
    memset(ip_address_str, 0, 16);

    XDEBUG_TRACE3_1("int ip address value is%d\n", ip_address);

    NumToString(((unsigned)ip_address & 0xFF000000U)>>24, byte_str, 3);
    memcpy(ip_address_str, byte_str, strlen(byte_str));

    memset(ip_address_str+strlen(ip_address_str), '.', 1);

    NumToString(((unsigned)ip_address & 0x00FF0000U)>>16, byte_str, 3);
    memcpy(ip_address_str+strlen(ip_address_str), byte_str, strlen(byte_str));

    memset(ip_address_str+strlen(ip_address_str), '.', 1);

    NumToString(((unsigned)ip_address & 0x0000FF00U)>>8, byte_str, 3);
    memcpy(ip_address_str+strlen(ip_address_str), byte_str, strlen(byte_str));

    memset(ip_address_str+strlen(ip_address_str), '.', 1);

    NumToString((unsigned)ip_address & 0x000000FFU, byte_str, 3);
    memcpy(ip_address_str+strlen(ip_address_str), byte_str, strlen(byte_str));

    XDEBUG_TRACE3_1("String ip address value is %s\n", ip_address_str);
}

/**
 * @brief
 *
 * @param num
 * @param str
 * @param max_digits
 *
 * @return
 */
void MS_FUSION::NumToString(int num, char *str, int max_digits)
{
    int i = 0;
    int j = 0;
    uint16_t current_num = num;
    int current_mod = 1;

    memset(str, 0, max_digits+1);

    for (i=0 ; i<(max_digits-1) ; ++i)
    {
    current_mod *= 10;
    }

    for (i=0 ; i<max_digits ; ++i)
    {
    if (current_num - (current_num%current_mod))
    {
        str[j++] = ((current_num - (current_num%current_mod))/current_mod) + '0';
        current_num = current_num % current_mod;
    }
    else
    {
        if (j > 0){
        str[j++] = '0';
        }
    }
    current_mod /= 10;
    }

    if (j == 0)
    {
    str[0] = '0';
    }
}


/**
 * @brief
 *
 * @param locator
 * @param ip_address_and_port
 * @param buf_size
 */


MS_STATUS ParseNetSrcFromSystemLocator(
    SYSTEMLOCATOR_Handle   locator,
    MS_NET_SRC            *p_net_src)
{
    XDEBUG_DEFINE_FUNC_INFO("ParseNetSrcFromSystemLocator");

    uint32_t ip_address;
    uint32_t port_num;
    SYSTEMLOCATOR_Type locator_type;
    char ip_address_str[15+1+5+1]; /* 15 for ip address + 1 for ':' + 5 for
				      port number + 1 for null */
    MS_STATUS ms_status = MS_STATUS_OK;

    memset(ip_address_str, 0, sizeof(ip_address_str));

    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(locator, &locator_type)))
    {
	MS_ASSERT_ZERO("Failed to parse system locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (locator_type != SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT)
    {
	MS_ASSERT_ZERO("Cannot parse net source from this locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetIntegerProperty( locator,
				 SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,
				 &ip_address)))
    {
	MS_ASSERT_ZERO("Failed to parse ip address from locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    IPIntToString(ip_address, p_net_src->ip_address);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetIntegerProperty(
				 locator,
				 SYSTEMLOCATOR_PROPID_I_PORT_ID,
				 &port_num)))
    {
	MS_ASSERT_ZERO("Failed to parse port number from locator");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    p_net_src->port_num = (XUSHORT)port_num;
    p_net_src->type = MS_NET_SRC_TYPE_AV;

XDEBUG_EXIT_POINT:
    return ms_status;
}

#endif


XBOOL MS_FUSION::IsESIObjectCompliantWithESIArray(_in_ SYSTEMOBJECT_HANDLE child_handle,
					     _in_ const uint32_t* p_esi_array,
					     _in_ int esi_array_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsESIObjectCompliantWithESIArray");
    SYSTEM_STATUS status ;
    uint32_t componentId;
    int i;
    XBOOL ret_val ;
    /* if no esi's are requested (should be through a SCSI object), return XTRUE.
       this will mean that the ESI object is compliant with the request.
     */
    if (0 == esi_array_length)
    {
	XDEBUG_TRACE1_1("esi array length is zero, every ESI id for esi object given (handle=%d) is compliant ", (int) child_handle);
	ret_val = XTRUE ;
    }
    else
    {
	/* if we find the given ESI object id in the array of requested id's
	   this means that the ESI object given is compliant with the request.
	 */
	ret_val = XFALSE ;
	/* get id of the ESI object at hand */
	status = SYSTEMOBJECT_GetInteger(child_handle,
					 SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_ID,
					 &componentId);
	XDEBUG_ASSERT(SYSTEM_STATUS_IS_OK(status));

	XDEBUG_TRACE1_1("searching for esi id=%d in array from SCSI",(int) componentId);

	for (i = 0 ; i < esi_array_length; ++i)
	{
	    if (p_esi_array[i] == componentId)
	    {
		XDEBUG_TRACE1_0("found esi id in array from SCSI");
		ret_val = XTRUE ;
		break ;
	    }
	}
    }
    return ret_val;
}

void MS_FUSION::InitVideoAudioInfo(_out_ VIDEO_AUDIO_INFO  *p_info)
{
    memset(p_info, 0, sizeof(VIDEO_AUDIO_INFO));
    p_info->video_found = XFALSE;
    p_info->audio_found = XFALSE;
    p_info->pcr_found = XFALSE;
    p_info->video_pid = ITEM_INVALID_PID;
    p_info->audio_pid = ITEM_INVALID_PID;
    p_info->pcr_pid = ITEM_INVALID_PID;
    p_info->video_enc_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO;
    p_info->audio_enc_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AUDIO;
}

/* parsing of SCI info */
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS MS_FUSION::GetVideoAudioInfoFromSciObject(
    _in_ SYSTEMOBJECT_HANDLE     mso_handle,
    _in_ const uint32_t                *p_esi_array,
    _in_ int                     esi_array_length,
    _out_ VIDEO_AUDIO_INFO       *p_component_info)
/*!<
  \Description: retrieves video encoding and pid from SCI obj, if available.
                retrieves audio pid if available.
  \Parameters:
  \- mso_handle : The Media Selection Object Handle.
  \- p_component_info: includes:
     \- video_found: XTRUE if video found in SCI.
                     video pid and encoding are invalid if set to XFALSE:
     \- audio_found: XTRUE if audio found in SCI.
                     audio pid is invalid if set to XFALSE:
     \- pcr_found: XTRUE if PCR found in SCI.
                     PCR pid is invalid if set to XFALSE:
     \- video_pid: video pid
     \- audio_pid: audio pid
     \- pcr_pid: audio pid
     \- video_enc_type : could be one of those:
                                       SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO
                                       SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO
     \- audio_enc_type : any value guven by the SCI object.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetVideoAudioInfoFromSciObject");

    SYSTEM_STATUS         msm_devman_status = MSM_DEVICEMAN_STATUS_OK;
	//megha: below added for debugging purpose since there was a compilation error on XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR)
	MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS         sys_stat;
    SYSTEMOBJECT_TYPE     mso_type;
    uint32_t              num_child_objects;
    uint32_t              i;
    SYSTEMOBJECT_HANDLE   child_handle;
    SYSTEMOBJECT_TYPE     child_type;
    uint32_t              stream_type;


    /* init with defaults */
    if (p_component_info == NULL)
    {
	MS_ASSERT_ZERO("bad input -  p_component_info is NULL");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
//	XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }
    InitVideoAudioInfo(p_component_info);

    /* parse SCI obj */
    sys_stat = SYSTEMOBJECT_GetType(mso_handle, &mso_type);
    if ((!SYSTEM_STATUS_IS_OK(sys_stat)) ||
	(mso_type != SYSTEMOBJECT_TYPE_SCI))
    {
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
 	//XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

    sys_stat = SYSTEMOBJECT_GetNumChildObjects(mso_handle, &num_child_objects);

    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
 	//XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
    }

    /* note: if no child object, we will not return error.
       just video_found and audio_found = XFALSE */
    for (i = 0; i < num_child_objects; i++)
    {
	sys_stat = SYSTEMOBJECT_GetChildObjectHandle(mso_handle,
						     i,
						     &child_handle);

	if ((!SYSTEM_STATUS_IS_OK(sys_stat)) ||
	    (child_handle == 0))
	{
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    //XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
	}

	/* look for ESI child objects */
	sys_stat = SYSTEMOBJECT_GetType(child_handle, &child_type);

	if ((SYSTEM_STATUS_IS_OK(sys_stat)) &&
	    (child_type == SYSTEMOBJECT_TYPE_ESI))
	    {
		if (XTRUE == IsESIObjectCompliantWithESIArray(child_handle,p_esi_array,esi_array_length))
	{
	    /* get elementary stream type */
	    sys_stat = SYSTEMOBJECT_GetInteger(child_handle,
					       SYSTEMOBJECT_ESI_PROPID_I_TYPE,
					       &stream_type);


	    if (SYSTEM_STATUS_IS_OK(sys_stat))
	    {
		switch (stream_type)
		{
		    /* look for video MPEG2 or MPEG4. MPEG1 ignored. */
		    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO:
		    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO:

			/* found - save values */
                        p_component_info->video_found = XTRUE;
                        p_component_info->video_enc_type = stream_type;

			/* get pid */
			sys_stat = SYSTEMOBJECT_GetInteger(child_handle,
							   SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
                                                           &p_component_info->video_pid);
			if ((!SYSTEM_STATUS_IS_OK(sys_stat)) ||
                                (p_component_info->video_pid == SYSTEMOBJECT_ESI_ESTPID_INVALID))
			{
                            p_component_info->video_pid = ITEM_INVALID_PID;

				XERR_RAISE(ms_status, MS_STATUS_ERROR);
				//XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
			}
			break;

		    /* look for all available audio types */
		    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_AUDIO:
		    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AUDIO:
		    case SYSTEMOBJECT_ESI_STREAM_TYPE_AC3_AUDIO:
		    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_AUDIO:
                    case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AAC:
			/* found */
                        p_component_info->audio_found = XTRUE;
                        p_component_info->audio_enc_type = stream_type;

			/* get pid */
			sys_stat = SYSTEMOBJECT_GetInteger(child_handle,
							   SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
                                                           &p_component_info->audio_pid);
			if ((!SYSTEM_STATUS_IS_OK(sys_stat)) ||
                                (p_component_info->audio_pid == SYSTEMOBJECT_ESI_ESTPID_INVALID))
			{
                            p_component_info->audio_pid = ITEM_INVALID_PID;
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    //XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);
			}
			break;

		    default:
			break;
		}
	    }
	}
    }
    }


    /* extract PCR PID */
    p_component_info->pcr_found = XTRUE;
    if (SYSTEMOBJECT_STATUS_OK !=
            SYSTEMOBJECT_GetInteger(mso_handle,
                                    SYSTEMOBJECT_SCI_PROPID_I_PCRTPID,
                                    &p_component_info->pcr_pid))
    {
        p_component_info->pcr_found = XFALSE;
        p_component_info->pcr_pid = ITEM_INVALID_PID;
    }


XDEBUG_EXIT_POINT:
    if (msm_devman_status != MSM_DEVICEMAN_STATUS_OK)
    {
	InitVideoAudioInfo(p_component_info);
    }
    return msm_devman_status;
}

void MS_FUSION::TruncateSegmentedDownloadCB(_in_ ITEM             *p_item,
					    _in_ ITEM_ACTION_LIST *p_action_list,
					    _in_ ITEM_PARAMS      *p_out_params,
					    _in_ MS_STATUS         result)
{
    MS_MSG msg;

    msg.type = E_MS_MSG_TYPE_NFY_SEGMENTED_DOWNLOAD_TRUNCATE_DONE;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_item->GetXconnection();
    msg.u.nfy_segmeted_download_truncate_done.status = Convert2MSMDevicemanStatus(result);

    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


/*
 * @brief Recieves the device param, and prepare the chunk input accordingly if needed
 * (i.e. replay device in use, or call ITEM_DoActionList).
 *
 * @param[in] *p_user_data
 * @param[in] xconn
 * @param[in] *p_results
 * @param[in] num_results

 * @return none
 */
void MS_FUSION::HandlePrepareOpenChunkInputResolvedDevice_Playback(
    _in_ void                  *p_user_data,
    _in_ XCONNECTION            xconn,
    _in_ RESOLVE_DEVICE_RESULT *p_results,
    _in_ int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareOpenChunkInputResolvedDevice_Playback");
#ifdef ENABLE_DYNAMIC
    SPLICER              *p_splicer = (SPLICER*)p_user_data;
#else
    ITEM                *p_item        = (ITEM*)p_user_data;
#endif
    ITEM *p_other_item;
    ITEM_ACTION_LIST   action_list;
    MS_STATUS  ms_status = MS_STATUS_OK;

    memset(&action_list, 0, sizeof(action_list));

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_CHUNK_INPUT));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_CHUNK_INPUT))
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(ms_status, p_results[0].resolve_status);
    }

    XDEBUG_TRACE1_1("Resolved demux chunk input is %s",
		    p_results[0].dev_path);

    p_other_item = ITEM_MGR::GetItemByChunkInputName(p_results[0].dev_path);

    if (p_other_item == NULL)
    {
	XDEBUG_TRACE1_0("There is no other item using this chunk input, can perform the action list");
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY;
#ifdef ENABLE_DYNAMIC
	p_splicer->ItemDoActionList(xconn,
                                &action_list,
				                NULL,
				                SplicerConnectionPreparedOpenedChunkInput);
#else
	p_item->DoActionList(
            &action_list,
            NULL,
            ConnectionPreparedOpenedChunkInput);
#endif
    }
    else
    {
	XDEBUG_TRACE1_1("There is another connection (%d) using this chunk input, reply device in use", p_other_item->GetXconnection());
	SendActivityResponseNfy(
	    xconn,
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	    Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during prepare. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	SendActivityResponseNfy(
	    xconn,
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	    Convert2MSMDevicemanStatus(ms_status));
    }

}

#ifdef ENABLE_DYNAMIC

void MS_FUSION::SetMSMSpliceEventMessage(MSM_SPLICER_EVENT_MESSAGE *p_splice_event_message, MCM_MEDIACONN_HANDLE h_media_connection, const MS_MSG_NFY_SPLICER_EVENT_NOTIFY *p_nfy_splicer_event)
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
	case MSM_SPLICER_EVENT_START_DISPLAYING_ASSET:
	    p_splice_event_message->u.start_displaying_asset_params.current_asset.displayed_playlist_entry_id = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
	    p_splice_event_message->u.start_displaying_asset_params.current_asset.media_connection            = p_nfy_splicer_event->cur_media_connection ;
	    p_splice_event_message->u.start_displaying_asset_params.current_asset.position_in_entry           = p_nfy_splicer_event->position_in_cur_entry ;
	    break;
	case MSM_SPLICER_EVENT_STOP_DISPLAYING_ASSET:
	    p_splice_event_message->u.stop_displaying_asset_params.current_asset.displayed_playlist_entry_id = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
	    p_splice_event_message->u.stop_displaying_asset_params.current_asset.media_connection            = p_nfy_splicer_event->cur_media_connection ;
	    p_splice_event_message->u.stop_displaying_asset_params.current_asset.position_in_entry           = p_nfy_splicer_event->position_in_cur_entry ;
	    break ;
	case MSM_SPLICER_EVENT_SET_POSITION:
	    p_splice_event_message->u.set_position_params.current_asset.displayed_playlist_entry_id = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
	    p_splice_event_message->u.set_position_params.current_asset.media_connection            = p_nfy_splicer_event->cur_media_connection ;
	    p_splice_event_message->u.set_position_params.current_asset.position_in_entry           = p_nfy_splicer_event->position_in_cur_entry ;

	    p_splice_event_message->u.set_position_params.previous_asset.displayed_playlist_entry_id = p_nfy_splicer_event->previous_displayed_play_list_entry_id ;
	    p_splice_event_message->u.set_position_params.previous_asset.media_connection            = p_nfy_splicer_event->previous_media_connection ;
	    p_splice_event_message->u.set_position_params.previous_asset.position_in_entry           = p_nfy_splicer_event->position_in_prev_entry ;
	    break ;
	case MSM_SPLICER_EVENT_SPLICE:
	    p_splice_event_message->u.splice_params.current_asset.displayed_playlist_entry_id  = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
	    p_splice_event_message->u.splice_params.current_asset.media_connection             = p_nfy_splicer_event->cur_media_connection ;
	    p_splice_event_message->u.splice_params.current_asset.position_in_entry            = p_nfy_splicer_event->position_in_cur_entry ;

	    p_splice_event_message->u.splice_params.previous_asset.displayed_playlist_entry_id = p_nfy_splicer_event->previous_displayed_play_list_entry_id ;
	    p_splice_event_message->u.splice_params.previous_asset.media_connection            = p_nfy_splicer_event->previous_media_connection ;
	    p_splice_event_message->u.splice_params.previous_asset.position_in_entry           = p_nfy_splicer_event->position_in_prev_entry ;
	    break ;
	case MSM_SPLICER_EVENT_MISSED:
	    p_splice_event_message->u.missed_params.current_asset.displayed_playlist_entry_id  = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
	    p_splice_event_message->u.missed_params.current_asset.media_connection             = p_nfy_splicer_event->cur_media_connection ;
	    p_splice_event_message->u.missed_params.current_asset.position_in_entry            = p_nfy_splicer_event->position_in_cur_entry ;

	    p_splice_event_message->u.missed_params.previous_asset.displayed_playlist_entry_id = p_nfy_splicer_event->previous_displayed_play_list_entry_id ;
	    p_splice_event_message->u.missed_params.previous_asset.media_connection            = p_nfy_splicer_event->previous_media_connection ;
	    p_splice_event_message->u.missed_params.previous_asset.position_in_entry           = p_nfy_splicer_event->position_in_prev_entry ;
	    break ;
	case MSM_SPLICER_EVENT_SPEED_CHANGE:
	    p_splice_event_message->u.speed_change_params.current_asset.displayed_playlist_entry_id  = p_nfy_splicer_event->cur_displayed_playlist_entry_id ;
	    p_splice_event_message->u.speed_change_params.current_asset.media_connection             = p_nfy_splicer_event->cur_media_connection ;
	    p_splice_event_message->u.speed_change_params.current_asset.position_in_entry            = p_nfy_splicer_event->position_in_cur_entry ;

	    p_splice_event_message->u.speed_change_params.new_speed = p_nfy_splicer_event->speed;
	    break ;
	case MSM_SPLICER_EVENT_TOO_LATE:
	    p_splice_event_message->u.too_late_params.too_late_switch_point_def_id.to_playlist_entry_id   = p_nfy_splicer_event->to_playlist_entry_id_too_late;
	    p_splice_event_message->u.too_late_params.too_late_switch_point_def_id.from_playlist_entry_id = p_nfy_splicer_event->from_playlist_entry_id_too_late;
	    break ;
	case MSM_SPLICER_EVENT_TOO_CLOSE_TO_LIVE:
	    break ;
	case MSM_SPLICER_EVENT_INVALID:
	case MSM_SPLICER_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid Event Type");
	    break;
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
void MS_FUSION::SplicerSpeedSet(
		 _in_ SPLICER			*p_this,
		 _in_ XCONNECTION        xcon,
		 _in_ ITEM_ACTION_LIST	*p_action_list,
		 _in_ ITEM_PARAMS		*p_out_params,
		 _in_ MS_STATUS			result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerSpeedSet");

    MS_MSG msg;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_SPEED;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) xcon;
    msg.u.nfy_speed.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
    msg.u.nfy_speed.status = Convert2MSMSpStatus(result);
    msg.u.nfy_speed.speed = p_out_params->speed;
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::SplicerSpeedRetrieved(
	   _in_ SPLICER			*p_this,
	   _in_ XCONNECTION        xcon,
	   _in_ ITEM_ACTION_LIST	*p_action_list,
	   _in_ ITEM_PARAMS		*p_out_params,
	   _in_ MS_STATUS			result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerSpeedRetrieved");

    MS_MSG msg;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_SPEED;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) xcon;
    msg.u.nfy_speed.nfy_reason = MSM_SP_NFY_REASON_QUERY;
    msg.u.nfy_speed.status = Convert2MSMSpStatus(result);
    msg.u.nfy_speed.speed = p_out_params->speed;
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


void MS_FUSION::HandleSpliceEventNotificationCallback(SPLICER_EVENT_NOTIFICATION_PARAMETERS * p_notification_params)
{
    MS_MSG msg;

    msg.type = E_MS_MSG_TYPE_NFY_SPLICER_EVENT_NOTIFY ;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) p_notification_params->main_asset_media_connection;
    SYSTEMTIME_GetTimeMillis(&msg.u.nfy_splicer_event.systemtime, &msg.u.nfy_splicer_event.milliseconds);
    msg.u.nfy_splicer_event.event_type = Convert2MSMSplicerEventType(p_notification_params->event_type);

    msg.u.nfy_splicer_event.cur_displayed_playlist_entry_id = p_notification_params->cur_displayed_playlist_entry_id;
    msg.u.nfy_splicer_event.cur_media_connection = p_notification_params->cur_media_connection;
    XI64_to_xint64_t(&p_notification_params->position_in_cur_entry, &msg.u.nfy_splicer_event.position_in_cur_entry);

    msg.u.nfy_splicer_event.previous_displayed_play_list_entry_id = p_notification_params->previous_displayed_play_list_entry_id;
    msg.u.nfy_splicer_event.previous_media_connection = p_notification_params->previous_media_connection;
    XI64_to_xint64_t(&p_notification_params->position_in_prev_entry, &msg.u.nfy_splicer_event.position_in_prev_entry);

    msg.u.nfy_splicer_event.status = Convert2MSMSplicerStatus(p_notification_params->event_status);
    msg.u.nfy_splicer_event.speed = p_notification_params->speed;

    msg.u.nfy_splicer_event.from_playlist_entry_id_too_late = p_notification_params->from_playlist_entry_id_too_late;
    msg.u.nfy_splicer_event.to_playlist_entry_id_too_late   = p_notification_params->to_playlist_entry_id_too_late;

    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

void MS_FUSION::HandleCloseDynamic(MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCloseDynamic");
    ITEM *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    MS_XCON_TYPE xcon_type;
    xcon_type = p_item->GetXconType();
    SYSTEMOBJECT_HANDLE   sci_mso_handle ;
    SYSTEM_STATUS sys_stat;
    if ((MS_XCON_TYPE_LOCAL_PLAYBACK == xcon_type)||
	(MS_XCON_TYPE_LOCAL_LIVE == xcon_type))
    {
	SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);
	if (p_splicer == NULL)
	{
	    MS_ASSERT_ZERO("splicer with that xcon does not exist");
	}
	else
	{
	    XBOOL is_main_asset;
	    is_main_asset = p_splicer->IsMainAsset(h_media_connection);
	    if (XTRUE == is_main_asset)
	    {
		if (MS_XCON_TYPE_LOCAL_LIVE == xcon_type)
		{
		    ITEM_ACTION_LIST action_list ;

		    action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE ;
		    action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE ;

		    p_splicer->ItemUndoActionList(
			h_media_connection,
			&action_list,
			StopRunLiveCallback);
		}
		    else
		    {
				FCP_DeleteConnection(h_media_connection);
			}

		    if (p_splicer->Destruct(h_media_connection) != MS_STATUS_OK)
		    {
			MS_ASSERT_ZERO("failed to destruct splicer");
		    }
		    if (SPLICER_MGR::DeleteSplicer(p_splicer) != MS_STATUS_OK)
		    {
			MS_ASSERT_ZERO("failed to delete splicer");
		    }
		}
	    else
	    {
		sys_stat = FCP_GetMSOHandle(h_media_connection, &sci_mso_handle);
		if (!SYSTEM_STATUS_IS_OK(sys_stat))
		{
		    MS_ASSERT_ZERO("Could not find MSO (SCI) handle to delete!")
			}
		else
		{
		    SYSTEMOBJECT_Delete(sci_mso_handle);
		}

		/*not Main asset just remove item form splicer*/
		p_splicer->RemoveItem(h_media_connection);
		FCP_DeleteConnection(h_media_connection);
	    }
	}
    }
    else
    {
	p_item->ITEM::~ITEM();

	if (ITEM_MGR::DeleteItem(p_item) != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("failed to delete item");
	}
    }
}
void MS_FUSION::HandleSwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon,
				     MSM_SPLICER_SWITCH_DEFINITION *p_switch_point_def)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSwitchPointDef");
	MS_STATUS		   ms_status;
	SPLICER			  *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_mcon);
	SPLICER_SWITCH_POINT_DEFINITION	splicer_switch_def;

	if (NULL == p_splicer)
	{
		MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	}

	/*copy the switch definition from MSM switch def to SPLICER switch def*/
	CopyMsmSwichDefToSplicerSwitchDef(p_switch_point_def, &splicer_switch_def);

	p_splicer->SwitchPointDef(&splicer_switch_def);
XDEBUG_EXIT_POINT:
	return;
}
void MS_FUSION::HandleCancelSwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon,
				     	                   uint32_t from_playlist_entry_id,
					                       uint32_t to_playlist_entry_id)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCancelSwitchPointDef");
    MS_STATUS   ms_status;
	SPLICER	    *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_mcon);

    if (NULL == p_splicer)
    {
	    MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
	    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
    p_splicer->CancelSwitchPointDef(from_playlist_entry_id,
				    to_playlist_entry_id);
XDEBUG_EXIT_POINT:
    return;
}

void MS_FUSION::HandleHalt(MCM_MEDIACONN_HANDLE main_asset_mcon,
			               MSM_SPLICER_HALT_CALLBACK halt_callback,
			               ITEM_PARAMS *p_params,
			               const void *p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleHalt");
    MS_STATUS         ms_status;
	SPLICER	         *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_mcon);
    ITEM_ACTION_LIST action_list;


    if (NULL == p_splicer)
    {
	    MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
	    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
    FCP_SetHaltListener(main_asset_mcon, halt_callback);
    FCP_SetHaltPrivateData(main_asset_mcon,p_private_data);

    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY |
	(uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO |
	(uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO ;

    p_splicer->ItemUndoActionList(main_asset_mcon, &action_list, SplicerConnectionHalted);

XDEBUG_EXIT_POINT:
    return;
}

void MS_FUSION::HandleResume(MCM_MEDIACONN_HANDLE main_asset_mcon,
                             ITEM_PARAMS *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResume");
    MS_STATUS         ms_status;
    SPLICER	     *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_mcon);

    if (NULL == p_splicer)
    {
        MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    p_splicer->ItemGetParams(main_asset_mcon,
                             SplicerHandleResumeWithItemParams);

XDEBUG_EXIT_POINT:
    return;
}

void MS_FUSION::HandleSubstitutionReset(MCM_MEDIACONN_HANDLE main_asset_mcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSubstitutionReset");
    SPLICER			  *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_mcon);
    MS_STATUS                 ms_status ;

    if (NULL == p_splicer)
    {
        MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
        XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    p_splicer->SubstitutionReset();

XDEBUG_EXIT_POINT:
	return;
}

void MS_FUSION::HandleIsSwitchPointDefTooLate(MCM_MEDIACONN_HANDLE             main_asset_mcon,
					      uint32_t                         from_playlist_entry_id,
					      uint32_t                         to_playlist_entry_id,
					      MSM_SHREC_POSITION_MSEC          shrec_msec_position,
					      MSM_SHREC_POSITION_PACKET_NUM    shrec_packet_number,
					      MSM_SPLICER_IS_TOO_LATE_CALLBACK callback)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleIsSwitchPointDefTooLate");
	XI64                      shrec_msec_position_XI64;
	XI64                      shrec_packet_number_XI64;
	SPLICER			  *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_mcon);
	MS_STATUS                 ms_status ;
	/* item is used here just for assert purposes */
	ITEM                      *p_item    = ITEM_MGR::GetItemByXcon(main_asset_mcon);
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
	xint64_t_to_XI64(&shrec_msec_position, &shrec_msec_position_XI64);
	xint64_t_to_XI64(&shrec_packet_number, &shrec_packet_number_XI64);
	FCP_SetIsSwitchDefTooLateListener(main_asset_mcon, callback);
	p_splicer->IsSwitchPointDefTooLate(from_playlist_entry_id,
					   to_playlist_entry_id,
					   shrec_msec_position_XI64,
					   shrec_packet_number_XI64,
					   IsSwitchPointDefTooLate);
XDEBUG_EXIT_POINT:
	return;

}

void MS_FUSION::HandleSetStartLiveInSubstParams(MCM_MEDIACONN_HANDLE     main_asset_mcon,
						uint32_t                 starting_subst_entry_id,
						XBOOL                    is_start_subst_offset_valid,
						XI64                     shrec_msec_position)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetStartLiveInSubstParams");
	SPLICER			  *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_mcon);
	MS_STATUS                 ms_status ;
	/* item is used here just for assert purposes */
	ITEM                      *p_item    = ITEM_MGR::GetItemByXcon(main_asset_mcon);

	XDEBUG_TRACE1_5("main_asset_mcon=%d,starting_subst_entry_id=%d, is_start_subst_offset_valid=%d, shrec_msec_position=(%ld,%lu)",
			main_asset_mcon,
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

void MS_FUSION::IsSwitchPointDefTooLate(XCONNECTION main_asset_mcon,
					uint32_t   from_playlist_entry_id,
					uint32_t   to_playlist_entry_id,
					MS_STATUS  status,
					int32_t    speed,
					XBOOL      is_valid)
{
    MSM_SPLICER_IS_TOO_LATE_CALLBACK is_too_late_callback;
    MS_MSG msg;

    FCP_GetIsSwitchDefTooLateListener(main_asset_mcon, &is_too_late_callback);

    msg.type = E_MS_MSG_TYPE_NFY_IS_SWITCH_POINT_DEF_TOO_LATE;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) main_asset_mcon;
    msg.u.nfy_is_switch_point_def_too_late.from_playlist_entry_id_too_late = from_playlist_entry_id;
    msg.u.nfy_is_switch_point_def_too_late.to_playlist_entry_id_too_late   = to_playlist_entry_id;
    msg.u.nfy_is_switch_point_def_too_late.is_valid                        = is_valid;
    msg.u.nfy_is_switch_point_def_too_late.speed                           = speed;
    msg.u.nfy_is_switch_point_def_too_late.callback                        = is_too_late_callback;
    msg.u.nfy_is_switch_point_def_too_late.status                          = Convert2MSMSplicerStatus(status);

    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


 void MS_FUSION::HandleOpenDynamic(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MCM_MEDIACONN_HANDLE h_replace_mcon,
    MCM_MEDIACONN_TYPE mc_type,
    MS_CONNECTION_ENCRYPTION_TYPE  encryption_type,
    ITEM_PARAMS *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenDynamic");
    MS_STATUS ms_status = MS_STATUS_OK ;
    SPLICER *p_splicer;/* there is no need to get splicer by item since
			  if there is no item for this xcon there is no splicer with this xcon*/
    ITEM_ACTION_LIST     action_list ; /* the action list is needed in case that we want to start the live */
    ITEM_PARAMS   item_params_live ;

    if(MCM_MEDIACONN_TYPE_SUBSTITUTION != mc_type)
    {
	ms_status = SPLICER_MGR::NewSplicer(&p_splicer);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    else
    {
	p_splicer = SPLICER_MGR::GetSplicerByXcon(h_replace_mcon);

	if (NULL == p_splicer)
	{
	    MS_ASSERT_ZERO("splicer with that playback xcon does not exist");
	    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	}
    }
    if (MCM_MEDIACONN_TYPE_PLAYBACK == mc_type)
    {
	    FCP_AddConnection(h_media_connection);

	new(p_splicer) SPLICER(h_media_connection,
			       MS_XCON_TYPE_LOCAL_PLAYBACK,
			       encryption_type,
			       p_params,
			       SplicerEventCallback,
			       HandleSpliceEventNotificationCallback);
    }
    if (MCM_MEDIACONN_TYPE_SUBSTITUTION == mc_type)
    {
	    /* Create a fusion connection parameters container,
	              currently needed only for substitution.
	    */
	    FCP_AddConnection(h_media_connection);
	    ms_status = p_splicer->AddItem(
		h_media_connection,
		encryption_type,
		p_params,
		SplicerEventCallback);
    }
    if (MCM_MEDIACONN_TYPE_LIVEVIEWING == mc_type)
    {
	new(p_splicer) SPLICER(	h_media_connection,
				MS_XCON_TYPE_LOCAL_LIVE,
				encryption_type,
				p_params,
				SplicerLiveEventCallback,
				HandleSpliceEventNotificationCallback);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE ;
	    action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE ;

	    item_params_live.params_bit_mask = 0 ;

	    p_splicer->ItemDoActionList(
		h_media_connection,
		&action_list,
		&item_params_live,
		StartRunLiveCallback);
    }

XDEBUG_EXIT_POINT:

    if (ms_status != MS_STATUS_OK)
    {
	/*
	  @todo MS has no way of reporting errors in Open, as open in
	  fusion is a synchronous call, that should return a value immediately.
	  2 options:
	  take a synchronization semaphore to make MS_DEVICEAN_Open()
	  synchronous, or fail the first activity.
	  Anyway, this is not part of WP85 (PVR exceptions).
	*/
	SendActivityResponseNfy(
	    h_media_connection,
	    MCM_MEDIACONN_ACTIVITY_TYPE_BASE,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(ms_status));
    }
}

 void MS_FUSION::CopyMsmSwichDefToSplicerSwitchDef(const MSM_SPLICER_SWITCH_DEFINITION *p_msm_switch_def,
						   SPLICER_SWITCH_POINT_DEFINITION	 *p_splicer_switch_def)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CopyMsmSwichDefToSplicerSwitchDef");

	p_splicer_switch_def->from_xcon = p_msm_switch_def->from_mcon;
	p_splicer_switch_def->to_xcon = p_msm_switch_def->to_mcon;
	p_splicer_switch_def->from_playlist_entry_id = p_msm_switch_def->from_playlist_entry_id;
	p_splicer_switch_def->to_playlist_entry_id = p_msm_switch_def->to_playlist_entry_id;

    MS_ASSERT(p_msm_switch_def->from_transition_point.data_type_bitmask & MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS);
	CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->from_transition_point),
						      &(p_splicer_switch_def->from_transition_point));

    MS_ASSERT(p_msm_switch_def->to_transition_point.data_type_bitmask & MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS);
	CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->to_transition_point),
						      &(p_splicer_switch_def->to_transition_point));

    MS_ASSERT(p_msm_switch_def->main_transition_point.data_type_bitmask & MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS);
	CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->main_transition_point),
						      &(p_splicer_switch_def->main_transition_point));

    CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->to_asset_estimated_end_transition_point),
						  &(p_splicer_switch_def->to_asset_estimated_end_transition_point));

    CopyMsmTrasitionPointToSplicerTransitionPoint(&(p_msm_switch_def->from_asset_estimated_start_transition_point),
						  &(p_splicer_switch_def->from_asset_estimated_start_transition_point));

	return;
}
 void MS_FUSION::CopyMsmTrasitionPointToSplicerTransitionPoint(
							const MSM_SPLICER_TRANSITION_POINT_DEFINITION *p_msm_trans_point,
							SPLICER_TRANSITION_POINT_DEFINITION	*p_splicer_trans_point)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("CopyMsmTrasitionPointToSplicerTransitionPoint");

	XDEBUG_TRACE3_0("in");

	p_splicer_trans_point->data_type_bitmask = SPLICER_TRANSITION_POINT_DATA_TYPE_INVALID;

	/* make sure we have PTS as is any switch def should be a PTS*/
	if (p_msm_trans_point->data_type_bitmask & MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS)
	{
	    p_splicer_trans_point->data_type_bitmask |= (uint32_t) SPLICER_TRANSITION_POINT_DATA_TYPE_PTS;
	    xint64_t_to_XI64(&(p_msm_trans_point->pts), &(p_splicer_trans_point->pts));
	}
	if (p_msm_trans_point->data_type_bitmask & MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_PACKET_NUMBER)
	{
	    p_splicer_trans_point->data_type_bitmask |= (uint32_t) SPLICER_TRANSITION_POINT_DATA_TYPE_PACKET_NUMBER;
	    xint64_t_to_XI64(&(p_msm_trans_point->shrec_packet_number), &(p_splicer_trans_point->packet_number));
	}
	if (p_msm_trans_point->data_type_bitmask & MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_SHREC_TIME_OFFSET)
	{
	    p_splicer_trans_point->data_type_bitmask |= (uint32_t) SPLICER_TRANSITION_POINT_DATA_TYPE_TIME;
	    xint64_t_to_XI64(&(p_msm_trans_point->shrec_msec_position), &(p_splicer_trans_point->pos_time));
	}

	p_splicer_trans_point->is_estimated_packet_time = XFALSE ;

	if (p_msm_trans_point->data_type_bitmask & MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_IS_ESTIMATED_PACKET_TIME)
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


	return;
}

 XBOOL MS_FUSION::IsSubstitutionMCon(_in_ MCM_MEDIACONN_HANDLE h_media_connection)
{
    XBOOL ret_val = XTRUE ;
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(h_media_connection);
    if (NULL == p_splicer)
    {
	ret_val = XFALSE ;
    }
    else
    {
	if (XTRUE == p_splicer->IsMainAsset(h_media_connection))
	{
	    ret_val = XFALSE ;
	}
    }
    return ret_val ;
}

/**
 * @brief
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
 void MS_FUSION::SplicerPositionSetBeforeRunningConnection(
    _in_ SPLICER            *p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ ITEM_PARAMS        *p_out_params,
    _in_ MS_STATUS          result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PositionSetBeforeRunningConnection");

    /* validate position set - can be by time or by packet */
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);

    /* already set the position, remove the position flags */
    ClearPositionFlags();

    if (result == MS_STATUS_OK)
    {
        p_splicer->ItemGetParams(xcon,
				 SplicerHandleRunWithItemParams);
    }
    else
    {
	/* otherwise, report the error */
	SendActivityResponseNfy(
	    (MCM_MEDIACONN_HANDLE)xcon,
	    MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(result));
    }

    return;
}


/**
 * @brief
 * @param p_item
 * @param p_params
 * @param result
 *
 * @sa
 */
 void MS_FUSION::SplicerHandleResumeWithItemParams(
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


/**
 * @brief
 * @param p_item
 * @param p_params
 * @param result
 *
 * @sa
 */
 void MS_FUSION::SplicerHandleRunWithItemParams(
    _in_ SPLICER*p_splicer,
    _in_ XCONNECTION   xcon,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunWithItemParams");

    ITEM_ACTION_LIST  action_list;

    PrepareRunPlaybackActionListByItemParams(&action_list,p_params);

    p_splicer->ItemDoActionList(xcon, &action_list, NULL, SplicerConnectionRunning);
}

/**
 * @brief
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
 void MS_FUSION::SplicerGetPositionDoneB4StoppingPlayback(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION        xcon,
	_in_ ITEM_ACTION_LIST	*p_action_list,
	_in_ ITEM_PARAMS		*p_out_params,
	_in_ MS_STATUS			result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerGetPositionDoneB4StoppingPlayback");

    ITEM_ACTION_LIST action_list;

    MS_ASSERT(result == MS_STATUS_OK);
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);

    XDEBUG_TRACE1_2("Displayed Position before stopping playback is [%ld,%lu]",
		    MSUTILS::XI64Hi(&p_out_params->pos.time_pos),
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));

    /* Save current position and continue to stop the item */
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    /* this global data will be used if audio PID changes before running
       the connection again */
    PlayIsStoppedAndPositionSaved = XTRUE;
    CurrentDisplayPosition64 = p_out_params->pos.time_pos;

    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY |
	(uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO |
	(uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO ;

    p_splicer->ItemUndoActionList(xcon, &action_list, SplicerConnectionStopped);
}
/**
 * @brief Recieves the params, and starts the buffering accordingly
 * (i.e. with or without video and audio actions).
 *
 * @param[in] p_item
 * @param[in] p_params
 * @param[in] result
 * @return none
 */
 void MS_FUSION::SplicerHandlePrepareBufferStreamWithItemParams(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION	   xcon,
	_in_ ITEM_PARAMS      *p_params,
	_in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerHandlePrepareBufferStreamWithItemParams");

    ITEM_ACTION_LIST  action_list;
    ITEM             *p_item    = ITEM_MGR::GetItemByXcon(xcon);

    if (NULL == p_item)
    {
	MS_ASSERT_ZERO("item with that playback xcon does not exist");
    }

    memset(&action_list, 0, sizeof(action_list));


    XDEBUG_TRACE1_5("result=%d, got params: %s, %s, video_added=%s, audio_added=%s",
		    result,
		    XBOOL_TO_STRING(XBOOLIFY(p_params->params_bit_mask &
					     (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED)),
		    XBOOL_TO_STRING(XBOOLIFY(p_params->params_bit_mask &
					     (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED)),
		    XBOOL_TO_STRING(p_params->is_video_added),
		    XBOOL_TO_STRING(p_params->is_audio_added));

    /* start buffering -  relevant actions: */
    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    action_list.actions_bit_map = (uint32_t) E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
        (uint32_t)E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
	(uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING;

    if (p_item->GetConnectionEncryptionType() == MS_CONNECTION_ENCRYPTION_TYPE_DRM)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_DRM_BUFFERS  ;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	p_params->is_video_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
    }

    if (XBOOLIFY(p_params->params_bit_mask &
		 (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	p_params->is_audio_added)
    {
	action_list.actions_bit_map |=
	    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
    }

    p_splicer->ItemDoActionList(xcon,
			     &action_list,
			     NULL,
			     SplicerConnectionPreparedBufferStream);
}
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
 void MS_FUSION::SplicerConnectionPreparedOpenMDI(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION        xcon,
	_in_ ITEM_ACTION_LIST	*p_action_list,
	_in_ ITEM_PARAMS		*p_out_params,
	_in_ MS_STATUS			result)
{

    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_INDEX_FILES,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
 void MS_FUSION::SplicerConnectionPreparedOpenedDRMDevices(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION        xcon,
	_in_ ITEM_ACTION_LIST	*p_action_list,
	_in_ ITEM_PARAMS		*p_out_params,
	_in_ MS_STATUS			result)
{

    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
 void MS_FUSION::SplicerConnectionPreparedOpenedChunkInput(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION        xcon,
	_in_ ITEM_ACTION_LIST	*p_action_list,
	_in_ ITEM_PARAMS		*p_out_params,
	_in_ MS_STATUS			result)
{
	SendActivityResponseNfy(
					xcon,
					MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
					MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
					Convert2MSMDevicemanStatus(result));
}
/**
 * @brief
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
 void MS_FUSION::SplicerConnectionPreparedBufferStream(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION	   xcon,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ ITEM_PARAMS      *p_params,
	_in_ MS_STATUS         result)
{

    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	MSM_MC_ACT_BUFFER_STREAM,
	Convert2MSMDevicemanStatus(result));
}
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
 void MS_FUSION::SplicerConnectionRunning(
		  _in_ SPLICER			*p_this,
		  _in_ XCONNECTION        xcon,
		  _in_ ITEM_ACTION_LIST	*p_action_list,
		  _in_ ITEM_PARAMS		*p_out_params,
		  _in_ MS_STATUS			result)
{
    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	MSM_MC_ACT_UNDEF,
	Convert2MSMDevicemanStatus(result));
}
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
 void MS_FUSION::SplicerConnectionStopped(
		  _in_ SPLICER			*p_this,
		  _in_ XCONNECTION	   xcon,
		  _in_ ITEM_ACTION_LIST *p_action_list,
		  _in_ MS_STATUS         result)
{
    /* report the appropriate status */
    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
	MSM_MC_ACT_UNDEF,
	Convert2MSMDevicemanStatus(result));
}
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
 void MS_FUSION::SplicerConnectionFreedBufferStream(
	_in_ SPLICER		  *p_splicer,
	_in_ XCONNECTION	   xcon,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_BUFFER_STREAM,
	Convert2MSMDevicemanStatus(result));
}
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
 void MS_FUSION::SplicerConnectionFreedClosedChunkInput(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION	   xcon,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,
	Convert2MSMDevicemanStatus(result));
}
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
 void MS_FUSION::SplicerConnectionFreedOpenMDI(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION	   xcon,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_INDEX_FILES,
	Convert2MSMDevicemanStatus(result));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_FUSION::SplicerConnectionFreedClosedDRMDevices(
	_in_ SPLICER			*p_splicer,
	_in_ XCONNECTION	   xcon,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ MS_STATUS         result)
{
    SendActivityResponseNfy(
	xcon,
	MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
	MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,
	Convert2MSMDevicemanStatus(result));
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
 void MS_FUSION::SplicerPositionSet(
	 _in_ SPLICER			*p_this,
	 _in_ XCONNECTION        xcon,
	 _in_ ITEM_ACTION_LIST	*p_action_list,
	 _in_ ITEM_PARAMS		*p_out_params,
	 _in_ MS_STATUS			result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerPositionSet");

    MS_MSG msg;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_POSITION;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) xcon;
    msg.u.nfy_position.nfy_reason = MSM_SP_NFY_REASON_UPDATE;
    msg.u.nfy_position.status = Convert2MSMSpStatus(result);
    XI64_to_xint64_t(&p_out_params->pos.time_pos, &msg.u.nfy_position.position_in_milli);
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
 void MS_FUSION::SplicerPositionRetrieved(
		  _in_ SPLICER			*p_this,
		  _in_ XCONNECTION        xcon,
		  _in_ ITEM_ACTION_LIST	*p_action_list,
		  _in_ ITEM_PARAMS		*p_out_params,
		  _in_ MS_STATUS			result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerPositionRetrieved");

    MS_MSG msg;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_POSITION;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) xcon;
    msg.u.nfy_position.nfy_reason = MSM_SP_NFY_REASON_QUERY;
    msg.u.nfy_position.status = Convert2MSMSpStatus(result);
    XI64_to_xint64_t(&p_out_params->pos.time_pos, &msg.u.nfy_position.position_in_milli);
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/**
 * @brief Callback for handling Splicer Item events
 * @param p_this splicer which the event that raise the event belongs to
 * @param p_item item on which the event has occurred
 * @param xcon   the item xcon
 * @param p_event the event which occurred
 */
 void MS_FUSION::SplicerEventCallback(
		  _in_ SPLICER *p_this,
		  _in_ ITEM *p_item,
		  _in_ XCONNECTION xcon,
		  _in_ ITEM_EVENT *p_event)
{
    ITEM* p_item_for_event = ITEM_MGR::GetItemByXcon(xcon);
    ItemEventCallback(p_item_for_event, p_event);
}

/**
 * @brief Callback for handling connection halted action list
 * @param p_this splicer which the event that raise the event belongs to
 * @param p_item item on which the event has occurred
 * @param xcon   the item xcon
 * @param p_event the event which occurred
 */
void MS_FUSION::SplicerConnectionHalted(
	_in_ SPLICER		  *p_splicer,
	_in_ XCONNECTION	   xcon,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ MS_STATUS         result)
{
    void * p_private_data;
    MS_MSG msg;
    MSM_SPLICER_HALT_CALLBACK halt_cb ;
    FCP_GetHaltListener(xcon, &halt_cb);
    FCP_GetHaltPrivateData(xcon, &p_private_data);

    /* send the response */
    msg.type = E_MS_MSG_TYPE_NFY_HALTED;
    msg.h_media_connection = (MCM_MEDIACONN_HANDLE) xcon;
    msg.u.nfy_halted.halt_callback = halt_cb;
    msg.u.nfy_halted.p_private_data = p_private_data;
    msg.u.nfy_halted.status = Convert2MSMSplicerStatus(result);
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}
/**
 * @brief Callback for handling connection resumed action list
 * @param p_this splicer which the event that raise the event belongs to
 * @param p_item item on which the event has occurred
 * @param xcon   the item xcon
 * @param p_event the event which occurred
 */

void MS_FUSION::SplicerConnectionResumed(
    _in_ SPLICER			*p_this,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerConnectionResumed");
    XDEBUG_TRACE1_1("xcon=%d",xcon);
}

/**
 * @brief Callback for handling Splicer Item events, for splicer where
 * its main asset is local live
 * @param p_this splicer which the event that raise the event belongs to
 * @param p_item item on which the event has occurred
 * @param xcon   the item xcon
 * @param p_event the event which occurred
 */
 void MS_FUSION::SplicerLiveEventCallback(
		  _in_ SPLICER *p_this,
		  _in_ ITEM *p_item,
		  _in_ XCONNECTION xcon,
		  _in_ ITEM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerLiveEventCallback");
    XDEBUG_TRACE1_1("xcon=%d",xcon);
}


/**
 * @brief The do action list run live callback
 * @param p_this splicer which the event that raise the event belongs to
 * @param xcon   the item xcon
 * @param p_action_list the action list to perform.
 * @param p_out_params the item parameters.
 * @param result the result of the action list execution
 */

 void MS_FUSION::StartRunLiveCallback(
    _in_ SPLICER			*p_this,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartRunLiveCallback");
    XDEBUG_TRACE1_1("xcon=%d",xcon);
}


/**
 * @brief The undo do action list run live callback
 * @param p_this splicer which the event that raise the event belongs to
 * @param xcon   the item xcon
 * @param p_action_list the action list to perform.
 * @param result the result of the action list execution
 */

 void MS_FUSION::StopRunLiveCallback(
    _in_ SPLICER			*p_this,
    _in_ XCONNECTION	   xcon,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopRunLiveCallback");
    XDEBUG_TRACE1_1("xcon=%d",xcon);
}

MSM_SPLICER_EVENT MS_FUSION::Convert2MSMSplicerEventType(MS_SPLICER_EVENT splicer_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Convert2MSMSplicerEventType");
    MSM_SPLICER_EVENT ret_event = MSM_SPLICER_EVENT_INVALID ;
    switch (splicer_event)
    {
	case MS_SPLICER_EVENT_START_DISPLAYING_ASSET:
	    ret_event = MSM_SPLICER_EVENT_START_DISPLAYING_ASSET;
	    break ;
	case MS_SPLICER_EVENT_STOP_DISPLAYING_ASSET:
	    ret_event = MSM_SPLICER_EVENT_STOP_DISPLAYING_ASSET;
	    break ;
	case MS_SPLICER_EVENT_SET_POSITION:
	    ret_event = MSM_SPLICER_EVENT_SET_POSITION;
	    break ;
	case MS_SPLICER_EVENT_SPLICE:
	    ret_event = MSM_SPLICER_EVENT_SPLICE;
	    break ;
	case MS_SPLICER_EVENT_SPEED_CHANGE:
	    ret_event = MSM_SPLICER_EVENT_SPEED_CHANGE;
	    break ;
	case MS_SPLICER_EVENT_MISSED:
	    ret_event = MSM_SPLICER_EVENT_MISSED;
	    break ;
	case MS_SPLICER_EVENT_TOO_LATE:
	    ret_event = MSM_SPLICER_EVENT_TOO_LATE;
	    break ;
	case MS_SPLICER_EVENT_TOO_CLOSE_TO_LIVE:
	    ret_event = MSM_SPLICER_EVENT_TOO_CLOSE_TO_LIVE;
	    break ;
	default:
	    XDEBUG_ASSERT_ZERO("Unknown splicer event");
	    break;
    }
    return ret_event ;
}
 SYSTEM_STATUS MS_FUSION::Convert2MSMSplicerStatus(MS_STATUS ms_stat)
{
	switch (ms_stat)
	{
	    case MS_STATUS_OUT_PTS_TIMEOUT:
			return MSM_SPLICER_STATUS_OUT_PTS_TIMEOUT;

	    case MS_STATUS_IN_PTS_TIMEOUT:
			return MSM_SPLICER_STATUS_IN_PTS_TIMEOUT;

	    case MS_STATUS_OK:
		return MSM_SPLICER_STATUS_OK;

	    case MS_STATUS_UNSUPPORTED_SPEED:
	    case MS_STATUS_POSITION_OUT_OF_BOUNDS:
	    case MS_STATUS_NOT_ALLOWED:
	    case MS_STATUS_OS_ERROR:
	    case MS_STATUS_SET_SPEED_POSITION_ERROR:
	    case MS_STATUS_TRICK_MODE_ERROR:
	    case MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
	    case MS_STATUS_FILE_ERROR:
	    case MS_STATUS_FILE_READ_ERROR:
	    case MS_STATUS_FILE_WRITE_ERROR:
	    case MS_STATUS_NO_SPACE_ON_DISK:
	    case MS_STATUS_BUFFER_ERROR:
	    case MS_STATUS_NETWORK_ERROR:
	    case MS_STATUS_RESOLVE_DEVICE_ERROR:
	    case MS_STATUS_MDI_ERROR:
	    case MS_STATUS_CA_RANGE_ERROR:
	    case MS_STATUS_NO_PECM:
	    case MS_STATUS_ERROR:
	    case MS_STATUS_INVALID_ITEM:
	    case MS_STATUS_NO_MEMORY:
	    case MS_STATUS_NOT_IMPLEMENTED:
	    case MS_STATUS_FATAL_ERROR:
	    case MS_STATUS_DECODERS_ERROR:
	    case MS_STATUS_ES_FILTER_ERROR:
	    case MS_STATUS_DEMUX_INPUT_ERROR:
	    case MS_STATUS_DEMUX_OUTPUT_ERROR:
	    case MS_STATUS_DEMUX_REMUX_ERROR:
	    case MS_STATUS_REMUX_RESET:
	    case MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
	    case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
	    case MS_STATUS_NETWORK_IP_USER_ABORT:
	    case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
	    case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
	    case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
	    case MS_STATUS_NETWORK_IP_ERR_NO_DATA:
	    case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
	    case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
	    case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
	    case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
	    case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
	    case MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
	    case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
	    case MS_STATUS_NETWORK_IP_ERR_INTERNAL:
	    case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
	    case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
	    case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
	    case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
	    case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
	    case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
	    case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
	    case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
	    case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
	    case MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED:
	    case MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED:
	    case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED:
	    case MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT:
	    case MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED:
	    case MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED:
	    case MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED:
	    case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED:
	    case MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED:
	    case MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE:
	    case MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED:
	    case MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
	    case MS_STATUS_NETWORK_IP_ERR_CONFLICT:
	    case MS_STATUS_NETWORK_IP_ERR_GONE:
	    case MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED:
	    case MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED:
	    case MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE:
	    case MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG:
	    case MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE:
	    case MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
	    case MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED:
	    case MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED:
	    case MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY:
	    case MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE:
	    case MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT:
	    case MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED:
	    case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
	    case MS_STATUS_NETWORK_TIMED_OUT:
	    case MS_STATUS_NETWORK_RESET:
	    case MS_STATUS_NETWORK_SOCKET_ERROR:
	    case MS_STATUS_NETWORK_STREAMING_TIMEOUT:
	    case MS_STATUS_NETWORK_STREAMING_ERROR:
	    case MS_STATUS_NETWORK_CONNECTION_LOST:
	    case MS_STATUS_NETWORK_PARTIAL:
	    case MS_STATUS_NETWORK_IPTV_SOCKET_ERROR:
	    case MS_STATUS_NETWORK_IPTV_STREAMING_ERROR:
	    case MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
	    case MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE:
	    case MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE:
	    case MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
	    case MS_STATUS_CLIENT_NFY_NOT_REQUIRED:
	    case MS_STATUS_OPERATION_CANCELED:
	    case MS_STATUS_GPDMA_ERROR:
	    case MS_STATUS_CMD_ERROR:
	    case MS_STATUS_AVCU_IO_ERROR:
	    case MS_STATUS_DEVICE_IN_USE:
	    case MS_STATUS_NOT_RUNNING:
	    case MS_STATUS_RASP_OVERFLOW:
	    case MS_STATUS_NO_VALID_AUDIO:
   	    case MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED:
	    case MS_STATUS_MUX_ERROR:
	    case MS_STATUS_OUTPUT_BUFFER_ERROR:
	    case MS_STATUS_DRM_HW_ERROR:
	    case MS_STATUS_DRM_AUTH_ERROR:
		return MSM_SPLICER_STATUS_ERROR;

	    case MS_STATUS_LAST:
		return MSM_SPLICER_STATUS_ERROR;
	}
	return MSM_SPLICER_STATUS_ERROR;
}
#endif

#ifdef ENABLE_TRANSCODING
void MS_FUSION::HandleRegisterTranscoderOutputTimingHandler(MCM_MEDIACONN_HANDLE h_media_connection,
                                                            void *listener_func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterTranscoderOutputTimingHandler");
    MS_STATUS   ms_status;

    ms_status = FCP_SetTranscoderTimingListener(h_media_connection, (MSM_TIMING_NOTIFY_FUNC)listener_func);
    XDEBUG_TRACE1_3("hMC = %d, func = %p, status = %x", h_media_connection, listener_func, ms_status);

    return;
}
void MS_FUSION::HandleUnregisterTranscoderOutputTimingHandler(MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUnregisterTranscoderOutputTimingHandler");
    MS_STATUS   ms_status;

    ms_status = FCP_SetTranscoderTimingListener(h_media_connection, NULL);
    XDEBUG_TRACE1_2("hMC = %d, status = %x", h_media_connection, ms_status);

    return;
}

/**
 * @brief Handles the client request to get the next sublicense index
 * and its position
 *
 * @param h_media_connection The media connection of the request
 * @param listener_func The function to callback with the results
 */
void MS_FUSION::HandleGetNextDRMSubLicense(MCM_MEDIACONN_HANDLE h_media_connection,
                                           void *listener_func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetNextDRMSubLicense");

    MS_STATUS   ms_status;
    ITEM        *p_item    = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_ACTION_LIST action_list;

    /* Store the callback function for this connection */
    ms_status = FCP_SetNextDRMSubLicenseListener(h_media_connection,
                        (MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC)listener_func);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* Do the action list */
    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_NEXT_SUBLICENSE;
    p_item->DoActionList(&action_list, NULL, NextDRMSubLicenseUpdated);

    return;
}

/**
 * @brief Result of the action to get the next sublicense
 *
 * @param p_item The item for this media connection
 * @param p_action_list The action list completed
 * @param p_out_params The output parameters from the action
 * @param result The status of the action
 */
void MS_FUSION::NextDRMSubLicenseUpdated(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NextDRMSubLicenseUpdated");

    MS_MSG msg;
    MS_STATUS   ms_status;
    uint32_t data_length = p_out_params->drm_sublicense_info.sublicense_len;

    MS_ASSERT(result == MS_STATUS_OK);

    /* Initialise msg members */
    msg.type = E_MS_MSG_TYPE_NFY_NEXT_SUBLICENSE;
    msg.h_media_connection = p_item->GetXconnection();
    msg.u.nfy_next_sublicense.msm_status = MSM_TRANSCODING_STATUS_ERROR;
    msg.u.nfy_next_sublicense.sublicense_len = 0U;
    XI64SetLong(&msg.u.nfy_next_sublicense.next_sublicense_position, 0, 0U);
    memset(&msg.u.nfy_next_sublicense.sublicense_buffer,
           0U,
           DRM_CLIENT_SUBLICENSE_INDEX_LEN);

    if (result == MS_STATUS_OK)
    {
        MS_ASSERT(data_length <= DRM_CLIENT_SUBLICENSE_INDEX_LEN);
        if (data_length > DRM_CLIENT_SUBLICENSE_INDEX_LEN)
        {
            data_length = DRM_CLIENT_SUBLICENSE_INDEX_LEN;
        }

        /* If the sublicense length is 0, this means there is no
         * next sublicense
         */
        if (data_length > 0U)
        {
            msg.u.nfy_next_sublicense.sublicense_len = data_length;

            XI64Set(&msg.u.nfy_next_sublicense.next_sublicense_position,
                    &p_out_params->drm_sublicense_info.next_sublicense_position);

            /* copy the sublicense blob to the msg */
            memcpy(&msg.u.nfy_next_sublicense.sublicense_buffer,
                   &p_out_params->drm_sublicense_info.sublicense_buffer,
                    data_length);

            msg.u.nfy_next_sublicense.msm_status = MSM_TRANSCODING_STATUS_OK;
        }
        else
        {
            msg.u.nfy_next_sublicense.msm_status = MSM_TRANSCODING_STATUS_SUBLICENSE_UNAVAILABLE;
        }
    }

    /* Retrieve the previously stored callback function */
    ms_status = FCP_GetNextDRMSubLicenseListener(msg.h_media_connection,
                                                 &msg.u.nfy_next_sublicense.callback);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_4("hMC=0x%X "
                    "msm_status = 0x%X "
                    "position=%s "
                    "data_length=%d ",
                    msg.h_media_connection,
                    msg.u.nfy_next_sublicense.msm_status,
                    XI64ToChar(&msg.u.nfy_next_sublicense.next_sublicense_position),
                    msg.u.nfy_next_sublicense.sublicense_len);

    /* Switch to the front end thread */
    FRONTEND_CallNfyFunc(FusionAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

void MS_FUSION::HandleUpdateAppInfo(MCM_MEDIACONN_HANDLE h_media_connection,
                                    void *a_pAppInfo)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUpdateAppInfo");

    ITEM        *p_item    = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS item_params;
    MS_APP_INFO* l_pAppInfo = (MS_APP_INFO*)a_pAppInfo;

    XDEBUG_TRACE1_3("hMC = %d, app_info_ptr = %p, item = %p", h_media_connection, a_pAppInfo, p_item);


    MS_ASSERT(NULL!=p_item);

    /* create the param bag */
    memset(&item_params, 0, sizeof(item_params));

    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_APP_INFO;

    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    item_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NET_APP_INFO;
    item_params.net_descriptors.net_app_info = *l_pAppInfo;

    p_item->DoActionList(
	&action_list,
	&item_params,
	NetAppInfoUpdated);

    return;
}

void MS_FUSION::HandleSetTranscoderSourceGrowingStatus(MCM_MEDIACONN_HANDLE h_media_connection,
                                                          bool is_growing)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetTranscoderSourceGrowingStatus");

    ITEM               *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
    ITEM_ACTION_LIST    action_list;
    ITEM_PARAMS         item_params;

    XDEBUG_TRACE1_3("hMC = %d, is_growing = %d, item = %p", h_media_connection, is_growing ? 1 : 0, p_item);

    MS_ASSERT(NULL!=p_item);
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET);

    /* create the param bag */
    memset(&item_params, 0, sizeof(item_params));

    action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
    action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_GROWING_STATUS;

    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    item_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_TRANSCODE_GROWING_STATUS;
    item_params.net_descriptors.is_growing_source.current_growing_state = is_growing;

    p_item->DoActionList(
	&action_list,
	&item_params,
	NetTranscodeGrowingStatusUpdated);

    return;
}
#endif

#ifdef ENABLE_STREAM_TO_NETWORK

/*@tbd, no API exists in .h file..*/
void MS_FUSION::HttpRequestCallback(HTTPSERVER_API_Connection_t connection,
			    HTTPSERVER_API_CB_STATUS_t cb_status,
			    HTTPSERVER_API_UserData_t user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttpRequestCallback");
    SYSTEM_STATUS  status;
    MS_REQUEST         req;
    int socket_fd;
    char  	*header_string=NULL;	/* received pointer to header data */
    size_t 	 header_string_length = 0;

    if(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED != cb_status)
    {
	XDEBUG_ERR1_0(" http request arrived with error. this is fatal behavior , connection needs to be restarted. ");
	return;
    }
    memset((void*)&req, 0, sizeof(req));

    status = HTTPSERVER_API_Get_Socket(connection, &socket_fd);
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
    MS_MIL_DBG_2("-MS_API- http request arrived with socket fd=%d, connection-handle=0x%x",socket_fd, connection);

    /* retrieve cm_connection_id to distinguish vertical and horizontal client */
    /* @tbd, need to add X_NDS_PVR_CLIENT_VERSION header for vertical client and check for this header instead */
    status = HTTPSERVER_API_GetHeaderValue(connection,
					   (char *)"scid.dlna.org",
					   &header_string,
					   &header_string_length);

    if (HTTPSERVER_API_STATUS_ITEM_NOT_FOUND == status)
    {
	XDEBUG_TRACE1_0("cm_connection_id was not found in the request. assuming this is Horizontal client");
	/*@note, the other parameters will be read from HTTPSERVER after context-switching, since we don't want to pass long strings
	  (uri, ip-addr, range) in the message... */
	req.type = E_MS_REQ_TYPE_HORIZONTAL_HTTP_GET;
    }
    else
    {
	XDEBUG_TRACE1_0("cm_connection_id was found in the request. assuming this is a Vertical client");
        /*@note, the other parameters will be read from HTTPSERVER after context-switching, since we don't want to pass long strings
          (uri, ip-addr, range) in the message... */
        req.type = E_MS_REQ_TYPE_VERTICAL_HTTP_GET;
    }

    req.u.http_get_request.socket_fd = socket_fd;
    req.u.http_get_request.http_server_conn = connection;
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, XNULL, &req, sizeof(req));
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
void MS_FUSION::HandleVerticalHttpRequestCallback(   _in_ int 			*p_socket_fd,
						     _in_ HTTPSERVER_API_Connection_t *p_http_server_conn)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleVerticalHttpRequestCallback");
    MS_VERTICAL_HTTP_REQ_INFO request_info;
    ITEM_ACTION_LIST 	 action_list;
    ITEM_PARAMS 	 item_params;
    ITEM 		*p_item;
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    XCONNECTION 	 xcon;
    NET_CALLBACK_INFO callback_info;

    /* get request info */
    ms_status = ParseVerticalRequest(*p_http_server_conn, &request_info);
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

    MS_MIL_DBG_4("-MS_API- hMC=0x%x http request arrived with socket fd=%d, cm-id=%d, connection-handle=0x%x",xcon ,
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
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_HTTP_REQ_RECEIVED;
	    p_item->DoActionList(&action_list, &item_params, RunStreamToNetCallback);
	    break;
	case MS_XCON_TYPE_LIVE_TO_NET:
	    MS_FUSION_LIVE_TO_NET::HandleVerticalHttpRequest(xcon, &item_params);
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

MS_STATUS  MS_FUSION::ParseVerticalRequest( _in_ HTTPSERVER_API_Connection_t http_server_conn,
				      _out_ MS_VERTICAL_HTTP_REQ_INFO *p_request_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseVerticalRequest");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS  status;
    char  	*header_string=NULL;	/* received pointer to header data */
    size_t 	 header_string_length = 0;
    XULONG 	 cm_connection_id;
    XULONG       channel_type;
    XULONG 	protocol_ver = E_NETWORK_PROTOCOL_VERSION_INVALID;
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



void MS_FUSION::HandleHorizontalHttpRequestCallback(   _in_ int 			*p_socket_fd,
						       _in_ HTTPSERVER_API_Connection_t *p_http_server_conn)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleHorizontalHttpRequestCallback");

    SYSTEM_STATUS  status;
    char method[MAX_METHOD_STRING_LEN]="";
    MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_net_request;
    int net_request_index;
    /* check if entry with the specified cm_id exists (should have been added when opening MS connection) */
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    ITEM  *p_item;
    ITEM_PARAMS 	 item_params;
    MS_STATUS            request_status;
    XBOOL                is_new_entry_added, can_run_now, is_sideloading;
    /*char  	*p_range_string=NULL; */	/* received pointer to header data */

    /* extract the method from HTTPSERVER*/
    status = HTTPSERVER_API_GetMethod(*p_http_server_conn, method, sizeof(method));
    XERR_GO(SYSTEM_STATUS_IS_OK(status));

    XDEBUG_TRACE1_1("Handling client request, method=%s", method);
    p_net_request_mgr->HandleNewRequest(method,
					*p_http_server_conn,
					*p_socket_fd,
					&request_status,
					&p_net_request,
					&net_request_index,
					&is_new_entry_added,
					&can_run_now,
					&is_sideloading,
					&p_item);

    /* act according to the returned value */
    if (request_status == MS_STATUS_OK)
    {
	if (is_new_entry_added)
    {
        bool l_notify = true;

        if (IS_HTTP_HEAD_METHOD(method))
        {
            char *client_uri;
            size_t client_uri_length;

            if (SYSTEM_STATUS_IS_OK(HTTPSERVER_API_GetPath(*p_http_server_conn,
                            &client_uri,
                            &client_uri_length)))
            {
                uint32_t l_length = strnlen(transcoding_uri_str, MAX_HTTP_PATH_PREFIX);
                MS_STATUS ms_status;

                /* -1 to drop the * wildcard from the string */
                if (0 == strncmp(client_uri, transcoding_uri_str, l_length -1))
                {
                    /* This is a transocding head request without an existing client - reject */
                    l_notify = false;
                    can_run_now = XFALSE;
                    ms_status = p_net_request_mgr->RejectAndRemoveClient(p_net_request, MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND);
                    MS_ASSERT(ms_status == MS_STATUS_OK);

                }
            }
        }


        /* For transcoding only a GET request can trigger a transcode job */
        if (l_notify)
        {
            /* Notify VRM on the new request */
            XDEBUG_TRACE1_3("Informing VRM on the new %s request, index_in_cache=%d, pointer=0x%x", method, net_request_index, p_net_request);
            /* switch to notification thread */
            SendNewClientNfy(*p_http_server_conn, (void*)p_net_request, is_sideloading);
        }

        else
        {
            XDEBUG_TRACE1_0("Not informing VRM of HEAD requests for transcoding");
        }
    }

	if (can_run_now)
	{
	    /* in this case - p_item should be valid */
	    MS_XERR_AB(p_item != XNULL);
	    /* use p_item to server the request */
	    memset(&item_params, 0, sizeof(item_params));
	    item_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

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
		/* prepare item's params for HEAD request's action */
		XDEBUG_TRACE1_0("Updating Item's params with the head-request's handle and calling it to do ACT_PROCESS_HTTP_HEAD_REQUEST");
		item_params.net_descriptors.command_socket_info.http_server_handle = *p_http_server_conn;
		item_params.net_descriptors.command_socket_info.socket_fd = *p_socket_fd;
		item_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO;
		/* call the required action-list for this seek transition */
                DoHeadRequestAction(p_item, &item_params);
	    }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }

	}
	/* note - all other cases are already handled completely inside net_request_mgr */
    }
    /* note - error cases are already handled completely inside net_request_mgr */

XDEBUG_EXIT_POINT:
    return;
}


void MS_FUSION::DoHeadRequestAction( _in_ ITEM*           p_item,
					 _in_ ITEM_PARAMS*    p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO("DoHeadRequestAction");
    ITEM_ACTION_LIST 	 action_list;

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
    else
    {
	XDEBUG_ERR1_1("xcon type %d is not supported", action_list.xcon_type);
	MS_XERR_AB((action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)||
		   (action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET));
    }
    /* do action */
    p_item->DoActionList(&action_list,
			 p_item_params,
			 ProcessHttpRequestCallbackDone);
XDEBUG_EXIT_POINT:
    return;
}

void MS_FUSION::DoGetRequestTransitionActions( _in_ ITEM*           p_item,
					 _in_ ITEM_PARAMS*    p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO("DoGetRequestTransitionActions");
    ITEM_ACTION_LIST 	 action_list;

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
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_APP_INFO |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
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
        XDEBUG_ERR1_1("xcon type %d is not supported", action_list.xcon_type);
        MS_XERR_AB((action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)||
                   (action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET));
    }

    XDEBUG_TRACE1_0("Stopping the streaming as part of seek transition");
    p_item->UndoActionList(&action_list, HttpRequestCallbackConnectionStopped);

    XDEBUG_TRACE1_0("Setting new pos and restarting the streaming as part of seek transition");
    if (action_list.xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
    {
	action_list.actions_bit_map |= (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS;
    }
    p_item->DoActionList(&action_list, p_item_params, ProcessHttpRequestCallbackDone);

XDEBUG_EXIT_POINT:
    return;
}

void MS_FUSION::HttpRequestCallbackConnectionStopped(_in_ ITEM             *p_item,
						     _in_ ITEM_ACTION_LIST *p_action_list,
						     _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("HttpRequestCallbackConnectionStopped");
    XDEBUG_TRACE1_2("Action-list for stopping (as part of seek transition) was completed. continuing transition. xcon_type = %d. result = %s",
		    p_item->GetXconType(), MS_COMMON::StatusToString(result));
}

void MS_FUSION::ProcessHttpRequestCallbackDone(_in_ ITEM             *p_item,
					_in_ ITEM_ACTION_LIST *p_action_list,
					_in_ ITEM_PARAMS      *p_out_params,
					_in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessHttpRequestCallbackDone");
    NET_REQUEST_STATE requestState = E_NET_REQUEST_STATE_STOPPED;
    XDEBUG_TRACE1_2("Handling the client request is completed. xcon = %d, result = %s", p_item->GetXconnection(), MS_COMMON::StatusToString(result));

    /* if the action-list included action of HEAD request - update the state of the head request in the request entry from RUNNING to INVALID */
    if (( (p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) &&
          (p_action_list->actions_bit_map & (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)) ||
        ( (p_action_list->xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
          (p_action_list->actions_bit_map & (uint32_t)E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)))
    {
	XDEBUG_TRACE1_0("Since a HEAD request is completed - updating its state");
	HorizontalClientUpdateRequestState(p_item, "HEAD", E_NET_REQUEST_STATE_INVALID);
    }

    /* if the action-list included action of GET request - update the state of the get request in the request entry from PROCESSING to RUNNING.
       Then, check if there is a pending request and handle it accordingly */
    if (( (p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) &&
          (p_action_list->actions_bit_map & (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST)) ||
        ( (p_action_list->xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
          (p_action_list->actions_bit_map & (uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING)))
    {
	XDEBUG_TRACE1_0("Since transition of GET request is completed - updating request's state and check for pending request");
        HorizontalClientGetRequestState(p_item, "GET", &requestState);
        if( requestState != E_NET_REQUEST_STATE_STOPPED )
        {
	    HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_RUNNING);
        }
        else
        {
            XDEBUG_TRACE1_0("Even though the GET request is done, looks like xcon stop is called, hence not changing the request stae to RUNNING");
        }
	HorizontalClientHandlePendingGetRequest(p_item);
    }
}

void MS_FUSION::HorizontalClientGetRequestState(_in_ ITEM  *p_item,
                                                _in_ const char* request_type,
					        _out_ NET_REQUEST_STATE *p_request_state)
{
    XDEBUG_DEFINE_FUNC_INFO("HorizontalClientGetRequestState");

    MS_STATUS ms_status;
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();

    XDEBUG_TRACE2_2("Getting %s request-entry for xcon %d ", request_type, p_item->GetXconnection());

    ms_status = p_net_request_mgr->GetRequestStateByXcon(p_item->GetXconnection(), request_type, p_request_state);

    if (ms_status != MS_STATUS_OK)
    {
        XDEBUG_ERR1_1("No matching client's request was found for xcon %d. error!", p_item->GetXconnection());
    }
    XDEBUG_TRACE2_2("for xcon %d,state is %d ", p_item->GetXconnection(),*p_request_state);
}

void MS_FUSION::HorizontalClientUpdateRequestState(_in_ ITEM  *p_item,
						      _in_ const char* request_type,
						      _in_ NET_REQUEST_STATE request_state)
{
    XDEBUG_DEFINE_FUNC_INFO("HorizontalClientUpdateRequestState");
    MS_STATUS ms_status;
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();

    /* if a corresponding request exists, update its state */
    XDEBUG_TRACE1_3("Updating %s request-entry for xcon %d to state %d", request_type, p_item->GetXconnection(), request_state);
    ms_status = p_net_request_mgr->UpdateRequestStateByXcon(p_item->GetXconnection(), request_type, request_state);
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("No matching client's request was found for xcon %d. error!", p_item->GetXconnection());
    }
}

void MS_FUSION::HorizontalClientHandlePendingGetRequest(_in_ ITEM  *p_item)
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
	HandleHorizontalHttpRequestCallback(&pending_socket_fd,&pending_http_server_conn);
    }
}

/**
 * @brief Checks the existance of matching get/head request in the requests-cache and updates Item-params accordingly
 *
 * @param[in] p_item
 * @param[in] p_params
 * @param[in] p_action_list
 * @return none
 */
MS_STATUS MS_FUSION::HorizontalClientPrepareItemParamsWithRequest(
	    _in_ XCONNECTION      xcon,
            _out_ ITEM_PARAMS     *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("HorizontalClientPrepareItemParamsWithRequest");

    NET_REQUESTS_MGR* p_net_request_mgr;
    MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_net_request;
    int net_request_index;
    p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("searching for client-request with xcon = %d", xcon);

    /* check if a request with the same xcon exists */
    ms_status = p_net_request_mgr->GetRequestByXcon(
	&p_net_request,
	&net_request_index,
	xcon);

    /* If no matched request found - for transcoding - assert. For other xcon-types - this might be legal... */
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("No matching client's request was found. returning.");
	XERR_GO(ms_status == MS_STATUS_OK);
    }
    /* check that some request is set */
    MS_XERR_AB((p_net_request->get_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE) ||
	    (p_net_request->head_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE));

    /* the matching request was found. set the relevant params and actions for Item. */
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

    if (p_net_request->get_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
    {
	/* use the data_socket_info existing param (originally created for vertical client's data socket) - for the get_request's httpserver-handle */
	XDEBUG_TRACE1_0("Updating Item's params with get-request's handle");
	p_params->net_descriptors.data_socket_info.http_server_handle = p_net_request->get_request.http_conn_handle;
	p_params->net_descriptors.data_socket_info.socket_fd = p_net_request->get_request.socket_fd;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO;

	/* and this is the opportunity to close "old" get request, if needed */
	XDEBUG_TRACE1_0("and this is the time to reject an old (overridden) get request");
	p_net_request_mgr->CloseOldConnection(&(p_net_request->get_request));
    }
    /* else - Case where only HEAD request arrives and there is not socket for streaming the data.
       in this case we will
       1. avoid PROCESS_HTTP_GET_REQUEST job on START_BUFFER graph.
       2. avoid openning net conneciton on START_RUN graph
       3. on Run, netdest will "throw" the data that need to be streamed to net.
    */

    /* whether if there GET request or not, move get request state to PROCESSING as additional GET request
       can be handled only after Run operation is completed */
    p_net_request->get_request.state = E_NET_REQUEST_STATE_PROCESSING;

    if (p_net_request->head_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
    {
	/* use the command_socket_info existing param (originally created for vertical client's command socket) - for the head_request's httpserver-handle */
	XDEBUG_TRACE1_0("Updating Item's params with head-request's handle");
	p_params->net_descriptors.command_socket_info.http_server_handle = p_net_request->head_request.http_conn_handle;
	p_params->net_descriptors.command_socket_info.socket_fd = p_net_request->head_request.socket_fd;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO;
	/* move the head request to RUNNING state */
	p_net_request->head_request.state = E_NET_REQUEST_STATE_RUNNING;

	/* and this is the opportunity to close "old" head request, if needed */
	XDEBUG_TRACE1_0("and this is the time to reject an old (overridden) head request");
	p_net_request_mgr->CloseOldConnection(&(p_net_request->head_request));
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

uint32_t MS_FUSION::HorizontalClientHandleCreateMSSI(
    _in_ ITEM  *p_item,
    _in_ SYSTEM_EXCEPTION_Type exception_type)
{
    uint32_t streaming_status;

   /* the requirement is:
       for network-errors (which are all mapped to CONNECTION_LOST in horizontal client) - raise STREAMING_FREEZED.
       for other errors - raise STREAMING_STOPPED.
    */
    if (SYSTEM_EXCEPTION_TYPE_CONNECTION_LOST == exception_type)
    {
	streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_FREEZED;
    }
    else
    {
	streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED;
    }
    /* some sync update of the client request entry */
    HorizontalClientUpdateRequestState(p_item, "GET", E_NET_REQUEST_STATE_STOPPED);

    return streaming_status;
}

void MS_FUSION::HorizontalClientInitItemParams(_out_  ITEM_PARAMS	*p_params)
{
    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;

    p_params->net_descriptors.protocol_ver = E_NETWORK_PROTOCOL_VERSION_BASIC; /* as this is a horizontal client */
    p_params->net_descriptors.net_params_bit_mask |=
	(uint32_t)E_ITEM_NET_PARAM_TYPE_NET_PROTOCOL_VERSION;

    /* Set initial position and speed. This is needed for MDI prepare action */
    p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
    XI64SetLong(&p_params->pos.time_pos, 0, 0);
    p_params->pos.from_where = MS_REF_POINT_START;
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;

    p_params->speed = 1000;
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
}

void MS_FUSION::HandleHttpReqStatus(
	    _in_ MS_REQUEST_HTTP_REQ_STATUS_FROM_LISTENER req_status_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleHttpReqStatus");
    MS_STATUS response_status, ms_status;
    MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY* p_net_request = (MSCPP::NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY*)req_status_msg.cookie;
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    bool  is_match_get_request;
    bool  is_match_head_request;

    XDEBUG_TRACE1_0("in");

    if (req_status_msg.req_status != MSM_NETWORK_STATUS_OK)
    {
	is_match_get_request = (p_net_request->get_request.state != E_NET_REQUEST_STATE_INVALID) &&
	    ((req_status_msg.httpserver_handle == p_net_request->get_request.http_conn_handle) ||
	     (req_status_msg.httpserver_handle == p_net_request->get_request.old_http_conn_handle));
	is_match_head_request = (p_net_request->head_request.state != E_NET_REQUEST_STATE_INVALID) &&
            ((req_status_msg.httpserver_handle == p_net_request->head_request.http_conn_handle) ||
	      (req_status_msg.httpserver_handle == p_net_request->head_request.old_http_conn_handle));

	/* validity check on the request pointer */
	if ((p_net_request->is_valid == XFALSE) ||
	    (is_match_get_request == false && is_match_head_request == false))
	{
	    XDEBUG_WARN1_2("Got status on an invalid request! pointer=0x%x, httpserver_handle=0x%x", p_net_request, req_status_msg.httpserver_handle);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

        /* translate the msm_network_status to ms_status */
        switch (req_status_msg.req_status)
        {
            case MSM_NETWORK_STATUS_RESOURCE_CONFLICT:
                response_status = MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT;
                break;
            case MSM_NETWORK_STATUS_CONTENT_NOT_FOUND:
                response_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
                break;
            case MSM_NETWORK_STATUS_SERVICE_UNAVAILABLE:
                response_status = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
                break;
            case MSM_NETWORK_STATUS_SERVER_ENTITLEMENT_FAILED:
                response_status = MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED;
                break;
            default:
                response_status = MS_STATUS_ERROR;
                break;
        }

	/* First handle the active requests ("old" request will be handled below): Sending error response to client and closing socket. */
	XDEBUG_WARN1_1("Client's request was rejected by higher level. status=%s. Sending error response to client and closing socket",
		       MS_COMMON::StatusToString(response_status));
	ms_status = p_net_request_mgr->RejectAndRemoveClient(p_net_request, response_status);
	MS_ASSERT(ms_status == MS_STATUS_OK);
    }
    else
    {
	/* should not happen, because VRM should not call this function unless the status is not ok */
	XDEBUG_TRACE1_0("Got OK status on http-request. do nothing..."); /* a media-connection is supposed to be opened soon */
    }

    XDEBUG_EXIT_POINT:
    return;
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
void MS_FUSION::RunStreamToNetCallback(_in_ ITEM             *p_item,
				     _in_ ITEM_ACTION_LIST *p_action_list,
				     _in_ ITEM_PARAMS      *p_out_params,
				     _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RunStreamToNetCallback");

    XBOOL should_notify = XTRUE;
    ITEM_VARIABLE    item_var;

    if(result != MS_STATUS_OK)
    {
	/* if the run action was already partially done - we should clean up internally.
	   Hence, calling undo of the run action, without informing the upper level */
	p_item->GetVariable(E_ITEM_VAR_TYPE_SHOULD_UNDO_STREAM_TO_NET,
			    &item_var);
	if (item_var.u.should_undo_stream_to_net.value)
	{
	    UndoStreamToNet(p_item);
	}

	/* anyway, notify error on run activity */
	should_notify = XTRUE;
    }
    /*action list finished with ok status - need to check if we are running  */
    else if ((p_out_params->net_descriptors.net_params_bit_mask & E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT) == 0x0)
    {
	XDEBUG_WARN1_0("no detailed result");
        should_notify = XFALSE;
    }
    else if (p_out_params->net_descriptors.action_detailed_result == MS_STATUS_NOT_RUNNING)
    {
        XDEBUG_TRACE1_0("Action list done, but still not running - waiting to run/http callbacks. "
			"ms_fusion shall not notify the upper layer yet.");
        should_notify = XFALSE;
    }
    else
    {
	/* do nothing */
    }
    if(should_notify == XTRUE)
    {

	XDEBUG_TRACE1_0("notifying the upper level run graph result");
	SendActivityResponseNfy(
	    (MCM_MEDIACONN_HANDLE)p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	    MSM_MC_ACT_UNDEF,
	    Convert2MSMDevicemanStatus(result));
    }
}


void MS_FUSION::UndoStreamToNet(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UndoStreamToNet");

    ITEM_ACTION_LIST action_list;

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("invalid item");
    }
    else
    {
	action_list.xcon_type = p_item->GetXconType();
        if (action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
	{
	    XDEBUG_TRACE1_0("Stopping playback-to-net internally");
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
	    p_item->UndoActionList(&action_list, ConnectionStoppedInternally);
	}
        else if (action_list.xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK)
	{
	    XDEBUG_TRACE1_0("Stopping playback-ca-to-net internally");
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_PLAY;
	    p_item->UndoActionList(&action_list, ConnectionStoppedInternally);
	}
	else
	{
	    /* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	    MS_ASSERT_ZERO("Partial run activity was not cleaned...");
	}
    }

}


#endif

#ifdef ENABLE_IPTV_LIVE
/**
 * @brief this function will perform the IPTV_LIVE specifics operation needed in open call
 *
 * @param p_params the given ITEM_PARAMS
 *
 * @return MS_STATUS_OK
 *
 * @temporal synchronous, immediate
 */
MS_STATUS MS_FUSION::PrepareIptvLiveParams(ITEM_PARAMS *p_params)
{
    MS_STATUS ms_status = MS_STATUS_OK;
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

#ifdef ENABLE_IPTV_VQE
    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_VQE;
#else
    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_UDP;
#endif /* ENABLE_IPTV_VQE */

    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
    /* Set defaults */
    p_params->packet_size = 188;
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
    return ms_status;
}

#endif




/**
 * @brief this function will perform the LOCAL_RECORD specifics operation needed in open call
 *
 * @param p_params the given ITEM_PARAMS
 * @param destination_locator
 * @param p_ms_media_connection_pbag
 * @param p_dest_string
 *
 * @return MS_STATUS_OK on success.
 *
 * @temporal synchronous, immediate
 */
 #if 0
MS_STATUS MS_FUSION::PrepareRecordParams(ITEM_PARAMS *p_params,
					 SYSTEMLOCATOR_Handle destination_locator,
					 MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag,
					 const char* p_dest_string)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareRecordParams");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* parse destination file name */
    ms_status = ParseFullFileNameFromShrecLocator(
	destination_locator,
	MS_MAX_FILE_NAME,
	p_params->dest.file_dest.p_file_name);
    XERR_GO(ms_status == MS_STATUS_OK);

    p_dest_string=p_params->dest.file_dest.p_file_name;

    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST;

    /* update record params from params bag to item params */
    ParseRecordConnParamsBag(p_params, p_ms_media_connection_pbag);

    /* TODO: Decide how we pass packet size in recording in Fusion */
    p_params->packet_size = 188;
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
#if defined (MS_TEST_HOOKS_ENABLED) && defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)
    XDEBUG_TRACE1_0("AKATZ - setting drm_identifier_info");
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
    static const uint8_t drm_id1[]= {0,0,0,5};
    memcpy((char*)p_params->drm_identifier_info.license_identifier, drm_id1, sizeof(drm_id1));
    p_params->drm_identifier_info.license_identifier_len = sizeof(drm_id1);
#endif

XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif


#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
#ifdef ENABLE_DYNAMIC
const char* MS_FUSION::SplicerEventTypeToString(MSM_SPLICER_EVENT splicer_event)
{
    switch (splicer_event)
    {
	case MSM_SPLICER_EVENT_START_DISPLAYING_ASSET:
	    return "MSM_SPLICER_EVENT_START_DISPLAYING_ASSET";
	case MSM_SPLICER_EVENT_STOP_DISPLAYING_ASSET:
	    return "MSM_SPLICER_EVENT_STOP_DISPLAYING_ASSET";
	case MSM_SPLICER_EVENT_SET_POSITION:
	    return "MSM_SPLICER_EVENT_SET_POSITION";
	case MSM_SPLICER_EVENT_SPLICE:
	    return "MSM_SPLICER_EVENT_SPLICE";
	case MSM_SPLICER_EVENT_SPEED_CHANGE:
	    return "MSM_SPLICER_EVENT_SPEED_CHANGE";
	case MSM_SPLICER_EVENT_MISSED:
	    return "MSM_SPLICER_EVENT_MISSED";
	case MSM_SPLICER_EVENT_TOO_LATE:
	    return "MSM_SPLICER_EVENT_TOO_LATE";
	case MSM_SPLICER_EVENT_TOO_CLOSE_TO_LIVE:
	    return "MSM_SPLICER_EVENT_TOO_CLOSE_TO_LIVE";
	default:
	    return "UNKNOWN SPLICER EVENT TYPE";
    }
}
#endif
const char* MS_FUSION::McmActivityTypeToString(int activity_type)
{
    switch (activity_type)
    {
	case MCM_MEDIACONN_ACTIVITY_TYPE_BASE:
	    return "MCM_MEDIACONN_ACTIVITY_TYPE_OPEN";
	case MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE:
	    return "MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE";
	case MCM_MEDIACONN_ACTIVITY_TYPE_RUN:
	    return "MCM_MEDIACONN_ACTIVITY_TYPE_RUN";
	case MCM_MEDIACONN_ACTIVITY_TYPE_STOP:
	    return "MCM_MEDIACONN_ACTIVITY_TYPE_STOP";
	case MCM_MEDIACONN_ACTIVITY_TYPE_FREE:
	    return "MCM_MEDIACONN_ACTIVITY_TYPE_FREE";
	default:
	    return "UNKNOWN_ACTIVITY_TYPE";
    }
}

/*---------------------------------------------------------------------------*/
const char* MS_FUSION::MsmActivityToString(MSM_DEVICEMAN_Activity activity)
/*!<
  \Description: Returns a string representing the given activity
  \Parameters:
  \- activity : The activity to represent
  \Returns: a string representing the given activity
  \*---------------------------------------------------------------------------*/
{
    switch (activity)
    {
	case MSM_MC_ACT_UNDEF:
	    return "MSM_MC_ACT_UNDEF";

	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	    return "MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT";

	case MSM_MC_ACT_BUFFER_STREAM:
	    return "MSM_MC_ACT_BUFFER_STREAM";

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    return "MSM_MC_ACT_OPEN_INDEX_FILES";

	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	    return "MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT";

	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    return "MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS";

	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    return "MSM_MC_ACT_OPEN_CONFIGURE_RASP";
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	    return "MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES";
	case MSM_MC_ACT_PLAY_STREAM:
	    return "MSM_MC_ACT_PLAY_STREAM";
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	    return "MSM_MC_ACT_OPEN_CONTENT_FILE";
	case MSM_MC_ACT_LastValue:
	    return "MSM_MC_ACT_LastValue";

    }

    return "Unknown activity";
}

/*---------------------------------------------------------------------------*/
const char* MS_FUSION::ReferencePointToString(MS_SP_REF_POINT ref_point)
/*!<
  \Description: Returns a string representing the given reference point
  \Parameters:
  \- ref_point : The reference point to represent
  \Returns: a string representing the given reference point
  \*---------------------------------------------------------------------------*/
{
    switch (ref_point)
    {
	case MS_SP_REF_POINT_INVALID:
	    return "MS_SP_REF_POINT_INVALID";

	case MS_SP_REF_POINT_ABS_START:
	    return "MS_SP_REF_POINT_ABS_START";

	case MS_SP_REF_POINT_ABS_END:
	    return "MS_SP_REF_POINT_ABS_END";

	case MS_SP_REF_POINT_CURRENT:
	    return "MS_SP_REF_POINT_CURRENT";

	case MS_SP_REF_POINT_LAST:
	    return "MS_SP_REF_POINT_LAST";
    }

    return "Unknown reference point";
}

const char* MS_FUSION::SystemStreamTypeToString(int stream_type)
{
    switch (stream_type)
    {
	case SYSTEM_STREAM_TYPE_ENC_UNDEF:
	    return "SYSTEM_STREAM_TYPE_ENC_UNDEF";
	case SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG1:
	    return "SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG1";
	case SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG2:
	    return "SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG2";
	case SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC:
	    return "SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC";
	case SYSTEM_STREAM_TYPE_VIDEO_ENC_VC1:
	    return "SYSTEM_STREAM_TYPE_VIDEO_ENC_VC1";
	case SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_P2:
	    return "SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_P2";
	case SYSTEM_STREAM_TYPE_VIDEO_ENC_YUV422:
	    return "SYSTEM_STREAM_TYPE_VIDEO_ENC_YUV422";
	case SYSTEM_STREAM_TYPE_VIDEO_ENC_YUV420:
	    return "SYSTEM_STREAM_TYPE_VIDEO_ENC_YUV420";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_DTS:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_DTS";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_LOAS:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_LOAS";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3_PLUS:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3_PLUS";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_MPEG_ISO:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_MPEG_ISO";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_DOLBY_TRUE_HD:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_DOLBY_TRUE_HD";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA9:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA9";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA_PRO:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_WMA_PRO";
	case SYSTEM_STREAM_TYPE_AUDIO_ENC_PCM:
	    return "SYSTEM_STREAM_TYPE_AUDIO_ENC_PCM";
	case SYSTEM_STREAM_TYPE_SUBTITLE_ENC_SRT:
	    return "SYSTEM_STREAM_TYPE_SUBTITLE_ENC_SRT";
	case SYSTEM_STREAM_TYPE_ENC_PROFILE_ANY:
	    return "SYSTEM_STREAM_TYPE_ENC_PROFILE_ANY";
	default:
	    return "Unknown system stream type";
    }
}

/**
 * @brief returns a string representation of the given SYSTEM_EXCEPTION_TYPE
 * @pre handles correctly only the system exceptions that are relevant to MS
 * @param exception_type the exception to represent
 * @return string representation of system exception
 * @temporal synchronous, immediate
 * @sa Convert2SystemException, SYSTEM_EXCEPTION_Type
 */
const char* MS_FUSION::SystemExceptionToString(SYSTEM_EXCEPTION_Type exception_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SystemExceptionToString");

    MS_ASSERT((exception_type > SYSTEM_EXCEPTION_TYPE_UNDEF) &&
	      (exception_type < SYSTEM_EXCEPTION_TYPE_LAST));

    switch (exception_type)
    {
	case SYSTEM_EXCEPTION_TYPE_UNDEF:
	    return "SYSTEM_EXCEPTION_TYPE_UNDEF";
	case SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION:
	    return "SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION";
	case SYSTEM_EXCEPTION_TYPE_FS_LOW_DISK_SPACE:
	    return "SYSTEM_EXCEPTION_TYPE_FS_LOW_DISK_SPACE";
	case SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR:
	    return "SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR";
	case SYSTEM_EXCEPTION_TYPE_DISK_WRITE_FAILURE:
	    return "SYSTEM_EXCEPTION_TYPE_DISK_WRITE_FAILURE";
	case SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE:
	    return "SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE";
	case SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW:
	    return "SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW";
	case SYSTEM_EXCEPTION_TYPE_FAILED_TO_READ_FROM_FILE:
	    return "SYSTEM_EXCEPTION_TYPE_FAILED_TO_READ_FROM_FILE";
	case SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR";
#ifdef ENABLE_BDL
case SYSTEM_EXCEPTION_TYPE_REMUX_RESET_NEEDED:
		return "SYSTEM_EXCEPTION_TYPE_REMUX_RESET_NEEDED";
#endif

	case SYSTEM_EXCEPTION_TYPE_HTTP_400_BAD_REQUEST:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_400_BAD_REQUEST";
	case SYSTEM_EXCEPTION_TYPE_HTTP_401_UNAUTHORIZED:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_401_UNAUTHORIZED";
	case SYSTEM_EXCEPTION_TYPE_HTTP_403_FORBIDDEN:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_403_FORBIDDEN";
	case SYSTEM_EXCEPTION_TYPE_HTTP_404_NOT_FOUND:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_404_NOT_FOUND";
	case SYSTEM_EXCEPTION_TYPE_HTTP_405_METHOD_NOT_ALLOWED:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_405_METHOD_NOT_ALLOWED";
	case SYSTEM_EXCEPTION_TYPE_HTTP_406_NOT_ACCEPTABLE:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_406_NOT_ACCEPTABLE";
	case SYSTEM_EXCEPTION_TYPE_HTTP_407_PROXY_AUTHENTICATION_REQUIRED:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_407_PROXY_AUTHENTICATION_REQUIRED";
	case SYSTEM_EXCEPTION_TYPE_HTTP_408_REQUEST_TIMEOUT:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_408_REQUEST_TIMEOUT";
	case SYSTEM_EXCEPTION_TYPE_HTTP_409_CONFLICT:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_409_CONFLICT";
	case SYSTEM_EXCEPTION_TYPE_HTTP_410_GONE:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_410_GONE";
	case SYSTEM_EXCEPTION_TYPE_HTTP_411_LENGTH_REQUIRED:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_411_LENGTH_REQUIRED";
	case SYSTEM_EXCEPTION_TYPE_HTTP_412_PRECONDITION_FAILED:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_412_PRECONDITION_FAILED";
	case SYSTEM_EXCEPTION_TYPE_HTTP_413_REQUEST_ENTITY_TOO_LARGE:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_413_REQUEST_ENTITY_TOO_LARGE";
	case SYSTEM_EXCEPTION_TYPE_HTTP_414_REQUEST_URI_TOO_LONG:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_414_REQUEST_URI_TOO_LONG";
	case SYSTEM_EXCEPTION_TYPE_HTTP_415_UNSUPPORTED_MEDIA_TYPE:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_415_UNSUPPORTED_MEDIA_TYPE";
	case SYSTEM_EXCEPTION_TYPE_HTTP_416_REQUESTED_RANGE_NOT_SATISFIABLE:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_416_REQUESTED_RANGE_NOT_SATISFIABLE";
	case SYSTEM_EXCEPTION_TYPE_HTTP_417_EXPECTATION_FAILED:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_417_EXPECTATION_FAILED";
	case SYSTEM_EXCEPTION_TYPE_HTTP_500_INTERNAL_SERVER_ERROR:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_500_INTERNAL_SERVER_ERROR";
	case SYSTEM_EXCEPTION_TYPE_HTTP_501_NOT_IMPLEMENTED:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_501_NOT_IMPLEMENTED";
	case SYSTEM_EXCEPTION_TYPE_HTTP_502_BAD_GATEWAY:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_502_BAD_GATEWAY";
	case SYSTEM_EXCEPTION_TYPE_HTTP_503_SERVICE_UNAVAILABLE:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_503_SERVICE_UNAVAILABLE";
	case SYSTEM_EXCEPTION_TYPE_HTTP_504_GATEWAY_TIMEOUT:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_504_GATEWAY_TIMEOUT";
	case SYSTEM_EXCEPTION_TYPE_HTTP_505_HTTP_VERSION_NOT_SUPPORTED:
	    return "SYSTEM_EXCEPTION_TYPE_HTTP_505_HTTP_VERSION_NOT_SUPPORTED";
	case SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_ERROR:
	    return "SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_ERROR";
	case SYSTEM_EXCEPTION_TYPE_NETWORK_SOCKET_ERROR:
	    return "SYSTEM_EXCEPTION_TYPE_NETWORK_SOCKET_ERROR";
	case SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT:
	    return "SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT";
	case SYSTEM_EXCEPTION_TYPE_CONNECTION_LOST:
	    return "SYSTEM_EXCEPTION_TYPE_CONNECTION_LOST";
	case SYSTEM_EXCEPTION_TYPE_ES_NOT_AVAILABLE:
	    return "SYSTEM_EXCEPTION_TYPE_ES_NOT_AVAILABLE";
	case SYSTEM_EXCEPTION_TYPE_IPTV_SOCKET_ERROR:
	    return "SYSTEM_EXCEPTION_TYPE_IPTV_SOCKET_ERROR";
	case SYSTEM_EXCEPTION_TYPE_IPTV_STREAMING_ERROR:
	    return "SYSTEM_EXCEPTION_TYPE_IPTV_STREAMING_ERROR";
	case SYSTEM_EXCEPTION_TYPE_STREAM_BUFFER_THRESHOLD_CROSSED:
	    return "SYSTEM_EXCEPTION_TYPE_STREAM_BUFFER_THRESHOLD_CROSSED";
	case SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED:
	    return "SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED";
	case SYSTEM_EXCEPTION_TYPE_MISSING_AUDIO_PID:
	    return "SYSTEM_EXCEPTION_TYPE_MISSING_AUDIO_PID";
	case SYSTEM_EXCEPTION_TYPE_LAST:
	    return "SYSTEM_EXCEPTION_TYPE_LAST";
	default:
	    MS_ASSERT_ZERO("SYSTEM_EXCEPTION not recognized by MS");
	    break;
    }

    return "SYSTEM_EXCEPTION not recognized";
}

#endif /* end of #if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


#ifdef ENABLE_STREAM_TO_NETWORK

SYSTEM_STATUS MS_FUSION::MsmNetworkInit(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_MsmNetworkInit");
    XDEBUG_TRACE1_0("in");
    return MSM_NETWORK_STATUS_OK;
}

SYSTEM_STATUS MS_FUSION::MsmNetworkTerm(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_MsmNetworkTerm");
    XDEBUG_TRACE1_0("in");
    return MSM_NETWORK_STATUS_OK;
}

SYSTEM_STATUS MS_FUSION::NotifyStatus(
        HTTPSERVER_API_Connection_t conn,
        void * cookie,
        SYSTEM_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_NotifyStatus");

    MS_MIL_DBG_2("-MS_API- notify status for cookie=0x%x  and  httpserver_handle=0x%x",
		 cookie, conn);

#ifdef ENABLE_STREAM_TO_NETWORK
    MS_REQUEST  msg;
    memset((void*)&msg, 0, sizeof(msg));

    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_REQ_TYPE_HTTP_REQ_STATUS;

    msg.u.http_req_status.cookie            = cookie;
    msg.u.http_req_status.req_status        = status;
    msg.u.http_req_status.httpserver_handle = conn;

    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(FusionAPIEventMgrCallback, NULL, &msg, sizeof(msg));

    return MSM_NETWORK_STATUS_OK;
#else
    return MSM_NETWORK_STATUS_ERROR;
#endif
}

#ifdef ENABLE_TRANSCODING
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_FUSION::NetAppInfoUpdated(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("NetAppInfoUpdated");
	XDEBUG_TRACE1_1("Status %d", result);
}

void MS_FUSION::NetTranscodeGrowingStatusUpdated(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("NetTranscodeGrowingStatusUpdated");
	XDEBUG_TRACE1_1("Status %d", result);
}
#endif /*ENABLE_TRANSCODING*/
#endif //ENABLE_STREAM_TO_NETWORK

extern "C"
{
MS_STATUS MS_FUSION_InitInternal(void)
{
    return MS_FUSION::InitInternal();
}

MS_STATUS MS_FUSION_InitExternalActiveLevel(void)
{
    return MS_FUSION::InitExternalActiveLevel();
}

MS_STATUS MS_FUSION_InitExternalPVRLevel(void)
{
    return MS_FUSION::InitExternalPVRLevel();
}

MS_STATUS MS_FUSION_Term(void)
{
    return MS_FUSION::Term();
}

void MS_FUSION_SetStreamPlayInfo(
    _in_ MCM_MEDIACONN_HANDLE 	 h_media_connection,
    _in_ XI64                    stream_offset,
    _in_ SYSTEMLOCATOR_Handle    vfile_locator)
{
    return MS_FUSION::SetStreamPlayInfo(
	h_media_connection,
	stream_offset,
	vfile_locator);
}

MS_STATUS MS_FUSION_ParseFullFileNameFromShrecLocator(    _in_ SYSTEMLOCATOR_Handle  locator,
						     _in_ unsigned int          buf_size,
						     _out_ char                 *file_name)
{
    return MS_FUSION::ParseFullFileNameFromShrecLocator(locator,buf_size,file_name);
}
}

