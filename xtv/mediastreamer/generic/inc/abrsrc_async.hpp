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

/**
 *
 * @file   abrsrc_async.hpp
 * @author ashok jain
 * @date   Tuse Feb 7 12:08:30 2017
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/abr_src.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef ABRSRC_ASYNC_H
#define ABRSRC_ASYNC_H


/* For HLS streaming, pointer/playlist/manifest files are as large as 330KBytes, with 2 second segments for a 3 hour movie.  */
#define MANIFEST_FILE_MAX_SIZE (512*1024)

/* allocated memory for the subtile chunk buffer, we add additional 8k for alignment purposes */
#define SUBTITLE_CHUNK_BUFFER_SIZE (208*1024)

#define MAX_ASYNC_DOWNLOAD_SESSION 3
#define MAX_OBJECT_COUNT_EXPECTED_IN_FREE 2

#ifdef ALTERNATE_AUDIO_SUPPORT
#define MAX_DRM_VGC_CLIENT_INSTANCE 2 /*define two objects of DRM_VGC_CLIENT -video and audio*/
#else
#define MAX_DRM_VGC_CLIENT_INSTANCE 1
#endif

#define ILLEGAL_CHUNK_SIZE -1

/* KeyID  Related changes  */
#define MAX_DRM_METADATA_ENTRIES 10 /* Max 10 DRM Metadata Strings  */
#define MAX_SIZE_DRM_METADATA_ENTRY 256 /* Each Metadata String Size  */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#ifdef __cplusplus
extern "C" {
#endif

#include "ABR.h"
#include "ms_utils.hpp"
#ifdef __cplusplus
}
#endif
#include "buffer_mgr.hpp"
#include "abrsrc_common.hpp"
#include "item.hpp"
#ifdef __cplusplus
extern "C" {
#endif
#include "ms_port.h"
#include "ms_system_defs.h"
#include "ms_ts_utils.h"
#include "HttpAsyncContentDownload.h"
#include "cdi_server.h" /* for the callback from the CDI when the PTS value is ready */
#include "thread_pool.h"

#ifdef __cplusplus
}
#endif
#include "net_layer.hpp"
#include "filter.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#include "user_content_decoder_starter.hpp" /* needed to strart the decoders in case of no space in the buffer in smooth streaming */

#include "timer.hpp" /* needed for retrieving the PTS each defined time*/
#include "drm_client.hpp"
#ifdef __cplusplus
namespace MSCPP
{
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
    /* CB to notify the client that set speed action is done */
    typedef void (*ABRSRC_SPEED_NFY_FUNC)(_in_  ITEM      *p_this,
					  _in_  uint32_t   speed,
					  _in_  MS_STATUS  ms_status);
    /* CB to notify the client that set/get position action is done */
    typedef void (*ABRSRC_POSITION_NFY_FUNC)(_in_  ITEM      *p_this,
					     _in_  XI64       position,
					     _in_  MS_STATUS  ms_status);

    typedef void (*ABRSRC_UPDATE_NON_TS_COMPONENTS_DONE_CB)(_in_  ITEM      *p_this,
							    _in_  MS_STATUS  ms_status);
    class ABR_DOWNLOADER;

    typedef enum _MS_ABR_STOP_MODE
    {
	MS_ABR_STOP_MODE_INVALID           = 0x00,
	MS_ABR_STOP_MODE_STOP_DELIVERY     = 0x01,
	MS_ABR_STOP_MODE_STOP_RECEIPT      = 0x02,
	MS_ABR_STOP_MODE_DISCARD_BUFFERED  = 0x04,
	MS_ABR_STOP_MODE_DISCARD_METADATA  = 0x08,
	MS_ABR_STOP_MODE_ASYNCHRONOUS      = 0x10,
	MS_ABR_STOP_MODE_STOP_MOSTLY       = 0x20,
	MS_ABR_STOP_MODE_STOP_FULLY        = 0x40,
	MS_ABR_STOP_MODE_LAST              = 0x80
    } MS_ABR_STOP_MODE;

    struct ABR_PES_INFO
    {
	XI64         pts;
	XULONG       stream_id;
    };

    typedef struct _ABR_PERSIST_INFO
    {
	char  *p_url ;
	XBOOL  is_last_fragment;
    } ABR_PERSIST_INFO;

    /* data gets from the ABR lib every pump request */
    struct ABR_DELIVERY_DATA
    {
	char		*p_data;
	XULONG		 data_length;
	DATA_DELIVERY_TYPE	 delivery_type;
#ifdef ENABLE_ABR_USE_STREAM_FLAGS
	unsigned int  stream_flags;
#endif
	union
	{
	    ABR_PERSIST_INFO persist_info ;
	    ABR_PES_INFO	pes_info;
	}u;
    };

    struct ABR_RENDER_DATA
    {
	ABR_RENDER_TYPE render_type;
    };

    /* this struct holds the actual buffers of the ABR_chunk_info rather than only pointers,
       as we don't want to loose data (e.g. ECMs)when switching between threads */
    struct MS_CHUNK_INFO
    {
	unsigned char	 pat_buff[PAT_PMT_BUFFER_MAX_SIZE];
	XULONG		 pat_length;
	unsigned char	 pmt_buff[PAT_PMT_BUFFER_MAX_SIZE];
	XULONG		 pmt_length;
	unsigned char	*ecms_pointers[MAX_ECMS_EXPECTED_IN_CHUNK];
	XULONG               ecm_lengths[MAX_ECMS_EXPECTED_IN_CHUNK];
	XULONG	 ecm_count;
	unsigned char        is_psi_changed_flag;
	ABR_PTS_90_KHZ	 first_chunk_PTS;
	XBOOL                is_followoing_buffer_flush;
	XBOOL                is_followoing_ecm_change;
    };

    struct ABR_DELIVERY_MODE_INFO
    {
	enum ABR_DELIVERY_MODE  old_state;
	enum ABR_DELIVERY_MODE  new_state;
    };

    struct ABR_SESSION_INFO
    {
	ABR_CALLBACKS	callbacks;
	ABR_LOGGER	abr_logger;
	ABR_SESSION_CONFIG  abr_session_config;
    };

    struct ABR_TUNING_INFO
    {
	char                        *p_url;
	enum ABR_POSITION_TYPE      abr_seek_mode;
	int                         abr_init_position;
    };

    struct ABR_POSITION_INFO
    {
	XI64				pos;
	MS_REF_POINT			ref_point;
	ABRSRC_POSITION_NFY_FUNC	position_nfy_cb;
	XI64	actual_position;
	XI64	actual_position_from_bof;
	enum ABR_SEEK_BOUNDARY_CLIPPING	abr_seek_boundery_clipping;	/* ABR indication if seek clipped out the CDN window bouderies */
    };

    struct ABR_PREPROCESS_DONE_INFO
    {
	unsigned int chunk_size;
	int stream_id;
    };

    typedef struct  _ABR_STOP_INFO
    {
	int ms_abr_stop_mode;
    } ABR_STOP_INFO ;

    struct ABR_SPEED_INFO
    {
	ABR_SPEED_COMMAND_TYPE	type;
	int			speed;
	ABRSRC_SPEED_NFY_FUNC	speed_cb_func;
	XBOOL                       is_held_abr_speed_command;
	SPEED_TRANSITION_TYPE       transition_type;
    };

    struct ABR_SUB_CHANNELS_INFO
    {
	XULONG list[MAX_ABR_SUB_CHANNELS];
	XULONG actual_num;
	ABR_SUBCHANNEL_DETAIL *p_subchannels;
    };
	
    struct ABR_PRE_PROCESS_INFO
    {
        unsigned char   *p_buffer_source;
        unsigned long        data_length;
        char         polarity;
        char                 *p_iv_buf;
        int      iv_length;
        int      sectionInfoFlag;
#ifndef ABR_INTERNAL_DRM_HANDLING
        char    **p_drm_metadata_entries;
        int     *p_drm_metadata_lentgh_array;
        int     drm_metadata_entries_count;
        char    *p_key_uri;
        int     key_uri_len;    
#endif
        int        stream_id;
    };

    struct MS_ABR_NON_TS_INFO
    {
	ABR_STREAM_DETAIL *p_stream_details;
	XULONG num_components;
    };

    enum NON_TS_ABR_COMPONENT_TYPE
    {
	NON_TS_ABR_COMPONENT_TYPE_VIDEO = 1,
	NON_TS_ABR_COMPONENT_TYPE_AUDIO = 2,
	NON_TS_ABR_COMPONENT_TYPE_SUBTITLES = 4
    };

    enum ABR_DOWNLOAD_SESSION_TYPE
    {
	INVALID_SESSION = -1,
	VIDEO_SESSION = 0,
	AUDIO_SESSION,
	SUBTITLES_SESSION,
	VIDEO_KEY_SESSION,
	AUDIO_KEY_SESSION,
	LAST_SESSION
    };

    struct ABR_ISSUE_HTTP_REQUEST_INFO
    {
        ABR_HTTP_REQUEST_CONTEXT context; /* the context to pass back to requestor with each callback for this request */
        char    url[ABR_MS_MAX_HTTP_URL_LEN + 1]; /* the request url */
        uint64_t start_position;     /* the byte offset to use for a ranged HTTP request */
        uint64_t request_size;       /* the number of bytes from that offset to request */
        uint32_t initial_padding;
        HttpCompressionRequirement content_encoding; /*encoding to be requested by the HTTP client for this request */
        XBOOL       is_pointer_file;
        XBOOL       is_iframe_trickplay;
        XLONG       timeout; /* time out for download */
    };

    struct ABR_CREATE_SESSION_INFO
    {
	unsigned long maximum_memory_pool_size;
	ABR_DOWNLOAD_SESSION_TYPE session_type;
    };

    struct ABR_FREE_OBJECT_DATA_INFO
    {
	OBJECT_TYPE object_type;
	ABR_HTTP_TRANSFER_PIECE object_data[MAX_OBJECT_COUNT_EXPECTED_IN_FREE];
	unsigned int  object_count;
    };

    struct HTTP_RESPONSE_RECEIVED_INFO
    {
	int status_code;
	XULONG content_length;
	MS_STATUS   pointer_file_aquision_status;
	MS_STATUS   latest_missed_chunk_status ;
    };

    struct HTTP_TRANSFER_COMPLETED_INFO
    {
	ABR_ASYNC_RESULT reason;
    };

    struct HTTP_DATA_RECEIVED_INFO
    {
	ABR_HTTP_TRANSFER_PIECE object_data;
	ABR_ASYNC_TRANSFER_PROGRESS abr_progress_status;
	MS_STATUS  pointer_file_aquision_status;
	XBOOL is_eof;
    };

    struct HTTP_OBJECT_DATA_FREED
    {
	OBJECT_TYPE type;
	unsigned int size_freed;
    };
    enum ABR_DOWNLOADER_NFY_INFO_TYPE
    {
	E_ABR_DOWNLOADER_NFY_TYPE_INVALID = 0,
	E_ABR_DOWNLOADER_NFY_TYPE_SESSION_OPENED,
	E_ABR_DOWNLOADER_NFY_TYPE_HTTP_REQUEST_DONE,
	E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED,
	E_ABR_DOWNLOADER_NFY_TYPE_FREE_OBJECT_DONE,
	E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE,
	E_ABR_DOWNLOADER_NFY_TYPE_SESSION_CLOSED,
	E_ABR_DOWNLOADER_NFY_TYPE_LAST,
    };
    /* info to be sent to the client in the callback function */
    struct ABR_DOWNLOADER_NFY_INFO
    {
	ABR_DOWNLOADER_NFY_INFO_TYPE	tag;   /* indication for the user about the type of the clbk */
	ABR_HTTP_HANDLE				downloadHandle;
	void *						userdata;
	void *						context;
	MS_STATUS					status;
	union
	{
	    HTTP_RESPONSE_RECEIVED_INFO response_received;
	    HTTP_TRANSFER_COMPLETED_INFO transfer_completed;
	    HTTP_OBJECT_DATA_FREED object_data_freed;
	    HTTP_DATA_RECEIVED_INFO data_received; /* the data to return to ABRlib */
	}u;
    };

    enum ABR_DOWNLOADER_EVENT_TYPE
    {
	E_ABR_DOWNLOADER_EVENT_INVALID = 0,
	E_ABR_DOWNLOADER_EVENT_IP_STREAMING_SERVICE_FAILURE,
	E_ABR_DOWNLOADER_EVENT_LAST,
    };
    /* info to be sent to the item in the callback function */
    struct ABR_DOWNLOADER_EVENT_INFO
    {
	ABR_DOWNLOADER_EVENT_TYPE	tag;   /* indication for the user about the type of the clbk */
	void			   *userdata;
	MS_STATUS			status;
    };

    enum ABR_HTTP_CALL_REQUEST_TYPE
    {
	ABR_HTTP_CALL_REQUEST_TYPE_INVALID,
	ABR_HTTP_CALL_REQUEST_TYPE_RESPONSE_RECEIVED,/*async callback */
	ABR_HTTP_CALL_REQUEST_TYPE_TRANSFER_COMPLETED, /*async callback */
	ABR_HTTP_CALL_REQUEST_TYPE_DATA_RECEIVED, /*async callback */
	ABR_HTTP_CALL_REQUEST_TYPE_OBJECT_DATA_FREED, /*async callback */
	ABR_HTTP_CALL_REQUEST_TYPE_LAST
    };

    struct ABR_HTTP_CALL_REQUEST
    {
	ABR_HTTP_CALL_REQUEST_TYPE	type;
	ABR_SESSION                 abr_session;
	XBOOL			is_notification_needed;
	XBOOL                       is_part_of_job;
	MS_STATUS                   ms_status;
	ABR_HTTP_HANDLE			handle;
	ABR_HTTP_REQUEST_CONTEXT	context;
	union
	{
	    OBJECT_TYPE type;
	    HTTP_RESPONSE_RECEIVED_INFO  http_response_received_info;
	    HTTP_TRANSFER_COMPLETED_INFO http_transfer_competed_info;
	    HTTP_DATA_RECEIVED_INFO      http_data_received_info;
	    HTTP_OBJECT_DATA_FREED  http_object_data_freed;
	}u;
    };
	
#ifdef ALTERNATE_AUDIO_SUPPORT
    struct MS_ABR_ALTERNATE_STREAM_INFO
    {
        ABR_STREAM_DETAIL *p_alt_stream_info;
        XULONG num_components;
    };
#endif

    enum NFY_ABR_REQUEST_TYPE
    {
	/* requests related to the Buffering FSM */
	NFY_ABR_TYPE_ASYNC_CREATE_HTTP_SESSION,
	NFY_ABR_TYPE_ASYNC_ISSUE_HTTP_REQUEST,
	NFY_ABR_TYPE_ASYNC_FREE_OBJECT_DATA,
	NFY_ABR_TYPE_ASYNC_CANCEL_HTTP_TRANSFER,
	NFY_ABR_TYPE_ASYNC_UPDATE_DATA_RECEIVED,
	NFY_ABR_RESPONSE_RECEIVED_DONE,
#ifdef ALTERNATE_AUDIO_SUPPORT
	NFY_ABR_RESPONSE_TS_READY,
#endif
	/* requests related to the Pumping FSM */
	NFY_ABR_TYPE_DATA_DELIVERY,
	NFY_ABR_TYPE_RENDER_DATA,
	NFY_ABR_STREAMING_READY,
	NFY_ABR_DELIVERY_MODE_CHANGED,
	NFY_ABR_START_CHUNK, /* ABR reports on a start of new chunk injection */
	NFY_ABR_START_OF_CONTENT, /* ABR reports on a start of content injection for this session */
	NFY_ABR_END_OF_CONTENT,  /* notification from ABR-lib for EOF. expected in VOD (not in live ofcourse) */
	NFY_ABR_END_CHUNK,       /* ABR reports and of chunk injection */
	NFY_ABR_STATUS_CATCHER,  /* ABR reports any update from its side */
	NFY_ABR_START_OF_ASSET,  /* ABR notification on start of asset download */
	NFY_ABR_UPDATE_ASSET_INFO,
	NFY_ABR_CHUNK_LOSS,      /* ABR lib reported chunk loss */
	NFY_ABR_FIRST_CHUNK_IS_LOSS, /* event from ABRlib that the first chunk is loss after tunning or SetPosition */
	NFY_ABR_GET_PTS,          /* ABR request the PTS value at the video decoder in order to calculate the buffer duration */
	NFY_ABR_POSITION_EXPIRED,       /* ABR notification to report that the current position is expiered and not exist in t5he CDN any more (can happen after long pause) */
	NFY_ABR_SUB_CHANNELS_LIST,      /* msg from an ABR-lib thread to the event manager includes the sub channele (bitrates) list */
	NFY_ABR_REFRESH_SUB_CHANNELS_LIST, /* msg from abrlib about refreshing the channel list */
	NFY_ABR_REFRESH_STREAMS,        /* msg from an ABR-lib thread to the event manager including the available stream component in non TS case */
	NFY_ABR_DIAGNOSTIC_EVENT,       /* once in a second ABR is notifying MS qith some diagnostic data to be raised to the high level */

	/*internal notifications from the ABR worker thread that operation is done */
	NFY_ABR_CREATE_SESSION_DONE,
	NFY_ABR_SET_URI_DONE,
	NFY_ABR_START_SESSION_DONE,
	NFY_ABR_SET_SPEED_DONE,
	NFY_ABR_SET_POSITION_DONE,
	NFY_ABR_GET_POSITION_DONE,
	NFY_ABR_STOP_SESSION_DONE,
	NFY_ABR_PRE_PROCESS_CHUNK,
	NFY_ABR_STOP_ASYNC_DONE,
	NFY_ABR_DESTROY_SESSION_DONE
    };

    struct NFY_ABR_REQUEST
    {
	NFY_ABR_REQUEST_TYPE	type;
	XBOOL                   is_part_of_job;
	ABR_DOWNLOAD_SESSION_TYPE session_type;
	union
	{
	    ABR_DELIVERY_DATA		 abr_delivery_data;
	    ABR_RENDER_DATA          abr_render_data;	 
	    int		                 abr_status_catcher_code;
	    unsigned long					maximum_memory_pool_size;
	    ABR_ISSUE_HTTP_REQUEST_INFO	issue_http_request_info;
	    ABR_HTTP_TRANSFER_PIECE         *p_abr_transfer_piece_to_free;
	    ABR_FREE_OBJECT_DATA_INFO	free_object_data_info;
	    unsigned int					target_amount;	   
	    char                            *p_pointer_file_buffer_to_free; /* pointyer file buffer to free */
	    int                              download_timeout;
	    MS_CHUNK_INFO                    ms_chunk_info;
	    ABR_DELIVERY_MODE_INFO           abr_delivery_mode;
	    ABR_SESSION                      abr_session;
	    ABRSRC_SPEED_NFY_FUNC            speed_done_cb;
	    ABR_POSITION_INFO                abr_position_info;
	    ABR_FEEDBACK_DETAIL              abr_diagnostic_info;
	    ABR_SUB_CHANNELS_INFO            sub_channels;	 
	    ABR_PRE_PROCESS_INFO             abr_pre_process_info;
	    ABR_PREPROCESS_DONE_INFO abr_preprocess_done_info;
	    MS_ABR_ASSET_INFO                asset_info;
	    MS_ABR_NON_TS_INFO               non_ts_info;
	}u;
    };


/* next enum used for ABR-lib interface in using a worker thread */
    enum ABR_CALL_REQUEST_TYPE
    {
	ABR_CALL_REQUEST_TYPE_INVALID,
	ABR_CALL_REQUEST_TYPE_CREATE_SESSION,
	ABR_CALL_REQUEST_TYPE_START_SESSION,
	ABR_CALL_REQUEST_TYPE_SET_URI,
	ABR_CALL_REQUEST_TYPE_SET_SPEED,
	ABR_CALL_REQUEST_TYPE_SET_POSITION,
	ABR_CALL_REQUEST_TYPE_GET_POSITION,
	ABR_CALL_REQUEST_TYPE_UNDERFLOW_NOTIFICATION,
	ABR_CALL_REQUEST_TYPE_STOP,
	ABR_CALL_REQUEST_TYPE_DESTROY_SESSION,
	ABR_CALL_REQUEST_TYPE_TRIGGER_STREAM_REFRESH,
	ABR_CALL_REQUEST_TYPE_NOTIFY_PREPROCESS_DONE,
	ABR_CALL_REQUEST_TYPE_DESTROY_SESSION_AFTER_ASYNC_STOP,
	ABR_CALL_REQUEST_TYPE_TRIGGER_SUBCHANNELS_REFRESH,
	ABR_CALL_REQUEST_TYPE_LAST
    };

    struct ABR_CALL_REQUEST
    {
	ABR_CALL_REQUEST_TYPE	type;
	ABR_SESSION                 abr_session;
	XBOOL	is_notification_needed;
	XBOOL                       is_part_of_job;
	MS_STATUS                   ms_status;
	union
	{
	    ABR_SESSION_INFO	abr_sesion_info;
	    ABR_TUNING_INFO         abr_tuning_info;
	    ABR_SPEED_INFO          abr_speed_info;
	    ABR_POSITION_INFO       abr_position_info;
	    ABR_PREPROCESS_DONE_INFO abr_preprocess_done_info;
	    ABR_STOP_INFO           abr_stop_info ;
	}u;
    };
 
    struct DECRYPTION_RESTRICTIONS
    {
	unsigned int		alignment;
	unsigned int		quantum;
	unsigned int		min_chunk_size;
	unsigned int		max_chunk_size;
	XBOOL               is_polarity_needed;
    };
	
    struct DECRYPT_CHUNK_INFO
    {
	unsigned char* p_buffer_source;
	unsigned long  data_length;
	char*          initializationVector;
	int            initializationVectorLength;
    int            section_info_flag;      
    };   

#ifdef __cplusplus

    class ABRSRC_ASYNC_FILTER : public MS_FILTER, public MS_SRC_PUSH
    {
    public:	
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
	virtual void AttachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type,
				  _in_ void                 *p_other);
	virtual void DetachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type);
	virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);

	virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);

	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachDest(_in_ ITEM         *p_item,
				_in_ MS_DEST_PUSH *p_dest);

	void AttachVideoDest(MS_DEST_PUSH *p_dest_filter);

	void AttachAudioDest(MS_DEST_PUSH *p_dest_filter);

	void AttachSubtitlesDest(MS_DEST_PUSH *p_dest_filter);

	virtual void DetachDest(_in_ ITEM        *p_item);

	virtual MS_FILTER *SrcPushCast2Filter();

	virtual void Command(_in_ MS_DEST_PUSH *p_caller,
			     _in_ const SRC_CMD      *p_command);
	virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
			       _in_out_  SRC_PUSH_QUERY     *p_query);
	virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				  _in_ XULONG       num_bytes);
	virtual void DataWasRead(
	    _in_ MS_DEST_PUSH		*p_caller,
	    _in_ MS_STATUS		 ms_status,
	    _in_ const SRC_PUSH_DATA_WAS_READ_INFO	*p_info);

	virtual void EmptyBuffersDone(
	    _in_ MS_DEST_PUSH   *p_caller,
	    _in_ MS_STATUS       ms_status);

	/*<<<<<<<<<<<<<<<<<<<<<<<< additional methods >>>>>>>>>>>>>>>>>*/
	static MS_STATUS Init(void);

	static void Term(void);

	static MS_STATUS DeclareMemory(int num_instances);

	ABRSRC_ASYNC_FILTER(_in_ ITEM  *p_item);

	~ABRSRC_ASYNC_FILTER();

	void SetABRStreamingMode(MS_ABR_STREAMING_MODE abr_streaming_mode);

	void UpdateNonTsComponentSelection(uint8_t	abr_components_bitmask,
					   XULONG   video_stream_id,
					   XULONG   audio_stream_id,
					   XULONG   subtitles_stream_id,
					   ABRSRC_UPDATE_NON_TS_COMPONENTS_DONE_CB update_selection_cb);

	void UpdateBitrate(uint32_t      bitrate);	 

	void SetSpeed(int			speed,
		      ABRSRC_SPEED_NFY_FUNC speed_nfy_func);

	void SetPosition(XI64			new_pos,
			 MS_REF_POINT		ref_point,
			 ABRSRC_POSITION_NFY_FUNC	position_nfy_func);

	void GetPosition(ABRSRC_POSITION_NFY_FUNC position_nfy_func);

	void GetPosition(ABRSRC_POSITION_NFY_FUNC position_nfy_func, MS_REF_POINT ref_point);

	void GetAssetDuration(XULONG *p_abr_asset_duration);

	MS_ABR_ASSET_TYPE ConvertAbrAssetTypeToMsABRAssetType(ABR_ASSET_TYPE abr_asset_type);

	int ConvertMsAbrStopModeToAbrStopMode(int  ms_abr_stop_mode);

	void AbrStopSessionDone();

	void NotifySetPositionDone();

	void* GetAbrSession();	

	void SwitchToEventManager(void    *p_user_data,
					 const NFY_ABR_REQUEST  *p_req);

	void TakeAbrBufferingSemaphore(void);

	void TakeAbrPumpingSemaphore(void);	

	void TakeAbrPTSCallbackSemaphore(void);

	void PrepareDrm(XBOOL is_do, DRM_CLIENT::DRM_IDENTIFIER license_identifier);

	static void DrmCallback(void           *p_user_data,
				DRM_CLIENT::MS_DRM_STATUS   status,
				DRM_CLIENT::OPERATION_INFO  op_info,
				int streamId);

	static void HandleAbrAdjustBuffers(uint32_t        job_id,
					   JOB_OPERATION   operation,
					   void           *p_user_data);

	static void ExitCheckTimeoutCallback(TIMER_EVENT  event,
                                    void         *p_timer_owner);

	static void ABRStopAsynchronousDone(ABR_SESSION abr_session);
	void TakeAbrCancelSemaphore(void);

	void TakeAbrRefreshStreamSemaphore(void);

	void TakeAbrRenderDataSemaphore(void);

	static  XBOOL      m_IsPumpingSemTaken;

	static  XBOOL      m_IsBufferingSemTaken;

	static XBOOL	  m_IsCancellingSemTaken;

	static XBOOL	  m_IsRenderingSemTaken;

	/* required alignment when writing to the disk */
	XULONG        m_required_destination_alignment;

	DRM_CLIENT			 *m_p_drm_client;	

	DRM_CLIENT            *m_p_drm_hardening_client;

	DECRYPTION_RESTRICTIONS	 m_decryption_restrictions;
	
	/* indicate if ts required checks are neededd (188 packet size) */
	XBOOL        m_is_ts_quantum_required;
	XBOOL 	     m_is_drm_client_config_requested;
	XBOOL 	     m_is_drm_client_unconfig_requested;

	int  m_current_speed;	

	TIMER m_stop_called_timer;
	/* this is an aligned by disk dest requirement of the pointer for the pointer file buffer */
	char   *m_p_aligned_manifest_buffer[MAX_ASYNC_DOWNLOAD_SESSION];

	char   *m_p_aligned_subtitle_buffer;

	unsigned int m_opened_session_count ;

	typedef struct _ABR_DOWNLOADER_ENTRY{
	    ABR_DOWNLOADER		*abr_downloader;
	    void                *p_abr_downloader_inplace;
	    ABR_DOWNLOAD_SESSION_TYPE	session_type;
	    ABR_HTTP_HANDLE	downloadHandle;
	    XBOOL				isAvailable;
	    char                *p_media_buffer;
	    XULONG              media_buffer_length;
		bool                is_request_active;
	    /*DeviceInstance			 m_device_instance;  device instance is required if diffrent memory source use for buffering*/
	}ABR_DOWNLOADER_ENTRY;

	ABR_DOWNLOADER_ENTRY *m_abr_downloaded_entries;/*video,audio,subtitle*/	

	XBOOL IsABRDownloaderInstanceAvailable(ABR_DOWNLOAD_SESSION_TYPE session_type);

	ABR_HTTP_HANDLE GetHTTPDownloadHandle(ABR_DOWNLOAD_SESSION_TYPE session_type);

	ABR_DOWNLOAD_SESSION_TYPE GetABRDownloadSessionType( MemoryPoolType memory_pool_type);

	ABR_DOWNLOAD_SESSION_TYPE GetABRDownloadSessionType( ABR_HTTP_HANDLE handle);
#ifdef ALTERNATE_AUDIO_SUPPORT
	XBOOL 	    m_is_drm_client_audio_config_requested;
	DRM_CLIENT *m_p_drm_client_audio ;

	typedef void (*ABRSRC_UPDATE_REFRESH_STREAM)(_in_  ITEM      *p_this,
							    _in_  MS_STATUS  ms_status);
	void AbrGetAltAudioInfo(_out_ MS_ALTERNATE_AUDIO_INFO *abr_alt_audio_info);
	void AbrTriggerStreamRefreshAudio(_in_ uint32_t stream_id);
	void AbrTriggerStreamResetAudio(void);
	uint16_t GetAlternateAudioPid(XULONG stream_id);	
	void AbrTriggerHandleRefeshStream(_in_ uint32_t audio_pid,ABRSRC_UPDATE_REFRESH_STREAM refresh_notification_cb);
	void IsAlternateaudio( uint32_t pid, XBOOL *is_alt_audio,uint32_t  *stream_id );
	
#endif
    protected:	
	/* BUFFER FSM states */
	 enum PUMP_FSM_STATE
	 {
		 E_PUMP_FSM_STATE_INVALID,
		 E_PUMP_FSM_STATE_IDLE,
		 E_PUMP_FSM_STATE_UNDERFLOW_IDLE,
		 E_PUMP_FSM_STATE_WAIT_DATA_WAS_READ,
		 E_PUMP_FSM_STATE_UNDERFLOW_WAIT_DATA_WAS_READ,
		 E_PUMP_FSM_STATE_WAIT_SET_POSITION,
		 E_PUMP_FSM_STATE_WAIT_SET_POSITION_AND_DATA_WAS_READ,
		 E_PUMP_FSM_STATE_SET_SPEED_TRANSITION,
		 E_PUMP_FSM_STATE_STEPPING_IFRAME,
		 E_PUMP_FSM_STATE_LAST
	 };

	/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>*/
	/*<<<<<<<<<<<<<<<<<<<<<<<< private members: >>>>>>>>>>>>>>>>>*/
	/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>*/

	MS_DEST_PUSH	*m_p_attached_dest;
	MS_DEST_PUSH	*m_p_video_dest;
	MS_DEST_PUSH	*m_p_audio_dest;
	MS_DEST_PUSH	*m_p_subtitles_dest;

	ITEM	*m_p_item;
	char                m_url[ABR_MS_MAX_HTTP_URL_LEN + 1];	
	PUMP_FSM_STATE	m_pump_fsm_state;
	PMT_FSM_STATE       m_pmt_fsm_state;

	ABR_SESSION m_abr_session;
	XULONG      m_push_threshold;

	/* for the pointer file we don't want to use the chunk input buffe as it's not alligned to 188 */
	char   *m_p_subtitle_data_buffer;

#ifdef ALTERNATE_AUDIO_SUPPORT
	MS_ALTERNATE_AUDIO_INFO m_alt_audio_info;
	char  *m_audio_ts_buffer;
	XULONG m_audio_ts_buffer_length;

#ifdef DUMP_AUDIO_TS_DATA
	int audio_file_fd_for_ts;
	int audio_file_fd_for_es;
#endif
#endif

#ifdef DUMP_I_FRAME_DATA_DELIVERY
	int iframedump_file_fd_for_delivery;
#endif

#ifdef DUMP_I_FRAME_DATA_FLM
	int iframedump_file_fd_for_flm;
#endif

	MS_ABR_STREAMING_MODE  m_ms_abr_streaming_mode;

	/* non-TS ABR streaming related members */
	BUFFER_MGR           m_buffer;
	char				*m_p_smooth_streaming_buffer;
	XULONG				 m_video_stream_id;
	XULONG				 m_audio_stream_id;
	XULONG				 m_subtitles_stream_id;
	XBOOL				 m_was_non_ts_components_event_raised;
	MS_USER_CONTENT_COMPONENTS			 m_non_ts_components;
	ABRSRC_UPDATE_NON_TS_COMPONENTS_DONE_CB	 m_update_non_ts_components_done_cb;
	uint8_t				 m_abr_components_bitmask;
	XBOOL				 m_rendering_started;
	XBOOL					 m_decoders_requested_to_start_if_full;
	USER_CONTENT_DECODER_STARTER		 m_decoder_starter;
	uint32_t    m_bitrate;
	XBOOL       m_is_bitrate_limitation_valid;
	XBOOL       m_was_non_ts_sub_channels_list_received;

	TIMER       m_set_position_delay_start_timer;  /* used in SetPosition to delay the data delivery until the CW is ready */
    XBOOL       m_cancel_in_progress_during_seek; 
 

	/* indicates if MS involved in the buffering. normally it's, there are some cases like smooth streaming playback that is not */
	XBOOL       m_is_buffering_enabled;
	/* flag indicates if the current downloaded object is a pointer file or a data */
	XBOOL		m_is_downloading_pointer_file;
	XBOOL       m_is_chunk_loss_reported;
	XBOOL       m_is_streaming_ready;
	XBOOL       m_abr_data_delivery_stopped;

	/* will be set when notification from ABR-lib for EOF arrived.
	   if DEST_FINISH_CONSUMING_DATA cmd got when this flag is set we'll raise the EOF flag.
	   will be unset in case of jump backward or revrs trick mode */
	XBOOL                                m_is_edge_of_content;
	XBOOL                                m_is_end_of_file;
	XBOOL                                m_is_tracking_underflow;
	XBOOL                                m_destroying_session;
	XBOOL                                m_abr_session_started;
	XBOOL                                m_abr_session_created; 
	XBOOL                                m_is_in_tune_time;

	XBOOL                                m_should_release_cancel_sem; 

	EMPTY_BUFFERS_REASON                 m_empty_buffers_reason;
	int                                  m_empty_buffres_destinations_bitmask;
	ABR_POSITION_INFO                    m_position_info;
	XBOOL                                m_in_set_position_anable_injection;
	XBOOL                                m_is_pending_set_position_req;
	XBOOL                                m_is_pending_set_speed_req;
	XBOOL                                m_is_waiting_cw_after_set_position;
	XBOOL                                m_is_initial_set_speed_pending;
	ABR_SPEED_INFO                       m_speed_info;

	MS_NON_TS_RESOLUTION_BITRATE         m_sub_channels_info;

#ifdef ENABLE_ABR_USE_STREAM_FLAGS
	DEST_PUSH_READ_NEEDED_INFO 	         m_read_needed_info;
#endif
	MS_STATUS                            m_latest_missed_chunk_status;
	MS_STATUS	 m_latest_pointer_file_aquision_status;
	/* pts retrieved from the drivers to be apssed to the ABR lib
	   for buffer duration calc, in case of pacing is disabled, or to calculate the pacing rate if pacing is active */
	XI64		 m_pts;

	/* number of bytes for which read needed was called and for which data was read was not called. */
	XULONG  m_bytes_waiting_data_was_read;
	XI64	m_packets_number_counter;
	XI64    m_segmented_download_offset_in_file;
	
	DRM_CLIENT::DRM_IDENTIFIER	 m_drm_license_identifier;
	DECRYPT_CHUNK_INFO		 m_decrypt_chunk_info[MAX_DRM_VGC_CLIENT_INSTANCE];
	DeviceInstance			 m_device_instance;
	char                     *m_cmd_original_buffer; /* Since the module might change the buffer
								address, we need to keep the original one
								so it could be freed */
	/**
	 *A structure containing the initialisation vector, polarity & chunk flags
	 */
	ABR_PREPROCESS_INFO m_abr_preprocess_info[MAX_DRM_VGC_CLIENT_INSTANCE];
	/* needed to copy the IV from ABR to be passed to VGDRM */
	char        m_iv_buf[MAX_DRM_VGC_CLIENT_INSTANCE][16];

	XBOOL m_should_use_abr_pts;

#ifndef ABR_INTERNAL_DRM_HANDLING
	char		m_drm_metadata_strings[MAX_DRM_METADATA_ENTRIES * MAX_SIZE_DRM_METADATA_ENTRY];   /* Buffer Holding the DRM metadata*/
	int 		m_drm_meta_str_length_array[MAX_DRM_METADATA_ENTRIES]; /*Length of each DRM metadata string   */
	char		*m_ptr_array_drm_strings[MAX_DRM_METADATA_ENTRIES]; /*Ptr Array holds the pointer to the  DRM metadata string strings */
        char m_key_uri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE];
        size_t m_key_uri_length;
#endif

	char                         *m_cmd_buffer;
	XULONG                       m_cmd_buffer_size;
	XBOOL                         m_should_flush_cmd_before_dma;

	/* size of the current chunk retrived from the network */
	XULONG		 m_current_downloaded_chunk_size;

	/* the initial position to ask ABRlib to play from in case we got the SetPositioin request before the ABrlib version was created */
	MS_REF_POINT                        m_initial_position_ref_point;
	XLONG                               m_initial_position;

	/* holds the asset information provided by ABR library*/
	MS_ABR_ASSET_INFO                      m_asset_info;

	/* the address the returned from malloc for the segmented download buffer, used for freeing */
	char*                                m_p_not_aligned_download_buffer;

#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS 

        /* Refer to boolean m_restamping_active to know if incoming data through handledata call 
           should be parsed and then restamped or not. */
        bool m_pid_restamping_active;

        dmx_info m_present_demux_config;

        pmt_info m_parsed_pmt;

/* Array of size 2: one for audio and one for video; remapping entries may be independently active. */
        remapped_pid m_ts_remap_info[REMAP_PID_TYPE_LAST]; 
#endif /* MS_RESTAMP_PID_IN_TS_FOR_HLS */

	
    private: 
	typedef enum _PUMP_FSM_EVENT
	{
	    E_PUMP_FSM_EVENT_INVALID,
	    E_PUMP_FSM_EVENT_ABR_DATA_DELIVERY, /* request from ABRlib to deliver data (can be any kind of data e.g. TS, ES...) */
	    E_PUMP_FSM_EVENT_RENDER_DATA, /* event from ABR lib to control the decoders (start/stop/step)*/
	    E_PUMP_FSM_EVENT_DATA_WAS_READ, /* received a src push data was read command */
	    E_PUMP_FSM_EVENT_UNDERFLOW, /* raised in case of getting DEST_FINISH_CONSUMING_DATA from our dest*/
	    E_PUMP_FSM_EVENT_SET_POSITION,
	    E_PUMP_FSM_EVENT_SET_SPEED,
	    E_PUMP_FSM_EVENT_SET_SPEED_DONE,
	    E_PUMP_FSM_EVENT_ABR_STARTED,
	    E_PUMP_FSM_EVENT_ABR_STOPPED,
	    E_PUMP_FSM_EVENT_FRAME_DECODED,
	    E_PUMP_FSM_EVENT_LAST
	}PUMP_FSM_EVENT;	

	typedef struct _PUMP_FSM_DATA
	{
	    MS_STATUS	ms_status;
	    union
	    {
		const SRC_PUSH_DATA_WAS_READ_INFO   *p_data_was_read_info;
		ABR_DELIVERY_DATA                   *p_abr_delivery_data;
		ABR_RENDER_DATA                     *p_abr_render_data;
	    } u;
	}PUMP_FSM_DATA;

/*****************************************************************************\
  \Private methods
\*****************************************************************************/

	static ABR_CALLBACKS	 AbrCallbacks;
	/* Semaphrs to hold ABR in buffering and pumping until ou async actions are done */

	static void		*m_HoldAbrBufferingSem;
	static void		*m_HoldAbrPumpingSem;
	static void     *m_HoldAbrPTSCallbackSem;
	static void     *m_HoldAbrCancellingSem;
	static void     *m_HoldAbrRefreshStreamSem;
	static void     *m_HoldAbrRenderDataSem;

	/* buffer for smooth streaming to be passed  to ABRlib to download the data into */
	static XULONG                  SmoothStreamingBufferSize;
	static XULONG                  SmoothStreamingDownloadBufferSize;
	static XULONG	               MaxIframesToInjectInHLSTrickModes;
	
	static XULONG                  MinHorizontalResInHLS;
	static XULONG                  MaxHorizontalResInHLS;
	static XULONG                  MinVerticalResInHLS;
	static XULONG                  MaxVerticalResInHLS;
	static XLONG                   AbrAfterChangeTuneTime;
	static XULONG				   MaxAsyncNetworkReaderObject;
	void CreateHttpAsyncSession(ABR_CREATE_SESSION_INFO abr_create_session_info);
	MS_STATUS AllocateDownloaderEntries();
	MS_STATUS PrepareManifestBuffer(int index);
	MS_STATUS PrepareSubtitleDataBuffer();
	static void ABRDownloaderNfyInfoCallback(ABR_DOWNLOADER_NFY_INFO *p_info);
	static void ABRDownloaderRaiseEventCallback(ABR_DOWNLOADER_EVENT_INFO *p_info);
	void SendCommandToAbrHTTP(ABR_HTTP_CALL_REQUEST *p_abr_http_command);
	static void ABRHTTPThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data);	
#ifdef ALTERNATE_AUDIO_SUPPORT
	static void TSPacketizationThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data);
	void  HandleMakeESToTSEvent(ABR_DELIVERY_DATA		 *abr_delivery_data);
#endif
	void RaiseStreamComponentsItemEventIfNeeded();

	/* Pumping FSM functions */
	void PumpingFsmSetState(_in_ PUMP_FSM_STATE    new_state);

	void PumpingFsm(_in_ PUMP_FSM_EVENT      event,
			_in_ PUMP_FSM_DATA      *p_data);

	void HandlePumpEventDataDelivery(_in_ ABR_DELIVERY_DATA *p_abr_delivery_data);

	void HandlePumpEventDataWasRead (_in_ MS_STATUS                              ms_status,
					 _in_ const SRC_PUSH_DATA_WAS_READ_INFO     *p_info);

	void HandlePumpEventRenderData(_in_ const ABR_RENDER_DATA  *p_abr_render_data);

	void HandlePumpEventFrameDecoded();
	XBOOL IsInjectionDone(_in_ const SRC_PUSH_DATA_WAS_READ_INFO   *p_info);

	void HandleGetPTSRequest(void);

	void HandlePumpEventUnderflow(void);

	void HandlePumpEventSetPosition(void);

	void HandlePumpEventSetSpeed(void);

	void StartSpeedTransition();

	void HandlePumpEventSetSpeedDone();

	void HandlePumpEventAbrStarted(void);

	void HandlePumpEventAbrStopped(void);

	/* ABR callback functions */
#ifdef ENABLE_ABR_USE_STREAM_FLAGS
	static void ABRDataCallback(ABR_SESSION         abr_session,
                                    const char* const   data,
                                    const unsigned long data_length,
                                    const unsigned int  stream_flags);
#ifdef ALTERNATE_AUDIO_SUPPORT
	static void ABRHandleALLPesCallback(ABR_SESSION abr_session,
				 const ABR_PES *const p_pes,const unsigned int	stream_flags);
#endif
#else
	static void ABRDataCallback(ABR_SESSION         abr_session,
                                    const char* const   p_data,
                                    const unsigned long data_length);
#endif /* ENABLE_ABR_USE_STREAM_FLAGS */

	static void ABRHandlePesCallback(ABR_SESSION	abr_session,
					 const ABR_PES *const p_pes);	

	static void ABRRenderDataCallback(ABR_SESSION session,
					  const ABR_RENDER_TYPE render_type);

	static void ABRStartOfContentCallback(ABR_SESSION      abr_session);

	static void ABREndOfContentCallback(ABR_SESSION      abr_session);

	static void ABRStartChunkCallback(ABR_SESSION		abr_session,
					  const ABR_CHUNK_INFO       *chunk_info);

	static void ABRStreamingReadyCallback(ABR_SESSION		 abr_session,
					      const ABR_CHUNK_INFO  *chunk_info,
					      int			 folowing_buffer_flush,
					      int	 following_ecm_change);

	static void ABRDeliveryModeChamgeCompletedCallback(ABR_SESSION abr_session,
							   const enum ABR_DELIVERY_MODE oldDeliveryMode,
							   const enum ABR_DELIVERY_MODE newDeliveryMode);

	static void ABRHandleDelayStartCallback(ABR_SESSION		abr_session,
						const ABR_CHUNK_INFO       *chunk_info);

	static void ABRChunkLossOnFirstChunkCallback(ABR_SESSION abr_session);

	static void ABREndChunkCallback(ABR_SESSION		abr_session);

	static void ABRStatusCatcherCallback(ABR_SESSION	abr_session,
					     ABR_STATUS     abr_status_catcher_code);

	static void ABRAssetDetailCallback(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo);

	static void ABRStartOfAssetDownloadCallback(ABR_SESSION session,
						    const ABR_ASSET_INFO *assetInfo);

	static ABR_PERSIST_FULL_MANIFEST_RETURNS ABRPersistFullManifestCallback(ABR_SESSION abr_session,
										const char* p_data,
										const int data_length,
										const char *manifestUrl);

	static ABR_PERSIST_FULL_SEGMENT_RETURNS ABRPersistFullSegmentCallback(ABR_SESSION abr_session,
									      const unsigned char *p_data,
									      const unsigned long data_length,
									      const ABR_CHUNK_INFO *p_chunkInfo,
									      ABR_SEGMENT_INFO *p_segmentInfo,
									      ABR_DOWNLOAD_PROGRESS *p_downloadProgress);

	static RETRIEVAL_ERROR_ACTION ABRPointerFileRetrivalError(ABR_SESSION abr_session,
								  ABR_STATUS abrStatus);

	static RETRIEVAL_ERROR_ACTION ABRContentRetrivalError(ABR_SESSION abr_session,
								  ABR_STATUS abrStatus);

	static  ABR_PTS_90_KHZ ABRGetPTSCallBack(ABR_SESSION abr_session);

	static void ABRRefreshSubChannelsCallback(ABR_SESSION abr_session,
						  ABR_SUBCHANNEL_DETAIL *subchannels,
						  int num_of_subchans,
						  XULONG chunk_duration_milli);

	static void ABRRefreshStreamCallback(ABR_SESSION abr_session,
					     ABR_STREAM_DETAIL *p_streams,
					     const int noOfStreams);

	static void ABRHandleReviewBufferExpiringCallback(ABR_SESSION	abr_session,
							  XULONG		expiring_in_milli);

	static void ABRExposeStatusCallback(ABR_SESSION abr_session,
					    const ABR_FEEDBACK_DETAIL *p_abr_diagnostic);

	static int ABRPreProcessChunk(ABR_SESSION abr_session,
				      const ABR_PREPROCESS_INFO *const preProcessInfo,
				      const unsigned char *const sourceData,
				      unsigned char *const intermediateBuffer,
				      unsigned char *const destinationBuffer,
				      const unsigned long dataLength,
				      ABR_PREPROCESS_RESULT *const result);

#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
	static void ABRHandleKeyUriChange(ABR_SESSION abr_session,  const char *const uri);
#endif 

	void NotifyAbrThatChunkWasProcessed(unsigned int chunk_size,MS_STATUS ms_status,int streamId);

	static void AbrLogger(const char *file,
			      const int   line,
			      const int   logLevel,
			      const char *logEntry);

	/* ABR event handlers */
	void  HandleStartChunkABREvent(MS_CHUNK_INFO    *p_ms_chunk_info);

	void  HandleStreamingReadyABREvent(MS_CHUNK_INFO    *p_ms_chunk_info);

	void  HandleChunkInfo(MS_CHUNK_INFO  *p_ms_chunk_info);

	void  HandleDeliveryModeChangedABREvent(const ABR_DELIVERY_MODE_INFO *p_abr_delivery_mode_info);

	void  HandleFirstChunkIsLossABREvent();

	void  HandleStartOfContentABREvent(void);

	void  HandleEndOfContentABREvent(void);

	void  HandleEndChunkABREvent(void);

	void  HandleStatusCatcherABREvent(_in_ int   abr_status_catcher_code);

	void HandleChunklossABREvent(void);

	void HandleRefreshSubChannelsList(ABR_SUB_CHANNELS_INFO *p_sub_channels_info);

	void HandleRefreshStreamAbrEvent(ABR_STREAM_DETAIL	*p_stream_details,
					 XULONG		 num_components);

	void HandlePositionExpiredABREvent();

	MS_STATUS RaisePatPmtToClient(_in_ char	*p_pat,
				      _in_ int                      pat_length,
				      _in_ char			*p_pmt,
				      _in_ int                      pmt_length,
				      _in_ const XI64	        *p_pat_start_packet64,
				      _in_ const XI64			*p_pmt_start_packet64);

	MS_STATUS RaiseEcmsToClient(_in_ unsigned char    **p_ecms,
				_in_ const XULONG      *p_ecm_lengths,
				_in_ XULONG		ecm_count,
				_in_ XI64	        *p_ecm_start_packet);

	static void HandlePrepareBufferJob(uint32_t	 job_id,
					   JOB_OPERATION	 operation,
					   void	*p_job_owner);
	/* job handlers */
	static void HandleSetInitialPendingSpeedJob(uint32_t	 job_id,
						    JOB_OPERATION	 operation,
						    void	*p_job_owner);

	static void HandleOpenABRSessionJob(uint32_t	 job_id,
					    JOB_OPERATION	 operation,
					    void	*p_job_owner);


	static void HandleSetAbrUriJob(uint32_t	 job_id,
				       JOB_OPERATION	 operation,
				       void	*p_job_owner);

	static void HandleStartABRSessionJob(uint32_t	 job_id,
					     JOB_OPERATION	 operation,
					     void	*p_job_owner);

	static void HandleSetPacketSizeJob(uint32_t        job_id,
					   JOB_OPERATION   operation,
					   void           *p_job_owner);

	static void HandleAllocateCMDBufferJob(uint32_t        job_id,
					       JOB_OPERATION   operation,
					       void           *p_job_owner);

	static void HandleUpdateInitialFileOffsetJob(uint32_t        job_id,
						     JOB_OPERATION   operation,
						     void           *p_user_data);

	/* other private functions */
	void ReleaseAbrBufferingSemaphoreIfNeeded(void);

	void ReleaseAbrPumpingSemaphoreIfNeeded(void);	

	void ReleaseAbrPTSCallbackSemaphore(void);

	void ReleaseAbrCancelSemaphoreIfNeeded(void);

	void ReleaseAbrRefreshStreamSemaphore(void);

	void ReleaseAbrRenderDataSemaphoreIfNeeded(void);

	void PushData(_in_ ABR_DELIVERY_DATA *p_abr_delivery_data);

	void PushTSData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data);

	void PushEsPlayBackData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data);

	void PushEsDownloadData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data);

	void StepIframe();

	void SendSetSpeedCommand(XBOOL is_send_cmd_to_destination, XBOOL is_send_cmd_to_abrlib,
				 XBOOL is_part_of_job = XFALSE);

	void SendSetSpeedFilterCommand(int speed);

	void SendEmptyBuffersRequest(int destination_bitmask);

	XBOOL IsEOFCondition();

	void RaiseSignalLockedEvent(void);

	void RaiseSignalUnlockedEvent(void);

	XBOOL IsUnderflowCondition(void);

	void StopAbr(XBOOL is_part_of_job,
		     XBOOL is_notification_needed,
		     XBOOL keep_track_underflow,
		     int ms_abr_stop_mode);

	void  StartAbr(XBOOL is_part_of_job,
		       XBOOL is_notification_needed);

	void SendCommandToAbr(ABR_CALL_REQUEST *p_abr_command);


	SPEED_TRANSITION_TYPE SetSpeedTransitionType(int old_speed, int new_speed);

	static void EventManagerCallbackDispatcher(EVENTMGR_NFY_DATA data);

	static void ABRThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data);

	static  void FilterGetPositionCallback(_in_ void                    *p_user_data,
					       _in_ XBOOL	         has_advanced,
					       _in_ FILTER_GET_POSITION_DATA pos_data,
					       _in_ MS_STATUS	         ms_status);

	static void DownloadDoneCallback(MS_STATUS ms_status, void* p_user_data);

	static  void InternalSetPositionDelayStartTimerCallback(_in_ TIMER_EVENT  event,
								_in_ void         *p_timer_owner);

	MS_COMPONENT_TYPE		AbrStreamType2MsStreamType(ABR_STREAM_TYPE abr_stream_type);
	MS_COMPONENT_ENCODING_TYPE	FourCC2MsEncodingType(const char *p_fourcc);
	MS_COMPONENT_ENCODING_TYPE AudioTag2MsStreamType(XULONG audio_tag);
	void StartDecoderIfBufferIsFull();
	int PrepareDecoderStarterParams(DW_START_PARAMS *decoder_starter_input_params);

	static MS_STATUS LoadConfiguration(void);

	void HandlePreProcessChunk(
	    unsigned char* p_buffer_source,
	    unsigned long  data_length,
	    char           polarity,
	    char*          initializationVector,
	    int            initializationVectorLength,
	    int            sectionInfoFlag,
	    int 	   streamId
	    );

#ifndef ABR_INTERNAL_DRM_HANDLING
	void HandleLicenseInfoByType(
	    unsigned char* p_buffer_source,
	    unsigned long  data_length,
	    char         **p_drm_metadata_string_array,
	    int           *p_length_arry,
	    int            drm_metadata_string_count,
	    char*          initializationVector,
	    int            initializationVectorLength,
	    int            sectionInfoFlag,
        char*          p_key_uri,
        int            key_uri_len, 
	    int 	   streamId);
#endif

	DRM_CLIENT::DRM_CHUNK_POLARITY	ConvertAbrPolarityToDrmPolarity(char polarity);

	uint32_t ConvertAbrSectionFlagToDrmSectionFlag(int sectionInfoFlag);

	void HandleStopAsynchronousDone();

	/* Printing functions */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	static const char *AbrSrcPumpStateToString(_in_ PUMP_FSM_STATE pump_fsm_state);
	static const char *AbrSrcPumpFsmEventToString(_in_ PUMP_FSM_EVENT pump_fsm_event);
	static const char *AbrStreamingMode2String(_in_ MS_ABR_STREAMING_MODE abr_streaming_mode);
	static const char *SpeedTransitionTypeToString(_in_ SPEED_TRANSITION_TYPE transition_type);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
	static const char *AbrCallToString(_in_ ABR_CALL_REQUEST_TYPE  abr_command_type);
	static const char *AbrHTTPCallToString(_in_ ABR_HTTP_CALL_REQUEST_TYPE	abr_command_type);
	static const char *AbrDownloaderNfyInfoTagToString(_in_ ABR_DOWNLOADER_NFY_INFO_TYPE	tag);

    };
};

#endif
#endif /* ABRSRC_ASYNC_H */
