/*
  Copyright (c) 2017: Cisco Systems Limited
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Systems Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Systems Limited.
  Use of this material without an express licence from Cisco Systems Limited.
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/** @addtogroup abrsrc_async abr_src
 * @{
 */
/**
 *
 * @file   abrsrc_async.cpp
 * @author ashok jain
 * @date   Thu Feb 17 11:54:26 2017
 *
 * @brief - This file is used For HLS contnet playback . doing following tasks
 *         1. - Creating FLM or fusion net layer  object to initiate async download.
 *         2. - ABR Async does not has support for Smooth Streaming/PLAY ready related code but DASH may  *             required some part it so keeping as it is.
 *         3. - DRM data preprocessing
 *         4. - Data delvery (pumping)
 *         5. - CMD buffer allocation
 *         6. - ABRAsync HTTPC interface
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/abr_src.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL
   #define XDEBUG_CONFIG_COMPILE_LEVEL 7  */

/* system include files */
#include <string.h>    /* for using the 'memset' function */

/* project include files */
extern "C"
{
#include "ms_port.h" /* for msync */
#include "ms_xdebug.h"
#include "graphs.h"
#include "config_mgr.h"
#include "xt_t048.h"
}

/* utility code for integration - must be defined before including the HPP */
//#define DUMP_I_FRAME_DATA_DELIVERY 1

//#define DUMP_I_FRAME_DATA_FLM 1


#include "timer.hpp"
#include "event_mgr.hpp"
#include "memory_mgr.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#include "item.hpp"
#include "abrsrc_async.hpp"
#include "abrdownloader.hpp"

#include "ms_common.hpp"
#ifdef ENABLE_SMOOTH_STREAMING
#ifdef SYSTEM_TYPE_FUSION
#include "dli_server.hpp"
#endif
#endif
#include "cmd_manager.hpp"

#if defined (ABR_FUSION_TYPE) || defined (ENABLE_CURL_NET_LAYER)
#include "fusion_http_net_layer.hpp"
#elif defined (ABR_EVOLUTIOIN_TYPE)
#include "flm_net_layer.hpp"
#endif
#ifdef MS_ENABLE_LOCAL_NET_LAYER
#include "local_net_layer.hpp"
#endif
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
#include "drm_vgc_client.hpp"
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA || DRM_MS_PLAYREADY */

#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
#include "drm_hardening_client.hpp"
#endif

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ABRSRC_ASYNC_FILE_ID, "ABRSRC_ASYNC");


#define RETRIEVE_PTS_INTERVAL 100 /* each RETRIEVE_PTS_INTERVAL milli secoonds this filter will retrieve PTS from the drivers */

#define FIRST_BURST_IN_MILLI 2000

#define DELAY_START_IN_MILLI 1000

#define ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE 752*1024 /*752KB*/

#define MILLISECONDS_IN_SECOND 1000

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ABR_CALLBACKS	ABRSRC_ASYNC_FILTER::AbrCallbacks;

/* Semaphors to hold ABR lib in buffering, pumping or freeing an object buffer
   until the async actions are done */
void*	ABRSRC_ASYNC_FILTER::m_HoldAbrBufferingSem;
void*	ABRSRC_ASYNC_FILTER::m_HoldAbrPumpingSem;
void*	ABRSRC_ASYNC_FILTER::m_HoldAbrPTSCallbackSem;
void*   ABRSRC_ASYNC_FILTER::m_HoldAbrCancellingSem;
void*	ABRSRC_ASYNC_FILTER::m_HoldAbrRefreshStreamSem;
void*	ABRSRC_ASYNC_FILTER::m_HoldAbrRenderDataSem;

XBOOL   ABRSRC_ASYNC_FILTER::m_IsPumpingSemTaken;
XBOOL   ABRSRC_ASYNC_FILTER::m_IsBufferingSemTaken;
XBOOL	ABRSRC_ASYNC_FILTER::m_IsCancellingSemTaken;
XBOOL	ABRSRC_ASYNC_FILTER::m_IsRenderingSemTaken;

/* values to be read from config file */
XULONG  ABRSRC_ASYNC_FILTER::SmoothStreamingBufferSize;
XULONG  ABRSRC_ASYNC_FILTER::SmoothStreamingDownloadBufferSize;
XULONG 	ABRSRC_ASYNC_FILTER::MaxIframesToInjectInHLSTrickModes;
XULONG  ABRSRC_ASYNC_FILTER::MaxAsyncNetworkReaderObject;
XULONG  ABRSRC_ASYNC_FILTER::MinHorizontalResInHLS;
XULONG  ABRSRC_ASYNC_FILTER::MaxHorizontalResInHLS;
XULONG  ABRSRC_ASYNC_FILTER::MinVerticalResInHLS;
XULONG  ABRSRC_ASYNC_FILTER::MaxVerticalResInHLS;
XLONG  ABRSRC_ASYNC_FILTER::AbrAfterChangeTuneTime;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<< ABRSRC interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS ABRSRC_ASYNC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRSRC_Init");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* load configuration from MS.CFG */
    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    memset(&AbrCallbacks, 0, sizeof(AbrCallbacks));
    /* setting the functions to be called back by ABR */
    AbrCallbacks._handleData			  = ABRDataCallback;

#ifdef ALTERNATE_AUDIO_SUPPORT
    AbrCallbacks._demux._handleAllPes =     ABRHandleALLPesCallback;
#endif

    AbrCallbacks._renderData                      = ABRRenderDataCallback;
    AbrCallbacks._startOfChunk			  = ABRStartChunkCallback;
    AbrCallbacks._startOfContent		  = ABRStartOfContentCallback;
    AbrCallbacks._endOfChunk			  = ABREndChunkCallback;
    AbrCallbacks._statusCatcher		  = ABRStatusCatcherCallback;
    AbrCallbacks._network._startOfAssetDownload    = ABRStartOfAssetDownloadCallback;
    AbrCallbacks._network._handleAssetDetailChange    = ABRAssetDetailCallback;
    AbrCallbacks._handleIndexingRetrievalError = ABRPointerFileRetrivalError;
    AbrCallbacks._handleContentRetrievalError = ABRContentRetrivalError;
    AbrCallbacks._handleStreamingReady		  = ABRStreamingReadyCallback;
    AbrCallbacks._handleDeliveryModeChangeCompleteNotification = ABRDeliveryModeChamgeCompletedCallback;
    AbrCallbacks._getLastDisplayPts		  = ABRGetPTSCallBack;
    AbrCallbacks._refreshSubchannels		  = ABRRefreshSubChannelsCallback;
    AbrCallbacks._handleInitialContentUnavailable = ABRChunkLossOnFirstChunkCallback;
    AbrCallbacks._endOfContent		  = ABREndOfContentCallback;	/* EOF. Expected in case of VOD */
    AbrCallbacks._handleReviewBufferExpiring	  = ABRHandleReviewBufferExpiringCallback;
    AbrCallbacks._handleStatistics		  = ABRExposeStatusCallback;

#if defined(ALTERNATE_AUDIO_SUPPORT) || defined(ENABLE_SMOOTH_STREAMING) /* Enabled only Alt Audio or Smooth Streaming*/
    AbrCallbacks._refreshStreams                  = ABRRefreshStreamCallback; /* let MS the option to selecl the desired components from in the stream */
#endif
    AbrCallbacks._handleFlushCompleteNotification = ABRStopAsynchronousDone;

    AbrCallbacks._download._persistFullManifest             = ABRPersistFullManifestCallback;
    AbrCallbacks._download._persistFullSegment              = ABRPersistFullSegmentCallback;
    /* a semaphore to hold the ABR callback until MS
       is done with the data injection (data was read on all of the data reported) */
    MS_PORT_CreateSemaphore(&m_HoldAbrBufferingSem, 0); /* created locked */
    /* a semaphore to hold the ABR call to retrive chunk from the network until MS
       is done with the chunhk retrieval (ABR call is sync and the network data retrival is async) */
    MS_PORT_CreateSemaphore(&m_HoldAbrPumpingSem, 0); /* created locked */
    /* a semaphore to lock the calback of ABR to get the PTS until we're done (async action in the CDI_server thread) */
    MS_PORT_CreateSemaphore(&m_HoldAbrPTSCallbackSem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&m_HoldAbrCancellingSem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&m_HoldAbrRefreshStreamSem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&m_HoldAbrRenderDataSem, 0); /* created locked */

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandlePrepareBufferJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_ABR_SESSION,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandleOpenABRSessionJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_ABR_URI,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandleSetAbrUriJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_ABR_SESSION,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandleStartABRSessionJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_PACKET_SIZE,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandleSetPacketSizeJob);
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_ABR_ADJUST_BUFFERS,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandleAbrAdjustBuffers);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_UPDATE_INITIAL_FILE_OFFSET,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandleUpdateInitialFileOffsetJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_ALLOCATE_CMD_BUFFER,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandleAllocateCMDBufferJob);
    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_INITIAL_PENDING_SPEED,
				   E_MS_FILTER_TYPE_ABRSRC_ASYNC,
				   HandleSetInitialPendingSpeedJob);

#if defined (ABR_FUSION_TYPE) || defined (ENABLE_CURL_NET_LAYER)
    FUSION_HTTP_NET_LAYER::Init();
#elif defined (ABR_EVOLUTIOIN_TYPE)
    FLM_NET_LAYER::Init();
#endif

#ifdef MS_ENABLE_LOCAL_NET_LAYER
    XDEBUG_TRACE1_0("Calling LOCAL_NET_LAYER::Init()");
    LOCAL_NET_LAYER::Init();
#endif
    XDEBUG_TRACE3_0("init completed");

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void ABRSRC_ASYNC_FILTER::Term(void)
{
}

/*===========================================================================*/
/**
 * @brief called in init time to declare the memory of all of the objects used by this filter
 * @pre
 *
 * @param num_instances num of created instances from this filter
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
MS_STATUS ABRSRC_ASYNC_FILTER::DeclareMemory(int num_instances)
{
    MS_STATUS ms_status = MS_STATUS_OK;

#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined(DRM_MS_PLAYREADY)
    ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(DRM_VGC_CLIENT), MAX_DRM_VGC_CLIENT_INSTANCE*num_instances);
#endif

#ifdef ENABLE_SMOOTH_STREAMING
    if( SmoothStreamingBufferSize > 0 )
    {
	ms_status = MEMORY_MGR::DeclareNeededMemory(
	    SmoothStreamingBufferSize, num_instances);
    }
    if( SmoothStreamingDownloadBufferSize > 0 )
    {
	ms_status = MEMORY_MGR::DeclareNeededMemory(
	    SmoothStreamingDownloadBufferSize, num_instances);
    }
#endif

    /* allocating memory for the pointer file buffer */
    ms_status = MEMORY_MGR::DeclareNeededMemory(MANIFEST_FILE_MAX_SIZE, MaxAsyncNetworkReaderObject * num_instances);

    ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(ABR_DOWNLOADER_ENTRY)*MaxAsyncNetworkReaderObject,num_instances);

    ms_status = ABR_DOWNLOADER::DeclareMemory(num_instances,MaxAsyncNetworkReaderObject);

#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
	ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(DRM_HARDENING_CLIENT), num_instances);
	ms_status = DRM_HARDENING_CLIENT::DeclareMemory(num_instances);
#endif

    return ms_status;
}

/*===========================================================================*/
/**
 * @brief constructor of this filter
 * @pre
 * Note: Constructor assumes we use custom "new" function that clears memory
 * @param p_item
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
ABRSRC_ASYNC_FILTER::ABRSRC_ASYNC_FILTER(_in_ ITEM     *p_item) : MS_FILTER(p_item), MS_SRC_PUSH()
{

    XDEBUG_DEFINE_FUNC_INFO("ABRSRC_ASYNC_Construct");

    XDEBUG_TRACE3_0("in");

    XDEBUG_TRACE1_1("this=%x", this);

    m_type =     E_MS_FILTER_TYPE_ABRSRC_ASYNC;

    /* set the initial item */
    m_p_item = p_item;

    /* reset this object members */
    m_p_attached_dest  = (MS_DEST_PUSH*)NULL;
    m_p_video_dest     = (MS_DEST_PUSH*)NULL;
    m_p_audio_dest     = (MS_DEST_PUSH*)NULL;
    m_p_subtitles_dest = (MS_DEST_PUSH*)NULL;
    m_pump_fsm_state		    = E_PUMP_FSM_STATE_IDLE;
    m_pmt_fsm_state                 = E_PMT_FSM_STATE_STREAMING_NOT_READY;

    /* set initial values to this class memberts */
    m_ms_abr_streaming_mode            = MS_ABR_STREAMING_MODE_INVALID;
    m_current_downloaded_chunk_size = 0;
    m_push_threshold		    = 0;
    m_abr_session		    = NULL;
    m_p_drm_client             		= NULL;
#ifdef ALTERNATE_AUDIO_SUPPORT
    m_p_drm_client_audio			= NULL;
    m_is_drm_client_config_requested = XFALSE;
    m_is_drm_client_audio_config_requested = XFALSE;
    m_is_drm_client_unconfig_requested = XFALSE;
#endif
    m_cmd_original_buffer           = NULL;
    m_cmd_buffer                    = NULL;
    m_cmd_buffer_size               = 0;
    m_should_flush_cmd_before_dma   = XFALSE;
    m_bytes_waiting_data_was_read   = 0;
    m_current_speed                 = 0;
    m_is_buffering_enabled          = XTRUE;
    m_is_downloading_pointer_file   = XFALSE;
    m_is_edge_of_content	    = XFALSE;
    m_is_end_of_file	    = XFALSE;
    m_is_tracking_underflow         = XFALSE;
    m_destroying_session            = XFALSE;
    m_abr_session_started           = XFALSE;
    m_abr_session_created           = XFALSE;
    m_is_in_tune_time               = XTRUE;
    m_is_ts_quantum_required         = XTRUE;  /* will be set to false later if we're dealing with non TS data or if for some other reason not TS quantum requiered */
    m_should_release_cancel_sem   = XFALSE;
    m_is_pending_set_position_req = XFALSE;
    m_is_pending_set_speed_req	  = XFALSE;
    m_is_initial_set_speed_pending = XFALSE;
    /* initial state is in stop mode and streaming is not yet ready to be delivered */
    m_is_streaming_ready            = XFALSE;
    m_abr_data_delivery_stopped     = XTRUE;
    /* indicates if we're in a chunk loss status now */
    m_is_chunk_loss_reported = XFALSE;

    m_in_set_position_anable_injection = XFALSE;
    m_is_waiting_cw_after_set_position = XFALSE;

    m_asset_info.asset_type = MS_ABR_ASSET_TYPE_INVALID;
    m_asset_info.asset_duration_ms = -1;
    m_asset_info.is_tm_available = 0;

    m_empty_buffres_destinations_bitmask = E_EMPTY_BUFFER_DEST_NO_DEST;

    /* non TS related members resets*/
    m_abr_components_bitmask = 0;
    m_video_stream_id = -1;
    m_audio_stream_id = -1;
    m_subtitles_stream_id = -1;
    m_was_non_ts_components_event_raised = XFALSE;
    m_was_non_ts_sub_channels_list_received = XFALSE ;
    m_rendering_started = XFALSE;
    m_p_smooth_streaming_buffer = NULL;
    m_decoders_requested_to_start_if_full = XFALSE;

    /* segmented download data members */
    m_required_destination_alignment = 0 ;
    m_p_not_aligned_download_buffer = NULL ;
    XI64SetLong(&m_segmented_download_offset_in_file,0,0);

    m_initial_position_ref_point = MS_REF_POINT_START;
    m_initial_position = 0;

    m_latest_missed_chunk_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
    m_latest_pointer_file_aquision_status = MS_STATUS_OK;
    /* zerowing the PTS member */
    XI64SetLong(&m_pts, 0, 0);

    memset(&m_decrypt_chunk_info,0, sizeof(m_decrypt_chunk_info));
    memset(&m_speed_info, 0,sizeof(ABR_SPEED_INFO));
    memset(&m_decryption_restrictions, 0,sizeof(DECRYPTION_RESTRICTIONS));
    memset(&m_position_info, 0,sizeof(ABR_POSITION_INFO));
    memset(&m_non_ts_components, 0, sizeof(MS_USER_CONTENT_COMPONENTS));
    memset(&m_drm_license_identifier, 0, sizeof(DRM_CLIENT::DRM_IDENTIFIER));
    memset(&m_device_instance, 0, sizeof(DeviceInstance));
    memset(&m_sub_channels_info, 0, sizeof(MS_NON_TS_RESOLUTION_BITRATE));
    memset(&m_abr_preprocess_info, 0, sizeof(ABR_PREPROCESS_INFO)*MAX_DRM_VGC_CLIENT_INSTANCE);

    m_empty_buffers_reason = E_EMPTY_BUFFERS_REASON_INVALID;

    m_update_non_ts_components_done_cb = NULL;

    m_set_position_delay_start_timer.Construct(InternalSetPositionDelayStartTimerCallback, (void*)this);

    m_stop_called_timer.Construct(ExitCheckTimeoutCallback, (void*)this);

    /* init packets_number_counter with "1"  so the first packet number in the first chunk will be '1'*/
    XI64Set(&m_packets_number_counter,
	    &ms_one64);

    m_IsBufferingSemTaken = XFALSE; /* mark that the buffering sem is not yet taken */
    m_IsPumpingSemTaken = XFALSE; /* mark that the pumping sem is not yet taken */
    m_IsCancellingSemTaken = XFALSE; /* mark that the cancel download sem is not yet taken */
    m_IsRenderingSemTaken = XFALSE; /* mark that the rendering sem is not yet taken */

    m_bitrate = 0;
    m_is_bitrate_limitation_valid = XFALSE; /* Mark that m_bitrate is not valid */
    /*construction of the network reader object can be done only after we have the URL */

    m_opened_session_count = 0;

    for(int i=0;i < MaxAsyncNetworkReaderObject; i++)
    {
	m_p_aligned_manifest_buffer[i] = NULL;
    }

    m_p_subtitle_data_buffer = NULL;

    m_p_aligned_subtitle_buffer = NULL;

#ifdef ALTERNATE_AUDIO_SUPPORT
    m_audio_ts_buffer_length = 0;
    m_audio_ts_buffer = NULL;
#endif

#ifdef DUMP_I_FRAME_DATA_FLM
    iframedump_file_fd_for_flm = 0;
    iframedump_file_fd_for_flm = open("/NDS/bin/dump_flm.TS", O_RDWR|O_CREAT);
    XDEBUG_TRACE1_1("ABR_TM_FLM_DUMP file_fd to send to NFS is %d ", iframedump_file_fd_for_flm);
#endif

#ifdef ENABLE_ABR_USE_STREAM_FLAGS
    memset(&m_read_needed_info,0,sizeof(DEST_PUSH_READ_NEEDED_INFO));
#endif

#ifdef DUMP_I_FRAME_DATA_DELIVERY
    iframedump_file_fd_for_delivery = 0;
    iframedump_file_fd_for_delivery = open("/NDS/bin/dump_abr_delivery.TS", O_RDWR|O_CREAT);
    XDEBUG_TRACE1_1("ABR_TM_DELIVERY_DUMP file_fd to send to NFS is %d ", iframedump_file_fd_for_delivery);
#endif

#ifdef DUMP_AUDIO_TS_DATA
    audio_file_fd_for_ts = 0;
    audio_file_fd_for_ts = open("/NDS/bin/dump_audiots.TS", O_RDWR|O_CREAT);
    XDEBUG_TRACE1_1("AudioTS file_fd is %d ", audio_file_fd_for_ts);

    audio_file_fd_for_es = 0;
    audio_file_fd_for_es = open("/NDS/bin/dump_audioes", O_RDWR|O_CREAT);
    XDEBUG_TRACE1_1("AudioES file_fd is %d ", audio_file_fd_for_es);
#endif


#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS

    m_pid_restamping_active = false;

    memset(&m_present_demux_config, 0, sizeof(m_present_demux_config));

    m_present_demux_config.is_first_pmt_raised = false;

    memset(&m_parsed_pmt, 0, sizeof(m_parsed_pmt));

#endif /* MS_RESTAMP_PID_IN_TS_FOR_HLS  */

    m_p_drm_hardening_client = NULL;

    return;
}

/*===========================================================================*/
/**
 * @brief destructor of this filter
 * @pre
 *
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
ABRSRC_ASYNC_FILTER::~ABRSRC_ASYNC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("ABRSRC_ASYNC_Destruct");

    XDEBUG_TRACE1_0("in");

    /* freeing the subtitle data buffer memory if needed */
    if (m_p_subtitle_data_buffer != NULL)
    {
        MEMORY_MGR::free(m_p_subtitle_data_buffer);
    }

    if (m_abr_downloaded_entries != NULL)
    {
        for (int i = 0;i<MaxAsyncNetworkReaderObject;i++)
        {
            /*call destructor for abr_downloader object*/
            if(m_abr_downloaded_entries[i].abr_downloader != NULL)
            {
                m_abr_downloaded_entries[i].abr_downloader->~ABR_DOWNLOADER();
            }
            /* free every allocated abr_downloader_inplace buffer */
            if(m_abr_downloaded_entries[i].p_abr_downloader_inplace != NULL)
            {
                MEMORY_MGR::free(m_abr_downloaded_entries[i].p_abr_downloader_inplace);
            }
            /* freeing the pointer file buffer memory if needed */
            if (m_p_aligned_manifest_buffer[i] != NULL)
            {
                MEMORY_MGR::free(m_p_aligned_manifest_buffer[i]);
            }
        }

        MEMORY_MGR::free(m_abr_downloaded_entries);
        m_abr_downloaded_entries = NULL;
    }


#ifdef DUMP_I_FRAME_DATA_DELIVERY
    XDEBUG_TRACE1_0("calling fsync on the delivery dump file");
    fsync(iframedump_file_fd_for_delivery);
    XDEBUG_TRACE1_0("calling close on the delivery dump file");
    close(iframedump_file_fd_for_delivery);
#endif

#ifdef DUMP_I_FRAME_DATA_FLM
    XDEBUG_TRACE1_0("calling fsync on the FLM dump file");
    fsync(iframedump_file_fd_for_flm);
    XDEBUG_TRACE1_0("calling close on the FLM dump file");
    close(iframedump_file_fd_for_flm);
#endif

#ifdef DUMP_AUDIO_TS_DATA
    XDEBUG_TRACE1_0("calling fsync on the audio TS dump file");
    fsync(audio_file_fd_for_ts);
    XDEBUG_TRACE1_0("calling close on the audio TS dump file");
    close(audio_file_fd_for_ts);

    XDEBUG_TRACE1_0("calling fsync on the audio ES dump file");
    fsync(audio_file_fd_for_es);
    XDEBUG_TRACE1_0("calling close on the audio ES dump file");
    close(audio_file_fd_for_es);
#endif

    if (m_set_position_delay_start_timer.IsSet() == XTRUE)
    {
        m_set_position_delay_start_timer.Cancel();
    }

    if (m_p_drm_client != NULL)
    {
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
        m_p_drm_client->~DRM_CLIENT();
#endif
        MEMORY_MGR::free(m_p_drm_client);
    }

#ifdef ALTERNATE_AUDIO_SUPPORT
    if (m_p_drm_client_audio != NULL)
    {
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
        m_p_drm_client_audio->~DRM_CLIENT();
#endif
        MEMORY_MGR::free(m_p_drm_client_audio);
    }
#endif /* ALTERNATE_AUDIO_SUPPORT */

    m_set_position_delay_start_timer.~TIMER();

    m_stop_called_timer.~TIMER();


#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
    if ( m_p_drm_hardening_client != NULL)
    {
        m_p_drm_hardening_client->~DRM_CLIENT();
        MEMORY_MGR::free(m_p_drm_hardening_client);
    }
#endif /* MS_ENABLE_HLS_CLEARKEY_DRM */

    XDEBUG_TRACE1_0("end");
    return;
}

/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::AttachFilter(_in_ ITEM                  *p_item,
				 _in_ ATTACH_FILTER_TYPE    type,
				 _in_ void                  *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER           *p_other_filter;
    MS_DEST_PUSH        *p_other_dest_push;

    switch(type)
    {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(
		p_item,
		E_ATTACH_SOURCE_PUSH,
		(MS_SRC_PUSH*)this);
	    break;

	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(
		p_item,
		this);
	    break;

	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid attach filter type");
	    break;
    }/* switch */

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::DetachFilter(_in_ ITEM                  *p_item,
				 _in_ ATTACH_FILTER_TYPE    type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch(type)
    {
	case E_ATTACH_DEST_FILTER:
	    DetachDest(p_item);
	    break;

	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid detach filter type");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ABRSRC_ASYNC_FILTER::GetSource(_in_ ITEM         *p_item)
{
    return (MS_FILTER *)NULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ABRSRC_ASYNC_FILTER::GetDest(_in_ ITEM         *p_item)
{
    if(m_p_attached_dest != NULL)
    {
	return m_p_attached_dest->DestPushCast2Filter();
    }
    else
    {
	return (MS_FILTER *)XNULL;
    }
}

/*<<<<<<<<<<<<<<<<<<<< src push interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::AttachDest(_in_ ITEM	*p_item,
			       _in_ MS_DEST_PUSH   *p_dest)
{
    m_p_attached_dest = p_dest;
}

/*---------------------------------------------------------------------------*/
void  ABRSRC_ASYNC_FILTER::AttachVideoDest(MS_DEST_PUSH *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachVideoDest");

    XDEBUG_TRACE1_2("Attaching video dest %p to abrsrc %p",p_dest_filter, this);

    m_p_video_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void  ABRSRC_ASYNC_FILTER::AttachAudioDest(MS_DEST_PUSH *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachAudioDest");

    XDEBUG_TRACE1_2("Attaching audio dest %p to abrsrc %p",p_dest_filter, this);

    m_p_audio_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void  ABRSRC_ASYNC_FILTER::AttachSubtitlesDest(MS_DEST_PUSH *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachSubtitlesDest");

    XDEBUG_TRACE1_2("Attaching subtitles dest %p to abrsrc %p",p_dest_filter, this);

    m_p_subtitles_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::DetachDest(_in_ ITEM           *p_item)
{
    m_p_attached_dest = (MS_DEST_PUSH*)NULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ABRSRC_ASYNC_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::Command(_in_ MS_DEST_PUSH     *p_caller,
			    _in_ const SRC_CMD	*p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");


    ITEM_EVENT	item_event;

    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag <= E_SRC_CMD_LAST_TAG));

    switch (p_command->tag)
    {
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    if (IsEOFCondition())
	    {
		/* set the edge of file status in the Item */
		m_p_item->SetEofStatus(XTRUE,
				       XBOOLIFY(!m_is_end_of_file));

		/* now raise event to client */
		XDEBUG_TRACE1_1("abrsrc raises edge of file "
				"notification is_end_of_file=%d",
				m_is_end_of_file);
		item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
		item_event.u.edge_reached.is_end_of_file =
		    m_is_end_of_file;
		m_p_item->RaiseEvent(&item_event);
	    }
	    else
	    {
		if(IsUnderflowCondition())
		{
		    PumpingFsm(E_PUMP_FSM_EVENT_UNDERFLOW, NULL);
		}
	    }
	    break;
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	    PumpingFsm(E_PUMP_FSM_EVENT_FRAME_DECODED, NULL);
	    break;
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    m_required_destination_alignment = p_command->data.read_requirements_info.alignment_bytes ;
	    XDEBUG_TRACE1_1("destination alignment=%lu", m_required_destination_alignment);
	    break;
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	    break;
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	default:
	    XDEBUG_ERR1_1("Invalid command  in abrsrc %d", p_command->tag);
	    MS_ASSERT_ZERO("Invalid command in abrsrc");
	    break;
    }
    return;


}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::QueryProp(_in_     MS_DEST_PUSH     *p_caller,
			      _in_out_ SRC_PUSH_QUERY   *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	    break;
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
	    /*
	     * Invalid query
	     */
	    MS_ASSERT_ZERO("Invalid query in abrsrc");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::SetThreshold(_in_ MS_DEST_PUSH    *p_caller,
				 _in_ XULONG          size)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushSetThreshold");

    /* make sure push threshold is only set once.
       If given size is zero, unset the previous threshold */
    if ((m_push_threshold > 0) && (size != 0))
    {
	MS_ASSERT_ZERO("abrsrc threshold is already set");
    }

    m_push_threshold = size;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::DataWasRead( _in_ MS_DEST_PUSH                *p_caller,
				 _in_ MS_STATUS                           ms_status,
				 _in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_info)
{
    PUMP_FSM_DATA    pump_fsm_data;

    pump_fsm_data.ms_status		 = ms_status;
    pump_fsm_data.u.p_data_was_read_info = p_info;

    PumpingFsm(E_PUMP_FSM_EVENT_DATA_WAS_READ, &pump_fsm_data);
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::SetABRStreamingMode(MS_ABR_STREAMING_MODE ms_abr_streaming_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("SetABRStreamingMode");

    XDEBUG_TRACE1_1("abr streaming mode was set to %s",AbrStreamingMode2String(ms_abr_streaming_mode));

    m_ms_abr_streaming_mode = ms_abr_streaming_mode;
    m_is_buffering_enabled  = XTRUE;

    if (m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
    {
	XDEBUG_TRACE1_0("disabling the buffering FSM");
	m_is_buffering_enabled = XFALSE;
    }

    if (m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
    {
	XDEBUG_TRACE1_0("going to download non TS data, unset m_is_ts_quantum_required");
	m_is_ts_quantum_required = XFALSE;
    }

    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief public API to be called by a client to select components from the stream in case of non TS content
 * @pre
 *
 * @param abr_components_bitmask indicates which components are selected (a/v/subs)
 * @param video_stream_id
 * @param audio_stream_id
 * @param subtitles_stream_id
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::UpdateNonTsComponentSelection(uint8_t	abr_components_bitmask,
						  XULONG	video_stream_id,
						  XULONG	audio_stream_id,
						  XULONG	subtitles_stream_id,
						  ABRSRC_UPDATE_NON_TS_COMPONENTS_DONE_CB update_selection_cb)
{

    XDEBUG_DEFINE_FUNC_INFO("UpdateNonTsComponentSelection");

    ABR_CALL_REQUEST	abr_call_req;

    /* saving what are the included components (a/v/subs) in a bitmask member */
    m_abr_components_bitmask = abr_components_bitmask;

    if(abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_VIDEO)
    {
	XDEBUG_TRACE1_1("video stream id was updated to %lu", video_stream_id);
	m_video_stream_id = video_stream_id;
    }

    if(abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_AUDIO)
    {
	XDEBUG_TRACE1_1("audio stream id was updated to %lu", audio_stream_id);
	m_audio_stream_id = audio_stream_id;
    }

    if(abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_SUBTITLES)
    {
	XDEBUG_TRACE1_1("subtitles stream id was updated to %lu", subtitles_stream_id);
	m_subtitles_stream_id = subtitles_stream_id;
    }

    MS_ASSERT(update_selection_cb != NULL);
    m_update_non_ts_components_done_cb = update_selection_cb;

    /* trigger ABR to call the Refresh Streams CB, so we can update the selected stream components */
    abr_call_req.type			= ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH;
    abr_call_req.abr_session		= m_abr_session;
    abr_call_req.is_part_of_job         = XFALSE;
    abr_call_req.is_notification_needed = XFALSE;
    SendCommandToAbr(&abr_call_req);

    return;
}

void ABRSRC_ASYNC_FILTER::UpdateBitrate(uint32_t      bitrate)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateBitrate");

    ABR_CALL_REQUEST	abr_call_req;

    m_bitrate = bitrate;
    m_is_bitrate_limitation_valid = XTRUE;
    XDEBUG_TRACE1_1("bitrate was updated to %lu", m_bitrate);

    abr_call_req.type		    = ABR_CALL_REQUEST_TYPE_TRIGGER_SUBCHANNELS_REFRESH;
    abr_call_req.abr_session	    = m_abr_session;
    abr_call_req.is_part_of_job         = XFALSE;
    abr_call_req.is_notification_needed = XFALSE;
    SendCommandToAbr(&abr_call_req);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief used from out of this object to get the abr_session member of this object
 * @pre
 *
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void* ABRSRC_ASYNC_FILTER::GetAbrSession()
{
    return (void*)m_abr_session;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief used by any request from the ABR lib that we want to be executed on the event manager thread
 * @pre
 *
 * @param p_user_data
 * @param p_req the request to be performed on the event manager thread
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::SwitchToEventManager(void    *p_user_data,
					 const NFY_ABR_REQUEST  *p_req)
{

    XDEBUG_DEFINE_FUNC_INFO("SwitchToEventManager");
    XDEBUG_TRACE3_0("in");

    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_user_data,
			  p_req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}

MS_ABR_ASSET_TYPE ABRSRC_ASYNC_FILTER::ConvertAbrAssetTypeToMsABRAssetType(ABR_ASSET_TYPE abr_asset_type)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertAbrAssetTypeToMsABRAssetType");

    switch (abr_asset_type)
    {
	case ABR_ASSET_TYPE_LIVE:
	    return MS_ABR_ASSET_TYPE_LIVE;
	case ABR_ASSET_TYPE_VOD:
	    return MS_ABR_ASSET_TYPE_VOD;
	case ABR_ASSET_TYPE_GROWING_VOD:
	    return MS_ABR_ASSET_TYPE_GROWING_VOD;
	default:
	    MS_ASSERT_ZERO("invalid asset type");
    }
    return MS_ABR_ASSET_TYPE_INVALID;
}

int ABRSRC_ASYNC_FILTER::ConvertMsAbrStopModeToAbrStopMode(int ms_abr_stop_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertMsAbrStopModeToAbrStopMode");

    int ret_val = 0 ;

    XDEBUG_ASSERT(ms_abr_stop_mode != MS_ABR_STOP_MODE_INVALID);

    if (ms_abr_stop_mode & MS_ABR_STOP_MODE_STOP_DELIVERY)
    {
	ret_val |= ABR_STOP_DELIVERY ;
    }
    if (ms_abr_stop_mode & MS_ABR_STOP_MODE_STOP_RECEIPT)
    {
	ret_val |= ABR_STOP_RECEIPT ;
    }
    if (ms_abr_stop_mode & MS_ABR_STOP_MODE_DISCARD_BUFFERED)
    {
	ret_val |= ABR_STOP_DISCARD_BUFFERED ;
    }
    if (ms_abr_stop_mode & MS_ABR_STOP_MODE_DISCARD_METADATA)
    {
	ret_val |= ABR_STOP_DISCARD_METADATA ;
    }
    if (ms_abr_stop_mode & MS_ABR_STOP_MODE_ASYNCHRONOUS)
    {
	ret_val |= ABR_STOP_ASYNCHRONOUS ;
    }
    if (ms_abr_stop_mode & MS_ABR_STOP_MODE_STOP_MOSTLY)
    {
	ret_val |= ABR_STOP_MOSTLY ;
    }
    if (ms_abr_stop_mode & MS_ABR_STOP_MODE_STOP_MOSTLY)
    {
	ret_val |= ABR_STOP_FULLY ;
    }
    return ret_val;
}


void ABRSRC_ASYNC_FILTER::StopAbr(XBOOL is_part_of_job, XBOOL is_notification_needed, XBOOL keep_track_underflow, int ms_abr_stop_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("StopAbr");
    ABR_CALL_REQUEST	abr_call_req;

    XDEBUG_TRACE3_0("in");

    /* after delivery is stoped,
       in most of the cases underflow shouldn't be tracked,
       in chunk loss in fusion we need it to be tracked because only when we're getting
       DEST_FINISH_CONSUMING_DATA, we can raise the unlocked event up*/
    m_is_tracking_underflow = keep_track_underflow;
    /* mark that we're in Stop mode and the streaming is not yet ready */
    m_abr_data_delivery_stopped = XTRUE;
    m_is_streaming_ready = XFALSE;

    /* always when stoping the ABR data delivery, we're releasing the ABR delivery thread to deal with the Stop action,
       This is to avoid case that "chunk completed" event didn't come from the decoder yet, and we want to stop the delivery immidiately */
    ReleaseAbrPumpingSemaphoreIfNeeded();

    ReleaseAbrRenderDataSemaphoreIfNeeded();

    abr_call_req.type				  = ABR_CALL_REQUEST_TYPE_STOP;
    abr_call_req.abr_session			  = m_abr_session;
    abr_call_req.is_part_of_job	  = is_part_of_job;
    abr_call_req.is_notification_needed	  = is_notification_needed;
    abr_call_req.u.abr_stop_info.ms_abr_stop_mode = ms_abr_stop_mode;

    SendCommandToAbr(&abr_call_req);

}

void ABRSRC_ASYNC_FILTER::StartAbr(XBOOL is_part_of_job, XBOOL is_notification_needed)
{
    XDEBUG_DEFINE_FUNC_INFO("StartAbr");
    ABR_CALL_REQUEST	abr_call_req;
    XBOOL should_send_filter_speed_command = XTRUE;

    /*
      there  are 2 cases that we don't want to start the decoders when starting the ABR delivery
      1) if the speed is not '0', the decoders are already open, so no need to send SetSpeed filter cmd
      2) in Smooth streaming if ABRlib didn't ask to open teh decoders yet, we shoildn't do it as first burst needed to be occumulated
    */
    if((m_current_speed != 0) ||
       ((m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK) && (m_rendering_started == XFALSE)))
    {
	should_send_filter_speed_command =  XFALSE;
    }

    if(should_send_filter_speed_command == XTRUE)
    {
	XDEBUG_WARN1_0("starting decoders, SetSpeed wasn't called by client");
	m_current_speed      = 1000;
	/* sending set speed  command  to open the video and audio decoders */
	SendSetSpeedFilterCommand(m_current_speed);
    }

    /* mark that we're not in Stop mode */
    m_abr_data_delivery_stopped = XFALSE;

    abr_call_req.type			= ABR_CALL_REQUEST_TYPE_START_SESSION;
    abr_call_req.abr_session		= m_abr_session;
    abr_call_req.is_part_of_job         = is_part_of_job;
    abr_call_req.is_notification_needed = is_notification_needed;
    SendCommandToAbr(&abr_call_req);
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::SendCommandToAbr(ABR_CALL_REQUEST *p_abr_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SendCommandToAbr");

    XDEBUG_TRACE1_1("ABR_API- sending %s command to ABR-lib", AbrCallToString(p_abr_command->type));

    THREAD_POOL_SwitchToThread(ABRThreadPoolCallback,
			       E_THREAD_POOL_TYPE_ABR_WT,
			       this,
			       p_abr_command,
			       sizeof(ABR_CALL_REQUEST),
			       AbrCallToString(p_abr_command->type));

}
/*--------------------------------ABR ASYNC Downloader -------------------------------------------*/
ABR_DOWNLOAD_SESSION_TYPE ABRSRC_ASYNC_FILTER::GetABRDownloadSessionType( MemoryPoolType memory_pool_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetABRDownloadSessionTypeByMemorypoolType");
    ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION;
    switch (memory_pool_type)
    {
	case VideoMemoryPool:
	    session_type = VIDEO_SESSION;
	    break;
	case AudioMemoryPool:
	    session_type = AUDIO_SESSION;
	    break;
	case SubtitleMemoryPool:
	    session_type = SUBTITLES_SESSION;
	    break;
	default :
	    session_type = INVALID_SESSION;
	    break;
    }
    return session_type;
}
/*---------------------------------------------------------------------------*/

ABR_DOWNLOAD_SESSION_TYPE ABRSRC_ASYNC_FILTER::GetABRDownloadSessionType( ABR_HTTP_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetABRDownloadSessionTypeByindex");
    ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION;

    /* TODO: See if it's valid to call this will NULL handle */
    if (handle != NULL)
    {
        for (int i = 0 ; i < MaxAsyncNetworkReaderObject; i++)
        {
            if (m_abr_downloaded_entries[i].downloadHandle == handle)
            {
                session_type = m_abr_downloaded_entries[i].session_type;
                break;
            }
        }
    }
    return session_type;
}
/*---------------------------------------------------------------------------*/

/**
 * @brief prepare Media buffer for async download
 * @pre
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */

MS_STATUS ABRSRC_ASYNC_FILTER::AllocateDownloaderEntries()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AllocateDownloaderEntries");

    MS_STATUS ms_status = MS_STATUS_OK;

    m_abr_downloaded_entries = (ABR_DOWNLOADER_ENTRY*)MEMORY_MGR::malloc((sizeof(ABR_DOWNLOADER_ENTRY)*MaxAsyncNetworkReaderObject));

    if(m_abr_downloaded_entries == XNULL)
    {
	MS_ASSERT_ZERO("Memory allocation failed for "
		       "ABR_DOWNLOAD_ENTRIES.");
	ms_status = MS_STATUS_NO_MEMORY;
    }

    for (int i = 0; i<MaxAsyncNetworkReaderObject; i++)
    {
	m_abr_downloaded_entries[i].abr_downloader = NULL;
	m_abr_downloaded_entries[i].session_type = INVALID_SESSION ;
	m_abr_downloaded_entries[i].downloadHandle = ABR_INVALID_HTTP_HANDLE;
	m_abr_downloaded_entries[i].isAvailable = XTRUE;
	m_abr_downloaded_entries[i].p_media_buffer= NULL;
	m_abr_downloaded_entries[i].media_buffer_length = 0;
	m_abr_downloaded_entries[i].p_abr_downloader_inplace = NULL;
	m_abr_downloaded_entries[i].is_request_active = false;
    }

    return ms_status;
}
/*---------------------------------------------------------------------------*/

/**
 * @brief prepare Manifest buffer for async download
 * @pre
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
MS_STATUS ABRSRC_ASYNC_FILTER::PrepareManifestBuffer(int index)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareManifestBuffer");

    MS_STATUS ms_status = MS_STATUS_OK;
    char* manifest_buffer = NULL;

    manifest_buffer = (char*)MEMORY_MGR::malloc(MANIFEST_FILE_MAX_SIZE);
    if(manifest_buffer == XNULL)
    {
	MS_ASSERT_ZERO("Memory allocation failed for "
		       "pointer file buffer.");
	XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    if (0 == m_required_destination_alignment)
    {
	MS_ASSERT(MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD != m_ms_abr_streaming_mode);
	m_p_aligned_manifest_buffer[index] = manifest_buffer ;
    }
    else
    {
	MS_ASSERT(MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == m_ms_abr_streaming_mode);

	MSUTILS_AlignUp((XULONG*) &m_p_aligned_manifest_buffer[index],
			(XULONG) manifest_buffer,
			m_required_destination_alignment);
    }

    XDEBUG_TRACE1_1("aligned pointer file buffer =%p", m_p_aligned_manifest_buffer[index]);

XDEBUG_EXIT_POINT:
    return ms_status;
}

MS_STATUS ABRSRC_ASYNC_FILTER::PrepareSubtitleDataBuffer()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareSubtitleDataBuffer");

    MS_STATUS ms_status = MS_STATUS_OK;

    m_p_subtitle_data_buffer = (char*)MEMORY_MGR::malloc(SUBTITLE_CHUNK_BUFFER_SIZE);

    if(m_p_subtitle_data_buffer == XNULL)
    {
	MS_ASSERT_ZERO("Memory allocation failed for "
		       "subtitle chunk buffer.");
	XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    if (0 == m_required_destination_alignment)
    {
	MS_ASSERT(MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD != m_ms_abr_streaming_mode);
	m_p_aligned_subtitle_buffer = m_p_subtitle_data_buffer;
    }
    else
    {
	MS_ASSERT(MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == m_ms_abr_streaming_mode);

	MSUTILS_AlignUp((XULONG*) &m_p_aligned_subtitle_buffer,
			(XULONG) m_p_subtitle_data_buffer,
			m_required_destination_alignment);
    }

    XDEBUG_TRACE1_1("aligned pointer file buffer =%p", m_p_aligned_subtitle_buffer);

    /* reseting the pointer file buffer */
    memset(m_p_subtitle_data_buffer, 0, SUBTITLE_CHUNK_BUFFER_SIZE);

XDEBUG_EXIT_POINT:
    return ms_status;
}
/*---------------------------------------------------------------------------*/

XBOOL ABRSRC_ASYNC_FILTER::IsABRDownloaderInstanceAvailable(ABR_DOWNLOAD_SESSION_TYPE session_type)
{
    XDEBUG_DEFINE_FUNC_INFO("IsABRDownloaderInstanceAvailable");

    XBOOL is_available = (m_abr_downloaded_entries[session_type].isAvailable == XTRUE)? XTRUE : XFALSE;

    XDEBUG_TRACE1_2("session_type = %d is_available=%x",session_type,is_available);

    return is_available;
}
/*---------------------------------------------------------------------------*/

ABR_HTTP_HANDLE ABRSRC_ASYNC_FILTER::GetHTTPDownloadHandle(ABR_DOWNLOAD_SESSION_TYPE session_type)
{
    XDEBUG_DEFINE_FUNC_INFO("GetHTTPDownloadHandle");

    XDEBUG_TRACE1_2("handle=%x and session_type = %d",m_abr_downloaded_entries[session_type].downloadHandle,session_type);

    return (void*)m_abr_downloaded_entries[session_type].downloadHandle;
}
/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::ABRDownloaderNfyInfoCallback(ABR_DOWNLOADER_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ABRDownloaderNfyInfoCallback");
    ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER *)p_info->userdata;
    MS_STATUS status = p_info->status;
    ABR_HTTP_CALL_REQUEST	abr_http_call_req;
    ABR_CALL_REQUEST	abr_call_req;
	ABR_DOWNLOAD_SESSION_TYPE dl_session_type;

    memset(&abr_call_req,0,sizeof(abr_call_req));
    memset(&abr_http_call_req,0,sizeof(abr_http_call_req));

    XDEBUG_TRACE1_2("Downloadhandle=%x and p_info->tag = %s",p_info->downloadHandle,AbrDownloaderNfyInfoTagToString(p_info->tag));

    MS_ASSERT(p_abrsrc->m_is_buffering_enabled == XTRUE);

    switch(p_info->tag)
    {
	case E_ABR_DOWNLOADER_NFY_TYPE_SESSION_OPENED:
	    ++p_abrsrc->m_opened_session_count;

	    if(status != MS_STATUS_OK)
	    {
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_SET_ABR_URI,
		    status);
	    }

	    MS_ASSERT(p_abrsrc->m_opened_session_count <= MaxAsyncNetworkReaderObject);

	    if (p_abrsrc->m_opened_session_count == MaxAsyncNetworkReaderObject)
	    {
		/* should reach here only when all the network object were opened in the beginning of the connection,
		   so SetUri command should be sent to ABr-lib, as part of the MS_JOB_ID_SET_ABR_URI */

		/* prepare and send the SetUri command to ABR-lib */
		abr_call_req.type		 = ABR_CALL_REQUEST_TYPE_SET_URI;
		abr_call_req.abr_session	 = p_abrsrc->m_abr_session;
		abr_call_req.is_part_of_job	 = XTRUE;
		abr_call_req.is_notification_needed     = XTRUE;
		abr_call_req.u.abr_tuning_info.p_url	 = p_abrsrc->m_url;

		if(p_abrsrc->m_initial_position_ref_point == MS_REF_POINT_END)
		{
		    abr_call_req.u.abr_tuning_info.abr_seek_mode = ABR_POSITION_END_POINT;
		}
		else
		{
		    abr_call_req.u.abr_tuning_info.abr_seek_mode = ABR_POSITION_START_POINT;
		}
		abr_call_req.u.abr_tuning_info.abr_init_position = p_abrsrc->m_initial_position;

		p_abrsrc->SendCommandToAbr(&abr_call_req);
	    }
	    break;
	case E_ABR_DOWNLOADER_NFY_TYPE_SESSION_CLOSED:
	    --p_abrsrc->m_opened_session_count;

	    /*release semaphore to notify abr lib close done*/
	    p_abrsrc->ReleaseAbrCancelSemaphoreIfNeeded();


	    if (p_abrsrc->m_opened_session_count == 0)
	    {
		/*if buffering is enabled we can repot job undone only after the all net object are closed */
		p_abrsrc->m_p_item->JobUndone((uint32_t)MS_JOB_ID_OPEN_ABR_SESSION);
	    }
	    break;
	case E_ABR_DOWNLOADER_NFY_TYPE_HTTP_REQUEST_DONE:
	    abr_http_call_req.type = ABR_HTTP_CALL_REQUEST_TYPE_RESPONSE_RECEIVED;
	    abr_http_call_req.u.http_response_received_info.status_code = p_info->u.response_received.status_code;
	    abr_http_call_req.is_notification_needed	= XTRUE;
	    abr_http_call_req.abr_session			= p_abrsrc->m_abr_session;
	    abr_http_call_req.is_part_of_job		= XFALSE;
	    abr_http_call_req.handle				= p_info->downloadHandle;
	    abr_http_call_req.context				= p_info->context;
	    p_abrsrc->m_latest_pointer_file_aquision_status = p_info->u.response_received.pointer_file_aquision_status;
	    p_abrsrc->m_latest_missed_chunk_status = p_info->u.response_received.latest_missed_chunk_status;
	    p_abrsrc->SendCommandToAbrHTTP(&abr_http_call_req);
	    break;
	case E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED:
	    abr_http_call_req.type					= ABR_HTTP_CALL_REQUEST_TYPE_DATA_RECEIVED;
	    abr_http_call_req.abr_session			= p_abrsrc->m_abr_session;
	    abr_http_call_req.handle				= p_info->downloadHandle;
	    abr_http_call_req.context				= p_info->context;
	    abr_http_call_req.is_part_of_job		= XFALSE;
	    abr_http_call_req.is_notification_needed	= XFALSE;
	    abr_http_call_req.u.http_data_received_info.object_data.data = p_info->u.data_received.object_data.data;
	    abr_http_call_req.u.http_data_received_info.object_data.dataByteCount = p_info->u.data_received.object_data.dataByteCount;
	    abr_http_call_req.u.http_data_received_info.abr_progress_status	= p_info->u.data_received.abr_progress_status;
	    abr_http_call_req.u.http_data_received_info.is_eof	= p_info->u.data_received.is_eof;

	    p_abrsrc->m_latest_pointer_file_aquision_status = p_info->u.data_received.pointer_file_aquision_status;

		if (p_info->u.data_received.is_eof == XTRUE)
		{
			dl_session_type = p_abrsrc->GetABRDownloadSessionType(p_info->downloadHandle);
			p_abrsrc->m_abr_downloaded_entries[dl_session_type].is_request_active = false;
		}


#ifdef DUMP_I_FRAME_DATA_FLM
	    /* During TM, all the I frame data being passed to FLM is also dumped to this file.  */
	    if (((p_abrsrc->m_speed_info.speed > 1000) || (p_abrsrc->m_speed_info.speed < 0)) && (p_abrsrc->m_is_downloading_pointer_file == XFALSE))
	    {
		int res = 0;
		/* writing the data to file on NFS just for debugging */
		res = write(p_abrsrc->iframedump_file_fd_for_flm, p_info->u.data_received.object_data.data, p_info->u.data_received.object_data.dataByteCount);
		XDEBUG_TRACE1_1("ABR_TM_FLM_DUMP %d bytes were wrriten to the file on NFS", res);
	    }
#endif
	    p_abrsrc->SendCommandToAbrHTTP(&abr_http_call_req);
	    break;
	case E_ABR_DOWNLOADER_NFY_TYPE_FREE_OBJECT_DONE:
	    abr_http_call_req.type					= ABR_HTTP_CALL_REQUEST_TYPE_OBJECT_DATA_FREED;
	    abr_http_call_req.abr_session			= p_abrsrc->m_abr_session;
	    abr_http_call_req.handle				= p_info->downloadHandle;
	    abr_http_call_req.is_part_of_job		= XFALSE;
	    abr_http_call_req.is_notification_needed	= XFALSE;
	    abr_http_call_req.u.http_object_data_freed.size_freed = p_info->u.object_data_freed.size_freed;
	    abr_http_call_req.u.http_object_data_freed.type = p_info->u.object_data_freed.type;
	    p_abrsrc->SendCommandToAbrHTTP(&abr_http_call_req);
	    break;
	case E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE:
		
		dl_session_type = p_abrsrc->GetABRDownloadSessionType(p_info->downloadHandle);
		p_abrsrc->m_abr_downloaded_entries[dl_session_type].is_request_active = false;

	    abr_http_call_req.type					= ABR_HTTP_CALL_REQUEST_TYPE_TRANSFER_COMPLETED;
	    abr_http_call_req.abr_session			= p_abrsrc->m_abr_session;
	    abr_http_call_req.handle				= p_info->downloadHandle;
	    abr_http_call_req.context				= p_info->context;
	    abr_http_call_req.is_part_of_job		= XFALSE;
	    abr_http_call_req.is_notification_needed    = XFALSE;
            /* If the cancel has been initiated by us because of exit being called in the middle of an operation
               -- Do not Intimate ABR about the success of the Cancel Operation */
            if(((p_info->u.transfer_completed.reason != ABR_ASYNC_RESULT_COMPLETE)) && (p_abrsrc->m_cancel_in_progress_during_seek))
            {
                XDEBUG_TRACE1_0("Changing TRANSFER COMPLETED REASON to ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE as Stop has been invoked during Seek");
                abr_http_call_req.u.http_transfer_competed_info.reason = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;
            }
            else
            {
                abr_http_call_req.u.http_transfer_competed_info.reason = p_info->u.transfer_completed.reason;
            }

            p_abrsrc->SendCommandToAbrHTTP(&abr_http_call_req);

            if(((p_info->u.transfer_completed.reason != ABR_ASYNC_RESULT_COMPLETE)) && (p_abrsrc->m_cancel_in_progress_during_seek))
            {
                p_abrsrc->PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
                p_abrsrc->NotifySetPositionDone();
                if (p_abrsrc->m_stop_called_timer.IsSet() == XTRUE) {
                    p_abrsrc->m_stop_called_timer.Cancel();
                }
            }
	    break;
	case E_ABR_DOWNLOADER_NFY_TYPE_LAST:
	case E_ABR_DOWNLOADER_NFY_TYPE_INVALID:
	default:
	    MS_ASSERT("NOT expected");
	    break;
    }
}
/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::ABRDownloaderRaiseEventCallback(ABR_DOWNLOADER_EVENT_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ABRDownloaderRaiseEventCallback");
    ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER *)p_info->userdata;
    MS_STATUS status = p_info->status;
    ITEM_EVENT			item_event;

    switch(p_info->tag)
    {
	case E_ABR_DOWNLOADER_EVENT_IP_STREAMING_SERVICE_FAILURE:
	    item_event.type = E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE;
	    item_event.u.ip_streaminhg_failure.ms_status = p_info->status;
	    p_abrsrc->m_p_item->RaiseEvent(&item_event);
	    break;
	default:
	    break;
    }
}
/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::CreateHttpAsyncSession(ABR_CREATE_SESSION_INFO abr_create_session_info)
{
    XDEBUG_DEFINE_FUNC_INFO("CreateHttpAsyncSession");

    int i = abr_create_session_info.session_type;

    XDEBUG_TRACE1_1("In for session_type = %d",i);

    MS_ASSERT(abr_create_session_info.session_type != INVALID_SESSION);

    /* a requet to open a HTTP session is not expected in the buffering side of this filter is not enabled */
    MS_ASSERT(m_is_buffering_enabled == XTRUE);

    /*set downloader availabilty to false*/
    m_abr_downloaded_entries[i].isAvailable = XFALSE;
    m_abr_downloaded_entries[i].abr_downloader = new(m_abr_downloaded_entries[i].p_abr_downloader_inplace)ABR_DOWNLOADER((void *)this,
                                                                                                                         abr_create_session_info.maximum_memory_pool_size,
                                                                                                                         abr_create_session_info.session_type,
                                                                                                                         m_abr_downloaded_entries[i].p_media_buffer,
                                                                                                                         ABRDownloaderNfyInfoCallback,
                                                                                                                         ABRDownloaderRaiseEventCallback,
                                                                                                                         m_p_aligned_manifest_buffer[i],
                                                                                                                         m_required_destination_alignment,
                                                                                                                         m_decryption_restrictions.quantum,
                                                                                                                         m_decryption_restrictions.alignment,
                                                                                                                         m_is_ts_quantum_required,
                                                                                                                         m_url,
                                                                                                                         this);
    /*assign downloader instance as download handle*/
    m_abr_downloaded_entries[i].downloadHandle = m_abr_downloaded_entries[i].abr_downloader;

    ReleaseAbrBufferingSemaphoreIfNeeded();
    return;
}
/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::SendCommandToAbrHTTP(ABR_HTTP_CALL_REQUEST *p_abr_http_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SendCommandToAbrHTTP");

    XDEBUG_TRACE1_1("ABR_API- sending %s command to ABR-lib", AbrHTTPCallToString(p_abr_http_command->type));

    THREAD_POOL_SwitchToThread(ABRHTTPThreadPoolCallback,
			       E_THREAD_POOL_TYPE_ABR_HTTP_WT,
			       this,
			       p_abr_http_command,
			       sizeof(ABR_HTTP_CALL_REQUEST),
			       AbrHTTPCallToString(p_abr_http_command->type));
}
/*---------------------------------------------------------------------------*/
/**
 * @brief
 * @pre
 *
 * @param nfy_data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRHTTPThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRHTTPThreadPoolCallback");
    ABR_HTTP_CALL_REQUEST	*p_req;
    NFY_ABR_REQUEST      switch_to_event_mgr_req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc;
    ABR_SESSION	 abr_session;
    unsigned int target_amount = 0;
	ABR_DOWNLOAD_SESSION_TYPE dl_session_type;

    p_req    = (ABR_HTTP_CALL_REQUEST*)nfy_data.nfy_requested_data.p_arg;
    p_abrsrc = (ABRSRC_ASYNC_FILTER*)nfy_data.nfy_requested_data.p_user_data;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
	      sizeof(ABR_HTTP_CALL_REQUEST));

    MS_ASSERT((p_req->type >= ABR_HTTP_CALL_REQUEST_TYPE_INVALID) &&
	      (p_req->type <= ABR_HTTP_CALL_REQUEST_TYPE_LAST));

    switch(p_req->type)
    {
    case ABR_HTTP_CALL_REQUEST_TYPE_RESPONSE_RECEIVED:
        XDEBUG_TRACE1_0("calling ABR after HTTP issue request response received");
        target_amount = AbrAsyncHttpResponseReceived(p_req->abr_session,
                                                     p_req->handle,
                                                     p_req->context,
                                                     p_req->u.http_response_received_info.status_code);

        XDEBUG_TRACE1_1("startDataDownload = %s\n", target_amount==0?"NO":"YES");

        /* if tagret amount is 0 then it means ABR client has asked to cancel this download. */
        if (target_amount == 0)
        {
			dl_session_type = p_abrsrc->GetABRDownloadSessionType(p_req->handle);
			p_abrsrc->m_abr_downloaded_entries[dl_session_type].is_request_active = false;


            /* In curl net layer, the "read" operation is still active when headers are received
               but data download has not yet been asked for by ABR client lib. In FLM, there's no
               active operation from the FLM API perspective. So, if ABR client asks MS to cancel
               the download here by sending 0 as return value, the cancel is handled differently. */
#ifndef ENABLE_CURL_NET_LAYER
            XDEBUG_TRACE1_0("Target amount = 0, in flm net layer, nothing to cancel, notifying ABR");
            p_req->is_notification_needed = XFALSE;
            AbrAsyncTransferComplete(p_req->abr_session,
                                     p_req->handle,
                                     p_req->context,
                                     ABR_ASYNC_RESULT_CANCELLED);
#else
            XDEBUG_TRACE1_0("Target amount = 0, in curl net layer, calling abr downloader to cancel");
            switch_to_event_mgr_req.type = NFY_ABR_RESPONSE_RECEIVED_DONE;
            switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
            switch_to_event_mgr_req.session_type = p_abrsrc->GetABRDownloadSessionType(p_req->handle);
            switch_to_event_mgr_req.u.target_amount = target_amount;
#endif
        }
        else
        {
            switch_to_event_mgr_req.type = NFY_ABR_RESPONSE_RECEIVED_DONE;
            switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
            switch_to_event_mgr_req.session_type = p_abrsrc->GetABRDownloadSessionType(p_req->handle);
            switch_to_event_mgr_req.u.target_amount = target_amount;
        }
        break;
	case ABR_HTTP_CALL_REQUEST_TYPE_TRANSFER_COMPLETED:
	    XDEBUG_TRACE1_0("calling ABR transfer completed");
	    AbrAsyncTransferComplete(p_req->abr_session,
				     p_req->handle,
				     p_req->context,
				     p_req->u.http_transfer_competed_info.reason);
	    break;
	case ABR_HTTP_CALL_REQUEST_TYPE_DATA_RECEIVED:
	    XDEBUG_TRACE1_0("calling ABR data received");
	    AbrAsyncHttpDataReceived(p_req->abr_session,
				     p_req->handle,
				     p_req->context,
				     ((p_req->u.http_data_received_info.object_data.data == NULL)?NULL:&(p_req->u.http_data_received_info.object_data)),
				     p_req->u.http_data_received_info.abr_progress_status);

	    if(p_req->u.http_data_received_info.is_eof == XTRUE)
	    {
		XDEBUG_TRACE1_0("EOF received-call ABR transfer complete");
		AbrAsyncTransferComplete(p_req->abr_session,
					 p_req->handle,
					 p_req->context,
					 ABR_ASYNC_RESULT_COMPLETE);
	    }
	    break;
	case ABR_HTTP_CALL_REQUEST_TYPE_OBJECT_DATA_FREED:
	    XDEBUG_TRACE1_0("calling ABR object data freed");
	    AbrAsyncObjectDataFreed(p_req->abr_session, p_req->handle,p_req->u.http_object_data_freed.type,p_req->u.http_object_data_freed.size_freed);
	    break;
	case ABR_CALL_REQUEST_TYPE_LAST:
	case ABR_CALL_REQUEST_TYPE_INVALID:
	    MS_ASSERT_ZERO("invalid abr call request");
	    break;
    }

    if(p_req->is_notification_needed == XTRUE)
    {
	EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			      p_abrsrc,
			      &switch_to_event_mgr_req,
			      sizeof(NFY_ABR_REQUEST));
    }
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<< ABR HttpContentDownloader interface inplementation >>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/**
 * Create a HTTP content downloader.
 * @param session The ABR session that this download is being created for.
 * @param maximumMemoryPoolSize The maximum size of the memory pool in bytes.
 * @param memoryPoolType Type of memory to be allocated by the http client for this download.
 * @param supportedUsage The bitmask capabilities of the http client
 * @return A handle to a downloader or ABR_INVALID_HTTP_HANDLE if such a handle cannot be created.
 */
ABR_HTTP_HANDLE AbrAsyncCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize,
						  const MemoryPoolType memoryPoolType, int *supportedUsage)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrAsyncCreateHttpContentDownload");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(session);
    ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION;

    XDEBUG_TRACE1_1("p_abrsrc=%x", p_abrsrc);

    NFY_ABR_REQUEST		req;

    session_type = p_abrsrc->GetABRDownloadSessionType(memoryPoolType);

    if (p_abrsrc->IsABRDownloaderInstanceAvailable(session_type))
    {
	req.type = NFY_ABR_TYPE_ASYNC_CREATE_HTTP_SESSION;
	req.session_type= session_type;
	req.u.maximum_memory_pool_size = maximumMemoryPoolSize;

	if (supportedUsage != NULL)
	{
	    *supportedUsage = ABR_HTTP_POOL_IS_CIRCULAR;
	}

	p_abrsrc->m_IsBufferingSemTaken = XTRUE;

	/* switching to event manager thread to handle the event */
	p_abrsrc->SwitchToEventManager(p_abrsrc,
				       &req);

	/* hold this function (ABR buffering thread)until we're done with the HTTP session creation */
	p_abrsrc->TakeAbrBufferingSemaphore();
    }
    else
    {
	return ABR_INVALID_HTTP_HANDLE;
    }
    return p_abrsrc->GetHTTPDownloadHandle(session_type);
}
/*---------------------------------------------------------------------------*/
/**
 * Destroys a HTTP content downloader.
 * @param[in] downloadHandle Handle to a downloader.
 * @return The status of the request, can be one of the following:
 *	  ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY - the downloader has been destroyed and should not be used again
 *	  ABR_ASYNC_ACTION_INVALID_HANDLE - the handle parameter is invalid
 */
ABR_ASYNC_ACTION_RESULT AbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrAsyncDestroyHttpContentDownload");
    ABR_DOWNLOADER *abr_downloader = (ABR_DOWNLOADER*)downloadHandle;
    enum ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION ;
    ABR_ASYNC_ACTION_RESULT async_action_result = ABR_ASYNC_ACTION_INVALID_HANDLE;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = NULL;

    MS_ASSERT(downloadHandle != NULL);

    if(downloadHandle != NULL)
    {
	abr_downloader->GetDownloaderSource(&p_abrsrc);

	session_type = p_abrsrc->GetABRDownloadSessionType(downloadHandle);
	if ( session_type == INVALID_SESSION)
	{
	    return async_action_result;
	}

	XDEBUG_TRACE1_0("closing network connection");

	/*use cancel semaphore for closing network connection synchronously instead of creating new one,
	  becuase cancel semaphore is not used any other place in async*/

	p_abrsrc->m_IsCancellingSemTaken = XTRUE;

	/* We don't need the network object any more so close it */
	/* this is done from caller thread */
	abr_downloader->CloseNetworkConnection();

	p_abrsrc->TakeAbrCancelSemaphore();

	async_action_result = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
    }
    return async_action_result;
}
/*---------------------------------------------------------------------------*/
/**
 * Trigger and http request with the given parameters. The call is non blocking.
 * @param handle The ABR http handle for this request.
 * @param type The type of object for download.
 * @param requestDetails The details of the download request
 * @return The status of the request, can be one of the following:
 *	   ABR_ASYNC_ACTION_PENDING - the request was queued
 *	   ABR_ASYNC_ACTION_INVALID_HANDLE the session parameter is invalid
 */
ABR_ASYNC_ACTION_RESULT AbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE downloadHandle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrAsyncIssueHttpRequest");
    ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION;
    ABR_ASYNC_ACTION_RESULT async_action_result = ABR_ASYNC_ACTION_INVALID_HANDLE;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = NULL;
    NFY_ABR_REQUEST	   req;
    ABR_DOWNLOADER *abr_downloader = (ABR_DOWNLOADER*)downloadHandle;

    XDEBUG_TRACE3_0("in");

    MS_ASSERT(downloadHandle != NULL);

    if(downloadHandle != NULL)
    {
	abr_downloader->GetDownloaderSource(&p_abrsrc);

	session_type = p_abrsrc->GetABRDownloadSessionType(downloadHandle);

	if ( session_type == INVALID_SESSION)
	{
	    return async_action_result;
	}

	req.type = NFY_ABR_TYPE_ASYNC_ISSUE_HTTP_REQUEST;
	req.session_type = session_type;
	if (MSUTILS::SafeStringCopy(req.u.issue_http_request_info.url, requestDetails->objectUrl, ABR_MS_MAX_HTTP_URL_LEN + 1)
	    == false)
	{
	    XDEBUG_ERR1_1("Length of objectURI is greater than allowed (max  %d). Returning error",
			  MS_MAX_HTTP_URL_LEN);
		/*NOTE: is_request_active is not yet marked as true, so it is not marked as false here.*/
	    /*TBD- post this from ABR worker thread*/
	    AbrAsyncTransferComplete(p_abrsrc->GetAbrSession(),
				     downloadHandle,
				     requestDetails->context,
				     ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED);
	    async_action_result = ABR_ASYNC_ACTION_PENDING;
	    return async_action_result;
	}

	req.u.issue_http_request_info.context = requestDetails->context;
	req.u.issue_http_request_info.start_position = requestDetails->startPosition;
	req.u.issue_http_request_info.request_size = requestDetails->requestSize;
	req.u.issue_http_request_info.initial_padding = requestDetails->initialPadding;
	req.u.issue_http_request_info.content_encoding = requestDetails->contentEncoding;
	req.u.issue_http_request_info.is_pointer_file = ((type == INTERMEDIATE_BUFFER) ? XTRUE : XFALSE);
	req.u.issue_http_request_info.is_iframe_trickplay = (abs(p_abrsrc->m_current_speed) > 1000)? XTRUE : XFALSE;
	req.u.issue_http_request_info.timeout = -1;

	/* switching to event manager thread to handle this event */
	p_abrsrc->SwitchToEventManager(p_abrsrc,
				       &req);
	async_action_result = ABR_ASYNC_ACTION_PENDING;
    }
    return async_action_result;
}
/*---------------------------------------------------------------------------*/
/**
 * Cancel the download request
 * @param handle The ABR http handle for this request.
 * @return The status of the request, can be one of the following:
 *		ABR_ASYNC_ACTION_PENDING - the request was queued
 *		ABR_ASYNC_ACTION_INVALID_HANDLE the handle parameter is invalid
 */
ABR_ASYNC_ACTION_RESULT AbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE downloadHandle)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrAsyncCancelHttpRequest");
    enum ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION;
    ABR_ASYNC_ACTION_RESULT async_action_status = ABR_ASYNC_ACTION_INVALID_HANDLE;
    NFY_ABR_REQUEST	   req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = NULL;
    ABR_DOWNLOADER *abr_downloader = (ABR_DOWNLOADER*)downloadHandle;

    MS_ASSERT(downloadHandle != NULL);

    if(downloadHandle != NULL)
    {
	abr_downloader->GetDownloaderSource(&p_abrsrc);

	session_type = p_abrsrc->GetABRDownloadSessionType(downloadHandle);
	if ( session_type == INVALID_SESSION)
	{
	    return async_action_status;
	}

	req.type = NFY_ABR_TYPE_ASYNC_CANCEL_HTTP_TRANSFER;
	req.session_type = session_type;
	/* switching to event manager thread to handle this event */
	p_abrsrc->SwitchToEventManager(p_abrsrc,
				       &req);
	async_action_status = ABR_ASYNC_ACTION_PENDING;
    }
    return async_action_status;
}
/*---------------------------------------------------------------------------*/
/**
 * Release the data allocated by AbrAsyncHttpDataReceived.
 * This call allows multiple pieces to be freed in a single call.
 * @param handle The ABR http handle for this request.
 * @param type The type of object for download.
 * @param objectData The details of the first piece of data to be freed
 * @param objectCount The number of objects referenced from objectData
 * @return The status of the request, can be one of the following:
 *	   ABR_ASYNC_ACTION_PENDING - the request was queued, expect AbrAsyncObjectDataFreed callback
 *	   ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY - the data was freed, there will not be an AbrAsyncObjectDataFreed callback
 *	   ABR_ASYNC_ACTION_INVALID_HANDLE the handle parameter is invalid
 */
ABR_ASYNC_ACTION_RESULT AbrAsyncFreeMultipleObjectData(ABR_HTTP_HANDLE downloadHandle,
						       const OBJECT_TYPE type,
						       const ABR_HTTP_TRANSFER_PIECE *objectData,
						       size_t objectCount)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrAsyncFreeMultipleObjectData");
    enum ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION;
    NFY_ABR_REQUEST	   req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = NULL;
    ABR_DOWNLOADER *abr_downloader = (ABR_DOWNLOADER*)downloadHandle;
    ABR_ASYNC_ACTION_RESULT async_action_status = ABR_ASYNC_ACTION_INVALID_HANDLE;

    MS_ASSERT(downloadHandle != NULL);
    MS_ASSERT(objectData != NULL);
    MS_ASSERT((objectCount > 0 ) && (objectCount < 3));

    if((downloadHandle != NULL) && (objectData != NULL) && (objectCount > 0) && (objectCount < 3))
    {
	abr_downloader->GetDownloaderSource(&p_abrsrc);

	session_type = p_abrsrc->GetABRDownloadSessionType(downloadHandle);

	if ( session_type == INVALID_SESSION)
	{
	    return async_action_status;
	}

	req.type = NFY_ABR_TYPE_ASYNC_FREE_OBJECT_DATA;
	req.session_type = session_type;
	req.u.free_object_data_info.object_type		= type;
	req.u.free_object_data_info.object_count = objectCount;

	for(size_t i = 0; i < objectCount; ++i) {
	    if(objectData[i].data != NULL) {
		req.u.free_object_data_info.object_data[i].data = objectData[i].data;
		req.u.free_object_data_info.object_data[i].dataByteCount = objectData[i].dataByteCount;
	    }
	}

	/* switching to event manager thread to handle this event */
	p_abrsrc->SwitchToEventManager(p_abrsrc,
				       &req);
	async_action_status = ABR_ASYNC_ACTION_PENDING;
    }

    return async_action_status;
}
/*---------------------------------------------------------------------------*/
/**
 * Force a call to AbrAsyncHttpDataReceived to be triggered
 *
 * @param[in] handle HTTP handle against which request was sent.
 * @return The status of the request, can be one of the following:
 *		ABR_ASYNC_ACTION_PENDING - the request was queued
 *		ABR_ASYNC_ACTION_INVALID_HANDLE the session parameter is invalid
 */
ABR_ASYNC_ACTION_RESULT AbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE downloadHandle)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrAsyncUpdateDataReceived");
    enum ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION;
    NFY_ABR_REQUEST	   req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = NULL;
    ABR_DOWNLOADER *abr_downloader = (ABR_DOWNLOADER*)downloadHandle;
    ABR_ASYNC_ACTION_RESULT async_action_status = ABR_ASYNC_ACTION_INVALID_HANDLE;

    MS_ASSERT(downloadHandle != NULL);

    if(downloadHandle != NULL)
    {
	abr_downloader->GetDownloaderSource(&p_abrsrc);
	session_type = p_abrsrc->GetABRDownloadSessionType(downloadHandle);
	if ( session_type == INVALID_SESSION)
	{
	    return async_action_status;
	}

	req.type = NFY_ABR_TYPE_ASYNC_UPDATE_DATA_RECEIVED;
	req.session_type = session_type;
	/* switching to event manager thread to handle this event */
	p_abrsrc->SwitchToEventManager(p_abrsrc,
				       &req);
	async_action_status = ABR_ASYNC_ACTION_PENDING;
    }
    return async_action_status;
}
 /*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<< pumping FSM implementation >>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/**
 * @brief set a new state in the pumping fsm of this object
 * @pre
 *
 * @param new_state new state to be set
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::PumpingFsmSetState(_in_ PUMP_FSM_STATE    new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("PumpingFsmSetState");

    XDEBUG_TRACE3_2(
	"Changing Abrsrc Pumping FSM state: "
	"from old state = %s to new state = %s",
	AbrSrcPumpStateToString(m_pump_fsm_state),
	AbrSrcPumpStateToString(new_state));

    m_pump_fsm_state = new_state;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Final state machine for Pumping
 * @pre
 *
 * @param event tyhe occured event
 * @param p_data data relevant for the event
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::PumpingFsm(_in_ PUMP_FSM_EVENT      event,
			       _in_ PUMP_FSM_DATA      *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("PumpingFsm");

    XDEBUG_TRACE3_2("Received event %s at state %s",
		    AbrSrcPumpFsmEventToString(event),
		    AbrSrcPumpStateToString(m_pump_fsm_state));

    /* sanity checks */
    MS_ASSERT((m_pump_fsm_state > E_PUMP_FSM_STATE_INVALID) &&
	      (m_pump_fsm_state < E_PUMP_FSM_STATE_LAST));

    MS_ASSERT((event > E_PUMP_FSM_EVENT_INVALID) &&
	      (event < E_PUMP_FSM_EVENT_LAST));

    switch (event)
    {
	case E_PUMP_FSM_EVENT_INVALID:
	case E_PUMP_FSM_EVENT_LAST:
	    MS_ASSERT("Invalid pumping fsm event");
	    break;
	case E_PUMP_FSM_EVENT_ABR_DATA_DELIVERY:
	    HandlePumpEventDataDelivery(p_data->u.p_abr_delivery_data);
	    break;
	case E_PUMP_FSM_EVENT_RENDER_DATA:
	    HandlePumpEventRenderData(p_data->u.p_abr_render_data);
	    break;
	case E_PUMP_FSM_EVENT_DATA_WAS_READ:
	    HandlePumpEventDataWasRead (p_data->ms_status,
					p_data->u.p_data_was_read_info);
	    break;
	case E_PUMP_FSM_EVENT_FRAME_DECODED:
	    HandlePumpEventFrameDecoded();
	    break;
	case E_PUMP_FSM_EVENT_UNDERFLOW:
	    HandlePumpEventUnderflow();
	    break;
	case E_PUMP_FSM_EVENT_SET_POSITION:
	    HandlePumpEventSetPosition();
	    break;
	case E_PUMP_FSM_EVENT_SET_SPEED:
	    HandlePumpEventSetSpeed();
	    break;
	case E_PUMP_FSM_EVENT_SET_SPEED_DONE:
	    HandlePumpEventSetSpeedDone();
	    break;
	case E_PUMP_FSM_EVENT_ABR_STARTED:
	    HandlePumpEventAbrStarted();
	    break;
	case E_PUMP_FSM_EVENT_ABR_STOPPED:
	    HandlePumpEventAbrStopped();
	    break;
    }
}

/*---------------------------------------------------------------------------*/
/**
 * @brief pushing data that was pused by ABR lib downstream
 * @pre
 *
 * @param p_abr_delivery_data the data pushed by ABR
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandlePumpEventDataDelivery(_in_ ABR_DELIVERY_DATA *p_abr_delivery_data)
{

    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventHanldeData");

    ITEM_EVENT    item_event;

    switch(m_pump_fsm_state)
    {
    case E_PUMP_FSM_STATE_IDLE:
        /* if we're in middle of stop mode, data from ABR is not expected,
           but it can happen in edge cases due to ABRlib unaware of stopped*/
        if(m_abr_data_delivery_stopped == XTRUE)
        {
            XDEBUG_WARN1_0("handle data event is not expected in case of delivery_stopped , releasing ABRlib without pushing the data to demux");
            ReleaseAbrPumpingSemaphoreIfNeeded();
        }
        else
        {
            PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ);
            PushData(p_abr_delivery_data);
        }
        break;
    case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
        /* this can happen if we called ABRStart but Started callback wasn't called yet, so we didn't report the high level on the SetPosition completion yes, so we're still in SetPosition state*/
        if(m_in_set_position_anable_injection == XTRUE)
        {
            PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ);
            /* push the data, but stay in the same state */
            PushData(p_abr_delivery_data);
        }
        else
        {
            /* not pushing the data forward in case we're in SetPosition process,
               this can be as a result of raise condition between the msg to the ABR worker thread to Stop the delivery
               and the ABR delivery thread */
            XDEBUG_TRACE1_0("got ABR data delivery request during SetPosition process, ignoring it!!!");
            ReleaseAbrPumpingSemaphoreIfNeeded();
        }
        break;
    case  E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
        /* not pushing the data forward in case we're in SetPosition process,
           this can be as a result of raise condition between the msg to the ABR worker thread to Stop the delivery
           and the ABR delivery thread */
        XDEBUG_WARN1_0("got ABR data delivery request during set trickmodes  process, ignoring it!!!");
        ReleaseAbrPumpingSemaphoreIfNeeded();
        break;
    case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
        /* if we're in stop mode, data from ABR is not expected,
           but it can happen in edge cases due to ABRlib internal implementation*/
        if(m_abr_data_delivery_stopped == XTRUE)
        {
            XDEBUG_WARN1_0("handle data event is not expected after stop, releasing ABRlib without pushing the data to demux");
            ReleaseAbrPumpingSemaphoreIfNeeded();
        }
        else
        {
            /* after pushing data, next time will get DEST_FINISH_CONSUME_DATA, we'll raise again the underflow event */
            PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ);
            PushData(p_abr_delivery_data);
            /*raise underflow recover event */
            item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED;
            m_p_item->RaiseEvent(&item_event);
        }
        break;
    case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
    case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
    case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
        /* if we're in stop mode, data from ABR is not expected,
           but it can happen in edge cases due to ABRlib internal implementation*/
        if(m_abr_data_delivery_stopped == XTRUE)
        {
            XDEBUG_WARN1_0("handle data event is not expected after stopping, releasing ABRlib without pushing the data to demux");
            ReleaseAbrPumpingSemaphoreIfNeeded();
        }
        else
        {
            MS_ASSERT_ZERO("unexpected event 'handle data' in WAIT_DATA_WAS_READ state");
        }
        break;

    case E_PUMP_FSM_STATE_STEPPING_IFRAME:
        /* if we're in stop mode, data from ABR is not expected,
           but it can happen in edge cases due to ABRlib internal implementation*/
        if(m_abr_data_delivery_stopped == XTRUE)
        {
            XDEBUG_WARN1_0("handle data event is not expected after stopping, releasing ABRlib without pushing the data to demux");
            ReleaseAbrPumpingSemaphoreIfNeeded();
        }
        else
        {
            MS_ASSERT_ZERO("data delivery from ABRlib is not expected during Step Iframe state");
        }
        break;
    case E_PUMP_FSM_STATE_INVALID:
    case E_PUMP_FSM_STATE_LAST:
        MS_ASSERT_ZERO("invalid pumping FSM state");
        break;

    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandlePumpEventRenderData(_in_ const ABR_RENDER_DATA  *p_abr_render_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventRenderData");

    XDEBUG_TRACE1_0("in");


    /* to deal with race condition where renderData was called just after MS called ABRStop */
    if (m_abr_data_delivery_stopped == XTRUE)
    {
        XDEBUG_WARN1_0("Render data call after ABRStop was called, ignoring...!");
        ReleaseAbrRenderDataSemaphoreIfNeeded();
    }
    else
    {

        switch(p_abr_render_data->render_type)
        {
	    case ABR_RENDER_TYPE_STEP:
		StepIframe();
		break;

	    case  ABR_RENDER_TYPE_PLAY:
		if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
		{
		    XDEBUG_TRACE1_0("got ABRlib command to start decoders");
		    m_rendering_started = XTRUE;
		    m_current_speed     = 1000;
		    SendSetSpeedFilterCommand(1000);

		    if(m_decoders_requested_to_start_if_full == XTRUE)
		    {
			m_decoders_requested_to_start_if_full = XFALSE;
			/* stop listen to decoder buffer full event */
			m_decoder_starter.StopListenDecoderBufferFullEvent();
		    }
		}
		else
		{
		    MS_ASSERT_ZERO("render type play not expected in this connection type");
		}


		/* once we're completing with the action, release ABRlib */
		ReleaseAbrRenderDataSemaphoreIfNeeded();
		break;

	    case ABR_RENDER_TYPE_STOP:
		XDEBUG_TRACE1_0("got ABRlib command to close decoders, ignoring!!");
		ReleaseAbrRenderDataSemaphoreIfNeeded();
		break;
        }
    }
    return;
}

void ABRSRC_ASYNC_FILTER::PushData(_in_ ABR_DELIVERY_DATA *p_abr_delivery_data)
{

    XDEBUG_DEFINE_FUNC_INFO("PushData");

    switch(p_abr_delivery_data->delivery_type)
    {
	case DATA_DELIVERY_TYPE_TS_PLAYBACK:
	    PushTSData(p_abr_delivery_data);
	    break;

	case DATA_DELIVERY_TYPE_ES_PLAYBACK:
	    PushEsPlayBackData(p_abr_delivery_data);
	    break;

	case DATA_DELIVERY_TYPE_ES_DOWNLOAD:
	    PushEsDownloadData(p_abr_delivery_data);
	    break;

	case DATA_DELIVERY_TYPE_INVALID:
	case DATA_DELIVERY_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid abr delivery type");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Pushing data downstream
 * @pre
 *
 * @param p_abr_delivery_data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::PushTSData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data)
{
    XDEBUG_DEFINE_FUNC_INFO("PushTSData");

    DEST_PUSH_READ_NEEDED_INFO  read_needed_info;
    XI64        num_packets64;
    XULONG      num_packets = 0;
    bool        should_deliver = false;

    /*common values which are not required to set*/
    read_needed_info.should_consume_all_data          = XTRUE; /* destination should consume all data */
    read_needed_info.header.first_packet_number = m_packets_number_counter;
    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.first_packet_time_stamp,
	    &ms_minus_one64);
    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.last_packet_time_stamp,
	    &ms_minus_one64);

    if (abs(m_speed_info.speed) > 1000)
    {
	/*
	 * If ABR stream flags enabled then following logic will be applicable for iframe trick modes with HLSv4 content,
	 * To handle partial iframe delivery during wraparound in circular buffer,
	 * ABR client will set more_data_to_come bit along with start_of_chunk bit, MS to check if both bits are set
	 * then store the partial iframe data on 1st delivery and wait for 2nd delivery from ABR lib,
	 * Merge both parts of iframe to make full iframe and inject to next filter(displaychunk).
	 * In non wraparound case full iframe will be received which can be injected directly.
	 */
#ifdef ENABLE_ABR_USE_STREAM_FLAGS
	bool        is_more_data_to_come = false;
	bool        is_begin_of_data = false;

	is_begin_of_data =  (bool)(p_abr_delivery_data->stream_flags & ABR_STREAM_INFO_AT_START_OF_CHUNK);
	is_more_data_to_come  = (bool)(p_abr_delivery_data->stream_flags & ABR_STREAM_INFO_MORE_DATA_TO_COME);
	XDEBUG_TRACE1_2("is_start_of_key_frame=%d & is_more_data_come= %d ",
			is_begin_of_data,is_more_data_to_come);

	if ((is_begin_of_data) && (is_more_data_to_come))
	{
	    XDEBUG_TRACE1_0("partial iframe received, store data from 1st handledata");

	    m_read_needed_info.header.p_src      = p_abr_delivery_data->p_data;
	    m_read_needed_info.header.num_bytes  = p_abr_delivery_data->data_length; /* amount of data available at the start position */
	    m_read_needed_info.header.is_begin_of_key_frame = XTRUE;

#ifdef DUMP_I_FRAME_DATA_DELIVERY
	    int res;
	    /* writing the data to file on NFS just for debugging */
	    res = write(iframedump_file_fd_for_delivery, p_abr_delivery_data->p_data, p_abr_delivery_data->data_length);
	    XDEBUG_TRACE1_1("ABR_TM_DELIVERY_DUMP %d bytes were writen to the file on NFS", res);
#endif
	}
	else if((m_read_needed_info.header.is_begin_of_key_frame))
	{
	    XDEBUG_TRACE3_0("remaining iframe data received ,merge 2nd handledata to 1st handledata");

	    read_needed_info.header.p_src               = m_read_needed_info.header.p_src;
	    read_needed_info.header.num_bytes   = m_read_needed_info.header.num_bytes;

	    read_needed_info.header.p_src_aux             = p_abr_delivery_data->p_data;
	    read_needed_info.header.num_bytes_aux         = p_abr_delivery_data->data_length;

	    read_needed_info.header.is_begin_of_key_frame = m_read_needed_info.header.is_begin_of_key_frame;
	    read_needed_info.header.is_end_of_key_frame   = XTRUE;

	    /* number of bytes of data that is part of wanted packets */
	    read_needed_info.header.packet_bytes_data     = read_needed_info.header.num_bytes + read_needed_info.header.num_bytes_aux ;

	    /* updating the number of bytes which we have to wait to data was read for */
	    m_bytes_waiting_data_was_read = read_needed_info.header.packet_bytes_data;

#ifdef DUMP_I_FRAME_DATA_DELIVERY
	    int res;
	    /* writing the data to file on NFS just for debugging */
	    res = write(iframedump_file_fd_for_delivery, p_abr_delivery_data->p_data, p_abr_delivery_data->data_length);
	    XDEBUG_TRACE1_1("ABR_TM_DELIVERY_DUMP %d bytes were writen to the file on NFS", res);
#endif
	    /*reset the m_read_needed_info*/
	    memset(&m_read_needed_info,0,sizeof(DEST_PUSH_READ_NEEDED_INFO));

	    should_deliver = true;
	}
	else if((is_begin_of_data) && (!is_more_data_to_come))
	{
	    XDEBUG_TRACE3_0("Full iframe received");
	    should_deliver = true;

	    read_needed_info.header.p_src     = p_abr_delivery_data->p_data;/* pointer to location in data in the chunk input as it got from ABR */
	    read_needed_info.header.num_bytes = p_abr_delivery_data->data_length; /* amount of data available at startposition*/
	    read_needed_info.header.packet_bytes_data = p_abr_delivery_data->data_length;/* number of bytes of data that is part of wanted packets */

	    /* updating the number of bytes which we have to wait to data was read for */
	    m_bytes_waiting_data_was_read = read_needed_info.header.num_bytes;
	    read_needed_info.header.is_end_of_key_frame = XTRUE;
	    read_needed_info.header.is_begin_of_key_frame = XTRUE;

#ifdef DUMP_I_FRAME_DATA_DELIVERY
	    int res;
	    /* writing the data to file on NFS just for debugging */
	    res = write(iframedump_file_fd_for_delivery, p_abr_delivery_data->p_data, p_abr_delivery_data->data_length);
	    XDEBUG_TRACE1_1("ABR_TM_DELIVERY_DUMP %d bytes were writen to the file on NFS", res);
#endif
	}
	else
	{
	    MS_ASSERT("not exptected");
	}
#else
	MS_ASSERT("Iframe trick modes not supported without ABR stream flag");
#endif
    }
    else
    {
	/* Normal play without trickmodes*/
	read_needed_info.header.p_src     = p_abr_delivery_data->p_data;/* pointer to location in data in the chunk input as it got from ABR */
	read_needed_info.header.num_bytes = p_abr_delivery_data->data_length; /* amount of data available at startposition*/
	read_needed_info.header.packet_bytes_data = p_abr_delivery_data->data_length;/* number of bytes of data that is part of wanted packets */

	/* updating the number of bytes which we have to wait to data was read for */
	m_bytes_waiting_data_was_read = read_needed_info.header.num_bytes;

	should_deliver = true;
    }

    if (should_deliver == true)
    {
	XDEBUG_TRACE1_6("Abrsrc issued read needed request: num_bytes = %lu, "
			"p_src = %p, num_bytes_aux = %lu,p_src_aux = %p, "
			"1st packet number = (%ld, %lu)",
			read_needed_info.header.num_bytes,
			read_needed_info.header.p_src,
			read_needed_info.header.num_bytes_aux,
			read_needed_info.header.p_src_aux,
			MSUTILS::XI64Hi(&read_needed_info.header.first_packet_number),
			MSUTILS::XI64Low(&read_needed_info.header.first_packet_number));

	/* praparing the packets_number_counter
	   for the calculation of the first packet number in the next injection */
	num_packets = read_needed_info.header.packet_bytes_data / 188;
	XI64SetLong(&num_packets64,0,num_packets);
	XI64Add(&m_packets_number_counter,
		&m_packets_number_counter,
		&num_packets64 );

	XDEBUG_TRACE1_2("packet counter is (%ld, %lu)",
			MSUTILS::XI64Hi(&m_packets_number_counter),
			MSUTILS::XI64Low(&m_packets_number_counter));

	read_needed_info.header.in_band_command.type = DEST_IN_BAND_CMD_TYPE_INVALID ;
	/* issue read needed request to dest */
	m_p_attached_dest->ReadNeeded(this,
				      &read_needed_info);

	/* data injection started, start also track underflow */
	if(m_is_tracking_underflow == XFALSE)
	{
	    m_is_tracking_underflow = XTRUE;
	}
    }
    else
    {
	XDEBUG_TRACE1_0("should not deliver as expecting another handledata call from ABR");
	PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
	/*releasing ABR pumping thread */
	ReleaseAbrPumpingSemaphoreIfNeeded();
    }
    return;
}

void ABRSRC_ASYNC_FILTER::PushEsDownloadData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data)
{
    XDEBUG_DEFINE_FUNC_INFO("PushEsDownloadData");

    DEST_PUSH_READ_NEEDED_INFO	read_needed_info;
    char                       *p_aligned_data_pointer;
    XULONG                      aligned_num_bytes;
    XI64                        data_offset_in_file;
    XI64                        offset_of_data_start_from_the_aligned_data_pointer;
    XI64                        data_length_aligned_xi64;

    /*
      In order to push the data to the destination, abrsrc must comply with the destination required alignment.
      therefore, the pointer that suggests the start of the data, will be decreased in order to be aligned.
      the amount of data written to the destination will be a multiple of the required alignment.
      the DLI will be notified about the offsets of the actual data.
    */

    MSUTILS_AlignDown((XULONG*) &p_aligned_data_pointer,
		      (XULONG) p_abr_delivery_data->p_data,
		      m_required_destination_alignment);
    MSUTILS_AlignUp(&aligned_num_bytes,
		    p_abr_delivery_data->data_length + (((XULONG)p_abr_delivery_data->p_data) - ((XULONG)p_aligned_data_pointer)),
		    m_required_destination_alignment);
    /* variables for the DLI notification */
    XI64Set(&data_offset_in_file, &m_segmented_download_offset_in_file);
    XI64SetLong(&offset_of_data_start_from_the_aligned_data_pointer,0, (p_abr_delivery_data->p_data - p_aligned_data_pointer) );
    XI64Add(&data_offset_in_file,&data_offset_in_file,&offset_of_data_start_from_the_aligned_data_pointer);

    /* updating the bytes counter with all of the data we're pushing now */
    XI64SetLong(&data_length_aligned_xi64,0, aligned_num_bytes);
    XI64Add(&m_segmented_download_offset_in_file,
	    &m_segmented_download_offset_in_file,
	    &data_length_aligned_xi64);

    XDEBUG_TRACE1_6("Persist info: orig p_data=%p,orig numbytes=%d,align p_data=%p, align numbytes=%d,offset in file=(%ld,%lu)",
		    ((XULONG)p_abr_delivery_data->p_data),
		    p_abr_delivery_data->data_length,
		    ((XULONG)p_aligned_data_pointer),
		    aligned_num_bytes,
		    MSUTILS::XI64Hi(&m_segmented_download_offset_in_file),
		    MSUTILS::XI64Low(&m_segmented_download_offset_in_file));

    /* reporting to DLI only the data bytes (not including the additions for alignment) */
#ifdef ENABLE_SMOOTH_STREAMING
#ifdef SYSTEM_TYPE_FUSION

    DLI_SERVER::StoreFragmentPart(m_p_item->GetXconnection(),
				  p_abr_delivery_data->u.persist_info.p_url,
				  data_offset_in_file,
				  p_abr_delivery_data->data_length,
				  p_abr_delivery_data->u.persist_info.is_last_fragment);
#endif
#endif
    read_needed_info.should_consume_all_data  = XTRUE;	/* destination should consume all data */
    read_needed_info.header.p_src	      = p_aligned_data_pointer;         /* pointer to location in data in the chunk input as it got from ABR */
    read_needed_info.header.packet_bytes_data = aligned_num_bytes;              /* number of bytes of data
										   that is part of wanted packets */
    read_needed_info.header.num_bytes	      = aligned_num_bytes;              /* amount of data available at
										   the start position */
    read_needed_info.header.p_src_aux		      = (char*)NULL;
    read_needed_info.header.num_bytes_aux	      = 0;
    read_needed_info.header.garbage_bytes_before      = 0;
    read_needed_info.header.is_begin_of_file	      = XFALSE;
    read_needed_info.header.is_discontinuity	      = XFALSE;
    XI64SetLong(&read_needed_info.header.first_packet_number,0,0);
    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.first_packet_time_stamp,
	    &ms_minus_one64);
    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.last_packet_time_stamp,
	    &ms_minus_one64);

    read_needed_info.header.offset_into_first_packet  = 0;
    read_needed_info.header.is_begin_of_reverse_block = XFALSE;
    read_needed_info.header.is_end_of_reverse_block   = XFALSE;
    read_needed_info.header.is_begin_of_key_frame     = XFALSE;
    read_needed_info.header.is_end_of_key_frame       = XFALSE;
    read_needed_info.header.is_dvb_i_frame	      = XFALSE;
    read_needed_info.header.i_frame_id		      = 0;
    read_needed_info.header.garbage_bytes_after       = 0;
    read_needed_info.header.is_end_of_file	      = XFALSE;


    XDEBUG_TRACE1_2("Abrsrc issued read needed request: num_bytes = %lu, "
		    "p_src = %p, ",
		    read_needed_info.header.num_bytes,
		    read_needed_info.header.p_src);

    /* updating the number of bytes which we have to wait to data was read for */
    m_bytes_waiting_data_was_read = aligned_num_bytes;

    read_needed_info.header.in_band_command.type = DEST_IN_BAND_CMD_TYPE_INVALID ;
    /* issue read needed request to dest */
    m_p_attached_dest->ReadNeeded(this,
				  &read_needed_info);
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Pushing ES data downstream
 * @pre
 *
 * @param p_abr_delivery_data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::PushEsPlayBackData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data)
{
    XDEBUG_DEFINE_FUNC_INFO("PushEsPlayBackData");

    MS_DEST_PUSH   *p_dest = NULL;
    DEST_PUSH_READ_NEEDED_INFO	read_needed_info;
    char  stream_type[16];

    memset(&read_needed_info.header, 0, sizeof(read_needed_info.header));

    read_needed_info.should_consume_all_data  = XTRUE;	/* destination should consume all data */
    read_needed_info.header.p_src	      = p_abr_delivery_data->p_data; /* pointer to location in data in the buffer as it got from ABR */
    read_needed_info.header.packet_bytes_data = p_abr_delivery_data->data_length;/* number of bytes of data
										    that is part of wanted packets */
    read_needed_info.header.num_bytes	      = p_abr_delivery_data->data_length; /* amount of data available at
										     the start position */
    read_needed_info.header.p_src_aux		      = (char*)NULL;
    read_needed_info.header.num_bytes_aux	      = 0;
    read_needed_info.header.garbage_bytes_before      = 0;

    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.first_packet_time_stamp,
	    &ms_minus_one64);
    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.last_packet_time_stamp,
	    &ms_minus_one64);

    /* updating the PES hedaer info in the dest contnet header */
    read_needed_info.header.pes_data_info.is_pes_header_needed		 = XTRUE;
    read_needed_info.header.pes_data_info.is_VC1			 = XFALSE;	/* currently CV1 is not supported in ABR */
    read_needed_info.header.pes_data_info.should_add_vc1_sequence_header = XFALSE;	/* currently CV1 is not supported in ABR */
    read_needed_info.header.pes_data_info.extra_data_length		 = 0;
    read_needed_info.header.pes_data_info.p_extra_data			 = NULL;
    read_needed_info.header.pes_data_info.video_height                   = 0; /* relevant only for VC1 */
    read_needed_info.header.pes_data_info.video_width                    = 0; /* relevant only for VC1 */

    /* if the PTS is invalid than it's indication that we're not in start of frame and PTS is not needed in the PES header */
    if((XULONG)MSUTILS::XI64Hi(&p_abr_delivery_data->u.pes_info.pts) == 0x80000000)
    {
	XDEBUG_TRACE1_0("no need of PTS in the PES header");
	read_needed_info.header.pes_data_info.is_pts_needed_in_pes_header = XFALSE;
	read_needed_info.header.pes_data_info.is_start_of_frame	  = XFALSE;
    }
    else
    {
	XDEBUG_TRACE1_0("PTS is needed in the PES header");
	read_needed_info.header.pes_data_info.is_pts_needed_in_pes_header = XTRUE;
	read_needed_info.header.pes_data_info.is_start_of_frame	  = XTRUE;
	/* set the PTS itself */
	XI64Set(&read_needed_info.header.pes_data_info.pts,
		&p_abr_delivery_data->u.pes_info.pts);
    }

    read_needed_info.header.pes_data_info.is_first_frame = XFALSE;  /* should be true only for VC1*/

    if(p_abr_delivery_data->u.pes_info.stream_id == m_video_stream_id)
    {
	/* bitmask must include video if the stream id to push is video*/
	MS_ASSERT(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_VIDEO);

	sprintf(stream_type, "video");
	stream_type[5] = 0; /* adding  null termoinator*/
	p_dest = m_p_video_dest;
    }
    else if(p_abr_delivery_data->u.pes_info.stream_id == m_audio_stream_id)
    {
	/* bitmask must include audio if the stream id to push is audio */
	MS_ASSERT(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_AUDIO);
	sprintf(stream_type, "audio");
	stream_type[5] = 0; /* adding  null termoinator*/
	p_dest = m_p_audio_dest;
    }
    else if(p_abr_delivery_data->u.pes_info.stream_id == m_subtitles_stream_id)
    {
	/* bitmask must include subtitles if the stream id to push is subtitles */
	MS_ASSERT(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_SUBTITLES);
	sprintf(stream_type, "subtitles");
	stream_type[9] = 0; /* adding  null termoinator*/
	p_dest = m_p_subtitles_dest;
    }
    else
    {
	stream_type[0] = 0;
	MS_ASSERT_ZERO("pes data with unknown stream id!!");
    }

    XDEBUG_TRACE1_3("Abrsrc PES issued read needed request: stream type=%s, num_bytes=%lu, p_src=%p",
		    stream_type,
		    read_needed_info.header.num_bytes,
		    read_needed_info.header.p_src);

    /* updating the number of bytes which we have to wait to data was read for */
    m_bytes_waiting_data_was_read = read_needed_info.header.num_bytes;

    if(p_dest != NULL)
    {
	/* issue read needed request to the right dest */
	p_dest->ReadNeeded(this,
			   &read_needed_info);
    }
    else
    {
	MS_ASSERT_ZERO("didn't find match dest filter");
    }

    /* data injection started, start also track underflow */
    if(m_is_tracking_underflow == XFALSE)
    {
	m_is_tracking_underflow = XTRUE;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::StepIframe()
{
    XDEBUG_DEFINE_FUNC_INFO("StepIframe");
    DEST_CMD		dest_command;

    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_IDLE:
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	    PumpingFsmSetState(E_PUMP_FSM_STATE_STEPPING_IFRAME);

	    XDEBUG_TRACE1_0("calling the sink filter to step the next iframe");
	    dest_command.tag = E_DEST_CMD_STEP_IFRAME;

	    if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	    {
		MS_ASSERT(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_VIDEO);
		m_p_video_dest->Command(this, &dest_command);
	    }
	    else if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_NDS_ABR)
	    {
		m_p_attached_dest->Command(this, &dest_command);
	    }
	    else
	    {
		MS_ASSERT_ZERO("StepIframe in unexpected ABR streaming mode!");
		ReleaseAbrRenderDataSemaphoreIfNeeded();
	    }
	    break;

	case  E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    XDEBUG_TRACE1_0("got step iframe request during speed transition, discarding the iframe");
	    ReleaseAbrRenderDataSemaphoreIfNeeded();
	    break;
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    MS_ASSERT_ZERO("Step Iframe request is not expected during iframe stepping cycle!!");
	    ReleaseAbrRenderDataSemaphoreIfNeeded();
	    break;
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	    MS_ASSERT_ZERO("Step Iframe request in unexpected pumping fsm state!!");
	    /*releasing the render data semaphore so we'll not bloack ABRlib thread*/
	    ReleaseAbrRenderDataSemaphoreIfNeeded();
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid pumping FSM state");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
/**
 * @brief handling Data Was Read request from destination filter
 * @pre
 *
 * @param ms_status
 * @param p_info data was read info
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandlePumpEventDataWasRead (_in_ MS_STATUS                            ms_status,
						_in_ const SRC_PUSH_DATA_WAS_READ_INFO   *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventDataWasRead");

    MS_ASSERT(ms_status == MS_STATUS_OK);

    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	    if(IsInjectionDone(p_info) == XTRUE)
	    {
		PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
		/*releasing ABR pumping thread */
		ReleaseAbrPumpingSemaphoreIfNeeded();
	    }
	    break;
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	    if(IsInjectionDone(p_info) == XTRUE)
	    {
		PumpingFsmSetState(E_PUMP_FSM_STATE_UNDERFLOW_IDLE);
		/*releasing ABR pumping thread */
		ReleaseAbrPumpingSemaphoreIfNeeded();
	    }
	    break;
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	    if(IsInjectionDone(p_info) == XTRUE)
	    {
		PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_SET_POSITION);
		/*releasing ABR pumping thread */
		ReleaseAbrPumpingSemaphoreIfNeeded();
	    }
	    break;
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	    if(IsInjectionDone(p_info) == XTRUE)
	    {
		/* stay in the same state and release the ABR pumping thread anyway */
		ReleaseAbrPumpingSemaphoreIfNeeded();

		if(m_is_pending_set_position_req == XTRUE)
		{
		    /* mark this pending request as done, and start perform the SetPosition operation*/
		    m_is_pending_set_position_req = XFALSE;
		    /* starting the SetPosition process which includes:
		       1) Clear Edge of File flags
		       2) stop ABR data delivery
		       3) flush decoders buffres
		       4) performing the ABRSeek operation
		       5) wait to StreamingReady Callback to start back the ABR data delivery
		    */

		    /* Clear edge of file flags upon SetPosition */
		    XDEBUG_WARN1_0("Clearing edge of file flags");
		    m_p_item->SetEofStatus(XFALSE, XFALSE);
		    m_is_edge_of_content = XFALSE;
		    m_is_end_of_file = XFALSE;

		    StopAbr(XFALSE, /* not part of job*/
			    XTRUE, /*notification is needed*/
			    XFALSE, /* stop track underflows */
			    MS_ABR_STOP_MODE_STOP_DELIVERY);
		}
		else
		{
		    MS_ASSERT_ZERO(" Data was read event is not expected in E_PUMP_FSM_STATE_WAIT_SET_POSITION state");
		}
	    }
	    break;
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    if(IsInjectionDone(p_info) == XTRUE)
	    {
		/* stay in the same state and release the ABR pumping thread anyway */
		ReleaseAbrPumpingSemaphoreIfNeeded();

		if(m_is_pending_set_speed_req == XTRUE)
		{
		    XDEBUG_TRACE1_0("starting a pended speeed transition");
		    /* mark this pending request as done, and start perform the SetSpeed transition */
		    m_is_pending_set_speed_req = XFALSE;
		    StartSpeedTransition();
		}
		else
		{
		    MS_ASSERT_ZERO("data was read event is not expected in speed transitop state if there is no pending speed command");
		}
	    }
	    break;
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    MS_ASSERT_ZERO("unexpected event 'DATA_WAS_READ' in E_PUMP_FSM_STATE_STEPPING_IFRAME state")
		break;
	case E_PUMP_FSM_STATE_IDLE:
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	    MS_ASSERT_ZERO("unexpected event 'DATA_WAS_READ' in IDLE state")
		break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state state")
		break;
    }

    return;
}

/*-------------------------------------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandlePumpEventFrameDecoded()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventFrameDecoded");

    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:

	    if (m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	    {
		XDEBUG_TRACE1_0("frame was decoded, going to flush buffers");
		/* flush the  buffers before enabling pushing data of the next iframe */
		m_empty_buffers_reason = E_EMPTY_BUFFERS_REASON_BETWEEN_IFRAMES;

		/* flushing the video decoder between iframes */
		SendEmptyBuffersRequest(E_EMPTY_BUFFER_DEST_VIDEO);
	    }
	    else /* not smooth streaming playback - no need to flush the buffers as exact I frames are delivered */
	    {
		XDEBUG_TRACE1_0("step iframe done, free ABR render sem");
		/* free the abr rendering semaphore to signal ABR that the rendering of the pushed
		   iframe is done */
		ReleaseAbrRenderDataSemaphoreIfNeeded();
		PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE); /* done with this Iframe cycle
							      move to idle */
	    }
	    break;

	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	    /* stay in the same state and release the rendering sem anyway */
	    ReleaseAbrRenderDataSemaphoreIfNeeded();

	    if(m_is_pending_set_position_req == XTRUE)
	    {
		/* mark this pending request as done, and start perform the SetPosition operation*/
		m_is_pending_set_position_req = XFALSE;
		/* starting the SetPosition process which includes:
		   1) Clear Edge of File flags
		   2) stop ABR data delivery
		   3) flush decoders buffres
		   4) performing the ABRSeek operation
		   5) wait to StreamingReady Callback to start back the ABR data delivery
		*/

		/* Clear edge of file flags upon SetPosition */
		XDEBUG_WARN1_0("Clearing edge of file flags");
		m_p_item->SetEofStatus(XFALSE, XFALSE);
		m_is_edge_of_content = XFALSE;
		m_is_end_of_file = XFALSE;

		StopAbr(XFALSE, /* not part of job*/
			XTRUE, /*notification is needed*/
			XFALSE, /* stop track underflows */
			MS_ABR_STOP_MODE_STOP_DELIVERY);
	    }
	    else
	    {
		MS_ASSERT_ZERO("Frame Decoded event is not expected in WAIT_SET_POSITION state if there is no pending speed command");
	    }
	    break;

	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    /* stay in the same state and release the rendering sem anyway */
	    ReleaseAbrRenderDataSemaphoreIfNeeded();

	    if(m_is_pending_set_speed_req == XTRUE)
	    {
		XDEBUG_TRACE1_0("starting a pended speeed transition");
		/* mark this pending request as done, and start perform the SetSpeed transition */
		m_is_pending_set_speed_req = XFALSE;
		StartSpeedTransition();
	    }
	    else
	    {
		MS_ASSERT_ZERO("Frame Decoded event is not expected in speed transitop state if there is no pending speed command");
	    }
	    break;

	case E_PUMP_FSM_STATE_IDLE:
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	    MS_ASSERT_ZERO("event 'FRAME_DECODED' in unexpected state")
		break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state state")
		break;
    }

    return;
}

/*-------------------------------------------------------------------------------------------------------*/
XBOOL ABRSRC_ASYNC_FILTER::IsInjectionDone(_in_ const SRC_PUSH_DATA_WAS_READ_INFO   *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("IsInjectionDone");
    XBOOL injection_is_done  = XFALSE;

    MS_ASSERT(p_info->bytes_read <= m_bytes_waiting_data_was_read);
    m_bytes_waiting_data_was_read -= p_info->bytes_read;

    XDEBUG_TRACE3_1("Number of bytes waiting to be read %d", m_bytes_waiting_data_was_read);

    if((m_bytes_waiting_data_was_read == 0) || (p_info->processing_done == XTRUE))
    {
	XDEBUG_TRACE3_0("injection is done");
	injection_is_done = XTRUE;
    }
    return injection_is_done;
}


void ABRSRC_ASYNC_FILTER::HandlePumpEventUnderflow()
/*!<
  \Description: Event handler of the E_PUMP_FSM_EVENT_UNDERFLOW event.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventUnderflow");

    XBOOL		raise_item_event = XFALSE;
    ABR_CALL_REQUEST	abr_call_req;

    XDEBUG_TRACE3_0("");


    switch (m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_IDLE:
	    /* this is the most expected state to be in, because underflow
	       should arrive when waiting for data */
	    PumpingFsmSetState(E_PUMP_FSM_STATE_UNDERFLOW_IDLE);
	    /* raise event */
	    raise_item_event = XTRUE;
	    break;

	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	    /* this state is a bit unexpected, because we expect all data to
	       be read before the decoder reaches underflow. It might happen if a filter
	       down stream is delaying the reads */
	    PumpingFsmSetState(E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ);
	    /* raise event */
	    raise_item_event = XTRUE;
	    break;

	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    /* we don't want to raise underflow during SetPosition/set trickmodes process */
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	    /* ignore underflow event was raised already*/
	    raise_item_event = XFALSE;
	    break;

	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    break;
    }

    if (raise_item_event)
    {
#if defined (ABR_FUSION_TYPE)
	/* in Fusion the event of chunk loss should be raised only after NO_FRAME_TO_PRESENT was raised,
	   so we have to raise the unlocked event here.
	   if it's just undrflow but no chunk loss the regular underflow event will be raised */
	if(m_is_chunk_loss_reported == XTRUE)
	{
	    RaiseSignalUnlockedEvent();
	}
	else
	{
	    ITEM_EVENT  item_event;
	    item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW;
	    m_p_item->RaiseEvent(&item_event);
	    /* inaddition to raise the underflow event also notify ABR about the underflow */
	    abr_call_req.type                   = ABR_CALL_REQUEST_TYPE_UNDERFLOW_NOTIFICATION;
	    abr_call_req.abr_session            = m_abr_session;
	    abr_call_req.is_part_of_job         = XFALSE;
	    abr_call_req.is_notification_needed = XFALSE;
	    SendCommandToAbr(&abr_call_req);
	}
#else
	ITEM_EVENT      item_event;
	item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW;
	m_p_item->RaiseEvent(&item_event);

	/* inaddition to raise the underflow event also notify ABR about the underflow */
	abr_call_req.type                   = ABR_CALL_REQUEST_TYPE_UNDERFLOW_NOTIFICATION;
	abr_call_req.abr_session            = m_abr_session;
	abr_call_req.is_part_of_job         = XFALSE;
	abr_call_req.is_notification_needed = XFALSE;
	SendCommandToAbr(&abr_call_req);
#endif
    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandlePumpEventSetPosition()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventSetPosition");

    /* from this point until the setPosition action is done data delivery from ABR is not expected
       there is short time at the end of the setposition process between the point we called ABRStart
       and the point we reported started done to the high level that injection will be allowed */
    m_in_set_position_anable_injection = XFALSE;

    switch (m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	case E_PUMP_FSM_STATE_IDLE:
	    XDEBUG_TRACE3_0("Starting the set position process");
	    PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_SET_POSITION);
	    /* set this flag to false so if we got a set position request befor casi of previews set position
	       was raised, we'll not call AbrStart as we're again in set position process */
	    m_is_waiting_cw_after_set_position = XFALSE;
	    /* starting the SetPosition process which includes:
	       1) Clear Edge of File flags
	       2) stop ABR data delivery
	       3) flush decoders buffres
	       4) performing the ABRSeek operation
	       5) wait to StreamingReady Callback to start back the ABR data delivery
	    */

	    /* Clear edge of file flags upon SetPosition */
	    XDEBUG_WARN1_0("Clearing edge of file flags");
	    m_p_item->SetEofStatus(XFALSE, XFALSE);
	    m_is_edge_of_content = XFALSE;
	    m_is_end_of_file = XFALSE;


	    StopAbr(XFALSE, /* not part of job*/
		    XTRUE, /*notification is needed*/
		    XFALSE, /* stop track underflows */
		    MS_ABR_STOP_MODE_STOP_DELIVERY);
	    break;
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    /* moving to Wait to Set Position state, so once the injection is done we'll start perform the Setposition process */
	    PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_SET_POSITION);
	    m_is_pending_set_position_req = XTRUE;
	    break;
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	    MS_ASSERT_ZERO("the MS high level shold avoid a SetPosition request when there is an active request already");
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandlePumpEventSetSpeed()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventSetSpeed");

    switch (m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	case E_PUMP_FSM_STATE_IDLE:
	    PumpingFsmSetState(E_PUMP_FSM_STATE_SET_SPEED_TRANSITION);
	    StartSpeedTransition();
	    break;
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    PumpingFsmSetState(E_PUMP_FSM_STATE_SET_SPEED_TRANSITION);
	    m_is_pending_set_speed_req = XTRUE;
	    XDEBUG_TRACE1_0("holding the SetSpeed command until the current injection cycle is done");
	    break;
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    MS_ASSERT_ZERO("MS shold avoid a SetSpeed request to abrsrc when there is an active SetPosition request");
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    break;
    }
    return;
}

void ABRSRC_ASYNC_FILTER::DownloadDoneCallback(MS_STATUS ms_status, void* p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DownloadDoneCallback");
    ITEM_EVENT          item_event;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;

    XDEBUG_ASSERT(MS_STATUS_OK == ms_status);

    p_abrsrc->m_p_item->SetEofStatus(XTRUE,
				     XBOOLIFY(!p_abrsrc->m_is_end_of_file));

    item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
    item_event.u.edge_reached.is_end_of_file = XTRUE;
    p_abrsrc->m_p_item->RaiseEvent(&item_event);

}
/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::StartSpeedTransition()
{
    XDEBUG_DEFINE_FUNC_INFO("StartSpeedTransition");

    if (m_p_item->IsAtEdgeOfFile())
    {
	/* If at Edge of File state and the new speed is in the other direction,
	   then clear the Edge of File flags. Transitions to speed 0 are ignored */
	if (((m_speed_info.speed > 0) && (!m_is_end_of_file))
	    || ((m_speed_info.speed < 0) && (m_is_end_of_file)))
	{
	    /* Speed transition to FF while in BOF state or
	       speed transition to RW while in EOF */
	    m_p_item->SetEofStatus(XFALSE, XFALSE);
	    m_is_edge_of_content = XFALSE;
	    m_is_end_of_file = XFALSE;
	}
    }

    switch(m_speed_info.transition_type)
    {
	case SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL:
	    /*moving to idle to avoid a raise condition where ABRlib starts the data delivery and we're not in idle state yet */
	    PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);

	    XDEBUG_TRACE1_0("ABRResume going to be called set m_abr_data_delivery_stopped=false");
	    m_abr_data_delivery_stopped=XFALSE;

	    if((m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK) && (m_rendering_started == XFALSE))
	    {
		SendSetSpeedCommand(XFALSE /* don't send the speed(1000) command to the dest frilter, because we should wait to ABRlib to signal that first burst is done [RenderData(start) call]*/,
				    XTRUE /* send the AbrResume command to Abrlib */);
	    }
	    else
	    {
		SendSetSpeedCommand(XTRUE /* send the speed(1000) command to the dest frilter */,
				    XTRUE /* send the AbrResume command to Abrlib */);
	    }
	    break;

	case SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE:
	    /* last action in the transition */
	    PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);

	    XDEBUG_TRACE1_0("ABRpause going to be called set m_abr_data_delivery_stopped=true");
	    m_abr_data_delivery_stopped=XTRUE;

	    SendSetSpeedCommand(XFALSE /* don't send speed(0) command to dest filter yet, it will be sent when get the dlivery changed mode  */,
				XTRUE /* send the paus command to Abrlib*/);
	    break;

	case SPEED_TRANSITION_TYPE_TM_TO_PAUSE:
	case SPEED_TRANSITION_TYPE_TM_TO_NORMAL:
	case SPEED_TRANSITION_TYPE_ANY_TO_TM:
	    /* signal that SetSpeed(1000) should not be called when AbrStart will be called during the setspeed transition
	       and that we should wait for first burst when moving from TM to non zero speed */
	    m_rendering_started = XFALSE;
	    /*
	      when starting a trick mode transition or when going out from TM to normal speed or speed '0' the process includes:
	      1) stop ABR data delivery
	      2) flush decoders buffres (this action should also stop the decoders)
	      3) sending the match SetSpeed command to ABRlib
	      4) restart back the ABR data delivery
	    */

	    StopAbr(XFALSE,	/* not part of job*/
		    XTRUE,	/* notification is needed */
		    XFALSE,	/* stop track underflows */
		    MS_ABR_STOP_MODE_STOP_DELIVERY | MS_ABR_STOP_MODE_STOP_RECEIPT | MS_ABR_STOP_MODE_DISCARD_BUFFERED);
	    break;

	case SPEED_TRANSITION_TYPE_NO_CHANGE:
	    MS_ASSERT_ZERO("speed transition shouldn't start for SPEED_TRANSITION_TYPE_NO_CHANGE");
	    break;
	case SPEED_TRANSITION_TYPE_INVALID:
	case SPEED_TRANSITION_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid speed transition type");
	    break;
    }

    return;
}
/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandlePumpEventSetSpeedDone()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventSetSpeedDone");

    XBOOL is_to_report_set_speed_done = XFALSE;

    switch(m_speed_info.transition_type)
    {
	case SPEED_TRANSITION_TYPE_ANY_TO_TM:
	    XDEBUG_TRACE1_0("Set Trickmods process is done, calling ABR to start deliver I-frames");
	    /* signal ABR-lib to start the data delivery back */
	    StartAbr(XFALSE /* not part of a job */,
		     XTRUE/* notification is needed*/);
	    is_to_report_set_speed_done = XTRUE;
	    break;
	case SPEED_TRANSITION_TYPE_TM_TO_NORMAL:
	case SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL:
	    is_to_report_set_speed_done = XTRUE;
	    break;
	case SPEED_TRANSITION_TYPE_TM_TO_PAUSE:
	case SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE:
	    is_to_report_set_speed_done = XFALSE; /* will be reported when ABRlib will notify that delivery mode changed*/
	    break;

	case SPEED_TRANSITION_TYPE_NO_CHANGE:
	    MS_ASSERT_ZERO("speed event is not expected for SPEED_TRANSITION_TYPE_NO_CHANGE");
	    break;
	case SPEED_TRANSITION_TYPE_INVALID:
	case SPEED_TRANSITION_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid speed transition type");
	    break;
    }


    if (is_to_report_set_speed_done == XTRUE)
    {
	if(m_speed_info.speed_cb_func)
	{
	    /* calling back to the caller to report set speed action is done */
	    m_speed_info.speed_cb_func(m_p_item,
				       m_speed_info.speed,
				       MS_STATUS_OK);
	}
	else
	{
	    XDEBUG_WARN1_0("set speed callback function is null");
	}
    }

    return;
}
/**
 * Query the response for the header specified.
 *
 * The caller must copy the data returned from this function if it is used immediately.
 * @param[in] handle HTTP handle against which request was sent (response is linked to last request).
 * @param[in] responseHeader The header to parse
 * @param[out] responseValue If the header was present in the response, this is its value. MUST be NULL terminated
 * @return
 * - If the header requested is available: ABR_HEADER_PRESENT.
 * - If the header requested is not available: ABR_HEADER_MISSING.
 * - If the function does not support parsing of the header specified: ABR_HEADER_PARSING_NOT_SUPPORTED.
 */
ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const headerField, const char ** const responseValue)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrGetResponseHeader");

    NET_LAYER::NETWORK_HEADER	 header;
    NET_LAYER::NETWORK_HEADER	*p_header;
    ABR_HEADER_PARSE_STATUS parseStatus = ABR_HEADER_PARSING_NOT_SUPPORTED;
    enum ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION ;
    ABR_DOWNLOADER *abr_downloader = (ABR_DOWNLOADER*)downloadHandle;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = NULL;

    MS_ASSERT(downloadHandle != NULL);
    MS_ASSERT(headerField != NULL);

    if((downloadHandle != NULL)&&(headerField != NULL))
    {
	abr_downloader->GetDownloaderSource(&p_abrsrc);

	session_type = p_abrsrc->GetABRDownloadSessionType(downloadHandle);

	if ( session_type == INVALID_SESSION)
	{
	    MS_ASSERT("invalid http handle");
	    return parseStatus;
	}

	XDEBUG_TRACE1_1("%s header parsing requested", headerField);
	if (strncmp(headerField, "Location", sizeof("Location")) == 0)
	{
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_REDIRECTED_URL;
	    p_header = abr_downloader->m_network_headers.Find(&header);
	    if (p_header != NULL)
	    {
		parseStatus = ABR_HEADER_PRESENT;
		*responseValue = p_header->u.m_p_url;
	    }
	    else
	    {
		parseStatus = ABR_HEADER_MISSING;
		XDEBUG_WARN1_1("%s header not present", headerField);
	    }
	}
	else if (strncmp(headerField, "Content-Length", sizeof("Content-Length")) == 0)
    {
        if((abr_downloader->m_is_chunked_encoding == false) && (abr_downloader->m_current_downloaded_chunk_size > 0))
        {
            parseStatus = ABR_HEADER_PRESENT;
            *responseValue = abr_downloader->m_current_downloaded_content_length;
            XDEBUG_TRACE2_1("responseHeader=%s",*responseValue);
        }
        else
        {
            parseStatus = ABR_HEADER_MISSING;
            XDEBUG_WARN1_1("%s header not present", headerField);
        }
    }
	else
	{
	    XDEBUG_WARN1_1("%s header parsing not supported", headerField);
	}
    }
    XDEBUG_TRACE3_2("responseHeader=%s : parseStatus=%d",headerField,parseStatus);
    return parseStatus;
}
 /*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<< ABR callback functions implementation >>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/**
 * @brief callback from the ABR lib to deliver AV content
 switching to the event manager befor taking care and holding the ABR lib on semaphore until injection is done (data was read got)
 * @pre
 *
 * @param abr_session the ABR lib buffering and delivering shared session handle
 * @param p_data pointer to the data
 * @param data_length length of the data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
#ifdef ENABLE_ABR_USE_STREAM_FLAGS
void ABRSRC_ASYNC_FILTER::ABRDataCallback(ABR_SESSION		abr_session,
				    const char* const	p_data,
				    const unsigned long	data_length,
				    const unsigned int  stream_flags)
#else
    void ABRSRC_ASYNC_FILTER::ABRDataCallback(ABR_SESSION		abr_session,
					const char* const	p_data,
					const unsigned long	data_length)
#endif
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRDataCallback");

    NFY_ABR_REQUEST	 req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS
    char *p_writeable_data = (char *)p_data;
#endif

    /* sanity check to verify that ABR and our object have the same session hanlde */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    req.type				  = NFY_ABR_TYPE_DATA_DELIVERY;
    req.u.abr_delivery_data.p_data	  = (char*)p_data;
    req.u.abr_delivery_data.data_length   = data_length;
    req.u.abr_delivery_data.delivery_type = DATA_DELIVERY_TYPE_TS_PLAYBACK;

#ifdef ENABLE_ABR_USE_STREAM_FLAGS
    req.u.abr_delivery_data.stream_flags   = stream_flags;
#endif

    /*data goes to demux must be in quantum of packet size */
    MS_ASSERT((data_length % 188) == 0);

    XDEBUG_TRACE3_2("abr data: p_data=%p, data_length=%d",
		    (char*)req.u.abr_delivery_data.p_data,
		    (int)req.u.abr_delivery_data.data_length);

#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS
    /* if restamping active then change the PID for those packets that need to be restamped. */
    if (p_abrsrc->m_pid_restamping_active)
    {
        MSTSUTILS_RestampRemappedPidsInTs(p_writeable_data, data_length, p_abrsrc->m_ts_remap_info);
    }
#endif /* MS_RESTAMP_PID_IN_TS_FOR_HLS */


    /* marking the pumping sync semaphore as taken before sending the request to the
       event manager thread to avoid race conditions */
    p_abrsrc->m_IsPumpingSemTaken = XTRUE;

    /* switching to event manager thread to perform the actual injection */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));

    /* hold ABR callback until data is fully consumed by the drivers */
    p_abrsrc->TakeAbrPumpingSemaphore();

    return;
}

#ifdef ALTERNATE_AUDIO_SUPPORT
/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ABRHandleALLPesCallback(ABR_SESSION	abr_session,
					    const ABR_PES *const p_pes,const unsigned int  stream_flags)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRHandleALLPesCallback");

    ABRSRC_ASYNC_FILTER   *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
    NFY_ABR_REQUEST  req;
    uint64_t             low_64_mask  = 0x00000000ffffffff;
    uint32_t             pts_low;
    uint32_t             pts_high;
    XBOOL is_audio_stream = XFALSE;

    /* sanity check to verify that ABR and our object have the same session hanlde */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    /*Need to handle only for the Audio */

    for(int indx=0; indx < p_abrsrc->m_non_ts_components.num_components; indx++)
    {
        if(p_pes->_id == p_abrsrc->m_non_ts_components.components[indx].m_stream_id)
        {
            is_audio_stream = p_abrsrc->m_non_ts_components.components[indx].m_type == MS_COMPONENT_AUDIO ? XTRUE : XFALSE;
        }
    }

    if(is_audio_stream )
    {
        /* Need to conver PES to TS */
        req.type      = NFY_ABR_TYPE_DATA_DELIVERY;
        req.u.abr_delivery_data.p_data        = (char*)p_pes->_data->_data;
        req.u.abr_delivery_data.data_length   = (XULONG)p_pes->_data->_dataLength;
        req.u.abr_delivery_data.delivery_type = DATA_DELIVERY_TYPE_TS_PLAYBACK;

        if(p_pes->_pts != ABR_PTS_90_KHZ_UNDEFINED)
        {
            /* converting  int64 to XI64 */
            pts_high    = (p_pes->_pts >> 32) & low_64_mask;
            pts_low     = (p_pes->_pts & low_64_mask);
        }
        else
        {
            /* if the PTS from ABRlib is invalid, mark it as invalid in the MS way (The MSB should be set) */
            pts_high    = 0x80000000;
            pts_low     = 0x0;
        }

        XI64SetLong(&req.u.abr_delivery_data.u.pes_info.pts, pts_high, pts_low);

        req.u.abr_delivery_data.u.pes_info.stream_id   = (XULONG)p_pes->_id;

        XDEBUG_TRACE1_5("abr pes data: p_data=%p, data_length=%d, pts=(%ld, %lu), stream_id=%lu",
                        (char*)req.u.abr_delivery_data.p_data,
                        (int)req.u.abr_delivery_data.data_length,
                        MSUTILS::XI64Hi(&req.u.abr_delivery_data.u.pes_info.pts),
                        MSUTILS::XI64Low(&req.u.abr_delivery_data.u.pes_info.pts),
                        req.u.abr_delivery_data.u.pes_info.stream_id);

        /* marking the pumping sync semaphore as taken before sending the request to the
           event manager thread to avoid race conditions */
        p_abrsrc->m_IsPumpingSemTaken = XTRUE;

        /* switching to event manager thread to perform the actual injection */
        EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
                              p_abrsrc,
                              &req,
                              sizeof(NFY_ABR_REQUEST));

        /* hold ABR callback until data is fully consumed by the drivers */
        p_abrsrc->TakeAbrPumpingSemaphore();
    }

    return;
}
#endif /* ALTERNATE_AUDIO_SUPPORT */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/**
 * @brief callback from ABRlib to control the decoders
 * @pre
 *
 * @param abr_session
 * @param render_type can be start/stop/step
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRRenderDataCallback(ABR_SESSION abr_session, const ABR_RENDER_TYPE render_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRRenderDataCallback");

    NFY_ABR_REQUEST      req;
    ABRSRC_ASYNC_FILTER       *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    /* sanity check to verify that ABR and our object have the same session hanlde */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    req.type = NFY_ABR_TYPE_RENDER_DATA;
    req.u.abr_render_data.render_type = render_type;

    XDEBUG_TRACE1_1("abr render data type = %d", req.u.abr_render_data.render_type);

    /* marking the rendering sync semaphore as taken before sending the request to the
       event manager thread to avoid race conditions */
    p_abrsrc->m_IsRenderingSemTaken = XTRUE;

    /* switching to event manager thread to perform the actual injection */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));

    /* hold ABR callback until we're done with the data memcpy */
    p_abrsrc->TakeAbrRenderDataSemaphore();

    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief callback from the ABR lib to inform that data is ready to be delivered
 Actual delivery will start only when MS calls the ABRStart function
 * @pre
 *
 * @param abr_session the ABR lib buffering and delivering shared session handle
 * @param p_chunk_info info described the first chunk to be delivered (PAT, PMT, ECM, I frame indexing)
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRStreamingReadyCallback(ABR_SESSION	     abr_session,
					      const ABR_CHUNK_INFO	*p_chunk_info,
					      int			 folowing_buffer_flush,
					      int                         following_ecm_change)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStreamingReadyCallback");

    XULONG		x		  = 0;
    NFY_ABR_REQUEST req;

     ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE1_0("Streaming is ready callback!!");

    /* sanity check to verify that ABR and our object are in the same session */
     MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

     /* we're using the same functions of start chunk as the fuctionality of both of them is the same */
     req.type = NFY_ABR_STREAMING_READY;
     /* req.u.abr_chunk_info = *p_chunk_info; */

     XDEBUG_TRACE1_4("p_chunk_info->_pmt=%x, p_chunk_info->_pmtLength=%d, following_ecm_change=%d, folowing_buffer_flush=%d",
 		    p_chunk_info->_pmt, p_chunk_info->_pmtLength, following_ecm_change, folowing_buffer_flush);

     /* copying the data each field separately as there are some pointers on the ABR lib stack */
     if (p_chunk_info->_patLength > PAT_PMT_BUFFER_MAX_SIZE)
    {
        XDEBUG_WARN1_2("Chunk contains PAT of length %d - only %d is supported so some will be lost", p_chunk_info->_patLength, PAT_PMT_BUFFER_MAX_SIZE);
         req.u.ms_chunk_info.pat_length = PAT_PMT_BUFFER_MAX_SIZE;
     }
     else
     {
	req.u.ms_chunk_info.pat_length = p_chunk_info->_patLength;
   }
     memcpy(req.u.ms_chunk_info.pat_buff, p_chunk_info->_pat, req.u.ms_chunk_info.pat_length);

   if (p_chunk_info->_pmtLength > PAT_PMT_BUFFER_MAX_SIZE)
     {
       XDEBUG_WARN1_2("Chunk contains PMT of length %d - only %d is supported so some will be lost", p_chunk_info->_pmtLength, PAT_PMT_BUFFER_MAX_SIZE);
      req.u.ms_chunk_info.pmt_length = PAT_PMT_BUFFER_MAX_SIZE;
   }
   else
    {
	req.u.ms_chunk_info.pmt_length = p_chunk_info->_pmtLength;
    }
    memcpy(req.u.ms_chunk_info.pmt_buff, p_chunk_info->_pmt, req.u.ms_chunk_info.pmt_length);

    req.u.ms_chunk_info.is_psi_changed_flag = p_chunk_info->_psiChangedFlag;
    req.u.ms_chunk_info.first_chunk_PTS = p_chunk_info->_firstPTS;

     if(folowing_buffer_flush == 1)
   {
	req.u.ms_chunk_info.is_followoing_buffer_flush = XTRUE;
   }
    else
   {
 	req.u.ms_chunk_info.is_followoing_buffer_flush = XFALSE;
    }

    if(following_ecm_change == 1)
    {
	req.u.ms_chunk_info.is_followoing_ecm_change = XTRUE;
    }
    else
    {
	req.u.ms_chunk_info.is_followoing_ecm_change = XFALSE;
    }

    /* switch to event manager thread */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief
 * @pre
 *
 * @param ABR_SESSION
 * @param oldDeliveryMode
 * @param newDeliveryMode
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRDeliveryModeChamgeCompletedCallback(ABR_SESSION abr_session,
							   const enum ABR_DELIVERY_MODE oldDeliveryMode,
							   const enum ABR_DELIVERY_MODE newDeliveryMode)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRDeliveryModeChamgeCompletedCallback");

    NFY_ABR_REQUEST req;

    ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_0("ABR delivery mode changed");

    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    req.type = NFY_ABR_DELIVERY_MODE_CHANGED;
    req.u.abr_delivery_mode.old_state = oldDeliveryMode;
    req.u.abr_delivery_mode.new_state = newDeliveryMode;

    /* switch to event manager thread */
    EVENTMGR_CallNfyFunc(EventManagerCallbackDispatcher,
			 p_abrsrc,
			 &req,
			 sizeof(NFY_ABR_REQUEST));
}

/*---------------------------------------------------------------------------*/
/**
 * @brief
 * @pre
 *
 * @param abr_sessoin session of ABRlib
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRChunkLossOnFirstChunkCallback(ABR_SESSION abr_session)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRChunkLossOnFirstChunkCallback");

    NFY_ABR_REQUEST req;

    ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE1_0("Chunk loss on first chunk after tunning or SetPosition!!");

    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    /* we're using the same functions of start chunk as the fuctionality of both of them is the same */
    req.type = NFY_ABR_FIRST_CHUNK_IS_LOSS;
    /*  req.u.abr_chunk_info = *p_chunk_info; */

    /* switch to event manager thread */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief callback from the ABR lib to inform about start of a new chunk
 (called before data of new chunk is being delivered)

 * @pre
 *
 * @param abr_session the ABR lib buffering and delivering shared session handle
 * @param p_chunk_info info described the first chunk to be delivered (PAT, PMT, ECM, I frame indexing)
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRStartChunkCallback(ABR_SESSION		 abr_session,
					  const ABR_CHUNK_INFO   *p_chunk_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStartChunkCallback");

    XULONG		x		  = 0;
    NFY_ABR_REQUEST	req;

    ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_0("start of chunk callback!!");

    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    if(p_chunk_info == NULL)
    {
	XDEBUG_TRACE1_0("ABR reported chunk loss!!");
	req.type = NFY_ABR_CHUNK_LOSS;
    }
    else
    {
	req.type = NFY_ABR_START_CHUNK;
	/* req.u.abr_chunk_info = *p_chunk_info; */


	/* copying the data each field separately as there are some pointers on the ABR lib stack */
	memcpy(req.u.ms_chunk_info.pat_buff, p_chunk_info->_pat, p_chunk_info->_patLength);
	req.u.ms_chunk_info.pat_length = p_chunk_info->_patLength;

	memcpy(req.u.ms_chunk_info.pmt_buff, p_chunk_info->_pmt, p_chunk_info->_pmtLength);
	req.u.ms_chunk_info.pmt_length = p_chunk_info->_pmtLength;

	req.u.ms_chunk_info.is_psi_changed_flag = p_chunk_info->_psiChangedFlag;
	req.u.ms_chunk_info.first_chunk_PTS = p_chunk_info->_firstPTS;

    }

    /* switch to event manager thread */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief callback from the ABR to indicate start of delivering
 * @pre
 *
 * @param abr_session the ABR lib buffering and delivering shared session handle
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRStartOfContentCallback(ABR_SESSION      abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStartOfContentCallback");

    NFY_ABR_REQUEST req;

    ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    req.type = NFY_ABR_START_OF_CONTENT;


    /*  switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;

}

/**
 * @brief notification from ABR-lib for EOF. expected only in case of VOD event
 * @pre
 *
 * @param abr_session
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABREndOfContentCallback(ABR_SESSION      abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABREndOfContentCallback");

    NFY_ABR_REQUEST req;

    ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    XDEBUG_TRACE1_0("EOF notification from ABR lib");

    req.type = NFY_ABR_END_OF_CONTENT;

    /*  switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief callback from the ABR to inducate end of chunk delivery
 * @pre
 *
 * @param abr_session the ABR lib buffering and delivering shared session handle
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABREndChunkCallback(ABR_SESSION		abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABREndChunkCallback");

    NFY_ABR_REQUEST req;

    ABRSRC_ASYNC_FILTER *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_0("ABR reported --- END OF CHUNK ---");

    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    req.type = NFY_ABR_END_CHUNK;


    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;

}

/*---------------------------------------------------------------------------*/
/**
 * @brief  a notofication from ABR-lib that we're staying pause in an expiered point
 (data of this pointc is no longer exsit in CDN). in this case we have to raise event to the high level to signal that.
 highe level is expected to perform  set position to some valid point in this case.
 * @pre
 *
 * @param abr_session
 * @param expiringInMs in how millis from now this point will became expiered (we're using only 0 for now)
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRHandleReviewBufferExpiringCallback(ABR_SESSION   abr_session,
							  XULONG expiring_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRHandleReviewBufferExpiringCallback");

    NFY_ABR_REQUEST	req;

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_0("in");
    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    if(expiring_in_milli == 0)
    {
	XDEBUG_TRACE3_0("got position expiered notification from ABR-lib");
	req.type = NFY_ABR_POSITION_EXPIRED;
	/* switching to event manager thread to handle this event */
	EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			      p_abrsrc,
			      &req,
			      sizeof(NFY_ABR_REQUEST));
    }
    else
    {
	XDEBUG_WARN1_0("got review buffer expiered notification from ABR-lib in non 0 time ahead, doing nothing");
    }
    return;

}

/*---------------------------------------------------------------------------*/
/**
 * @brief callback from the ABR to inform interesting news (for detailes SA HandleStatusCatcherABREvent function)
 * @pre
 *
 * @param abr_session
 * @param abr_status_catcher_code
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa HandleStatusCatcherABREvent function
 */

void ABRSRC_ASYNC_FILTER::ABRStatusCatcherCallback(ABR_SESSION	abr_session,
					     ABR_STATUS          abr_status_catcher_code)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStatusCatcherCallback");

    NFY_ABR_REQUEST	req;

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);


    XDEBUG_TRACE3_0("in");
    /* sanity check to verify that ABR and our object are in the same session */
    /* MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session); */

    req.type	      = NFY_ABR_STATUS_CATCHER;
    req.u.abr_status_catcher_code = abr_status_catcher_code;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::ABRAssetDetailCallback(ABR_SESSION abr_session,
						    const ABR_ASSET_INFO *p_asset_info)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRAssetDetailCallback");

    NFY_ABR_REQUEST	req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    req.type		 = NFY_ABR_UPDATE_ASSET_INFO;
    req.u.asset_info.asset_type = p_abrsrc->ConvertAbrAssetTypeToMsABRAssetType(p_asset_info->_assetType);
    req.u.asset_info.asset_duration_ms = p_asset_info->_assetDurationMs;
    req.u.asset_info.is_tm_available = p_asset_info->_trickModeAvailable;

    XDEBUG_TRACE1_3("Asset info from ABRLib: duration=%lu tm available=%lu asset type=%d",
					req.u.asset_info.asset_duration_ms, req.u.asset_info.is_tm_available, req.u.asset_info.asset_type);

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			 p_abrsrc,
			 &req,
			 sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ABRStartOfAssetDownloadCallback(ABR_SESSION abr_session,
						    const ABR_ASSET_INFO *p_asset_info)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStartOfAssetDownloadCallback");

    NFY_ABR_REQUEST	req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    req.type		 = NFY_ABR_UPDATE_ASSET_INFO;
    req.u.asset_info.asset_type = p_abrsrc->ConvertAbrAssetTypeToMsABRAssetType(p_asset_info->_assetType);
    req.u.asset_info.asset_duration_ms = p_asset_info->_assetDurationMs;
    req.u.asset_info.is_tm_available = p_asset_info->_trickModeAvailable;

    XDEBUG_TRACE1_3("Asset info from ABRLib: duration=%lu tm available=%lu asset type=%d",
					req.u.asset_info.asset_duration_ms, req.u.asset_info.is_tm_available, req.u.asset_info.asset_type);

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief A CB from ABR to signal a pointer file retrival Err, we always tell ABR that in this case we want it to retry downloading it
 rather than wait for new tuning.
 * @pre
 *
 * @param abr_session
 * @param abrStatus
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
RETRIEVAL_ERROR_ACTION ABRSRC_ASYNC_FILTER::ABRPointerFileRetrivalError(ABR_SESSION abr_session,
								  ABR_STATUS abrStatus)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRPointerFileRetrivalError");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
    /*This function can be extended to ask for RETRY only for retry-able errors,
      The present requirement is to always do a retry.*/

    XDEBUG_WARN1_1("Abrlib failed to download pointer file with status = %d, request a retry", abrStatus);
    XDEBUG_WARN1_0("Abrlib will retry after a backoff interval ");
    if(p_abrsrc->m_cancel_in_progress_during_seek)
    {
        XDEBUG_WARN1_0("Asking Abrlib to NOT retry as an Exit/Stop Operation Has been trigerred ");
        return ABR_DONT_RETRY;
    }
    return ABR_RETRY;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief A CB from ABR to signal a content retrival error, which will result in a video freeze.
 MS always tells ABR that in this case we want it to retry download rather than wait for new tuning.
 * @pre
 *
 * @param abr_session
 * @param abrStatus
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
RETRIEVAL_ERROR_ACTION ABRSRC_ASYNC_FILTER::ABRContentRetrivalError(ABR_SESSION abr_session,
							      ABR_STATUS abrStatus)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRContentRetrivalError");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
    /*This function can be extended to ask for RETRY only for retry-able errors,
      The present requirement is to always do a retry.*/

    XDEBUG_WARN1_1("Abrlib failed to download content with status = %d, request a retry", abrStatus);
    XDEBUG_WARN1_0("Abrlib will retry after a backoff interval ");
    /* We dont want a download retry when exit has been triggered during an operation*/
    if(p_abrsrc->m_cancel_in_progress_during_seek)
    {
        XDEBUG_WARN1_0("Asking Abrlib to NOT retry as an Exit/Stop Operation Has been trigerred ");
        return ABR_DONT_RETRY;
    }
    return ABR_RETRY;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief peridically (currently once per second) callback from ABR to report diagnostic data about
 downloaded and decoded data, buffer duration etc.
 * @pre
 *
 * @param abr_session
 * @param abr_diagnostic ABR struct including all of the diagnostic info
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRExposeStatusCallback(ABR_SESSION abr_session,
					    const ABR_FEEDBACK_DETAIL *p_abr_diagnostic)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRExposeStatusCallback");

    NFY_ABR_REQUEST	req;

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_0("in");

    req.type	      = NFY_ABR_DIAGNOSTIC_EVENT;
    req.u.abr_diagnostic_info = *p_abr_diagnostic;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief called by ABR lib in case it works in non pacing mode to get the PTS from the
 vodeo decoder for the buffer duration calculation
 * @pre
 *
 * @param abr_session the ABR lib buffering and delivering shared session handle
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
ABR_PTS_90_KHZ ABRSRC_ASYNC_FILTER::ABRGetPTSCallBack(ABR_SESSION abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRGetPTSCallBack");

    NFY_ABR_REQUEST	 req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    ABR_PTS_90_KHZ   pts_90_khz;

    /* sanity check to verify that ABR and our object have the same session hanlde */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    req.type =  NFY_ABR_GET_PTS;

    /* switching to event manager thread to retrive the PTS */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));

    /* hold ABR callback until we're done with the PTS retrieval */
    p_abrsrc->TakeAbrPTSCallbackSemaphore();

    XDEBUG_TRACE3_2("pts.high = %ld, pts.low = %lu \n",
		    MSUTILS::XI64Hi(&p_abrsrc->m_pts),
		    MSUTILS::XI64Low(&p_abrsrc->m_pts));

    if((MSUTILS::XI64Hi(&p_abrsrc->m_pts) == 0) && (MSUTILS::XI64Low(&p_abrsrc->m_pts) == 0))
    {
	pts_90_khz = 0;
	XDEBUG_TRACE3_0("pts is still ZERO probably the video decoder is not yet started");
    }
    else
    {
	/* converting XI64 to int64 */
	pts_90_khz = 0;
	pts_90_khz = MSUTILS::XI64Hi(&p_abrsrc->m_pts);
	pts_90_khz = pts_90_khz << 32;  /* shifting the xulong (4 bytes) 32 times to locate it in the upper 32 bits of pts_90_khz */
	pts_90_khz |= MSUTILS::XI64Low(&p_abrsrc->m_pts);
    }

    XDEBUG_TRACE3_1("pts_90_khz value is %llx", pts_90_khz);

    return pts_90_khz;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ABRRefreshSubChannelsCallback(ABR_SESSION abr_session,
						  ABR_SUBCHANNEL_DETAIL *subchannels,
						  int num_of_subchans,
						  XULONG chunk_duration_milli)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRRefreshSubChannelsCallback");

    NFY_ABR_REQUEST	 req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc		 = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
    XULONG		 chunk_input_buffer_size = 0;
    int			 num_chunks_in_buffer	 = MAX_HTTP_SEGMENTS_TO_BUFFER;	/*ABR-lib always holds 4 chunks in the buffer*/
    XULONG		 max_kbps_bitrate	 = 0xffffffff;  /* init the max bitrate with some non realistic high number */
    int			 i;

    XDEBUG_TRACE3_0("in");


    if ((MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == p_abrsrc->m_ms_abr_streaming_mode) ||
	(MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK ==  p_abrsrc->m_ms_abr_streaming_mode))
    {
	req.type = NFY_ABR_REFRESH_SUB_CHANNELS_LIST;
	req.u.sub_channels.p_subchannels = subchannels ;
	req.u.sub_channels.actual_num    = num_of_subchans ;

	/* switching to event manager thread to handle this event */
	EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			      p_abrsrc,
			      &req,
			      sizeof(NFY_ABR_REQUEST));

	p_abrsrc->TakeAbrRefreshStreamSemaphore();
    }
    else
    {

	XDEBUG_TRACE1_1("chunk duration  is %lu", chunk_duration_milli/1000);

	if(p_abrsrc->m_is_buffering_enabled == XTRUE)
	{
 		chunk_input_buffer_size = p_abrsrc->m_abr_downloaded_entries[0].media_buffer_length;

	    XDEBUG_TRACE1_1("buffer size is %lu", chunk_input_buffer_size);

	    max_kbps_bitrate = (chunk_input_buffer_size*8 /*cnvrt to bits*/ ) / (num_chunks_in_buffer * (chunk_duration_milli/1000));
	    max_kbps_bitrate /= 1024; /* convert to kpps */
	    /* in order to avoid cases of not enough buffer space in the buffer, we're reducing 10% from the allowed max birate
	       because of the variation in the bitrate of  the stream and the variation of the chunk duraton */
	    max_kbps_bitrate -=  max_kbps_bitrate/10;
	    XDEBUG_TRACE1_1("max_kbps_bitrate is %lu", max_kbps_bitrate);
	}

	memset(&req,0,sizeof(NFY_ABR_REQUEST));

	for(i=0;i<num_of_subchans;i++)
	{
        /* first check if the subchannel passes the bit rate limit */
        if(subchannels[i]._bitrate > max_kbps_bitrate)
        {
            subchannels[i]._canBeSelected = 0;
        }
        else
        {
            /* the subchannel is OK wrt bitrate, now check wrt resolution:
               Each subchannel is tested against four limits: MinHorizontalResInHLS, MaxHorizontalResInHLS,
               MinVerticalResInHLS, MaxVerticalResInHLS. The limits are inclusive.
               They are read from MS.CFG. If any value is 0 then it means no need to test
               against that limit. For eg, if you want to filter only content above (and including) screen
               height of 480 but don't have any limit on maximum
               screen height then the values should be: MinHorizontalResInHLS = 0, MaxHorizontalResInHLS = 0,
               MinVerticalResInHLS = 480, MaxVerticalResInHLS = 0 */

            bool can_be_selected = true;

            /* first check if the subchannel is in the horizontal resolution limits */
            /* if the value given by ABR client is not 0 only then it can be tested */
            if(subchannels[i]._horizontalRes != 0)
            {
                /* check if it is equal to or above minimum */
                if (MinHorizontalResInHLS != 0)
                {
                    if (subchannels[i]._horizontalRes < MinHorizontalResInHLS)
                    {
                        can_be_selected = false;
                    }
                }
                /* check if it is equal to or below maximum */
                if (MaxHorizontalResInHLS != 0)
                {
                    if (subchannels[i]._horizontalRes > MaxHorizontalResInHLS)
                    {
                        can_be_selected = false;
                    }
                }
                XDEBUG_TRACE1_4("From MS.CFG: MinHorizontalResInHLS = %d MaxHorizontalResInHLS = %d incoming horizontalRes=%d can_be_selected=%s",
                                MinHorizontalResInHLS, MaxHorizontalResInHLS, subchannels[i]._horizontalRes, can_be_selected?"true":"false");
            }
            else
            {
                XDEBUG_TRACE1_2("bitrate[%d]=%lu, doesn't have valid horizontal resolution info, will not be checked",
                                i, subchannels[i]._bitrate);
            }

            /* now check if the subchannel passes the vertical resolution limit */
            /* if the value is not 0 only then it can be tested */
            if(subchannels[i]._verticalRes != 0)
            {
                /* check if it is equal to or above minimum to be selected*/
                if (MinVerticalResInHLS != 0)
                {
                    if (subchannels[i]._verticalRes < MinVerticalResInHLS)
                    {
                        can_be_selected = false;
                    }
                }
                /* check if it is equal to or below maximum to be selected */
                if (MaxVerticalResInHLS != 0)
                {
                    if (subchannels[i]._verticalRes > MaxVerticalResInHLS)
                    {
                        can_be_selected = false;
                    }
                }
                XDEBUG_TRACE1_4("From MS.CFG: MinVerticalResInHLS = %d MaxVerticalResInHLS = %d incoming verticalRes=%d can_be_selected=%s",
                                MinVerticalResInHLS, MaxVerticalResInHLS, subchannels[i]._verticalRes, can_be_selected?"true":"false");
            }
            else
            {
                XDEBUG_TRACE1_2("bitrate[%d]=%lu, doesn't have valid vertical resolution info, will not be checked",
                                i, subchannels[i]._bitrate);
            }
            if (can_be_selected)
            {
                subchannels[i]._canBeSelected = 1;
                req.u.sub_channels.list[i] = subchannels[i]._bitrate;
                req.u.sub_channels.actual_num++;
            }
            else
            {
                subchannels[i]._canBeSelected = 0;
            }
        }
        XDEBUG_TRACE1_3("bitrates[%d]=%lu, CanBeSelected=%d",i, subchannels[i]._bitrate, subchannels[i]._canBeSelected);
    }

	/* this function called from the ABR thread,
	   so we're switching to the evnt mgr thread
	   to update this filter sub channels list member */
	req.type = NFY_ABR_SUB_CHANNELS_LIST;

	/* switching to event manager thread to handle this event */
	EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			      p_abrsrc,
			      &req,
			      sizeof(NFY_ABR_REQUEST));
    }
    return;
}

ABR_PERSIST_FULL_MANIFEST_RETURNS ABRSRC_ASYNC_FILTER::ABRPersistFullManifestCallback(ABR_SESSION abr_session,
										const char* p_data,
										const int data_length,
										const char *manifestUrl)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRPersistFullManifestCallback");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
    NFY_ABR_REQUEST	 req;

    XDEBUG_TRACE1_2("persist full manifest, p_data=0x%x, length=%d", p_data, data_length);

    req.type = NFY_ABR_TYPE_DATA_DELIVERY;

    req.u.abr_delivery_data.p_data	                    = (char*)p_data;
    req.u.abr_delivery_data.data_length                     = data_length ;
    req.u.abr_delivery_data.delivery_type                   = DATA_DELIVERY_TYPE_ES_DOWNLOAD;
    req.u.abr_delivery_data.u.persist_info.p_url            = (char*) manifestUrl ;
    req.u.abr_delivery_data.u.persist_info.is_last_fragment = XTRUE ;

    /* marking the pumping sync semaphore as taken before sending the request to the
       event manager thread to avoid race conditions */
    p_abrsrc->m_IsPumpingSemTaken = XTRUE;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));

    /* blocking this call until the requiered action is done in the event manager thread */
    p_abrsrc->TakeAbrPumpingSemaphore();

    return ABR_PERSIST_FULL_MANIFEST_SUCCESS;

}

ABR_PERSIST_FULL_SEGMENT_RETURNS ABRSRC_ASYNC_FILTER::ABRPersistFullSegmentCallback(ABR_SESSION abr_session,
									      const unsigned char *p_data,
									      const unsigned long data_length,
									      const ABR_CHUNK_INFO *p_chunkInfo,
									      ABR_SEGMENT_INFO *p_segmentInfo,
									      ABR_DOWNLOAD_PROGRESS *p_downloadProgress)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRPersistFullSegmentCallback");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
    NFY_ABR_REQUEST	 req;

    XDEBUG_TRACE3_2("persist full segment, p_data=0x%x, length=%d, url=%s", p_data, data_length);

    req.type = NFY_ABR_TYPE_DATA_DELIVERY;

    req.u.abr_delivery_data.p_data	                  = (char*)p_data;
    req.u.abr_delivery_data.data_length                   = data_length;
    req.u.abr_delivery_data.delivery_type                 = DATA_DELIVERY_TYPE_ES_DOWNLOAD;
    req.u.abr_delivery_data.u.persist_info.p_url          = p_segmentInfo->_segmentURL;

    if ((ABR_PERSIST_SEGMENT_COMPLETE       == p_segmentInfo->_segmentType) ||
	(ABR_PERSIST_SEGMENT_MULTIPART_LAST == p_segmentInfo->_segmentType))
    {
	req.u.abr_delivery_data.u.persist_info.is_last_fragment = XTRUE ;
    }
    else
    {
	req.u.abr_delivery_data.u.persist_info.is_last_fragment = XFALSE ;
    }

    /* marking the pumping sync semaphore as taken before sending the request to the
       event manager thread to avoid race conditions */
    p_abrsrc->m_IsPumpingSemTaken = XTRUE;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));

    /* blocking this call until the requiered action is done in the event manager thread */
    p_abrsrc->TakeAbrPumpingSemaphore();

    return ABR_PERSIST_FULL_SEGMENT_SUCCESS;

}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ABRRefreshStreamCallback(ABR_SESSION abr_session,
					     ABR_STREAM_DETAIL *p_streams,
					     const int noOfStreams)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRRefreshStreamCallback");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
    NFY_ABR_REQUEST	 req;
    int		 i	  = 0;

    XDEBUG_TRACE1_1("num of stream components is %d", noOfStreams);

	if (noOfStreams > 0)
	{

    /* print the stream ids got from ABRlib */
    for(i=0; i<noOfStreams; i++)
    {
	XDEBUG_TRACE1_2("stream_id[%d]=%d",
			i,
			p_streams[i]._id);
    }

    req.type = NFY_ABR_REFRESH_STREAMS;

    /* this function will be blocked until we're done with the needed action on the event manager thread,
       so no problem with 'playing' with the ABRlib ABR_STREAM_DETAIL struct instance itself (pointed by p_streams)*/
    req.u.non_ts_info.p_stream_details = p_streams;
    req.u.non_ts_info.num_components   = noOfStreams;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));

    /* blocking this call until the requiered action is done in the event manager thread */
    p_abrsrc->TakeAbrRefreshStreamSemaphore();
	}
	else
	{
		XDEBUG_TRACE1_0("ABR passed 0 components in stream detail structure. Ignoring.");
	}
    return;
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<< ABR event handlers implementation  >>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
/**
 * @brief hanlde the start chunk event from ABR lib
 start chunk callback includes  PMT, PAT ECM and Iframe indexing to be raised to the client or MDI
 (PMT and PAT will be raised only in case of PMT update. ABR lib has a flag to indicate a PMT update)

 * @pre
 *
 * @param p_ms_chunk_info struct that include the chunk meta data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleStartChunkABREvent(MS_CHUNK_INFO  *p_ms_chunk_info)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleStartChunkABREvent");

    XDEBUG_TRACE3_0("In");

    XDEBUG_TRACE1_0("Got start of chunk callback, setting use pts to true");
    m_should_use_abr_pts = XTRUE;
    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	case E_PUMP_FSM_STATE_IDLE:
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    /* raising up the chunk data (PAT, PMT, ECM) */
	    HandleChunkInfo(p_ms_chunk_info);
	    break;
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    /* don't assert in" Stop mode" as we released the Abrpumping sem, so new chunk can be expected before "cunk completed" even was repoted
	       by the decoder in this case  just ignor it */
	    if(m_abr_data_delivery_stopped == XFALSE)
	    {
		MS_ASSERT_ZERO("Start chunk callback is not expected during data injection cycle");
	    }
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid pumping FSM state");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
/**
 * @brief hanlde the start chunk event from ABR lib
 start chunk callback includes  PMT, PAT ECM and Iframe indexing to be raised to the client or MDI
 (PMT and PAT will be raised only in case of PMT update. ABR lib has a flag to indicate a PMT update)

 * @pre
 *
 * @param p_ms_chunk_info struct that include the chunk meta data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleStreamingReadyABREvent(MS_CHUNK_INFO  *p_ms_chunk_info)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleStreamingReadyABREvent");

    XDEBUG_TRACE3_0("In");

    /* first thing, mark the stream as ready */
    m_is_streaming_ready = XTRUE;
	ABR_SET_TRICK_SPEED_RESULT set_trick_speed_result;

    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:

	    if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	    {
		/* this call signals that in case of one of the decoders buffer is full, we should start the decoders without waiting to first burst to avoid deadlock */
		StartDecoderIfBufferIsFull();
	    }

	    /* Due to ABR lib internals StreaminReady CB can be called not in time (when StPosition is not done yet),
	       so we have to handele this event only when the is_followoing_buffer_flush is set,
	       only then we can be sure the streaming ready callback comes to signal that streaming is ready from the new positioin*/
	    if(p_ms_chunk_info->is_followoing_buffer_flush == XTRUE)
	    {
		/* raising up the chunk data (PAT, PMT, ECM) */
		HandleChunkInfo(p_ms_chunk_info);

		/* if SetPosition called during Pause we're not starting here the ABR data delivery, see else below */
		if(m_current_speed != 0)
		{
                /*set last trick play speed on set position ..as abr expect settrickspeed after stop call*/
                if(abs(m_current_speed) >= 2000)
                {
                    set_trick_speed_result = AbrSetTrickSpeed(m_abr_session,
                                                              ABR_TRICK_MODE_TYPE_IFRAME, /* curently only I-TM is supported (rather than smooth TM) */
                                                              m_current_speed);
                    MS_ASSERT(set_trick_speed_result == ABR_SET_TRICK_SPEED_OK);
                }
                m_in_set_position_anable_injection = XTRUE;
                /* signal ABR-lib to start the data delivery back */
                StartAbr(XFALSE /* not part of a job */,
                         XTRUE/* notification is needed*/);
            }
		else
		{
		    /* here if the set position was called during pause,
		       in this case we are not starting back the ABR delivery, but expecting SetSpeed
		       call from the high level to do it */
		    PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);

			XDEBUG_TRACE1_0("SetPosition operation is done. we're in pause waiting to SetSpeed command to start play");
			NotifySetPositionDone();
		}
	    }
	    break;
	case E_PUMP_FSM_STATE_IDLE:
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	    if(m_is_chunk_loss_reported == XTRUE)
	    {
#if defined (ABR_EVOLUTIOIN_TYPE) && !defined (HIJACK_ABR)
		/* we'll get into here only when StreamingReady callback from ABR-lib was called during chunk loss recovery process */
		m_is_chunk_loss_reported = XFALSE;

		/* in Evolution MW if we're in chunk loss case and signal is back, we have to raise the PMT again even if there is no PMT update,
		   so we're raising the PSI flag here*/
		XDEBUG_TRACE3_0("set the PMT updated flag as it should be raised again after chunk loss, this is not PMT update!");
		p_ms_chunk_info->is_psi_changed_flag = 1;
#endif
	    } /* if(m_is_chunk_loss_reported == XTRUE) */

	    /* in tune time don't raise ECM if the reason for the StreamingReady CB is ECM change.
	       this to a void ECM discading by Verifier */
	    if((p_ms_chunk_info->is_followoing_ecm_change == XFALSE) || (m_is_in_tune_time == XFALSE))
	    {
		/* raising up the chunk data (PAT, PMT, ECM) */
		HandleChunkInfo(p_ms_chunk_info);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("not raising first ECM after channel change trigged by streaming ready");
	    }

	    /* we need to hold the ECM raising only for the first ECM change in tune time, after the first one there is no problem any more,
	       we need to keep raising ECMs when there is ECM changes (important for parental rating unlock and smart card reinsertion recovery) */
	    if((p_ms_chunk_info->is_followoing_ecm_change == XTRUE) && (m_is_in_tune_time == XTRUE))
	    {
		m_is_in_tune_time = XFALSE;
	    }
	    break;
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    XDEBUG_TRACE1_0("got streaming ready during trick modes transition, ignore it!");
	    break;
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    XDEBUG_TRACE1_0("got streaming ready during trick modes, ignore it!");
	    break;
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	    /* raising up the chunk data (PAT, PMT, ECM) */
	    HandleChunkInfo(p_ms_chunk_info);
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid pumping FSM state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandleChunkInfo(MS_CHUNK_INFO  *p_ms_chunk_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleChunkInfo");

    XI64 pat_start_packet64;
    XI64 pmt_start_packet64;

    ITEM_EVENT		item_event;
    /* PAT will always be the first packet in the chunk, so as the packet counter always hold the packet number of the next chunk we can use it*/
    XI64Set(&pat_start_packet64,
	    &m_packets_number_counter);

    /* the PMT always will be the next packet after the PAT in the beginning of each chunk */
    XI64Add(&pmt_start_packet64,
	    &pat_start_packet64,
	    &ms_one64);

    if((p_ms_chunk_info->pat_buff == NULL) || (p_ms_chunk_info->pmt_buff == NULL))
    {
	item_event.type = E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE;
	item_event.u.ip_streaminhg_failure.ms_status = MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE;
	m_p_item->RaiseEvent(&item_event);
    }

    switch(m_pmt_fsm_state)
    {
	case E_PMT_STATE_INVALID:
	case E_PMT_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid PMT FSM state");
	    break;

	case E_PMT_FSM_STATE_STREAMING_NOT_READY:
	    XDEBUG_TRACE3_0("streaming just became ready, raising PMT and ECM to client");

	    /* in the next time don't raise the PMT as it was raised for the first chunk by the StreamingReady calbck trigger */
	    m_pmt_fsm_state = E_PMT_FSM_STATE_SHOULD_NOT_RAISE;

	    /* check if the PMT update flag is raised */
	    if(p_ms_chunk_info->is_psi_changed_flag == 1)
	    {
		XDEBUG_TRACE3_0("PMT update flag is up");
		/* raising the PMT and PAT to the client */
		RaisePatPmtToClient((char*)p_ms_chunk_info->pat_buff,
				    p_ms_chunk_info->pat_length,
				    (char*)p_ms_chunk_info->pmt_buff,
				    p_ms_chunk_info->pmt_length,
				    &pat_start_packet64,
				    &pmt_start_packet64);
	    }
	    break;
	case E_PMT_FSM_STATE_SHOULD_NOT_RAISE:
	    XDEBUG_TRACE3_0("PMT was probably raised already, not raising it again");
	    /* start streaming sequence is done, from now on, raise the PMT everytime when  there is update */
	    m_pmt_fsm_state = E_PMT_FSM_STATE_SHOULD_RAISE;
	    break;

	case E_PMT_FSM_STATE_SHOULD_RAISE:
	    /* stay in stady streaming state */
	    m_pmt_fsm_state = E_PMT_FSM_STATE_SHOULD_RAISE;

	    if((p_ms_chunk_info->is_psi_changed_flag == 1)&&(p_ms_chunk_info->pmt_length > 0))
	    {
		XDEBUG_TRACE3_0("PMT update flag is up");
		/* raising the PMT and PAT to the client */
		RaisePatPmtToClient((char*)p_ms_chunk_info->pat_buff,
				    p_ms_chunk_info->pat_length,
				    (char*)p_ms_chunk_info->pmt_buff,
				    p_ms_chunk_info->pmt_length,
				    &pat_start_packet64,
				    &pmt_start_packet64);
	    }

	    break;
    }

}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandleDeliveryModeChangedABREvent(const ABR_DELIVERY_MODE_INFO *p_abr_delivery_mode_info)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleDeliveryModeChangedABREvent");

    XDEBUG_TRACE1_2("p_abr_delivery_mode_info->old_state %d, p_abr_delivery_mode_info->new_state %d ", p_abr_delivery_mode_info->old_state,p_abr_delivery_mode_info->new_state);

    if(p_abr_delivery_mode_info->new_state == ABR_DELIVERY_MODE_PAUSED)
    {
    /* we should reached here only if the speed command we are in process of is to speed "0"
       In case for Trick mode to Play transistion ABR execpting Pause and Play Speed will be 1000*/


        if(m_speed_info.transition_type == SPEED_TRANSITION_TYPE_TM_TO_NORMAL &&  m_speed_info.speed == 1000)
        {
            XDEBUG_TRACE1_0("SendSetSpeedCommand ....Changing m_abr_data_delivery_stopped");
            m_abr_data_delivery_stopped  =   XFALSE;
            m_speed_info.type = ABR_SPEED_COMMAND_TYPE_RESUME;
            SendSetSpeedCommand(XTRUE,XTRUE);
        }

        if((p_abr_delivery_mode_info->old_state != ABR_DELIVERY_MODE_PAUSED) && (m_speed_info.transition_type != SPEED_TRANSITION_TYPE_TM_TO_NORMAL))
        {
            XDEBUG_TRACE1_1("SendSetSpeedFilterCommand with withSpeed  m_speed_info.speed %d",m_speed_info.speed);
            SendSetSpeedFilterCommand(0);
        }
        else if(p_abr_delivery_mode_info->old_state == ABR_DELIVERY_MODE_PAUSED)
        {
            XDEBUG_WARN1_0("SetSpeed(0) was called when speed already was 0");
        }
        else
        {
            /* for clockwork ...*/
        }

        if(m_speed_info.speed_cb_func != NULL)
        {
            /* calling back to the caller to report set speed action is done */
            m_speed_info.speed_cb_func(m_p_item,
                           m_current_speed,
                           MS_STATUS_OK);
        }
        else
        {
            XDEBUG_WARN1_0("set speed CB func is null!!!!");
        }
    }
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief handleing the ABR first chunk is loss event
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleFirstChunkIsLossABREvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFirstChunkIsLossABREvent");

    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	    XDEBUG_WARN1_0("chunk loss after setposition. reporting SetPosition operation is done");
	    if(m_pump_fsm_state == E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ)
	    {
		PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ);
	    }
	    else if(m_pump_fsm_state == E_PUMP_FSM_STATE_WAIT_SET_POSITION)
	    {
		PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
	    }
	    else
	    {
		/* for clockwork....*/
	    }

	    NotifySetPositionDone();
	    break;
	case E_PUMP_FSM_STATE_IDLE:
	    XDEBUG_WARN1_0("chunk loss on first tune!");
	    break;
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	    MS_ASSERT_ZERO("chunk loss on first tune event is not expected in this state");
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid pumping FSM state");
	    break;
    }

    /* raising signal unlocked to the high level.
       we're not raising the m_is_chunk_loss_reported flag as data delivery wasn't started yet,
       we just want to signal high level to show the right OSD */
    RaiseSignalUnlockedEvent();

    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief handleing the ABR star of content event
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleStartOfContentABREvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartOfContentABREvent");
    XDEBUG_TRACE3_0("In");

    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief handling EOF event from ABR-lib
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleEndOfContentABREvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEndOfContentABREvent");
    ITEM_EVENT	 item_event;
    XDEBUG_TRACE3_0("In");

    if (m_is_edge_of_content == XFALSE)
    {
	/* setting the EOF flags
	   Speed 0 is ignored */
	m_is_edge_of_content = XTRUE;
	if (m_current_speed > 0)
	{
	    m_is_end_of_file = XTRUE;
	}
	else
	{
	    m_is_end_of_file = XFALSE;
	}
    }
    XDEBUG_TRACE1_1("m_is_end_of_file = %s", XBOOL_TO_STRING(m_is_end_of_file));

    /* EOF conditions (all conditions should take place):
       1. EOF wasn't reported before.
       2. Trickmodes speed (not in [0, 1000]).
       3. Not during session destruction sequence.
    */
    if (!m_p_item->IsAtEdgeOfFile() &&
	((m_current_speed != 1000) && (m_current_speed != 0)) &&
	(m_destroying_session == XFALSE) &&
	m_ms_abr_streaming_mode != MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
    {
	/* set the edge of file status in the Item */
	m_p_item->SetEofStatus(XTRUE,
			       XBOOLIFY(!m_is_end_of_file));

	/* now raise event to client */
	XDEBUG_TRACE1_2("abrsrc raises edge of file "
			"notification during trcikmodes. is_end_of_file=%d, speed = %d",
			m_is_end_of_file,
			m_current_speed);
	item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
	item_event.u.edge_reached.is_end_of_file =
	    m_is_end_of_file;

	m_p_item->RaiseEvent(&item_event);

    }

    /* in segmanted download we don't have to wait to any feedback from destination.
       when ABRlib calls EOF we know for sure that all of the data was downloaded and pesisted */
    if (MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == m_ms_abr_streaming_mode)
    {   /* reporting EOF to DLI(segmented download index component) */
#ifdef ENABLE_SMOOTH_STREAMING
#ifdef SYSTEM_TYPE_FUSION
	DLI_SERVER::DownloadDone(m_p_item->GetXconnection(),DownloadDoneCallback ,this);
#endif
#endif
    }

    return;
}


/*---------------------------------------------------------------------------*/
/**
 * @brief handle the ABR end of chunk event
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleEndChunkABREvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEndChunkABREvent");
    XDEBUG_TRACE3_0("In");
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief handle the ABR chunk loss event
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleChunklossABREvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleChunklossABREvent");

    XDEBUG_TRACE3_0("ABR lib raised chunk loss event");

	if  (m_abr_data_delivery_stopped == XTRUE)
	{
		XDEBUG_WARN1_0(" ABR reported chunk loss but delivery is already stopped, ignoring event.");
	}
	else
	{
		/* we'll raise the unlocked event up only after getting th underflow (no frame to present from the drivers) */
		m_is_chunk_loss_reported = XTRUE;

		/* after chunk loss recovery it alos consider as a tune time as we again have first burst and can have problems
		   like ecm change during first burst and 2 ECMs from different polarity can be raise in 2 close Streamingready CBs*/
		m_is_in_tune_time = XTRUE;

#ifdef ABR_EVOLUTIOIN_TYPE
		/* raising signal unlocked to the high level
		   in Fusion we'll raise this only after the
		   NO_FRAME_TO_PRESENT was raised by the drivers */
		RaiseSignalUnlockedEvent();
#endif


#if defined (ABR_FUSION_TYPE) || defined (HIJACK_ABR)
        /* in evolution we should not call ABR stop in chunk loss by ourself,
           as the system will call  StopItem in case of chunk loss (after unlocked event and No FRAME TO PRESENT werere raised),
           so the ABRstop will be called from a job handler */

        XDEBUG_TRACE1_0("ABR lib nfy chunk loss, calling AbrStop to stop the pumping");

        StopAbr(XFALSE, /* not part of job*/
                XFALSE, /*notification is not needed*/
                XTRUE, /* keep track underflows */
                MS_ABR_STOP_MODE_STOP_DELIVERY);
#endif
	}
    return;
}


/*---------------------------------------------------------------------------*/
/**
 * @brief handle the refresh sub channels event from ABRlib. this event raised when the content is non-TS to describe the bitrates
 and resolution

 * @pre
 *
 * @param p_sub_channels_info pointer to the subchannels information
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleRefreshSubChannelsList(ABR_SUB_CHANNELS_INFO *p_sub_channels_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRefreshSubChannelsList");
    int i ;

    if (XFALSE == m_was_non_ts_sub_channels_list_received)
    {
	XDEBUG_WARN1_1("recevied refresh channel for the first time, num of bitrates=%d", p_sub_channels_info->actual_num);

	/* after getting the msg, in the event manager thread we can update this object members */
	m_sub_channels_info.num_components = p_sub_channels_info->actual_num;

	MS_ASSERT(m_sub_channels_info.num_components < MAX_ABR_SUB_CHANNELS);
	for(i=0;i<m_sub_channels_info.num_components;i++)
	{
	    XDEBUG_WARN1_2("GOING TO DESELECT CHANNEL %d, bitrate %d",i, p_sub_channels_info->p_subchannels[i]._bitrate);
	    p_sub_channels_info->p_subchannels[i]._canBeSelected = 0;
	    m_sub_channels_info.bitrate_resolution[i].bitrate = p_sub_channels_info->p_subchannels[i]._bitrate;
	    m_sub_channels_info.bitrate_resolution[i].resolution = p_sub_channels_info->p_subchannels[i]._verticalRes;
	}
	m_was_non_ts_sub_channels_list_received = XTRUE;

	RaiseStreamComponentsItemEventIfNeeded();
    }
    else
    {
	if (m_is_bitrate_limitation_valid == XTRUE)
	{
	    for(i=0;i<m_sub_channels_info.num_components;i++)
	    {
		if (m_sub_channels_info.bitrate_resolution[i].bitrate == m_bitrate)
		{
		    XDEBUG_TRACE1_1("going to select bitrate: %lu",m_bitrate);
		    p_sub_channels_info->p_subchannels[i]._canBeSelected = 1;
#ifdef ENABLE_SMOOTH_STREAMING
#ifdef SYSTEM_TYPE_FUSION
		    DLI_SERVER::UpdateDurationAndSelectedBitrate(m_p_item->GetXconnection(),
								 m_bitrate,
								 m_asset_info.asset_duration_ms);
#endif
#endif
		}
		else
		{
		    p_sub_channels_info->p_subchannels[i]._canBeSelected = 0 ;
		}
	    }
	}
	else
	{
	    for(i=0;i<m_sub_channels_info.num_components;i++)
	    {
		p_sub_channels_info->p_subchannels[i]._canBeSelected = 1;
	    }
	}
    }
    ReleaseAbrRefreshStreamSemaphore();
}

/*---------------------------------------------------------------------------*/
/**
 * @brief handle the refresh stream event from ABRlib. this event raised when the content is non-TS to describe the components (Video, Audio, Subtitles)

 * @pre
 *
 * @param p_stream_details pointer to an ABRlib struct (abrlib call is blocked by semaphore) describing the styream components
 * @param num_components  number of components in the stream
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleRefreshStreamAbrEvent(ABR_STREAM_DETAIL	*p_stream_details,
						XULONG		 num_components)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRefreshStreamAbrEvent");

    XULONG i = 0;

    if(m_was_non_ts_components_event_raised == XFALSE)
    {
	/* verify that we didn't get more componenets than the maximum expected */
	MS_ASSERT(num_components <= MAX_USER_CONTENT_COMPONENTS_IN_FILE);

	/* clear the event content before filling it with the stream info */
	memset(&m_non_ts_components, 0, sizeof(MS_USER_CONTENT_COMPONENTS));
#ifdef ALTERNATE_AUDIO_SUPPORT
	memset(&m_alt_audio_info,0,sizeof(MS_ALTERNATE_AUDIO_INFO));
#endif

	/* saving the stream components in our filter to be used later by the system */
	m_non_ts_components.num_components = num_components;

	/* copy the stream components' details into the item event */
	for(i=0; i<num_components ;i++)
	{
        m_non_ts_components.components[i].m_stream_id = p_stream_details[i]._id;
        m_non_ts_components.components[i].m_type      = AbrStreamType2MsStreamType(p_stream_details[i]._type);

        if(m_non_ts_components.components[i].m_type == MS_COMPONENT_VIDEO)
        {

            if((m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)||
               (m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD))
            {
                m_non_ts_components.components[i].m_encoding = FourCC2MsEncodingType(p_stream_details[i]._videoCodec);
                XDEBUG_TRACE1_2("adding video component. stream_id=%d, video_encoding=%d",
                                m_non_ts_components.components[i].m_stream_id,
                                m_non_ts_components.components[i].m_encoding);
            }
        }
        else if(m_non_ts_components.components[i].m_type == MS_COMPONENT_AUDIO)
        {

            if((m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)||
               (m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD))
            {

                m_non_ts_components.components[i]. m_encoding = AudioTag2MsStreamType(p_stream_details[i]._audioCodec);
                XDEBUG_TRACE1_2("adding audio component. stream_id=%d, audio_encoding=%d",
                                m_non_ts_components.components[i].m_stream_id,
                                m_non_ts_components.components[i].m_encoding);
            }
            else
            {
#ifdef ALTERNATE_AUDIO_SUPPORT
                /*Copy Alternate Audio Info  */
                m_alt_audio_info.audio_detail[i].stream_id = p_stream_details[i]._id;
                m_alt_audio_info.audio_detail[i].selection_properties = p_stream_details[i]._selectionProperties;
                memcpy(m_alt_audio_info.audio_detail[i].lang, p_stream_details[i]._lang, MS_ISO_639_2B_LANG_SIZE);
                MS_COMPONENT_ENCODING_TYPE ms_component_type = MSTSUTILS_CodecValueToMsStreamType(p_stream_details[i]._fullCodecName);
                if (ms_component_type == MS_COMPONENT_ENC_TYPE_INVALID)
                {
                    XDEBUG_WARN1_0("missing codec value in stream detail, assuming MS_COMPONENT_ENC_AUDIO_AAC_ADTS");
                    ms_component_type = MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
                }
                m_alt_audio_info.audio_detail[i].dvb_stream_type = MSTSUTILS_MsStreamTypeToDVBStreamType(ms_component_type);
                m_alt_audio_info.num_components ++;
                XDEBUG_TRACE1_2("adding audio component. Stream Selection properties 0x%x DVB stream type=0x%x",
                                p_stream_details[i]._selectionProperties, m_alt_audio_info.audio_detail[i].dvb_stream_type);
#endif /* ALTERNATE_AUDIO_SUPPORT */
            }
        }

        else if(m_non_ts_components.components[i].m_type == MS_COMPONENT_SUBTITLES)
        {
            /* need to have a way for the subtitle type to be derived from the stream details perhaps... (require ABRlib change) */
            m_non_ts_components.components[i]. m_encoding = MS_COMPONENT_ENC_SUBS_TTML;

            XDEBUG_TRACE1_1("adding subtitle component. stream_id=%d",
                            m_non_ts_components.components[i].m_stream_id);
        }
        else
        {
            MS_ASSERT_ZERO("unexpected stream component");
            /* for clockwork...*/
        }

        memcpy(m_non_ts_components.components[i].m_language,
               p_stream_details[i]._lang, MS_ISO_639_2B_LANG_SIZE);

        XDEBUG_TRACE1_1("adding audio component. Audio lang %s",m_non_ts_components.components[i].m_language);

        /* signal ABRlib that component selection wasn't done yet */
        p_stream_details[i]._isSelected = 0;
    }

	XDEBUG_TRACE1_0("raising up non-ts components item event");

	m_was_non_ts_components_event_raised = XTRUE;

	RaiseStreamComponentsItemEventIfNeeded();
    }
    else
    { /* here when the refresh streams ABR CB was called in order to let MS select the right components to play from the ABR Streams struct */

	/* assert if RefreshStream was called by ABRlib after we raised already the conponnes up, and no component was selected yet */
	MS_ASSERT(m_abr_components_bitmask != 0);

	/* mark the components with the selected stream ids*/
	for(i=0; i<num_components ;i++)
	{
	    if((p_stream_details[i]._id == m_subtitles_stream_id) ||
	       (p_stream_details[i]._id == m_audio_stream_id) ||
	       (p_stream_details[i]._id == m_video_stream_id))
	    {
		XDEBUG_TRACE1_1("selecting to play stream_id %d",p_stream_details[i]._id);
		p_stream_details[i]._isSelected = 1;
	    }
	    else
	    {
		p_stream_details[i]._isSelected = 0;
	    }
	}
/* searchforthis fixme todo -- need to fire refresh_notification_cb callback here which sohuld be stored in a member
		    first check for smooth streaming then for HLS */
	if(m_update_non_ts_components_done_cb != NULL)
	{
	    m_update_non_ts_components_done_cb(m_p_item, MS_STATUS_OK);
	}
	else
	{
	    MS_ASSERT_ZERO("update selection done CB is null!!");
	}
    }
    /* we're done with 'playing' with the ABR_STREAM_DETAIL struct instance, release the ABRlib RefreshStream call*/
    ReleaseAbrRefreshStreamSemaphore();

    return;
}
/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::RaiseStreamComponentsItemEventIfNeeded()
{
    ITEM_EVENT	 item_event;

    if ((XTRUE == m_was_non_ts_components_event_raised) &&
	(XTRUE == m_was_non_ts_sub_channels_list_received))
    {
	item_event.type = E_ITEM_EVENT_TYPE_NON_TS_STREAM_COMPONENTS;
	item_event.u.non_ts_components.p_non_ts_components = &m_non_ts_components;
	item_event.u.non_ts_components.p_bit_and_res_list  = &m_sub_channels_info;

	m_p_item->RaiseEvent(&item_event);
    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandlePositionExpiredABREvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePositionExpiredABREvent");

    ITEM_EVENT	 item_event;

    XDEBUG_TRACE3_0("in");

    item_event.type = E_ITEM_EVENT_TYPE_ABR_POSITION_EXPIRED;
    m_p_item->RaiseEvent(&item_event);
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Handle the status uodates of ABR lib
 * @pre
 *
 * @param abr_status_catcher_code describes the type of the update
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleStatusCatcherABREvent(_in_ int   abr_status_catcher_code)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStatusCatcherABREvent");

    char	status_msg[128] = "";
    XBOOL	send_item_event = XFALSE;
    ITEM_EVENT  item_event;
	bool print_status_string = true;

    XDEBUG_TRACE3_0("In");

    switch(abr_status_catcher_code)
    {
	case ABR_STATUS_BANDWIDTH_TOO_LOW:
	    sprintf(status_msg, "%s", "ABR_STATUS_BANDWIDTH_TOO_LOW");
	    break;
	case ABR_STATUS_BANDWIDTH_OK:
	    sprintf(status_msg, "%s", "ABR_STATUS_BANDWIDTH_OK");
	    break;
	case ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT:
	    sprintf(status_msg, "%s", "ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT");
	    item_event.type = E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_ACQUISITION_FAILURE;
	    item_event.u.pointer_file_failure.ms_status = m_latest_pointer_file_aquision_status;
	    send_item_event = XTRUE;
	    break;
	case ABR_STATUS_POINTER_NOT_FOUND:
	    sprintf(status_msg, "%s", "ABR_STATUS_POINTER_NOT_FOUND");
	    item_event.type = E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_ACQUISITION_FAILURE;
	    item_event.u.pointer_file_failure.ms_status = m_latest_pointer_file_aquision_status;
	    send_item_event = XTRUE;
	    break;
	case ABR_STATUS_MALFORMED_URI:
	    sprintf(status_msg, "%s", "ABR_STATUS_MALFORMED_URI");
	    break;
	case ABR_STATUS_BUFFER_IS_EMPTY:
	    sprintf(status_msg, "%s", "ABR_STATUS_BUFFER_IS_EMPTY");
	    break;
	case ABR_STATUS_BUFFER_HAS_DATA:
	    sprintf(status_msg, "%s", "ABR_STATUS_BUFFER_HAS_DATA");
	    break;
#ifdef ENABLE_SMOOTH_STREAMING
	case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_RECV_FAILED:
	    item_event.type = E_ITEM_EVENT_TYPE_ABR_SEGMENTED_DOWNLOAD_FAILURE;
	    send_item_event = XTRUE ;
	    sprintf(status_msg, "%s", "ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_RECV_FAILED");
	    break ;
#endif
	case ABR_STATUS_POINTER_FILE_CORRUPT:
	case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT:
	    item_event.type = E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT;
	    send_item_event = XTRUE;
	    sprintf(status_msg, "%s", "ABR_STATUS_POINTER_FILE_CORRUPT or ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT");
	    break;
	case ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION:
	case ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE:
	    sprintf(status_msg, "%s", "ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION or ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE");
	    item_event.type = E_ITEM_EVENT_TYPE_ABR_POINTER_DOWNLOAD_NO_CONNECTION;
	    item_event.u.pointer_file_failure.ms_status = m_latest_pointer_file_aquision_status;
	    send_item_event = XTRUE;
	    break;
	default:
		XDEBUG_TRACE1_1("ABR update with status ( ABR_STATUS_) = %d", abr_status_catcher_code);
		print_status_string = false;
	    break;
    }

    if(send_item_event == XTRUE)
    {
	m_p_item->RaiseEvent(&item_event);
    }

	if (print_status_string)
	{
    XDEBUG_TRACE1_1("ABR update --- %s ---",status_msg);
	}
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Rainig the PMT and PMT to the client via Item event
 * @pre
 *
 * @param p_pat ponter to the PAT chunk
 * @param pat_length
 * @param p_pmt Pointer ot the PMT in the chunk
 * @param pmt_length
 * @param p_pat_start_packet64
 * @param p_pmt_start_packet64
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
MS_STATUS ABRSRC_ASYNC_FILTER::RaisePatPmtToClient(_in_ char                   *p_pat,
					     _in_ int                     pat_length,
					     _in_ char			*p_pmt,
					     _in_ int                     pmt_length,
					     _in_ const XI64		*p_pat_start_packet64,
					     _in_ const XI64		 *p_pmt_start_packet64)
{
    XDEBUG_DEFINE_FUNC_INFO("RaisePatPmtToClient");

    MS_STATUS    ms_status      = MS_STATUS_OK;
    ITEM_EVENT   item_event;
    char pmt_packet_title[40]       = "PMT section (before raising)\0";
    char pat_packet_title[40]       = "PAT section (before raising)\0";
    char        *p_pat_section;
    char        *p_pmt_section;
    unsigned short   pat_section_length = 0;
    unsigned short   pmt_section_length = 0;
    uint8_t adaptation_field_control = 0;
    uint8_t adaptation_field_length = 0;

#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS
    bool should_raise_pmt = true;
#endif

    XDEBUG_TRACE3_0("Raising PMT & PAT to client");
    /* send notification to the user via item */
    item_event.type = E_ITEM_EVENT_TYPE_PMT;

    if(p_pmt != NULL)
    {
        /* we're getting the full PMT packet from ABRlib and MW wants only the section data */

        adaptation_field_control = ((uint8_t)p_pmt[3] & 0x30) >> 4;
        XDEBUG_TRACE1_1("adaptation field control is: %d", adaptation_field_control);

        /* figure out if there's adaptation field (AF) before PMT data and skip it */
        /*  01 . no adaptation field, payload only, */
        /*  10 . adaptation field only, no payload, */
        /*  11 . adaptation field followed by payload, */
        /*  00 - RESERVED for future use [9] */

		if (adaptation_field_control == 0x01)
		{
			XDEBUG_TRACE1_0("no adaptation field, using adaptation_field_length of 0");
		}
		else if (adaptation_field_control == 0x02)
		{
			adaptation_field_length = (uint8_t) p_pmt[4];
			XDEBUG_ERR1_1("adaptation field only, adaptation_field_length = %d this is an error as no PMT section is there", adaptation_field_length);
		}
		else if (adaptation_field_control == 0x03)
		{
			adaptation_field_length = (uint8_t) p_pmt[4];
			XDEBUG_TRACE1_1("adaptation field + payload , adaptation_field_length = %u skipping AF", adaptation_field_length);
		}
		else if (adaptation_field_control == 0x00)
		{
			XDEBUG_ERR1_0("should not happen, reseved for future case");
		}

		/* PMT section is at 5 bytes from the start or at 5 bytes + adaptation filed bytes + 1 byte for adaptation field length */
		size_t pmt_section_offset =  (adaptation_field_length > 0)? (adaptation_field_length + PMT_SECTION_OFFSET + 1): PMT_SECTION_OFFSET;

        p_pmt_section = (char*)(p_pmt + pmt_section_offset);
        pmt_section_length = (unsigned short)((unsigned char)p_pmt_section[2] + 3);/*p_pmt_section is of type signed char
                                                                                     this causes an issue when p_pmt_section[2] is greater than 127.*/

        MSUTILS::PrintPacket(pmt_packet_title,
                             p_pmt_section,
                             pmt_section_length);


        /*---- printing the PMT packet----(just for debug) */
        MSUTILS::PrintPacket(pmt_packet_title,
                             p_pmt,
                             pmt_length);


#ifdef ALTERNATE_AUDIO_SUPPORT
        /*Analyse the PMT, Add the alternate Audio to PMT if we have we have more than one component audio component -
          ABR library will give information of all audio streams in this structure, including main audio streams */
        if(m_alt_audio_info.num_components > 1)
        {
            MSTSUTILS_AddAltAudioToPMT(p_pmt,pmt_length,&m_alt_audio_info);

            /*Section Length is modified due to addition of alternate Audio */
            pmt_section_length = (unsigned short)((unsigned char)p_pmt_section[2] + 3);/*p_pmt_section is of type signed char
                                                                                         this causes an issue when p_pmt_section[2] is greater than 127.*/
            MSUTILS::PrintPacket(pmt_packet_title,
                                 p_pmt,
                                 pmt_length);
        }
#endif

        item_event.u.pmt.size = pmt_section_length; /* for now in the adaptive bitrate stream we have only PMT of one packet */
        item_event.u.pmt.data = p_pmt_section;
        item_event.u.pmt.p_start_packet_num = p_pmt_start_packet64;


        XDEBUG_TRACE1_2("PMT packet number is (%ld, %lu)",
                        MSUTILS::XI64Hi(item_event.u.pmt.p_start_packet_num),
                        MSUTILS::XI64Low(item_event.u.pmt.p_start_packet_num));

    }

    if(p_pat != NULL)
    {
        /* we're getting the full PMT packet from ABRlib and wants only the section data (removing ther TS packet header) */
        p_pat_section = (char*)(p_pat + 5);
        pat_section_length = pat_length - 5;

        MSUTILS::PrintPacket(pat_packet_title,
                             p_pat_section,
                             pat_section_length);
        item_event.u.pmt.pat.size = pat_section_length; /* section - TS packet w/o header the next byte */
        item_event.u.pmt.pat.p_data = p_pat_section;
        item_event.u.pmt.pat.p_start_packet_num = p_pat_start_packet64;

        /*---- printing the PAT packet----(just for debug) */
        MSUTILS::PrintPacket(pat_packet_title,
                             p_pat,
                             pat_length);
    }

#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS
/* Sequence here:
   See if there's a stored PMT already:
   If no, store the PMT details as default audio and video PID. IF there's more than one audio PID
   then this implementation needs to be extended. If yes then store the new PMT as well
   and compare with the last one. See if demux needs to be reprogrammed (say option a) or if PID remapping is enough (option b).
   If (b) generate the mapping to change PIDs. Mark a flag that PID remapping is active.
*/

    /* analyse the PMT and store in "m_parsed_pmt" */
    memset(&m_parsed_pmt, 0, sizeof(m_parsed_pmt));

    MSTSUTILS_ParsePMT(p_pmt, &m_parsed_pmt);

    /* if no PMT was raised then store it as the "pressent demux configuration" */
    if (m_present_demux_config.is_first_pmt_raised == false)
    {
        memcpy(&m_present_demux_config.first_pmt, &m_parsed_pmt, sizeof(pmt_info));

        /* video_hw_tpid and audio_hw_tpid are stored to make the code more readable.*/
        m_present_demux_config.video_hw_tpid = m_present_demux_config.first_pmt.video_pid;
        m_present_demux_config.audio_hw_tpid = m_present_demux_config.first_pmt.audio_streams[0].audio_pid;
    }
    else /* we have a stored PMT */
    {
        /*   start with restamping  flag tunred off and pmt should be raised = true */
        m_pid_restamping_active = false;

        /* logic tree to see if restamping shoule be done or if PMT shoule be raised */
        /* CHECK 1: check if they have same number of components. If any component is added or removed
           then MW needs to be informed and restamping needs to be turned off. */
        if (m_present_demux_config.first_pmt.num_components != m_parsed_pmt.num_components)
        {
            XDEBUG_TRACE1_2("number of components in stored PMT = %d in new PMT = %d, restamping will not be done as they are not equal",
                            m_present_demux_config.first_pmt.num_components, m_parsed_pmt.num_components);
        }
        /* CHECK 2: There should be only 1 audio language */
        else if (m_parsed_pmt.num_audio_langs > 1)
        {
            /* assert here as multiple audio languages is not handled  */
            MS_ASSERT_ZERO("more than one audio language is there in the PMT, restamping handling needs to be added");
        }
        /* CHECK 3.1: The stream encoding types should not be changed for video */
        else if (m_parsed_pmt.video_stream_type != m_present_demux_config.first_pmt.video_stream_type)
        {
            XDEBUG_TRACE1_2("video stream types not equal, present = 0x%x new = 0x%x, raising PMT",
                            m_present_demux_config.first_pmt.video_stream_type, m_parsed_pmt.video_stream_type);
        }
        /* CHECK 3.2: The stream encoding types should not be changed for audio */
        else if (m_parsed_pmt.video_stream_type != m_present_demux_config.first_pmt.video_stream_type)
        {
            XDEBUG_TRACE1_2("video stream types not equal, present = 0x%x new = 0x%x, raising PMT",
                            m_present_demux_config.first_pmt.audio_streams[0].audio_stream_type,
                            m_parsed_pmt.audio_streams[0].audio_stream_type);
        }
        /* CHECK 4: Check if the audio language has changed - TBD */
        /* CHECK 5: restamping can be enabled, if PIDs have changed  */
        else
        {

            /* print the existing PIDs and changed PIDs. */
            XDEBUG_TRACE1_2("presently configured audio PID in HW = %d video pid in HW = %d",
                            m_present_demux_config.audio_hw_tpid, m_present_demux_config.video_hw_tpid);

            XDEBUG_TRACE1_2("In this PMT: audio PID = %d video pid = %d",
                            m_parsed_pmt.audio_streams[0].audio_pid, m_parsed_pmt.video_pid);

            /* if PMTs are different, mark the flag and store remapping info. */
            /* first compare audio PIDs */
            if (m_present_demux_config.audio_hw_tpid != m_parsed_pmt.audio_streams[0].audio_pid)
            {
                m_ts_remap_info[REMAP_PID_TYPE_AUDIO].from_pid = m_parsed_pmt.audio_streams[0].audio_pid;
                m_ts_remap_info[REMAP_PID_TYPE_AUDIO].to_pid = m_present_demux_config.audio_hw_tpid;
                m_ts_remap_info[REMAP_PID_TYPE_AUDIO].remap_this_pid = true ;
                m_pid_restamping_active = true;
                should_raise_pmt = false;
                XDEBUG_TRACE1_2("audio PID = %d will be changed to Pid = %d",
                                m_ts_remap_info[REMAP_PID_TYPE_AUDIO].from_pid, m_ts_remap_info[REMAP_PID_TYPE_AUDIO].to_pid);
            }
            /* then compare video PIDs */
            if (m_present_demux_config.video_hw_tpid != m_parsed_pmt.video_pid)
            {
                m_ts_remap_info[REMAP_PID_TYPE_VIDEO].from_pid = m_parsed_pmt.video_pid;
                m_ts_remap_info[REMAP_PID_TYPE_VIDEO].to_pid = m_present_demux_config.video_hw_tpid;
                m_ts_remap_info[REMAP_PID_TYPE_VIDEO].remap_this_pid = true ;
                m_pid_restamping_active = true;
                should_raise_pmt = false;
                XDEBUG_TRACE1_2("video PID = %d will be changed to Pid = %d",
                                m_ts_remap_info[REMAP_PID_TYPE_VIDEO].from_pid, m_ts_remap_info[REMAP_PID_TYPE_VIDEO].to_pid);
            }
        }
    }

    if (!m_present_demux_config.is_first_pmt_raised)
    {
        m_present_demux_config.is_first_pmt_raised = true;
    }
    if (should_raise_pmt)
    {
        m_p_item->RaiseEvent(&item_event);
    }
#else
    m_p_item->RaiseEvent(&item_event);
#endif /* MS_RESTAMP_PID_IN_TS_FOR_HLS */
    return ms_status;
}
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<< Job handlers functions implementation >>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/


/* @note This object is not buffer bump filter but it's
   performing the same functionality of buffering, pumping and managing a buffer, so it should run this job.
   it will be good to consider change the nale of this job */

/**
 * @brief constructing the buffer manager object to use in this filter
 * @pre
 *
 * @param job_id
 * @param operation
 * @param p_user_data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandlePrepareBufferJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferJob");

    ABRSRC_ASYNC_FILTER	*p_abrsrc  = (ABRSRC_ASYNC_FILTER*)p_user_data;
    MS_STATUS		 ms_status = MS_STATUS_OK;
    ITEM_VARIABLE	 item_var;
    char*            p_aligned_buffer ;

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == p_abrsrc->m_ms_abr_streaming_mode)
	    {
		/* the buffer size for smooth streaming is X  + 8096 which is the maximum loss of memory due to alignment issues.*/
		p_abrsrc->m_p_not_aligned_download_buffer = (char*)MEMORY_MGR::malloc(SmoothStreamingDownloadBufferSize);

		if(p_abrsrc->m_p_not_aligned_download_buffer == NULL)
		{
		    MS_ASSERT_ZERO("Unable to allocate buffer");
		    ms_status = MS_STATUS_NO_MEMORY;
		}
		else
		{
		    MSUTILS_AlignUp((XULONG*)&p_aligned_buffer,
				    (XULONG)p_abrsrc->m_p_not_aligned_download_buffer,
				    p_abrsrc->m_required_destination_alignment);

		    /* Construct Buffer - the buffer size is no less than X */
		    p_abrsrc->m_buffer.SetBuffer(p_aligned_buffer,
						 SmoothStreamingDownloadBufferSize - 2*p_abrsrc->m_required_destination_alignment);
		    XDEBUG_TRACE1_1("The download buffer address is %p",p_aligned_buffer);
		}
	    }
	    else
	    {
		p_abrsrc->m_p_item->GetVariable(E_ITEM_VAR_TYPE_BUFFER, &item_var);

		XDEBUG_TRACE1_1("device_instance that item returned is %x",item_var.u.buffer.device_instance);
		p_abrsrc->m_device_instance = item_var.u.buffer.device_instance;

		if(item_var.u.buffer.address == NULL)
		{
		    MS_ASSERT_ZERO("buffer was not allocated");
		    ms_status = MS_STATUS_NO_MEMORY;
		}
		else
		{
		    ms_status = p_abrsrc->AllocateDownloaderEntries();
		    if(ms_status == MS_STATUS_OK)
		    {
			switch(MaxAsyncNetworkReaderObject)
			{
			    /* break is not used becuase if value MaxAsyncNetworkReaderObject is 3
			       then all three instances of abr downloader need to be configured */
			    case 3:	/*subtitle*/
				ms_status = p_abrsrc->PrepareManifestBuffer(SUBTITLES_SESSION);
				ms_status = p_abrsrc->PrepareSubtitleDataBuffer();

				p_abrsrc->m_abr_downloaded_entries[SUBTITLES_SESSION].p_abr_downloader_inplace = (char*)MEMORY_MGR::malloc(sizeof(ABR_DOWNLOADER));

				if (p_abrsrc->m_abr_downloaded_entries[SUBTITLES_SESSION].p_abr_downloader_inplace == XNULL)
				{
				    MS_ASSERT_ZERO("Memory allocation failed for "
						   "Subtitle ABR_DOWNLOADER");
				    ms_status = MS_STATUS_NO_MEMORY;
				}
				else
				{
				    p_abrsrc->m_abr_downloaded_entries[SUBTITLES_SESSION].session_type 			= SUBTITLES_SESSION;
				    p_abrsrc->m_abr_downloaded_entries[SUBTITLES_SESSION].p_media_buffer	 	= p_abrsrc->m_p_aligned_subtitle_buffer;
				    p_abrsrc->m_abr_downloaded_entries[SUBTITLES_SESSION].media_buffer_length 	= SUBTITLE_CHUNK_BUFFER_SIZE;
				    p_abrsrc->m_abr_downloaded_entries[SUBTITLES_SESSION].isAvailable	  		= XTRUE;
				}
			    case 2:/*audio*/
				ms_status = p_abrsrc->PrepareManifestBuffer(AUDIO_SESSION);
				p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].p_abr_downloader_inplace = (char*)MEMORY_MGR::malloc(sizeof(ABR_DOWNLOADER));
				if( p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].p_abr_downloader_inplace == XNULL)
				{
				    MS_ASSERT_ZERO("Memory allocation failed for "
						   "Audio ABR_DOWNLOADER");
				    ms_status = MS_STATUS_NO_MEMORY;
				}
				else
				{
				    p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].session_type 			= AUDIO_SESSION;
#ifdef ALTERNATE_AUDIO_SUPPORT
				    /*Same size allocated extra for the audio soft mux*/
				    p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].p_media_buffer	 	= (item_var.u.buffer.address + (XULONG)item_var.u.buffer.size - (3 * ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE));
				    p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].media_buffer_length	  = (XULONG)2* ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE;

				    /*allocate buffer to store autio TS from ES*/
				    p_abrsrc->m_audio_ts_buffer = (p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].p_media_buffer + p_abrsrc->m_abr_downloaded_entries[1].media_buffer_length) ;
				    p_abrsrc->m_audio_ts_buffer_length = (XULONG) ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE;

#else
				    p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].p_media_buffer	 	= (item_var.u.buffer.address + (XULONG)item_var.u.buffer.size - ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE);
				    p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].media_buffer_length	  = (XULONG) ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE;
#endif
				    p_abrsrc->m_abr_downloaded_entries[AUDIO_SESSION].isAvailable	  		= XTRUE;

				}
			    case 1:/*video*/
				ms_status = p_abrsrc->PrepareManifestBuffer(VIDEO_SESSION);
				p_abrsrc->m_abr_downloaded_entries[VIDEO_SESSION].p_abr_downloader_inplace = (char*)MEMORY_MGR::malloc(sizeof(ABR_DOWNLOADER));
				if( p_abrsrc->m_abr_downloaded_entries[VIDEO_SESSION].p_abr_downloader_inplace == XNULL)
				{
				    MS_ASSERT_ZERO("Memory allocation failed for "
						   "Video ABR_DOWNLOADER");
				    ms_status = MS_STATUS_NO_MEMORY;
				}
				else
				{
				    p_abrsrc->m_abr_downloaded_entries[VIDEO_SESSION].session_type 			= VIDEO_SESSION;
				    p_abrsrc->m_abr_downloaded_entries[VIDEO_SESSION].p_media_buffer	 	= item_var.u.buffer.address;
#if defined(ALTERNATE_AUDIO_SUPPORT)
				    p_abrsrc->m_abr_downloaded_entries[VIDEO_SESSION].media_buffer_length 	= (XULONG)item_var.u.buffer.size -  3 * ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE;
#else
				    p_abrsrc->m_abr_downloaded_entries[VIDEO_SESSION].media_buffer_length 	= (XULONG)item_var.u.buffer.size - ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE;
#endif
				    p_abrsrc->m_abr_downloaded_entries[VIDEO_SESSION].isAvailable	  		= XTRUE;
				}
				break;
			    default :
				MS_ASSERT("Not expected");
			}
		    }
		}
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK,
		    ms_status);
		break;
		case E_JOB_OPERATION_UNDO:
		    if (MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == p_abrsrc->m_ms_abr_streaming_mode)
		    {
			/* destruct buffer manager */
			p_abrsrc->m_buffer.BUFFER_MGR::~BUFFER_MGR();
			MEMORY_MGR::free(p_abrsrc->m_p_not_aligned_download_buffer);
			p_abrsrc->m_p_not_aligned_download_buffer = NULL ;
		    }
		    else
		    {
			/* buffer is removed - set it to null in the item. */
			item_var.type = E_ITEM_VAR_TYPE_BUFFER;
			item_var.u.buffer.address = 0;
			item_var.u.buffer.size = 0u;
			p_abrsrc->m_p_item->SetVariable(&item_var);
			XDEBUG_TRACE1_0("caling JobUndone for MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK");
		    p_abrsrc->m_p_item->JobUndone((uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK);
		    }
		    break;
		case E_JOB_OPERATION_INVALID:
		case E_JOB_OPERATION_LAST:
		    MS_ASSERT_ZERO("Invalid type of operation");
		    break;
	    }
    }
}
/*---------------------------------------------------------------------------*/
/**
 * @brief Creating an ABR session
 * @pre
 *
 * @param job_id
 * @param operation
 * @param p_user_data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleOpenABRSessionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: copying the data from ABR to the MS buffer,
  if there is no active read or not enough room in the read request we'll wait to the next read
  \Parameters:
  \- p_this : Pointer to our object
  \- p_abr_data: Pointer to the data struct received from the ABR
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenABRSessionJob");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;
    ABR_CALL_REQUEST	 abr_call_req;
    ITEM_VARIABLE        source_var;

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_ABR_SESSION);

    switch(operation)
    {
        case E_JOB_OPERATION_DO:
        /* Set the path
                 * This is done here so that proper URL can be passed to ABRDOWNLOADER constructor
                 */
        p_abrsrc->m_p_item->GetVariable(
        E_ITEM_VAR_TYPE_SOURCE_PATH,
        &source_var);
        if (MSUTILS::SafeStringCopy(p_abrsrc->m_url,
                                    source_var.u.source_path.p_path,
                                    ABR_MS_MAX_HTTP_URL_LEN + 1) == false)
        {
            XDEBUG_ERR1_1("source url length is greater than supported (%d<len)",
                          ABR_MS_MAX_HTTP_URL_LEN);
            p_abrsrc->m_p_item->JobDone((uint32_t)MS_JOB_ID_OPEN_ABR_SESSION,
                                        MS_STATUS_ERROR);
            break;
        }

        memset(&abr_call_req.u.abr_sesion_info.abr_session_config,
               0,sizeof(ABR_SESSION_CONFIG));

	    if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_NDS_ABR)
	    {
		abr_call_req.u.abr_sesion_info.abr_session_config._protocolType = ABR_PROTOCOL_TYPE_NDS;
		abr_call_req.u.abr_sesion_info.abr_session_config._sessionType = ABR_SESSION_TYPE_PLAYBACK;

		switch(MaxAsyncNetworkReaderObject)
		{
		    /* break is not used becuase if value of MaxAsyncNetworkReaderObject is 3,
		       then all three instances of abr downloader need to be configured */
		    case 3:/*subtitle*/
			abr_call_req.u.abr_sesion_info.abr_session_config._maximumSubtitleMemoryPoolSize = p_abrsrc->m_abr_downloaded_entries[2].media_buffer_length;/*SUBTITLE_CHUNK_BUFFER_SIZE*/
		    case 2:/*audio*/
			abr_call_req.u.abr_sesion_info.abr_session_config._maximumAudioMemoryPoolSize = p_abrsrc->m_abr_downloaded_entries[1].media_buffer_length;/*audio ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE*/
		    case 1: /*video*/
			abr_call_req.u.abr_sesion_info.abr_session_config._maximumMemoryPoolSize = p_abrsrc->m_abr_downloaded_entries[0].media_buffer_length;/*video*/
			break;
		    default:
			MS_ASSERT("Not expected");
		}
		abr_call_req.u.abr_sesion_info.abr_session_config._cappedBufferLevelMs=0;
		abr_call_req.u.abr_sesion_info.abr_session_config._cappedIframeToDeliver = MaxIframesToInjectInHLSTrickModes;

	    }
	    else if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	    {
		abr_call_req.u.abr_sesion_info.abr_session_config._protocolType       = ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING;
		/* in Smooth Streaming MS should pass the buffer to ABRlib (Microsoft), currently the buffer is just a RAM buffer allocated by this filter,
		   in the future it should be changed to be the chunk input itself (onec non TS data will be passed via the demux) */
		if( SmoothStreamingBufferSize > 0 )
		{
		    p_abrsrc->m_p_smooth_streaming_buffer				      = (char*)MEMORY_MGR::malloc(SmoothStreamingBufferSize);
		    abr_call_req.u.abr_sesion_info.abr_session_config._systemBuffer       = p_abrsrc->m_p_smooth_streaming_buffer;
		    abr_call_req.u.abr_sesion_info.abr_session_config._systemBufferLength = SmoothStreamingBufferSize;
		}
		else
		{
		    abr_call_req.u.abr_sesion_info.abr_session_config._systemBuffer       = NULL;
		    abr_call_req.u.abr_sesion_info.abr_session_config._systemBufferLength = 0;
		}
		abr_call_req.u.abr_sesion_info.abr_session_config._sessionType        = ABR_SESSION_TYPE_PLAYBACK;
	    }
	    else if (p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
	    {
		abr_call_req.u.abr_sesion_info.abr_session_config._protocolType          = ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING;
		abr_call_req.u.abr_sesion_info.abr_session_config._sessionType           = ABR_SESSION_TYPE_DOWNLOAD;
		abr_call_req.u.abr_sesion_info.abr_session_config._maximumMemoryPoolSize = SmoothStreamingDownloadBufferSize;
	    }
	    else
	    {
		/* commecnt for clockwork...*/
		MS_ASSERT_ZERO("abr streaming mode is not defined!!");
	    }

	    XDEBUG_TRACE1_1("user data set in abrlib is 0x%x", (void*)p_abrsrc);

        /* add the preprocess callback to the callbacks struct*/
        if((p_abrsrc->m_p_drm_client != NULL) || (p_abrsrc->m_p_drm_hardening_client!= NULL))
        {
            /* we are setting this CB only here since the only way of ABR to know if this is a DRM encrypted
               connection or not is according to this CB - if it's set then they will assume there is DRM encryption*/
            AbrCallbacks._network._preProcessAsync = ABRPreProcessChunk;

#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
            AbrCallbacks._network._handleKeyUriChange = ABRHandleKeyUriChange;
#endif

            /* if this is a DRM encrypted connectiopn then we need to
               notify ABR of the DRM restrictions so it will give right pointers to decrypt */

            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._blockAddressAlignment = p_abrsrc->m_decryption_restrictions.alignment;
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._blockSizeStep         = p_abrsrc->m_decryption_restrictions.quantum;
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._blockSizeMin          =
                MAX(p_abrsrc->m_decryption_restrictions.quantum, p_abrsrc->m_decryption_restrictions.min_chunk_size);
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._blockSizeMax          = MIN(p_abrsrc->m_decryption_restrictions.max_chunk_size, p_abrsrc->m_cmd_buffer_size);
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._destBuff              = 0; /* since now it's only done inplace for now*/
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._destBuffLength        = 0; /* same */
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._inPlace               = 1;
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._drm_license_id        =  p_abrsrc->m_drm_license_identifier.license_identifier;
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._drm_license_id_len    =  p_abrsrc->m_drm_license_identifier.license_identifier_len;
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._drm_decrypt_buffer    = (unsigned char *)p_abrsrc->m_cmd_buffer;
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._drm_decrypt_buffer_len = p_abrsrc->m_cmd_buffer_size;
        }
        else
        {
            AbrCallbacks._network._preProcessAsync = NULL;
            abr_call_req.u.abr_sesion_info.abr_session_config._decrypt._blockSizeMin = 752;
        }

	    /* preparing ans sending the command to create the ABR session */
	    abr_call_req.type								      = ABR_CALL_REQUEST_TYPE_CREATE_SESSION;
	    abr_call_req.is_notification_needed					      = XTRUE;
	    abr_call_req.is_part_of_job                                                       = XTRUE;

	    abr_call_req.u.abr_sesion_info.callbacks					      = AbrCallbacks;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    abr_call_req.u.abr_sesion_info.abr_logger			      = AbrLogger;
#else
	    abr_call_req.u.abr_sesion_info.abr_logger			      = 0;
#endif

	    abr_call_req.u.abr_sesion_info.abr_session_config._userData		      = (void*)p_abrsrc;
	    abr_call_req.u.abr_sesion_info.abr_session_config._afterChangeTuneTimeMs	      = AbrAfterChangeTuneTime;
            XDEBUG_TRACE1_1("From MS.CFG: AbrAfterChangeTuneTime = %d ",AbrAfterChangeTuneTime);

	    abr_call_req.u.abr_sesion_info.abr_session_config._ptsBurstAdaptationMs	      = FIRST_BURST_IN_MILLI;
	    abr_call_req.u.abr_sesion_info.abr_session_config._delayStartMs		      = DELAY_START_IN_MILLI;
	    abr_call_req.u.abr_sesion_info.abr_session_config._enableVirtualLivePoint         = 1; /* fource  ABRlib to return "0" in GetPosition when no
												      jump was made (playing from live point) even if
												      actually we're few milliseconds behind live due to
												      first chunk and pointer file download time */
	    abr_call_req.u.abr_sesion_info.abr_session_config._reviewBufferExpirationNoticeMs = 0;
	    abr_call_req.u.abr_sesion_info.abr_session_config._maxDeliveryPerHandleData = 614572; /* limiting the ABR delivery chunk size to ~600 KB
												     to avoid a case that the audio rate buffre
												     which is smaller than the video one,
												     is full before the first injection is done and then th
												     driver is not starting play, but also can't
												     complete the injection action and we're in a deadlock.
												     this can happen in high bitrate stream in the first
												     burst after first tune or Setposition.
												     this value is just a result of expiriance! */

	    /* for live OTT streaming, defines how behind live ABR will start download chunbk.
	       we put a big value (20 seconds) in order to support llong chunk duration.
	       in the future ABRlib should take this value from the pointer file, so this field will be ignored  by ABRlib */
	    abr_call_req.u.abr_sesion_info.abr_session_config._livePointGuardMs = 20000;
	    abr_call_req.u.abr_sesion_info.abr_session_config._metadataParsingControl = ABR_METADATA_PARSE_ID3_HEADER_STRIPPED;

	    /* If this value is not set, then ABR will use a default backoff interval of 500 millisec. However, if there are errors related to
	       authentication reported by the http client to ABR (ABR_DOWNLOAD_PROXY_AUTHENTICATION_ERROR or ABR_DOWNLOAD_SERVER_AUTHENTICATION_ERROR )
	       then ABR will not use a back-off. In order to make ABR use the back-off irrespective of the error, we set the backoff interval here.*/
	    abr_call_req.u.abr_sesion_info.abr_session_config._networkUnavailableBackoffMs = 500;

	    XDEBUG_TRACE3_1("Buffer size set to ABRlib is %lu", abr_call_req.u.abr_sesion_info.abr_session_config._maximumMemoryPoolSize);

	    p_abrsrc->m_abr_session_created           = XTRUE;

	    p_abrsrc->SendCommandToAbr(&abr_call_req);

	    /* we can report job done only after the create session operation is done on the ABR worker task */
	    break;
	case E_JOB_OPERATION_UNDO:
	    if(p_abrsrc->m_abr_session_created == XTRUE)
	    {
		if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
		{
		    if ( SmoothStreamingBufferSize > 0 )
		    {
			MEMORY_MGR::free(p_abrsrc->m_p_smooth_streaming_buffer);
		    }
		}

		XDEBUG_TRACE3_0("Destroying ABR session");

		p_abrsrc->m_destroying_session = XTRUE;

		/* mark that we're in Stop mode and the streaming is not ready */
		p_abrsrc->m_abr_data_delivery_stopped=XTRUE;

		/* send message to frontend thread */
		abr_call_req.type = ABR_CALL_REQUEST_TYPE_DESTROY_SESSION;
		abr_call_req.abr_session = p_abrsrc->m_abr_session;
		abr_call_req.is_notification_needed = XFALSE;
		p_abrsrc->m_abr_session_created     = XFALSE;
		p_abrsrc->SendCommandToAbr(&abr_call_req);
		/* we can report job undone only after the destroy session operation is done */
	    }
	    else
	    {
		/*can happen for example in Evolution if openItem was called, and then immidiately CloseItem without prepareItem
		  between them, then the do graph wasn't performed but the undo is being performed */
		XDEBUG_TRACE1_0("not calling to destroy the ABRlib session as it wasn't created");
		p_abrsrc->m_p_item->JobUndone((uint32_t)MS_JOB_ID_OPEN_ABR_SESSION);
	    }
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
/**
 * @brief set the URL of the pointer file directory on the server in qhe ABR lib
 After this call the ABR starts the actual data buffering from the network
 * @pre
 *
 * @param job_id
 * @param operation
 * @param p_user_data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::HandleSetAbrUriJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: copying the data from ABR to the MS buffer,
  if there is no active read or not enough room in the read request we'll wait to the next read
  \Parameters:
  \- p_this : Pointer to our object
  \- p_abr_data: Pointer to the data struct received from the ABR
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetAbrUriJob");

    ABR_CALL_REQUEST	 abr_call_req;
    ITEM_VARIABLE        source_var;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_SET_ABR_URI);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if(p_abrsrc->m_is_buffering_enabled == XTRUE)
	    {
		XDEBUG_TRACE1_0("calling network_reader->open");

		for (int i = 0;i<MaxAsyncNetworkReaderObject;i++)
		{
		    p_abrsrc->m_abr_downloaded_entries[i].abr_downloader->m_p_network_reader->Open();
		}
		/* the AbrSetSourceURI can be called only once the open operation is done.
		   (we shold be done with the network object preaparation befoer calling the AbrSetSourceURI function
		   because this function starts the actual data retrival from the network)*/
	    }
	    else
	    {
		XDEBUG_TRACE1_0("buffering is not active calling ABRSetUri anyway");
		/* prepare and send the SetUri command to ABR-lib */
		abr_call_req.type				 = ABR_CALL_REQUEST_TYPE_SET_URI;
		abr_call_req.abr_session			 = p_abrsrc->m_abr_session;
		abr_call_req.is_part_of_job                      = XTRUE;
		abr_call_req.is_notification_needed		 = XTRUE;
		abr_call_req.u.abr_tuning_info.p_url		 = p_abrsrc->m_url;
		if(p_abrsrc->m_initial_position_ref_point == MS_REF_POINT_END)
		{
		    abr_call_req.u.abr_tuning_info.abr_seek_mode = ABR_POSITION_END_POINT;
		}
		else
		{
		    abr_call_req.u.abr_tuning_info.abr_seek_mode = ABR_POSITION_START_POINT;
		}

		abr_call_req.u.abr_tuning_info.abr_init_position = p_abrsrc->m_initial_position;

		p_abrsrc->SendCommandToAbr(&abr_call_req);
	    }

	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("UNDO for this job is not supported");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandleStartABRSessionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: copying the data from ABR to the MS buffer,
  if there is no active read or not enough room in the read request we'll wait to the next read
  \Parameters:
  \- p_this : Pointer to our object
  \- p_abr_data: Pointer to the data struct received from the ABR
  \Returns: None
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartABRSessionJob");
    MS_ABR_STOP_MODE    stop_mode = MS_ABR_STOP_MODE_INVALID;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_START_ABR_SESSION);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    if(p_abrsrc->m_is_in_tune_time == XTRUE)
	    {
		p_abrsrc->m_is_in_tune_time = XFALSE;
	    }

	    if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	    {
		/* this call signals that in case of one of the decoders buffer is full, we should start the decoders without waiting to first burst to avoid deadlock */
		p_abrsrc->StartDecoderIfBufferIsFull();
	    }


	    p_abrsrc->StartAbr(XTRUE /* part of a job */,
			       XTRUE/* notification is needed*/);

	    /* job done will be reported in the notifcation back to the event manager that the AbrStar action is done */
	    break;
	case E_JOB_OPERATION_UNDO:
	    if (MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == p_abrsrc->m_ms_abr_streaming_mode)
	    {
		stop_mode = MS_ABR_STOP_MODE_STOP_MOSTLY;
	    }
	    else
	    {
		stop_mode = MS_ABR_STOP_MODE_STOP_DELIVERY;
	    }

	    p_abrsrc->StopAbr(XTRUE, /* part of job*/
			      XTRUE, /*notification is needed*/
			      XFALSE, /* stop track underflows */
			      (int)stop_mode);

	    if (p_abrsrc->m_is_initial_set_speed_pending == XTRUE)
	    {
		p_abrsrc->m_is_initial_set_speed_pending = XFALSE;
	    }

	    /* job undone will be reported in the notifcation back to the event manager that the AbrStop action is done */
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void ABRSRC_ASYNC_FILTER::HandleSetInitialPendingSpeedJob(uint32_t	 job_id,
						    JOB_OPERATION	 operation,
						    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetInitialPendingSpeedJob");
    ABRSRC_ASYNC_FILTER   *p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_SET_INITIAL_PENDING_SPEED);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    if(p_abrsrc->m_is_initial_set_speed_pending == XTRUE)
	    {
		p_abrsrc->m_is_initial_set_speed_pending = XFALSE;/*reset the flag*/

		XDEBUG_TRACE1_0("ABRpause going to be called set m_abr_data_delivery_stopped=true");

		p_abrsrc->m_abr_data_delivery_stopped	=	XTRUE;

		p_abrsrc->m_speed_info.speed			= 0;
		p_abrsrc->m_speed_info.speed_cb_func	= NULL;
		p_abrsrc->m_speed_info.transition_type = SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE;
		p_abrsrc->m_speed_info.type			= ABR_SPEED_COMMAND_TYPE_PAUSE;

		p_abrsrc->SendSetSpeedCommand(XFALSE /* don't send speed(0) command to dest filter yet, it will be sent when get the dlivery changed mode  */,
					      XTRUE /* send the paus command to Abrlib*/,
					      XTRUE/*is part of job*/
		    );/* job done will be reported in the notifcation back to the event manager that the Abrpause action is done */
	    }
	    else
	    {
		XDEBUG_TRACE1_0("Initial set speed is not pending");
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_SET_INITIAL_PENDING_SPEED,
		    MS_STATUS_OK);
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not require undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandleUpdateInitialFileOffsetJob(uint32_t        job_id,
						     JOB_OPERATION   operation,
						     void           *p_user_data)
/*!<
  \Description: update the initial offset of a segmented download

  \Parameters:
  \- job_id : the job id
  \- operation: the operation
  \- p_user_data: user data
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUpdateInitialFileOffsetJob");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;
    DEST_QUERY           file_size_query;

    MS_ASSERT(job_id == MS_JOB_ID_UPDATE_INITIAL_FILE_OFFSET);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    file_size_query.tag = E_DEST_QUERY_TAG_FILE_SIZE;
	    p_abrsrc->m_p_attached_dest->QueryProp(p_abrsrc,
						   &file_size_query);
	    XI64Set(&p_abrsrc->m_segmented_download_offset_in_file,&(file_size_query.data.file_size_data.num_bytes));

	    p_abrsrc->m_p_item->JobDone(
		(uint32_t)MS_JOB_ID_UPDATE_INITIAL_FILE_OFFSET,
		MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not require undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandleSetPacketSizeJob(uint32_t        job_id,
					   JOB_OPERATION   operation,
					   void           *p_user_data)
/*!<
  \Description: copying the data from ABR to the MS buffer,
  if there is no active read or not enough room in the read request we'll wait to the next read
  \Parameters:
  \- p_this : Pointer to our object
  \- p_abr_data: Pointer to the data struct received from the ABR
  \Returns: None
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetPacketSizeJob");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_SET_PACKET_SIZE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (!p_abrsrc->m_p_item->HasPacketSize())
	    {
		p_abrsrc->m_p_item->SetPacketSize(188);
	    }
	    else
	    {
		MS_ASSERT(p_abrsrc->m_p_item->GetPacketSize() == 188);
	    }

	    p_abrsrc->m_p_item->JobDone(
		(uint32_t)MS_JOB_ID_SET_PACKET_SIZE,
		MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not require undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandleAllocateCMDBufferJob(uint32_t        job_id,
					       JOB_OPERATION   operation,
					       void           *p_user_data)
/*!<
  \Description: Allocate a CMD buffer for DRM operations. The function will allocate the buffer
  only if there is a DRM (m_p_drm_client != NULL) and in Smooth Streaming mode
  (m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_ABR). Otherwise, the function
  will pass the job automatically.
  \Parameters:
  \- p_this : Pointer to our object
  \- p_abr_data: Pointer to the data struct received from the ABR
  \Returns: None
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAllocateCMDBufferJob");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;
    uint32_t offset = 0x0;
    MS_STATUS job_result = MS_STATUS_OK;
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* Allocate a CMD buffer only if DRM exists and the streaming
	       mode is SmoothStreaming */
	    if ((p_abrsrc->m_p_drm_client != NULL) &&
		(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK))
	    {
#if defined (DRM_MS_PLAYREADY)
		CMDManager::alloc(
		    &(p_abrsrc->m_cmd_buffer),
		    &offset,
		    &(p_abrsrc->m_cmd_buffer_size));
		p_abrsrc->m_device_instance = CMDManager::GetDeviceInstance();
		XDEBUG_TRACE1_1("Got CMD device instance, %X", p_abrsrc->m_device_instance);
		p_abrsrc->m_should_flush_cmd_before_dma = CMDManager::ShouldFlushBeforeDMA();
#else
		offset = 0; /* for clock work so it'll not be unusede... */
		MS_ASSERT_ZERO("Cannot allocate CMD buffer as DRM_MS_PLAYREADY is NOT defined");
#endif /* DRM_MS_PLAYREADY */
		p_abrsrc->m_cmd_original_buffer = p_abrsrc->m_cmd_buffer;
		XDEBUG_TRACE1_4("p_abrsrc = %p. cmd_buffer = %p, cmd buffer size = %u, offset = %u",
				p_abrsrc,
				p_abrsrc->m_cmd_buffer,
				p_abrsrc->m_cmd_buffer_size,
				offset);

		if ((p_abrsrc->m_cmd_buffer == NULL) ||
		    (p_abrsrc->m_cmd_buffer_size == 0x0))
		{
		    XDEBUG_ERR1_3("p_abrsrc = %p. Failed to allocate CMD bufffer."
				  " cmd_buffer = %p, cmd buffer size = %u",
				  p_abrsrc,
				  p_abrsrc->m_cmd_buffer,
				  p_abrsrc->m_cmd_buffer_size);
		    job_result = MS_STATUS_ERROR;
		}

#if defined (DRM_MS_PLAYREADY)
		if (job_result == MS_STATUS_OK)
		{
		    p_abrsrc->m_p_drm_client->SetBuffers(
			NULL,
			0,
			p_abrsrc->m_device_instance,
			NULL,
			0,
			p_abrsrc->m_device_instance);
		}
	    }/*end  if ((p_abrsrc->m_p_drm_client... Added to the #else case as well*/
	    else
	    {
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_ALLOCATE_CMD_BUFFER,
		    job_result);
	    }
#else
    }/*end  if ((p_abrsrc->m_p_drm_client...*/
    p_abrsrc->m_p_item->JobDone(
	(uint32_t)MS_JOB_ID_ALLOCATE_CMD_BUFFER,
	job_result);
#endif

    break;
    case E_JOB_OPERATION_UNDO:
	/* Deallocate a CMD buffer only if DRM exists and the streaming
	   mode is SmoothStreaming */
	if ((p_abrsrc->m_p_drm_client != NULL) &&
	    (p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK))
	{
	    if ((p_abrsrc->m_cmd_original_buffer != NULL) &&
		(p_abrsrc->m_cmd_buffer_size > 0x0))
	    {
		XDEBUG_TRACE1_3("p_abrsrc = %p. Freeing CMD bufffer."
				" cmd origianl buffer = %p, cmd buffer size = %u",
				p_abrsrc,
				p_abrsrc->m_cmd_original_buffer,
				p_abrsrc->m_cmd_buffer_size);
#if defined (DRM_MS_PLAYREADY)
		CMDManager::free(p_abrsrc->m_cmd_original_buffer);
#else
		MS_ASSERT_ZERO("Cannot allocate CMD buffer as DRM_MS_PLAYREADY is NOT defined");
#endif /* DRM_MS_PLAYREADY */
	    }
	    else
	    {
		XDEBUG_ERR1_3("p_abrsrc = %p. Cannot free CMD bufffer."
			      " cmd original buffer = %p, cmd buffer size = %u",
			      p_abrsrc,
			      p_abrsrc->m_cmd_buffer,
			      p_abrsrc->m_cmd_buffer_size);
	    }
	}
	p_abrsrc->m_p_item->JobUndone((uint32_t)MS_JOB_ID_ALLOCATE_CMD_BUFFER);
	break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
	MS_ASSERT_ZERO("Invalid type of operation");
	break;
}

}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<< other private functions implementation >>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::TakeAbrBufferingSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrBufferingSemaphore");

    XDEBUG_TRACE1_0("Taking ABR buffering semaphore");
    MS_PORT_AcquireSemaphore(m_HoldAbrBufferingSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::TakeAbrPumpingSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrPumpingSemaphore");


    XDEBUG_TRACE1_0("Taking ABR pumping semaphore");
    MS_PORT_AcquireSemaphore(m_HoldAbrPumpingSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::TakeAbrPTSCallbackSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrPTSCallbackSemaphore");

    XDEBUG_TRACE3_0("Taking ABR pts callback semaphore");

    MS_PORT_AcquireSemaphore(m_HoldAbrPTSCallbackSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::TakeAbrCancelSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrCancelSemaphore");

    XDEBUG_TRACE1_0("Taking ABR cancelling semaphore");
    MS_PORT_AcquireSemaphore(m_HoldAbrCancellingSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::TakeAbrRefreshStreamSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrRefreshStreamSemaphore");

    XDEBUG_TRACE1_0("Taking ABR refresh stream semaphore");

    MS_PORT_AcquireSemaphore(m_HoldAbrRefreshStreamSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::TakeAbrRenderDataSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrAbrRenderDataSemaphore");

    XDEBUG_TRACE1_0("Taking ABR render data semaphore");

    MS_PORT_AcquireSemaphore(m_HoldAbrRenderDataSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ReleaseAbrBufferingSemaphoreIfNeeded()
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrBufferingSemaphoreIfNeeded");

    if(m_IsBufferingSemTaken == XTRUE)
    {
	m_IsBufferingSemTaken = XFALSE;
	XDEBUG_TRACE1_0("Releasing ABR buffering semaphore");
	MS_PORT_ReleaseSemaphore(m_HoldAbrBufferingSem);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ReleaseAbrPumpingSemaphoreIfNeeded()
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrPumpingSemaphoreIfNeeded");

    if(m_IsPumpingSemTaken == XTRUE)
    {
	m_IsPumpingSemTaken = XFALSE;
	XDEBUG_TRACE1_0("Releasing ABR pumping semaphore");
	MS_PORT_ReleaseSemaphore(m_HoldAbrPumpingSem);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ReleaseAbrPTSCallbackSemaphore(void)
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrPTSCallbackSemaphore");

    XDEBUG_TRACE3_0("Releasing ABR pts callback semaphore");

    MS_PORT_ReleaseSemaphore(m_HoldAbrPTSCallbackSem);
    return;
}
/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ReleaseAbrCancelSemaphoreIfNeeded(void)
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrCancelSemaphoreIfNeeded");

    if(m_IsCancellingSemTaken == XTRUE)
    {
	m_IsCancellingSemTaken = XFALSE;
	XDEBUG_TRACE1_0("Releasing ABR cancelling semaphore");
	MS_PORT_ReleaseSemaphore(m_HoldAbrCancellingSem);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ReleaseAbrRefreshStreamSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrRefreshStreamSemaphore");

    XDEBUG_TRACE1_0("Releasinge ABR refresh stream semaphore");

    MS_PORT_ReleaseSemaphore(m_HoldAbrRefreshStreamSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ReleaseAbrRenderDataSemaphoreIfNeeded()
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrRenderDataSemaphoreIfNeeded");

    if(m_IsRenderingSemTaken == XTRUE)
    {
        m_IsRenderingSemTaken = XFALSE;
        XDEBUG_TRACE1_0("Releasinge ABR render data semaphore");
        MS_PORT_ReleaseSemaphore(m_HoldAbrRenderDataSem);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::SendSetSpeedCommand(XBOOL is_send_cmd_to_destination, XBOOL is_send_cmd_to_abrlib,
					XBOOL is_part_of_job)
{
    XDEBUG_DEFINE_FUNC_INFO("SendSetSpeedCommand");

    ABR_CALL_REQUEST	abr_call_req;


    XDEBUG_TRACE1_0("in");

    m_current_speed = m_speed_info.speed;

    if(is_send_cmd_to_destination == XTRUE)
    {
	SendSetSpeedFilterCommand(m_speed_info.speed);
    }

    if(is_send_cmd_to_abrlib == XTRUE)
    {
	/* prepare and send the speed command to ABRlib*/
	abr_call_req.type						= ABR_CALL_REQUEST_TYPE_SET_SPEED;
	abr_call_req.u.abr_speed_info.type          = m_speed_info.type;
	abr_call_req.abr_session				= m_abr_session;
	abr_call_req.u.abr_speed_info.speed         = m_speed_info.speed;
	abr_call_req.is_part_of_job                 = is_part_of_job;
	abr_call_req.is_notification_needed		= XTRUE;
	abr_call_req.u.abr_speed_info.speed_cb_func = m_speed_info.speed_cb_func;
	SendCommandToAbr(&abr_call_req);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::SendSetSpeedFilterCommand(int speed)
{
    XDEBUG_DEFINE_FUNC_INFO("SendSetSpeedFilterCommand");

    DEST_CMD		dest_command;

    dest_command.tag				      = E_DEST_CMD_SET_SPEED_TAG;
    dest_command.data.set_speed_data.p_item	       = m_p_item;
    dest_command.data.set_speed_data.speed	       = speed;
    dest_command.data.set_speed_data.is_reverse_blocks = XFALSE;

    if((speed != 1000) && (speed != 0))  /* Iframe trick modes */
    {
        /*if ABR provides GOP size (iframe spacing) then display interval time will be accurate*/
        dest_command.data.set_speed_data.key_frame_display_interval = MILLISECONDS_IN_SECOND/MaxIframesToInjectInHLSTrickModes;
        dest_command.data.set_speed_data.is_key_frame      = XTRUE;
        dest_command.data.set_speed_data.display_slave_mode = true ;
    }
    else
    {
        dest_command.data.set_speed_data.is_key_frame      = XFALSE;
        dest_command.data.set_speed_data.display_slave_mode = false ;
    }

    XDEBUG_TRACE1_1("send SetSpeed(%d) command to the dest filter", speed);
    if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
    {
	/* in case of smooth streaming sending teh set speed command to all of the 3 destinations (a/v/subs)*/
	if(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_VIDEO)
	{
	    m_p_video_dest->Command(this, &dest_command);
	}
	if(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_AUDIO)
	{
	    m_p_audio_dest->Command(this, &dest_command);
	}
	if(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_SUBTITLES)
	{
	    m_p_subtitles_dest->Command(this, &dest_command);
	}
    }
    else if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_NDS_ABR)
    {
	m_p_attached_dest->Command(this, &dest_command);
    }
    else if (m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
    {
	XDEBUG_TRACE1_0("segmtned download, do not set speed");
    }
    else
    {
	/* comment for clockwork */
	MS_ASSERT_ZERO("unexpected ABR streaming mode");
    }
}

/*---------------------------------------------------------------------------*/
XBOOL ABRSRC_ASYNC_FILTER::IsEOFCondition()

/*Description: Checks if it is OK to raise EOF */

{
    XDEBUG_DEFINE_FUNC_INFO("IsEOFCondition");
    XDEBUG_TRACE1_3("!m_p_item->IsAtEdgeOfFile=%s, m_is_edge_of_content=%s, m_bytes_waiting_data_was_read=%lu",XBOOL_TO_STRING(!m_p_item->IsAtEdgeOfFile()), XBOOL_TO_STRING(m_is_edge_of_content), m_bytes_waiting_data_was_read) ;
    /*
      Raise EOF only if:
      1. If did not yet raise EOF already
      2. Got content edge notification from ABR lib
      3. All of the data was consumed
    */
    if ((!m_p_item->IsAtEdgeOfFile()) /* condition 1 */ &&
	m_is_edge_of_content/*condition 2 */ &&
	(m_bytes_waiting_data_was_read == 0)) /* condition 3 */
    {
	XDEBUG_TRACE1_0("returning true");
	return XTRUE;
    }

    XDEBUG_TRACE1_0("returning False");
    /* otherwise return false */
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::SetSpeed(int            new_speed,
                 ABRSRC_SPEED_NFY_FUNC  speed_nfy_func)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeed");

    SPEED_TRANSITION_TYPE   speed_transition_type = SPEED_TRANSITION_TYPE_INVALID;

    MS_STATUS ms_status = MS_STATUS_OK;
    bool should_notify = false;

    speed_transition_type = SetSpeedTransitionType(m_current_speed, new_speed);

    XDEBUG_TRACE1_1("new_speed=%d", new_speed);

    if((m_abr_session_started == XTRUE) && (speed_transition_type != SPEED_TRANSITION_TYPE_NO_CHANGE) && (m_abr_session_created == XTRUE))
    {
        XDEBUG_TRACE1_2("Going to change the speed from %d to %d", m_current_speed, new_speed);

        m_speed_info.speed           = new_speed;
        m_speed_info.speed_cb_func   = speed_nfy_func;
        m_speed_info.transition_type = speed_transition_type;

        if(new_speed == 0)
        {
            m_speed_info.type = ABR_SPEED_COMMAND_TYPE_PAUSE;
        }
        else if(new_speed == 1000)
        {
           if(speed_transition_type == SPEED_TRANSITION_TYPE_TM_TO_NORMAL)
           {
               /*In case for Trick mode to Play transistion ABR execpting Pause and Play */
               XDEBUG_TRACE1_1("SetSpeed SPEED_TRANSITION_TYPE_TM_TO_NORMAL new_speed %d", new_speed);
               m_speed_info.type = ABR_SPEED_COMMAND_TYPE_PAUSE;
           }
           else
           {
               m_speed_info.type = ABR_SPEED_COMMAND_TYPE_RESUME;
           }
        }
        else
        {
            /* speed is not 0 and not 1000, meaning MS is requested to perform trick modes. */
            if (m_asset_info.is_tm_available != 0)
            {
                m_speed_info.type = ABR_SPEED_COMMAND_TYPE_TRICK_MODES;
            }
            else
            {
                should_notify = true;
                XDEBUG_WARN1_1("Asset doesn't support speed of %d, may be HLSv3 or no I frame indexing?", new_speed);
                /* Since we didn't change the speed, go back to the speed at which we were playing. */
                m_speed_info.speed = m_current_speed;
                XERR_RAISE(ms_status, MS_STATUS_UNSUPPORTED_SPEED);
            }
        }
        PumpingFsm(E_PUMP_FSM_EVENT_SET_SPEED,
                   (PUMP_FSM_DATA*)NULL);
    }
    else
    {
        if(new_speed == 0)
        {
            /* here if SetSpeed 0 was called before the ABR data injection was started */
            XDEBUG_WARN1_0("abr data delivery wasn't started yet, or no change in speed, not calling ABR set speed this time" );

            m_is_initial_set_speed_pending = XTRUE;
        }
        else if(new_speed == 1000)
        {
            /*return MS_STATUS_OK if speed requested is 1000*/
        }
        else
        {
            /* here if SetSpeed was called is othen then 0 before the ABR data injection was started */
            ms_status = MS_STATUS_NOT_IMPLEMENTED;
            XDEBUG_WARN1_0("abr data delivery wasn't started yet, seting speed other than 0 is not implemented" );
        }
        should_notify = true;
    }
XDEBUG_EXIT_POINT:
    if(should_notify)
    {
        speed_nfy_func(m_p_item,
                       m_current_speed,
                       ms_status);
    }
    return;
}

/*---------------------------------------------------------------------------*/
SPEED_TRANSITION_TYPE ABRSRC_ASYNC_FILTER::SetSpeedTransitionType(int old_speed, int new_speed)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeedTransitionType");

    SPEED_TRANSITION_TYPE speed_transition_type = SPEED_TRANSITION_TYPE_INVALID;

    if(old_speed == new_speed)
    {
	speed_transition_type =  SPEED_TRANSITION_TYPE_NO_CHANGE;
    }
    else if((old_speed == 0) && (new_speed == 1000))
    {
	speed_transition_type = SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL;
    }
    else if((old_speed == 1000) && (new_speed == 0))
    {
	speed_transition_type = SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE;
    }
    else if(((old_speed != 1000) && (old_speed != 0)) && (new_speed == 1000))
    {
	speed_transition_type = SPEED_TRANSITION_TYPE_TM_TO_NORMAL;
    }
    else if(((old_speed != 1000) && (old_speed != 0)) && (new_speed == 0))
    {
	speed_transition_type = SPEED_TRANSITION_TYPE_TM_TO_PAUSE;
    }
    else if((new_speed != 1000) && (new_speed != 0))
    {
	speed_transition_type = SPEED_TRANSITION_TYPE_ANY_TO_TM;
    }
    else
    {
	/* commect for clockwork*/
	MS_ASSERT_ZERO("unexpected speed transitoin type");
    }

    XDEBUG_TRACE1_1("speed transition type: %s", SpeedTransitionTypeToString(speed_transition_type));

    return speed_transition_type;
}


/*---------------------------------------------------------------------------*/
/**
 * @brief this function performs the needed actions for ABR jump
 *        currently the juump is not PVR (disk) based but a netowrk based (based on the CDN storage history)
 * @pre
 *
 * @param new_pos position in mili seconds from the ref point below.
 this value will be nagative in case of jump backward, and positive in case of forward jump
 * @param ref_point in ABR streaming the possible values are:
 MS_REF_POINT_START - in live the, point the streaming start from (or the oldest point in the CDN history) and the new pos can be nagative or positive.
 In VOD the start of the asset and new pos can be only positive.
 MS_REF_POINT_END   - The live point or the end of teh asset in VOD (new pos shouold be positive)
 MS_REF_POINT_CURRENT - jump from the current position. Jump backward or forward are allowed (new pos can be nagative or positive accordingly)

 * @param position_nfy_func the callback function to call when action is done.
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::SetPosition(XI64			new_pos,
				MS_REF_POINT		ref_point,
				ABRSRC_POSITION_NFY_FUNC position_nfy_func)
{
    XDEBUG_DEFINE_FUNC_INFO("SetPosition");

    XI64  temp_position64;
    XLONG temp_position;

    if((m_abr_session_started == XTRUE) && (m_abr_session_created == XTRUE))
    {
	/* saving the set position info for later use */
	m_position_info.pos	= new_pos;
	m_position_info.ref_point	= ref_point;
	m_position_info.position_nfy_cb = position_nfy_func;

	PumpingFsm(E_PUMP_FSM_EVENT_SET_POSITION,
		   (PUMP_FSM_DATA*)NULL);
    }
    else
    {
	/* initial position can be refrenced either to END or START points only (CURRENt ref point is not relevant beforer starting the playback)*/
	MS_ASSERT((ref_point == MS_REF_POINT_END) || (ref_point == MS_REF_POINT_START))
	    /* here if SetPosition was called before the ABR data injection was started */
	    XDEBUG_WARN1_0("abr data delivery wasn't started yet, cashing the requested position (expected only in VOD/Download not in LIVE!)");

	/* cash the initial position info to be set in ABRlib in the SetUri call */
	m_initial_position_ref_point = ref_point;

	if(ref_point == MS_REF_POINT_END)
	{
	    /* in case of end point the position must be negative */
	    MS_ASSERT(XI64Negative(&new_pos)||XI64Equal0(&new_pos));
	    /* in case of end point the position must be negative,
	       so we'll convert it to poitive,. take only the low part and then conevrt back to negative */
	    XI64Mul(&temp_position64,
		    &new_pos,
		    &ms_minus_one64);

	    /* abr-lib support only 32 bits of position value */
	    MS_ASSERT(MSUTILS::XI64Hi(&temp_position64) == 0);

	    temp_position  = MSUTILS::XI64Low(&temp_position64);
	    temp_position = temp_position * (-1);

	    m_initial_position = temp_position;
	}
	else if(ref_point == MS_REF_POINT_START)
	{
	    m_initial_position = MSUTILS::XI64Low(&new_pos);
	    /*Setting a negative position to ABR - can happen in case of the restart-TV. Don't assert, just print a warning.*/
	    if(XI64Negative(&new_pos))
	    {
		XDEBUG_WARN1_1("Setting a negative position of = %ld. Possibly for restart-TV.", m_initial_position);
	    }
	}
	else
	{
	    /* commecnt for clock work*/
	    MS_ASSERT_ZERO("unexpected ref point for set position at beginning of streaming");
	}

	/* Clear edge of file flags upon SetPosition */
	XDEBUG_WARN1_0("Clearing edge of file flags");
	m_p_item->SetEofStatus(XFALSE, XFALSE);
	m_is_edge_of_content = XFALSE;
	m_is_end_of_file = XFALSE;

	/* calling back to the caller to report set position action is done */
	position_nfy_func(m_p_item,
			  new_pos,
			  MS_STATUS_OK);

    }

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandlePumpEventAbrStarted()

{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventAbrStarted");

    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	    XDEBUG_TRACE3_0("SetPosition operation is done");
	    if(m_pump_fsm_state == E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ)
	    {
		PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ);
	    }
	    else if(m_pump_fsm_state == E_PUMP_FSM_STATE_WAIT_SET_POSITION)
	    {
		PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
	    }
	    else
	    {
		/* commecnt for clock work*/
	    }

	    /* this is the last action in the SetPosition process,
	       ABR-lib notify us that streaming was srarted back after the jump, so we can report action is done */
	    NotifySetPositionDone();
            /* Cancelling the Timer as Streaming ready is called after Seek */

            m_stop_called_timer.Cancel();

	    break;
	case E_PUMP_FSM_STATE_IDLE:
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid pumping FSM state");
	    break;
    }
}
/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::HandlePumpEventAbrStopped()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventAbrStopped");


    int empty_buffer_dest = E_EMPTY_BUFFER_DEST_NO_DEST;

    /* decide which destination filter should get an empty buffers request */
    if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_NDS_ABR)
    {
	empty_buffer_dest = E_EMPTY_BUFFER_DEST_ONLY_ONE_DEST;
    }
    else if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
    {
	if(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_VIDEO)
	{
	    empty_buffer_dest = E_EMPTY_BUFFER_DEST_VIDEO;
	}

	if(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_AUDIO)
	{
	    empty_buffer_dest |= E_EMPTY_BUFFER_DEST_AUDIO;
	}

	if(m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_SUBTITLES)
	{
	    empty_buffer_dest |= E_EMPTY_BUFFER_DEST_SUBS;
	}
    }
    else
    {
	/* comment for clock work*/
    }


    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:

	    /*in smooth streaming, before setting the new position we stop the decoders also,
	      this is important so we'll not start the decoders immidiatly after the set position but only after we have first burst
	      (signaled by RenderData(Play) CB)*/
	    if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	    {
		m_rendering_started = XFALSE; /* signals not to send speed command to the dest filter when the set speed is done but
						 we should wait to first burst (renderData CB) */
		SendSetSpeedFilterCommand(0);
	    }

	    /* continue the SetPosition sequence  (process will continue from the EmptyBuffersDone callback) */

	    /* emptying the buffers (demux, decoders) before the jump,
	       as we have sagnificant data in the buffers despite the pacing,
	       becausde of the first burst */
	    m_empty_buffers_reason = E_EMPTY_BUFFERS_REASON_SET_POSITION;
	    SendEmptyBuffersRequest(empty_buffer_dest);

	    break;
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:

	    /* continue the transitoin sequence to trick modes (process will continue from the EmptyBuffersDone callback) */
	    m_empty_buffers_reason = E_EMPTY_BUFFERS_REASON_SPEED_TRANSITION;
	    /* emptying the buffers (demux, decoders) before strating the I frame data delivery,
	       as we have sagnificant data in the buffers despite the pacing,
	       becausde of the first burst */
	    SendEmptyBuffersRequest(empty_buffer_dest);
	    break;
	case E_PUMP_FSM_STATE_IDLE:
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid pumping FSM state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::SendEmptyBuffersRequest(int destination_bitmask)
{
    XDEBUG_DEFINE_FUNC_INFO("SendEmptyBuffersRequest");

    /* verify that some dest wes defined by the caller */
    MS_ASSERT(destination_bitmask != E_EMPTY_BUFFER_DEST_NO_DEST);

    /* set the m_empty_buffres_destinations_bitmask member so we know how many 'flush done callbacks' we're waiting for */
    m_empty_buffres_destinations_bitmask = destination_bitmask;

    /* if we have only one dest filter we should send it only to this dest,
       otherwise (e.g Smooth streaming) we have to check for every dest if flush is requested by the caller */
    if (destination_bitmask & E_EMPTY_BUFFER_DEST_ONLY_ONE_DEST)
    {
	XDEBUG_TRACE1_0("sending empty buffer request to regular destination");
	m_p_attached_dest->EmptyBuffers(this);
    }
    else
    {
	if (destination_bitmask & E_EMPTY_BUFFER_DEST_VIDEO)
	{
	    XDEBUG_TRACE1_0("sending empty buffer request to video destination");
	    m_p_video_dest->EmptyBuffers(this);
	}
	if (destination_bitmask & E_EMPTY_BUFFER_DEST_AUDIO)
	{
	    XDEBUG_TRACE1_0("sending empty buffer request to audio destination");
	    m_p_audio_dest->EmptyBuffers(this);
	}
	if (destination_bitmask & E_EMPTY_BUFFER_DEST_SUBS)
	{
	    XDEBUG_TRACE1_0("sending empty buffer request to subtitles destination");
	    m_p_subtitles_dest->EmptyBuffers(this);
	}
    }

    return;
}


/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::EmptyBuffersDone(
    _in_ MS_DEST_PUSH	*p_caller,
    _in_ MS_STATUS	 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersDone");

    ABR_CALL_REQUEST	abr_call_req;

    if(p_caller == m_p_attached_dest)
    {
	m_empty_buffres_destinations_bitmask  = ((~(unsigned)E_EMPTY_BUFFER_DEST_ONLY_ONE_DEST) &
						 (unsigned)(m_empty_buffres_destinations_bitmask));
	XDEBUG_TRACE1_0("got empty buffers done CB for regular destination");
    }
    else if(p_caller == m_p_video_dest)
    {
	m_empty_buffres_destinations_bitmask  = ((~(unsigned)E_EMPTY_BUFFER_DEST_VIDEO) &
						 (unsigned)(m_empty_buffres_destinations_bitmask));
	XDEBUG_TRACE1_0("got empty buffers done CB for video destination");
    }
    else if(p_caller == m_p_audio_dest)
    {
	m_empty_buffres_destinations_bitmask  = ((~(unsigned)E_EMPTY_BUFFER_DEST_AUDIO) &
						 (unsigned)(m_empty_buffres_destinations_bitmask));
	XDEBUG_TRACE1_0("got empty buffers done CB for audio destination");
    }
    else if(p_caller == m_p_subtitles_dest)
    {
	m_empty_buffres_destinations_bitmask  = ((~(unsigned)E_EMPTY_BUFFER_DEST_SUBS) &
						 (unsigned)(m_empty_buffres_destinations_bitmask));
	XDEBUG_TRACE1_0("got empty buffers done CB for subtitles destination");
    }
    else
    {
	/* commecnt for clock work*/
	MS_ASSERT_ZERO("got empty buffers doen CB from an unknown destination!!");
    }

    /* perform the action only after we got all of the expected flush callbacks */
    if(m_empty_buffres_destinations_bitmask == E_EMPTY_BUFFER_DEST_NO_DEST)
    {
	switch (m_empty_buffers_reason)
	{
	    case E_EMPTY_BUFFERS_REASON_SET_POSITION:
		XDEBUG_TRACE1_0("flush rate buffer done during position transition");

		abr_call_req.type		    = ABR_CALL_REQUEST_TYPE_SET_POSITION;
		abr_call_req.abr_session	    = m_abr_session;
		abr_call_req.is_part_of_job         = XFALSE;
		abr_call_req.is_notification_needed = XTRUE;
		abr_call_req.u.abr_position_info    = m_position_info;
		SendCommandToAbr(&abr_call_req);
		break;

	    case E_EMPTY_BUFFERS_REASON_SPEED_TRANSITION:
            XDEBUG_TRACE1_0("flush rate buffer done during speed transition");
            /* in case of transition to TM or from TM (flush buffers requiered),
               we're moving back to idle state to avoid race condition as ABRlib data delivery can start immidiatly after seting the speed */
            PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);

            switch(m_speed_info.transition_type)
            {
            case SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL:
            case SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE:
                MS_ASSERT_ZERO("no flush buffers expected in 1000-->0 or 0-->1000 transition");
                break;

            case SPEED_TRANSITION_TYPE_TM_TO_PAUSE:
                if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
                {
                    SendSetSpeedCommand(XTRUE, /* send the speed(0) command to the dest filter(s) */
                                        XFALSE /* no need to send the pause command to ABRlib as Stop already was sent as part of this transition*/);
                    /* as we're not sending the speed command to ABRlib, we're not waiting to notification from ABRlib,
                       so should raise the speed done event here */
                    PumpingFsm(E_PUMP_FSM_EVENT_SET_SPEED_DONE,
                               (PUMP_FSM_DATA*)NULL);
                }
                else
                {
                    SendSetSpeedCommand(XFALSE, /* no need to send command to the dest filter(s) as it will be sent from delivery mode changed callback */
                                        XTRUE /*to resume playback ABRlib need to be in pause mode, stop call wont set the same*/);
                }
                break;

            case SPEED_TRANSITION_TYPE_TM_TO_NORMAL:
                if((m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK) && (m_rendering_started == XFALSE))
                {
                    SendSetSpeedCommand(XFALSE /* don't send the speed(1000) command to the dest frilter, because we should wait to ABRlib to signal that first burst is done [RenderData(start) call]*/,
                                        XTRUE /* send the AbrResume command to Abrlib */);
                }
                else
                {
                    SendSetSpeedCommand(XTRUE /* send the speed(1000) command to the dest frilter  */,
                                        XTRUE /* send the AbrResume command to Abrlib */);
                }
                break;

            case SPEED_TRANSITION_TYPE_ANY_TO_TM:
                SendSetSpeedCommand(XTRUE /* send the speed(1000) command to the dest frilter */,
                                    XTRUE /* send the trick speed command to Abrlib */);
                break;

            case SPEED_TRANSITION_TYPE_NO_CHANGE:
                MS_ASSERT_ZERO("speed transition is not expected for "
                               "SPEED_TRANSITION_TYPE_NO_CHANGE");
                break;

            case SPEED_TRANSITION_TYPE_INVALID:
            case SPEED_TRANSITION_TYPE_LAST:
                MS_ASSERT_ZERO("invalid speed transition type");
                break;
            }

            break;

	    case E_EMPTY_BUFFERS_REASON_BETWEEN_IFRAMES:

		XDEBUG_TRACE1_0("flush rate buffer done after iframe, free ABR render sem");
		/* free the abr rendering semaphore to signal ABR that the rendering of the pushed
		   iframe is done */
		ReleaseAbrRenderDataSemaphoreIfNeeded();

		switch(m_pump_fsm_state)
		{
		    case E_PUMP_FSM_STATE_STEPPING_IFRAME:
			PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE); /* done with this Iframe cycle
								      move to idle */
			break;

		    case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
			/* stay in the same state  */
			if(m_is_pending_set_position_req == XTRUE)
			{
			    /* mark this pending request as done, and start perform the
			       SetPosition operation*/
			    m_is_pending_set_position_req = XFALSE;
			    /* starting the SetPosition process which includes:
			       1) Clear Edge of File flags
			       2) stop ABR data delivery
			       3) flush decoders buffres
			       4) performing the ABRSeek operation
			       5) wait to StreamingReady Callback to start back the ABR data delivery
			    */

			    /* Clear edge of file flags upon SetPosition */
			    XDEBUG_WARN1_0("Clearing edge of file flags");
			    m_p_item->SetEofStatus(XFALSE, XFALSE);
			    m_is_edge_of_content = XFALSE;
			    m_is_end_of_file = XFALSE;

			    StopAbr(XFALSE, /* not part of job*/
				    XTRUE, /*notification is needed*/
				    XFALSE, /* stop track underflows */
				    MS_ABR_STOP_MODE_STOP_DELIVERY);
			}
			else
			{
			    MS_ASSERT_ZERO("Flush done between iframes event not expected in WAIT_SET_POSITION if there is no pending speed command");
			}
			break;

		    case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
			/* stay in the same state */
			if(m_is_pending_set_speed_req == XTRUE)
			{
			    XDEBUG_TRACE1_0("starting a pended speeed transition");
			    /* mark this pending request as done, and start perform the SetSpeed transition */
			    m_is_pending_set_speed_req = XFALSE;
			    StartSpeedTransition();
			}
			else
			{
			    MS_ASSERT_ZERO("Flush done between iframes event not expected in speed transitop state if there is no pending speed command");
			}
			break;

		    case E_PUMP_FSM_STATE_IDLE:
		    case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
		    case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
		    case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
		    case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
			MS_ASSERT_ZERO("flush done between iframes in unexpected state")
			    break;
		    case E_PUMP_FSM_STATE_INVALID:
		    case E_PUMP_FSM_STATE_LAST:
			MS_ASSERT_ZERO("invalid state state")
			    break;
		}

		break;

	    case E_EMPTY_BUFFERS_REASON_INVALID:
	    case E_EMPTY_BUFFERS_REASON_LAST:
		MS_ASSERT_ZERO("invalid empty buffer reason");
		break;
	}

	/* clean the empty_buffer_reason to be used by a new action */
	m_empty_buffers_reason = E_EMPTY_BUFFERS_REASON_INVALID;
    }
}


/*---------------------------------------------------------------------------*/
/**
 * @brief Notfying the client that SetPosition action is done
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::NotifySetPositionDone()
{
    XDEBUG_DEFINE_FUNC_INFO("NotifySetPositionDone");

    ITEM_EVENT item_event;

    if(m_position_info.position_nfy_cb)
    {
	/* calling back to the caller to report set position action is done */
	m_position_info.position_nfy_cb(m_p_item,
					m_position_info.actual_position,
					MS_STATUS_OK);
    }
    else
    {
	XDEBUG_WARN1_0("position callback function is null, can't report action done to the client!!");
    }

    /* raising BOF or EOF if user tried to jump out of the asset, or CDN window bounderies */
    switch(m_position_info.abr_seek_boundery_clipping)
    {
	case  ABR_SEEK_NOT_CLIPPED:
	    /* The seek request was not clipped to an asset boundary or CDN storage window,
	       this is the normal case do nothing */
	    break;
	case ABR_SEEK_CLIPPED_START:
	    /** The seek request was clipped to the start of the asset or CDN storage window,
		we should raise BOF event
		This BOF event is just to signal the high level about the jump clipping (so proper OSD can be shown),
		but it's not a real EOF, so we're not marking the BOF flags in this filter and in Item*/
	    XDEBUG_TRACE1_0("requested to jump out of the CDN window-ABR_SEEK_CLIPPED_START, raise BOF");
	    item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
	    item_event.u.edge_reached.is_end_of_file =
		XFALSE;
	    m_p_item->RaiseEvent(&item_event);
	    break;
	case ABR_SEEK_CLIPPED_END:
	    /** The seek request was clipped to the end of the asset or CDN storage window,
		we should raise EOF event.
		This EOF event is just to signal the high level about the jump clipping, but it's not a real EOF,
		so we're not marking the EOF flags in this filter and in Item*/
	    XDEBUG_TRACE1_0("requested to jump out of the CDN window-ABR_SEEK_CLIPPED_END, raise EOF");
	    item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
	    item_event.u.edge_reached.is_end_of_file =
		XTRUE;
	    m_p_item->RaiseEvent(&item_event);
	    break;
    }

    return;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief getting the position from ABR-lib. The positioin is relative to live point.
 * @pre
 *
 * @param position_nfy_func callaback to pass the position back to the client
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::GetPosition(ABRSRC_POSITION_NFY_FUNC position_nfy_func)
{

    XDEBUG_DEFINE_FUNC_INFO("GetPosition");

    if((m_abr_session_started == XTRUE) && (m_abr_session_created == XTRUE))
    {
	ABR_CALL_REQUEST	abr_call_req;

	abr_call_req.type		    = ABR_CALL_REQUEST_TYPE_GET_POSITION;
	abr_call_req.abr_session	    = m_abr_session;
	abr_call_req.is_part_of_job         = XFALSE;
	abr_call_req.is_notification_needed = XTRUE;
	abr_call_req.u.abr_position_info.ref_point = MS_REF_POINT_INVALID;
	abr_call_req.u.abr_position_info.position_nfy_cb = position_nfy_func;
	SendCommandToAbr(&abr_call_req);
    }
    else
    {
	/* here if GetPosition was called before the ABR data injection was started */
	XDEBUG_WARN1_0("abr data delivery wasn't started yet, we're not calling ABR get position this time" );

	/* calling back to the caller to report GetPosition action is done (pos=0)*/
	position_nfy_func(m_p_item,
			  ms_zero64,
			  MS_STATUS_OK);
    }

    return;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief Same as GetPosition above except for an additional parameter in input for reference point.
 */
void ABRSRC_ASYNC_FILTER::GetPosition(ABRSRC_POSITION_NFY_FUNC position_nfy_func, MS_REF_POINT ref_point)
{

    XDEBUG_DEFINE_FUNC_INFO("GetPosition");

    if((m_abr_session_started == XTRUE) && (m_abr_session_created == XTRUE))
    {
	ABR_CALL_REQUEST	abr_call_req;

	abr_call_req.type		    = ABR_CALL_REQUEST_TYPE_GET_POSITION;
	abr_call_req.abr_session	    = m_abr_session;
	abr_call_req.is_part_of_job         = XFALSE;
	abr_call_req.is_notification_needed = XTRUE;
	abr_call_req.u.abr_position_info.position_nfy_cb = position_nfy_func;
	abr_call_req.u.abr_position_info.ref_point = ref_point;
	SendCommandToAbr(&abr_call_req);
    }
    else
    {
	/* here if GetPosition was called before the ABR data injection was started */
	XDEBUG_WARN1_0("abr data delivery wasn't started yet, we're not calling ABR get position this time" );

	/* calling back to the caller to report GetPosition action is done (pos=0)*/
	position_nfy_func(m_p_item,
			  ms_zero64,
			  MS_STATUS_OK);
    }

    return;
}

void ABRSRC_ASYNC_FILTER::GetAssetDuration(XULONG *p_abr_asset_duration)
{
    XDEBUG_DEFINE_FUNC_INFO("GetAssetDuration");

    /* verifying the asset duration was already populated by the ABRlib CB */
    MS_ASSERT(m_asset_info.asset_duration_ms != -1);

    *p_abr_asset_duration = (XULONG)m_asset_info.asset_duration_ms;

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::RaiseSignalLockedEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("RaiseSignalLockedEvent");

    ITEM_EVENT          item_event;

    XDEBUG_TRACE3_0("Raising signal locked event to MS client");
    memset(&item_event,0,sizeof(item_event));

    /* send notification to the user via item */
    item_event.type = E_ITEM_EVENT_TYPE_SIGNAL_LOCKED;

    m_p_item->RaiseEvent(&item_event);

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::RaiseSignalUnlockedEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("RaiseSignalUnlockedEvent");

    ITEM_EVENT          item_event;

    XDEBUG_TRACE3_0("Raising signal unlocked event to MS client");

    memset(&item_event,0,sizeof(item_event));

    /* send notification to the user via item */
    item_event.type = E_ITEM_EVENT_TYPE_SIGNAL_UNLOCKED;
    item_event.u.signal_unlocked.ms_status = m_latest_missed_chunk_status;

    m_p_item->RaiseEvent(&item_event);

    return;
}

/*---------------------------------------------------------------------------*/
XBOOL ABRSRC_ASYNC_FILTER::IsUnderflowCondition()
{
    if (m_is_tracking_underflow &&
	!m_is_edge_of_content)
	/*If we have raised EOF and ABR gets dest finished consuming data
	  dont raise underflow*/
    {
	return XTRUE;
    }
    return XFALSE;
}
/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::EventManagerCallbackDispatcher(EVENTMGR_NFY_DATA nfy_data)

/*!<
  \Description: copying the data from ABR to the MS buffer,
  if there is no active read or not enough room in the read request we'll wait to the next read
  \Parameters:
  \- p_this : Pointer to our object
  \- p_abr_data: Pointer to the data struct received from the ABR
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EventManagerCallbackDispatcher");

    NFY_ABR_REQUEST	*p_req	= NULL;
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    ABR_CREATE_SESSION_INFO abr_create_session_info;
    enum ABR_DOWNLOAD_SESSION_TYPE session_type = INVALID_SESSION;
    memset(&abr_create_session_info,0,sizeof(ABR_CREATE_SESSION_INFO));

    PUMP_FSM_DATA	 pump_fsm_data;
    ITEM_EVENT           item_event;
    int                  i;
    uint32_t             j;
    int stream_id_to_process = 0;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(NFY_ABR_REQUEST));

    p_req = (NFY_ABR_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;

    switch (p_req->type)
    {
	case NFY_ABR_TYPE_DATA_DELIVERY:
	    XDEBUG_TRACE3_0("NFY_ABR_TYPE_DATA_DELIVERY");
#ifdef ALTERNATE_AUDIO_SUPPORT
		/* searchforthis TODO TBD FIXME .. this if condition should not execute for hlsv3 content.
		 either differentiate on the basis of data delivery or on the basis of
		 number of alternate audio components */
	    if (p_abrsrc->m_audio_stream_id == p_req->u.abr_delivery_data.u.pes_info.stream_id)
	    {
		XDEBUG_TRACE1_0("request EStoTS");

		p_abrsrc->HandleMakeESToTSEvent(&p_req->u.abr_delivery_data);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("Deliver TS data");

		pump_fsm_data.u.p_abr_delivery_data = &p_req->u.abr_delivery_data;
		p_abrsrc->PumpingFsm(E_PUMP_FSM_EVENT_ABR_DATA_DELIVERY,
				     &pump_fsm_data);
	    }
	    break;
	case NFY_ABR_RESPONSE_TS_READY:
	    XDEBUG_TRACE1_0("TS preparation done");
#endif /* ALTERNATE_AUDIO_SUPPORT */
	    pump_fsm_data.u.p_abr_delivery_data = &p_req->u.abr_delivery_data;
	    p_abrsrc->PumpingFsm(E_PUMP_FSM_EVENT_ABR_DATA_DELIVERY,
				 &pump_fsm_data);
	    break;
	case NFY_ABR_TYPE_RENDER_DATA:
	    pump_fsm_data.u.p_abr_render_data = &p_req->u.abr_render_data;

	    p_abrsrc->PumpingFsm(E_PUMP_FSM_EVENT_RENDER_DATA,
				 &pump_fsm_data);
	    break;
	case NFY_ABR_STREAMING_READY:
	    /* when buffering starts
	       in the begining of the streaming, after chunk loss or After jump,
	       we have to raise the signal locked event (like in tuner in regular live) currently used only by the Evolution MW.
	       there are cases (in stop mode) that ABRlib will call to StreamingReady only to signal that ECM is being updated and should be raised up,
	       in this case we'll not raise the signal locked event */
	    if  (p_req->u.ms_chunk_info.is_followoing_ecm_change == XFALSE)
	    {
		p_abrsrc->RaiseSignalLockedEvent();
	    }
	    /* like in start of chunk we want to raise the PMT (if there was an update) and ECM up */
	    p_abrsrc->HandleStreamingReadyABREvent(&p_req->u.ms_chunk_info);
	    break;
	case NFY_ABR_DELIVERY_MODE_CHANGED:
	    p_abrsrc->HandleDeliveryModeChangedABREvent(&p_req->u.abr_delivery_mode);
	    break;
	case NFY_ABR_FIRST_CHUNK_IS_LOSS:
	    p_abrsrc->HandleFirstChunkIsLossABREvent();
	    break;
	case NFY_ABR_START_CHUNK:
	    p_abrsrc->HandleStartChunkABREvent(&p_req->u.ms_chunk_info);
	    break;
	case NFY_ABR_START_OF_CONTENT:
	    p_abrsrc->HandleStartOfContentABREvent();
	    break;
	case  NFY_ABR_END_CHUNK:
	    p_abrsrc->HandleEndChunkABREvent();
	    break;
	case NFY_ABR_STATUS_CATCHER:
	    p_abrsrc->HandleStatusCatcherABREvent(p_req->u.abr_status_catcher_code);
	    break;
	case NFY_ABR_GET_PTS:
	    p_abrsrc->HandleGetPTSRequest();
	    break;
	case NFY_ABR_TYPE_ASYNC_CREATE_HTTP_SESSION:
	    abr_create_session_info.maximum_memory_pool_size = p_req->u.maximum_memory_pool_size;
	    abr_create_session_info.session_type = p_req->session_type;
	    p_abrsrc->CreateHttpAsyncSession(abr_create_session_info);
	    break;
	case NFY_ABR_TYPE_ASYNC_ISSUE_HTTP_REQUEST:
	    session_type = p_req->session_type;
		/* m_is_downloading_pointer_file is only used to see if data should be
		   written to the dump file or not. */
#ifdef DUMP_I_FRAME_DATA_FLM
		p_abrsrc->m_is_downloading_pointer_file = p_req->u.issue_http_request_info.is_pointer_file ;
#endif
		p_abrsrc->m_abr_downloaded_entries[session_type].is_request_active = true;
	    p_abrsrc->m_abr_downloaded_entries[session_type].abr_downloader->IssueHttpRequest(&p_req->u.issue_http_request_info);
	    break;
	case NFY_ABR_TYPE_ASYNC_FREE_OBJECT_DATA:
	    session_type = p_req->session_type;
	    p_abrsrc->m_abr_downloaded_entries[session_type].abr_downloader->FreeObjectData(&p_req->u.free_object_data_info);
	    break;
	case NFY_ABR_TYPE_ASYNC_CANCEL_HTTP_TRANSFER:
	    session_type = p_req->session_type;
	    p_abrsrc->m_abr_downloaded_entries[session_type].abr_downloader->CancelHttpRequest();
	    break;
	case NFY_ABR_TYPE_ASYNC_UPDATE_DATA_RECEIVED:
	    session_type = p_req->session_type;
	    p_abrsrc->m_abr_downloaded_entries[session_type].abr_downloader->UpdateDataReceived();
	    break;
	case NFY_ABR_RESPONSE_RECEIVED_DONE:
        session_type = p_req->session_type;
        /* 0 in response received done means that download has to be cancelled - acc ABR async HTTP API*/
        if (p_req->u.target_amount  != 0)
        {
            p_abrsrc->m_abr_downloaded_entries[session_type].abr_downloader->StartDataDownload(p_req->u.target_amount);
        }
        else
        {
            XDEBUG_ERR1_0("ABR cancelled transfer after getting response. Calling cancel!!");
            p_abrsrc->m_abr_downloaded_entries[session_type].abr_downloader->CancelHttpRequest();
        }
        break;
	case NFY_ABR_CHUNK_LOSS:
	    p_abrsrc->HandleChunklossABREvent();
	    break;
	case NFY_ABR_POSITION_EXPIRED:
	    p_abrsrc->HandlePositionExpiredABREvent();
	    break;
	case NFY_ABR_REFRESH_SUB_CHANNELS_LIST:
	    p_abrsrc->HandleRefreshSubChannelsList(&p_req->u.sub_channels);
	    break;
	case NFY_ABR_SUB_CHANNELS_LIST:
	    /* after getting the msg, in the event manager thread we can update this object members */
	    p_abrsrc->m_sub_channels_info.num_components = p_req->u.sub_channels.actual_num;

	    MS_ASSERT(p_abrsrc->m_sub_channels_info.num_components < MAX_ABR_SUB_CHANNELS);
		/* TODO: fix the print here, deselected channels are also printed? */
	    for(i=0;i<p_abrsrc->m_sub_channels_info.num_components;i++)
	    {
		p_abrsrc->m_sub_channels_info.bitrate_resolution[i].bitrate = p_req->u.sub_channels.list[i];
		XDEBUG_WARN1_1("got a message from ABR to refresh subchannels, and kept bitrate=%d ", p_abrsrc->m_sub_channels_info.bitrate_resolution[i].bitrate);
	    }
	    p_abrsrc->RaiseStreamComponentsItemEventIfNeeded();
	    break;
	case NFY_ABR_UPDATE_ASSET_INFO:
		/* if the asset information has not changed then don't raise the event to item.
		   This check is required because ABR lib may pass asset information to MS twice:
		   Once in "start of asset download" callback and once in "asset details change" callback
		   This is happening in case of the sync HTTP API implementation  */
		if ((p_abrsrc->m_asset_info.asset_type != p_req->u.asset_info.asset_type) ||
			(p_abrsrc->m_asset_info.asset_duration_ms != p_req->u.asset_info.asset_duration_ms) ||
			(p_abrsrc->m_asset_info.is_tm_available != p_req->u.asset_info.is_tm_available))
		{
			/* copy the changed struct */
			p_abrsrc->m_asset_info = p_req->u.asset_info;
			/* raise event to item */
			item_event.u.abr_asset_info.asset_type =  p_abrsrc->m_asset_info.asset_type;
			item_event.u.abr_asset_info.asset_duration_ms = p_abrsrc->m_asset_info.asset_duration_ms;
			item_event.u.abr_asset_info.is_tm_available = p_abrsrc->m_asset_info.is_tm_available;
			item_event.type	= E_ITEM_EVENT_TYPE_ABR_ASSET_INFO;
			p_abrsrc->m_p_item->RaiseEvent(&item_event);
		}
		else
		{
			XDEBUG_WARN1_0("got asset information struct from ABR lib, ignoring as information has not changed");
		}
	    break;
	case NFY_ABR_REFRESH_STREAMS:
	    p_abrsrc->HandleRefreshStreamAbrEvent(p_req->u.non_ts_info.p_stream_details,
						  p_req->u.non_ts_info.num_components);
	    break;
	case NFY_ABR_DIAGNOSTIC_EVENT:

	    /* raising the diagnostic event to the high level */
	    item_event.type					 = E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC;
	    item_event.u.abr_diagnostic.buffer_level_in_bytes    = p_req->u.abr_diagnostic_info._bufferLevelBytes;
	    item_event.u.abr_diagnostic.buffer_duration_in_milli = p_req->u.abr_diagnostic_info._bufferDuration;
	    item_event.u.abr_diagnostic.observed_bitrate	 = p_req->u.abr_diagnostic_info._observedBitrate;
	    item_event.u.abr_diagnostic.downloaded_chunk_no      = p_req->u.abr_diagnostic_info._downloadedChunkNo;
	    item_event.u.abr_diagnostic.decoded_chunk_no	 = p_req->u.abr_diagnostic_info._decoderChunkNo;
	    item_event.u.abr_diagnostic.downloaded_chunk_size    = p_req->u.abr_diagnostic_info._downloadedChunkSize;
	    item_event.u.abr_diagnostic.decoded_chunk_size	 = p_req->u.abr_diagnostic_info._decoderChunkSize;
	    item_event.u.abr_diagnostic.downloaded_chunk_bitrate = p_req->u.abr_diagnostic_info._downloadedChunkBitrate;
	    item_event.u.abr_diagnostic.decoded_chunk_bitrate    = p_req->u.abr_diagnostic_info._decoderChunkBitrate;
	    item_event.u.abr_diagnostic.num_sub_channels	 = p_abrsrc->m_sub_channels_info.num_components;
	    for (j=0; j < item_event.u.abr_diagnostic.num_sub_channels; ++j)
	    {
		item_event.u.abr_diagnostic.p_sub_chunnel_list[j]	 = p_abrsrc->m_sub_channels_info.bitrate_resolution[j].bitrate;
	    }
	    p_abrsrc->m_p_item->RaiseEvent(&item_event);
	    break;
	case NFY_ABR_END_OF_CONTENT:
	    p_abrsrc->HandleEndOfContentABREvent();
	    break;

	case NFY_ABR_CREATE_SESSION_DONE:
	    p_abrsrc->m_abr_session = p_req->u.abr_session;
	    XDEBUG_TRACE1_1("p_abrsrc->m_abr_session=%x", p_abrsrc->m_abr_session);

	    if(p_req->is_part_of_job == XTRUE)
	    {
		/* should reach here only when the AbrCreateSession was called from the
		   MS_JOB_ID_OPEN_ABR_SESSION job */
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_OPEN_ABR_SESSION,
		    MS_STATUS_OK);
	    }
	    break;
	case NFY_ABR_SET_URI_DONE:
	    if(p_req->is_part_of_job == XTRUE)
	    {
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_SET_ABR_URI,
		    MS_STATUS_OK);
	    }
	    break;
	case NFY_ABR_START_SESSION_DONE:
	    if(p_req->is_part_of_job == XTRUE)
	    {
		p_abrsrc->m_abr_session_started = XTRUE;
		/* should reach here only when the AbrStart was called from the
		   MS_JOB_ID_START_ABR_SESSION job */
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_START_ABR_SESSION,
		    MS_STATUS_OK);
	    }
	    else
	    {
		p_abrsrc->PumpingFsm(E_PUMP_FSM_EVENT_ABR_STARTED,
				     (PUMP_FSM_DATA*)NULL);
	    }
	    break;

	case NFY_ABR_SET_SPEED_DONE:
	    if(p_req->is_part_of_job == XTRUE)
	    {
		/* should reach here only when the initial set speed was pending, called from the
		   MS_JOB_ID_SET_INITIAL_PENDING_SPEED job */
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_SET_INITIAL_PENDING_SPEED,
		    MS_STATUS_OK);
	    }
	    else
	    {
		p_abrsrc->PumpingFsm(E_PUMP_FSM_EVENT_SET_SPEED_DONE,
				     (PUMP_FSM_DATA*)NULL);
	    }
	    break;

	case NFY_ABR_SET_POSITION_DONE:
	    /* we're not yet reporting done to the high level, as we need to wait for StreamingReady CB from ABR-lib */
            if(!(p_abrsrc->m_cancel_in_progress_during_seek))
            {
	        /* updating our position info member with the new actuial position */
	        p_abrsrc->m_position_info.actual_position = p_req->u.abr_position_info.actual_position;
	        p_abrsrc->m_position_info.abr_seek_boundery_clipping = p_req->u.abr_position_info.abr_seek_boundery_clipping;
	        if(p_abrsrc->m_p_item->GetXconType() == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
	        {
#ifdef ABR_FUSION_TYPE
		    /* in VOD we should inform verifier as soon as possible about the new position  from BOF,
		       in order to be able to prerpare the ECM ahead based onm the OECM file it has*/
		    item_event.type = E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE;
		    item_event.u.abr_early_position_notice.position = p_req->u.abr_position_info.actual_position;
                    p_abrsrc->m_p_item->RaiseEvent(&item_event);
#endif
		    if((p_req->u.abr_position_info.abr_seek_boundery_clipping == ABR_SEEK_CLIPPED_END))
		    {
		        /* in case of jumping after the EOF in VOD asset, we shouldn't wait to Streaming ready CB as we'll not get it (no more data to buffer),
		           so we must report SetPosition done and EOF by the NotifySetPositionDone call*/

		        XDEBUG_TRACE1_0("got ABR_SEEK_CLIPPED_END during VOD asset SetPosition operation is done");

		        p_abrsrc->PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
		        p_abrsrc->NotifySetPositionDone();
                        if (p_abrsrc->m_stop_called_timer.IsSet() == XTRUE) {
                            p_abrsrc->m_stop_called_timer.Cancel();
                        }
		    }
	        }
            }
            else {
                XDEBUG_TRACE1_0("Not Calling Set Position Done Since Stop is triggered and Streaming Ready is Not Expected !!!");
            }
	    break;

	case NFY_ABR_GET_POSITION_DONE:
	    XDEBUG_TRACE3_2("GetPosition is done, position is: (%ld, %lu)",
			    MSUTILS::XI64Hi(&p_req->u.abr_position_info.actual_position),
			    MSUTILS::XI64Low(&p_req->u.abr_position_info.actual_position));

	    if(p_req->u.abr_position_info.position_nfy_cb)
	    {
		/* calling back to the caller to report set position action is done */
		p_req->u.abr_position_info.position_nfy_cb(p_abrsrc->m_p_item,
							   p_req->u.abr_position_info.actual_position,
							   MS_STATUS_OK);
	    }
	    else
	    {

		XDEBUG_WARN1_0("position callback function is null");
	    }
	    break;
	case NFY_ABR_STOP_SESSION_DONE:
	    if(p_req->is_part_of_job == XTRUE)
	    {
		/* should reach here only when the AbrStop was called from the
		   MS_JOB_ID_START_ABR_SESSION undo job */
		XDEBUG_TRACE1_0("caling JobUndone for MS_JOB_ID_START_ABR_SESSION");
		p_abrsrc->m_p_item->JobUndone((uint32_t)MS_JOB_ID_START_ABR_SESSION);
	    }
	    else
	    {
		p_abrsrc->PumpingFsm(E_PUMP_FSM_EVENT_ABR_STOPPED,
				     (PUMP_FSM_DATA*)NULL);
	    }
	    break;
	case NFY_ABR_DESTROY_SESSION_DONE:
	    if(p_req->is_part_of_job == XTRUE)
	    {
		/* if buffering is enabled we'll report job undone only after the network object is closed*/
		if(p_abrsrc->m_is_buffering_enabled == XFALSE)
		{
		    /* reporting open session undone here when the destrpy session process in the ABR worker thread is done */
		    XDEBUG_TRACE1_0("caling JobUndone for MS_JOB_ID_OPEN_ABR_SESSION");
		    p_abrsrc->m_p_item->JobUndone((uint32_t)MS_JOB_ID_OPEN_ABR_SESSION);
		}
	    }
	    break;

	case NFY_ABR_PRE_PROCESS_CHUNK:

#ifdef ALTERNATE_AUDIO_SUPPORT
        /*Checking stream id not equal to 0 for audio stream,this is based on assumption video stream id will be always 0 from ABRlib*/
        stream_id_to_process =  (p_req->u.abr_pre_process_info.stream_id != 0)?
            p_abrsrc->m_abr_preprocess_info[AUDIO_SESSION].streamId : p_abrsrc->m_abr_preprocess_info[VIDEO_SESSION].streamId;
#else
        stream_id_to_process = p_abrsrc->m_abr_preprocess_info[VIDEO_SESSION].streamId;
#endif /* ALTERNATE_AUDIO_SUPPORT */

#ifdef ABR_INTERNAL_DRM_HANDLING /* This is for VGDRM E2E encryption without key ID  */
        p_abrsrc->HandlePreProcessChunk(
            p_req->u.abr_pre_process_info.p_buffer_source,
            p_req->u.abr_pre_process_info.data_length,
            p_req->u.abr_pre_process_info.polarity,
            p_req->u.abr_pre_process_info.p_iv_buf,
            p_req->u.abr_pre_process_info.iv_length,
            p_req->u.abr_pre_process_info.sectionInfoFlag,
            stream_id_to_process);

#else /* !ABR_INTERNAL_DRM_HANDLING */
        p_abrsrc->HandleLicenseInfoByType(
            p_req->u.abr_pre_process_info.p_buffer_source,
            p_req->u.abr_pre_process_info.data_length,
            p_req->u.abr_pre_process_info.p_drm_metadata_entries,
            p_req->u.abr_pre_process_info.p_drm_metadata_lentgh_array,
            p_req->u.abr_pre_process_info.drm_metadata_entries_count,
            p_req->u.abr_pre_process_info.p_iv_buf,
            p_req->u.abr_pre_process_info.iv_length,
            p_req->u.abr_pre_process_info.sectionInfoFlag,
            p_req->u.abr_pre_process_info.p_key_uri,
            p_req->u.abr_pre_process_info.key_uri_len,
            stream_id_to_process);
#endif /* ABR_INTERNAL_DRM_HANDLING */
	    break;
	case NFY_ABR_STOP_ASYNC_DONE:
	    p_abrsrc->HandleStopAsynchronousDone();
	    break;
    }
}

/*---------------------------------------------------------------------------*/
/**
 * @brief
 * @pre
 *
 * @param nfy_data
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABRSRC_ASYNC_FILTER::ABRThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRThreadPoolCallback");


    ABR_CALL_REQUEST	*p_req;
    NFY_ABR_REQUEST      switch_to_event_mgr_req;
    ABRSRC_ASYNC_FILTER	*p_abrsrc;
    ABR_SESSION	 abr_session;
    ABR_POSITION_TYPE	 abr_pos_mode = ABR_POSITION_START_POINT;
    ABR_SEEK_BOUNDARY_CLIPPING abr_seek_boundery_clipping;
    XLONG                new_pos = 0;
    XLONG                actual_new_pos = 0;
    XI64                 actual_pos64;
    XBOOL		sign_invert = XFALSE;
    ABR_SET_TRICK_SPEED_RESULT set_trick_speed_result;

    p_req    = (ABR_CALL_REQUEST*)nfy_data.nfy_requested_data.p_arg;
    p_abrsrc = (ABRSRC_ASYNC_FILTER*)nfy_data.nfy_requested_data.p_user_data;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
	      sizeof(ABR_CALL_REQUEST));

    MS_ASSERT((p_req->type >= ABR_CALL_REQUEST_TYPE_INVALID) &&
	      (p_req->type <= ABR_CALL_REQUEST_TYPE_LAST));

    switch(p_req->type)
    {
	case ABR_CALL_REQUEST_TYPE_CREATE_SESSION:

	    /* set a function in this filter to print the debug of the ABR code,
	       we're setting it before the createSession call in order to have logs from ABR during the session creation also
	       (loger CB is static so no problem with that)*/
	    AbrSetLogger(p_req->u.abr_sesion_info.abr_logger);

	    AbrSetHttpApiType(ABR_HTTP_ASYNC_TYPE);

	    XDEBUG_TRACE1_1("userData set abr_session_config is %x", p_req->u.abr_sesion_info.abr_session_config._userData);

	    /* creating the ABR session */
	    abr_session = AbrCreateSession(p_req->u.abr_sesion_info.callbacks,
					   p_req->u.abr_sesion_info.abr_session_config);

	    /* passing this object to ABR to store as a user data */
	    AbrSetUserData(abr_session,
			   p_req->u.abr_sesion_info.abr_session_config._userData);

	    /* preparing the notification back to the event mgr, to be used if needed */
	    switch_to_event_mgr_req.type	   = NFY_ABR_CREATE_SESSION_DONE;
	    switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
	    switch_to_event_mgr_req.u.abr_session  = abr_session;
	    break;

	case ABR_CALL_REQUEST_TYPE_SET_URI:
	    XDEBUG_TRACE1_3("calling ABR set uri on the ABR worker thread, p_url=%s, init_position=%lu, seek_mode=%d",
			    p_req->u.abr_tuning_info.p_url,
			    p_req->u.abr_tuning_info.abr_init_position,
			    p_req->u.abr_tuning_info.abr_seek_mode);

	    AbrSetSourceURI(p_req->abr_session,
			    p_req->u.abr_tuning_info.p_url,
			    p_req->u.abr_tuning_info.abr_init_position,
			    p_req->u.abr_tuning_info.abr_seek_mode);

	    switch_to_event_mgr_req.type = NFY_ABR_SET_URI_DONE;
	    switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
	    break;

	case ABR_CALL_REQUEST_TYPE_START_SESSION:
	    XDEBUG_TRACE1_0("calling ABR start session on the ABR worker thread");
	    AbrStart(p_req->abr_session);

	    /* preparing the notification back to the event mgr, to be used if needed */
	    switch_to_event_mgr_req.type	   = NFY_ABR_START_SESSION_DONE;
	    switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
	    break;

	case ABR_CALL_REQUEST_TYPE_SET_SPEED:
	    switch(p_req->u.abr_speed_info.type)
	    {
		case ABR_SPEED_COMMAND_TYPE_PAUSE:
		    XDEBUG_TRACE1_0("calling ABR pause on the ABR worker thread");
		    AbrPause(p_req->abr_session);
		    break;
		case ABR_SPEED_COMMAND_TYPE_RESUME:
		    XDEBUG_TRACE1_0("calling ABR resume on the ABR worker thread");
		    AbrResume(p_req->abr_session);
		    break;
		case ABR_SPEED_COMMAND_TYPE_TRICK_MODES:
		    XDEBUG_TRACE1_0("calling AbrSetTrickSpeed on the ABR worker thread");
		    set_trick_speed_result = AbrSetTrickSpeed(p_req->abr_session,
							      ABR_TRICK_MODE_TYPE_IFRAME, /* curently only I-TM is supported (rather than smooth TM) */
							      p_req->u.abr_speed_info.speed);
		    MS_ASSERT(set_trick_speed_result == ABR_SET_TRICK_SPEED_OK);
		    break;
		case ABR_SPEED_COMMAND_TYPE_INVALID:
		case ABR_SPEED_COMMAND_TYPE_LAST:
		    MS_ASSERT_ZERO("invalid ABR set speed command");
		    break;
	    }

	    switch_to_event_mgr_req.type	    = NFY_ABR_SET_SPEED_DONE;
	    switch_to_event_mgr_req.is_part_of_job  = p_req->is_part_of_job;
	    switch_to_event_mgr_req.u.speed_done_cb = p_req->u.abr_speed_info.speed_cb_func;
	    break;

	case ABR_CALL_REQUEST_TYPE_SET_POSITION:
	    switch (p_req->u.abr_position_info.ref_point)
	    {
		case MS_REF_POINT_START:
		    XDEBUG_TRACE1_0("abr_pos_mode=ABR_POSITION_REVIEW_BUFFER_START");
		    abr_pos_mode = ABR_POSITION_REVIEW_BUFFER_START;
		    break;
		case MS_REF_POINT_END:
		    XDEBUG_TRACE1_0("abr_pos_mode=ABR_POSITION_END_POINT");
		    abr_pos_mode = ABR_POSITION_END_POINT;
		    break;
		case MS_REF_POINT_CURRENT_INJECTION:
		case MS_REF_POINT_CURRENT:
		    XDEBUG_TRACE1_0("abr_pos_mode=ABR_POSITION_RELATIVE");
		    abr_pos_mode = ABR_POSITION_RELATIVE;
		    break;
		case MS_REF_POINT_INVALID:
		case MS_REF_POINT_LAST:
		    MS_ASSERT_ZERO("invalid ref point!!");
		    break;
	    }

	    if (XI64Negative(&p_req->u.abr_position_info.pos))
	    {
		/* if it's negative just convert it back to positive and take the low partand make it back negative... */
		XI64Mul(&p_req->u.abr_position_info.pos,
			&p_req->u.abr_position_info.pos,
			&ms_minus_one64);

		/* abr-lib support only 32 bits of position value */
		MS_ASSERT(MSUTILS::XI64Hi(&p_req->u.abr_position_info.pos) == 0);

		new_pos	= MSUTILS::XI64Low(&p_req->u.abr_position_info.pos);
		new_pos = new_pos * (-1);
		XDEBUG_TRACE1_1("new pos is negative %d", (int)new_pos);
	    }
	    else
	    {
		/* abr-lib support only 32 bits of position value */
		MS_ASSERT(MSUTILS::XI64Hi(&p_req->u.abr_position_info.pos) == 0);

		new_pos	= MSUTILS::XI64Low(&p_req->u.abr_position_info.pos);
		XDEBUG_TRACE1_1("new pos is %d", (int)new_pos);
	    }

	    XDEBUG_TRACE1_0("calling ABR seek on the ABR worker thread");
	    AbrSeek(p_req->abr_session, new_pos, abr_pos_mode);

            /* Start Timer Here for checking exit while seek is in progress*/

        p_abrsrc->m_stop_called_timer.Set(500);

	    XDEBUG_TRACE1_0("calling AbrGetLastSeekPosition on the ABR worker thread");
	    /* this call will be blocked until the seek operation is done in the ABR-lib*/
	    actual_new_pos = AbrGetLastSeekPosition(p_req->abr_session, &abr_seek_boundery_clipping);
	    XDEBUG_TRACE1_1("actual_new_pos=%d", (int)actual_new_pos);

	    XI64SetLong(&actual_pos64, 0, actual_new_pos);

	    switch_to_event_mgr_req.type	       = NFY_ABR_SET_POSITION_DONE;
	    switch_to_event_mgr_req.is_part_of_job     = p_req->is_part_of_job;
	    switch_to_event_mgr_req.u.abr_position_info.position_nfy_cb = p_req->u.abr_position_info.position_nfy_cb;
	    switch_to_event_mgr_req.u.abr_position_info.actual_position = actual_pos64;
	    switch_to_event_mgr_req.u.abr_position_info.abr_seek_boundery_clipping = abr_seek_boundery_clipping;
	    break;

	case ABR_CALL_REQUEST_TYPE_GET_POSITION:
	    XDEBUG_TRACE1_0("calling AbrGetCurrentPosition on the ABR worker thread");
	    if(p_req->u.abr_position_info.ref_point == MS_REF_POINT_INVALID)
	    {
		if((p_abrsrc->m_p_item->GetXconType() == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD) || (p_abrsrc->m_p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD))
		{
		    /* in VOD connections we're asking the position relative to the start asset point (ABR_POSITION_START_POINT) */
		    abr_pos_mode = ABR_POSITION_START_POINT;
		}
		else
		{
		    /* in live connection we're asking the position relative to the live point (ABR_POSITION_END_POINT) */
		    abr_pos_mode = ABR_POSITION_END_POINT;
		}
		/* takes care that only +ve value is passed */
		sign_invert = XTRUE;
	    }
	    else
	    {
		switch (p_req->u.abr_position_info.ref_point)
		{
		    case MS_REF_POINT_START:
			XDEBUG_TRACE1_0("abr_pos_mode=ABR_POSITION_START");
			abr_pos_mode = ABR_POSITION_START_POINT;
			break;
		    case MS_REF_POINT_END:
			XDEBUG_TRACE1_0("abr_pos_mode=ABR_POSITION_END_POINT");
			abr_pos_mode = ABR_POSITION_END_POINT;
			break;
		    case MS_REF_POINT_INVALID:
		    case MS_REF_POINT_LAST:
			MS_ASSERT_ZERO("invalid ref point!!");
			break;
		}
	    }
	    actual_new_pos = AbrGetCurrentPosition(p_req->abr_session, abr_pos_mode);
	    XDEBUG_TRACE1_1("actual_new_pos=%d", (int)actual_new_pos);
	    XDEBUG_TRACE1_1("sign_invert= 1 -> called by GetPosition sign_invert =0 -> called by GetSignedPosition and value of sign_invert = %d", (int)sign_invert);
	    /* this means the call is from GetPosition and not GetSignedPosition at MS Level */
	    if(sign_invert){
		if(actual_new_pos < 0)
		{
		    actual_new_pos *= -1;
		}
	    }
	    XI64SetLong(&actual_pos64, 0, actual_new_pos);
	    XDEBUG_TRACE1_1("actual_pos64=%ld", actual_pos64);
	    switch_to_event_mgr_req.type	       = NFY_ABR_GET_POSITION_DONE;
	    switch_to_event_mgr_req.u.abr_position_info.position_nfy_cb = p_req->u.abr_position_info.position_nfy_cb;
	    switch_to_event_mgr_req.u.abr_position_info.actual_position = actual_pos64;

	    break;

	case ABR_CALL_REQUEST_TYPE_UNDERFLOW_NOTIFICATION:
	    XDEBUG_TRACE1_0("calling AbrHandleDecoderUnderflow on the ABR worker thread");
	    AbrHandleDecoderUnderflow(p_req->abr_session);
	    /* no notification back to the event manager is neded in this case */
	    break;
	case ABR_CALL_REQUEST_TYPE_STOP:
	    XDEBUG_TRACE1_1("calling ABR stop data delivery on the ABR worker thread,MS ABR stop mode is 0x%X", p_req->u.abr_stop_info.ms_abr_stop_mode);
	    AbrStop(p_req->abr_session, p_abrsrc->ConvertMsAbrStopModeToAbrStopMode(p_req->u.abr_stop_info.ms_abr_stop_mode));

	    /* preparing the notification back to the event mgr, to be used if needed */
	    switch_to_event_mgr_req.type	   = NFY_ABR_STOP_SESSION_DONE;
	    switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
	    break;

	case ABR_CALL_REQUEST_TYPE_DESTROY_SESSION:
	    XDEBUG_TRACE1_0("calling ABR stop all before destroying the session in the ABR worker thread");
	    AbrStop(p_req->abr_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
	    break;

	case ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH:
	    XDEBUG_TRACE1_0("calling AbrTriggerStreamRefresh  on the ABR worker thread");
	    AbrTriggerStreamRefresh(p_req->abr_session);
	    break;

	case ABR_CALL_REQUEST_TYPE_NOTIFY_PREPROCESS_DONE:

	    XDEBUG_TRACE1_2("calling ABR pre process done for streamdid = %d chunk size = %d",
						p_req->u.abr_preprocess_done_info.stream_id, p_req->u.abr_preprocess_done_info.chunk_size);

	    AbrNotifyPreProcessingComplete(
		p_req->abr_session,
		(p_req->ms_status == MS_STATUS_OK)?ABR_PREPROCESS_RESULT_SUCCESS : ABR_PREPROCESS_RESULT_FAILED,
		/* The assumption is that video is on stream ID 0 */
		(p_req->u.abr_preprocess_done_info.stream_id == 0)?&(p_abrsrc->m_abr_preprocess_info[VIDEO_SESSION]):&(p_abrsrc->m_abr_preprocess_info[AUDIO_SESSION]),
		p_req->u.abr_preprocess_done_info.chunk_size);

	    break;

	case ABR_CALL_REQUEST_TYPE_DESTROY_SESSION_AFTER_ASYNC_STOP:
	    XDEBUG_TRACE1_0("calling ABR destroy session after async stop on the ABR worker thread");
	    AbrDestroySession(p_req->abr_session);
	    switch_to_event_mgr_req.type	   = NFY_ABR_DESTROY_SESSION_DONE;
	    switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
	    break;

	case ABR_CALL_REQUEST_TYPE_TRIGGER_SUBCHANNELS_REFRESH:
	    XDEBUG_TRACE1_0("calling AbrTriggerSubchannelRefresh  on the ABR worker thread");
	    AbrTriggerSubchannelRefresh(p_req->abr_session);
	    break;
	case ABR_CALL_REQUEST_TYPE_LAST:
	case ABR_CALL_REQUEST_TYPE_INVALID:
	    MS_ASSERT_ZERO("invalid abr call request");
	    break;
    }

    if(p_req->is_notification_needed == XTRUE)
    {
	EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			      p_abrsrc,
			      &switch_to_event_mgr_req,
			      sizeof(NFY_ABR_REQUEST));
    }
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ExitCheckTimeoutCallback(_in_ TIMER_EVENT  event,
							       _in_ void         *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ExitCheckTimeoutCallback");

    ABRSRC_ASYNC_FILTER       *p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_timer_owner;
    XPVR_EXT_INFO xpvr_ext_info;
    bool cancel_called = false;
    XSTATUS stat = X_ERROR;
    if (event == E_TIMER_EVENT_TICKED)
    {
        stat = XPVR_QueryExtendedInfo (
		p_abrsrc->m_p_item->GetXconnection(),
		XPVR_QUERY_IS_STOP_REQUESTED,
		&xpvr_ext_info);
		/* If exit/stop has been triggered
		   1. Cancel Existing Downloads.
		   2. Notify Set Position Done.
		   ( Transfer Complete can be sent to ABR when successful download cancel occurs ) */
        if((xpvr_ext_info.INFO.abr_is_stop_requested) || (stat == X_ERROR))
        {
	    p_abrsrc->m_cancel_in_progress_during_seek = XTRUE;
	    for (int i = 0 ; i < MaxAsyncNetworkReaderObject; i++)
	    {
		if (p_abrsrc->m_abr_downloaded_entries[i].is_request_active)
		{
		/* NOTE: common flag, even if one of the download sessions is active then we have to wait for cancellation.*/
		    cancel_called = true;
		    p_abrsrc->m_abr_downloaded_entries[i].abr_downloader->CancelHttpRequest();
		}
	    }
	    if (!cancel_called)
	    {
		/* None of the downloads are in progress, this probably means that ABR client is in the middle of a back-off interval. 
		   So we just return the set position here in order for us to process the stop API*/ 
                p_abrsrc->PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
                p_abrsrc->NotifySetPositionDone();
	    }
	}
	else /* Exit Not triggered so reseting the Timer */
	{
	    p_abrsrc->m_stop_called_timer.Set(500);
	}
    }

return;
}


/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::InternalSetPositionDelayStartTimerCallback(_in_ TIMER_EVENT  event,
							       _in_ void         *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InternalSetPositionDelayStartTimerCallback");

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_timer_owner;
	ABR_SET_TRICK_SPEED_RESULT set_trick_speed_result;

    if (event == E_TIMER_EVENT_TICKED)
    {
	if(p_abrsrc->m_current_speed != 0)
	{
	    /*set last trick play speed on set position ..as abr expect settrickspeed after stop call*/
	    if(abs(p_abrsrc->m_current_speed) >= 2000)
	    {
		set_trick_speed_result = AbrSetTrickSpeed(p_abrsrc->m_abr_session,
							  ABR_TRICK_MODE_TYPE_IFRAME, /* curently only I-TM is supported (rather than smooth TM) */
							  p_abrsrc->m_current_speed);
		MS_ASSERT(set_trick_speed_result == ABR_SET_TRICK_SPEED_OK);
	    }
	    /* from the point we're calling the ABRStart function the injection is allowed */
	    p_abrsrc->m_in_set_position_anable_injection = XTRUE;

	    XDEBUG_TRACE1_0("internal delay start is done, calling ABR to start data delivery");

	    /* signal ABR-lib to start the data delivery back */
	    p_abrsrc->StartAbr(XFALSE /* not part of a job */,
			       XTRUE/* notification is needed*/);
	}
	else
	{
	    /* we're during pause, so not starting the ABR data delivery, but just notifying the high level that SetPosition is done */
	    p_abrsrc->NotifySetPositionDone();
	}
    }
    return;
}

 /*---------------------------------------------------------------------------*/

 void ABRSRC_ASYNC_FILTER::HandleGetPTSRequest()
 {
	 XDEBUG_DEFINE_FUNC_INFO("HandleGetPTSRequest");
	 MS_FILTER	*p_dest_filter = NULL;

	 if(m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	 {
	 if(m_p_video_dest != NULL)
	 {
		 p_dest_filter = m_p_video_dest->DestPushCast2Filter() ;
	 }
	 else
	 {
		 MS_ASSERT_ZERO("trying to send GetPos filter command but m_p_video_dest is null!!!!");
	 }
	 }
	 else
	 {
	 p_dest_filter = m_p_item->m_p_sink_filter;
	 }

	 MS_ASSERT(p_dest_filter != NULL);

	 /* actuall call to the dest filter to get the current displaied PTS value */
	 if(p_dest_filter != NULL)
	 {
	 p_dest_filter->GetPosition(
		 E_GET_POS_METHOD_DISPLAYED_PTS,
		 FilterGetPositionCallback,
		 this);
	 }


	 return;
 }
 /*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::FilterGetPositionCallback(_in_ void                    *p_user_data,
					      _in_ XBOOL	          has_advanced,
					      _in_ FILTER_GET_POSITION_DATA pos_data,
					      _in_ MS_STATUS	          ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FilterGetPositionCallback");
    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_0("get pts failed!!!");
	XI64SetLong(&p_abrsrc->m_pts, 0, 0);
    }
    else
    {
	XI64Set(&p_abrsrc->m_pts,&pos_data.u.pts);
	XDEBUG_TRACE3_2("p_abrsrc->m_pts=(%ld, %lu)", MSUTILS::XI64Hi(&p_abrsrc->m_pts), MSUTILS::XI64Low(&p_abrsrc->m_pts));
    }

    /* pts retrieval from the driver is done, we can release the ABR CB semaphore */
    p_abrsrc->ReleaseAbrPTSCallbackSemaphore();
    return;
}

/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::PrepareDrm(XBOOL is_do , DRM_CLIENT::DRM_IDENTIFIER license_identifier)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareDrm");

    if(is_do)
    {
        m_drm_license_identifier = license_identifier;

        /* the chunks from the server might be non quantumed to TS packet due to padding done in teh He*/
        m_is_ts_quantum_required = XFALSE;

        /* if we are called to prepare DRM this is our indication that this connection
           has DRM encryption so we need to construct the correct type of DRM client object*/

        if( m_drm_license_identifier.license_identifier_len > 0)
        {
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
            m_p_drm_client = (DRM_CLIENT*)MEMORY_MGR::malloc(sizeof(DRM_VGC_CLIENT));
            new(m_p_drm_client) DRM_VGC_CLIENT(this);

            m_is_drm_client_config_requested = XTRUE;
            m_p_drm_client->Configure(this,
                                      DrmCallback,
                                      m_drm_license_identifier,
                                      NULL,
                                      0,
                                      NULL,
                                      0,
                                      m_p_item->GetXconnection(),
                                      E_DRM_SESSION_MODE_INTERNAL);
#ifdef ALTERNATE_AUDIO_SUPPORT

            m_p_drm_client_audio = (DRM_CLIENT*)MEMORY_MGR::malloc(sizeof(DRM_VGC_CLIENT));
            new(m_p_drm_client_audio) DRM_VGC_CLIENT(this);

#endif /* ALTERNATE_AUDIO_SUPPORT */

#else
            MS_ASSERT_ZERO("prepareDrm was called with license ID but MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined!!! super fatal error!!!");

#endif /* defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY) */

        }
        else /* prepare DRM is called, but DRM license length is 0 which means that clearkey encryption support should be enabled in the build  */
        {
#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
            /* create and configure the drm hardening client */
            m_p_drm_hardening_client = (DRM_CLIENT*)MEMORY_MGR::malloc(sizeof(DRM_HARDENING_CLIENT));
            new(m_p_drm_hardening_client) DRM_HARDENING_CLIENT(this);

            if (m_p_drm_hardening_client == NULL)
            {
                MS_ASSERT_ZERO("memory allocation failed for DRM HARDENING CLIENT!!");
                m_p_item->DrmPreparedForAbr(MS_STATUS_ERROR, is_do);
            }
            else
            {
                m_p_drm_hardening_client->Configure((void *)this,
                                                    DrmCallback,
                                                    m_p_item->GetXconnection(),
                                                    DRM_CLIENT::DRM_HARDENING_SERVICE_CLEARKEY,
                                                    m_device_instance,
                                                    m_device_instance);
            }

#else
            MS_ASSERT_ZERO("prepareDrm was called without license ID but MS_ENABLE_HLS_CLEARKEY_DRM is not defined!!! super fatal error!!!");
#endif /* MS_ENABLE_HLS_CLEARKEY_DRM */
        }
    }
    else /*undo */
    {
        if ((m_p_drm_hardening_client == NULL) && (m_p_drm_client == NULL))
        {
            MS_ASSERT_ZERO("(m_p_drm_hardening_client == NULL) &&  m_p_drm_client != NULL");
        }
        if(m_p_drm_client != NULL)
        {
            m_is_drm_client_unconfig_requested = XTRUE;
            m_p_drm_client->Unconfigure();
        }

#ifdef ALTERNATE_AUDIO_SUPPORT
        if(m_p_drm_client_audio != NULL)
        {
            m_p_drm_client_audio->Unconfigure();
        }
#endif

#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
        if (m_p_drm_hardening_client != NULL)
        {
            m_p_drm_hardening_client->Unconfigure();
        }
#endif
    }
}
/*---------------------------------------------------------------------------*/
#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
void ABRSRC_ASYNC_FILTER::ABRHandleKeyUriChange(ABR_SESSION abr_session,  const char *const uri)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRPreProcessChunk");
    ABRSRC_ASYNC_FILTER   *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);
    size_t len = strnlen(uri, ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    XDEBUG_TRACE1_2("From handlekeyurichange URL passed is %s len = %d",
                    uri, len);
    memset(p_abrsrc->m_key_uri, 0, ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    MSUTILS::SafeStringCopy(p_abrsrc->m_key_uri, uri, ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
    p_abrsrc->m_key_uri_length = len;
}
#endif /* MS_ENABLE_HLS_CLEARKEY_DRM */
/*---------------------------------------------------------------------------*/
int ABRSRC_ASYNC_FILTER::ABRPreProcessChunk(ABR_SESSION abr_session,
				      const ABR_PREPROCESS_INFO *const preProcessInfo,
				      const unsigned char *const sourceData,
				      unsigned char *const intermediateBuffer,
				      unsigned char *const destinationBuffer,
				      const unsigned long dataLength,
				      ABR_PREPROCESS_RESULT *const result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRPreProcessChunk");

    NFY_ABR_REQUEST req;
    ABR_PREPROCESS_RESULT status =PREPROCESSING_SUCCESSFUL;
    ABRSRC_ASYNC_FILTER   *p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    /* the source and dest buffer should be the same one since we are now only doing inplace decryption*/
    MS_ASSERT(sourceData == destinationBuffer);


#ifdef ABR_INTERNAL_DRM_HANDLING

    XDEBUG_TRACE1_3("From preProcessInfo: ecmPolarity = %d sectionInfoFlag=%d streamId =%d",
                    preProcessInfo->ecmPolarity, preProcessInfo->sectionInfoFlag, preProcessInfo->streamId);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    char iv_title[30];

    sprintf(iv_title,"---iv from ABRlib---");

    MSUTILS::PrintPacket(iv_title,
                         (char*)preProcessInfo->initialisationVector,
                         preProcessInfo->initialisationVectorLength);
#endif

    req.type          = NFY_ABR_PRE_PROCESS_CHUNK;
    req.u.abr_pre_process_info.p_buffer_source            = (unsigned char*)sourceData;
    req.u.abr_pre_process_info.data_length                = dataLength;
    req.u.abr_pre_process_info.sectionInfoFlag            = preProcessInfo->sectionInfoFlag;
    req.u.abr_pre_process_info.stream_id                  = preProcessInfo->streamId;
    req.u.abr_pre_process_info.polarity                   = preProcessInfo->ecmPolarity;

    /* using a buffer on the heap (member) so we'll have it valid through threads
       For non key id we will have only one IV from ABR */

    req.u.abr_pre_process_info.p_iv_buf = p_abrsrc->m_iv_buf[0];

    memcpy(req.u.abr_pre_process_info.p_iv_buf,
           preProcessInfo->initialisationVector,
           preProcessInfo->initialisationVectorLength);

    req.u.abr_pre_process_info.iv_length                  = preProcessInfo->initialisationVectorLength;
    status =PREPROCESSING_SUCCESSFUL;

#else /* !ABR_INTERNAL_DRM_HANDLING */

    XDEBUG_TRACE1_1("preProcessInfo->drmMetadataEntriesCount=%d", preProcessInfo->drmMetadataEntriesCount);

    /* invalid number of entries - return failure */
    if((preProcessInfo->drmMetadataEntriesCount > MAX_DRM_METADATA_ENTRIES) || (preProcessInfo->drmMetadataEntriesCount < 0))
    {
        status = PREPROCESSING_FAILED;
    }
    /* if entry count 0 is and if no IV override then clear content  */
    else if ((preProcessInfo->drmMetadataEntriesCount == 0) && (preProcessInfo->initialisationVectorOverrideLength == 0))
    {
        XDEBUG_TRACE1_0("metadata entries count is 0 and IV override is 0, perhaps clear content");
        status = PREPROCESSING_NOT_DONE;
    }
    else if(status == PREPROCESSING_SUCCESSFUL)
    {
        XDEBUG_TRACE1_3("From preProcessInfo sectionInfoFlag=%d streamID = %d IVoverride len = %d",
                        preProcessInfo->sectionInfoFlag, preProcessInfo->streamId, preProcessInfo->initialisationVectorOverrideLength);

        char *drm_key_buffer =p_abrsrc->m_drm_metadata_strings;
        memset(p_abrsrc->m_drm_metadata_strings, 0 , sizeof(p_abrsrc->m_drm_metadata_strings));

        if(preProcessInfo->initialisationVectorOverrideLength > 0 )
        {
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
            char iv_title[30];
            sprintf(iv_title,"---iv from ABRlib---");

            MSUTILS::PrintPacket(iv_title,
                                 (char*)preProcessInfo->initialisationVectorOverride,
                                 preProcessInfo->initialisationVectorOverrideLength);
#endif
            /* using a buffer on the heap (member) so we'll have it valid through threads */
            if((XULONG)preProcessInfo->streamId == 0)
            {
                req.u.abr_pre_process_info.p_iv_buf = p_abrsrc->m_iv_buf[VIDEO_SESSION];
            }
            else
            {
                req.u.abr_pre_process_info.p_iv_buf = p_abrsrc->m_iv_buf[AUDIO_SESSION];
            }

            memcpy(req.u.abr_pre_process_info.p_iv_buf,
                   preProcessInfo->initialisationVectorOverride,
                   preProcessInfo->initialisationVectorOverrideLength);

            req.u.abr_pre_process_info.iv_length = preProcessInfo->initialisationVectorOverrideLength;
        }
        else
        {
            req.u.abr_pre_process_info.iv_length =0;
        }

        req.type          = NFY_ABR_PRE_PROCESS_CHUNK;
        req.u.abr_pre_process_info.p_buffer_source            = (unsigned char*)sourceData;
        req.u.abr_pre_process_info.data_length                = dataLength;
        req.u.abr_pre_process_info.sectionInfoFlag            = preProcessInfo->sectionInfoFlag;
        req.u.abr_pre_process_info.stream_id                  = preProcessInfo->streamId;


        /* Intialise Array of Pointers of  the Key Strings */
        req.u.abr_pre_process_info.p_drm_metadata_entries= p_abrsrc->m_ptr_array_drm_strings;
        /*Initialize Lenght array of the Key Strings */
        req.u.abr_pre_process_info.p_drm_metadata_lentgh_array = p_abrsrc->m_drm_meta_str_length_array;

        req.u.abr_pre_process_info.drm_metadata_entries_count = preProcessInfo->drmMetadataEntriesCount;

        uint32_t meta_length = 0;

        for(int i=0; i< preProcessInfo->drmMetadataEntriesCount; i++)
        {
            meta_length = strlen(preProcessInfo->drmMetadataEntries[i]);
            /* Pointer array  that point to the strings  */
            req.u.abr_pre_process_info.p_drm_metadata_entries[i] = drm_key_buffer;
            req.u.abr_pre_process_info.p_drm_metadata_lentgh_array[i] = meta_length;


            /*Copy the Strings to the actual buffer  */
            if(MSUTILS::SafeStringCopy(drm_key_buffer,preProcessInfo->drmMetadataEntries[i],meta_length +1) == true)
            {
                /*Increase the Key Buffer pointer to point to hold the next string */
                drm_key_buffer = drm_key_buffer + meta_length +1;
            }
            else
            {
                XDEBUG_ERR1_0("Length of DRM Meta data string is greater than allowed");
                status == PREPROCESSING_FAILED;
            }
        }
        req.u.abr_pre_process_info.p_key_uri = p_abrsrc->m_key_uri;
        req.u.abr_pre_process_info.key_uri_len = p_abrsrc->m_key_uri_length;
    }
    else
    {
        *result = ABR_PREPROCESS_RESULT_FAILED;
    }

#endif /* ABR_INTERNAL_DRM_HANDLING */

    if(status == PREPROCESSING_SUCCESSFUL)
    {
        if((XULONG)preProcessInfo->streamId != 0)
        {
            memset(&(p_abrsrc->m_abr_preprocess_info[AUDIO_SESSION]), 0, sizeof(ABR_PREPROCESS_INFO));
            p_abrsrc->m_abr_preprocess_info[AUDIO_SESSION].sectionInfoFlag = preProcessInfo->sectionInfoFlag;
            p_abrsrc->m_abr_preprocess_info[AUDIO_SESSION].referencePts = preProcessInfo->referencePts;
            p_abrsrc->m_abr_preprocess_info[AUDIO_SESSION].streamId = preProcessInfo->streamId;
        }
        else
        {
            memset(&(p_abrsrc->m_abr_preprocess_info[VIDEO_SESSION]), 0, sizeof(ABR_PREPROCESS_INFO));
            p_abrsrc->m_abr_preprocess_info[VIDEO_SESSION].sectionInfoFlag = preProcessInfo->sectionInfoFlag;
            p_abrsrc->m_abr_preprocess_info[VIDEO_SESSION].referencePts = preProcessInfo->referencePts;
            p_abrsrc->m_abr_preprocess_info[VIDEO_SESSION].streamId = preProcessInfo->streamId;
        }

        /* before actual decryption, assert that we're decrypting multiple of quantum size bytes only*/
        MS_ASSERT(dataLength % p_abrsrc->m_decryption_restrictions.quantum == 0);


        /* switching to event manager thread to handle this event */
        EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
                              p_abrsrc,
                              &req,
                              sizeof(NFY_ABR_REQUEST));

        *result = ABR_PREPROCESS_RESULT_SUCCESS;
    }
    return status;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::HandlePreProcessChunk(
    unsigned char* p_buffer_source,
    unsigned long  data_length,
    char           polarity,
    char*          initializationVector,
    int            initializationVectorLength,
    int            sectionInfoFlag,
    int 	   streamId)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePreProcessChunk");
    uint32_t drm_section_flag = DRM_CLIENT::DRM_PART_OF_CHUNK_INVALID;
    DRM_CLIENT::DRM_CHUNK_POLARITY drm_polarity;
    XDEBUG_TRACE1_2("p_buffer_source = %p, data_length = %u",
		    p_buffer_source,
		    data_length);

	if (0 != streamId)
	{
#ifdef ALTERNATE_AUDIO_SUPPORT
		/* save these parameters since we will need them later for the actual decrypt call*/
		m_decrypt_chunk_info[AUDIO_SESSION].p_buffer_source 		   = p_buffer_source;
		m_decrypt_chunk_info[AUDIO_SESSION].data_length 			   = data_length;
		m_decrypt_chunk_info[AUDIO_SESSION].initializationVector	   = initializationVector;
		m_decrypt_chunk_info[AUDIO_SESSION].initializationVectorLength = initializationVectorLength;
#else
        XDEBUG_ERR1_0("If Alternate Audio Not enabled non zero stream Id not expected");
#endif
	}
	else
	{
	    /* save these parameters since we will need them later for the actual decrypt call*/
		m_decrypt_chunk_info[VIDEO_SESSION].p_buffer_source 		   = p_buffer_source;
		m_decrypt_chunk_info[VIDEO_SESSION].data_length 			   = data_length;
		m_decrypt_chunk_info[VIDEO_SESSION].initializationVector	   = initializationVector;
		m_decrypt_chunk_info[VIDEO_SESSION].initializationVectorLength = initializationVectorLength;

	}


    if(m_decryption_restrictions.is_polarity_needed == XTRUE)
    {
	drm_polarity = ConvertAbrPolarityToDrmPolarity(polarity);
    }
    else
    {
	XDEBUG_TRACE1_0("not setting the DRM polarity as it's not requiered by VGDRM ");
	drm_polarity = DRM_CLIENT::DRM_CHUNK_POLARITY_INVALID;
    }


    if(m_ms_abr_streaming_mode != MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
    {
	drm_section_flag = ConvertAbrSectionFlagToDrmSectionFlag(sectionInfoFlag);
    }

#ifdef ALTERNATE_AUDIO_SUPPORT
    if (0 != streamId)
    {
	m_p_drm_client_audio->SetChunkProperties(drm_section_flag, drm_polarity,streamId);
    }
    else
    {
	m_p_drm_client->SetChunkProperties(drm_section_flag, drm_polarity,streamId);
    }
#else
    m_p_drm_client->SetChunkProperties(drm_section_flag, drm_polarity,streamId);
#endif
}

#ifndef ABR_INTERNAL_DRM_HANDLING
void ABRSRC_ASYNC_FILTER::HandleLicenseInfoByType(
    unsigned char* p_buffer_source,
    unsigned long  data_length,
    char**         p_drm_meta_str_array,
    int*		   p_length_arry,
    int 		   drm_meta_str_count,
    char*          initializationVector,
    int            initializationVectorLength,
    int 		   sectionInfoFlag,
	char*          p_key_uri,
	int  key_uri_length,
    int 		   streamId)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleLicenseInfoByType");
    XDEBUG_TRACE1_2("p_buffer_source = %p, data_length = %u",
                    p_buffer_source,
                    data_length);

    uint32_t drm_section_flag = DRM_CLIENT::DRM_PART_OF_CHUNK_INVALID;

    if(m_ms_abr_streaming_mode != MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
    {
        drm_section_flag = ConvertAbrSectionFlagToDrmSectionFlag(sectionInfoFlag);
    }

    if (0 != streamId)
    {
#ifdef ALTERNATE_AUDIO_SUPPORT
        /* save these parameters since we will need them later for the actual decrypt call*/
        m_decrypt_chunk_info[AUDIO_SESSION].p_buffer_source            = p_buffer_source;
        m_decrypt_chunk_info[AUDIO_SESSION].data_length                = data_length;
        m_decrypt_chunk_info[AUDIO_SESSION].section_info_flag          = drm_section_flag;

        /* If IV is  0  The last IV which is stored will be used */
        if(initializationVectorLength > 0)
        {
            m_decrypt_chunk_info[AUDIO_SESSION].initializationVector        = initializationVector;
            m_decrypt_chunk_info[AUDIO_SESSION].initializationVectorLength = initializationVectorLength;
        }
#else
        XDEBUG_ERR1_0("If Alternate Audio Not enabled non zero stream Id not expected");
#endif
    }
    else
    {
        /* save these parameters since we will need them later for the actual decrypt call*/
        m_decrypt_chunk_info[VIDEO_SESSION].p_buffer_source            = p_buffer_source;
        m_decrypt_chunk_info[VIDEO_SESSION].data_length                = data_length;
        m_decrypt_chunk_info[VIDEO_SESSION].section_info_flag          = drm_section_flag;

        /* If IV is  0  The last IV which is stored will be used */
        if(initializationVectorLength > 0)
        {
            m_decrypt_chunk_info[VIDEO_SESSION].initializationVector        = initializationVector;
            m_decrypt_chunk_info[VIDEO_SESSION].initializationVectorLength = initializationVectorLength;
        }
    }

    /* if we have license ID then it means NDS VGDRM system with key ID */
    if( m_drm_license_identifier.license_identifier_len > 0)
    {
#ifdef ALTERNATE_AUDIO_SUPPORT
        if (0 != streamId)
        {
            m_p_drm_client_audio->SetLicenseInfoInfoByType(p_drm_meta_str_array,p_length_arry,drm_meta_str_count,streamId);
        }
        else
        {
            m_p_drm_client->SetLicenseInfoInfoByType(p_drm_meta_str_array,p_length_arry,drm_meta_str_count,streamId);
        }
#else
        m_p_drm_client->SetLicenseInfoInfoByType(p_drm_meta_str_array,p_length_arry,drm_meta_str_count,streamId);
#endif
    }
    else /* Preprocess callback is made, but license ID length is 0, so need to goto clearkey flow */
    {
#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
        int session_idx = (streamId != 0 )? AUDIO_SESSION : VIDEO_SESSION;
        FLUSH_INFO       flush_info;

        memset(&flush_info, 0, sizeof(FLUSH_INFO));
        flush_info.should_flush = m_should_flush_cmd_before_dma;

        if (flush_info.should_flush == XTRUE)
        {
            flush_info.p_buffer_address = (char *)m_decrypt_chunk_info[session_idx].p_buffer_source;
            flush_info.length = m_decrypt_chunk_info[session_idx].data_length;
        }

        m_p_drm_hardening_client->ProcessChunk(
            p_buffer_source,
            NULL,
            p_buffer_source,
            data_length,
            p_drm_meta_str_array,
            p_length_arry,
            drm_meta_str_count,
            p_key_uri,
            key_uri_length,
            streamId,
            &flush_info,
            m_decrypt_chunk_info[session_idx].section_info_flag,
            m_decrypt_chunk_info[session_idx].initializationVector,
            m_decrypt_chunk_info[session_idx].initializationVectorLength)   ;
#else
        MS_ASSERT_ZERO("key-ID flow for decryption, but license ID is not there and clearkey is not defined!!");
#endif
    }
}
#endif /* !ABR_INTERNAL_DRM_HANDLING */

DRM_CLIENT::DRM_CHUNK_POLARITY ABRSRC_ASYNC_FILTER::ConvertAbrPolarityToDrmPolarity(char polarity)
{
    if (polarity == 1)
    {
	return DRM_CLIENT::DRM_CHUNK_POLARITY_ODD;
    }

    return DRM_CLIENT::DRM_CHUNK_POLARITY_EVEN;
}

uint32_t ABRSRC_ASYNC_FILTER::ConvertAbrSectionFlagToDrmSectionFlag(int sectionInfoFlag)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertAbrSectionFlagToDrmSectionFlag");

    uint32_t drm_chunks_flags = 0;

    MS_ASSERT(sectionInfoFlag != ABR_CLEAR_FLAGS_ENCRYPTED_SECTION);

    if(sectionInfoFlag & ABR_FIRST_ENCRYPTED_SECTION)
    {
	drm_chunks_flags |= (uint32_t)DRM_CLIENT::DRM_PART_OF_CHUNK_FIRST;
	XDEBUG_TRACE1_0("flag +=DRM_PART_OF_CHUNK_FIRST");
    }
    if(sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION)
    {
	drm_chunks_flags |=  (uint32_t)DRM_CLIENT::DRM_PART_OF_CHUNK_LAST;
	XDEBUG_TRACE1_0("flag +=DRM_PART_OF_CHUNK_LAST");
    }

    if(sectionInfoFlag & ABR_MIDDLE_ENCRYPTED_SECTION)
    {
	drm_chunks_flags |=  (uint32_t)DRM_CLIENT::DRM_PART_OF_CHUNK_MIDDLE;
	XDEBUG_TRACE1_0("flag +=DRM_PART_OF_CHUNK_MIDDLE");
    }

    return drm_chunks_flags;
}

/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::DrmCallback(void           *p_user_data,
				DRM_CLIENT::MS_DRM_STATUS   status,
				DRM_CLIENT::OPERATION_INFO  op_info,
				int streamId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmCallback");

    ABRSRC_ASYNC_FILTER *p_this=(ABRSRC_ASYNC_FILTER*)p_user_data;
    MS_STATUS ms_status = MS_STATUS_OK;
    XBOOL is_do = XTRUE;
    FLUSH_INFO       flush_info;

#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
    ms_status = DRM_CLIENT::ConvertMsDrmStatusToMsStatus(status);
#endif

    switch(op_info.type)
    {
    case DRM_CLIENT::E_DRM_OPERATION_CONFIGURE:
        XDEBUG_TRACE1_1("drm returned that the drm session was prepared going to set the device instance = %x", p_this->m_device_instance);

        /* we assume that inplace must be supported*/
        /* and alignment and quantum can not be 0 */
        if((op_info.u.configure_op_info.alignment <= 0) ||
           (op_info.u.configure_op_info.quantum_size_bytes <= 0) ||
           (op_info.u.configure_op_info.inplace_supported == XFALSE) ||
           (ms_status != MS_STATUS_OK))
        {
            XDEBUG_WARN1_3("DRM configuration error! alignment=%d quantum_size_bytes=%d inplace_supported=%s",
                           op_info.u.configure_op_info.alignment,
                           op_info.u.configure_op_info.quantum_size_bytes,
                           XBOOL_TO_STRING(op_info.u.configure_op_info.inplace_supported));
            p_this->m_p_item->DrmPreparedForAbr(MS_STATUS_ERROR, is_do);
        }
        else
        {
            p_this->m_decryption_restrictions.alignment          = op_info.u.configure_op_info.alignment;
            p_this->m_decryption_restrictions.quantum            = op_info.u.configure_op_info.quantum_size_bytes;
            p_this->m_decryption_restrictions.min_chunk_size     = op_info.u.configure_op_info.chunk_size_min_bytes;
            p_this->m_decryption_restrictions.max_chunk_size     = op_info.u.configure_op_info.chunk_size_max_bytes;
            p_this->m_decryption_restrictions.is_polarity_needed = (XBOOL)op_info.u.configure_op_info.is_polarity_needed;

#ifndef DRM_MS_PLAYREADY
            /* first deal with the cases where we have license ID - means E2E VGDRM system  */
            if(p_this->m_drm_license_identifier.license_identifier_len > 0)
            {

#ifdef ALTERNATE_AUDIO_SUPPORT
                /* for the drm_vgc_client only the device_instance is important, it ignore the other parameters */
                if((p_this->m_is_drm_client_audio_config_requested == XFALSE)&&(p_this->m_is_drm_client_config_requested == XTRUE))
                {
                    p_this->m_p_drm_client->SetBuffers(NULL,
                                                       0,
                                                       p_this->m_device_instance,
                                                       NULL,
                                                       0,
                                                       p_this->m_device_instance);
                }
                else if((p_this->m_is_drm_client_audio_config_requested == XTRUE)&&(p_this->m_is_drm_client_config_requested == XFALSE))
                {
                    p_this->m_p_drm_client_audio->SetBuffers(NULL,
                                                             0,
                                                             p_this->m_device_instance,
                                                             NULL,
                                                             0,
                                                             p_this->m_device_instance);
                }
                else
                {
                    XDEBUG_TRACE1_0("not expected to come without request");
                }
#else /* !ALTERNATE_AUDIO_SUPPORT  */
                p_this->m_p_drm_client->SetBuffers(NULL,
                                                   0,
                                                   p_this->m_device_instance,
                                                   NULL,
                                                   0,
                                                   p_this->m_device_instance);
#endif  /* ALTERNATE_AUDIO_SUPPORT  */
            }
            else /* hardening client case - no license ID */
            {
                XDEBUG_TRACE1_0("hardening client was configured. Calling JOB DONE");
                is_do=XTRUE;
                p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
            }
#else /* playready DRM  */
            is_do=XTRUE;
            p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
#endif /* !DRM_MS_PLAYREADY */
        }
        break;

    case DRM_CLIENT::E_DRM_OPERATION_SET_BUFFERS:
        XDEBUG_TRACE1_0("device instance was set");
#ifndef DRM_MS_PLAYREADY
#ifdef ALTERNATE_AUDIO_SUPPORT
        if((p_this->m_is_drm_client_audio_config_requested == XFALSE)&&(p_this->m_is_drm_client_config_requested == XTRUE))
        {
            p_this->m_is_drm_client_config_requested = XFALSE;
            p_this->m_is_drm_client_audio_config_requested = XTRUE;
            p_this->m_p_drm_client_audio->Configure(p_this,
                                                    p_this->DrmCallback,
                                                    p_this->m_drm_license_identifier,
                                                    NULL,
                                                    0,
                                                    NULL,
                                                    0,
                                                    p_this->m_p_item->GetXconnection(),
                                                    E_DRM_SESSION_MODE_INTERNAL);
        }
        else
        {
            is_do = XTRUE;
            p_this->m_is_drm_client_audio_config_requested = XFALSE;
            p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
        }
#else
        is_do = XTRUE;
        p_this->m_is_drm_client_config_requested = XFALSE;
        p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
#endif /* ALTERNATE_AUDIO_SUPPORT */
#else
        p_this->m_p_item->JobDone(
            (uint32_t)MS_JOB_ID_ALLOCATE_CMD_BUFFER,
            MS_STATUS_OK);
#endif /* DRM_MS_PLAYREADY */
        break;

    case DRM_CLIENT::E_DRM_OPERATION_UNCONFIGURE:
        XDEBUG_TRACE1_0("drm returned that the drm session was freed");
        is_do=XFALSE;

        /* first deal with the cases where we have license ID - means E2E VGDRM system  */
        if(p_this->m_drm_license_identifier.license_identifier_len > 0)
        {
            /* we need to destruct the DRM object and release the memory*/
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined(DRM_MS_PLAYREADY)
            if(p_this->m_is_drm_client_unconfig_requested)
            {
                p_this->m_p_drm_client->~DRM_CLIENT();
            }
#ifdef ALTERNATE_AUDIO_SUPPORT
            else
            {
                p_this->m_p_drm_client_audio->~DRM_CLIENT();
            }
#endif /* ALTERNATE_AUDIO_SUPPORT */
#endif /* defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined(DRM_MS_PLAYREADY) */
            if(p_this->m_is_drm_client_unconfig_requested)
            {
                p_this->m_is_drm_client_unconfig_requested = XFALSE;

                MEMORY_MGR::free(p_this->m_p_drm_client);
                p_this->m_p_drm_client = NULL;
            }
#ifdef ALTERNATE_AUDIO_SUPPORT
            else
            {
                MEMORY_MGR::free(p_this->m_p_drm_client_audio);
                p_this->m_p_drm_client_audio = NULL;
                p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
            }
#else
            p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
#endif  /* ALTERNATE_AUDIO_SUPPORT */
        }
        else /* hardening client  */
        {
#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
            p_this->m_p_drm_hardening_client->~DRM_CLIENT();
            MEMORY_MGR::free(p_this->m_p_drm_hardening_client);
            p_this->m_p_drm_hardening_client = NULL;
            p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
#endif
        }
        break;
    case DRM_CLIENT::E_DRM_OPERATION_SET_CHUNK_PROPERTIES:
        XDEBUG_TRACE1_0("drm returned that the properties of the chunk were set. about to call ProcessChunk");

        memset(&flush_info, 0, sizeof(FLUSH_INFO));
        flush_info.should_flush = p_this->m_should_flush_cmd_before_dma;

        if (0 != streamId)
        {
#ifdef ALTERNATE_AUDIO_SUPPORT

            if (flush_info.should_flush == XTRUE)
            {
                flush_info.p_buffer_address = (char *)p_this->m_decrypt_chunk_info[AUDIO_SESSION].p_buffer_source;
                flush_info.length = p_this->m_decrypt_chunk_info[AUDIO_SESSION].data_length;
            }

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
            char iv_title[30];

            sprintf(iv_title,"---iv goes to DRM---");

            MSUTILS::PrintPacket(iv_title, (char*)p_this->m_decrypt_chunk_info[AUDIO_SESSION].initializationVector,16);
#endif


            p_this->m_p_drm_client_audio->ProcessChunk((char *)p_this->m_decrypt_chunk_info[AUDIO_SESSION].p_buffer_source,
                                                       (char *)NULL, /* currently we're working only with one buffer (num operation =1), so no need in a middle buffer) */
                                                       (char *)p_this->m_decrypt_chunk_info[AUDIO_SESSION].p_buffer_source,
                                                       p_this->m_decrypt_chunk_info[AUDIO_SESSION].data_length,
                                                       &flush_info,
                                                       (uint8_t*)p_this->m_decrypt_chunk_info[AUDIO_SESSION].initializationVector,streamId);
#endif /* ALTERNATE_AUDIO_SUPPORT */
        }
        else
        {

            if (flush_info.should_flush == XTRUE)
            {
                flush_info.p_buffer_address = (char *)p_this->m_decrypt_chunk_info[VIDEO_SESSION].p_buffer_source;
                flush_info.length = p_this->m_decrypt_chunk_info[VIDEO_SESSION].data_length;
            }


#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
            char iv_title[30];

            sprintf(iv_title,"---iv goes to DRM---");

            MSUTILS::PrintPacket(iv_title,(char*)p_this->m_decrypt_chunk_info[VIDEO_SESSION].initializationVector,16);
#endif

            p_this->m_p_drm_client->ProcessChunk((char *)p_this->m_decrypt_chunk_info[VIDEO_SESSION].p_buffer_source,
                                                 (char *)NULL, /* currently we're working only with one buffer (num operation =1), so no need in a middle buffer) */
                                                 (char *)p_this->m_decrypt_chunk_info[VIDEO_SESSION].p_buffer_source,
                                                 p_this->m_decrypt_chunk_info[VIDEO_SESSION].data_length,
                                                 &flush_info,
                                                 (uint8_t*)p_this->m_decrypt_chunk_info[VIDEO_SESSION].initializationVector,streamId);
        }
        break;

    case DRM_CLIENT::E_DRM_OPERATION_SET_LICENSEINFO_BYTYPE:
#ifndef ABR_INTERNAL_DRM_HANDLING
#ifdef ALTERNATE_AUDIO_SUPPORT
        XDEBUG_TRACE1_0("drm returned that the from the SetlicenseInfoByType Call. about to call SetChunk Properties");
        if (0 != streamId)
        {


            p_this->m_p_drm_client_audio->SetChunkProperties(p_this->m_decrypt_chunk_info[AUDIO_SESSION].section_info_flag, DRM_CLIENT::DRM_CHUNK_POLARITY_INVALID, streamId);
        }
        else
        {
            p_this->m_p_drm_client->SetChunkProperties(p_this->m_decrypt_chunk_info[VIDEO_SESSION].section_info_flag, DRM_CLIENT::DRM_CHUNK_POLARITY_INVALID, streamId);
        }
#else
        p_this->m_p_drm_client->SetChunkProperties(p_this->m_decrypt_chunk_info[VIDEO_SESSION].section_info_flag, DRM_CLIENT::DRM_CHUNK_POLARITY_INVALID, streamId);
#endif /* ALTERNATE_AUDIO_SUPPORT */
#endif /* ABR_INTERNAL_DRM_HANDLING */
        break;

    case DRM_CLIENT::E_DRM_OPERATION_PROCESS_CHUNK:
#ifndef ABR_INTERNAL_DRM_HANDLING
        if  (p_this->m_drm_license_identifier.license_identifier_len > 0) /* copy IV only if it's key ID system with VGDRM */
        {
            if (0 != streamId)
            {
#ifdef ALTERNATE_AUDIO_SUPPORT
                /*Copying the IV returned By the DRM */
                memcpy(p_this->m_iv_buf[AUDIO_SESSION],op_info.u.chunk_processed_info.p_iv,16);
                p_this->m_decrypt_chunk_info[AUDIO_SESSION].initializationVectorLength = 16;
                p_this->m_decrypt_chunk_info[AUDIO_SESSION].initializationVector = p_this->m_iv_buf[AUDIO_SESSION];

#else
                XDEBUG_ERR1_0("If Alternate Audio Not enabled non zero stream Id not expected");
#endif  /* ALTERNATE_AUDIO_SUPPORT */
            }
            else
            {
                /*Copying the IV returned By the DRM */
                memcpy(p_this->m_iv_buf[VIDEO_SESSION],op_info.u.chunk_processed_info.p_iv,16);
                p_this->m_decrypt_chunk_info[VIDEO_SESSION].initializationVectorLength = 16;
                p_this->m_decrypt_chunk_info[VIDEO_SESSION].initializationVector = p_this->m_iv_buf[VIDEO_SESSION];
            }

        }
        else
        {
            XDEBUG_TRACE3_0("Hardening client, no need to copy IV");
        }
#endif /* ABR_INTERNAL_DRM_HANDLING */

        p_this->NotifyAbrThatChunkWasProcessed(op_info.u.chunk_processed_info.chunk_size,
                                               ms_status,streamId);
        break;

    case DRM_CLIENT::E_DRM_OPERATION_NOTIFICATION:
        XDEBUG_WARN1_2("got error from DRM: ms_status = %s ms_drm_status = %d" , MS_COMMON::StatusToString(ms_status), status);
        break;

    case DRM_CLIENT::E_DRM_OPERATION_GET_DRM_INFO:
    case DRM_CLIENT::E_DRM_OPERATION_SET_SUBLICENSE:
        MS_ASSERT_ZERO("SUBLICENSE DRM notification is not expected in ABR streaming");
        break;

    case DRM_CLIENT::E_DRM_OPERATION_INVALID:
    case DRM_CLIENT::E_DRM_OPERATION_LAST:
        MS_ASSERT_ZERO("invalid DRM notification type");
        break;
    }
}

void ABRSRC_ASYNC_FILTER::NotifyAbrThatChunkWasProcessed(unsigned int chunk_size, MS_STATUS ms_status,int streamId)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyAbrThatChunkWasProcessed");
    ABR_CALL_REQUEST        abr_call_req;

    XDEBUG_TRACE3_0("in");


    abr_call_req.type                   = ABR_CALL_REQUEST_TYPE_NOTIFY_PREPROCESS_DONE;
    abr_call_req.abr_session            = m_abr_session;
    abr_call_req.is_part_of_job         = XFALSE;
    abr_call_req.is_notification_needed = XFALSE;
    abr_call_req.ms_status              = ms_status;
    abr_call_req.u.abr_preprocess_done_info.chunk_size = chunk_size;
    abr_call_req.u.abr_preprocess_done_info.stream_id = streamId;
    SendCommandToAbr(&abr_call_req);

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::ABRStopAsynchronousDone(ABR_SESSION abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStopAsynchronousDone");

    NFY_ABR_REQUEST	req;

    ABRSRC_ASYNC_FILTER	*p_abrsrc = (ABRSRC_ASYNC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_0("in");

    req.type	      = NFY_ABR_STOP_ASYNC_DONE;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			  p_abrsrc,
			  &req,
			  sizeof(NFY_ABR_REQUEST));
    return;
}
/*---------------------------------------------------------------------------*/

void ABRSRC_ASYNC_FILTER::HandleStopAsynchronousDone()
{

    ABR_CALL_REQUEST        abr_call_req;

    abr_call_req.type                   = ABR_CALL_REQUEST_TYPE_DESTROY_SESSION_AFTER_ASYNC_STOP;
    abr_call_req.abr_session            = m_abr_session;
    abr_call_req.is_part_of_job         = XTRUE;
    abr_call_req.is_notification_needed = XTRUE;

    SendCommandToAbr(&abr_call_req);
}
void ABRSRC_ASYNC_FILTER::HandleAbrAdjustBuffers(uint32_t        job_id,
					   JOB_OPERATION   operation,
					   void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAbrAdjustBuffers");

    MS_ASSERT(job_id == MS_JOB_ID_ABR_ADJUST_BUFFERS);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    ABRSRC_ASYNC_FILTER       *p_abrsrc = (ABRSRC_ASYNC_FILTER*)p_user_data;

    ITEM_VARIABLE    item_var;
    XULONG       buffer_size = 0;
    char        *buffer = NULL;

    XULONG       buffer_size_audio = 0;
    char        *buffer_audio = NULL;

    XULONG   num_bytes_removed_from_buffer;
    int      lcm;

    if((p_abrsrc->m_p_drm_client == NULL) && (p_abrsrc->m_p_drm_hardening_client == NULL))
    {
        p_abrsrc->m_decryption_restrictions.alignment = 1;
        p_abrsrc->m_decryption_restrictions.quantum = 1;
        XDEBUG_WARN1_0("No DRM in this chain, assuming alignment and DRM quantum of 1 byte");
    }

    if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
    {
        /* In Smooth Streaming, MS uses a CMD buffer for the DRM operations */
        buffer = p_abrsrc->m_cmd_buffer;
        buffer_size = p_abrsrc->m_cmd_buffer_size;
    }
    else
    {
        p_abrsrc->m_p_item->GetVariable(E_ITEM_VAR_TYPE_BUFFER,&item_var);

        if (MaxAsyncNetworkReaderObject > 1)
        {
            /*primary TS or Video TS*/
            buffer = p_abrsrc->m_abr_downloaded_entries[0].p_media_buffer;
            buffer_size = p_abrsrc->m_abr_downloaded_entries[0].media_buffer_length;
            /*Audio ES*/
            buffer_audio = p_abrsrc->m_abr_downloaded_entries[1].p_media_buffer;
            buffer_size_audio = p_abrsrc->m_abr_downloaded_entries[1].media_buffer_length;
        }
        else
        {   /*primary TS or Video TS*/
            buffer = p_abrsrc->m_abr_downloaded_entries[0].p_media_buffer;
            buffer_size = p_abrsrc->m_abr_downloaded_entries[0].media_buffer_length;
        }

    }

    /* adjust the start address of the buffer to be aligned with DRM restrictions
       and also adjust the size to be algined with the quantum */

    if (MaxAsyncNetworkReaderObject > 1)
    {
        XDEBUG_TRACE1_2("going to adjust the buffers - "
                        "current buffer audio address is %x, "
                        "buffer audio size is - %lu",
                        buffer_audio ,
                        buffer_size_audio);
    }

    XDEBUG_TRACE1_4("going to adjust the buffers - "
                    "current buffer address is %x, "
                    "buffer size is - %lu, "
                    " alignment is %d,"
                    " quantum is %d" ,
                    buffer ,
                    buffer_size,
                    p_abrsrc->m_decryption_restrictions.alignment,
                    p_abrsrc->m_decryption_restrictions.quantum);

    lcm = MSUTILS::Lcm(188, p_abrsrc->m_decryption_restrictions.alignment);
    if(lcm != 0)
    {
        /* this is the number of bytes we need to add to the begining of the buffer so it will be aligned to the right alignment*/

        /* the calculation is -
           first we check how many bytes will remain if we divide the buffer address by the aligment
           then we substract that from the alignment in order to get how many bytes we'll need to add
           to the beggining of the buffer so it will be aligned
           and finally we check what will be the remain if we divide it by the alignment to make sure we don't substrat an entire alignment
        */
#ifdef ENABLE_LP64_SUPPORT
        num_bytes_removed_from_buffer = ((lcm - ((uintptr_t)buffer % lcm)) % lcm);
#else
        num_bytes_removed_from_buffer = ((lcm - ((unsigned int)buffer % lcm)) % lcm);
#endif /*ENABLE_LP64_SUPPORT*/

        /* we can't remove more bytes from the buffer than its original size */
        MS_ASSERT(num_bytes_removed_from_buffer < buffer_size);

        XDEBUG_TRACE1_1("num of bytes to add to the beggining of the buffer is %d", num_bytes_removed_from_buffer);

        buffer += num_bytes_removed_from_buffer;
        buffer_size -= num_bytes_removed_from_buffer;

        if (MaxAsyncNetworkReaderObject > 1)
        {
#ifdef ENABLE_LP64_SUPPORT
            num_bytes_removed_from_buffer = ((lcm - ((uintptr_t)buffer_audio % lcm)) % lcm);
#else
            num_bytes_removed_from_buffer = ((lcm - ((unsigned int)buffer_audio % lcm)) % lcm);
#endif /*ENABLE_LP64_SUPPORT*/
            /* we can't remove more bytes from the buffer than its original size */
            MS_ASSERT(num_bytes_removed_from_buffer < buffer_size);

            XDEBUG_TRACE1_1("num of bytes to add to the beggining of the audio buffer is %d", num_bytes_removed_from_buffer);

            buffer_audio += num_bytes_removed_from_buffer;
            buffer_size_audio -= num_bytes_removed_from_buffer;
        }
    }

    if( p_abrsrc->m_decryption_restrictions.quantum != 0)
    {
        buffer_size -= (buffer_size % MSUTILS::Lcm(188, p_abrsrc->m_decryption_restrictions.quantum));
        XDEBUG_TRACE1_2 ("new buffer address is %x new buffer size is %lu", buffer, buffer_size);

        if (MaxAsyncNetworkReaderObject > 1)
        {
            buffer_size_audio -= (buffer_size_audio % MSUTILS::Lcm(188, p_abrsrc->m_decryption_restrictions.quantum));
            XDEBUG_TRACE1_2 ("new buffer audio address is %x new buffer audio size is %lu",buffer_audio, buffer_size_audio);
        }
    }

    if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
    {
        p_abrsrc->m_cmd_buffer = buffer;
        p_abrsrc->m_cmd_buffer_size = buffer_size;
    }
    else
    {

        if (MaxAsyncNetworkReaderObject > 1)
        {
            p_abrsrc->m_abr_downloaded_entries[0].p_media_buffer = buffer;
            p_abrsrc->m_abr_downloaded_entries[0].media_buffer_length = buffer_size ;
            p_abrsrc->m_abr_downloaded_entries[1].p_media_buffer = buffer_audio;
            p_abrsrc->m_abr_downloaded_entries[1].media_buffer_length = buffer_size_audio ;
        }
        else
        {
            p_abrsrc->m_abr_downloaded_entries[0].p_media_buffer = buffer;
            p_abrsrc->m_abr_downloaded_entries[0].media_buffer_length = buffer_size ;
        }
    }
    p_abrsrc->m_p_item->JobDone((uint32_t)MS_JOB_ID_ABR_ADJUST_BUFFERS, MS_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
MS_COMPONENT_TYPE ABRSRC_ASYNC_FILTER::AbrStreamType2MsStreamType(ABR_STREAM_TYPE abr_stream_type)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrStreamType2MsStreamType");

    switch(abr_stream_type)
    {
	case ABR_STREAM_AUDIO:
	    return MS_COMPONENT_AUDIO;
	case ABR_STREAM_VIDEO:
	    return MS_COMPONENT_VIDEO;
	case ABR_STREAM_SUBTITLE:
	    return  MS_COMPONENT_SUBTITLES;
	default:
	    MS_ASSERT_ZERO("unexpected ABR stream type");
	    break;
    }

    /* shouldn't reach here */
    return MS_COMPONENT_TYPE_INVALID;
}

/*---------------------------------------------------------------------------*/
MS_COMPONENT_ENCODING_TYPE ABRSRC_ASYNC_FILTER::FourCC2MsEncodingType(const char *p_fourcc)
{
    XDEBUG_DEFINE_FUNC_INFO("FourCC2MsEncodingType");

    /* fourcc length is only 4 chars by definition. we're allocating another byte for null terminator */
    char fourcc_string[5];

    memcpy(&fourcc_string, p_fourcc, 4);
    /* adding null terminator */
    fourcc_string[4] = 0;

    XDEBUG_TRACE1_1("fourcc_string=%s", fourcc_string);

    if((strcmp(fourcc_string,"H264") == 0) || (strcmp(fourcc_string,"AVC1") == 0))
    {
	return MS_COMPONENT_ENC_VIDEO_MPEG4;
    }
    else if(strcmp(fourcc_string,"WVC1") == 0)
    {
	XDEBUG_WARN1_0("currently MS doesn't support OTT for VC1 video codec!!");
	/* we do not assert - only warn. The file may contain streams we aren't supporting.
	   It's up to the upper layers to decide what to do.*/
	return MS_COMPONENT_ENC_VIDEO_VC1;
    }
    else
    {
	/* commecnt for clock work*/
        MS_ASSERT_ZERO("unsupported video type");
	    }

    MS_ASSERT_ZERO("didn't find matching for the given fourCC value!!");
    return MS_COMPONENT_ENC_TYPE_INVALID;
}

/*---------------------------------------------------------------------------*/
MS_COMPONENT_ENCODING_TYPE ABRSRC_ASYNC_FILTER::AudioTag2MsStreamType(XULONG audio_tag)
{
    XDEBUG_DEFINE_FUNC_INFO("AudioTag2MsStreamType");

    XDEBUG_TRACE1_1("audio_tag=%d",audio_tag);

    switch (audio_tag)
    {
	case 255:
	    return MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
	case 353:
	    return MS_COMPONENT_ENC_AUDIO_WMA_PRO;
	case 1:
	    return MS_COMPONENT_ENC_AUDIO_PCM;
	default:
	    XDEBUG_WARN1_1("unknown audio tag %d",audio_tag);
	    break;
    }

    MS_ASSERT_ZERO("didn't find matching for the given audio tag value!!");
    return MS_COMPONENT_ENC_TYPE_INVALID;
}


/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::StartDecoderIfBufferIsFull()
{
    DW_START_PARAMS decoder_starter_input_params[3];
    int num_decoders = 0;
    /* request decoder starter to start the decoder in case there is no space in the decoders even if fisrt burst weasn't delivered yet */
    m_decoders_requested_to_start_if_full = XTRUE;
    num_decoders = PrepareDecoderStarterParams(decoder_starter_input_params);
    m_decoder_starter.StartListenDecoderBufferFullEvent(decoder_starter_input_params, num_decoders);
}

/*---------------------------------------------------------------------------*/
int ABRSRC_ASYNC_FILTER::PrepareDecoderStarterParams(DW_START_PARAMS *decoder_starter_input_params)
{

    XDEBUG_DEFINE_FUNC_INFO("PrepareStartMachineInput");

    XBOOL	has_video     = (m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_VIDEO) ? XTRUE : XFALSE;
    XBOOL	has_audio     = (m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_AUDIO) ? XTRUE : XFALSE;
    XBOOL	has_subtitles = (m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_SUBTITLES) ? XTRUE : XFALSE;

    int num_of_active_decoders = 0;

    if(has_video)
    {
	XDEBUG_TRACE1_0("has video");
	decoder_starter_input_params[num_of_active_decoders].p_decoder_writer      =   (DECODER_WRITER_FILTER*)m_p_video_dest->DestPushCast2Filter();
	decoder_starter_input_params[num_of_active_decoders].type                  =   MS_COMPONENT_VIDEO;
	decoder_starter_input_params[num_of_active_decoders].requested_speed       =   1000;
	decoder_starter_input_params[num_of_active_decoders].decoder_speed         =   1000;

	decoder_starter_input_params[num_of_active_decoders].should_wait_for_write =   XFALSE;

	num_of_active_decoders++;
    }
    if(has_audio)
    {
	XDEBUG_TRACE1_0("has audio");
	decoder_starter_input_params[num_of_active_decoders].p_decoder_writer      =   (DECODER_WRITER_FILTER*)( m_p_audio_dest->DestPushCast2Filter());
	decoder_starter_input_params[num_of_active_decoders].type                  =   MS_COMPONENT_AUDIO;
	decoder_starter_input_params[num_of_active_decoders].decoder_speed         =   1000;
	decoder_starter_input_params[num_of_active_decoders].requested_speed       =   1000;

	decoder_starter_input_params[num_of_active_decoders].should_wait_for_write =   XFALSE;

	num_of_active_decoders++;
    }

    if(has_subtitles)
    {
	XDEBUG_TRACE1_0("has subtitles");
	decoder_starter_input_params[num_of_active_decoders].p_decoder_writer      =   (DECODER_WRITER_FILTER*)(m_p_subtitles_dest->DestPushCast2Filter());
	decoder_starter_input_params[num_of_active_decoders].type                  =   MS_COMPONENT_SUBTITLES;
	decoder_starter_input_params[num_of_active_decoders].decoder_speed         =   1000;
	decoder_starter_input_params[num_of_active_decoders].requested_speed       =   1000;

	decoder_starter_input_params[num_of_active_decoders].should_wait_for_write =   XFALSE;

	num_of_active_decoders++;
    }

    return num_of_active_decoders;
}


/*---------------------------------------------------------------------------*/
void ABRSRC_ASYNC_FILTER::AbrLogger(const char *file,
			      const int   line,
			      const int   logLevel,
			      const char *logEntry)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrLogger");

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    char abr_log_level[10];

    switch(logLevel)
    {
	case ABR_LOG_ERROR:
	    sprintf(abr_log_level, "%s", "ERROR");
	    break;
	case ABR_LOG_WARNING:
	    sprintf(abr_log_level, "%s", "WARNING");
	    break;
	case ABR_LOG_MILESTONE:
	    sprintf(abr_log_level, "%s", "MILESTONE");
	    break;
	case ABR_LOG_MESSAGE:
	    sprintf(abr_log_level, "%s", "MESSAGE");
	    break;
	case ABR_LOG_TRACE:
	    sprintf(abr_log_level, "%s", "TRACE");
	    break;
	default:
	    MS_ASSERT_ZERO("unknown ABR debug level");
	    sprintf(abr_log_level, "%s", "UNKNOWN");
    }

    XDEBUG_TRACE1_4("--ABR_LIB-- %s-%s L-%d %s", abr_log_level, file, line, logEntry);
#endif

    return;
}

MS_STATUS ABRSRC_ASYNC_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;

#ifdef ENABLE_SMOOTH_STREAMING
    /* load MinBufferedBytesForStartPumping */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	"SmoothStreamingBufferSize",
	&SmoothStreamingBufferSize);
    XDEBUG_TRACE1_1("SmoothStreamingBufferSize=%lu", SmoothStreamingBufferSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	"SmoothStreamingDownloadBufferSize",
	&SmoothStreamingDownloadBufferSize);
    XDEBUG_TRACE1_1("SmoothStreamingDownloadBufferSize=%lu", SmoothStreamingDownloadBufferSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

	ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	    "MaxAsyncNetworkReaderObject",
	    &MaxAsyncNetworkReaderObject);
	XDEBUG_TRACE1_1("MaxAsyncNetworkReaderObject=%lu", MaxAsyncNetworkReaderObject);
	MS_ASSERT(MaxAsyncNetworkReaderObject <= MAX_ASYNC_DOWNLOAD_SESSION);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	    "MaxIframesToInjectInHLSTrickModes",
	    &MaxIframesToInjectInHLSTrickModes);

	if (MaxIframesToInjectInHLSTrickModes <= 0)
	{
	    MS_ASSERT(MaxIframesToInjectInHLSTrickModes <= 0);
	    MaxIframesToInjectInHLSTrickModes = 2; //defualt if 0 or negative
	}

    XDEBUG_TRACE1_1("MaxIframesToInectInHLSTrickModes=%lu", MaxIframesToInjectInHLSTrickModes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


	ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	    "MinHorizontalResInHLS",
	    &MinHorizontalResInHLS);

	ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	    "MaxHorizontalResInHLS",
	    &MaxHorizontalResInHLS);

	ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	    "MinVerticalResInHLS",
	    &MinVerticalResInHLS);

	ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	    "MaxVerticalResInHLS",
	    &MaxVerticalResInHLS);

        ms_status = CONFIG_MGR_GetValueSignedInt32(
            "AbrAfterChangeTuneTime",
            &AbrAfterChangeTuneTime);

XDEBUG_EXIT_POINT:
    return ms_status;
}

#ifdef ALTERNATE_AUDIO_SUPPORT
uint16_t ABRSRC_ASYNC_FILTER::GetAlternateAudioPid(XULONG stream_id)
{
    uint16_t pid_used = 0;

    /*Need to use the same pid used for the raising the PMT */
    for(int idx=0;idx < m_alt_audio_info.num_components;idx++)
    {
        if(m_alt_audio_info.audio_detail[idx].stream_id == stream_id)
        {
            pid_used = m_alt_audio_info.audio_detail[idx].dummy_audio_pid;
            break;

        }
    }
    return pid_used;
}

void ABRSRC_ASYNC_FILTER::AbrTriggerStreamRefreshAudio(_in_ uint32_t stream_id)
{

    XDEBUG_DEFINE_FUNC_INFO("AbrTriggerStreamRefreshAudio");

    ABR_CALL_REQUEST    abr_call_req;
    XDEBUG_TRACE1_1("Triggering Stream Refresh for stream ID %x",stream_id);

    m_audio_stream_id = stream_id;
    m_abr_components_bitmask = NON_TS_ABR_COMPONENT_TYPE_AUDIO;
    abr_call_req.type           = ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH;
    abr_call_req.abr_session        = m_abr_session;
    abr_call_req.is_part_of_job         = XFALSE;
    abr_call_req.is_notification_needed = XFALSE;
    SendCommandToAbr(&abr_call_req);
}

void ABRSRC_ASYNC_FILTER::AbrTriggerStreamResetAudio(void)
{

    XDEBUG_DEFINE_FUNC_INFO("AbrTriggerStreamResetAudio");
    ABR_CALL_REQUEST       abr_call_req;
    m_audio_stream_id = -1;

    m_abr_components_bitmask = NON_TS_ABR_COMPONENT_TYPE_AUDIO;
    abr_call_req.type                   = ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH;
    abr_call_req.abr_session            = m_abr_session;
    abr_call_req.is_part_of_job          = XFALSE;
    abr_call_req.is_notification_needed = XFALSE;
    SendCommandToAbr(&abr_call_req);
}

void ABRSRC_ASYNC_FILTER::IsAlternateaudio(_in_ uint32_t pid,_out_ XBOOL *is_alt_audio,_out_ uint32_t *stream_id  )
{
    XDEBUG_DEFINE_FUNC_INFO("IsAlternateaudio");

    MS_ALTERNATE_AUDIO_INFO alt_audio;

    XDEBUG_TRACE1_1("Checking the Alternate Audio for the PID 0x%x ",pid );

    XDEBUG_TRACE1_1("alt_audio.num_components %d", m_alt_audio_info.num_components );

    for(int idx=0;idx < m_alt_audio_info.num_components;idx ++)
    {
        XDEBUG_TRACE1_2("selectionProperties %d, PID 0x%x",
                        m_alt_audio_info.audio_detail[idx].selection_properties, m_alt_audio_info.audio_detail[idx].dummy_audio_pid );
        /*To Make sure PID is not in main TS */
        if(!(m_alt_audio_info.audio_detail[idx].selection_properties & ABR_MEDIA_SELECTION_DEFAULT) )
        {
            if(m_alt_audio_info.audio_detail[idx].dummy_audio_pid == pid)
            {
                *is_alt_audio = XTRUE;
                *stream_id = m_alt_audio_info.audio_detail[idx].stream_id;

                XDEBUG_TRACE1_1("Alternate Audio Was selected stream id 0x%x ",m_alt_audio_info.audio_detail[idx].stream_id );
                break;
            }
        }
    }
}

void  ABRSRC_ASYNC_FILTER::AbrTriggerHandleRefeshStream(_in_ uint32_t audio_pid, ABRSRC_UPDATE_REFRESH_STREAM refresh_notification_cb)
{
    XBOOL is_alt_audio = XFALSE;
    uint32_t    stream_id = 0;

    if(m_alt_audio_info.num_components > 0)
    {
        IsAlternateaudio(audio_pid, &is_alt_audio,&stream_id);

        if(is_alt_audio == XTRUE)
        {
            /*Need to raise Trigger refresh Call with ABR*/
            AbrTriggerStreamRefreshAudio(stream_id);
        }
        else
        {
            /*Resetting the Selection */
            AbrTriggerStreamResetAudio();
        }
        //TODO: FIXME: Searchforthis: This notification should not be sent from here. It should be sent when action is done.
        refresh_notification_cb(m_p_item,MS_STATUS_OK);
    }
    else /* no alternate stream is present, perhaps HLSv3 asset  */
    {
        refresh_notification_cb(m_p_item,MS_STATUS_OK);
    }
}

void  ABRSRC_ASYNC_FILTER::HandleMakeESToTSEvent(ABR_DELIVERY_DATA    *abr_delivery_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMakeESToTSEvent");
    XDEBUG_TRACE1_0("HandleMakeESToTSEvent");
    THREAD_POOL_SwitchToThread(TSPacketizationThreadPoolCallback,
                               E_THREAD_POOL_TYPE_TS_PACKETIZATION_WT,
                               this,
                               abr_delivery_data,
                               sizeof(ABR_DELIVERY_DATA),
                               MSTSUTILS_TSPacketizationOperationToString(E_TS_PACKETIZATION_OP_MAKE_TS));

    return;
}
void ABRSRC_ASYNC_FILTER::TSPacketizationThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TSPacketizationThreadPoolCallback");
    ABR_DELIVERY_DATA   *p_req;
    NFY_ABR_REQUEST      switch_to_event_mgr_req;
    ABRSRC_ASYNC_FILTER   *p_abrsrc;
    int64_t     pes_packet_pts   = 0;
    XULONG       data_length = 0;
    uint16_t audio_pid_used = 0;


    p_req    = (ABR_DELIVERY_DATA*)nfy_data.nfy_requested_data.p_arg;
    p_abrsrc = (ABRSRC_ASYNC_FILTER*)nfy_data.nfy_requested_data.p_user_data;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
              sizeof(ABR_DELIVERY_DATA));


    audio_pid_used = p_abrsrc->GetAlternateAudioPid(p_req->u.pes_info.stream_id);

    /*Check whether Data was sent in TS format */
    if(p_req->p_data[0] == 0x47 &&  p_req->p_data[188] == 0x47)
    {
        /*Need to restamp the PID */
        MSTSUTILS_RestampAllPidsInTs(p_req->p_data,p_req->data_length,audio_pid_used);

        /*Deliver The Data */
        switch_to_event_mgr_req.type = NFY_ABR_RESPONSE_TS_READY;
        switch_to_event_mgr_req.is_part_of_job = XFALSE;
        switch_to_event_mgr_req.u.abr_delivery_data.data_length = p_req->data_length;
        switch_to_event_mgr_req.u.abr_delivery_data.delivery_type = p_req->delivery_type;
        switch_to_event_mgr_req.u.abr_delivery_data.p_data = p_req->p_data;
        switch_to_event_mgr_req.u.abr_delivery_data.stream_flags = p_req->stream_flags;

        EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
                              p_abrsrc,
                              &switch_to_event_mgr_req,
                              sizeof(NFY_ABR_REQUEST));

        XDEBUG_TRACE1_0("TSPacketization done");
    }
    else
    {
#ifdef DUMP_AUDIO_TS_DATA
        int res;
        /* writing the data to file on NFS just for debugging */
        res = write(p_abrsrc->audio_file_fd_for_es, p_req->p_data, p_req->data_length);
        XDEBUG_TRACE1_1("DUMP_AUDIO_ES_DATA %d bytes were writen to the AudioESDUMP file", res);
#endif
        XDEBUG_TRACE1_0("push altarnate audio stream");
        /* if the PTS is invalid than it's indication that we're not in start of frame and PTS is not needed in the PES header */

        if((XULONG)MSUTILS::XI64Hi(&p_req->u.pes_info.pts) == 0x80000000)
        {
            XDEBUG_TRACE1_0("no need of PTS in the PES header");
        }
        else
        {
            XDEBUG_TRACE1_0("PTS is needed in the PES header");
            /* converting XI64 to int64 */
            pes_packet_pts = 0;
            pes_packet_pts = MSUTILS::XI64Hi(&p_req->u.pes_info.pts);
            pes_packet_pts = pes_packet_pts << 32;  /* shifting the xulong (4 bytes) 32 times to locate it in the upper 32 bits of pts_90_khz */
            pes_packet_pts |= MSUTILS::XI64Low(&p_req->u.pes_info.pts);
        }

        memset(p_abrsrc->m_audio_ts_buffer,0,ASYNC_DOWNLOAD_AUDIO_BUFFER_SIZE);
        data_length = MSTSUTILS_ProcessBuffer(p_req->p_data,
                                              p_req->data_length,
                                              pes_packet_pts,
                                              p_abrsrc->m_audio_ts_buffer,
                                              audio_pid_used,
                                              p_abrsrc->m_should_use_abr_pts,
                                              IS_SECURE(m_p_item));

        p_abrsrc->m_should_use_abr_pts = XFALSE;

#ifdef DUMP_AUDIO_TS_DATA
        /* writing the data to file on NFS just for debugging */
        res = write(p_abrsrc->audio_file_fd_for_ts, p_abrsrc->m_audio_ts_buffer, data_length);
        XDEBUG_TRACE1_1("DUMP_AUDIO_TS_DATA %d bytes were writen to the AudioTSDUMP file", res);
#endif
        /*data goes to demux must be in quantum of packet size */
        MS_ASSERT((data_length % 188) == 0);

        switch_to_event_mgr_req.type = NFY_ABR_RESPONSE_TS_READY;
        switch_to_event_mgr_req.is_part_of_job = XFALSE;
        switch_to_event_mgr_req.u.abr_delivery_data.data_length = data_length;
        switch_to_event_mgr_req.u.abr_delivery_data.delivery_type = p_req->delivery_type;
        switch_to_event_mgr_req.u.abr_delivery_data.p_data = p_abrsrc->m_audio_ts_buffer;
        switch_to_event_mgr_req.u.abr_delivery_data.stream_flags = p_req->stream_flags;

        EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
                              p_abrsrc,
                              &switch_to_event_mgr_req,
                              sizeof(NFY_ABR_REQUEST));

        XDEBUG_TRACE1_0("TSPacketization done");
    }
}
#endif /* ALTERNATE_AUDIO_SUPPORT */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
 /*---------------------------------------------------------------------------*/
const char *ABRSRC_ASYNC_FILTER::AbrSrcPumpStateToString(
    _in_ PUMP_FSM_STATE pump_fsm_state)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrSrcPumpStateToString");

    switch (pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_INVALID:
	    return "E_PUMP_FSM_STATE_INVALID";
	case E_PUMP_FSM_STATE_IDLE:
	    return "E_PUMP_FSM_STATE_IDLE";
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	    return "E_PUMP_FSM_STATE_UNDERFLOW_IDLE";
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	    return "E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ";
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	    return "E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ";
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	    return "E_PUMP_FSM_STATE_WAIT_SET_POSITION";
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	    return "E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ";
	case E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    return"E_PUMP_FSM_STATE_SET_SPEED_TRANSITION";
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    return "E_PUMP_FSM_STATE_STEPPING_IFRAME";
	case  E_PUMP_FSM_STATE_LAST:
	    return " E_PUMP_FSM_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid Pumping fsm state ");
    return "Illegal FSM_STATE";
}

/*---------------------------------------------------------------------------*/
const char *ABRSRC_ASYNC_FILTER::AbrSrcPumpFsmEventToString(
    _in_ PUMP_FSM_EVENT pump_fsm_event)

/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrSrcPumpFsmEventToString");

    switch (pump_fsm_event)
    {
	case E_PUMP_FSM_EVENT_INVALID:
	    return "E_PUMP_FSM_EVENT_INVALID";
	case E_PUMP_FSM_EVENT_ABR_DATA_DELIVERY:
	    return "E_PUMP_FSM_EVENT_ABR_DATA_DELIVERY";
	case E_PUMP_FSM_EVENT_RENDER_DATA:
	    return "E_PUMP_FSM_EVENT_RENDER_DATA";
	case E_PUMP_FSM_EVENT_DATA_WAS_READ:
	    return "E_PUMP_FSM_EVENT_DATA_WAS_READ";
	case E_PUMP_FSM_EVENT_UNDERFLOW:
	    return "E_PUMP_FSM_EVENT_UNDERFLOW";
	case E_PUMP_FSM_EVENT_SET_POSITION:
	    return "E_PUMP_FSM_EVENT_SET_POSITION";
	case E_PUMP_FSM_EVENT_SET_SPEED:
	    return "E_PUMP_FSM_EVENT_SET_SPEED";
	case E_PUMP_FSM_EVENT_SET_SPEED_DONE:
	    return "E_PUMP_FSM_EVENT_SET_SPEED_DONE";
	case E_PUMP_FSM_EVENT_ABR_STARTED:
	    return "E_PUMP_FSM_EVENT_ABR_STARTED";
	case E_PUMP_FSM_EVENT_ABR_STOPPED:
	    return "E_PUMP_FSM_EVENT_ABR_STOPPED";
	case E_PUMP_FSM_EVENT_FRAME_DECODED:
	    return "E_PUMP_FSM_EVENT_FRAME_DECODED";
	case E_PUMP_FSM_EVENT_LAST:
	    return "E_PUMP_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid Pumping fsm event ");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *ABRSRC_ASYNC_FILTER::AbrStreamingMode2String(_in_ MS_ABR_STREAMING_MODE ms_abr_streaming_mode)

/*!<
  \Description: translate abr streaming mode to string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrStreamingMode2String");

    switch (ms_abr_streaming_mode)
    {
	case MS_ABR_STREAMING_MODE_INVALID:
	    return "MS_ABR_STREAMING_MODE_INVALID";
	case MS_ABR_STREAMING_MODE_NDS_ABR:
	    return "MS_ABR_STREAMING_MODE_NDS_ABR";
	case MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK:
	    return "MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK";
	case MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    return "MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD";
	case MS_ABR_STREAMING_MODE_LAST:
	    return "MS_ABR_STREAMING_MODE_LAST";
    }

    MS_ASSERT_ZERO("Invalid abr streaming mode ");
    return "Illegal ABr streaming mode";
}

/*---------------------------------------------------------------------------*/
const char *ABRSRC_ASYNC_FILTER::SpeedTransitionTypeToString(_in_ SPEED_TRANSITION_TYPE transition_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SpeedTransitionTypeToString");
    switch(transition_type)
    {
	case SPEED_TRANSITION_TYPE_INVALID:
	    return "SPEED_TRANSITION_TYPE_INVALID";
	case SPEED_TRANSITION_TYPE_NO_CHANGE:
	    return "SPEED_TRANSITION_TYPE_NO_CHANGE";
	case SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL:
	    return "SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL";
	case SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE:
	    return "SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE";
	case SPEED_TRANSITION_TYPE_ANY_TO_TM:
	    return "SPEED_TRANSITION_TYPE_ANY_TO_TM";
	case SPEED_TRANSITION_TYPE_TM_TO_NORMAL:
	    return "SPEED_TRANSITION_TYPE_TM_TO_NORMAL";
	case SPEED_TRANSITION_TYPE_TM_TO_PAUSE:
	    return "SPEED_TRANSITION_TYPE_TM_TO_PAUSE";
	case SPEED_TRANSITION_TYPE_LAST:
	    return "SPEED_TRANSITION_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid speed transition type ");
    return "Illegal speed transition type";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*---------------------------------------------------------------------------*/
const char *ABRSRC_ASYNC_FILTER::AbrCallToString(_in_ ABR_CALL_REQUEST_TYPE  abr_command_type)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrCallToString");

    switch (abr_command_type)
    {
	case ABR_CALL_REQUEST_TYPE_INVALID:
	    return "ABR_CALL_REQUEST_TYPE_INVALID";
	case ABR_CALL_REQUEST_TYPE_CREATE_SESSION:
	    return "ABR_CALL_REQUEST_TYPE_CREATE_SESSION";
	case ABR_CALL_REQUEST_TYPE_SET_URI:
	    return "ABR_CALL_REQUEST_TYPE_SET_URI";
	case ABR_CALL_REQUEST_TYPE_START_SESSION:
	    return "ABR_CALL_REQUEST_TYPE_START_SESSION";
	case ABR_CALL_REQUEST_TYPE_SET_SPEED:
	    return "ABR_CALL_REQUEST_TYPE_SET_SPEED";
	case ABR_CALL_REQUEST_TYPE_SET_POSITION:
	    return "ABR_CALL_REQUEST_TYPE_SET_POSITION";
	case ABR_CALL_REQUEST_TYPE_GET_POSITION:
	    return "ABR_CALL_REQUEST_TYPE_GET_POSITION";
	case ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH:
	    return "ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH";
	case ABR_CALL_REQUEST_TYPE_UNDERFLOW_NOTIFICATION:
	    return "ABR_CALL_REQUEST_TYPE_UNDERFLOW_NOTIFICATION";
	case ABR_CALL_REQUEST_TYPE_STOP:
	    return "ABR_CALL_REQUEST_TYPE_STOP";
	case ABR_CALL_REQUEST_TYPE_DESTROY_SESSION:
	    return "ABR_CALL_REQUEST_TYPE_DESTROY_SESSION";
	case ABR_CALL_REQUEST_TYPE_NOTIFY_PREPROCESS_DONE:
	    return "ABR_CALL_REQUEST_TYPE_NOTIFY_PREPROCESS_DONE";
	case ABR_CALL_REQUEST_TYPE_DESTROY_SESSION_AFTER_ASYNC_STOP:
	    return "ABR_CALL_REQUEST_TYPE_DESTROY_SESSION_AFTER_ASYNC_STOP";
	case ABR_CALL_REQUEST_TYPE_TRIGGER_SUBCHANNELS_REFRESH:
	    return "ABR_CALL_REQUEST_TYPE_TRIGGER_SUBCHANNELS_REFRESH";
	case ABR_CALL_REQUEST_TYPE_LAST:
	    return "ABR_CALL_REQUEST_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid abr call ");
    return "Illegal ABR call!!";
}
/*---------------------------------------------------------------------------*/
const char *ABRSRC_ASYNC_FILTER::AbrHTTPCallToString(_in_ ABR_HTTP_CALL_REQUEST_TYPE  abr_command_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrHTTPCallToString");

    switch (abr_command_type)
    {
	case ABR_HTTP_CALL_REQUEST_TYPE_INVALID:
	    return "ABR_HTTP_CALL_REQUEST_TYPE_INVALID";
	case ABR_HTTP_CALL_REQUEST_TYPE_RESPONSE_RECEIVED:
	    return "ABR_HTTP_CALL_REQUEST_TYPE_RESPONSE_RECEIVED";
	case ABR_HTTP_CALL_REQUEST_TYPE_TRANSFER_COMPLETED:
	    return "ABR_HTTP_CALL_REQUEST_TYPE_TRANSFER_COMPLETED";
	case ABR_HTTP_CALL_REQUEST_TYPE_DATA_RECEIVED:
	    return "ABR_HTTP_CALL_REQUEST_TYPE_DATA_RECEIVED";
	case ABR_HTTP_CALL_REQUEST_TYPE_OBJECT_DATA_FREED:
	    return "ABR_HTTP_CALL_REQUEST_TYPE_OBJECT_DATA_FREED";
	case ABR_HTTP_CALL_REQUEST_TYPE_LAST:
	    return "ABR_HTTP_CALL_REQUEST_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid abr call ");
    return "Illegal ABR call!!";
}

const char *ABRSRC_ASYNC_FILTER::AbrDownloaderNfyInfoTagToString(_in_ ABR_DOWNLOADER_NFY_INFO_TYPE	tag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrDownloaderNfyInfoTagToString");
    switch (tag)
    {
	case E_ABR_DOWNLOADER_NFY_TYPE_INVALID:
	    return "E_ABR_DOWNLOADER_NFY_TYPE_INVALID";
	case E_ABR_DOWNLOADER_NFY_TYPE_SESSION_OPENED:
	    return "E_ABR_DOWNLOADER_NFY_TYPE_SESSION_OPENED";
	case E_ABR_DOWNLOADER_NFY_TYPE_HTTP_REQUEST_DONE:
	    return "E_ABR_DOWNLOADER_NFY_TYPE_HTTP_REQUEST_DONE";
	case E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED:
	    return "E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED";
	case E_ABR_DOWNLOADER_NFY_TYPE_FREE_OBJECT_DONE:
	    return "E_ABR_DOWNLOADER_NFY_TYPE_FREE_OBJECT_DONE";
	case E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE:
	    return "E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE";
	case E_ABR_DOWNLOADER_NFY_TYPE_SESSION_CLOSED:
	    return "E_ABR_DOWNLOADER_NFY_TYPE_SESSION_CLOSED";
	case E_ABR_DOWNLOADER_NFY_TYPE_LAST:
	    return "E_ABR_DOWNLOADER_NFY_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid abr call ");
    return "Illegal ABR call!!";
}

