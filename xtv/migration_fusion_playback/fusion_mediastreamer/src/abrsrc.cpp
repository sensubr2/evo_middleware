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

/** @addtogroup abr_src abr_src
 * @{
 */
/**
 * 
 * @file   abr_src.cpp
 * @author Amiel Fisher
 * @date   Thu Feb 17 11:54:26 2011
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/abr_src.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

/* system include files */
#include <string.h>    /* for using the 'memset' function */

/* project include files */
extern "C" 
{
#include "ms_port.h" /* for msync */
#include "ms_xdebug.h"
#include "graphs.h"
#include "config_mgr.h"
#include "msm_common.h"
#include "msm_abr_storage.h"
}

#include "timer.hpp"
#include "event_mgr.hpp"
#include "memory_mgr.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#include "item.hpp"
#include "abrsrc.hpp"
#include "ms_common.hpp"
#ifdef ENABLE_SMOOTH_STREAMING
#include "dli_server.hpp"
#endif
#include "cmd_manager.hpp"

#ifdef ABR_EVOLUTIOIN_TYPE	       
#include "flm_net_layer.hpp"
#elif defined (ABR_FUSION_TYPE)
#include "fusion_http_net_layer.hpp"
#endif

#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
#include "drm_vgc_client.hpp"
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA || DRM_MS_PLAYREADY */

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ABR_SRC_FILE_ID, "ABR_SRC");


#define RETRIEVE_PTS_INTERVAL 100 /* each RETRIEVE_PTS_INTERVAL milli secoonds this filter will retrieve PTS from the drivers */
 
#define CHUNK_DOWNLOAD_TIMEOUT 2000

#define FIRST_BURST_IN_MILLI 2000

#define DELAY_START_IN_MILLI 500

#define MAX_CHUNK_DONLOAD_INTERNAL_RETRY 3

#define ILEGAL_CHUNK_SIZE -1

/* Macro to convert subchannel rate in Kbps to bps for diagnostic reporting. */
#define MS_ABR_SUBCHANNEL_BPS(x) ((x) * 1000U)

/* This union shall contain all types inheriting from NET_LAYER that this
   filter shall use. */
typedef union
{
#ifdef ABR_EVOLUTIOIN_TYPE	       
    unsigned char flm_network_reader[sizeof(FLM_NET_LAYER)];
#elif defined ABR_FUSION_TYPE	       
    unsigned char fusion_http_network_reader[sizeof(FUSION_HTTP_NET_LAYER)];
#endif
}NETSRC_MAX_NETWORK_READER_SIZE;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ABR_CALLBACKS 	ABRSRC_FILTER::AbrCallbacks;


/* values to be read from config file */
XULONG  ABRSRC_FILTER::SmoothStreamingBufferSize;
XULONG  ABRSRC_FILTER::SmoothStreamingDownloadBufferSize; 
XULONG  ABRSRC_FILTER::AbrTargetTuningTime;
char    ABRSRC_FILTER::AbrSessionDataPartitionName[MS_MAX_PARTITION_NAME_LENGTH];

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<< ABRSRC interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS ABRSRC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRSRC_Init");

    MS_STATUS ms_status = MS_STATUS_OK;
    
    /* load configuration from MS.CFG */
    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    memset(&AbrCallbacks, 0, sizeof(AbrCallbacks));
    /* setting the functions to be called back by ABR */
    AbrCallbacks._handleData 	       		  = ABRDataCallback;	
#ifdef ENABLE_SMOOTH_STREAMING
    AbrCallbacks._smoothStreaming._handlePes      = ABRHandlePesCallback; /* deliveres PES data, when the stream is non-TS (e.g smooth streaming) */
#endif
    AbrCallbacks._renderData                      = ABRRenderDataCallback;
    AbrCallbacks._startOfChunk 	       		  = ABRStartChunkCallback;
    AbrCallbacks._startOfContent       		  = ABRStartOfContentCallback;
    AbrCallbacks._endOfChunk 	       		  = ABREndChunkCallback;
    AbrCallbacks._statusCatcher        		  = ABRStatusCatcherCallback;    
    AbrCallbacks._network._startOfAssetDownload    = ABRStartOfAssetDownloadCallback;
    AbrCallbacks._handleIndexingRetrievalError = ABRPointerFileRetrivalError;
    AbrCallbacks._handleStreamingReady 		  = ABRStreamingReadyCallback;
    AbrCallbacks._handleDeliveryModeChangeCompleteNotification = ABRDeliveryModeChamgeCompletedCallback;
    AbrCallbacks._getLastDisplayPts    		  = ABRGetPTSCallBack;
    AbrCallbacks._refreshSubchannels   		  = ABRRefreshSubChannelsCallback;
    AbrCallbacks._handleDelayStart     		  = ABRHandleDelayStartCallback; /* supplies the ECM of chunk x+1 while delivering data from chunk x. 
									 in order ot have the CW ready ahead and avoid gliches at key period chane point */
    AbrCallbacks._handleInitialContentUnavailable = ABRChunkLossOnFirstChunkCallback;
    AbrCallbacks._endOfContent         	     	  = ABREndOfContentCallback;	/* EOF. Expected in case of VOD */
    AbrCallbacks._handleReviewBufferExpiring 	  = ABRHandleReviewBufferExpiringCallback;
    AbrCallbacks._handleStatistics 	     	  = ABRExposeStatusCallback;
    AbrCallbacks._refreshStreams                  = ABRRefreshStreamCallback; /* let MS the option to selecl the desired components from in the stream */
    AbrCallbacks._handleFlushCompleteNotification = ABRStopAsynchronousDone;
    
    AbrCallbacks._download._persistFullManifest             = ABRPersistFullManifestCallback; 
    AbrCallbacks._download._persistFullSegment              = ABRPersistFullSegmentCallback; 
    
        
    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK,
				  E_MS_FILTER_TYPE_ABRSRC,
				  HandlePrepareBufferJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_ABR_SESSION,
				  E_MS_FILTER_TYPE_ABRSRC,
				  HandleOpenABRSessionJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_ABR_URI,
				  E_MS_FILTER_TYPE_ABRSRC,
				  HandleSetAbrUriJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_ABR_SESSION,
				  E_MS_FILTER_TYPE_ABRSRC,
				  HandleStartABRSessionJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_ABR_ADJUST_BUFFERS,
				   E_MS_FILTER_TYPE_ABRSRC,
				   HandleAbrAdjustBuffers);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_UPDATE_INITIAL_FILE_OFFSET,
				  E_MS_FILTER_TYPE_ABRSRC,
				  HandleUpdateInitialFileOffsetJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_ALLOCATE_CMD_BUFFER,
				   E_MS_FILTER_TYPE_ABRSRC,
				   HandleAllocateCMDBufferJob);

#ifdef ABR_EVOLUTIOIN_TYPE	       
    FLM_NET_LAYER::Init();
#elif defined(ABR_FUSION_TYPE)
    FUSION_HTTP_NET_LAYER::Init();
#endif
    
    XDEBUG_TRACE3_0("init completed");
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void ABRSRC_FILTER::Term(void)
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
MS_STATUS ABRSRC_FILTER::DeclareMemory(int num_instances)
{
    MS_STATUS ms_status = MS_STATUS_OK;

    /* declaring the size of the bigest network reader object this filter uses */
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	sizeof(NETSRC_MAX_NETWORK_READER_SIZE), num_instances);
    
    /* allocating a memory for the pointer file buffer (can be very big [~200KB]for the binary pointer file for VOD)*/
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	POINTER_FILE_MAX_SIZE, num_instances);

#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined(DRM_MS_PLAYREADY)    
    ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(DRM_VGC_CLIENT), num_instances);
#endif 

#ifdef ENABLE_SMOOTH_STREAMING
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	SmoothStreamingBufferSize, num_instances);

    ms_status = MEMORY_MGR::DeclareNeededMemory(
	SmoothStreamingDownloadBufferSize, num_instances);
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
ABRSRC_FILTER::ABRSRC_FILTER(_in_ ITEM     *p_item) : MS_FILTER(p_item), MS_SRC_PUSH()
{

    XDEBUG_DEFINE_FUNC_INFO("ABRSRC_Construct");
    
    XDEBUG_TRACE3_0("in");

    XDEBUG_TRACE1_1("this=%x", this);

    m_type =     E_MS_FILTER_TYPE_ABRSRC;

    /* set the initial item */
    m_p_item = p_item;
    
    /* reset this object members */
    m_p_attached_dest  = (MS_DEST_PUSH*)NULL;
    m_p_video_dest     = (MS_DEST_PUSH*)NULL;
    m_p_audio_dest     = (MS_DEST_PUSH*)NULL;
    m_p_subtitles_dest = (MS_DEST_PUSH*)NULL;

    m_buffer_fsm_state 		    = E_BUFFER_FSM_STATE_WAIT_READ;
    m_pump_fsm_state   		    = E_PUMP_FSM_STATE_IDLE;
    m_pmt_fsm_state                 = E_PMT_FSM_STATE_STREAMING_NOT_READY;
    
    /* set initial values to this class memberts */
    m_ms_abr_streaming_mode            = MS_ABR_STREAMING_MODE_INVALID;
    m_current_downloaded_chunk_size = 0;
    m_total_downloaded_chunk_bytes  = 0;
    m_current_download_interval_size = 0;
    m_push_threshold   		    = 0;
    m_abr_session      		    = NULL;
    m_p_network_reader 		    = NULL;   
    m_p_network_reader_inplace      = NULL;
    m_p_pointer_file_buffer         = NULL;
    m_p_drm_client                  = NULL;
    m_p_aligned_pointer_file_buffer = NULL;      
    m_cmd_original_buffer           = NULL;
    m_cmd_buffer                    = NULL;
    m_cmd_buffer_size               = 0;
    m_should_flush_cmd_before_dma   = false;
    m_bytes_waiting_data_was_read   = 0;
    m_current_speed                 = 0;
    m_download_timeout              = CHUNK_DOWNLOAD_TIMEOUT;
    m_is_buffering_enabled          = XTRUE;
    m_is_downloading_pointer_file   = XFALSE;
    m_is_first_ecm_in_session 	    = XTRUE;	
    m_is_edge_of_content   	    = XFALSE;
    m_is_end_of_file       	    = XFALSE;
    m_is_content_scrambled 	    = XFALSE;
    m_is_tracking_underflow         = XFALSE;
    m_destroying_session            = XFALSE;
    m_abr_session_started           = XFALSE;
    m_abr_session_created           = XFALSE;
    m_is_in_tune_time               = XTRUE;    
    m_cancel_chunk_not_enough_mem   = XFALSE;
    m_is_an_active_set_opt 	    = XFALSE;
    m_is_ts_quantum_required         = XTRUE;  /* will be set to false later if we're dealing with non TS data or if for some other reason not TS quantum requiered */
    m_should_release_cancel_sem   = XFALSE;
    m_is_pending_set_position_req = XFALSE;
    m_is_pending_set_speed_req 	  = XFALSE;
    m_cancel_chunk_not_in_quantum   = XFALSE;
    /* initial state is in stop mode and streaming is not yet ready to be delivered */
    m_is_streaming_ready            = XFALSE;
    m_abr_data_delivery_stopped     = XTRUE;
    /* indicates if we're in a chunk loss status now */
    m_is_chunk_loss_reported = XFALSE;
    
    m_in_set_position_anable_injection = XFALSE;
    m_is_waiting_cw_after_set_position = XFALSE;
    
    m_asset_duration = -1;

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
    memset(&m_cyclic_buff_goes_to_abrlib, 0,sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    memset(&m_abr_cyclic_buff_to_read, 0,sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    memset(&m_speed_info, 0,sizeof(ABR_SPEED_INFO));
    memset(&m_decryption_restrictions, 0,sizeof(DECRYPTION_RESTRICTIONS));
    memset(&m_position_info, 0,sizeof(ABR_POSITION_INFO));
    memset(&m_pointer_file_info, 0,sizeof(POINTER_FILE_INFO));
    memset(&m_non_ts_components, 0, sizeof(MS_USER_CONTENT_COMPONENTS));
    memset(&m_non_ts_components, 0, sizeof(MS_USER_CONTENT_COMPONENTS));
    memset(&m_drm_license_identifier, 0, sizeof(DRM_CLIENT::DRM_IDENTIFIER));
    memset(&m_device_instance, 0, sizeof(DeviceInstance));    
    memset(&m_sub_channels_info, 0, sizeof(MS_NON_TS_RESOLUTION_BITRATE));    

    


    m_empty_buffers_reason = E_EMPTY_BUFFERS_REASON_INVALID;
    m_net_streaming_type   = NET_LAYER::NET_STREAMING_TYPE_ABR_PLAY;
    m_abr_download_status  = ABR_DOWNLOAD_IO_PENDING;
    
    m_update_non_ts_components_done_cb = NULL;


    m_set_position_delay_start_timer.Construct(InternalSetPositionDelayStartTimerCallback, (void*)this);
   
    /* init packets_number_counter with "1"  so the first packet number in the first chunk will be '1'*/
    XI64Set(&m_packets_number_counter,
	    &ms_one64);
    
    /* a semaphore to hold the ABR callback until MS 
       is done with the data injection (data was read on all of the data reported) */
    MS_PORT_CreateSemaphore(&m_HoldAbrBufferingSem, 0); /* created locked */
    /* a semaphore to hold the ABR call to retrive chunk from the network until MS 
       is done with the chunhk retrieval (ABR call is sync and the network data retrival is async) */
    MS_PORT_CreateSemaphore(&m_HoldAbrPumpingSem, 0); /* created locked */
    /* using a different semaphore for free chunk as we don't know on what thread of ABR lib it happens
       and as it can happen always w/o dependency on the delivering and buffering, we don't want to have colusions */
    MS_PORT_CreateSemaphore(&m_HoldAbrFreeChunkSem, 0); /* created locked */
    /* a semaphore to lock the calback of ABR to get the PTS until we're done (async action in the CDI_server thread) */
    MS_PORT_CreateSemaphore(&m_HoldAbrPTSCallbackSem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&m_HoldAbrCancellingSem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&m_HoldAbrRefreshStreamSem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&m_HoldAbrRenderDataSem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&m_HoldAbrDiagnosticSem, 0); /* created locked */


    m_IsBufferingSemTaken = XFALSE; /* mark that the buffering sem is not yet taken */
    m_IsPumpingSemTaken = XFALSE; /* mark that the pumping sem is not yet taken */
    m_IsCancellingSemTaken = XFALSE; /* mark that the cancel download sem is not yet taken */
    m_bitrate = 0;
    m_is_bitrate_limitation_valid = XFALSE; /* Mark that m_bitrate is not valid */
    /*construction of the network reader object can be done only after we have the URL */

    m_asset_type = ABR_ASSET_TYPE_VOD;
    m_is_preprocessing_enabled = XTRUE; /* determines whether or not we will carry out pre-processing of chunks from ABR */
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
ABRSRC_FILTER::~ABRSRC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("ABRSRC_Destruct");

    XDEBUG_TRACE3_0("in");

    if (m_p_network_reader != NULL)
    {
	m_p_network_reader->~NET_LAYER();
    }

    /* freeing the network object inplace memory */
    if (m_p_network_reader_inplace != NULL)
    {
	MEMORY_MGR::free(m_p_network_reader_inplace);
    }
    
    /* freeing the pointer file buffer memory */
    if (m_p_pointer_file_buffer != NULL)
    {
	MEMORY_MGR::free(m_p_pointer_file_buffer);
    }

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

    /* tidy up memory allocated for smooth streaming */
    if (m_p_not_aligned_download_buffer != NULL) 
    {
        MEMORY_MGR::free(m_p_not_aligned_download_buffer); 
    }
    if (m_p_not_aligned_download_buffer != NULL) 
    {
        MEMORY_MGR::free(m_p_smooth_streaming_buffer);		
    }


    m_set_position_delay_start_timer.~TIMER();
    
    MS_PORT_DestroySemaphore(m_HoldAbrBufferingSem); 
    MS_PORT_DestroySemaphore(m_HoldAbrPumpingSem);
    MS_PORT_DestroySemaphore(m_HoldAbrFreeChunkSem);
    MS_PORT_DestroySemaphore(m_HoldAbrPTSCallbackSem);
    MS_PORT_DestroySemaphore(m_HoldAbrCancellingSem); 
    MS_PORT_DestroySemaphore(m_HoldAbrRefreshStreamSem);
    MS_PORT_DestroySemaphore(m_HoldAbrRenderDataSem);
    MS_PORT_DestroySemaphore(m_HoldAbrDiagnosticSem);

    return;
}

/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::AttachFilter(_in_ ITEM                  *p_item,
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
void ABRSRC_FILTER::DetachFilter(_in_ ITEM                  *p_item,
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
MS_FILTER *ABRSRC_FILTER::GetSource(_in_ ITEM         *p_item)
{
    return (MS_FILTER *)NULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ABRSRC_FILTER::GetDest(_in_ ITEM         *p_item)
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
void ABRSRC_FILTER::AttachDest(_in_ ITEM            	*p_item,
			       _in_ MS_DEST_PUSH   *p_dest)
{
    m_p_attached_dest = p_dest;
}

/*---------------------------------------------------------------------------*/
void  ABRSRC_FILTER::AttachVideoDest(MS_DEST_PUSH *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachVideoDest");

    XDEBUG_TRACE1_2("Attaching video dest %p to abrsrc %p",p_dest_filter, this);    

    m_p_video_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void  ABRSRC_FILTER::AttachAudioDest(MS_DEST_PUSH *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachAudioDest");

    XDEBUG_TRACE1_2("Attaching audio dest %p to abrsrc %p",p_dest_filter, this);

    m_p_audio_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void  ABRSRC_FILTER::AttachSubtitlesDest(MS_DEST_PUSH *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachSubtitlesDest");
    
    XDEBUG_TRACE1_2("Attaching subtitles dest %p to abrsrc %p",p_dest_filter, this);

    m_p_subtitles_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::DetachDest(_in_ ITEM           *p_item)
{
    m_p_attached_dest = (MS_DEST_PUSH*)NULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ABRSRC_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::Command(_in_ MS_DEST_PUSH     *p_caller,
				   _in_ const SRC_CMD    	*p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    
    ITEM_EVENT   	item_event;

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
	case E_SRC_CMD_FRAME_DECODED:
	    PumpingFsm(E_PUMP_FSM_EVENT_FRAME_DECODED, NULL);
	    break;
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    m_required_destination_alignment = p_command->data.read_requirements_info.alignment_bytes ;
            XDEBUG_TRACE1_1("destination alignment=%lu", m_required_destination_alignment);
	    break;	    	   	    
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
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
void ABRSRC_FILTER::QueryProp(_in_     MS_DEST_PUSH     *p_caller,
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
void ABRSRC_FILTER::SetThreshold(_in_ MS_DEST_PUSH    *p_caller,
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
void ABRSRC_FILTER::DataWasRead( _in_ MS_DEST_PUSH                *p_caller,
					_in_ MS_STATUS                           ms_status,
					_in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_info)
{
    PUMP_FSM_DATA    pump_fsm_data;
    
    pump_fsm_data.ms_status 		 = ms_status;
    pump_fsm_data.u.p_data_was_read_info = p_info;
    
    PumpingFsm(E_PUMP_FSM_EVENT_DATA_WAS_READ, &pump_fsm_data);
}

 /*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::SetABRStreamingMode(MS_ABR_STREAMING_MODE ms_abr_streaming_mode)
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
 * @brief public API to be called by a client to select componnets from the stream in case of non TS content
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
void ABRSRC_FILTER::UpdateNonTsComponentSelection(uint8_t 	abr_components_bitmask,
						  XULONG 	video_stream_id,
						  XULONG 	audio_stream_id,
						  XULONG 	subtitles_stream_id,
						  ABRSRC_UPDATE_NON_TS_COMPONENTS_DONE_CB update_selection_cb)
{      

    XDEBUG_DEFINE_FUNC_INFO("UpdateNonTsComponnetSelection");    
    
    ABR_CALL_REQUEST 	abr_call_req;    

    /* saving what are the included componnets (a/v/subs) in a bitmask member */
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

    /* trigger ABR to call the Refresh Streams CB, so we can update the selected stream componnets */
    abr_call_req.type 		    	= ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH;
    abr_call_req.abr_session 	    	= m_abr_session;
    abr_call_req.is_part_of_job         = XFALSE;
    abr_call_req.is_notification_needed = XFALSE;
    SendCommandToAbr(&abr_call_req);	    	
    
    return;
}

void ABRSRC_FILTER::UpdateBitrate(uint32_t      bitrate)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateBitrate");    

    ABR_CALL_REQUEST 	abr_call_req;    

    m_bitrate = bitrate;
    m_is_bitrate_limitation_valid = XTRUE;
    XDEBUG_TRACE1_1("bitrate was updated to %lu", m_bitrate);

    abr_call_req.type 		    = ABR_CALL_REQUEST_TYPE_TRIGGER_SUBCHANNELS_REFRESH;
    abr_call_req.abr_session 	    = m_abr_session;
    abr_call_req.is_part_of_job         = XFALSE;
    abr_call_req.is_notification_needed = XFALSE;
    SendCommandToAbr(&abr_call_req);	    	
}
/*<<<<<<<<<<<<<<<<<<<< <<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<< helper functions >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<< <<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/** 
 * @brief created to be used out of this objects to get the abr download status member of this object
 * @pre 
 * 
 * @param p_abr_download_status out param to get the abr download status
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::GetAbrDownloadStatus(_out_ ABR_DOWNLOAD_STATUS   *p_abr_download_status)
{
    *p_abr_download_status = m_abr_download_status;
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::GetAbrReadCyclicBuffer(ABR_CIRCULAR_BUFFER_ENTRY *p_abr_read_cyclic_buffer)
{
    /* this is not a memcpy of data,but just copying the struct describing the chunk buffer */
    memcpy(p_abr_read_cyclic_buffer, &m_cyclic_buff_goes_to_abrlib, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));    
    
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::ClearAbrReadCyclicBuffer()
{
    /* Clear the buffer that is sent back to ABR */
    memset(&m_cyclic_buff_goes_to_abrlib, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));    
}


/*---------------------------------------------------------------------------*/
/** 
 * @brief used out of this object to get the pointer file buffer
 * @pre 
 * 
 * @param p_p_pointer_file_buffer 
 * @param p_pointer_file_length 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa used in the request of the ABR lib to free the pointer file buffer
 */
void ABRSRC_FILTER::GetPointerFileBuffer(char 	**p_p_pointer_file_buffer,
						XULONG   *p_pointer_file_length)
{
    *p_p_pointer_file_buffer = m_pointer_file_info.p_buff;
    *p_pointer_file_length   = m_pointer_file_info.length;
    return;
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
void* ABRSRC_FILTER::GetAbrSession()
{    
    return (void*)m_abr_session;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief used from out of this object to parse a value from the current HTTP
 * response header.
 * @pre
 * @param
 * @return
 */
ABR_HEADER_PARSE_STATUS ABRSRC_FILTER::GetResponseHeader(const char *const responseHeader, const char **responseValue)
{
    NET_LAYER::NETWORK_HEADER 	 header;
    NET_LAYER::NETWORK_HEADER 	*p_header;
    ABR_HEADER_PARSE_STATUS parseStatus = ABR_HEADER_PARSING_NOT_SUPPORTED;

    XDEBUG_DEFINE_FUNC_INFO("GetResponseHeader");


    if (strncmp(responseHeader, "Location", sizeof("Location")) == 0) 
    {
        header.m_type = NET_LAYER::E_NETWORK_HEADER_REDIRECTED_URL;
        p_header = m_network_headers.Find(&header);
        if (p_header != NULL) 
        {
            parseStatus = ABR_HEADER_PRESENT;
            *responseValue = p_header->u.m_p_url;
        }
        else
        {
            parseStatus = ABR_HEADER_MISSING;
            XDEBUG_WARN1_1("%s header not present", responseHeader);
        }
    }
    else
    {
        XDEBUG_WARN1_1("%s header parsing not supported", responseHeader);
    }

    return parseStatus;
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
void ABRSRC_FILTER::SwitchToEventManager(void    *p_user_data,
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

int ABRSRC_FILTER::ConvertMsAbrStopModeToAbrStopMode(int ms_abr_stop_mode)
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


void ABRSRC_FILTER::StopAbr(XBOOL is_part_of_job, XBOOL is_notification_needed, XBOOL keep_track_underflow, int ms_abr_stop_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("StopAbr");        
    ABR_CALL_REQUEST 	abr_call_req;    
    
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

    abr_call_req.type 		    		  = ABR_CALL_REQUEST_TYPE_STOP;	
    abr_call_req.abr_session 	    		  = m_abr_session;
    abr_call_req.is_part_of_job         	  = is_part_of_job;
    abr_call_req.is_notification_needed 	  = is_notification_needed;
    abr_call_req.u.abr_stop_info.ms_abr_stop_mode = ms_abr_stop_mode; 

    SendCommandToAbr(&abr_call_req);	    	    	    
    
}

void ABRSRC_FILTER::StartAbr(XBOOL is_part_of_job, XBOOL is_notification_needed)
{          
    XDEBUG_DEFINE_FUNC_INFO("StartAbr");    
    ABR_CALL_REQUEST 	abr_call_req;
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
	SendSetSpeedFilterCommand(1000);
    }    
    
    /* mark that we're in Stop mode */
    m_abr_data_delivery_stopped = XFALSE;
    
    abr_call_req.type 		    	= ABR_CALL_REQUEST_TYPE_START_SESSION;
    abr_call_req.abr_session 	    	= m_abr_session;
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
void ABRSRC_FILTER::SendCommandToAbr(ABR_CALL_REQUEST *p_abr_command)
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

/** 
 * @brief 
 * @pre 
 * 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::CloseNetworkConnection(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CloseNetworkConnection");
    XDEBUG_TRACE1_0("closing network connection");
    
       m_p_network_reader->Close();
       return;
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<< Buffering FSM implementation >>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/** 
 * @brief setting a new state in the buffering FSm of this filter
 * @pre 
 * 
 * @param new_state the new state to set
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */

void ABRSRC_FILTER::BufferingFsmSetState(_in_ BUFFER_FSM_STATE    new_state)
    
{
    XDEBUG_DEFINE_FUNC_INFO("BufferingFsmSetState");

    XDEBUG_TRACE2_2(
        "Changing Abrsrc Buffering FSM state: "
        "from old state = %s to new state = %s",
	AbrSrcBufferStateToString(m_buffer_fsm_state),
	AbrSrcBufferStateToString(new_state));
    
    m_buffer_fsm_state = new_state;

    return;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief final buffering state machine of this fileter 
 * @pre 
 * 
 * @param event the event accured
 * @param p_data relevnt data for the event occured
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::BufferingFsm(_in_ BUFFER_FSM_EVENT      event,
					_in_ BUFFER_FSM_DATA      *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("BufferingFsm");

    XDEBUG_TRACE1_2("Received event %s at state %s",
		    AbrSrcBufferFsmEventToString(event),
                    AbrSrcBufferStateToString(m_buffer_fsm_state));
    
    /* sanity checks */
    MS_ASSERT((m_buffer_fsm_state > E_BUFFER_FSM_STATE_INVALID) &&
	      (m_buffer_fsm_state < E_BUFFER_FSM_STATE_LAST));
    
    MS_ASSERT((event > E_BUFFER_FSM_EVENT_INVALID) &&
	      (event < E_BUFFER_FSM_EVENT_LAST));
      	
    switch (event)
    {
	case E_BUFFER_FSM_EVENT_INVALID:
	case E_BUFFER_FSM_EVENT_LAST:
	    MS_ASSERT("Invalid buffer fsm event");
	    break;	    
	case E_BUFFER_FSM_EVENT_READ_CHUNK:

	    /* going to perform the next (async)actioins:
	       1) Send  SetOpt to set for the new url
	       2) send http get request for the new chunk
               3) Recive and parse the get response
	       in order to get the content length header (chunk size)*/	    
	    HandleBufferEventReadChunk(p_data->u.p_abr_buffer_data);
	    break;
	case E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE:
	    HandleBufferEventSetOptDone();
	    break;	    
	case E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT:
	    HandleBufferEventSendHttpHeadersDone();
	    break;
	case  E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED:
	    HandleBufferEventRecvHttpHeadersDone(p_data->ms_status,
						 p_data->u.chunk_size);	    	    	    
	    break;
	case E_BUFFER_FSM_EVENT_READ_DONE:
	    HandleBufferEventReadDone(p_data->ms_status,   
				      p_data->u.num_downloded_bytes);
	    break;
	case E_BUFFER_FSM_EVENT_FREE_CHUNK:	  
	    HandleBufferEventFreeChunk(p_data->u.p_abr_cyclic_buff_to_free);
	    break;
	case E_BUFFER_FSM_EVENT_FREE_POINTER_FILE:
	    HandleBufferEventFreePointerFile(p_data->u.p_pointer_file_buffer_to_free);
	    break;
	case E_BUFFER_FSM_EVENT_CLOSE_DONE:
		HandleBufferEventNetworkConnectionClosed(p_data->ms_status);	   
	    break;
	case E_BUFFER_FSM_EVENT_OPEN_DONE:	
	    HandleBufferEventNetworkConnectionOpened(p_data->ms_status);
	    break;
	case E_BUFFER_FSM_EVENT_CONTINUE_DOWNLOAD:
	    HandleContinueDownloadABREvent(&(p_data->u.abr_continue_download));
	    break;
	case E_BUFFER_FSM_EVENT_CANCEL_CHUNK:
	    HandleBufferEventCancelChunk();
	    break;
    }/* switch */
}


/** 
 * @brief handling a request from ABR to create an HTTP session to be used for chunks retrieval from the network
 * @pre 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::CreateHttpSession()
{
    XDEBUG_DEFINE_FUNC_INFO("CreateHttpSession");

    XDEBUG_TRACE1_0("in");

    XDEBUG_TRACE1_1("this=%x", this);

    /* a requet to open a HTTP session is not expected in the buffering side of this filter is not enabled */
    MS_ASSERT(m_is_buffering_enabled == XTRUE);
    
    m_p_network_reader_inplace = MEMORY_MGR::malloc(sizeof(NETSRC_MAX_NETWORK_READER_SIZE));
        
    m_p_pointer_file_buffer = (char*)MEMORY_MGR::malloc(POINTER_FILE_MAX_SIZE);

    if (0 == m_required_destination_alignment)
    {
	MS_ASSERT(MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD != m_ms_abr_streaming_mode); 
	m_p_aligned_pointer_file_buffer = m_p_pointer_file_buffer ; 
    }
    else
    {
	MS_ASSERT(MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == m_ms_abr_streaming_mode); 
	AlignUp((XULONG*) &m_p_aligned_pointer_file_buffer,
		(XULONG) ((uintptr_t)m_p_pointer_file_buffer),
		m_required_destination_alignment); 
	XDEBUG_TRACE1_1("aligned pointer file buffer =%p", m_p_aligned_pointer_file_buffer); 
    }

    /* reseting the pointer file buffer */
    memset(m_p_pointer_file_buffer, 0, POINTER_FILE_MAX_SIZE);
    
    if (m_p_network_reader_inplace == NULL)
    {
	MS_ASSERT_ZERO("Network Reader allocation failed.");
	return;
    }

    XDEBUG_TRACE1_0("calling network reader constructor");
    /* once we have the URI we can construct the HTTP network net layer object */	    	    
#ifdef ABR_EVOLUTIOIN_TYPE	   
    m_p_network_reader = 
	new(m_p_network_reader_inplace)FLM_NET_LAYER(m_url,
						     NetworkReaderCallback,
						     (void*)this,
						     this);	    
#else /* fusion ABR is used, construct the Fusion http reader object */
    
    m_p_network_reader = 
	new(m_p_network_reader_inplace)FUSION_HTTP_NET_LAYER(m_url,
							     NetworkReaderCallback,
							     (void*)this,
							     this,
                                 XFALSE);	    	    
    
#endif
    
    /* we can release the ABR request call, session is ready to be used*/
    ReleaseAbrBufferingSemaphoreIfNeeded();	    
    return;
    
}


/*---------------------------------------------------------------------------*/
/** 
 * @brief handeling the read chunk event of the buffering state machine. 
          this function will initiate the chunk retrival from the network by setting its url to the network onject
 * @pre 
 * 
 * @param p_abr_buffer_data 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::HandleBufferEventReadChunk(_in_ const ABR_BUFFER_DATA *p_abr_buffer_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventReadChunk");

    NET_LAYER::NET_SET_OPT_ENTRY    set_opt_entry[NUM_HTTP_OPT_ENTRIES];
    uint8_t num_opts_set = 0;
    XDEBUG_TRACE3_0("in");

    m_is_downloading_pointer_file = p_abr_buffer_data->is_pointer_file;
    
    m_total_downloaded_chunk_bytes = 0;

    if(m_is_downloading_pointer_file == XTRUE)
    {
	XDEBUG_TRACE1_0("ABR requested to retrieve a pointer file");
    }
   
    /* reset the no mem flag when new chunk request arrives, as we know if there is enough mem only after getting the content-length http header */
    m_cancel_chunk_not_enough_mem = XFALSE;

    switch(m_buffer_fsm_state)
    {
	case E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("unexpected state");
	    break;
	case E_BUFFER_FSM_STATE_WAIT_READ:
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD: /* if after cancel ABR calls again to read chunk we're starting the read process as usual*/

	    /* 1) first action in the read chunk process is to set the url for the chunk */
	    
	    /* the rest actions will be done in the NetworkReaderCallback funtion once the set opt action is done 
	       2) send http get request for the new chunk
	       3) Recive and parse the get response
	       in order to get the content length header (chunk size)*/	    	    
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE);
	    	    
	    /* url char pointer is going to be passed to the newtwork thread, 
	       so we don't want to have it on the stack */
	    strcpy(m_url, p_abr_buffer_data->url);
	    
	    /* setting the url */
	    set_opt_entry[0].type 	= NET_LAYER::E_NET_SET_OPT_TYPE_URL;
	    set_opt_entry[0].value = m_url;
	    ++num_opts_set;
	    
	    /* setting the streaming type, so FLM can set streaming priority */
	    m_net_streaming_type   = NET_LAYER::NET_STREAMING_TYPE_ABR_PLAY;
	    set_opt_entry[1].type  = NET_LAYER::E_NET_SET_OPT_TYPE_STREAMING_TYPE;
	    set_opt_entry[1].value = (void*)&m_net_streaming_type;
	    ++num_opts_set;
	    
	    set_opt_entry[2].type  = NET_LAYER::E_NET_SET_OPT_TYPE_OBJ_ACQ_TIMEOUT;
	    set_opt_entry[2].value = (void*)m_download_timeout;
	    ++num_opts_set;

#ifdef ABR_BYTE_RANGE_SUPPORTED
        if (p_abr_buffer_data->is_byte_range_set)
        {
            snprintf(m_byte_range, MAX_HTTP_BYTE_RANGE_LENGTH, "%llu-%llu", p_abr_buffer_data->byte_range_offset,
                    p_abr_buffer_data->byte_range_offset + p_abr_buffer_data->byte_range_length);
            m_byte_range[MAX_HTTP_BYTE_RANGE_LENGTH-1] = '\0';

            XDEBUG_TRACE1_1("Setting new byte range: %s", m_byte_range);
            set_opt_entry[3].type  = NET_LAYER::E_NET_SET_OPT_TYPE_RANGE;
            set_opt_entry[3].value = m_byte_range;
            ++num_opts_set;
        }
#endif

	    XDEBUG_TRACE3_1("Set new url for the network object%s", m_url);
	    m_is_an_active_set_opt = XTRUE;
	    /* object network set opt call is  async */
	    m_p_network_reader->SetOpt(set_opt_entry, num_opts_set);
	    break;
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:
	    MS_ASSERT_ZERO("Read chunk event is not expected in this state");
	    break;	    
    }   
    
    return;    
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::HandleBufferEventSetOptDone()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventSetOptDone");    

    NET_LAYER::NETWORK_HEADER 	 header;
    
    m_is_an_active_set_opt = XFALSE;

    switch(m_buffer_fsm_state)
    {	
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:	    
	    /* cleaning the headers list before using it*/
	    m_network_headers.Clear();
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST; 
	    m_network_headers.Insert(&header);
	    
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE; 
	    /* set range to be  "0-" ( get the whole chunk/file) */
	    header.u.m_range[0] = '0';
	    header.u.m_range[1] = '-';
	    header.u.m_range[2] = '\0'; /* set null terminator */
	    
	    m_network_headers.Insert(&header);	   	    
	    
	    /* sending the HTTP GET request (async call)*/
	    m_p_network_reader->Send(&m_network_headers);	    	    
	    break;
	    
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:	    
	    /* time out for this chunk segment is done we can go to download the reqieured segment */
	    ContinueReadingNextChunkInterval();
	    break;
	    
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    if(m_should_release_cancel_sem == XTRUE)
	    {
		/* here if cancel was called when waiting to set opt and cancel wasn't issued to the network object.
		   in this case we have to release the cancel and buffering semaphores
		   we don't want to do it before the SetOpt Is done as it causes sync issues in the net layer */
		m_abr_download_status = ABR_DOWNLOAD_CANCELLED;
		
		PerformCancelChunkCleanup(XTRUE /* need to free the buffering semaphore */);
		
	    }
	    else
	    {
		/*do nothing as cancel was issued to network object so the semaphors will be released then */
	    }	    
	    break;	    
	    
	case E_BUFFER_FSM_STATE_WAIT_READ:
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	    XDEBUG_WARN1_1("set opt done CB was called in state %s", 	
			   AbrSrcBufferStateToString(m_buffer_fsm_state));
	    MS_ASSERT_ZERO("SetOptDone CB in unexpected state");
	    break;	    
	    
	case E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;		    		  		    		 	
	    
    }
    
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::HandleBufferEventSendHttpHeadersDone()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventSendHttpHeadersDone");

    switch(m_buffer_fsm_state)
    {	
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
	    /*main flow: going to read the HTTP rersponse*/ 
	    m_p_network_reader->Recv(&m_network_headers);
	    break;	    
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    if(m_should_release_cancel_sem == XTRUE)
	    {
		/* here if cancel was called when waiting to set opt and cancel wasn't issue to the network object
		   in this case we have to release the cancel and buffering semaphores
		   we don't want to do iut before the SetOpt Is done as it sunc issues in the net layer */
		m_abr_download_status = ABR_DOWNLOAD_CANCELLED;
		PerformCancelChunkCleanup(XTRUE /* need to free the buffering semaphore */);
	    }
	    break;	        
	case E_BUFFER_FSM_STATE_WAIT_READ:
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:
	    MS_ASSERT_ZERO("send headers done event in unexpected state");
	    break;	    
	case E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;		    			    
    }
    return;
}

void ABRSRC_FILTER::HandleBufferEventRecvHttpHeadersDone(MS_STATUS ms_status,
								XULONG chunk_size)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventRecvHttpHeadersDone");

    ITEM_EVENT 			item_event;
    NET_LAYER::NETWORK_CHUNK    network_read_chunk;

    if(m_is_downloading_pointer_file == XTRUE)
    {
	/* updfating the status of tyhe pointer file download to be use in case of poiner file retrieval failure */
	m_latest_pointer_file_aquision_status = ms_status;
    }		
    
    switch(m_buffer_fsm_state)
    {
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
	    
	    switch(ms_status)
	    {		
		case MS_STATUS_OK:		    
		    /* save the chunk size for later use */
		    m_current_downloaded_chunk_size = chunk_size;    

		    if (m_is_downloading_pointer_file == XTRUE)		
		    {	
			m_network_chunks.Clear();        			
			network_read_chunk.m_p_buff = m_p_aligned_pointer_file_buffer;
			
			if (chunk_size == (unsigned long)ILEGAL_CHUNK_SIZE)
			{
			    network_read_chunk.m_buff_length = POINTER_FILE_MAX_SIZE - 2 * m_required_destination_alignment;
			}
			else
			{
			    network_read_chunk.m_buff_length = chunk_size;
			}
			m_network_chunks.Insert(&network_read_chunk);
			
			BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ_DONE);		
			/* performing the actual data retrival from the netcwork */
			m_p_network_reader->Recv(&m_network_chunks);
		    }
		    else /* not a pointer file */
		    {
			if( (chunk_size % 188 != 0) &&
			    (m_is_ts_quantum_required == XTRUE) &&
			    (chunk_size != (unsigned long)ILEGAL_CHUNK_SIZE) )
			{
			    
			    XDEBUG_WARN1_0("chunk is not in quantum of 188, failing download");
			    
#ifdef ABR_FUSION_TYPE /*in Fusion we're using the HTTP lib which the get request and the receive data operatioons are one activity, so we
			 must cancel this chunk before releasing ABR to request another one (even before we started receive the data itself))*/
			    
			    /* signaling that we're going to cancel the download because of not aligned to the needed quantum */
			    m_cancel_chunk_not_in_quantum = XTRUE;
			    /* canceling the current chunk download before informing ABR-lib about the failure, otherwise ABR-li will retry download the 
			       same chunk and we might have 2 active chunk downloads... */
			    BufferingFsmSetState(E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD);
			    m_p_network_reader->Cancel();						
			    
#else /* in Evolution we're using FLM and we can't (and no need) to cancel the chunk download before we started read the data */
			    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
			    m_abr_download_status = ABR_DOWNLOAD_OBJECT_NOT_FOUND;
			    ReleaseAbrBufferingSemaphoreIfNeeded();
#endif			

			}
			else
			{
			    /* get the pointers to the next free spaces in the buffer
			       IMPORTANT: Now our cyclic buffer entry will include all of the free buffer space in the buffer.
			       we'll update the cyclic buffer goas to ABRlib, with the relevant sizes we'll read form the net
			    */
			    m_buffer.GetWritePointers(&m_abr_cyclic_buff_to_read.buff_length, 
						      &m_abr_cyclic_buff_to_read.p_buff,
						      &m_abr_cyclic_buff_to_read.buff_aux_length, 
						      &m_abr_cyclic_buff_to_read.p_buff_aux);
			    
			    XDEBUG_TRACE3_4("write pointers are: buff_length =%u, p_buff=%x, buff_aux_length=%d, p_buff_aux=%x",
					    m_abr_cyclic_buff_to_read.buff_length, 
					    m_abr_cyclic_buff_to_read.p_buff,
					    m_abr_cyclic_buff_to_read.buff_aux_length, 
					    m_abr_cyclic_buff_to_read.p_buff_aux);

			    
			    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST);		
			    m_abr_download_status = ABR_DOWNLOAD_IO_PENDING;
			    ReleaseAbrBufferingSemaphoreIfNeeded();	    
			}
		    }		    
		    break;
		    
		case MS_STATUS_NETWORK_TIMED_OUT:
		    XDEBUG_TRACE1_0("didn't get http response for a defined timeout");
		    
		    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
		    
		    m_abr_download_status = ABR_DOWNLOAD_TIMEOUT;
		    /* releasing  the semapore will return to ABR lib */
		    ReleaseAbrBufferingSemaphoreIfNeeded();	    
		    
		    break;			
		case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
		case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
		case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
		case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
		    /* all of those statuses should be considered as chunk loss */
		    m_latest_missed_chunk_status = ms_status;			
		    /* if object not found (404 http status), we have to stop this chunk retrival and inform ABR lib */			
		    XDEBUG_TRACE1_0("object not found (http 404), stoping this chunk retrieval and informing ABR lib");
		    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
		    m_abr_download_status = ABR_DOWNLOAD_OBJECT_NOT_FOUND;
		    ReleaseAbrBufferingSemaphoreIfNeeded();	    
		    break;			
		case MS_STATUS_OPERATION_CANCELED:
		    /* do nothing as cancel done callback is exapected soon (or already called), and we'll do the needed there */
		    XDEBUG_TRACE1_0("got cancelled status from net object, on rcv headers done operation");
		    break;
		    
		case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
		    /* this erorr return in illegsome cases from FLM (Evolution) */
		    XDEBUG_ERR1_1("got ms status %s",MS_COMMON::StatusToString(ms_status));
		    item_event.type = E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE;
		    item_event.u.ip_streaminhg_failure.ms_status = ms_status;
		    m_p_item->RaiseEvent(&item_event);
		    
		    XDEBUG_TRACE1_0("Unspecified IP err got from the network object, faling this chunk retrival");
		    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
		    m_abr_download_status = ABR_DOWNLOAD_TIMEOUT;
		    /* releasing  the semapore will return to ABR lib */
		    ReleaseAbrBufferingSemaphoreIfNeeded();	    
		    break;
		case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
		case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
		default:
		    /* this erorr return in illegsome cases from FLM (Evolution) */
		    XDEBUG_ERR1_1("got ms status %s",MS_COMMON::StatusToString(ms_status));
		    item_event.type = E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE;
		    item_event.u.ip_streaminhg_failure.ms_status = ms_status;
		    m_p_item->RaiseEvent(&item_event);
		    
		    XDEBUG_TRACE1_0("Unspecified IP err got from the network object, faling this chunk retrival");
		    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
		    m_abr_download_status = ABR_DOWNLOAD_NETWORK_UNAVAILABLE;
		    /* releasing  the semapore will return to ABR lib */
		    ReleaseAbrBufferingSemaphoreIfNeeded();	    
		    break;
	    }	    
	    break;
	    
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    if(m_should_release_cancel_sem == XTRUE)
	    {
		/* here if cancel was called when waiting to set opt and cancel wasn't issue to the network object
		   in this case we have to release the cancel and buffering semaphores
		   we don't want to do iut before the SetOpt Is done as it sunc issues in the net layer */
		m_abr_download_status = ABR_DOWNLOAD_CANCELLED;
		PerformCancelChunkCleanup(XTRUE /* need to free the buffering semaphore */);
	    }
	    break;
	    
	case E_BUFFER_FSM_STATE_WAIT_READ:
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:
	    MS_ASSERT_ZERO("Recv headers done event is not expected in this state");
	    break;	    
	    
	case E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
	    
    }
    
    return;	    
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief handle end of chunk retrieval from the network
 * @pre 
 * 
 * @param download_status the download status returned by the nectwork object
 * @param num_downloded_bytes actual num download bytes
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::HandleBufferEventReadDone(MS_STATUS  download_status,   
						     XULONG     num_downloded_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventReadDone");

    MS_STATUS ms_status = MS_STATUS_OK;
    int lcm;
    
    switch(m_buffer_fsm_state)
    {
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:	       	    	    
	    
	    XDEBUG_TRACE3_1("num byte downloaded is %lu", num_downloded_bytes);
	    
	    /* if the last chunk size is not alligned to 188 (packet size we're assuming this is a pointer file */
	    if(m_is_downloading_pointer_file == XFALSE)			  
	    {		
	
		m_total_downloaded_chunk_bytes += num_downloded_bytes;
		
		/* num bytes downloaded is not expected to be more than what we requested */
		MS_ASSERT(((m_total_downloaded_chunk_bytes <= m_current_downloaded_chunk_size) || (m_current_downloaded_chunk_size == (unsigned long)ILEGAL_CHUNK_SIZE)) &&
			  (num_downloded_bytes <= m_current_download_interval_size));
			       
		/* update the cyclic buffer goas to Abrlib. 
		   it should include all of the data we doenloaded until this point for the current chunk */
		if(m_total_downloaded_chunk_bytes <=  m_abr_cyclic_buff_to_read.buff_length)
		{
		    m_cyclic_buff_goes_to_abrlib.p_buff = m_abr_cyclic_buff_to_read.p_buff;
		    m_cyclic_buff_goes_to_abrlib.buff_length = m_total_downloaded_chunk_bytes;
		    
		    /* the aux part should not be used by ABR this read cycle*/
		    m_cyclic_buff_goes_to_abrlib.p_buff_aux = NULL;
		    m_cyclic_buff_goes_to_abrlib.buff_aux_length = 0;
		}
		else
		{
		    /* sanity check that there is aux buff part if it's needed */
		    MS_ASSERT(m_abr_cyclic_buff_to_read.p_buff_aux != NULL);		
		    
		    m_cyclic_buff_goes_to_abrlib.p_buff = m_abr_cyclic_buff_to_read.p_buff;
		    m_cyclic_buff_goes_to_abrlib.buff_length = m_abr_cyclic_buff_to_read.buff_length;
		    
		    m_cyclic_buff_goes_to_abrlib.p_buff_aux = m_abr_cyclic_buff_to_read.p_buff_aux;
		    m_cyclic_buff_goes_to_abrlib.buff_aux_length = m_total_downloaded_chunk_bytes - m_abr_cyclic_buff_to_read.buff_length;
		}    
		
		ms_status = m_buffer.AdvanceWritePointers(num_downloded_bytes);     
		/* check if there are memory problems*/
		if(ms_status != MS_STATUS_OK)
		{
		    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
		    m_abr_download_status = ABR_DOWNLOAD_INSUFFICIENT_MEMORY;
		    XDEBUG_WARN1_0("buffer manager failed to advance write pointers, retruning INSUFFICIENT_MEMORY to ABRlib");
		}
		else /* no memory problems (normal case) */
		{
		    /* check if we got to the end of the current chunk */
		    if ((m_total_downloaded_chunk_bytes == m_current_downloaded_chunk_size) ||
			
			((m_current_downloaded_chunk_size == (unsigned long)ILEGAL_CHUNK_SIZE) &&
			 (num_downloded_bytes < m_current_download_interval_size) &&
			 (download_status != MS_STATUS_NETWORK_TIMED_OUT)))
		    {
			XDEBUG_TRACE1_2("chunk completely downloaded (%lu bytes), content-length is %lu bytes",
					m_total_downloaded_chunk_bytes,
					m_current_downloaded_chunk_size);

			/* check if we need to add padding to the buffer - 
			   this is only done in a DRM encrypted connection.
			   this needs to be done since when a DRM encrypted chunk is downloaded a padding 
			   is added that causes the alignment and quantum to broke. this is why we pad the buffer
			   to the lcm again and when we will free the chunk the buffer manager will release it too.
			*/
			if(m_p_drm_client != NULL)
			{
			    lcm = MSUTILS::Lcm(188 , m_decryption_restrictions.quantum);
			    
			    lcm = MSUTILS::Lcm(lcm , m_decryption_restrictions.alignment);
			    
			    m_buffer.PadBufferToQuantumSize(lcm);
				
			}
			

			/* rteset download bytes for next chunk usage */
			m_total_downloaded_chunk_bytes = 0;
			
			/* end of current chunk */
			m_abr_download_status = ABR_DOWNLOAD_COMPLETE;
			BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
		    }
		    else
		    {
			if(download_status == MS_STATUS_OK)
			{
			    m_abr_download_status = ABR_DOWNLOAD_IO_PENDING;
			}
			else if(download_status == MS_STATUS_NETWORK_TIMED_OUT)
			{
			    /*up to design, when timeout occured we should return time out status to 
			      ABR only if num bytes downloded is 0, otherwise we should return pending */
			    if(num_downloded_bytes == 0)
			    {
				m_abr_download_status = ABR_DOWNLOAD_TIMEOUT;
			    }
			    else
			    {
				m_abr_download_status = ABR_DOWNLOAD_IO_PENDING;
			    }
			}
			else
			{			    
			    m_abr_download_status = ABR_DOWNLOAD_IO_PENDING;
			    MS_ASSERT_ZERO("unexpected status in during read done event handling");
			}
			
			BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST);
		    }
		}
	    }
	    else
	    {/* here if this is a pointer file */				
		/* saving the pointer file info to be passed back to ABR lib */ 
		m_pointer_file_info.p_buff = m_p_aligned_pointer_file_buffer;
		m_pointer_file_info.length = num_downloded_bytes;	
		m_abr_download_status 	   = ABR_DOWNLOAD_COMPLETE;			
		BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
	    }	   
	    
	    /* after read operatin is done we can release the ABR buffering semaphore */
	    ReleaseAbrBufferingSemaphoreIfNeeded();	    
	    break;	    
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    /* staying in the same FSM state */
	    XDEBUG_TRACE1_0("got read done event during download cancelation, do nothing as it's done in cancel done network CB");
	    break;	    
	case E_BUFFER_FSM_STATE_WAIT_READ:
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:	
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:   
	    MS_ASSERT_ZERO("Read done event is not expected in this state");
	    break;	
	case E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("unexpected state");
	    break;
    }   
    
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::HandleBufferEventCancelChunk()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventCancelChunk");
    XDEBUG_TRACE3_0("in");

    switch(m_buffer_fsm_state)
    {
	/* NOTE: abr can call cancel chunk during session destroy in any state */

	case  E_BUFFER_FSM_STATE_WAIT_READ:
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD);
	    /* always should release the cancel semaphore */
	    PerformCancelChunkCleanup(XFALSE /* NO need to free the buffering semaphore */);
	    break;
	    
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:	    
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD);
#ifdef ABR_FUSION_TYPE  
	    m_should_release_cancel_sem = XFALSE;
	    XDEBUG_TRACE1_0("calling the network object to cancel");
	    m_p_network_reader->Cancel();

#elif defined (ABR_EVOLUTIOIN_TYPE)
	    /* cancel semaphore must be released laster in one of teh network CBs*/
	    XDEBUG_TRACE1_0("we're expecting CB from the net_layer, cancel semaphore should be released in the CB");		    
	    m_should_release_cancel_sem = XTRUE;
#endif	    
	    break;
	    
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD);
	    m_should_release_cancel_sem = XFALSE;
	    XDEBUG_TRACE1_0("calling the network object to cancel");
	    m_p_network_reader->Cancel();	    
	    break;
	    
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    XDEBUG_WARN1_0("chunk is already canceled, ignoring another cancel call from ABRlib");
	    PerformCancelChunkCleanup(XFALSE /* NO need to free the buffering semaphore */);	    
	    break;
	    
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD);
#ifdef ABR_FUSION_TYPE  
	    m_should_release_cancel_sem = XFALSE;
	    XDEBUG_TRACE1_0("calling the network object to cancel");
	    m_p_network_reader->Cancel();
	    
#elif defined (ABR_EVOLUTIOIN_TYPE)
	    if(m_is_an_active_set_opt == XFALSE)
	    {
		
		XDEBUG_TRACE1_0("we're not expecting any CB from the net_layer, release the cancel semaphore");
		m_should_release_cancel_sem = XFALSE;
		/* if there is no active SetOpt and we are not calling the net_layer to cancel,
		   so no one will release later the cancel semaphore
		   we must release the cancel semaphore here */
		PerformCancelChunkCleanup(XFALSE /* NO need to free the buffering semaphore */);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("we're expecting CB from the net_layer, cancel semaphore should be released in the CB");		    
		m_should_release_cancel_sem = XTRUE;
	    }
#endif    
	    break;
	case  E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state")
	    break;
    }
    
	    
    return;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief freeing the memory of a chunk the ABR lib is done with 
         (freeing a space in the chunk input buffer using the buffer manager object)
 * @pre 
 * 
 * @param p_circular_buffer_entry 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::HandleBufferEventFreeChunk(const ABR_CIRCULAR_BUFFER_ENTRY *p_circular_buffer_entry)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventFreeChunk");

    XULONG 	num_bytes_to_release;        
    MS_STATUS   ms_status = MS_STATUS_OK;    
           
    /* data must be alligned to packet size, unless we are freeing a chunk that was partially downloaded */
    if((p_circular_buffer_entry->buff_length % 188) != 0)
    {
	XDEBUG_WARN1_1("length of buffer = %d not aligned to packet size. Freeing anyway.", p_circular_buffer_entry->buff_length);
    }
    
    num_bytes_to_release = p_circular_buffer_entry->buff_length + 
	p_circular_buffer_entry->buff_aux_length;

	    
    XDEBUG_TRACE3_5("Buffer to free is buff_length =%u, p_buff=%x, buff_aux_length=%d, p_buff_aux=%x, num_bytes_to_release=%lu",
		    p_circular_buffer_entry->buff_length, 
		    p_circular_buffer_entry->p_buff,
		    p_circular_buffer_entry->buff_aux_length, 
		    p_circular_buffer_entry->p_buff_aux,
		    num_bytes_to_release);    

    
	/* If this is the present chunk that is being downloaded, then recede write pointers. 
	   A chunk that is being downloaded will never be completely presented, so it is never 
	   freed by doing advance read pointers. This check also assumes that there's no case 
	   where a cyclic object (chunk) which will exist only from an aux pointer. */
	if (m_abr_cyclic_buff_to_read.p_buff == p_circular_buffer_entry->p_buff)
    {
        XDEBUG_TRACE3_0("Case of cancelled chunk. Receding write pointers");
        ms_status = m_buffer.RecedeWritePointers(num_bytes_to_release);
    }
    else
    {
        ms_status = m_buffer.AdvanceReadPointers(num_bytes_to_release);
    }
    
    if(ms_status != MS_STATUS_OK)
    {
	    MS_ASSERT_ZERO("buffer manager failed to advance read pointers");
    }
    
    /* after free is done relaesing the ABR buffering thread */
    ReleaseAbrFreeChunkSemaphore();    

    return;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief freeing the pointer file buffer after it's not used by ABR lib anymore
 * @pre 
 * 
 * @param p_pointer_file_buffer_to_free 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::HandleBufferEventFreePointerFile(char *p_pointer_file_buffer_to_free)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventFreePointerFile");
    
    /* sanity check -  this is really the buffer of the pointer file */
    MS_ASSERT(p_pointer_file_buffer_to_free == m_p_aligned_pointer_file_buffer) ;
    
    /* clear the pointer file buffer memory */
    memset(m_p_pointer_file_buffer, 0, POINTER_FILE_MAX_SIZE); 
    
    XDEBUG_TRACE3_0("Pointer file memory was freed");                   
    
    /* after free is done relaesing the ABR buffering thread */
    ReleaseAbrFreeChunkSemaphore();    
    return;
}

/** 
 * @brief hadle the connection closed event (closed clbck from the network object)
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::HandleBufferEventNetworkConnectionClosed(MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventNetworkConnectionClosed");    
 
    XDEBUG_TRACE1_0("in");

    MS_ASSERT(m_is_buffering_enabled == XTRUE);
    
    /*if buffering is enabled we can repot job undone only aftre the net object is closed */
    XDEBUG_TRACE1_0("not calling to destroy the ABRlib session as it wasn't created");
	m_p_item->JobUndone((uint32_t)MS_JOB_ID_OPEN_ABR_SESSION);
	
    return;
}

/** 
 * @brief handeling the opene is done clbck from the network object
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::HandleBufferEventNetworkConnectionOpened(MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("HndleBufferEventNetworkConnectionOpened");

    ABR_CALL_REQUEST 	abr_call_req;
    
    MS_ASSERT(status == MS_STATUS_OK)		
	
    switch(m_buffer_fsm_state)
    {
	case E_BUFFER_FSM_STATE_WAIT_READ:	   	    	  
	    /* should reach here only when the network object was opened in the beginning of the connection,
	       so SetUri command should be sent to ABr-lib, as part of the MS_JOB_ID_SET_ABR_URI */	    	    
	    if(status != MS_STATUS_OK)
	    {
		m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_SET_ABR_URI,
		    status);	    	    
	    }
	    else
	    {
		/* prepare and send the SetUri command to ABR-lib */
		abr_call_req.type 				 = ABR_CALL_REQUEST_TYPE_SET_URI;
		abr_call_req.abr_session 	 		 = m_abr_session;
		abr_call_req.is_part_of_job                      = XTRUE;
		abr_call_req.is_notification_needed 	     	 = XTRUE;	    
		abr_call_req.u.abr_tuning_info.p_url 	     	 = m_url;
		if(m_initial_position_ref_point == MS_REF_POINT_END)
		{
		    abr_call_req.u.abr_tuning_info.abr_seek_mode = ABR_POSITION_END_POINT;		    
		}
		else
		{
		    abr_call_req.u.abr_tuning_info.abr_seek_mode = ABR_POSITION_START_POINT;
		}		
		abr_call_req.u.abr_tuning_info.abr_init_position = m_initial_position;
		
		SendCommandToAbr(&abr_call_req);	    	    	    	    	    
	    }
	    break;
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    /* staying in the same FSM state */
	    XDEBUG_TRACE1_0("got 'net_layer object opened' event during chunk cancelation, stoping the chunk retrieval");
	    m_abr_download_status = ABR_DOWNLOAD_CANCELLED;
	    ReleaseAbrBufferingSemaphoreIfNeeded();	    
	    break;
	case E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("unexpected state");
	    break;
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:	       	    	    
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:	   
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:
	    MS_ASSERT_ZERO("connection opened event is not expected in this state");
	    break;	
    }      
    return;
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
void ABRSRC_FILTER::PumpingFsmSetState(_in_ PUMP_FSM_STATE    new_state)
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
void ABRSRC_FILTER::PumpingFsm(_in_ PUMP_FSM_EVENT      event,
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
void ABRSRC_FILTER::HandlePumpEventDataDelivery(_in_ ABR_DELIVERY_DATA *p_abr_delivery_data)
{

    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventHanldeData");
    
    ITEM_EVENT    item_event;
    
    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_IDLE:
	    PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ);
	    PushData(p_abr_delivery_data);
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
		XDEBUG_TRACE1_0("got ABR data delivery request during SetPositioin process, ignoring it!!!");
		ReleaseAbrPumpingSemaphoreIfNeeded();
	    }
	    break;
	case  E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    /* not pushing the data forward in case we're in SetPosition process,
	       this can be as a result of raise condition between the msg to the ABR worker thread to Stop the delivery
	       and the ABR delivery thread */
	    XDEBUG_WARN1_0("afisher: got ABR data delivery request during set trickmodes  process, ignoring it!!!");
	    ReleaseAbrPumpingSemaphoreIfNeeded();
	    break;		
	case E_PUMP_FSM_STATE_UNDERFLOW_IDLE:
	    /* after pushing data, next time will get DEST_FINISH_CONSUME_DATA, we'll raise again the underflow event */
	    PumpingFsmSetState(E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ);
	    PushData(p_abr_delivery_data);
	    /*raise underflow recover event */
	    item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED;
	    m_p_item->RaiseEvent(&item_event);
	    break;
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	    /* if we're in stop mode, data from ABR is not expected,
	       but it can happen in edge cases due to ABRlib internal implementation*/
	    if(m_abr_data_delivery_stopped == XTRUE)
	    {
		XDEBUG_WARN1_0("handle data event is not expected in case of waiting to DataWasRead, releasing ABRlib without pushing the data to demux");
		ReleaseAbrPumpingSemaphoreIfNeeded();
	    }
	    else
	    {
		MS_ASSERT_ZERO("unexpected event 'handle data' in WAIT_DATA_WAS_READ state");
	    }
	    break;	   
	    
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    MS_ASSERT_ZERO("data delivery from ABRlib is not expected during Step Iframe state");
	    break;
	case E_PUMP_FSM_STATE_INVALID:
	case E_PUMP_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid pumping FSM state");
	    break;	
	    
    }
    
}        

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::HandlePumpEventRenderData(_in_ const ABR_RENDER_DATA  *p_abr_render_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventRenderData");
    
    XDEBUG_TRACE1_0("in");
    
    int empty_buffer_dest = E_EMPTY_BUFFER_DEST_NO_DEST;

    switch(p_abr_render_data->render_type)
    {
    case ABR_RENDER_TYPE_STEP:	    
        StepIframe();
        break;

    case  ABR_RENDER_TYPE_PLAY:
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

        /* once we're completing with the action, release ABRlib */
        ReleaseAbrRenderDataSemaphore();	    
        break;

    case ABR_RENDER_TYPE_STOP:
        if ((m_pump_fsm_state == E_PUMP_FSM_STATE_UNDERFLOW_IDLE) || (m_pump_fsm_state == E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ))
        {
            XDEBUG_TRACE1_0("got ABRlib command to stop decoders in underflow state - stopping and flushing decoders");

            SendSetSpeedFilterCommand(0);

            /* Flush the decoders after stopping them to reduce risk of one of the decoders being stuck with data in it
            preventing a write. */
            m_empty_buffers_reason = E_EMPTY_BUFFERS_REASON_REBUFFERING_UNDERFLOW;

            /* decide which destination filter should get an empty buffers request */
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

            /* The render data semaphore will be released when the flush command has completed. */
            SendEmptyBuffersRequest(empty_buffer_dest);

        }
        else
        {
            XDEBUG_TRACE1_0("got ABRlib command to close decoders, ignoring!!");
        ReleaseAbrRenderDataSemaphore();    
        }
        break;
    }

	
    return;
}

void ABRSRC_FILTER::PushData(_in_ ABR_DELIVERY_DATA *p_abr_delivery_data)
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
void ABRSRC_FILTER::PushTSData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data)
{

    XDEBUG_DEFINE_FUNC_INFO("PushTSData");
    
    DEST_PUSH_READ_NEEDED_INFO 	read_needed_info;
    XI64 			num_packets64;
    XULONG                      num_packets = 0;
    
    read_needed_info.should_consume_all_data  = XTRUE;	/* destination should consume all data */
    read_needed_info.header.p_src 	      = p_abr_delivery_data->p_data; /* pointer to location in data in the chunk input as it got from ABR */
    read_needed_info.header.packet_bytes_data = p_abr_delivery_data->data_length;/* number of bytes of data 
										that is part of wanted packets */
    read_needed_info.header.num_bytes 	      = p_abr_delivery_data->data_length; /* amount of data available at
										  the start position */    
    read_needed_info.header.p_src_aux 		      = (char*)NULL; 
    read_needed_info.header.num_bytes_aux 	      = 0;
    read_needed_info.header.garbage_bytes_before      = 0;   
    read_needed_info.header.is_begin_of_file 	      = XFALSE;
    read_needed_info.header.is_discontinuity 	      = XFALSE;
    read_needed_info.header.first_packet_number       = m_packets_number_counter;  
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
    read_needed_info.header.is_dvb_i_frame 	      = XFALSE;
    read_needed_info.header.i_frame_id 		      = 0; 
    read_needed_info.header.garbage_bytes_after       = 0;
    read_needed_info.header.is_end_of_file 	      = XFALSE;         
    
    
    XDEBUG_TRACE3_4("Abrsrc issued read needed request: num_bytes = %lu, "
		    "p_src = %p, "
		    "1st packet number = (%ld, %lu)",
		    read_needed_info.header.num_bytes, 
		    read_needed_info.header.p_src,
		    MSUTILS::XI64Hi(&read_needed_info.header.first_packet_number),
		    MSUTILS::XI64Low(&read_needed_info.header.first_packet_number));
    
    /* updating the number of bytes which we have to wait to data was read for */
    m_bytes_waiting_data_was_read = read_needed_info.header.num_bytes;

    /* praparing the packets_number_counter
	       for the calculation of the first packet number in the next injection */
    num_packets = read_needed_info.header.num_bytes / 188;
    XI64SetLong(&num_packets64,0,num_packets);
    XI64Add(&m_packets_number_counter,
	    &m_packets_number_counter,
	    &num_packets64 );
    
    XDEBUG_TRACE3_2("packet counter is (%ld, %lu)", 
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
    return;    
}

void ABRSRC_FILTER::PushEsDownloadData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data)
{
    XDEBUG_DEFINE_FUNC_INFO("PushEsDownloadData");

    DEST_PUSH_READ_NEEDED_INFO 	read_needed_info;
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

    AlignDown((XULONG*) &p_aligned_data_pointer, 
	      (XULONG) ((uintptr_t)p_abr_delivery_data->p_data), 
	      m_required_destination_alignment); 
    AlignUp(&aligned_num_bytes, 
	    p_abr_delivery_data->data_length + (XULONG)(((uintptr_t)p_abr_delivery_data->p_data) - ((uintptr_t)p_aligned_data_pointer)), 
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
    DLI_SERVER::StoreFragmentPart(m_p_item->GetXconnection(),
				  p_abr_delivery_data->u.persist_info.p_url,
				  data_offset_in_file,
				  p_abr_delivery_data->data_length, 
				  p_abr_delivery_data->u.persist_info.is_last_fragment);         
#endif    
    read_needed_info.should_consume_all_data  = XTRUE;	/* destination should consume all data */
    read_needed_info.header.p_src 	      = p_aligned_data_pointer;         /* pointer to location in data in the chunk input as it got from ABR */
    read_needed_info.header.packet_bytes_data = aligned_num_bytes;              /* number of bytes of data 
								  		   that is part of wanted packets */
    read_needed_info.header.num_bytes 	      = aligned_num_bytes;              /* amount of data available at
										  the start position */    
    read_needed_info.header.p_src_aux 		      = (char*)NULL; 
    read_needed_info.header.num_bytes_aux 	      = 0;
    read_needed_info.header.garbage_bytes_before      = 0;   
    read_needed_info.header.is_begin_of_file 	      = XFALSE;
    read_needed_info.header.is_discontinuity 	      = XFALSE;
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
    read_needed_info.header.is_dvb_i_frame 	      = XFALSE;
    read_needed_info.header.i_frame_id 		      = 0; 
    read_needed_info.header.garbage_bytes_after       = 0;
    read_needed_info.header.is_end_of_file 	      = XFALSE;         
   
    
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
void ABRSRC_FILTER::PushEsPlayBackData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data)
{
    XDEBUG_DEFINE_FUNC_INFO("PushEsPlayBackData");
    
    MS_DEST_PUSH   *p_dest = NULL;
    DEST_PUSH_READ_NEEDED_INFO 	read_needed_info;
    char  stream_type[16];
    
    memset(&read_needed_info.header, 0, sizeof(read_needed_info.header));
    
    read_needed_info.should_consume_all_data  = XTRUE;	/* destination should consume all data */
    read_needed_info.header.p_src 	      = p_abr_delivery_data->p_data; /* pointer to location in data in the buffer as it got from ABR */
    read_needed_info.header.packet_bytes_data = p_abr_delivery_data->data_length;/* number of bytes of data 
									       that is part of wanted packets */
    read_needed_info.header.num_bytes 	      = p_abr_delivery_data->data_length; /* amount of data available at
										 the start position */    
    read_needed_info.header.p_src_aux 		      = (char*)NULL; 
    read_needed_info.header.num_bytes_aux 	      = 0;
    read_needed_info.header.garbage_bytes_before      = 0;   

    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.first_packet_time_stamp,
	    &ms_minus_one64);
    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.last_packet_time_stamp,
	    &ms_minus_one64);
    
    /* updating the PES hedaer info in the dest contnet header */
    read_needed_info.header.pes_data_info.is_pes_header_needed 		 = XTRUE;
    read_needed_info.header.pes_data_info.is_VC1 			 = XFALSE;	/* currently CV1 is not supported in ABR */ 
    read_needed_info.header.pes_data_info.should_add_vc1_sequence_header = XFALSE;	/* currently CV1 is not supported in ABR */ 
    read_needed_info.header.pes_data_info.extra_data_length 		 = 0;           
    read_needed_info.header.pes_data_info.p_extra_data 			 = NULL;
    read_needed_info.header.pes_data_info.video_height                   = 0; /* relevant only for VC1 */
    read_needed_info.header.pes_data_info.video_width                    = 0; /* relevant only for VC1 */

    /* if the PTS is invalid than it's indication that we're not in start of frame and PTS is not needed in the PES header */
    if((XULONG)MSUTILS::XI64Hi(&p_abr_delivery_data->u.pes_info.pts) == 0x80000000)
    {
	XDEBUG_TRACE1_0("no need of PTS in the PES header");
	read_needed_info.header.pes_data_info.is_pts_needed_in_pes_header = XFALSE;
	read_needed_info.header.pes_data_info.is_start_of_frame 	  = XFALSE;
    }
    else
    {
	XDEBUG_TRACE1_0("PTS is needed in the PES header");
	read_needed_info.header.pes_data_info.is_pts_needed_in_pes_header = XTRUE;
	read_needed_info.header.pes_data_info.is_start_of_frame 	  = XTRUE;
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
void ABRSRC_FILTER::StepIframe()
{
    XDEBUG_DEFINE_FUNC_INFO("StepIframe");
    DEST_CMD 	 	dest_command;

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
		ReleaseAbrRenderDataSemaphore();
	    }
	    break;

	case  E_PUMP_FSM_STATE_SET_SPEED_TRANSITION:
	    XDEBUG_TRACE1_0("got step iframe request during speed transition, discarding the iframe");
	    ReleaseAbrRenderDataSemaphore();
	    break;
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:
	    MS_ASSERT_ZERO("Step Iframe request is not expected during iframe stepping cycle!!");
	    break;
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	case E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ:
	case E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ:
	    MS_ASSERT_ZERO("Step Iframe request in unexpected pumping fsm state!!");
	    /*releasing the render data semaphore so we'll not bloack ABRlib thread*/
	    ReleaseAbrRenderDataSemaphore();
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
void ABRSRC_FILTER::HandlePumpEventDataWasRead (_in_ MS_STATUS                            ms_status,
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
void ABRSRC_FILTER::HandlePumpEventFrameDecoded()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventFrameDecoded");    
        
    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_STEPPING_IFRAME:	    
	    XDEBUG_TRACE1_0("frame was decoded, going to flush buffers");
	    /* flush the  buffers before enabling pushing data of the next iframe */    
	    m_empty_buffers_reason = E_EMPTY_BUFFERS_REASON_BETWEEN_IFRAMES;	
	    
	    /* flushing the video decoder between iframes */
	    SendEmptyBuffersRequest(E_EMPTY_BUFFER_DEST_VIDEO);	    
	    break;

	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	    /* stay in the same state and release the rendering sem anyway */
	    ReleaseAbrRenderDataSemaphore();
	    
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
	    ReleaseAbrRenderDataSemaphore();
	    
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
XBOOL ABRSRC_FILTER::IsInjectionDone(_in_ const SRC_PUSH_DATA_WAS_READ_INFO   *p_info)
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


void ABRSRC_FILTER::HandlePumpEventUnderflow()
/*!<
  \Description: Event handler of the E_PUMP_FSM_EVENT_UNDERFLOW event.
  \Parameters: 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventUnderflow");

    XBOOL 		raise_item_event = XFALSE;
    ABR_CALL_REQUEST 	abr_call_req;
    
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
void ABRSRC_FILTER::HandlePumpEventSetPosition()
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
void ABRSRC_FILTER::HandlePumpEventSetSpeed()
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

void ABRSRC_FILTER::DownloadDoneCallback(MS_STATUS ms_status, void* p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DownloadDoneCallback");
    ITEM_EVENT          item_event;
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)p_user_data;

    XDEBUG_ASSERT(MS_STATUS_OK == ms_status); 

    p_abrsrc->m_p_item->SetEofStatus(XTRUE,
				     XBOOLIFY(!p_abrsrc->m_is_end_of_file));
    
    item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
    item_event.u.edge_reached.is_end_of_file = XTRUE;
    p_abrsrc->m_p_item->RaiseEvent(&item_event);		    
    
}
/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::StartSpeedTransition()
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
	    
	    StopAbr(XFALSE, 	/* not part of job*/
		    XTRUE,  	/* notification is needed */
		    XFALSE,  	/* stop track underflows */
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
void ABRSRC_FILTER::HandlePumpEventSetSpeedDone()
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
	case SPEED_TRANSITION_TYPE_TM_TO_PAUSE: 
	case SPEED_TRANSITION_TYPE_TM_TO_NORMAL:
	case SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL:
	    is_to_report_set_speed_done = XTRUE;
	    break;
	    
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
	
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<< ABR HttpContentDownloader interface inplementation >>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/** 
 * @brief creating a ession of ABR HTTP content downmloader 
          (the ABR lib has 2 parts, one for buffering and one for delivering, the both are not depended. this is the buffering session)
 * @pre 
 * 
 * @param abr_session Shared with the ABR lib delivering session
 * @param maximumMemoryPoolSize the size of buffer (chunk input) the ABR can buffer into
 * 
 * @return Hndle to the ABR Http content download session
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
ABR_HTTP_HANDLE AbrCreateHttpContentDownload(const ABR_SESSION abr_session, const unsigned long maximumMemoryPoolSize)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrCreateHttpContentDownload");
    
    ABRSRC_FILTER    *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
    XDEBUG_TRACE1_1("p_abrsrc=%x", p_abrsrc);
    
    NFY_ABR_REQUEST 	 	 req;
    XDEBUG_TRACE3_0("in");

    req.type = NFY_ABR_TYPE_CREATE_HTTP_SESSION;

    p_abrsrc->m_IsBufferingSemTaken = XTRUE;

    /* switching to event manager thread to handle the event */
    p_abrsrc->SwitchToEventManager(p_abrsrc,
				   &req);
    
    /* hold this function (ABR buffering thread)until we're done with the HTTP session creation */    
    p_abrsrc->TakeAbrBufferingSemaphore();        

    return (void*)p_abrsrc;
}

/*---------------------------------------------------------------------------*/    
/** 
 * @brief Destroying the ABR Http content downloadre session
 * @pre 
 * 
 * @param downloadHandle Handle of the ABR Http download session
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void AbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) 
{
    XDEBUG_DEFINE_FUNC_INFO("AbrDestroyHttpContentDownload");
    
    ABRSRC_FILTER  *p_abrsrc = (ABRSRC_FILTER*)downloadHandle;
    
    XDEBUG_TRACE1_0("closing network connection");

    /* we don't need the network object any more we can close it */
    /* this is done from the MS (frontend thread), as the ABRDestroySession is being called from this thread */
    p_abrsrc->CloseNetworkConnection();	

    return;
}

/*---------------------------------------------------------------------------*/    
/** 
 * @brief called by the ABR lib. set the timeout for chunk downlod
 * @pre 
 * 
 * @param downloadHandle Handle of the ABR Http download session
 * @param millisecondTimeout timeout in milli
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void AbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) 
{
    XDEBUG_DEFINE_FUNC_INFO("AbrSetRequestTimeout");

    NFY_ABR_REQUEST 	 req;
    ABRSRC_FILTER  	*p_abrsrc   = (ABRSRC_FILTER*)downloadHandle;
    
    req.type =     NFY_ABR_SET_TIMEOUT;

    if(millisecondTimeout >0)
    {
	req.u.download_timeout = millisecondTimeout;
    }
    else
    {
	req.u.download_timeout = CHUNK_DOWNLOAD_TIMEOUT;
    }

    XDEBUG_TRACE3_1("timeout was set to %u milli seconds",req.u.download_timeout);   
    
    /* switching to event manager thread */
    p_abrsrc->SwitchToEventManager(p_abrsrc,
				   &req);    
    
    
    return;
}

/*---------------------------------------------------------------------------*/    
/** 
 * @brief called by the ABR lib to download a chunk 
 * @pre 
 * 
 * @param downloadHandle Handle of the ABR Http download session
 * @param objectURI URI of the desired chunk
 * @param p_circular_buffer_entry cyclic buffer descriptor (chunk input) 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
enum ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(
    ABR_HTTP_HANDLE downloadHandle, 
    const char* const objectURI, 
    ABR_CIRCULAR_BUFFER_ENTRY *p_circular_buffer_entry
#ifdef ABR_BYTE_RANGE_SUPPORTED
    , const uint64_t *byte_range_offset,
    const uint64_t *byte_range_length
#endif
)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrDownloadCyclicObject");

    NFY_ABR_REQUEST 	 	 req;
    ABR_DOWNLOAD_STATUS 	 abr_download_status = ABR_DOWNLOAD_COMPLETE;     
    ABRSRC_FILTER  		*p_abrsrc   	     = (ABRSRC_FILTER*)downloadHandle;
    
    /* sanity check to verify we got the right handle (this filter object) from the ABR lib */
    MS_ASSERT(downloadHandle == AbrGetUserData(p_abrsrc->GetAbrSession()));
    
    XDEBUG_TRACE1_2("new chunk dowanload request from ABR: %s, p_abrsrc=%x", objectURI, p_abrsrc);

    if (MSUTILS::SafeStringCopy(req.u.abr_buffer_data.url, objectURI, MS_MAX_HTTP_URL_LEN + 1)
	== false)
    {
	XDEBUG_ERR1_1("Length of objectURI is greater than allowed (max  %d). Returning error", 
		      MS_MAX_HTTP_URL_LEN);
	XERR_RAISE(abr_download_status, ABR_DOWNLOAD_MALFORMED_URI);
    }

    
    req.type = NFY_ABR_TYPE_RETRIEVE_CHUNK;
   
    req.u.abr_buffer_data.is_pointer_file = XFALSE;
    
    p_abrsrc->m_IsBufferingSemTaken = XTRUE;

#ifdef ABR_BYTE_RANGE_SUPPORTED
    if (byte_range_offset != NULL && byte_range_length != NULL)
    {
        XDEBUG_TRACE3_2("Got new range offset and length from ABR. offset=%llu, length=%llu", *byte_range_offset, *byte_range_length);
        req.u.abr_buffer_data.is_byte_range_set = XTRUE;
        req.u.abr_buffer_data.byte_range_offset = *byte_range_offset;
        req.u.abr_buffer_data.byte_range_length = *byte_range_length;
    }
    else
    {
        req.u.abr_buffer_data.is_byte_range_set = XFALSE;
    }
#endif

    /* switching to event manager thread to handle the event */
    p_abrsrc->SwitchToEventManager(p_abrsrc,
				   &req);
    
    /* hold this function (ABR buffering thread)until we're done with the data injection */    
    p_abrsrc->TakeAbrBufferingSemaphore();    
    
    /* as we're working in Async download way,
       zeroing the returned cyclic buffer to signal ABRlib that it's not relevant
       the cyclic buffer will be return by the 'continue calls' */
    memset(p_circular_buffer_entry,0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));

    /* We also need to zero the ABR_CIRCULAR_BUFFER_ENTRY that is returned to ABRlib
       in case we decide we have insufficient memory to download a segment. */
    p_abrsrc->ClearAbrReadCyclicBuffer();
    
    p_abrsrc->GetAbrDownloadStatus(&abr_download_status);
XDEBUG_EXIT_POINT:
    return abr_download_status;        
}


/*---------------------------------------------------------------------------*/    
/** 
 * @brief used by ABR to download non Data object like pointer file. 
 the reason for having a different function for those objects
 is to enable MS to use a different buffer than the chunk input for non aligned to 188 object 
 * @pre 
 * 
 * @param downloadHandle Handle of the ABR Http download session
 * @param objectURI URI of the object to download
 * @param p_p_objectData out param to hold the pointer to the downloded object
 * @param p_objectDataLength  length of the downloaded object
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
int  AbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** p_p_objectData, unsigned long* p_objectDataLength)
{    
    XDEBUG_DEFINE_FUNC_INFO("AbrDownloadObject");
    
    NFY_ABR_REQUEST 	 req;
    ABR_DOWNLOAD_STATUS  abr_download_status = ABR_DOWNLOAD_COMPLETE;     
    ABRSRC_FILTER  	*p_abrsrc   	     = (ABRSRC_FILTER*)downloadHandle;

    XDEBUG_TRACE3_0("ABR lib requestes to retrieve the pointer file");

    if (MSUTILS::SafeStringCopy(req.u.abr_buffer_data.url, objectURI, MS_MAX_HTTP_URL_LEN + 1)
	== false)
    {
	XDEBUG_ERR1_1("Length of objectURI is greater than allowed (max  %d). Returning error", 
		      MS_MAX_HTTP_URL_LEN);
	XERR_RAISE(abr_download_status, ABR_DOWNLOAD_MALFORMED_URI);
    }


    req.type = NFY_ABR_TYPE_RETRIEVE_CHUNK;
    req.u.abr_buffer_data.is_pointer_file = XTRUE;

#ifdef ABR_BYTE_RANGE_SUPPORTED
    /* We don't have a byte range to set on the request here */
    req.u.abr_buffer_data.is_byte_range_set = XFALSE;
#endif

    p_abrsrc->m_IsBufferingSemTaken = XTRUE;

    /* switching to event manager thread to handle this event */
    p_abrsrc->SwitchToEventManager(p_abrsrc,
				   &req);
    
    /* hold this function (ABR buffering thread)until we're done with the data injection */    
    p_abrsrc->TakeAbrBufferingSemaphore();    
    
    p_abrsrc->GetPointerFileBuffer(p_p_objectData,
				   p_objectDataLength);
	
    p_abrsrc->GetAbrDownloadStatus(&abr_download_status);
    
XDEBUG_EXIT_POINT:
    return abr_download_status;            
}


/*---------------------------------------------------------------------------*/    
/** 
 * @brief Release the data allocated by AbrDownloadObject().
 * @pre 
 * 
 * @param abr_session the ABR lib buffering and delivering shared session handle
 * @param p_objectData pointer to the object to free (should be the buffer of the pointer file)
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void AbrFreeObjectData(ABR_SESSION abr_session, char* p_objectData)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrDownloadObject");
    
    NFY_ABR_REQUEST 	 req;
    ABRSRC_FILTER   *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
    XDEBUG_TRACE3_1("pointer file Buffer to free is: %u", p_objectData);    
    
    req.type = NFY_ABR_TYPE_FREE_POINTER_FILE;
    req.u.p_pointer_file_buffer_to_free = p_objectData;
    
    /* switching to event manager thread to free the needed object resources */
    p_abrsrc->SwitchToEventManager(p_abrsrc,
				   &req);
    
    /* hold this function (ABR buffering thread)until we're done with the data freeing */    
    p_abrsrc->TakeAbrFreeChunkSemaphore();            
    
    return;
}

/*---------------------------------------------------------------------------*/    
/** 
 * @brief Called by the ABR lib to free a chunk that was presented already
 * @pre 
 * 
 * @param abr_session the ABR lib buffering and delivering shared session handle
 * @param p_circular_buffer_entry cyclic buffer descriptor (chunk input) 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void AbrFreeCyclicObjectData(ABR_SESSION abr_session, ABR_CIRCULAR_BUFFER_ENTRY *p_circular_buffer_entry)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrFreeCyclicObjectData");
    
    NFY_ABR_REQUEST 	 req;
    ABRSRC_FILTER  	*p_abrsrc   = (ABRSRC_FILTER*)p_circular_buffer_entry->user_data;
    
    XDEBUG_TRACE3_4("Buffer to free is: buff_length =%u, p_buff=%x, buff_aux_length=%d, p_buff_aux=%u",
		    p_circular_buffer_entry->buff_length, 
		    p_circular_buffer_entry->p_buff,
		    p_circular_buffer_entry->buff_aux_length, 
		    p_circular_buffer_entry->p_buff_aux);    
    
    req.type = NFY_ABR_TYPE_FREE_CHUNK;
    req.u.p_abr_cyclic_buff_to_free = p_circular_buffer_entry;
    
    /* switching to event manager thread to free the needed object resources */
    p_abrsrc->SwitchToEventManager(p_abrsrc,
				   &req);
    
    /* hold this function (ABR buffering thread)until we're done with the data freeing */    
    p_abrsrc->TakeAbrFreeChunkSemaphore();            
    
    return;
}

/*---------------------------------------------------------------------------*/    
/** 
 * @brief called by the ABR lib to cancle an  downloading
 * @pre 
 * 
 * @param downloadHandle 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void AbrCancelDownload(ABR_HTTP_HANDLE downloadHandle) 
{
    XDEBUG_DEFINE_FUNC_INFO("AbrCancelDownload");

     NFY_ABR_REQUEST 	 req;
     ABRSRC_FILTER  	*p_abrsrc   = (ABRSRC_FILTER*)downloadHandle;
     
    XDEBUG_TRACE1_0("ABR request to cancel current chnuk download");
            
    req.type = NFY_ABR_CANCEL_CHUNK_DOWNLOAD;

    p_abrsrc->m_IsCancellingSemTaken = XTRUE;

    /* switching to event manager thread to free the needed object resources */
    p_abrsrc->SwitchToEventManager(p_abrsrc,
				   &req);	    
    
    p_abrsrc->TakeAbrCancelSemaphore();
    
    return;
}

/*---------------------------------------------------------------------------*/    
enum ABR_DOWNLOAD_STATUS AbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle,
							 const int timeoutMs,
							 const unsigned long minimumTransferAmount, 
							 ABR_CIRCULAR_BUFFER_ENTRY *p_objectData,
							 ABR_DOWNLOAD_OBJECT_SIZE *p_totalObjectSize)

{
    XDEBUG_DEFINE_FUNC_INFO("AbrContinueDownloadCyclicObject");

    NFY_ABR_REQUEST 	 	 req;
    enum ABR_DOWNLOAD_STATUS 	 abr_download_status = ABR_DOWNLOAD_IO_PENDING;
    ABRSRC_FILTER  		*p_abrsrc   	     = (ABRSRC_FILTER*)downloadHandle;
    
    XULONG amount_left_to_download_in_chunk = minimumTransferAmount;

    /* sanity check to verify we got the right handle (this filter object) from the ABR lib */
    MS_ASSERT(downloadHandle == AbrGetUserData(p_abrsrc->GetAbrSession()));

    /* if we have content length, limit the num bytes to read to the amunt left to read */
    if(p_abrsrc->GetChunkSize() != (unsigned long)ILEGAL_CHUNK_SIZE)
    {	
	amount_left_to_download_in_chunk = p_abrsrc->GetChunkSize() - p_abrsrc->GetNumDownloadedBytes();
    }    
    
    req.type = NFY_ABR_TYPE_CONTINUE_DOWNLOAD;
    
    /* afisher @hack until abrlib will fix itself to change the '1' to 188 */
    if(minimumTransferAmount == 1)
    {
	req.u.abr_continue_download.size = 188;
    }
    else
    {
	req.u.abr_continue_download.size = MIN(minimumTransferAmount, amount_left_to_download_in_chunk);
    }
        
    if (timeoutMs >= MS_MAX_TIMEOUT)
    {
	req.u.abr_continue_download.timeout = MS_MAX_TIMEOUT - 1 ;	
    }
    else
    {
    req.u.abr_continue_download.timeout = timeoutMs;	

    }

    XDEBUG_TRACE3_2("continue chunk dowanload request from ABR: timeout=%lu size=%lu", timeoutMs, req.u.abr_continue_download.size);       
    
    p_abrsrc->m_IsBufferingSemTaken = XTRUE;

    /* switching to event manager thread to handle the event */
    p_abrsrc->SwitchToEventManager(p_abrsrc,
				   &req);
    
    /* hold this function (ABR buffering thread)until we're done with the data injection */    
    p_abrsrc->TakeAbrBufferingSemaphore();    
    
    p_abrsrc->GetAbrReadCyclicBuffer(p_objectData);
     
    XDEBUG_TRACE3_4("Cyclic buffer entry goes to ABR is: buff_length =%lu, p_buff=%x, buff_aux_length=%lu, p_buff_aux=%x",
		    p_objectData->buff_length,
		    p_objectData->p_buff,
		    p_objectData->buff_aux_length,
		    p_objectData->p_buff_aux);
    
    /* saving this filter object as a user data in the cyclic buffer entry to be used in the Free function */
    p_objectData->user_data = p_abrsrc;

    *p_totalObjectSize = p_abrsrc->GetChunkSize();

    p_abrsrc->GetAbrDownloadStatus(&abr_download_status);
    
    XDEBUG_TRACE3_1("*p_totalObjectSize=%lld",*p_totalObjectSize);
    return abr_download_status;        

}

int AbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrGetPendingDownloadCyclicObjectSize");

    *objectSize = ((ABRSRC_FILTER*)downloadHandle)->GetChunkSize();
    XDEBUG_TRACE3_1("objectSize=%lld",*objectSize);
    return 1;
}

/**
 * Called by the ABR lib to query the response for the header specified.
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
ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE handle, const char *const responseHeader, const char ** const responseValue)
{
    XDEBUG_DEFINE_FUNC_INFO("AbrGetResponseHeader");

    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)handle;
    ABR_HEADER_PARSE_STATUS parseStatus;

    parseStatus = p_abrsrc->GetResponseHeader(responseHeader, responseValue);
    
    XDEBUG_TRACE3_2("responseHeader=%s : parseStatus=%d",responseHeader,parseStatus);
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
void ABRSRC_FILTER::ABRDataCallback(ABR_SESSION 		abr_session, 
					   const char* const 	p_data,
					   const unsigned long 	data_length)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRDataCallback");

    NFY_ABR_REQUEST 	 req;
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
    /* sanity check to verify that ABR and our object have the same session hanlde */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    req.type 				  = NFY_ABR_TYPE_DATA_DELIVERY;
    req.u.abr_delivery_data.p_data 	  = (char*)p_data;
    req.u.abr_delivery_data.data_length   = data_length;
    req.u.abr_delivery_data.delivery_type = DATA_DELIVERY_TYPE_TS_PLAYBACK;
    
    /*data goes to demux must be in quantum of packet size */
    MS_ASSERT((data_length % 188) == 0);
    
    XDEBUG_TRACE3_2("abr data: p_data=%p, data_length=%d",
		    (char*)req.u.abr_delivery_data.p_data,
		    (int)req.u.abr_delivery_data.data_length);
    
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

/*---------------------------------------------------------------------------*/    
void ABRSRC_FILTER::ABRHandlePesCallback(ABR_SESSION 	abr_session, 
					 const ABR_PES *const p_pes)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRHandlePesCallback");

    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    uint64_t             low_64_mask  = 0x00000000ffffffff;    
    uint32_t             pts_low;
    uint32_t             pts_high;
    NFY_ABR_REQUEST 	 req;

    /* sanity check to verify that ABR and our object have the same session hanlde */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    /* currently althogh the ABR API alows more than 1 buffer, 
       there is an agreemenet with the ABR component (documented in WP2224) 
       that only *one* buffer is allowed in this CB */
    MS_ASSERT(p_pes->_dataCount == 1);
    
    req.type 				  = NFY_ABR_TYPE_DATA_DELIVERY;    		
    req.u.abr_delivery_data.p_data        = (char*)p_pes->_data->_data;
    req.u.abr_delivery_data.data_length   = (XULONG)p_pes->_data->_dataLength;
    req.u.abr_delivery_data.delivery_type = DATA_DELIVERY_TYPE_ES_PLAYBACK;

    if(p_pes->_pts != ABR_PTS_90_KHZ_UNDEFINED)
    {
	/* converting  int64 to XI64 */
	pts_high 			     = (p_pes->_pts >> 32) & low_64_mask;
	pts_low 			     = (p_pes->_pts & low_64_mask);
    }
    else
    {
	/* if the PTS from ABRlib is invalid, mark it as invalid in the MS way (The MSB should be set) */
	pts_high 			     = 0x80000000;
	pts_low 			     = 0x0;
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
    
    return;
}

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
void ABRSRC_FILTER::ABRRenderDataCallback(ABR_SESSION abr_session, const ABR_RENDER_TYPE render_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRRenderDataCallback");

    NFY_ABR_REQUEST      req;
    ABRSRC_FILTER       *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);

    /* sanity check to verify that ABR and our object have the same session hanlde */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    req.type = NFY_ABR_TYPE_RENDER_DATA;
    req.u.abr_render_data.render_type = render_type;

    XDEBUG_TRACE1_1("abr render data type = %d", req.u.abr_render_data.render_type);
    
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
/** @brief Copy the chunk info structure supplied from ABRlib into a notify
 *  request structure.
 *  This method will be called from the context of ABRlib so requires a pointer
 *  to the correct ABRSRC filter instance.
 *  
 *  @param[in] p_abrsrc Pointer to the ABRSRC_FILTER instance.
 *  @param[in] p_chunk_info info described the first chunk to be delivered (PAT, PMT, ECM, I frame indexing)
 *  @param[in] following_buffer_flush Flag to indicate if the chunk follows a buffer flush
 *  @param[in] following_ecm_change Flag to indicate if the chunk follows an ecm change.
 *  @param[in] p_req Pointer to notify request structure to populate.
 */
void ABRSRC_FILTER::CopyChunkInfo(ABRSRC_FILTER *p_abrsrc,
                                  const ABR_CHUNK_INFO *p_chunk_info, 
                                  int following_buffer_flush,
                                  int following_ecm_change,
                                  NFY_ABR_REQUEST *p_req)
{
    XULONG    num_ecms = 0;           
    XULONG    x = 0;

    XDEBUG_DEFINE_FUNC_INFO_STATIC("CopyChunkInfo");

    /* in case of DRM, there can be ECMs in the stream, but we don't want them to be rasied up to verifier like in NDS CA world */
    if(p_abrsrc->m_p_drm_client != NULL)
    {
        num_ecms = 0;
    }
    else
    {
        num_ecms = p_chunk_info->_ecmCount;
        if (num_ecms > MAX_ECMS_EXPECTED_IN_CHUNK) 
        {
            XDEBUG_WARN1_2("Chunk contains %d ECMS - only %d are supported so some will be lost", num_ecms, MAX_ECMS_EXPECTED_IN_CHUNK);
            num_ecms = MAX_ECMS_EXPECTED_IN_CHUNK;
        }
    }
    
    XDEBUG_TRACE1_4("p_chunk_info->_pmt=%x, p_chunk_info->_pmtLength=%d, following_ecm_change=%d, folowing_buffer_flush=%d",
            p_chunk_info->_pmt, p_chunk_info->_pmtLength, following_ecm_change, following_buffer_flush);
    
    /* copying the data each field separately as there are some pointers on the ABR lib stack */
    if (p_chunk_info->_patLength > PAT_PMT_BUFFER_MAX_SIZE) 
    {
        XDEBUG_WARN1_2("Chunk contains PAT of length %d - only %d is supported so some will be lost", p_chunk_info->_patLength, PAT_PMT_BUFFER_MAX_SIZE);
        p_req->u.ms_chunk_info.pat_length = PAT_PMT_BUFFER_MAX_SIZE;
    }
    else
    {
        p_req->u.ms_chunk_info.pat_length = p_chunk_info->_patLength;
    }
    memcpy(p_req->u.ms_chunk_info.pat_buff, p_chunk_info->_pat, p_req->u.ms_chunk_info.pat_length);

    if (p_chunk_info->_pmtLength > PAT_PMT_BUFFER_MAX_SIZE) 
    {
        XDEBUG_WARN1_2("Chunk contains PMT of length %d - only %d is supported so some will be lost", p_chunk_info->_pmtLength, PAT_PMT_BUFFER_MAX_SIZE);
        p_req->u.ms_chunk_info.pmt_length = PAT_PMT_BUFFER_MAX_SIZE;
    }
    else
    {
        p_req->u.ms_chunk_info.pmt_length = p_chunk_info->_pmtLength;
    }
    memcpy(p_req->u.ms_chunk_info.pmt_buff, p_chunk_info->_pmt, p_req->u.ms_chunk_info.pmt_length);
    
    for(x=0; x < num_ecms; x++)
    {
        p_req->u.ms_chunk_info.ecms_pointers[x] = p_chunk_info->_ecms[x];
        p_req->u.ms_chunk_info.ecm_lengths[x] = p_chunk_info->_ecmLengths[x];
    }
    p_req->u.ms_chunk_info.ecm_count = num_ecms;
    
    p_req->u.ms_chunk_info.is_psi_changed_flag = p_chunk_info->_psiChangedFlag;
    p_req->u.ms_chunk_info.first_chunk_PTS = p_chunk_info->_firstPTS;

    if(following_buffer_flush == 1)
    {
        p_req->u.ms_chunk_info.is_followoing_buffer_flush = XTRUE;
    } 
    else
    {
        p_req->u.ms_chunk_info.is_followoing_buffer_flush = XFALSE;
    }

    if(following_ecm_change == 1)
    {
        p_req->u.ms_chunk_info.is_followoing_ecm_change = XTRUE;
    } 
    else
    {
        p_req->u.ms_chunk_info.is_followoing_ecm_change = XFALSE;
    }
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief callback from the ABR lib to infor that data is ready to be delivered
 Actual delivery will start only when MS called to the ABR StartSession function
 * @pre 
 * 
 * @param abr_session the ABR lib buffering and delivering shared session handle
 * @param p_chunk_info info described the first chunk to be delivered (PAT, PMT, ECM, I frame indexing)
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::ABRStreamingReadyCallback(ABR_SESSION 	     abr_session,
					      const ABR_CHUNK_INFO   	*p_chunk_info,
					      int 			 folowing_buffer_flush,
					      int                         following_ecm_change)
{    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStreamingReadyCallback");
    
    NFY_ABR_REQUEST req;

    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
    XDEBUG_TRACE1_0("Streaming is ready callback!!");
    
    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);

    p_abrsrc->CopyChunkInfo(p_abrsrc, 
                            p_chunk_info, 
                            folowing_buffer_flush, 
                            following_ecm_change, 
                            &req);
    /* we're using the same functions of start chunk as the fuctionality of both of them is the same */
    req.type = NFY_ABR_STREAMING_READY;
    /* req.u.abr_chunk_info = *p_chunk_info; */
    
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
void ABRSRC_FILTER::ABRDeliveryModeChamgeCompletedCallback(ABR_SESSION abr_session,
								  const enum ABR_DELIVERY_MODE oldDeliveryMode,
								  const enum ABR_DELIVERY_MODE newDeliveryMode)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRDeliveryModeChamgeCompletedCallback");

    NFY_ABR_REQUEST req;
    
    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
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
 * @brief callback from the ABR lib to supplies the ECM of chunk x+1 while delivering data from chunk x. 
 in order ot have the CW ready ahead and avoid gliches at key period chane pointn
 * @pre 
 * 
 * @param abr_session the ABR lib buffering and delivering shared session handle
 * @param p_chunk_info info described the first chunk to be delivered (PAT, PMT, ECM, I frame indexing)
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::ABRHandleDelayStartCallback(ABR_SESSION 	     abr_session,
							const ABR_CHUNK_INFO   *p_chunk_info)
{    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRHandleDelayStartCallback");
    
    NFY_ABR_REQUEST req;

    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
    XDEBUG_TRACE1_0("Delay Start callback!!");
    
    /* sanity check to verify that ABR and our object are in the same session */
    MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session);
    
    /* we're using the same functions of start chunk as the fuctionality of both of them is the same */
    req.type = NFY_ABR_DELAY_START;

    p_abrsrc->CopyChunkInfo(p_abrsrc, 
                            p_chunk_info, 
                            0, 
                            0, 
                            &req);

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
 * @param abr_sessoin session of ABRlib
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::ABRChunkLossOnFirstChunkCallback(ABR_SESSION abr_session)
{
    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRChunkLossOnFirstChunkCallback");
    
    NFY_ABR_REQUEST req;
    
    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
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
void ABRSRC_FILTER::ABRStartChunkCallback(ABR_SESSION 	   	 abr_session,
						 const ABR_CHUNK_INFO   *p_chunk_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStartChunkCallback");
    
    NFY_ABR_REQUEST 	req;

    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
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
	
    p_abrsrc->CopyChunkInfo(p_abrsrc, 
                            p_chunk_info, 
                            0, 
                            0, 
                            &req);
	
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
void ABRSRC_FILTER::ABRStartOfContentCallback(ABR_SESSION      abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStartOfContentCallback");

    NFY_ABR_REQUEST req;

    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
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
void ABRSRC_FILTER::ABREndOfContentCallback(ABR_SESSION      abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABREndOfContentCallback");

    NFY_ABR_REQUEST req;

    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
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
void ABRSRC_FILTER::ABREndChunkCallback(ABR_SESSION 		abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABREndChunkCallback");

    NFY_ABR_REQUEST req;

    ABRSRC_FILTER *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);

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
void ABRSRC_FILTER::ABRHandleReviewBufferExpiringCallback(ABR_SESSION   abr_session,
								 XULONG expiring_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRHandleReviewBufferExpiringCallback");

    NFY_ABR_REQUEST 	req;

    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);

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

void ABRSRC_FILTER::ABRStatusCatcherCallback(ABR_SESSION 	abr_session,
						    ABR_STATUS          abr_status_catcher_code)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStatusCatcherCallback");

    NFY_ABR_REQUEST 	req;

    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);


    XDEBUG_TRACE3_0("in");
    /* sanity check to verify that ABR and our object are in the same session */
    /* MS_ASSERT(p_abrsrc->GetAbrSession() == abr_session); */
    
    req.type 	      = NFY_ABR_STATUS_CATCHER;
    req.u.abr_status_catcher_code = abr_status_catcher_code;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			 p_abrsrc,
			 &req,
			 sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/    

void ABRSRC_FILTER::ABRStartOfAssetDownloadCallback(ABR_SESSION abr_session, 
						    const ABR_ASSET_INFO *p_asset_info)
    
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStartOfAssetDownloadCallback");

    NFY_ABR_REQUEST 	req;
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);

    req.type 	      	 = NFY_ABR_UPDATE_ASSET_INFO;
    req.u.abr_asset_info = *p_asset_info;

    XDEBUG_TRACE1_1("Got asset duration from ABRlib %u", req.u.abr_asset_info._assetDurationMs);
    XDEBUG_TRACE1_1("Got asset type from ABRlib %d", req.u.abr_asset_info._assetType);

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			 p_abrsrc,
			 &req,
			 sizeof(NFY_ABR_REQUEST));
    return;
}

/*---------------------------------------------------------------------------*/    
/** 
 * @brief A CB from ABR to signal a pointer file retrival Err, we always tell ABR that in thios case we ant it to retry download it 
          rather than wait for new tuning
 * @pre 
 * 
 * @param abr_session 
 * @param abrStatus
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
RETRIEVAL_ERROR_ACTION ABRSRC_FILTER::ABRPointerFileRetrivalError(ABR_SESSION abr_session,
									 ABR_STATUS abrStatus)
{    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStatusCatcherCallback");
    
    XDEBUG_WARN1_0("Abrlib failed to download pointer file, request a retry");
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
void ABRSRC_FILTER::ABRExposeStatusCallback(ABR_SESSION abr_session,
						  const ABR_FEEDBACK_DETAIL *p_abr_diagnostic)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRExposeStatusCallback");

    NFY_ABR_REQUEST     req;
    ABRSRC_FILTER   *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_0("in");

    req.type          = NFY_ABR_DIAGNOSTIC_EVENT;
    req.u.abr_diagnostic_info = *p_abr_diagnostic;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
             p_abrsrc,
             &req,
             sizeof(NFY_ABR_REQUEST));

    /* blocking this call until the required action is done in the event manager thread */
    p_abrsrc->TakeAbrDiagnosticSemaphore();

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
ABR_PTS_90_KHZ ABRSRC_FILTER::ABRGetPTSCallBack(ABR_SESSION abr_session)
{    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRGetPTSCallBack");
    
    NFY_ABR_REQUEST 	 req;
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    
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
void ABRSRC_FILTER::ABRRefreshSubChannelsCallback(ABR_SESSION abr_session,
						  ABR_SUBCHANNEL_DETAIL *subchannels,
						  int num_of_subchans,
						  XULONG chunk_duration_milli)
{

   XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRRefreshSubChannelsCallback");   
   
   NFY_ABR_REQUEST 	 req;
   ABRSRC_FILTER 	*p_abrsrc 		 = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
   XULONG 		 chunk_input_buffer_size = 0;
   int 			 num_chunks_in_buffer 	 = 4;	/*ABR-lib always holds 4 chunks in the buffer*/
   XULONG 		 max_kbps_bitrate 	 = 0xffffffff;  /* init the max bitrate with some non realistic high number */
   int 			 i;
   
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
	   chunk_input_buffer_size = p_abrsrc->m_buffer.GetCapacity();
	   XDEBUG_TRACE1_1("buffer size is %lu", chunk_input_buffer_size);
	   
       max_kbps_bitrate = (chunk_input_buffer_size*8 /*cnvrt to bits*/ ) / (num_chunks_in_buffer * (chunk_duration_milli/1000));
       max_kbps_bitrate /= 1024; /* convert to kpps */
       /* in order to avoid cases of not enough buffer space in the buffer, 
	  we're reducing 10% from the allowed max birate
	  because of the variation in the bitrate of  the stream
	  and the variation of the chunk duraton */
       max_kbps_bitrate -=  max_kbps_bitrate/10; 
       XDEBUG_TRACE1_1("max_kbps_bitrate is %lu", max_kbps_bitrate);
       }

       memset(&req,0,sizeof(NFY_ABR_REQUEST));

       for(i=0;i<num_of_subchans;i++)
       {
           if(subchannels[i]._bitrate > max_kbps_bitrate)
           {
               subchannels[i]._canBeSelected = 0;
           }
           else
           {
               subchannels[i]._canBeSelected = 1;

               /* store subchannels info in the request object */
               req.u.sub_channels.list[i] = subchannels[i]._bitrate;
               if (NULL != subchannels[i]._name)
               {
                   req.u.sub_channels.name[i] = (char *)subchannels[i]._name;
               }
               else
               {
                   req.u.sub_channels.name[i] = NULL;
               }

               req.u.sub_channels.actual_num++;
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

       /* blocking this call until the required action is done in the event manager thread */
       p_abrsrc->TakeAbrDiagnosticSemaphore();
   }
   return;
}

ABR_PERSIST_FULL_MANIFEST_RETURNS ABRSRC_FILTER::ABRPersistFullManifestCallback(ABR_SESSION abr_session,
										const char* p_data,
										const int data_length,
										const char *manifestUrl)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRPersistFullManifestCallback");   
    
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    NFY_ABR_REQUEST 	 req;

    XDEBUG_TRACE1_2("persist full manifest, p_data=0x%x, length=%d", p_data, data_length);

    req.type = NFY_ABR_TYPE_DATA_DELIVERY;   
    
    req.u.abr_delivery_data.p_data 	                    = (char*)p_data;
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

ABR_PERSIST_FULL_SEGMENT_RETURNS ABRSRC_FILTER::ABRPersistFullSegmentCallback(ABR_SESSION abr_session,
									      const unsigned char *p_data, 
									      const unsigned long data_length, 
									      const ABR_CHUNK_INFO *p_chunkInfo, 
									       ABR_SEGMENT_INFO *p_segmentInfo, 
									      ABR_DOWNLOAD_PROGRESS *p_downloadProgress)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRPersistFullSegmentCallback");   
    
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    NFY_ABR_REQUEST 	 req;

    XDEBUG_TRACE3_2("persist full segment, p_data=0x%x, length=%d, url=%s", p_data, data_length);
    
    req.type = NFY_ABR_TYPE_DATA_DELIVERY;   
    
    req.u.abr_delivery_data.p_data 	                  = (char*)p_data;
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
void ABRSRC_FILTER::ABRRefreshStreamCallback(ABR_SESSION abr_session, 
					     ABR_STREAM_DETAIL *p_streams,
					     const int noOfStreams)
{
    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRRefreshStreamCallback");   
    
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);
    NFY_ABR_REQUEST 	 req;
    int 		 i 	  = 0;

    XDEBUG_TRACE1_1("num of stream componnet is %d", noOfStreams);
    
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
void ABRSRC_FILTER::HandleStartChunkABREvent(MS_CHUNK_INFO  *p_ms_chunk_info)
{
    
    XDEBUG_DEFINE_FUNC_INFO("HandleStartChunkABREvent");  
    
    XDEBUG_TRACE3_0("In");    
    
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
void ABRSRC_FILTER::HandleStreamingReadyABREvent(MS_CHUNK_INFO  *p_ms_chunk_info)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleStreamingReadyABREvent");  
    
    XDEBUG_TRACE3_0("In");    
    
    /* first thing, mark the stream as ready */
    m_is_streaming_ready = XTRUE;
           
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
		    if(m_is_content_scrambled == XTRUE)
		    {
#ifdef ABR_EVOLUTIOIN_TYPE
			/* goign to sleep the delay start period to let the ECM be ready, will change the state and report done to the client 
			   in the timer tick callback */
			XDEBUG_TRACE1_1("waiting %d milliseconds before starting ABR delivery for the CW to be ready", DELAY_START_IN_MILLI);
			m_set_position_delay_start_timer.Set(DELAY_START_IN_MILLI); 
#elif defined (ABR_FUSION_TYPE)
			/*here if MW is Fusion */
			XDEBUG_TRACE1_0("waiting to CW status before starting ABR delivery for the CW to be ready");
			/* reporting SetPosition done and only after getting CW status indication we'll start the ABRlib data delivery if needed */
			m_is_waiting_cw_after_set_position = XTRUE;
			PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
			NotifySetPositionDone();
#endif
		    }
		    else
		    {		
			m_in_set_position_anable_injection = XTRUE;
			/* signal ABR-lib to start the data delivery back */
			StartAbr(XFALSE /* not part of a job */,
				 XTRUE/* notification is needed*/);
		    }
		}
		else
		{
		    /* here if the set position was called during pause,
		       in this case we are not starting back the ABR delivery, but expecting SetSpeed 
		       call from the high level to do it */
		    PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
		    
		    if(m_is_content_scrambled == XTRUE)
		    {
#ifdef ABR_EVOLUTIOIN_TYPE
			/* goign to sleep the delay start period to let the ECM be ready, will change the state and report done to the client 
			   in the timer tick callback */
			XDEBUG_TRACE1_1("waiting %d milliseconds before starting ABR delivery for the CW to be ready", DELAY_START_IN_MILLI);
			m_set_position_delay_start_timer.Set(DELAY_START_IN_MILLI); 
#elif defined (ABR_FUSION_TYPE)
			/*here if MW is Fusion */
			XDEBUG_TRACE1_0("waiting to CW status before starting ABR delivery for the CW to be ready");
			m_is_waiting_cw_after_set_position = XTRUE;
			NotifySetPositionDone();
#endif
		    }
		    else
		    {
			XDEBUG_TRACE1_0("SetPosition operation is done. we're in pause waiting to SetSpeed command to start play");
			NotifySetPositionDone();
		    }       		    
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
#elif defined (ABR_FUSION_TYPE) || defined (HIJACK_ABR)		
		/* if content is clear, no need to wait for CW status notification,
		   we can restart the ABR data delivery once getting the StreamingReady CB from ABR-lib */
		if(m_is_content_scrambled == XFALSE)
		{       	    
		    m_is_chunk_loss_reported = XFALSE;
		    
		    XDEBUG_TRACE3_0("Clear content, AbrStreamingReady notification is enough to start back the data injection after chunk loss");
		    
		    StartAbr(XFALSE /* not part of a job */,
			     XFALSE/* notification is not needed*/);   	    
		}    	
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
void ABRSRC_FILTER::HandleChunkInfo(MS_CHUNK_INFO  *p_ms_chunk_info) 
{
    XDEBUG_DEFINE_FUNC_INFO("HandleChunkInfo");
    
    XI64 pat_start_packet64;
    XI64 pmt_start_packet64;
    XI64 ecm_start_packet64;

    ITEM_EVENT 		item_event;
    /* PAT will always be the first packet in the chunk, so as the packet counter always hold the packet number of the next chunk we can use it*/
    XI64Set(&pat_start_packet64,
	    &m_packets_number_counter);
    
    /* the PMT always will be the next packet after the PAT in the beginning of each chunk */
    XI64Add(&pmt_start_packet64,
	    &pat_start_packet64,
	    &ms_one64);
    
    /* the first ECM always will be immidiately after the PMT */
    XI64Add(&ecm_start_packet64,
	    &pmt_start_packet64,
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
	    
	    /* if there are ECMs (not a clear stream) raise it up */
	    if(p_ms_chunk_info->ecm_count > 0)
	    { 
		RaiseEcmsToClient(p_ms_chunk_info->ecms_pointers,		     
				  p_ms_chunk_info->ecm_lengths,
				  p_ms_chunk_info->ecm_count,
				  &ecm_start_packet64);
	    }
	    else
	    {
		XDEBUG_TRACE3_0("no ECM in this chunk, probably this is a clear stream");
	    }
	    break;
	    
	case E_PMT_FSM_STATE_SHOULD_NOT_RAISE:
	    XDEBUG_TRACE3_0("PMT was probably raised already, not raising it again");		    
	    /* start streaming sequence is done, from now on, raise the PMT everytime when  there is update */
	    m_pmt_fsm_state = E_PMT_FSM_STATE_SHOULD_RAISE;
	    /* if there are ECMs (not a clear stream) raise it up */
	    if(p_ms_chunk_info->ecm_count > 0)
	    { 
		RaiseEcmsToClient(p_ms_chunk_info->ecms_pointers,		     
				  p_ms_chunk_info->ecm_lengths,
				  p_ms_chunk_info->ecm_count,
				  &ecm_start_packet64);
	    }
	    else
	    {
		XDEBUG_TRACE3_0("no ECM in this chunk, probably this is a clear stream");
	    }
	    break;

	case E_PMT_FSM_STATE_SHOULD_RAISE:			
	    /* stay in stady streaming state */
	    m_pmt_fsm_state = E_PMT_FSM_STATE_SHOULD_RAISE;
	    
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
	    
	    /* if there are ECMs (not a clear stream) raise it up */
	    if(p_ms_chunk_info->ecm_count > 0)
	    { 
		RaiseEcmsToClient(p_ms_chunk_info->ecms_pointers,		     
				  p_ms_chunk_info->ecm_lengths,
				  p_ms_chunk_info->ecm_count,
				  &ecm_start_packet64);
	    }
	    else
	    {
			XDEBUG_TRACE3_0("no ECM in this chunk, probably this is a clear stream");
	    }
	    break;		
    }    
    
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::HandleDeliveryModeChangedABREvent(const ABR_DELIVERY_MODE_INFO *p_abr_delivery_mode_info)
{
    
    XDEBUG_DEFINE_FUNC_INFO("HandleDeliveryModeChangedABREvent");
        
    if(p_abr_delivery_mode_info->new_state == ABR_DELIVERY_MODE_PAUSED)
    {
	/* we should reached here only if the speed command we are in process of is to speed "0" */
	MS_ASSERT(m_speed_info.speed == 0);
	
	if(p_abr_delivery_mode_info->old_state != ABR_DELIVERY_MODE_PAUSED)
	{	    	    
	    SendSetSpeedFilterCommand(m_speed_info.speed);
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
 * @brief Handles callback from the ABR lib to supplies the ECM of chunk x+1 while delivering data from chunk x. 
 in order ot have the CW ready ahead and avoid gliches at key period chane pointn
	  
 * @pre 
 * 
 * @param p_ms_chunk_info struct that include the chunk meta data
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::HandleDelayStartABREvent(MS_CHUNK_INFO  *p_ms_chunk_info)
{
    
    XDEBUG_DEFINE_FUNC_INFO("HandleDelayStartABREvent");
   
    if(p_ms_chunk_info->ecm_count > 0)
    { 
	XDEBUG_TRACE3_0("Raise next ecm to client");
	
	RaiseEcmsToClient(p_ms_chunk_info->ecms_pointers,		     
			  p_ms_chunk_info->ecm_lengths,
			  p_ms_chunk_info->ecm_count,
			  &m_packets_number_counter);
    }
    else
    {
	XDEBUG_TRACE1_0("Delay start callback was called without ECMs (probably a clear stream)");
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
void ABRSRC_FILTER::HandleFirstChunkIsLossABREvent(void)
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
void ABRSRC_FILTER::HandleStartOfContentABREvent(void)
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
void ABRSRC_FILTER::HandleEndOfContentABREvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEndOfContentABREvent");
    ITEM_EVENT    	 item_event;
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
        DLI_SERVER::DownloadDone(m_p_item->GetXconnection(),DownloadDoneCallback ,this); 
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
void ABRSRC_FILTER::HandleEndChunkABREvent(void)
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
void ABRSRC_FILTER::HandleChunklossABREvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleChunklossABREvent");

    XDEBUG_TRACE3_0("ABR lib raised chunk loss event");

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
void ABRSRC_FILTER::HandleRefreshSubChannelsList(ABR_SUB_CHANNELS_INFO *p_sub_channels_info)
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
		    DLI_SERVER::UpdateDurationAndSelectedBitrate(m_p_item->GetXconnection(),
								 m_bitrate,
								 m_asset_duration); 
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
 * @brief handle the refresh stream event from ABRlib. this event raised when the content is non-TS to describe the componnets (Video, Audio, Subtitles)
          
 * @pre 
 * 
 * @param p_stream_details pointer to an ABRlib struct (abrlib call is blocked by semaphore) describing the styream components
 * @param num_components  number of componnets in the stream
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void ABRSRC_FILTER::HandleRefreshStreamAbrEvent(ABR_STREAM_DETAIL 	*p_stream_details,
						XULONG  		 num_components)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRefreshStreamAbrEvent");
    
    XULONG i = 0;
    
    if(m_was_non_ts_components_event_raised == XFALSE)
    {
	/* verify that we didn't get more componenets than the maximum expected */
	MS_ASSERT(num_components <= MAX_USER_CONTENT_COMPONENTS_IN_FILE);
	
	/* clear the event content before filling it with the stream info */
	memset(&m_non_ts_components, 0, sizeof(MS_USER_CONTENT_COMPONENTS));
	
	/* saving the stream componnets in our filter to be used later by the system */
	m_non_ts_components.num_components = num_components;
	
	/* copy the stream componnest details into the item event */
	for(i=0; i<num_components ;i++)
	{
	    m_non_ts_components.components[i].m_stream_id = p_stream_details[i]._id;
	    m_non_ts_components.components[i].m_type      = AbrStreamType2MsStreamType(p_stream_details[i]._type);
	
	    if(m_non_ts_components.components[i].m_type == MS_COMPONENT_VIDEO)
	    {
		m_non_ts_components.components[i].m_encoding = FourCC2MsEncodingType(p_stream_details[i]._videoCodec);
		XDEBUG_TRACE1_2("adding video componnet. stream_id=%d, video_encoding=%d",
				m_non_ts_components.components[i].m_stream_id,
				m_non_ts_components.components[i].m_encoding);
	    }
	    else if(m_non_ts_components.components[i].m_type == MS_COMPONENT_AUDIO)
	    {
		m_non_ts_components.components[i]. m_encoding = AudioTag2MsStreamType(p_stream_details[i]._audioCodec);
		XDEBUG_TRACE1_2("adding audio componnet. stream_id=%d, audio_encoding=%d",
				m_non_ts_components.components[i].m_stream_id,
				m_non_ts_components.components[i].m_encoding);
	    }
	    else if(m_non_ts_components.components[i].m_type == MS_COMPONENT_SUBTITLES)
	    {
		/* need to have a way for the subtitle type to be derived from the stream details perhaps... (require ABRlib change) */
		m_non_ts_components.components[i]. m_encoding = MS_COMPONENT_ENC_SUBS_TTML;
		
		XDEBUG_TRACE1_1("adding subtitle componnet. stream_id=%d",
				m_non_ts_components.components[i].m_stream_id);
	    }
	    else
	    {
		MS_ASSERT_ZERO("unexpected stream component");
		/* for clockwork...*/
	    }

	    memcpy(m_non_ts_components.components[i].m_language, 
		   p_stream_details[i]._lang, MS_ISO_639_2B_LANG_SIZE);
	    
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
	
	/* mark the componnets with the selected stream ids*/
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
void ABRSRC_FILTER::RaiseStreamComponentsItemEventIfNeeded()
{
    ITEM_EVENT    	 item_event;
    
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
void ABRSRC_FILTER::HandlePositionExpiredABREvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePositionExpiredABREvent");
        
    ITEM_EVENT    	 item_event;
    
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
void ABRSRC_FILTER::HandleStatusCatcherABREvent(_in_ int   abr_status_catcher_code)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStatusCatcherABREvent");

    char 	status_msg[128];
    XBOOL     	send_item_event = XFALSE;
    ITEM_EVENT  item_event;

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
    }
    
    if(send_item_event == XTRUE)
    {
	m_p_item->RaiseEvent(&item_event);
    } 
    
    XDEBUG_TRACE1_1("ABR update --- %s ---",status_msg);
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
MS_STATUS ABRSRC_FILTER::RaisePatPmtToClient(_in_ char                   *p_pat,
					     _in_ int                     pat_length,
					     _in_ char 			*p_pmt,
					     _in_ int                     pmt_length,
					     _in_ const XI64 		*p_pat_start_packet64,
					     _in_ const XI64 		 *p_pmt_start_packet64)
{
    XDEBUG_DEFINE_FUNC_INFO("RaisePatPmtToClient");
    
    MS_STATUS 	 ms_status 	    = MS_STATUS_OK;
    ITEM_EVENT   item_event;
    char pmt_packet_title[40] 	    = "PMT section (before raising)\0";    
    char pat_packet_title[40] 	    = "PAT section (before raising)\0";
    char        *p_pat_section;
    char        *p_pmt_section;
    unsigned short 	 pat_section_length = 0;
    unsigned short 	 pmt_section_length = 0;


    XDEBUG_TRACE3_0("Raising PMT & PAT to client");
    /* send notification to the user via item */
    item_event.type = E_ITEM_EVENT_TYPE_PMT;

    if(p_pmt != NULL)
    {
	/* we're getting the full PMT packet from ABRlib and wants only the section data */
	p_pmt_section = (char*)(p_pmt + 5);
	pmt_section_length = ((unsigned char *)p_pmt_section)[2] + 3U; 
	
	MSUTILS::PrintPacket(pmt_packet_title,
		    p_pmt_section,
		    pmt_section_length);		    
	item_event.u.pmt.size = pmt_section_length; /* for now in the adaptive bitrate stream we have only PMT of one packet */
	item_event.u.pmt.data = p_pmt_section;
	item_event.u.pmt.p_start_packet_num = p_pmt_start_packet64;
	
	XDEBUG_TRACE3_2("PMT packet number is (%ld, %lu)", 
			MSUTILS::XI64Hi(item_event.u.pmt.p_start_packet_num),
			MSUTILS::XI64Low(item_event.u.pmt.p_start_packet_num));
	
	/*---- printing the PMT packet----(just for debug) */
	MSUTILS::PrintPacket(pmt_packet_title,
		    p_pmt,
		    pmt_length);	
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
    
    m_p_item->RaiseEvent(&item_event);
    
    return ms_status;
}


/*---------------------------------------------------------------------------*/
/** 
 * @brief Raises the ECMs of ech chunk to the verofier. 
          All ECMs copied onto one data blob and then raised to verifier
 * @pre 
 * 
 * @param p_ecms pointer to the ecms in the chunk
 * @param p_ecm_engths length of the block in the chunk that include the ecms
 * @param ecm_count num of ecms in the block to raise
 * @param p_ecm_start_packet the packet number of the first ecm (needed for record as we don't have rasp in OTT recording)
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS ABRSRC_FILTER::RaiseEcmsToClient(_in_ unsigned char    **p_ecms,
					   _in_ const XULONG 		 *p_ecm_lengths,
					   _in_ XULONG 		  ecm_count,
					   _in_ XI64 		 *p_ecm_start_packet)
{
    
    XDEBUG_DEFINE_FUNC_INFO("RaiseEcmsToClient");

    MS_STATUS 		ms_status 	  = MS_STATUS_OK;
    XULONG 		x 	   	  = 0;
    unsigned char 	ecms_blob[188 * MAX_ECMS_EXPECTED_IN_CHUNK];
    int                 total_blob_length = 0;
    ITEM_EVENT  	item_event;
    char ecm_packet_title[25] 		  = "ECM (before raising)\0";    
    
    XDEBUG_TRACE3_1("Raising ECMs to MS client. num of ECM in chunks is %d", ecm_count);    

    /* if there is ECM in the stream, then it's scrambled */
    m_is_content_scrambled = XTRUE;

    for(x=0; x<ecm_count; x++)
    {		
	/* copying the founded ecm to the ecms blob buffer */	
	memcpy((ecms_blob + total_blob_length)
	       ,p_ecms[x] ,
	       p_ecm_lengths[x]);    
	
	total_blob_length += p_ecm_lengths[x];

	/*printing the ecm */
	MSUTILS::PrintPacket(ecm_packet_title,
		    (char*)p_ecms[x],
		    p_ecm_lengths[x]);
    }
    
    /* send notification to the user through item */
    item_event.type = E_ITEM_EVENT_TYPE_ECM;
    
    item_event.u.ecms.size 	      	 	 = total_blob_length;
    item_event.u.ecms.p_data 	      	 	 = ecms_blob;	
    item_event.u.ecms.p_start_packet_num 	 = p_ecm_start_packet;
    item_event.u.ecms.num_ecms 	      	 	 = ecm_count;
    item_event.u.ecms.ecms_flags.first_data_blob = m_is_first_ecm_in_session;
    item_event.u.ecms.ecms_flags.is_content_lost = m_is_chunk_loss_reported;
    item_event.u.ecms.ecms_flags.is_content_jump = XBOOLIFY(m_pump_fsm_state == E_PUMP_FSM_STATE_WAIT_SET_POSITION);
 

    if(m_is_first_ecm_in_session == XTRUE)
    {
	m_is_first_ecm_in_session = XFALSE;
    }

    XDEBUG_TRACE3_0("Raising item event(ecm)");           
    m_p_item->RaiseEvent(&item_event);
    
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
void ABRSRC_FILTER::HandlePrepareBufferJob(
    uint32_t        job_id, 
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferJob");
    
    ABRSRC_FILTER 	*p_abrsrc  = (ABRSRC_FILTER*)p_user_data;
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    ITEM_VARIABLE 	 item_var;
    char*                p_aligned_buffer ; 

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
		    p_abrsrc->AlignUp((XULONG*)&p_aligned_buffer,
				      (XULONG)((uintptr_t)p_abrsrc->m_p_not_aligned_download_buffer),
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

	    if(item_var.u.buffer.address == NULL)
	    {
		MS_ASSERT_ZERO("buffer was not allocated");
		ms_status = MS_STATUS_NO_MEMORY;
	    }	    
	    else
	    {	    
		/* Construct Buffer */
		p_abrsrc->m_buffer.SetBuffer(
		    item_var.u.buffer.address, 
		    (XULONG)item_var.u.buffer.size);
		}
		XDEBUG_TRACE1_1("device_instance that item returned is %x",item_var.u.buffer.device_instance);

		p_abrsrc->m_device_instance = item_var.u.buffer.device_instance;
	    }
	    
	    p_abrsrc->m_p_item->JobDone(
		(uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK,
		ms_status);
	    
	    break;	    
	case E_JOB_OPERATION_UNDO:
	    /* destruct buffer manager */
	    p_abrsrc->m_buffer.BUFFER_MGR::~BUFFER_MGR();
	    
	    if (MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD == p_abrsrc->m_ms_abr_streaming_mode)
	    {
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
	    }
	    p_abrsrc->m_p_item->JobUndone((uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK);

	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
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
void ABRSRC_FILTER::HandleOpenABRSessionJob(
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

    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)p_user_data;
    ABR_CALL_REQUEST 	 abr_call_req;
#ifdef ENABLE_SMOOTH_STREAMING
    SYSTEM_STATUS sys_stat;
    ITEM_PARAMS item_params = *(p_abrsrc->m_p_item->GetParams());
    uint32_t hss_proxy_uri_length = 0u;
#endif

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_ABR_SESSION);

    switch(operation)
    {	
	case E_JOB_OPERATION_DO:
	    
	    memset(&abr_call_req.u.abr_sesion_info.abr_session_config,
                   0,
                   sizeof(ABR_SESSION_CONFIG));
	    
	    if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_NDS_ABR)
	    {
		abr_call_req.u.abr_sesion_info.abr_session_config._protocolType = ABR_PROTOCOL_TYPE_NDS;
		abr_call_req.u.abr_sesion_info.abr_session_config._maximumMemoryPoolSize = p_abrsrc->m_buffer.GetCapacity();
		abr_call_req.u.abr_sesion_info.abr_session_config._sessionType = ABR_SESSION_TYPE_PLAYBACK; 
	    }	    
	    else if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	    {
		abr_call_req.u.abr_sesion_info.abr_session_config._protocolType       = ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING;
		/* in Smooth Streaming MS should pass the buffer to ABRlib (Microsoft), currently the buffer is just a RAM buffer allocated by this filter,
		   in the future it should be changed to be the chunk input itself (onec non TS data will be passed via the demux) */
		p_abrsrc->m_p_smooth_streaming_buffer 				      = (char*)MEMORY_MGR::malloc(SmoothStreamingBufferSize);		
		abr_call_req.u.abr_sesion_info.abr_session_config._systemBuffer       = p_abrsrc->m_p_smooth_streaming_buffer;
		abr_call_req.u.abr_sesion_info.abr_session_config._systemBufferLength = SmoothStreamingBufferSize;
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
	    if(p_abrsrc->m_p_drm_client != NULL)
	    {
		/* we are setting this CB only here since the only way of ABR to know if this is a DRM encrypted 
		 connection or not is according to this CB - if it's set then they will assume there is DRM encryption*/
		if(p_abrsrc->m_is_preprocessing_enabled)
		{
			AbrCallbacks._network._preProcessAsync = ABRPreProcessChunk;
		}
		else
		{
		    /* If pre-processing has already been disabled by this point, we can just not set the CB */
			AbrCallbacks._network._preProcessAsync = NULL;
		}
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
	    }

	    /* preparing ans sending the command to create the ABR session */
	    abr_call_req.type 					 			      = ABR_CALL_REQUEST_TYPE_CREATE_SESSION;
	    abr_call_req.is_notification_needed 		 			      = XTRUE;	    
	    abr_call_req.is_part_of_job                                                       = XTRUE;
		
	    abr_call_req.u.abr_sesion_info.callbacks 		 			      = AbrCallbacks;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    abr_call_req.u.abr_sesion_info.abr_logger            			      = AbrLogger;
#else
	    abr_call_req.u.abr_sesion_info.abr_logger            			      = 0;
#endif 
	   
	    abr_call_req.u.abr_sesion_info.abr_session_config._userData 		      = (void*)p_abrsrc;
	    abr_call_req.u.abr_sesion_info.abr_session_config._afterChangeTuneTimeMs 	      = AbrTargetTuningTime;
	    abr_call_req.u.abr_sesion_info.abr_session_config._ptsBurstAdaptationMs 	      = FIRST_BURST_IN_MILLI;
	    abr_call_req.u.abr_sesion_info.abr_session_config._delayStartMs 		      = DELAY_START_IN_MILLI;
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

#ifdef ENABLE_SMOOTH_STREAMING
        XDEBUG_TRACE1_0("Checking for proxy URI");

        if (item_params.net_descriptors.hss_proxy_info.is_proxy_uri_set)
        {
            /* Get char representation of system string */
            sys_stat = SYSTEMSTRING_GetBytes(item_params.net_descriptors.hss_proxy_info.proxy_uri,
                    SYSTEMSTRING_ENCODING_UTF8, MS_MAX_HTTP_URL_LEN_FUSION, &hss_proxy_uri_length, (uint8_t*)p_abrsrc->m_hss_proxy_uri);
            MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));

            p_abrsrc->m_hss_proxy_uri[hss_proxy_uri_length] = '\0';

            abr_call_req.u.abr_sesion_info.abr_session_config._proxyHostURL = p_abrsrc->m_hss_proxy_uri;
            XDEBUG_TRACE1_1("Proxy URI has been set: %s", p_abrsrc->m_hss_proxy_uri);
        }
        else
        {
            XDEBUG_TRACE1_0("Proxy URI has not been set");
        }
#endif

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
                MEMORY_MGR::free(p_abrsrc->m_p_smooth_streaming_buffer);
            }

            XDEBUG_TRACE3_0("Destroying ABR session");

            p_abrsrc->m_destroying_session = XTRUE;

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
void ABRSRC_FILTER::HandleSetAbrUriJob(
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
    
    ABR_CALL_REQUEST 	 abr_call_req;    
    ITEM_VARIABLE        source_var;
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)p_user_data;
    
    MS_ASSERT(job_id == MS_JOB_ID_SET_ABR_URI);

    switch (operation)
    {	
	case E_JOB_OPERATION_DO:	    	    
	    p_abrsrc->m_p_item->GetVariable(
			     E_ITEM_VAR_TYPE_SOURCE_PATH,
			     &source_var);
	    
	    if (MSUTILS::SafeStringCopy(p_abrsrc->m_url, 
					   source_var.u.source_path.p_path, 
					   MS_MAX_HTTP_URL_LEN + 1)	== false)
	    {
		XDEBUG_ERR1_1("source url length is greater than supported (%d<len)",
			      MS_MAX_HTTP_URL_LEN);
		p_abrsrc->m_p_item->JobDone((uint32_t)MS_JOB_ID_SET_ABR_URI,
					  MS_STATUS_ERROR);
		break;
	    }

    	    
	    if(p_abrsrc->m_is_buffering_enabled == XTRUE)
	    {
		XDEBUG_TRACE1_0("calling network_reader->open");
		/* preparing the network object connection */
		p_abrsrc->m_p_network_reader->Open();
		
		/* the AbrSetSourceURI can be called only once the open operation is done.
		   (we shold be done with the network object preaparation befoer calling the AbrSetSourceURI function
		   because this function starts the actual data retrival from the network)*/
	    }
	    else
	    {
		XDEBUG_TRACE1_0("buffering is not active calling ABRSetUri anyway");
		/* prepare and send the SetUri command to ABR-lib */
		abr_call_req.type 				 = ABR_CALL_REQUEST_TYPE_SET_URI;
		abr_call_req.abr_session 	 		 = p_abrsrc->m_abr_session;
		abr_call_req.is_part_of_job                      = XTRUE;
		abr_call_req.is_notification_needed 	     	 = XTRUE;	    
		abr_call_req.u.abr_tuning_info.p_url 	     	 = p_abrsrc->m_url;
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
void ABRSRC_FILTER::HandleStartABRSessionJob(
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
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)p_user_data;
    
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
	    
	    /* job undone will be reported in the notifcation back to the event manager that the AbrStop action is done */
	    break;	    
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }	 
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::HandleUpdateInitialFileOffsetJob(uint32_t        job_id, 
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

    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)p_user_data;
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
void ABRSRC_FILTER::HandleAllocateCMDBufferJob(uint32_t        job_id, 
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

    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)p_user_data;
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
	    else
	    {
		p_abrsrc->m_p_item->JobDone(
		    (uint32_t)MS_JOB_ID_ALLOCATE_CMD_BUFFER,
		    job_result);	    
	    }
#else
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
		MS_ASSERT_ZERO("Cannot free CMD buffer as DRM_MS_PLAYREADY is NOT defined");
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
void ABRSRC_FILTER::TakeAbrBufferingSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrBufferingSemaphore");
    
    XDEBUG_TRACE1_0("Taking ABR buffering semaphore");
    MS_PORT_AcquireSemaphore(m_HoldAbrBufferingSem);       
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::TakeAbrPumpingSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrPumpingSemaphore");
    
    
    XDEBUG_TRACE1_0("Taking ABR pumping semaphore");
    MS_PORT_AcquireSemaphore(m_HoldAbrPumpingSem);       
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::TakeAbrFreeChunkSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrFreeChunkSemaphore");
    
    XDEBUG_TRACE1_0("Taking ABR free chunk semaphore");
    
    MS_PORT_AcquireSemaphore(m_HoldAbrFreeChunkSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::TakeAbrPTSCallbackSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrPTSCallbackSemaphore");
    
    XDEBUG_TRACE3_0("Taking ABR pts callback semaphore");
    
    MS_PORT_AcquireSemaphore(m_HoldAbrPTSCallbackSem);       
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::TakeAbrCancelSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrCancelSemaphore");

    XDEBUG_TRACE1_0("Taking ABR cancelling semaphore");
    MS_PORT_AcquireSemaphore(m_HoldAbrCancellingSem);       
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::TakeAbrRefreshStreamSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrRefreshStreamSemaphore");
    
    XDEBUG_TRACE1_0("Taking ABR refresh stream semaphore");
    
    MS_PORT_AcquireSemaphore(m_HoldAbrRefreshStreamSem);       
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::TakeAbrRenderDataSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrRenderDataSemaphore");
    
    XDEBUG_TRACE1_0("Taking ABR render data semaphore");

    MS_PORT_AcquireSemaphore(m_HoldAbrRenderDataSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::TakeAbrDiagnosticSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("TakeAbrDiagnosticSemaphore");

    XDEBUG_TRACE1_0("Taking ABR diagnostic semaphore");

    MS_PORT_AcquireSemaphore(m_HoldAbrDiagnosticSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::ReleaseAbrBufferingSemaphoreIfNeeded()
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
void ABRSRC_FILTER::ReleaseAbrPumpingSemaphoreIfNeeded()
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
void ABRSRC_FILTER::ReleaseAbrFreeChunkSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrFreeChunkSemaphore");
    
    XDEBUG_TRACE1_0("Releasing ABR free chunk semaphore");
    
    MS_PORT_ReleaseSemaphore(m_HoldAbrFreeChunkSem);       
    return;
}
/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::ReleaseAbrPTSCallbackSemaphore(void)
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrPTSCallbackSemaphore");
    
    XDEBUG_TRACE3_0("Releasing ABR pts callback semaphore");

    MS_PORT_ReleaseSemaphore(m_HoldAbrPTSCallbackSem);       
    return;
}
/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::ReleaseAbrCancelSemaphoreIfNeeded(void)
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
void ABRSRC_FILTER::ReleaseAbrRefreshStreamSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrRefreshStreamSemaphore");
    
    XDEBUG_TRACE1_0("Releasinge ABR refresh stream semaphore");
    
    MS_PORT_ReleaseSemaphore(m_HoldAbrRefreshStreamSem);       
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::ReleaseAbrRenderDataSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrRenderDataSemaphore");
    
    XDEBUG_TRACE1_0("Releasinge ABR render data semaphore");
    
    MS_PORT_ReleaseSemaphore(m_HoldAbrRenderDataSem);       
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::ReleaseAbrDiagnosticSemaphore()
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseAbrDiagnosticSemaphore");

    XDEBUG_TRACE1_0("Releasing ABR diagnostic semaphore");

    MS_PORT_ReleaseSemaphore(m_HoldAbrDiagnosticSem);
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::PerformCancelChunkCleanup(XBOOL is_release_buffer_sem_needed)
{
    XDEBUG_DEFINE_FUNC_INFO("PerformCancelChunkCleanup");
    m_total_downloaded_chunk_bytes = 0;
    
    ReleaseAbrCancelSemaphoreIfNeeded();
    
    if(is_release_buffer_sem_needed == XTRUE)
    {
	ReleaseAbrBufferingSemaphoreIfNeeded();	    
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::SendSetSpeedCommand(XBOOL is_send_cmd_to_destination,
					XBOOL is_send_cmd_to_abrlib)
{
    XDEBUG_DEFINE_FUNC_INFO("SendSetSpeedCommand");
    
    ABR_CALL_REQUEST 	abr_call_req;    


    XDEBUG_TRACE1_0("in");
        
    m_current_speed = m_speed_info.speed; 
	
    if(is_send_cmd_to_destination == XTRUE)
    {
	SendSetSpeedFilterCommand(m_speed_info.speed);
    }
    
    if(is_send_cmd_to_abrlib == XTRUE)
    {
				/* prepare and send the speed command to ABRlib*/
	abr_call_req.type 			    = ABR_CALL_REQUEST_TYPE_SET_SPPED;
	abr_call_req.u.abr_speed_info.type          = m_speed_info.type; 
	abr_call_req.abr_session 	    	    = m_abr_session;
	abr_call_req.u.abr_speed_info.speed         = m_speed_info.speed;
	abr_call_req.is_part_of_job                 = XFALSE;
	abr_call_req.is_notification_needed 	    = XTRUE;
	abr_call_req.u.abr_speed_info.speed_cb_func = m_speed_info.speed_cb_func;
	SendCommandToAbr(&abr_call_req);
    }
    
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::SendSetSpeedFilterCommand(int speed)
{
    XDEBUG_DEFINE_FUNC_INFO("SendSetSpeedFilterCommand");

    DEST_CMD 	 	dest_command;
    
    dest_command.tag 				      = E_DEST_CMD_SET_SPEED_TAG;
    dest_command.data.set_speed_data.p_item 	       = m_p_item;
    dest_command.data.set_speed_data.speed 	       = speed;
    dest_command.data.set_speed_data.is_reverse_blocks = XFALSE;

    if((speed != 1000) && (speed != 0))  /* Iframe trick modes */
    {  
	dest_command.data.set_speed_data.is_key_frame      = XTRUE;
    }
    else
    {
	dest_command.data.set_speed_data.is_key_frame      = XFALSE;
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
XBOOL ABRSRC_FILTER::IsEOFCondition()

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
void ABRSRC_FILTER::SetSpeed(int 		  	new_speed,
			     ABRSRC_SPEED_NFY_FUNC  	speed_nfy_func)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeed");   
    
    SPEED_TRANSITION_TYPE   speed_transition_type = SPEED_TRANSITION_TYPE_INVALID;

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
	    m_speed_info.type = ABR_SPEED_COMMAND_TYPE_RESUME;
	}
	else
	{
	    m_speed_info.type = ABR_SPEED_COMMAND_TYPE_TRICK_MODES;	    
	}
	
	PumpingFsm(E_PUMP_FSM_EVENT_SET_SPEED,
		   (PUMP_FSM_DATA*)NULL);	
    }
    else
    {
	/* here if SetSpeed was called before the ABR data injection was started */
        XDEBUG_WARN1_0("abr data delivery wasn't started yet, or no change in speed, not calling ABR set speed this time" );
	
        /* calling back to the callegr to report set speed action is done */
        speed_nfy_func(m_p_item,
                       m_current_speed,
                       MS_STATUS_OK);
    }
    return;
}

/*---------------------------------------------------------------------------*/
SPEED_TRANSITION_TYPE ABRSRC_FILTER::SetSpeedTransitionType(int old_speed, int new_speed)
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
    
    XDEBUG_TRACE1_1("spped transition type: %s",SpeedTransitionTypeToString(speed_transition_type));  
    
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
void ABRSRC_FILTER::SetPosition(XI64 			new_pos,
				MS_REF_POINT 		ref_point,
				ABRSRC_POSITION_NFY_FUNC position_nfy_func)
{    
    XDEBUG_DEFINE_FUNC_INFO("SetPosition");    
 
    XI64  temp_position64;
    XLONG temp_position;
    
    if((m_abr_session_started == XTRUE) && (m_abr_session_created == XTRUE))
    {	
	/* saving the set position info for later use */
	m_position_info.pos       	= new_pos;
	m_position_info.ref_point 	= ref_point;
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
	    MS_ASSERT(XI64Negative(&new_pos));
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
	    /* if the ref point is start the position must be positive */
	    MS_ASSERT(!XI64Negative(&new_pos));
	    m_initial_position = MSUTILS::XI64Low(&new_pos);	    	    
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
void ABRSRC_FILTER::HandlePumpEventAbrStarted()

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

void ABRSRC_FILTER::HandlePumpEventAbrStopped()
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
	/* commecnt for clock work*/
    }
	    
    
    switch(m_pump_fsm_state)
    {
	case E_PUMP_FSM_STATE_WAIT_SET_POSITION:
	    
	    /*in smooth streaming, before setting the new position we stop the decpders also,
	      this is important so we'll not start the decoders immidiatly aftre the set position but only aftre we have first burst 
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
void ABRSRC_FILTER::SendEmptyBuffersRequest(int destination_bitmask)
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
void ABRSRC_FILTER::EmptyBuffersDone(
    _in_ MS_DEST_PUSH 	*p_caller,
    _in_ MS_STATUS  	 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersDone");

    ABR_CALL_REQUEST 	abr_call_req;    
    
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

		abr_call_req.type 		    = ABR_CALL_REQUEST_TYPE_SET_POSITION;
		abr_call_req.abr_session 	    = m_abr_session;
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
			SendSetSpeedCommand(XTRUE /* send the speed(0) command to the dest filter(s) */,
					    XFALSE /*no need to send the pause command to ABRlib as Stop already was semt as part of this transition */);			
			
			/* as we're not sending the speed command to ABRlib, we're not waiting to notification from ABRlib, so should raise the speed sone event here */
			PumpingFsm(E_PUMP_FSM_EVENT_SET_SPEED_DONE,
				   (PUMP_FSM_DATA*)NULL);	    
			break;

		    case SPEED_TRANSITION_TYPE_TM_TO_NORMAL:			
			if((m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK) && (m_rendering_started == XFALSE))
			{
                /* Send a SetSpeed(0) command to the decoder writer, as this will cause the stream mode to be changed out of I-frame mode.
                 * This is needed to ensure that data is not discarded while the first burst is being written on some platforms. */
                SendSetSpeedFilterCommand(0);
			    SendSetSpeedCommand(XFALSE /* don't send the speed(1000) command to the dest frilter, because we should wait to ABRlib to signal that first burst is done [RenderData(start) call]*/,
						XTRUE /* send the AbrResume command to Abrlib */);						
			}
			else
			{
			    SendSetSpeedCommand(XTRUE /* send the speed(1000) command to the dest frilter */,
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
		ReleaseAbrRenderDataSemaphore();
		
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
		
        case E_EMPTY_BUFFERS_REASON_REBUFFERING_UNDERFLOW:
		XDEBUG_TRACE1_0("flush rate buffer done after underflow, free ABR render sem");
  		/* free the abr rendering semaphore to signal ABR that the render callback is completed */
		ReleaseAbrRenderDataSemaphore();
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
void ABRSRC_FILTER::NotifySetPositionDone()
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
void ABRSRC_FILTER::GetPosition(ABRSRC_POSITION_NFY_FUNC position_nfy_func)
{

    XDEBUG_DEFINE_FUNC_INFO("GetPosition");
    
    if((m_abr_session_started == XTRUE) && (m_abr_session_created == XTRUE))
    {
        ABR_CALL_REQUEST 	abr_call_req;    		
	
	abr_call_req.type 		    = ABR_CALL_REQUEST_TYPE_GET_POSITION;
	abr_call_req.abr_session 	    = m_abr_session;	
	abr_call_req.is_part_of_job         = XFALSE;
	abr_call_req.is_notification_needed = XTRUE;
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

void ABRSRC_FILTER::GetAssetDuration(XULONG *p_abr_asset_duration)
{
    XDEBUG_DEFINE_FUNC_INFO("GetAssetDuration");
    
    /* verifying the asset duration was already populated by the ABRlib CB */    
    MS_ASSERT(m_asset_duration != -1);
    
    *p_abr_asset_duration = (XULONG)m_asset_duration;
    
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::CwReadyIndication()
{
    XDEBUG_DEFINE_FUNC_INFO("CwReadyIndication");
#ifdef ABR_FUSION_TYPE    

    /* if we're in chunk loss state and got a CW ready notification, then we can restart the ABR lib pumping
       and go out from chunk loss state to a normal state */    
    if(m_is_chunk_loss_reported == XTRUE)
    {
	XDEBUG_TRACE1_0("Got CW ready notification in chunk loss state, calling AbrStart to restart the pumping");
	m_is_chunk_loss_reported = XFALSE;
	
	/*chunk loss was recovered, we're not in tune time anymore */
	m_is_in_tune_time = XFALSE;
	
	StartAbr(XFALSE /* not part of a job */,
		 XFALSE /* notification is not needed*/);
    }    
    /* if we're in SetPosition state and got a CW ready notification, then we can restart the ABR lib pumping
        or report position done in case of pause (waiting to high level to call SetSpeed) */    
    else if(m_is_waiting_cw_after_set_position == XTRUE)	    
    {
	XDEBUG_TRACE1_0("got the expexted CW ready event after set position");
	m_is_waiting_cw_after_set_position = XFALSE;	 	    
	if(m_current_speed != 0)
	{
	    StartAbr(XFALSE /* not part of a job */,
		     XFALSE/* notification is not needed*/);
	}
    }
    else
    {
	/* commecnt for clock work*/	
    }

#endif
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::RaiseSignalLockedEvent()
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
void ABRSRC_FILTER::RaiseSignalUnlockedEvent()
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
XBOOL ABRSRC_FILTER::IsUnderflowCondition()
{
    if (m_is_tracking_underflow)
    {
	return XTRUE;
    }
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::EventManagerCallbackDispatcher(EVENTMGR_NFY_DATA nfy_data)
    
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
    
    NFY_ABR_REQUEST  	*p_req 	= NULL;
    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    BUFFER_FSM_DATA    	 buffer_fsm_data;    
    PUMP_FSM_DATA    	 pump_fsm_data;    
    ITEM_EVENT           item_event;
    int                  i;
    uint32_t             j; 


    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(NFY_ABR_REQUEST));
    
    p_req = (NFY_ABR_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;

    
    switch (p_req->type)	      
    {
	case NFY_ABR_TYPE_DATA_DELIVERY:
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
	case NFY_ABR_DELAY_START:
	    p_abrsrc->HandleDelayStartABREvent(&p_req->u.ms_chunk_info);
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
	case NFY_ABR_TYPE_CREATE_HTTP_SESSION:	    
	    p_abrsrc->CreateHttpSession();
	    break;
	case NFY_ABR_TYPE_RETRIEVE_CHUNK:	    
	    buffer_fsm_data.u.p_abr_buffer_data = &p_req->u.abr_buffer_data;
	    
	    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_READ_CHUNK,
				   &buffer_fsm_data);
	    break;
	case NFY_ABR_TYPE_FREE_CHUNK:
	    buffer_fsm_data.u.p_abr_cyclic_buff_to_free = p_req->u.p_abr_cyclic_buff_to_free;
	    
	    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_FREE_CHUNK,
			 &buffer_fsm_data);	    
	    break;
	case NFY_ABR_TYPE_FREE_POINTER_FILE:
	    buffer_fsm_data.u.p_pointer_file_buffer_to_free = p_req->u.p_pointer_file_buffer_to_free;
	    
	    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_FREE_POINTER_FILE,
				   &buffer_fsm_data);	    
	    break;
	case NFY_ABR_SET_TIMEOUT:
	    p_abrsrc->m_download_timeout = p_req->u.download_timeout;
	    break;
	case NFY_ABR_CHUNK_LOSS:
	    p_abrsrc->HandleChunklossABREvent();
	    break;
	case NFY_ABR_POSITION_EXPIRED:
	    p_abrsrc->HandlePositionExpiredABREvent();
	    break;	    
	case NFY_ABR_CANCEL_CHUNK_DOWNLOAD:
	    memset(&buffer_fsm_data,0, sizeof(buffer_fsm_data));

	    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_CANCEL_CHUNK,
				   &buffer_fsm_data);	    
	    break;
	case NFY_ABR_REFRESH_SUB_CHANNELS_LIST:
	    p_abrsrc->HandleRefreshSubChannelsList(&p_req->u.sub_channels); 
	    break;
	case NFY_ABR_SUB_CHANNELS_LIST:
	    XDEBUG_TRACE1_0("NFY_ABR_SUB_CHANNELS_LIST received");

        MS_ASSERT(p_abrsrc->m_sub_channels_info.num_components< MAX_ABR_SUB_CHANNELS);

        /* Clear out existing subchannel names buffer */
        memset(p_abrsrc->m_abr_sub_channels_name_buffer, 0, sizeof(p_abrsrc->m_abr_sub_channels_name_buffer));

        /* update member attribute */
        p_abrsrc->m_sub_channels_info.num_components = p_req->u.sub_channels.actual_num;
        MS_ASSERT(p_abrsrc->m_sub_channels_info.num_components< MAX_ABR_SUB_CHANNELS);
        for(i=0;i<p_abrsrc->m_sub_channels_info.num_components;i++)
        {
            p_abrsrc->m_sub_channels_info.bitrate_resolution[i].bitrate = p_req->u.sub_channels.list[i];

            if (NULL != p_req->u.sub_channels.name[i])
            {
                /* copy the subchannel name */
                strncpy(p_abrsrc->m_abr_sub_channels_name_buffer[i], p_req->u.sub_channels.name[i], MS_MAX_ABR_SUBCHANNEL_NAME_LENGTH);
                p_abrsrc->m_abr_sub_channels_name_buffer[i][MS_MAX_ABR_SUBCHANNEL_NAME_LENGTH - 1] = '\0';

                p_abrsrc->m_sub_channels_info.bitrate_resolution[i].name = p_abrsrc->m_abr_sub_channels_name_buffer[i];
            }
            
            XDEBUG_WARN1_1("got a message from ABR to refresh subchannels, and kept bitrate=%d ", p_abrsrc->m_sub_channels_info.bitrate_resolution[i].bitrate);
        }

        if (XFALSE == p_abrsrc->m_was_non_ts_sub_channels_list_received)
        {
            p_abrsrc->m_was_non_ts_sub_channels_list_received = XTRUE;
            p_abrsrc->RaiseStreamComponentsItemEventIfNeeded();
        }

        p_abrsrc->ReleaseAbrDiagnosticSemaphore();
        break;
    case NFY_ABR_UPDATE_ASSET_INFO:
        p_abrsrc->m_asset_duration = p_req->u.abr_asset_info._assetDurationMs;
        p_abrsrc->m_asset_type = p_req->u.abr_asset_info._assetType;
        
		item_event.type = E_ITEM_EVENT_TYPE_ABR_ABRI;
        item_event.u.abr_abri.asset_duration = p_abrsrc->m_asset_duration;
        item_event.u.abr_abri.asset_type	 = p_abrsrc->m_asset_type;
        p_abrsrc->m_p_item->RaiseEvent(&item_event);
        break;
    case NFY_ABR_REFRESH_STREAMS:
        p_abrsrc->HandleRefreshStreamAbrEvent(p_req->u.non_ts_info.p_stream_details,
                                              p_req->u.non_ts_info.num_components);
        break;
    case NFY_ABR_DIAGNOSTIC_EVENT:
        XDEBUG_TRACE1_0("NFY_ABR_DIAGNOSTIC_EVENT received");

        /* raising the diagnostic event to the high level */
        item_event.type = E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC;
        item_event.u.abr_diagnostic.buffer_level_in_bytes               = p_req->u.abr_diagnostic_info._bufferLevelBytes;
        item_event.u.abr_diagnostic.buffer_duration_in_milli            = p_req->u.abr_diagnostic_info._bufferDuration;
        item_event.u.abr_diagnostic.observed_bitrate 	                = p_req->u.abr_diagnostic_info._observedBitrate;
        item_event.u.abr_diagnostic.downloaded_chunk_no                 = p_req->u.abr_diagnostic_info._downloadedChunkNo;
        item_event.u.abr_diagnostic.decoded_chunk_no 	                = p_req->u.abr_diagnostic_info._decoderChunkNo;
        item_event.u.abr_diagnostic.downloaded_chunk_size               = p_req->u.abr_diagnostic_info._downloadedChunkSize;
        item_event.u.abr_diagnostic.decoded_chunk_size 	                = p_req->u.abr_diagnostic_info._decoderChunkSize;
        item_event.u.abr_diagnostic.downloaded_chunk_bitrate            = p_req->u.abr_diagnostic_info._downloadedChunkBitrate;
        item_event.u.abr_diagnostic.decoded_chunk_bitrate               = p_req->u.abr_diagnostic_info._decoderChunkBitrate;
        item_event.u.abr_diagnostic.buffer_fullness_percentage          = p_req->u.abr_diagnostic_info._bufferFullnessPercentage;
        item_event.u.abr_diagnostic.downloaded_chunk_observed_bitrate   = p_req->u.abr_diagnostic_info._downloadedChunkObservedBitrate;
        item_event.u.abr_diagnostic.decoder_chunk_observed_bitrate      = p_req->u.abr_diagnostic_info._decoderChunkObservedBitrate;
        item_event.u.abr_diagnostic.initial_buffering_amounts_ms        = p_req->u.abr_diagnostic_info._initialBufferingAmountMs;
        item_event.u.abr_diagnostic.acquired_byte_count                 = p_req->u.abr_diagnostic_info._acquiredByteCount;

        /* copy subchannels bitrates and names into the item event object */
        item_event.u.abr_diagnostic.num_sub_channels = p_abrsrc->m_sub_channels_info.num_components;

        for (j=0; j < item_event.u.abr_diagnostic.num_sub_channels; ++j)
        {
            item_event.u.abr_diagnostic.p_sub_channel_list[j] = MS_ABR_SUBCHANNEL_BPS(p_abrsrc->m_sub_channels_info.bitrate_resolution[j].bitrate);
            item_event.u.abr_diagnostic.subchannel_names[j] = p_abrsrc->m_abr_sub_channels_name_buffer[j];
        }

        /* Clear out any existing URIs */
        memset(p_abrsrc->m_abr_feedback_uri_buffer, 0, sizeof(p_abrsrc->m_abr_feedback_uri_buffer));
        memset(p_abrsrc->m_abr_feedback_uri_uris_buffer, 0, sizeof(p_abrsrc->m_abr_feedback_uri_uris_buffer));

        /* Copy the URIs */
        CopyABRFeedbackURIList(p_abrsrc->m_abr_feedback_uri_buffer, p_req->u.abr_diagnostic_info._activePlaylistUriList,
                p_abrsrc->m_abr_feedback_uri_uris_buffer[0], MAX_ABR_SUB_CHANNEL_ACTIVE_URIS);

        item_event.u.abr_diagnostic.p_active_subchannels_uri_list = p_abrsrc->m_abr_feedback_uri_buffer;

        p_abrsrc->m_p_item->RaiseEvent(&item_event);

        p_abrsrc->ReleaseAbrDiagnosticSemaphore();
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
	    p_abrsrc->PumpingFsm(E_PUMP_FSM_EVENT_SET_SPEED_DONE,
				 (PUMP_FSM_DATA*)NULL);	    
	    break;
	    
	case NFY_ABR_SET_POSITION_DONE:
	    /* we're not yet reporting done to the high level, as we need to wait for StreamingReady CB from ABR-lib */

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
		if(p_req->u.abr_position_info.abr_seek_boundery_clipping == ABR_SEEK_CLIPPED_END)
		{
		    /* in case of jumping after the EOF in VOD asset, we shouldn't wait to Streaming ready CB as we'll not get it (no more data to buffer), 
		       so we must report SetPosition done and EOF by the NotifySetPositionDone call*/
		    
		    XDEBUG_TRACE1_0("got ABR_SEEK_CLIPPED_END during VOD asset SetPosition operation is done");
		    
		    p_abrsrc->PumpingFsmSetState(E_PUMP_FSM_STATE_IDLE);
		    p_abrsrc->NotifySetPositionDone();
		}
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
            if((p_abrsrc->m_current_speed != 0) && 
               ((p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK) && (p_abrsrc->m_rendering_started == XTRUE)))
            {
                XDEBUG_TRACE1_0("stopping decoders, SetSpeed was called by client");	
                p_abrsrc->m_current_speed = 0; 
                /* sending set speed command to stop the video and audio decoders */                  
                p_abrsrc->SendSetSpeedFilterCommand(0);
            }

            XDEBUG_TRACE1_0("calling JobUndone for MS_JOB_ID_START_ABR_SESSION");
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

	    char iv_title[30];
	    
	    sprintf(iv_title,"---iv goes to DRM---");
	    
	    MSUTILS::PrintPacket(iv_title,
				 (char*)p_req->u.abr_pre_process_info.p_iv_buf,
				 p_req->u.abr_pre_process_info.iv_length);		    	    	  

	    p_abrsrc->HandlePreProcessChunk(
		p_req->u.abr_pre_process_info.p_buffer_source,
		p_req->u.abr_pre_process_info.data_length,
		p_req->u.abr_pre_process_info.polarity,
		p_req->u.abr_pre_process_info.p_iv_buf,
		p_req->u.abr_pre_process_info.iv_length,
		p_req->u.abr_pre_process_info.sectionInfoFlag);
	    
	    break;

	case NFY_ABR_STOP_ASYNC_DONE:
	    p_abrsrc->HandleStopAsynchronousDone();
	    break;
	case NFY_ABR_TYPE_CONTINUE_DOWNLOAD:
	    buffer_fsm_data.u.abr_continue_download = p_req->u.abr_continue_download;	    

	    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_CONTINUE_DOWNLOAD,
                                   &buffer_fsm_data);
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
void ABRSRC_FILTER::ABRThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRThreadPoolCallback");


    ABR_CALL_REQUEST 	*p_req;    
    NFY_ABR_REQUEST      switch_to_event_mgr_req;    
    ABRSRC_FILTER  	*p_abrsrc;
    ABR_SESSION 	 abr_session;
    ABR_POSITION_TYPE 	 abr_pos_mode = ABR_POSITION_START_POINT;
    ABR_SEEK_BOUNDARY_CLIPPING abr_seek_boundery_clipping;
    XLONG                new_pos = 0;
    XLONG                actual_new_pos = 0;
    XI64                 actual_pos64;
    SYSTEM_STATUS status;
    ABR_SET_TRICK_SPEED_RESULT set_trick_speed_result;
    ABR_SERIALISE_SESSION_RETURNS abr_ser_ret;
    char abr_serialised_session_buffer[MS_MAX_ABR_SESSION_LENGTH];
    uint32_t abr_serialised_session_length_u = MS_MAX_ABR_SESSION_LENGTH;
    int abr_serialised_session_length = MS_MAX_ABR_SESSION_LENGTH;

    p_req    = (ABR_CALL_REQUEST*)nfy_data.nfy_requested_data.p_arg;
    p_abrsrc = (ABRSRC_FILTER*)nfy_data.nfy_requested_data.p_user_data;
	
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
	    
	    XDEBUG_TRACE1_1("userData set abr_session_config is %x", p_req->u.abr_sesion_info.abr_session_config._userData);
	    	   
	    /* creating the ABR session */
	    abr_session = AbrCreateSession(p_req->u.abr_sesion_info.callbacks,
					   p_req->u.abr_sesion_info.abr_session_config);	           

        if (strcmp(AbrSessionDataPartitionName, "") > 0)
        {
            /* Restore ABR session data */
            status = MSM_ABR_STORAGE_RetrieveABRBitrateHistory((uint8_t*)AbrSessionDataPartitionName, (uint8_t*)abr_serialised_session_buffer, &abr_serialised_session_length_u);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                abr_serialised_session_length = (int)abr_serialised_session_length_u; /* safe as len will not exceed MAX_ABR_SESSION_LENGTH */
                abr_ser_ret = AbrRestoreSession(abr_session, abr_serialised_session_buffer, &abr_serialised_session_length);

                if (ABR_SERIALISE_SESSION_SUCCESS == abr_ser_ret)
                {
                    XDEBUG_TRACE1_0("Successfully restored ABR session data");
                }
                else
                {
                    XDEBUG_ERR2_1("Failed to restore serialised ABR session, status: 0x%x", abr_ser_ret);
                }
            }
            else if (MSM_ABR_STORAGE_STATUS_ERROR == status)
            {
                XDEBUG_ERR2_1("Could not retrieve serialised ABR session data, status: 0x%x", status);
            }
            else
            {
                /* This likely means the feature isn't enabled */
                XDEBUG_TRACE1_1("Could not retrieve serialised ABR session data, status: 0x%x", status);
            }
        }

        /* passing this object to ABR to store as a user data */
        AbrSetUserData(abr_session,
               p_req->u.abr_sesion_info.abr_session_config._userData);

	    /* preparing the notification back to the event mgr, to be used if needed */
	    switch_to_event_mgr_req.type 	   = NFY_ABR_CREATE_SESSION_DONE;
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
	    switch_to_event_mgr_req.type 	   = NFY_ABR_START_SESSION_DONE;
	    switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
	    break;

	case ABR_CALL_REQUEST_TYPE_SET_SPPED:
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
		    XDEBUG_TRACE1_0("afisher: calling AbrSetTrickSpeed on the ABR worker thread");		    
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
	    
	    switch_to_event_mgr_req.type 	    = NFY_ABR_SET_SPEED_DONE;	    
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
	    
	    XDEBUG_TRACE1_0("calling AbrGetLastSeekPosition on the ABR worker thread");
	    /* this call will be blocked until the seek operation is done in the ABR-lib*/
	    actual_new_pos = AbrGetLastSeekPosition(p_req->abr_session, &abr_seek_boundery_clipping);
	    XDEBUG_TRACE1_1("actual_new_pos=%d", (int)actual_new_pos); 

	    XI64SetLong(&actual_pos64, 0, actual_new_pos);    
	    
	    switch_to_event_mgr_req.type 	       = NFY_ABR_SET_POSITION_DONE;	    
	    switch_to_event_mgr_req.is_part_of_job     = p_req->is_part_of_job;
	    switch_to_event_mgr_req.u.abr_position_info.position_nfy_cb = p_req->u.abr_position_info.position_nfy_cb;
	    switch_to_event_mgr_req.u.abr_position_info.actual_position = actual_pos64;	    
	    switch_to_event_mgr_req.u.abr_position_info.abr_seek_boundery_clipping = abr_seek_boundery_clipping;
	    break;
	    
	case ABR_CALL_REQUEST_TYPE_GET_POSITION:
	    XDEBUG_TRACE1_0("calling AbrGetCurrentPosition on the ABR worker thread");

	    if ((p_abrsrc->m_p_item->GetXconType() == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD) ||
	        (p_abrsrc->m_p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) ||
	        (p_abrsrc->m_asset_type == ABR_ASSET_TYPE_GROWING_VOD) ||
	        (p_abrsrc->m_asset_type == ABR_ASSET_TYPE_VOD))
	    {
		/* in VOD connections we're asking the position relative to the start asset point (ABR_POSITION_START_POINT) */
		actual_new_pos = AbrGetCurrentPosition(p_req->abr_session, ABR_POSITION_START_POINT);
	    }
	    else		
	    {
		/* in live connection we're asking the position relative to the live point (ABR_POSITION_END_POINT) */
		actual_new_pos = AbrGetCurrentPosition(p_req->abr_session, ABR_POSITION_END_POINT);
	    }
	    XDEBUG_TRACE1_1("actual_new_pos=%d", (int)actual_new_pos); 

	    /* we never return nagative position (ABR-lib return it nagative if we're in behind live) */
	    if(actual_new_pos < 0)
	    {
		actual_new_pos *= -1;
	    }

	    XI64SetLong(&actual_pos64, 0, actual_new_pos);    
	    
	    switch_to_event_mgr_req.type 	       = NFY_ABR_GET_POSITION_DONE;	    
	    switch_to_event_mgr_req.u.abr_position_info.position_nfy_cb = p_req->u.abr_position_info.position_nfy_cb;
	    switch_to_event_mgr_req.u.abr_position_info.actual_position = actual_pos64;	    
	    
	    break;

	case ABR_CALL_REQUEST_TYPE_UNDERFLOW_NOTIFICATION:
	    XDEBUG_TRACE1_0("calling AbrHandleDecoderUnderflow on the ABR worker thread");
 	    AbrHandleDecoderUnderflow(p_req->abr_session);
	    /* no notification back to the event manager is neded in this case */
	    break;
	case ABR_CALL_REQUEST_TYPE_STOP:
	    XDEBUG_TRACE1_0("calling ABR stop data delivery on the ABR worker thread");
	    AbrStop(p_req->abr_session, p_abrsrc->ConvertMsAbrStopModeToAbrStopMode(p_req->u.abr_stop_info.ms_abr_stop_mode));    

	    /* preparing the notification back to the event mgr, to be used if needed */
	    switch_to_event_mgr_req.type 	   = NFY_ABR_STOP_SESSION_DONE;
	    switch_to_event_mgr_req.is_part_of_job = p_req->is_part_of_job;
	    break;

	case ABR_CALL_REQUEST_TYPE_DESTROY_SESSION:
        if (strcmp(AbrSessionDataPartitionName, "") > 0)
        {
            /* Retrieve latest ABR session data */
            abr_ser_ret = AbrSerialiseSession(p_req->abr_session, abr_serialised_session_buffer, &abr_serialised_session_length);

            if (ABR_SERIALISE_SESSION_SUCCESS == abr_ser_ret)
            {
                abr_serialised_session_length_u = (uint32_t)abr_serialised_session_length;
                status = MSM_ABR_STORAGE_StoreABRBitrateHistory((uint8_t*)AbrSessionDataPartitionName, (uint8_t*)abr_serialised_session_buffer, abr_serialised_session_length);

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    XDEBUG_TRACE1_0("Successfully stored ABR session data");
                }
                else if (MSM_ABR_STORAGE_STATUS_ERROR == status)
                {
                    XDEBUG_ERR2_1("Could not store serialised ABR session data, status: 0x%x", status);
                }
                else
                {
                    /* This likely means the feature isn't enabled */
                    XDEBUG_TRACE1_1("Could not store serialised ABR session data, status: 0x%x", status);
                }
            } else {
                XDEBUG_ERR2_1("Could not serialise ABR session data, status: 0x%x", abr_ser_ret);
            }
        }

        XDEBUG_TRACE1_0("calling ABR stop all before destroying the session in the ABR worker thread");
	    AbrStop(p_req->abr_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
	    break;  

	case ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH:
	    XDEBUG_TRACE1_0("calling AbrTriggerStreamRefresh  on the ABR worker thread");	    	    
 	    AbrTriggerStreamRefresh(p_req->abr_session);
	    break;

	case ABR_CALL_REQUEST_TYPE_NOTIFY_PREPROCESS_DONE:

	    XDEBUG_TRACE3_0("calling ABR pre process done");
	    
	    AbrNotifyPreProcessingComplete(
		p_req->abr_session,
		(p_req->ms_status == MS_STATUS_OK)?ABR_PREPROCESS_RESULT_SUCCESS : ABR_PREPROCESS_RESULT_FAILED,
		NULL,
		p_req->u.abr_preprocess_done_info.chunk_size);

	    break;
	    
	case ABR_CALL_REQUEST_TYPE_DESTROY_SESSION_AFTER_ASYNC_STOP:
	    XDEBUG_TRACE1_0("calling ABR destroy session after async stop on the ABR worker thread");
	    AbrDestroySession(p_req->abr_session);
	    switch_to_event_mgr_req.type 	   = NFY_ABR_DESTROY_SESSION_DONE;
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

void ABRSRC_FILTER::NetworkReaderCallback(NET_LAYER::NET_NFY_INFO *p_info)
/*!<
  \Description: Called by the net layer on event completion
  \Parameters:
  \- p_response: Pointer to the response structure
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetworkReaderCallback");
    
    ABRSRC_FILTER       *p_abrsrc = (ABRSRC_FILTER*)(p_info->p_user_data);
    BUFFER_FSM_DATA 	 buffering_fsm_data;
    NET_LAYER::NETWORK_HEADER 	 header;
    NET_LAYER::NETWORK_HEADER 	*p_header;
    /* item event to be raised up in case of ip streaming error */
    ITEM_EVENT   item_event; 
    switch(p_info->tag)
    {
	case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
	    XDEBUG_TRACE3_1("got open cb with status %s\n", MS_COMMON::StatusToString(p_info->ms_status));
	    
	    buffering_fsm_data.ms_status = p_info->ms_status;   
	    
	    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_OPEN_DONE,
				   &buffering_fsm_data);		   
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
	    XDEBUG_TRACE3_1("got read done cb with status %s", MS_COMMON::StatusToString(p_info->ms_status)); 	   

	    if(p_abrsrc->m_is_downloading_pointer_file == XTRUE)
	    {
		    /* updfating the status of tyhe pointer file download to be use in case of poiner file retrieval failure */
		p_abrsrc->m_latest_pointer_file_aquision_status = p_info->ms_status;
	    }	
	    switch(p_info->ms_status)
	    {	
		case MS_STATUS_OK:
		    buffering_fsm_data.ms_status = p_info->ms_status;   
		    buffering_fsm_data.u.num_downloded_bytes = p_info->actual_size;			
		    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_READ_DONE,
					   &buffering_fsm_data);				       		
		    break;

		case MS_STATUS_OPERATION_CANCELED:
		    /* do nothing as cancel done callback is exapected soon (or already called), and we'll do the needed there */
		    XDEBUG_TRACE1_0("got cancelled status from net object, on rcv done operation");
		    break;
	
		case MS_STATUS_NETWORK_TIMED_OUT:
		    XDEBUG_TRACE1_0("didn't download  all chunk in a defined timeout");
		    
		    /* if we are downloading the pointer file then ABR must call us again to start downloading the pointer file again. 
		       but if we are in the middle of the chunk then ABR can either call continue download or cancel*/
		    if(p_abrsrc->m_is_downloading_pointer_file == XTRUE)
		    {
		    p_abrsrc->m_abr_download_status = ABR_DOWNLOAD_TIMEOUT;
			/* releasing  the semapore will return to ABR lib */
			p_abrsrc->ReleaseAbrBufferingSemaphoreIfNeeded();	    
		    
		    }
		    else
		    {			
			buffering_fsm_data.ms_status = MS_STATUS_NETWORK_TIMED_OUT;   
			buffering_fsm_data.u.num_downloded_bytes = p_info->actual_size;						

			p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_READ_DONE,
					       &buffering_fsm_data);				       		
		    }
		    break;

		case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
 		case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
		case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
		    /* this erorr return in some cases from FLM (Evolution) */
		    XDEBUG_ERR1_1("got ms status %s",MS_COMMON::StatusToString(p_info->ms_status));
		    item_event.type = E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE;
		    item_event.u.ip_streaminhg_failure.ms_status = p_info->ms_status;
		    p_abrsrc->m_p_item->RaiseEvent(&item_event);		    

		    XDEBUG_TRACE1_0("got connection or unspecified err from network, returning to ABRlib with NETWORK_UNAVAILABLE status");
		    p_abrsrc->BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
		    
		    /* if it's a chunk (not poinetr file) we should flush the buffer from the pieces of data 
		       we've read until this point*/
		    if(p_abrsrc->m_is_downloading_pointer_file == XFALSE)
		    {
			p_abrsrc->PerformCancelChunkCleanup(XFALSE /*don't release the semaphore, we should do it for pointer file also 2 lines below*/);
		    }
		    
		    p_abrsrc->m_abr_download_status = ABR_DOWNLOAD_NETWORK_UNAVAILABLE;
		    /* releasing  the semapore will return to ABR lib */
		    p_abrsrc->ReleaseAbrBufferingSemaphoreIfNeeded();	    
		    
		    break;

		default:		    
		    XDEBUG_ERR1_1("got ms status %s",MS_COMMON::StatusToString(p_info->ms_status));
		    
		    item_event.type = E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE;
		    item_event.u.ip_streaminhg_failure.ms_status = p_info->ms_status;
		    p_abrsrc->m_p_item->RaiseEvent(&item_event);   	

		    XDEBUG_TRACE1_0("got connection or unspecified err from network, returning to ABRlib with NETWORK_UNAVAILABLE status");
		    p_abrsrc->BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);

		    /* if it's a chunk (not poinetr file) we should flush the buffer from the pieces of data 
		       we've read until this point*/
		    if(p_abrsrc->m_is_downloading_pointer_file == XFALSE)
		    {
			p_abrsrc->PerformCancelChunkCleanup(XFALSE /*don't release the semaphore, we should do it for pointer file also 2 lines below*/);
		    }
		    
		    p_abrsrc->m_abr_download_status = ABR_DOWNLOAD_NETWORK_UNAVAILABLE;
		    /* releasing  the semapore will return to ABR lib */
		    p_abrsrc->ReleaseAbrBufferingSemaphoreIfNeeded();	
		    break;			
	    }
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
	    XDEBUG_TRACE3_1("got close cb with status %s", MS_COMMON::StatusToString(p_info->ms_status));
	    
	    buffering_fsm_data.ms_status = p_info->ms_status;   
	    
	    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_CLOSE_DONE,
				   &buffering_fsm_data);		   
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_ERROR:
            XDEBUG_WARN1_1("got error cb with status %s", MS_COMMON::StatusToString(p_info->ms_status));
            break;

	case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
	    XDEBUG_TRACE3_1("got write request done cb with status %s", MS_COMMON::StatusToString(p_info->ms_status)); 
	   p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT,
				   &buffering_fsm_data);
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:	   
	    
		    XDEBUG_TRACE3_2("got read response done cb with status %s & size of %d", 
				    MS_COMMON::StatusToString(p_info->ms_status),p_info->actual_size);	    
		    
                    buffering_fsm_data.ms_status = p_info->ms_status;   
		    
		    p_abrsrc->m_network_headers.Print();

            header.m_type = NET_LAYER::E_NETWORK_HEADER_REDIRECTED_URL;
            p_header = p_abrsrc->m_network_headers.Find(&header);
            if (p_header != NULL) 
            {
                XDEBUG_TRACE3_1("found Redirect in the response, Redirect URL = %s",p_header->u.m_p_url);
                p_abrsrc->m_abr_download_status = ABR_DOWNLOAD_REDIRECTED;

                p_abrsrc->BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
                /* releasing  the semapore will return to ABR lib */
                p_abrsrc->ReleaseAbrBufferingSemaphoreIfNeeded();	    
            }
            else
            {
                header.m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_LENGTH;
                p_header = p_abrsrc->m_network_headers.Find(&header);
                if (p_header == NULL)
                {
                    XDEBUG_WARN1_0("didn't find Content-Length header in the http reponse, will use all of the free buffer space");
                    /* this value siganls that there is no content length header in the http response,
                       this is also the value that should be returned to ABRlib in case there is no content length header */
                    buffering_fsm_data.u.chunk_size = (unsigned long)ILEGAL_CHUNK_SIZE; 
                }
                else
                {
                    XDEBUG_TRACE3_1("found Content Length in the reponse, Content Length = %lu",p_header->u.content_length);							    
                    buffering_fsm_data.u.chunk_size = p_header->u.m_content_length;
                }

                p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED,
                        &buffering_fsm_data);				       
            }
		    break;
	    
	case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
	    /* this status is expected only in state of canceling */
	    MS_ASSERT(p_abrsrc->m_buffer_fsm_state == E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD);
	    XDEBUG_TRACE1_0("got cancel done CB returning cancel status to ABR lib");		    
	    if(p_abrsrc->m_cancel_chunk_not_enough_mem == XTRUE)
	    {
		XDEBUG_WARN1_0("not enough space in the buffer, chunk download canceled, returning an err to ABR-lib.");
		p_abrsrc->m_abr_download_status = ABR_DOWNLOAD_INSUFFICIENT_MEMORY;
	    }
	    else
	    {
		p_abrsrc->m_abr_download_status = ABR_DOWNLOAD_CANCELLED;
	    }
	    
	    p_abrsrc->m_should_release_cancel_sem = XFALSE;
	    
	    p_abrsrc->PerformCancelChunkCleanup(XTRUE /* need to free the buffering semaphore */);
	    
	    break;
	    
	case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:	    
	    memset(&buffering_fsm_data,0, sizeof(buffering_fsm_data));

	    p_abrsrc->BufferingFsm(E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE,
				   &buffering_fsm_data);				    
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:	    
	case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_INVALID:
	case NET_LAYER::E_NET_NFY_TYPE_LAST:
	    XDEBUG_WARN1_0("illeagl notification from net reader");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::InternalSetPositionDelayStartTimerCallback(_in_ TIMER_EVENT  event,
							   _in_ void         *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InternalSetPositionDelayStartTimerCallback");    

    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)p_timer_owner;
    
    if (event == E_TIMER_EVENT_TICKED)
    {
	if(p_abrsrc->m_current_speed != 0)
	{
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
void ABRSRC_FILTER::HandleContinueDownloadABREvent(const ABR_CONTINUE_DOWNLOAD_INFO  *p_ms_continue_download_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleContinueDownloadABREvent");    

    NET_LAYER::NET_SET_OPT_ENTRY  	set_opt_entry[1];    

    switch (m_buffer_fsm_state)
    {
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:
	    XDEBUG_TRACE3_1("reaquested to read %ld bytes", p_ms_continue_download_info->size);
	    
	    m_current_download_interval_size = p_ms_continue_download_info->size;
	    
	    MS_ASSERT(m_is_downloading_pointer_file == XFALSE);
	    
	    /* do a Set Opt to the network object to set the timeout*/
	    set_opt_entry[0].type  = NET_LAYER::E_NET_SET_OPT_TYPE_OBJ_ACQ_TIMEOUT;
	    set_opt_entry[0].value = (void*)(p_ms_continue_download_info->timeout);
	    
	    m_is_an_active_set_opt = XTRUE;
	    /* object network set opt call is  async */
	    m_p_network_reader->SetOpt(set_opt_entry, 1);      	    
	    
	    break;

	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    XDEBUG_WARN1_0("continue download was called after canceling the chunk download, just returning canceled status to ABRlib");
	    m_abr_download_status = ABR_DOWNLOAD_CANCELLED;
	    ReleaseAbrBufferingSemaphoreIfNeeded();	    
	    break;

	case E_BUFFER_FSM_STATE_WAIT_READ:
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	    MS_ASSERT_ZERO("got continue dowload request in invalid state");
	    break;
	case E_BUFFER_FSM_STATE_LAST:
	case E_BUFFER_FSM_STATE_INVALID:
	    MS_ASSERT_ZERO("got continue dowload request in invalid state");
	    break;
    }
    

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::ContinueReadingNextChunkInterval()
{
    XDEBUG_DEFINE_FUNC_INFO("ContinueReadingNextChunkInterval");    

    NET_LAYER::NETWORK_CHUNK    network_read_chunk;

    XULONG 			size_to_download = m_current_download_interval_size;
    XBOOL 			to_perform_read  = XTRUE;
    ABR_CIRCULAR_BUFFER_ENTRY 	cyclic_buff_to_read;

    m_network_chunks.Clear();

	
    /* get the pointers to the next free spaces in the buffer
       we can read from teh network into */
    m_buffer.GetWritePointers(&cyclic_buff_to_read.buff_length, 
			       &cyclic_buff_to_read.p_buff,
			       &cyclic_buff_to_read.buff_aux_length, 
			       &cyclic_buff_to_read.p_buff_aux);
    
    XDEBUG_TRACE3_4("write pointers are: buff_length =%u, p_buff=%x, buff_aux_length=%d, p_buff_aux=%x",
		    cyclic_buff_to_read.buff_length,
		    cyclic_buff_to_read.p_buff,
		    cyclic_buff_to_read.buff_aux_length,
		    cyclic_buff_to_read.p_buff_aux);		
    
    /* if there is no need of the aux part of the buffer */ 
    if(size_to_download <=  cyclic_buff_to_read.buff_length)
    {
	network_read_chunk.m_p_buff = cyclic_buff_to_read.p_buff;
	network_read_chunk.m_buff_length = size_to_download;    
	m_network_chunks.Insert(&network_read_chunk);
    }
    else
    {
	if((cyclic_buff_to_read.p_buff_aux == NULL) || 
	   (cyclic_buff_to_read.buff_aux_length <  (size_to_download - cyclic_buff_to_read.buff_length)))
	{
	    /* not enough space in the buffer, return a NO_MEMORY status to ABR-LIB */
	    XDEBUG_WARN1_0("not enough space in the buffer for the next chunk, canceling this chunk download.");
	    
	    to_perform_read = XFALSE;
	    
#ifdef ABR_FUSION_TYPE /*in Fusion we're using the HTTP lib which the get request and the receive data operatioons are one activity, so we
			 must cancel this chunk before releasing ABR to request another one (even before we started receive the data itself))*/
	    
	    /* signaling that we're going to cancel the download because of not enough memory */
	    m_cancel_chunk_not_enough_mem = XTRUE;
	    /* canceling the current chunk download before informing ABR-lib about the failure, otherwise ABR-li will retry download the 
	       same chunk and we might have 2 active chunk downloads... */
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD);
	    m_p_network_reader->Cancel();						
	    
#else /* in Evolution we're using FLM and we can't (and no need) to cancel the chunk download before we started read the data */
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
	    
	    m_abr_download_status = ABR_DOWNLOAD_INSUFFICIENT_MEMORY;
	    PerformCancelChunkCleanup(XTRUE /* need to free the buffering semaphore */);
#endif
	    
	}
	else
	{
	    network_read_chunk.m_p_buff = cyclic_buff_to_read.p_buff;
	    network_read_chunk.m_buff_length = cyclic_buff_to_read.buff_length;
	    m_network_chunks.Insert(&network_read_chunk);
	    
	    network_read_chunk.m_p_buff = cyclic_buff_to_read.p_buff_aux;
	    network_read_chunk.m_buff_length = (size_to_download - cyclic_buff_to_read.buff_length);
	    m_network_chunks.Insert(&network_read_chunk);
	}
    }	

    if(to_perform_read == XTRUE)
    {
	XDEBUG_TRACE3_1("going to download %lu bytes from the net", size_to_download);
	BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ_DONE);
	/* performing the actual data retrival from the netcwork */
	m_p_network_reader->Recv(&m_network_chunks);
    }
}

void ABRSRC_FILTER::HandleGetPTSRequest()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetPTSRequest");    
    MS_FILTER  *p_dest_filter = NULL;
    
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

void ABRSRC_FILTER::FilterGetPositionCallback(_in_ void                    *p_user_data,
					      _in_ XBOOL     	          has_advanced,
					      _in_ FILTER_GET_POSITION_DATA pos_data,
					      _in_ MS_STATUS 	          ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FilterGetPositionCallback");    
    ABRSRC_FILTER   	*p_abrsrc = (ABRSRC_FILTER*)p_user_data;   
    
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

void ABRSRC_FILTER::PrepareDrm(XBOOL is_do , DRM_CLIENT::DRM_IDENTIFIER license_identifier)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareDrm");

    if(is_do)
    {
	m_drm_license_identifier = license_identifier;

	/* the chunks from the server might be non quantumed to TS packet due to padding done in teh He*/
	m_is_ts_quantum_required = XFALSE;

	/* if we are called to prepare DRM this is our indication that this connection 
	   has DRM encryption so we need to construct the DRM client object*/
	
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
	m_p_drm_client = (DRM_CLIENT*)MEMORY_MGR::malloc(sizeof(DRM_VGC_CLIENT));
	new(m_p_drm_client) DRM_VGC_CLIENT(this);
	
	m_p_drm_client->Configure(this,
				  DrmCallback,
				  m_drm_license_identifier,
				  NULL,
				  0,
				  NULL,
				  0,
				  m_p_item->GetXconnection(),
				  E_DRM_SESSION_MODE_INTERNAL);
#else
	MS_ASSERT_ZERO("prepareDrm was called but the MS_ENABLE_DRM_WITH_CRYPTO_DMA define is not defined!!! super fatal error!!!");
#endif

    }
    else
    {
	MS_ASSERT(m_p_drm_client != NULL);
	if(m_p_drm_client != NULL)
	{
	    m_p_drm_client->Unconfigure();
	}	
    }
}
/*---------------------------------------------------------------------------*/
int ABRSRC_FILTER::ABRPreProcessChunk(ABR_SESSION abr_session,
                      const ABR_PREPROCESS_INFO *const preProcessInfo,
                      const unsigned char *const sourceData,
                      unsigned char *const intermediateBuffer,
                      unsigned char *const destinationBuffer,
                      const unsigned long dataLength,
                      ABR_PREPROCESS_RESULT *const result)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRPreProcessChunk");

    NFY_ABR_REQUEST     req;

    ABRSRC_FILTER   *p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_2("preProcessInfo->ecmPolarity = %d preProcessInfo->sectionInfoFlag=%d", preProcessInfo->ecmPolarity, preProcessInfo->sectionInfoFlag);

    /* the source and dest buffer should be the same one since we are now only doing inplace decryption*/
    MS_ASSERT(sourceData == destinationBuffer);

    req.type          = NFY_ABR_PRE_PROCESS_CHUNK;

    req.u.abr_pre_process_info.p_buffer_source            = (unsigned char*)sourceData;
    req.u.abr_pre_process_info.data_length                = dataLength;

    req.u.abr_pre_process_info.polarity                   = preProcessInfo->ecmPolarity;


    char iv_title[30];

    sprintf(iv_title,"---iv from ABRlib---");

    MSUTILS::PrintPacket(iv_title,
             (char*)preProcessInfo->initialisationVector,
             preProcessInfo->initialisationVectorLength);

    /* using a buffer on the heap (member) so we'll have it valid through threads */
    req.u.abr_pre_process_info.p_iv_buf = p_abrsrc->m_iv_buf;

    memcpy(req.u.abr_pre_process_info.p_iv_buf,
       preProcessInfo->initialisationVector,
       preProcessInfo->initialisationVectorLength);

    req.u.abr_pre_process_info.iv_length                  = preProcessInfo->initialisationVectorLength;
    req.u.abr_pre_process_info.sectionInfoFlag            = preProcessInfo->sectionInfoFlag;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
              p_abrsrc,
              &req,
              sizeof(NFY_ABR_REQUEST));


    *result = ABR_PREPROCESS_RESULT_SUCCESS;

    return PREPROCESSING_SUCCESSFUL; 
}


/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::HandlePreProcessChunk(
    unsigned char* p_buffer_source,
    unsigned long  data_length,
    char           polarity,
    char*          initializationVector,
    int            initializationVectorLength,
    int            sectionInfoFlag)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePreProcessChunk");
    uint32_t drm_section_flag = DRM_CLIENT::DRM_PART_OF_CHUNK_INVALID;
    DRM_CLIENT::DRM_CHUNK_POLARITY drm_polarity;    
    XDEBUG_TRACE1_2("p_buffer_source = %p, data_length = %u", 
		    p_buffer_source,
		    data_length);

    /* save these parameters since we will need them later for the actual decrypt call*/
    m_decrypt_chunk_info.p_buffer_source            = p_buffer_source;
    m_decrypt_chunk_info.data_length                = data_length;
    m_decrypt_chunk_info.initializationVector       = initializationVector;
    m_decrypt_chunk_info.initializationVectorLength = initializationVectorLength;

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
    
    m_p_drm_client->SetChunkProperties(drm_section_flag, 
				       drm_polarity,
				       false /* DTCP flag */);
 
   
}

DRM_CLIENT::DRM_CHUNK_POLARITY ABRSRC_FILTER::ConvertAbrPolarityToDrmPolarity(char polarity)
{
    if (polarity == 1)
    {
	return DRM_CLIENT::DRM_CHUNK_POLARITY_ODD;
    }
    
    return DRM_CLIENT::DRM_CHUNK_POLARITY_EVEN;    
}

uint32_t ABRSRC_FILTER::ConvertAbrSectionFlagToDrmSectionFlag(int sectionInfoFlag)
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

void ABRSRC_FILTER::DrmCallback(void           *p_user_data,
				DRM_CLIENT::MS_DRM_STATUS   status,
				DRM_CLIENT::OPERATION_INFO  op_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmCallback");    
    ABRSRC_FILTER 	*p_this	   = (ABRSRC_FILTER*)p_user_data;
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    XBOOL 		 is_do 	   = XTRUE;
    FLUSH_INFO  	 flush_info;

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
		XDEBUG_WARN1_3("alignment=%d quantum_size_bytes=%d inplace_supported=%s",
			       op_info.u.configure_op_info.alignment,
			       op_info.u.configure_op_info.quantum_size_bytes,
			       XBOOL_TO_STRING(op_info.u.configure_op_info.inplace_supported));
		p_this->m_p_item->DrmPreparedForAbr(MS_STATUS_ERROR, is_do);
	    }
	    else
	    {
		p_this->m_decryption_restrictions.alignment			 = op_info.u.configure_op_info.alignment;
		p_this->m_decryption_restrictions.quantum			 = op_info.u.configure_op_info.quantum_size_bytes;
		p_this->m_decryption_restrictions.min_chunk_size	 = op_info.u.configure_op_info.chunk_size_min_bytes;
		p_this->m_decryption_restrictions.max_chunk_size	 = op_info.u.configure_op_info.chunk_size_max_bytes;
		p_this->m_decryption_restrictions.is_polarity_needed = (XBOOL)op_info.u.configure_op_info.is_polarity_needed;
		p_this->m_decryption_restrictions.min_chunk_size     = op_info.u.configure_op_info.chunk_size_min_bytes;
		p_this->m_decryption_restrictions.max_chunk_size     = op_info.u.configure_op_info.chunk_size_max_bytes;
		p_this->m_decryption_restrictions.is_polarity_needed = (XBOOL)op_info.u.configure_op_info.is_polarity_needed;

#ifndef DRM_MS_PLAYREADY
				/* for the drm_vgc_client only the device_instance is important, it ignoire the other parameters */
		p_this->m_p_drm_client->SetBuffers(NULL,
						   0,
						   p_this->m_device_instance,
						   NULL,
						   0,
						   p_this->m_device_instance);

#else
		is_do=XTRUE;
		p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
#endif
	    }

	    if (op_info.u.configure_op_info.num_op == DRM_CLIENT::E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS)
	    {
	        p_this->m_is_preprocessing_enabled = XFALSE;
	    }

	    break;

	case DRM_CLIENT::E_DRM_OPERATION_SET_BUFFERS:
	    XDEBUG_TRACE1_0("device instance was set");
#ifndef DRM_MS_PLAYREADY
	    is_do=XTRUE;

	    p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
#else
	    p_this->m_p_item->JobDone(
		(uint32_t)MS_JOB_ID_ALLOCATE_CMD_BUFFER,
		MS_STATUS_OK);	    
	    
#endif
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_UNCONFIGURE:
	    XDEBUG_TRACE1_0("drm returned that the drm session was freed");
	    is_do=XFALSE;
	    /* we need to destruct the DRM object and release the memory*/

#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined(DRM_MS_PLAYREADY)
	    p_this->m_p_drm_client->~DRM_CLIENT();
#endif
	    MEMORY_MGR::free(p_this->m_p_drm_client);
	    p_this->m_p_drm_client = NULL;
	    p_this->m_p_item->DrmPreparedForAbr(ms_status,is_do);
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_SET_CHUNK_PROPERTIES:
	    XDEBUG_TRACE1_0("drm returned that the properties of the chunk were set. about to call ProcessChunk");	    
	    
	    memset(&flush_info, 0, sizeof(FLUSH_INFO));
	    if (p_this->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	    {
		flush_info.should_flush = p_this->m_should_flush_cmd_before_dma;
	    }
	    else
	    {
		flush_info.should_flush = false;
	    }
	    if (flush_info.should_flush == true)
	    {
		flush_info.p_buffer_address = (char *)p_this->m_decrypt_chunk_info.p_buffer_source;
		flush_info.length = p_this->m_decrypt_chunk_info.data_length;
	    }

	    p_this->m_p_drm_client->ProcessChunk((char *)p_this->m_decrypt_chunk_info.p_buffer_source,
						 (char *)NULL, /* currently we're working only with one buffer (num operation =1), so no need in a middle buffer) */
						 (char *)p_this->m_decrypt_chunk_info.p_buffer_source,
						 p_this->m_decrypt_chunk_info.data_length,
						 &flush_info,
						 (uint8_t*)p_this->m_decrypt_chunk_info.initializationVector);				
	    break;
	    
	case DRM_CLIENT::E_DRM_OPERATION_PROCESS_CHUNK:
	    p_this->NotifyAbrThatChunkWasProcessed(op_info.u.chunk_processed_info.chunk_size, 
						   ms_status);
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_NOTIFICATION:
	    XDEBUG_WARN1_0("got error from DRM");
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

void ABRSRC_FILTER::NotifyAbrThatChunkWasProcessed(unsigned int chunk_size, MS_STATUS ms_status)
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
    SendCommandToAbr(&abr_call_req);

    return;
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::ABRStopAsynchronousDone(ABR_SESSION abr_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ABRStopAsynchronousDone");

    NFY_ABR_REQUEST 	req;

    ABRSRC_FILTER 	*p_abrsrc = (ABRSRC_FILTER*)AbrGetUserData(abr_session);

    XDEBUG_TRACE3_0("in");

    req.type 	      = NFY_ABR_STOP_ASYNC_DONE;

    /* switching to event manager thread to handle this event */
    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			 p_abrsrc,
			 &req,
			 sizeof(NFY_ABR_REQUEST));
    return;
}

void ABRSRC_FILTER::HandleStopAsynchronousDone()
{

    ABR_CALL_REQUEST        abr_call_req;
    
    abr_call_req.type                   = ABR_CALL_REQUEST_TYPE_DESTROY_SESSION_AFTER_ASYNC_STOP;
    abr_call_req.abr_session            = m_abr_session;
    abr_call_req.is_part_of_job         = XTRUE;
    abr_call_req.is_notification_needed = XTRUE;

    SendCommandToAbr(&abr_call_req);
}

void ABRSRC_FILTER::HandleAbrAdjustBuffers(uint32_t        job_id,
					   JOB_OPERATION   operation,
					   void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAbrAdjustBuffers");

    MS_ASSERT(job_id == MS_JOB_ID_ABR_ADJUST_BUFFERS);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    ABRSRC_FILTER       *p_abrsrc = (ABRSRC_FILTER*)p_user_data;

    ITEM_VARIABLE 	 item_var;
    XULONG   		 buffer_size;
    char     		*buffer;
    XULONG      	 num_bytes_removed_from_buffer;
    int 		 lcm;

    /* we only do this job if there is DRM in this connection*/
    if(p_abrsrc->m_p_drm_client != NULL)
    {
	if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	{
	    /* In Smooth Streaming, MS uses a CMD buffer for the DRM operations */
	    buffer = p_abrsrc->m_cmd_buffer;
	    buffer_size = p_abrsrc->m_cmd_buffer_size;
	}
	else
	{
	    p_abrsrc->m_p_item->GetVariable(E_ITEM_VAR_TYPE_BUFFER,&item_var);
	    
	    buffer      = item_var.u.buffer.address;
	    buffer_size = item_var.u.buffer.size;
	}
	
	/* adjust the start address of the buffer to be aligned with DRM restrictions
	   and also adjust the size to be algined with the quantum */
	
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


	    num_bytes_removed_from_buffer = ((lcm - ((uintptr_t)buffer % lcm)) % lcm);

	    /* we can't remove more bytes from the buffer than its original size */
	    MS_ASSERT(num_bytes_removed_from_buffer < buffer_size);
	    
	    XDEBUG_TRACE1_1("num of bytes to add to the beggining of the buffer is %d", num_bytes_removed_from_buffer);
	    
	    buffer += num_bytes_removed_from_buffer;
	    
	    buffer_size -= num_bytes_removed_from_buffer;
	}
	
	if( p_abrsrc->m_decryption_restrictions.quantum != 0)
	{
	    buffer_size -= (buffer_size % MSUTILS::Lcm(188, p_abrsrc->m_decryption_restrictions.quantum));
	}
	
	XDEBUG_TRACE1_2 (" new buffer address is %x new buffer size is %lu", buffer, buffer_size);
	
	if(p_abrsrc->m_ms_abr_streaming_mode == MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK)
	{
	    p_abrsrc->m_cmd_buffer = buffer;
	    p_abrsrc->m_cmd_buffer_size = buffer_size;
	}
	else
	{
	    p_abrsrc->m_buffer.SetBuffer(buffer,buffer_size);
	}

    }

    p_abrsrc->m_p_item->JobDone((uint32_t)MS_JOB_ID_ABR_ADJUST_BUFFERS, MS_STATUS_OK);
}
XULONG ABRSRC_FILTER::GetChunkSize()
{
    return m_current_downloaded_chunk_size;
}

/*---------------------------------------------------------------------------*/
XULONG ABRSRC_FILTER::GetNumDownloadedBytes()
{
    return m_total_downloaded_chunk_bytes;
}

/*---------------------------------------------------------------------------*/
MS_COMPONENT_TYPE ABRSRC_FILTER::AbrStreamType2MsStreamType(ABR_STREAM_TYPE abr_stream_type)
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
    
    /* shouldn't reached hear */
    return MS_COMPONENT_TYPE_INVALID;
}

/*---------------------------------------------------------------------------*/
MS_COMPONENT_ENCODING_TYPE ABRSRC_FILTER::FourCC2MsEncodingType(const char *p_fourcc)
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
	MS_ASSERT_ZERO("unsupported video type")
    }
    
    MS_ASSERT_ZERO("didn't find matching for the given fourCC value!!");
    return MS_COMPONENT_ENC_TYPE_INVALID;
}

/*---------------------------------------------------------------------------*/
MS_COMPONENT_ENCODING_TYPE ABRSRC_FILTER::AudioTag2MsStreamType(XULONG audio_tag)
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
void ABRSRC_FILTER::StartDecoderIfBufferIsFull()
{
    DW_START_PARAMS decoder_starter_input_params[3];
    int num_decoders = 0;
    /* request decoder starter to start the decoder in case there is no space in the decoders even if fisrt burst weasn't delivered yet */
    m_decoders_requested_to_start_if_full = XTRUE;
    num_decoders = PrepareDecoderStarterParams(decoder_starter_input_params);
    m_decoder_starter.StartListenDecoderBufferFullEvent(decoder_starter_input_params, num_decoders);
}

/*---------------------------------------------------------------------------*/
int ABRSRC_FILTER::PrepareDecoderStarterParams(DW_START_PARAMS *decoder_starter_input_params)
{

    XDEBUG_DEFINE_FUNC_INFO("PrepareStartMachineInput");

    XBOOL 	has_video     = (m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_VIDEO) ? XTRUE : XFALSE;    
    XBOOL 	has_audio     = (m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_AUDIO) ? XTRUE : XFALSE;   
    XBOOL 	has_subtitles = (m_abr_components_bitmask & NON_TS_ABR_COMPONENT_TYPE_SUBTITLES) ? XTRUE : XFALSE;   
   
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
void ABRSRC_FILTER::AbrLogger(const char *file, 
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

MS_STATUS ABRSRC_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");
    
    MS_STATUS ms_status = MS_STATUS_OK;
    XULONG actual_partition_name_len;
    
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

#endif   
    MS_XERR_AB(ms_status == MS_STATUS_OK); 

    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
        "AbrTargetTuningTime",
        &AbrTargetTuningTime);
        XDEBUG_TRACE1_1("AbrTargetTuningTime=%lu", AbrTargetTuningTime);

    ms_status = CONFIG_MGR_GetValueStr(
        "AbrSessionDataPartitionName",
        (XULONG)MS_MAX_PARTITION_NAME_LENGTH,
        AbrSessionDataPartitionName,
        &actual_partition_name_len);

XDEBUG_EXIT_POINT:
    return ms_status;
}


void ABRSRC_FILTER::AlignUp(XULONG *p_aligned_number, 
			    XULONG number_to_align, 
			    XULONG alignment_unit)
{
    XULONG number_to_align_next_field ; 
    number_to_align_next_field = number_to_align + alignment_unit - 1 ; 
    AlignDown(p_aligned_number,number_to_align_next_field,alignment_unit); 
}

void ABRSRC_FILTER::AlignDown(XULONG *p_aligned_number, 
			      XULONG number_to_align, 
			      XULONG alignment_unit)
{
    *p_aligned_number = (number_to_align / alignment_unit) * alignment_unit; 
}

/*---------------------------------------------------------------------------*/
void ABRSRC_FILTER::CopyABRFeedbackURIList(ABR_FEEDBACK_URI *p_dst_uri_list, ABR_FEEDBACK_URI *p_src_uri_list,  char *uri_buffer, const int max) {

/*!<
  \Description: copy an ABR_FEEDBACK_URI list, storing the uri strings in the provided buffer
  \Parameters:
  \- p_dst_uri_list : Pointer to destination list
  \- p_src_uri_list : Pointer to source list
  \- uri_buffer : Pointer to buffer in which to store URIs
  \- max : integer to limit the number of uris to copy
  \Returns: None
  \*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CopyABRFeedbackURIList");

    int i=0;

    ABR_FEEDBACK_URI *p_current_dest = p_dst_uri_list;

    while (NULL != p_src_uri_list && i < max)
    {
        *p_current_dest = *p_src_uri_list;

        /* clone URI string */
        if (NULL != p_src_uri_list->uri)
        {
            XDEBUG_TRACE1_1("cloning uri %s", p_src_uri_list->uri);

            /* Copy into buffer of uri strings */
            strncpy(uri_buffer, p_src_uri_list->uri, (size_t)MS_MAX_HTTP_URL_LEN_FUSION);
            uri_buffer[MS_MAX_HTTP_URL_LEN_FUSION - 1] = '\0';
            p_current_dest->uri = uri_buffer;
        }

        /* prepare next node */
        p_src_uri_list = p_src_uri_list->nextUriSource;
        if (NULL != p_src_uri_list)
        {
            uri_buffer = uri_buffer + MS_MAX_HTTP_URL_LEN_FUSION;
            p_current_dest->nextUriSource = p_current_dest + 1;
            p_current_dest = p_current_dest->nextUriSource;
        }
        ++i;
    }

    return;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *ABRSRC_FILTER::AbrSrcBufferStateToString(
    _in_ BUFFER_FSM_STATE buffer_fsm_state)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrSrcBufferStateToString");

    switch (buffer_fsm_state)
    {
	case E_BUFFER_FSM_STATE_INVALID:
	    return "E_BUFFER_FSM_STATE_INVALID";
	case E_BUFFER_FSM_STATE_WAIT_READ:
	    return "E_BUFFER_FSM_STATE_WAIT_READ";
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
	    return "E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE";
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	    return "E_BUFFER_FSM_STATE_WAIT_READ_DONE";
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    return "E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD";
	case E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST:
	    return "E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST";
	case E_BUFFER_FSM_STATE_LAST:
	    return "E_BUFFER_FSM_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid Buffer fsm state ");
    return "Illegal FSM_STATE";
}
/*---------------------------------------------------------------------------*/

const char *ABRSRC_FILTER::AbrSrcBufferFsmEventToString(
    _in_ BUFFER_FSM_EVENT buffer_fsm_event)

/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrSrcBufferFsmEventToString");

    switch (buffer_fsm_event)
    {
        case E_BUFFER_FSM_EVENT_INVALID:
	    return "E_BUFFER_FSM_EVENT_INVALID";
	case E_BUFFER_FSM_EVENT_READ_CHUNK:
	    return "E_BUFFER_FSM_EVENT_READ_CHUNK";
	case E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE:
	    return "E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE";	    
	case E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT:
	    return "E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT";
	case E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED:
	    return "E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED";
	case E_BUFFER_FSM_EVENT_READ_DONE:
	    return "E_BUFFER_FSM_EVENT_READ_DONE";
	case E_BUFFER_FSM_EVENT_OPEN_DONE:
	    return "E_BUFFER_FSM_EVENT_OPEN_DONE";
	case E_BUFFER_FSM_EVENT_CLOSE_DONE:
	    return "E_BUFFER_FSM_EVENT_CLOSE_DONE";
	case E_BUFFER_FSM_EVENT_FREE_CHUNK:
	    return "E_BUFFER_FSM_EVENT_FREE_CHUNK";
	case E_BUFFER_FSM_EVENT_FREE_POINTER_FILE:
	    return "E_BUFFER_FSM_EVENT_FREE_POINTER_FILE";
	case E_BUFFER_FSM_EVENT_CANCEL_CHUNK:
	    return "E_BUFFER_FSM_EVENT_CANCEL_CHUNK";
	case E_BUFFER_FSM_EVENT_CONTINUE_DOWNLOAD:
	    return "E_BUFFER_FSM_EVENT_CONTINUE_DOWNLOAD";
	case E_BUFFER_FSM_EVENT_LAST:
	    return "E_BUFFER_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid Buffering fsm event ");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *ABRSRC_FILTER::AbrSrcPumpStateToString(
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
const char *ABRSRC_FILTER::AbrSrcPumpFsmEventToString(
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
const char *ABRSRC_FILTER::AbrStreamingMode2String(_in_ MS_ABR_STREAMING_MODE ms_abr_streaming_mode)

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
const char *ABRSRC_FILTER::SpeedTransitionTypeToString(_in_ SPEED_TRANSITION_TYPE transition_type)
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
const char *ABRSRC_FILTER::AbrCallToString(_in_ ABR_CALL_REQUEST_TYPE  abr_command_type)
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
	case ABR_CALL_REQUEST_TYPE_SET_SPPED:
	    return "ABR_CALL_REQUEST_TYPE_SET_SPPED";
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
