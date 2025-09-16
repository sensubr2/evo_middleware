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
 * @{FY_ABR_STOP_SESSION_DONE
 */
/**
 * 
 * @file   abr_src.hpp
 * @author Amiel Fisher
 * @date   Thu Feb 17 12:08:30 2011
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/abr_src.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef ABRSRC_H
#define ABRSRC_H

/* allocated memory for the pointer file buffer (can be very big [~200KB] because of the binary pointer file for VOD)*/
/* we add additional 8k for alignment purposes */
#define POINTER_FILE_MAX_SIZE (208*1024)

/* we're not expecting more than 5 ECMs in a chunk, 
   so allocate place for 10 to be on the safe side
   needed for ecms buffer allocation */
#define MAX_ECMS_EXPECTED_IN_CHUNK 5

/* define the maximum PAT and PMT buffer sizes we expect to handle */
#define PAT_PMT_BUFFER_MAX_SIZE (3*188)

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
#include "item.hpp"
#ifdef __cplusplus
extern "C" {
#endif
#include "ms_port.h"
#include "ms_system_defs.h" 
#include "HttpContentDownload.h"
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

enum MS_ABR_STREAMING_MODE
{
    MS_ABR_STREAMING_MODE_INVALID,
    MS_ABR_STREAMING_MODE_NDS_ABR,
    MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK,
    MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD,
    MS_ABR_STREAMING_MODE_LAST
};

/* BUFFER FSM states */
enum BUFFER_FSM_STATE
{
    E_BUFFER_FSM_STATE_INVALID,
    E_BUFFER_FSM_STATE_WAIT_READ, 
    E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE,
    E_BUFFER_FSM_STATE_WAIT_READ_DONE,
    E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD,
    E_BUFFER_FSM_STATE_WAIT_CONTINUE_DOWNLOAD_REQUEST,
    E_BUFFER_FSM_STATE_LAST
};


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

/* 
   in the beginning of the streaming there are 2 ABR callbacks (streamingReady and StartChunk)
   that reqiuere to raise tha same PMT,
   but we should raise it only once.
   In the rest of the streaming we should raise the PMT always when there is PMT update.
   So a small state machine helps heare.
*/
enum PMT_FSM_STATE
{
    E_PMT_STATE_INVALID,
    E_PMT_FSM_STATE_STREAMING_NOT_READY,
    E_PMT_FSM_STATE_SHOULD_NOT_RAISE,
    E_PMT_FSM_STATE_SHOULD_RAISE,
    E_PMT_FSM_STATE_LAST
};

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

enum DATA_DELIVERY_TYPE
{
    DATA_DELIVERY_TYPE_INVALID,
    DATA_DELIVERY_TYPE_TS_PLAYBACK,
    DATA_DELIVERY_TYPE_ES_PLAYBACK,
    DATA_DELIVERY_TYPE_ES_DOWNLOAD,
    DATA_DELIVERY_TYPE_LAST
};
    
/* data gets from the ABR lib every pump request */ 
struct ABR_DELIVERY_DATA
{
    char 		*p_data;
    XULONG 	 	 data_length;
    DATA_DELIVERY_TYPE 	 delivery_type;
    union
    {
        ABR_PERSIST_INFO persist_info ; 
	ABR_PES_INFO   	pes_info;
    }u;
};
    
    
/* data gets from the ABR lib every read request */
struct ABR_BUFFER_DATA
{
    char 	url[MS_MAX_HTTP_URL_LEN + 1];
    XBOOL       is_pointer_file;
    #ifdef ABR_BYTE_RANGE_SUPPORTED
    XBOOL is_byte_range_set;
    uint64_t byte_range_offset;
    uint64_t byte_range_length;
    #endif
};

struct ABR_RENDER_DATA
{
    ABR_RENDER_TYPE render_type;
};

/* this struct holds the actual buffers of the ABR_chunk_info rather than only pointers,
   as we don't want to loose data (e.g. ECMs)when switching between threads */ 
struct MS_CHUNK_INFO
{    
    unsigned char 	 pat_buff[PAT_PMT_BUFFER_MAX_SIZE];
    XULONG   	  	 pat_length;
    unsigned char 	 pmt_buff[PAT_PMT_BUFFER_MAX_SIZE];
    XULONG 	  	 pmt_length;
    unsigned char 	*ecms_pointers[MAX_ECMS_EXPECTED_IN_CHUNK];
    XULONG               ecm_lengths[MAX_ECMS_EXPECTED_IN_CHUNK];
    XULONG        	 ecm_count;
    unsigned char        is_psi_changed_flag;
    ABR_PTS_90_KHZ  	 first_chunk_PTS;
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
    ABR_CALLBACKS 	callbacks;
    ABR_LOGGER    	abr_logger;   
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
    XI64 				pos;
    MS_REF_POINT 			ref_point;
    ABRSRC_POSITION_NFY_FUNC    	position_nfy_cb;
    XI64                        	actual_position;
    XI64                        	actual_position_from_bof;
    enum ABR_SEEK_BOUNDARY_CLIPPING  	abr_seek_boundery_clipping;	/* ABR indication if seek clipped out the CDN window bouderies */
};

struct ABR_PREPROCESS_DONE_INFO
{
    unsigned int chunk_size;
};

typedef struct  _ABR_STOP_INFO
{
    int ms_abr_stop_mode; 
} ABR_STOP_INFO ; 

enum ABR_SPEED_COMMAND_TYPE
{
    ABR_SPEED_COMMAND_TYPE_INVALID,
    ABR_SPEED_COMMAND_TYPE_PAUSE,
    ABR_SPEED_COMMAND_TYPE_RESUME,
    ABR_SPEED_COMMAND_TYPE_TRICK_MODES,
    ABR_SPEED_COMMAND_TYPE_LAST
};

enum SPEED_TRANSITION_TYPE
{
    SPEED_TRANSITION_TYPE_INVALID,    
    SPEED_TRANSITION_TYPE_NO_CHANGE,
    SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL,
    SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE,
    SPEED_TRANSITION_TYPE_ANY_TO_TM,
    SPEED_TRANSITION_TYPE_TM_TO_NORMAL,
    SPEED_TRANSITION_TYPE_TM_TO_PAUSE,
    SPEED_TRANSITION_TYPE_LAST
};

struct ABR_SPEED_INFO
{
    ABR_SPEED_COMMAND_TYPE  	type;
    int  			speed;
    ABRSRC_SPEED_NFY_FUNC 	speed_cb_func;
    XBOOL                       is_held_abr_speed_command;
    SPEED_TRANSITION_TYPE       transition_type;
    
};

struct ABR_SUB_CHANNELS_INFO
{
    XULONG list[MAX_ABR_SUB_CHANNELS];
    char* name[MAX_ABR_SUB_CHANNELS];
    XULONG actual_num;	
    ABR_SUBCHANNEL_DETAIL *p_subchannels; 
};
struct ABR_PRE_PROCESS_INFO
{
    unsigned char	*p_buffer_source;
    unsigned long        data_length;
    char 		 polarity;
    char                 *p_iv_buf;
    int 		 iv_length;
    int 		 sectionInfoFlag;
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

struct ABR_CONTINUE_DOWNLOAD_INFO
{
    uint32_t timeout;
    XULONG size;
};

enum NFY_ABR_REQUEST_TYPE
{
    
    /* requests related to the Buffering FSM */
    NFY_ABR_TYPE_CREATE_HTTP_SESSION,
    NFY_ABR_TYPE_RETRIEVE_CHUNK,
    NFY_ABR_TYPE_CONTINUE_DOWNLOAD,
    NFY_ABR_TYPE_FREE_CHUNK,
    NFY_ABR_TYPE_FREE_POINTER_FILE,
    /* requests related to the Pumping FSM */
    NFY_ABR_TYPE_DATA_DELIVERY,
    NFY_ABR_TYPE_RENDER_DATA,
    NFY_ABR_STREAMING_READY,
    NFY_ABR_DELIVERY_MODE_CHANGED,
    NFY_ABR_DELAY_START,
    NFY_ABR_START_CHUNK, /* ABR reports on a start of new chunk injection */
    NFY_ABR_START_OF_CONTENT, /* ABR reports on a start of content injection for this session */
    NFY_ABR_END_OF_CONTENT,  /* notification from ABR-lib for EOF. expected in VOD (not in live ofcourse) */
    NFY_ABR_END_CHUNK,       /* ABR reports and of chunk injection */
    NFY_ABR_STATUS_CATCHER,  /* ABR reports any update from its side */
    NFY_ABR_UPDATE_ASSET_INFO,  /* ABR notification on asset information update */
    NFY_ABR_SET_TIMEOUT,
    NFY_ABR_CHUNK_LOSS,      /* ABR lib reported chunk loss */
    NFY_ABR_FIRST_CHUNK_IS_LOSS, /* event from ABRlib that the first chunk is loss after tunning or SetPosition */
    NFY_ABR_GET_PTS,          /* ABR request the PTS value at the video decoder in order to calculate the buffer duration */
    NFY_ABR_CANCEL_CHUNK_DOWNLOAD, /*ABR request to cancel a chunk download */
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
    NFY_ABR_REQUEST_TYPE 	type;
    XBOOL                       is_part_of_job;
    union
    {
	ABR_DELIVERY_DATA 		 abr_delivery_data;
	ABR_RENDER_DATA                  abr_render_data;
	ABR_BUFFER_DATA  		 abr_buffer_data;
	int             		 abr_status_catcher_code;
	ABR_CIRCULAR_BUFFER_ENTRY   	*p_abr_cyclic_buff_to_free;	/* buffer to free */
	char                            *p_pointer_file_buffer_to_free; /* pointer file buffer to free */
	int                              download_timeout;	
	MS_CHUNK_INFO                    ms_chunk_info; 
	ABR_DELIVERY_MODE_INFO           abr_delivery_mode;
	ABR_SESSION                      abr_session;
	ABRSRC_SPEED_NFY_FUNC            speed_done_cb;
	ABR_POSITION_INFO                abr_position_info;
	ABR_FEEDBACK_DETAIL              abr_diagnostic_info;
	ABR_SUB_CHANNELS_INFO            sub_channels;
	ABR_CONTINUE_DOWNLOAD_INFO       abr_continue_download;
	ABR_PRE_PROCESS_INFO             abr_pre_process_info;	
	ABR_PREPROCESS_DONE_INFO abr_preprocess_done_info;
	MS_ABR_NON_TS_INFO               non_ts_info;
	ABR_ASSET_INFO                   abr_asset_info;
    }u;
};

		       								 
/* next enum used for ABR-lib interface in using a worker thread */
enum ABR_CALL_REQUEST_TYPE
{
    ABR_CALL_REQUEST_TYPE_INVALID,
    ABR_CALL_REQUEST_TYPE_CREATE_SESSION,
    ABR_CALL_REQUEST_TYPE_START_SESSION,
    ABR_CALL_REQUEST_TYPE_SET_URI,
    ABR_CALL_REQUEST_TYPE_SET_SPPED,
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
    ABR_CALL_REQUEST_TYPE 	type;
    ABR_SESSION                 abr_session;
    XBOOL                    	is_notification_needed;
    XBOOL                       is_part_of_job;
    MS_STATUS                   ms_status;
    union
    {
	ABR_SESSION_INFO 	abr_sesion_info;
        ABR_TUNING_INFO         abr_tuning_info;
	ABR_SPEED_INFO          abr_speed_info;
	ABR_POSITION_INFO       abr_position_info;
	ABR_PREPROCESS_DONE_INFO abr_preprocess_done_info;
	ABR_STOP_INFO           abr_stop_info ; 
    }u;
};

struct POINTER_FILE_INFO
{
    char *p_buff;
    int   length;
};
struct DECRYPTION_RESTRICTIONS
{
    unsigned int 		alignment;
    unsigned int 		quantum;
    unsigned int 		min_chunk_size;
    unsigned int 		max_chunk_size;
    XBOOL                       is_polarity_needed;
};
struct DECRYPT_CHUNK_INFO
{
    unsigned char* p_buffer_source;
    unsigned long  data_length;
    char*          initializationVector;
    int            initializationVectorLength;
};

enum EMPTY_BUFFERS_REASON
{
    E_EMPTY_BUFFERS_REASON_INVALID,
    E_EMPTY_BUFFERS_REASON_SET_POSITION,
    E_EMPTY_BUFFERS_REASON_SPEED_TRANSITION,
    E_EMPTY_BUFFERS_REASON_BETWEEN_IFRAMES,
    E_EMPTY_BUFFERS_REASON_REBUFFERING_UNDERFLOW,
    E_EMPTY_BUFFERS_REASON_LAST
};

enum EMPTY_BUFFER_DEST
{
    E_EMPTY_BUFFER_DEST_NO_DEST = 0,
    E_EMPTY_BUFFER_DEST_ONLY_ONE_DEST = 1,
    E_EMPTY_BUFFER_DEST_VIDEO = 2,
    E_EMPTY_BUFFER_DEST_AUDIO = 4,
    E_EMPTY_BUFFER_DEST_SUBS = 8
};

#ifdef __cplusplus

class ABRSRC_FILTER : public MS_FILTER, public MS_SRC_PUSH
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
        _in_ MS_DEST_PUSH                		*p_caller,
        _in_ MS_STATUS                  		 ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

    virtual void EmptyBuffersDone(
        _in_ MS_DEST_PUSH   *p_caller,
        _in_ MS_STATUS       ms_status);
    
    /*<<<<<<<<<<<<<<<<<<<<<<<< additional methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);

    static void Term(void);

    static MS_STATUS DeclareMemory(int num_instances);

    ABRSRC_FILTER(_in_ ITEM            *p_item);
    
    ~ABRSRC_FILTER();

    void SetABRStreamingMode(MS_ABR_STREAMING_MODE abr_streaming_mode);
    
    void UpdateNonTsComponentSelection(uint8_t 	abr_components_bitmask,
                                       XULONG   video_stream_id,
                                       XULONG   audio_stream_id,
                                       XULONG   subtitles_stream_id,
                                       ABRSRC_UPDATE_NON_TS_COMPONENTS_DONE_CB update_selection_cb);

    void UpdateBitrate(uint32_t      bitrate); 

    void 	GetAbrDownloadStatus(ABR_DOWNLOAD_STATUS   *p_abr_download_status);
    
    void 	GetAbrReadCyclicBuffer(ABR_CIRCULAR_BUFFER_ENTRY *p_abr_read_cyclic_buffer);

    void    ClearAbrReadCyclicBuffer();

    void        GetPointerFileBuffer(char 	**p_p_pointer_file_buffer,
				     XULONG   	 *p_pointer_file_length);	
    
    void SetSpeed(int 			speed,
		  ABRSRC_SPEED_NFY_FUNC speed_nfy_func);

    void SetPosition(XI64 			new_pos,
		     MS_REF_POINT 		ref_point,
		     ABRSRC_POSITION_NFY_FUNC  	position_nfy_func);

    void GetPosition(ABRSRC_POSITION_NFY_FUNC position_nfy_func);

    void GetAssetDuration(XULONG *p_abr_asset_duration);	

    int ConvertMsAbrStopModeToAbrStopMode(int  ms_abr_stop_mode); 

    void AbrStopSessionDone();
    
    void NotifySetPositionDone();
    
    void CwReadyIndication();
    
    void*       GetAbrSession();    

    ABR_HEADER_PARSE_STATUS GetResponseHeader(const char *const responseHeader, const char **responseValue);

    void        SwitchToEventManager(void    *p_user_data,
				     const NFY_ABR_REQUEST  *p_req);  				     
    void CloseNetworkConnection(void);

    void TakeAbrBufferingSemaphore(void);
    
    void TakeAbrPumpingSemaphore(void);
    
    void TakeAbrFreeChunkSemaphore(void);

    void TakeAbrPTSCallbackSemaphore(void);

    void PrepareDrm(XBOOL is_do, DRM_CLIENT::DRM_IDENTIFIER license_identifier);

    static void DrmCallback(void           *p_user_data,
			    DRM_CLIENT::MS_DRM_STATUS   status,
			    DRM_CLIENT::OPERATION_INFO  op_info);

    static void HandleAbrAdjustBuffers(uint32_t        job_id,
				       JOB_OPERATION   operation,
				       void           *p_user_data);

    static void ABRStopAsynchronousDone(ABR_SESSION abr_session);
    void TakeAbrCancelSemaphore(void);

    void TakeAbrRefreshStreamSemaphore(void);

    void TakeAbrRenderDataSemaphore(void);

    void TakeAbrDiagnosticSemaphore(void);

    XBOOL                m_IsPumpingSemTaken;

    XBOOL                m_IsBufferingSemTaken;

    XBOOL 	         m_IsCancellingSemTaken;

    XULONG GetChunkSize();
    XULONG GetNumDownloadedBytes();

    void CopyChunkInfo(ABRSRC_FILTER *p_abrsrc,
                       const ABR_CHUNK_INFO *p_chunk_info, 
                       int following_buffer_flush,
                       int following_ecm_change,
                       NFY_ABR_REQUEST *p_req);

protected:

    /*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>*/    
    /*<<<<<<<<<<<<<<<<<<<<<<<< private members: >>>>>>>>>>>>>>>>>*/
    /*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>*/    
    
    MS_DEST_PUSH       	*m_p_attached_dest;
    MS_DEST_PUSH 	*m_p_video_dest;
    MS_DEST_PUSH 	*m_p_audio_dest;
    MS_DEST_PUSH 	*m_p_subtitles_dest;

    ITEM               	*m_p_item;    
    BUFFER_MGR           m_buffer;
    
    char                m_url[MS_MAX_HTTP_URL_LEN + 1];
    BUFFER_FSM_STATE    m_buffer_fsm_state;
    PUMP_FSM_STATE 	m_pump_fsm_state;
    PMT_FSM_STATE       m_pmt_fsm_state;
    
    ABR_SESSION m_abr_session;
    XULONG      m_push_threshold;        
    
    MS_ABR_STREAMING_MODE  m_ms_abr_streaming_mode;
    
    /* non-TS ABR streaming related members */
    char       					*m_p_smooth_streaming_buffer;
    XULONG      				 m_video_stream_id;
    XULONG      				 m_audio_stream_id;
    XULONG      				 m_subtitles_stream_id;
    XBOOL       				 m_was_non_ts_components_event_raised;
    MS_USER_CONTENT_COMPONENTS 			 m_non_ts_components;
    ABRSRC_UPDATE_NON_TS_COMPONENTS_DONE_CB 	 m_update_non_ts_components_done_cb;
    uint8_t     				 m_abr_components_bitmask;
    XBOOL       				 m_rendering_started;
    XBOOL 					 m_decoders_requested_to_start_if_full;
    USER_CONTENT_DECODER_STARTER 		 m_decoder_starter;
    uint32_t    m_bitrate;
    XBOOL       m_is_bitrate_limitation_valid;
    XBOOL       m_was_non_ts_sub_channels_list_received; 

    TIMER       m_set_position_delay_start_timer;  /* used in SetPosition to delay the data delivery until the CW is ready */
    
    XULONG                               m_download_timeout;
    /* status of the chunk downloading action to be returned to the ABR lib */
    ABR_DOWNLOAD_STATUS 		 m_abr_download_status;
    /* for the pointer file we don't want to use the chunk input buffe as it's not alligned to 188 */
    char                         	 *m_p_pointer_file_buffer;
    /* this is an aligned by disk dest requirement of the pointer for the pointer file buffer */
    char                                 *m_p_aligned_pointer_file_buffer; 

    /* indicates if MS involved in the buffering. normally it's, there are some cases like smooth streaming playback that is not */
    XBOOL                                m_is_buffering_enabled;
    /* flag indicates if the current downloaded object is a pointer file or a data */
    XBOOL               		 m_is_downloading_pointer_file;
    POINTER_FILE_INFO   		 m_pointer_file_info;
    XBOOL    				 m_is_first_ecm_in_session;

    XBOOL                                m_is_chunk_loss_reported;
    XBOOL                                m_is_streaming_ready;
    XBOOL                                m_abr_data_delivery_stopped;
    
    /* will be set when notification from ABR-lib for EOF arrived.
       if DEST_FINISH_CONSUMING_DATA cmd got when this flag is set we'll raise the EOF flag.
       will be unset in case of jump backward or revrs trick mode */
    XBOOL                                m_is_edge_of_content;
    XBOOL                                m_is_end_of_file;
    /* indicates if the stream is scrambled or not */
    XBOOL                                m_is_content_scrambled;

    XBOOL                                m_is_tracking_underflow;
    XBOOL                                m_destroying_session;
    XBOOL                                m_abr_session_started;
    XBOOL                                m_abr_session_created;
    XBOOL                                m_is_in_tune_time;
    /* flags that we canceled chunk due to not enough memory in the buffer to hold it */
    XBOOL                                m_cancel_chunk_not_enough_mem; 
    
    XBOOL                                m_should_release_cancel_sem;
    XBOOL                                m_is_an_active_set_opt;

    EMPTY_BUFFERS_REASON                 m_empty_buffers_reason;
    int                                  m_empty_buffres_destinations_bitmask;
    ABR_POSITION_INFO                    m_position_info;
    XBOOL                                m_in_set_position_anable_injection;
    XBOOL                                m_is_pending_set_position_req;
    XBOOL                                m_is_pending_set_speed_req;
    XBOOL                                m_is_waiting_cw_after_set_position;
    ABR_SPEED_INFO                       m_speed_info;
    MS_NON_TS_RESOLUTION_BITRATE         m_sub_channels_info;
    

    int                                  m_current_speed;
    MS_STATUS                            m_latest_missed_chunk_status;
    MS_STATUS                            m_latest_pointer_file_aquision_status;
    /* pts retrieved from the drivers to be apssed to the ABR lib 
       for buffer duration calc, in case of pacing is disabled, or to calculate the pacing rate if pacing is active */
    XI64                 	 	 m_pts;
    /* Buffer large enough to contain largest possible NETWORK_READER we will use */
    void				*m_p_network_reader_inplace;    
    /* Pointer to constructed NETWORK_READER */
    NET_LAYER              		*m_p_network_reader;
    NET_LAYER::NET_LAYER_STREAMING_TYPE             m_net_streaming_type; /* nedeed for setting HTTP priority in FLM */
    NET_CONTAINER<NET_LAYER::NETWORK_HEADER>   m_network_headers;
    NET_CONTAINER<NET_LAYER::NETWORK_CHUNK>   m_network_chunks;

    /* number of bytes for which read needed was called and for which data was read was not called. */
    XULONG 	m_bytes_waiting_data_was_read;
    XI64 	m_packets_number_counter;        
    XI64        m_segmented_download_offset_in_file; 

    XBOOL       m_cancel_chunk_not_in_quantum;

    DRM_CLIENT 			 *m_p_drm_client;    
    DRM_CLIENT::DRM_IDENTIFIER 	 m_drm_license_identifier;
    DECRYPTION_RESTRICTIONS 	 m_decryption_restrictions;
    DECRYPT_CHUNK_INFO 		 m_decrypt_chunk_info;
    DeviceInstance 	         m_device_instance;
    char                         *m_cmd_original_buffer; /* Since the module might change the buffer
							  address, we need to keep the original one
							 so it could be freed */
    /* needed to copy the IV from ABR to be passed to VGDRM */
    char        m_iv_buf[64];

    
    char                         *m_cmd_buffer;
    XULONG                       m_cmd_buffer_size;
    bool                         m_should_flush_cmd_before_dma;

    XULONG      m_current_download_interval_size;
    XULONG      m_total_downloaded_chunk_bytes;

    /* the cyclic buffer used to read data from the net */
    ABR_CIRCULAR_BUFFER_ENTRY    	 m_abr_cyclic_buff_to_read; 
    /* the cyclic buffer used report back the amount of data that was donwloaded until this point  */
    ABR_CIRCULAR_BUFFER_ENTRY    	 m_cyclic_buff_goes_to_abrlib; 
    /* size of the current chunk retrived from the network */
    XULONG               	 	 m_current_downloaded_chunk_size;     

    /* the initial position to ask ABRlib to play from in case we got the SetPositioin request before the ABrlib version was created */
    MS_REF_POINT                        m_initial_position_ref_point;
    XLONG                               m_initial_position;

    /* holds the asset duration retrieved from ABRlib (default should be set by MS to -1) */
    XLONG                               m_asset_duration;
    /* holds the asset type retrieved from ABRlib, e.g. ABR_ASSET_TYPE_GROWING_VOD */
    enum ABR_ASSET_TYPE                 m_asset_type;

    /* required alignment when writing to the disk */
    XULONG                               m_required_destination_alignment; 
    /* the address the returned from malloc for the segmented download buffer, used for freeing */ 
    char*                                m_p_not_aligned_download_buffer; 

    /* indicate if ts required checks are neededd (188 packet size) */
    XBOOL                                m_is_ts_quantum_required;

    /* Hold list of ABR_FEEDBACK_URIs provided to us by ABR */
    ABR_FEEDBACK_URI m_abr_feedback_uri_buffer[MAX_ABR_SUB_CHANNEL_ACTIVE_URIS];

    /* Hold the uri strings for the above array of ABR_FEEDBACK_URIs */
    char m_abr_feedback_uri_uris_buffer[MAX_ABR_SUB_CHANNEL_ACTIVE_URIS][MS_MAX_HTTP_URL_LEN_FUSION];

    /* Hold the subchannel names provided to us by ABR */
    char m_abr_sub_channels_name_buffer[MAX_ABR_SUB_CHANNELS][MS_MAX_ABR_SUBCHANNEL_NAME_LENGTH];

    XBOOL m_is_preprocessing_enabled;

#ifdef ABR_BYTE_RANGE_SUPPORTED
    /* Hold the byte range as X-Y string */
    char m_byte_range[MAX_HTTP_BYTE_RANGE_LENGTH];
#endif

#ifdef ENABLE_SMOOTH_STREAMING
    /* Hold the proxy URI for smooth streaming media connections */
    char m_hss_proxy_uri[MS_MAX_HTTP_URL_LEN_FUSION+1];
#endif

private:
    
    typedef enum _BUFFER_FSM_EVENT
    {
        E_BUFFER_FSM_EVENT_INVALID,
	E_BUFFER_FSM_EVENT_READ_CHUNK, /* request from the ABR to retrieve chunk form the network */
	E_BUFFER_FSM_EVENT_READ_DONE,
	E_BUFFER_FSM_EVENT_OPEN_DONE,
	E_BUFFER_FSM_EVENT_CLOSE_DONE,
	E_BUFFER_FSM_EVENT_FREE_CHUNK, /* request from the ABR to free a memory of a chunk in the buffer*/
	E_BUFFER_FSM_EVENT_FREE_POINTER_FILE, /* request from the ABR to free the memory of a pointer file buffer*/
	E_BUFFER_FSM_EVENT_CONTINUE_DOWNLOAD,
	E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED,
	E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT,
	E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE,
	E_BUFFER_FSM_EVENT_CANCEL_CHUNK,
	E_BUFFER_FSM_EVENT_LAST
    }BUFFER_FSM_EVENT;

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
            
    typedef struct _BUFFER_FSM_DATA
    {
        MS_STATUS 	ms_status;
        union
        {
	    XULONG         		 chunk_size;	/* length of the next chunk (parsed from the HTTP GET response */
	    XULONG         		 num_downloded_bytes;	/* actual bytes number rtetrieved from the network */  
	    ABR_CIRCULAR_BUFFER_ENTRY 	*p_abr_cyclic_buff_to_free;	/*  pointer to buffer cyclic to free as requested by the  ABR lib */
	    char	                *p_pointer_file_buffer_to_free; /* pointer buffer to free */
	    ABR_BUFFER_DATA           	*p_abr_buffer_data;         
	    XBOOL                        perform_internal_download_reatry; /*indivate if to perform internal chunk download in case of err from network */
	    ABR_CONTINUE_DOWNLOAD_INFO   abr_continue_download;
        } u;
    } BUFFER_FSM_DATA;
    
    typedef struct _PUMP_FSM_DATA
    {
        MS_STATUS 	ms_status;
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

    static ABR_CALLBACKS 	 AbrCallbacks;
    /* Semaphrs to hold ABR in buffering and pumping until ou async actions are done */

    void 		*m_HoldAbrBufferingSem;
    void 		*m_HoldAbrPumpingSem;
    void 		*m_HoldAbrFreeChunkSem;
    void                 *m_HoldAbrPTSCallbackSem;
    void                 *m_HoldAbrCancellingSem;
    void                 *m_HoldAbrRefreshStreamSem;    
    void                 *m_HoldAbrRenderDataSem;    
    void                 *m_HoldAbrDiagnosticSem;
    
    /* buffer for smooth streaming to be passed  to ABRlib to download the data into */
    static XULONG                  SmoothStreamingBufferSize;
    static XULONG                  SmoothStreamingDownloadBufferSize; 
    static XULONG                  AbrTargetTuningTime;
    static char                    AbrSessionDataPartitionName[MS_MAX_PARTITION_NAME_LENGTH];

    /* Buffering FSM functions */
    void BufferingFsmSetState(_in_ BUFFER_FSM_STATE    new_state);
    
    void BufferingFsm(_in_ BUFFER_FSM_EVENT      event,
		      _in_ BUFFER_FSM_DATA      *p_data);

    void CreateHttpSession();
    
    void HandleBufferEventReadChunk(_in_ const ABR_BUFFER_DATA *p_abr_buffer_data);

    void HandleBufferEventSetOptDone(void);

    void HandleBufferEventSendHttpHeadersDone(void);

    void HandleBufferEventRecvHttpHeadersDone(MS_STATUS ms_status,
					      XULONG chunk_size);

    void HandleBufferEventCancelChunk(void);

    void HandleContinueDownloadABREvent(const ABR_CONTINUE_DOWNLOAD_INFO  *p_ms_continue_download_info);    
    
    void HandleBufferEventReadDone(MS_STATUS  download_status,   
				   XULONG     num_downloded_bytes);
    
    void HandleBufferEventFreeChunk(const ABR_CIRCULAR_BUFFER_ENTRY *p_circular_buffer_entry);

    void HandleBufferEventFreePointerFile(char *p_pointer_file_buffer_to_free);
    
    void HandleBufferEventResetConnectionAndRetryDownload(XBOOL perform_internal_download_reatry);

    void HandleBufferEventNetworkConnectionClosed (MS_STATUS status);

    void HandleBufferEventNetworkConnectionOpened (MS_STATUS status);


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
    
    /* helper functions*/    
    void AlignUp(XULONG *p_aligned_number, 
		 XULONG number_to_align, 
		 XULONG alignment_unit); 
    void AlignDown(XULONG *p_aligned_number, 
		   XULONG number_to_align, 
		   XULONG alignment_unit); 


    /* ABR callback functions */
    static void ABRDataCallback(ABR_SESSION 		abr_session, 
				const char* const 	data,
				const unsigned long 	dataLength);
    
    static void ABRHandlePesCallback(ABR_SESSION 	abr_session, 
				     const ABR_PES *const p_pes);
    
    
    static void ABRRenderDataCallback(ABR_SESSION session,
                                      const ABR_RENDER_TYPE render_type);
    
    static void ABRStartOfContentCallback(ABR_SESSION      abr_session);
    
    static void ABREndOfContentCallback(ABR_SESSION      abr_session);

    static void ABRStartChunkCallback(ABR_SESSION 		abr_session,
				      const ABR_CHUNK_INFO       *chunk_info);

    static void ABRStreamingReadyCallback(ABR_SESSION 		 abr_session,
					  const ABR_CHUNK_INFO  *chunk_info,
					  int 			 folowing_buffer_flush,
					  int            	 following_ecm_change);    
    
    static void ABRDeliveryModeChamgeCompletedCallback(ABR_SESSION abr_session,
						       const enum ABR_DELIVERY_MODE oldDeliveryMode,
						       const enum ABR_DELIVERY_MODE newDeliveryMode);

    static void ABRHandleDelayStartCallback(ABR_SESSION 		abr_session,
					     const ABR_CHUNK_INFO       *chunk_info);    

    static void ABRChunkLossOnFirstChunkCallback(ABR_SESSION abr_session);
    
    static void ABREndChunkCallback(ABR_SESSION 		abr_session);
    
    static void ABRStatusCatcherCallback(ABR_SESSION 	abr_session,
					 ABR_STATUS     abr_status_catcher_code);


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

    static  ABR_PTS_90_KHZ ABRGetPTSCallBack(ABR_SESSION abr_session);

    static void ABRRefreshSubChannelsCallback(ABR_SESSION abr_session,
					      ABR_SUBCHANNEL_DETAIL *subchannels,
					      int num_of_subchans,
					      XULONG chunk_duration_milli);
    
    static void ABRRefreshStreamCallback(ABR_SESSION abr_session, 
					 ABR_STREAM_DETAIL *p_streams,
					 const int noOfStreams);
    
    static void ABRHandleReviewBufferExpiringCallback(ABR_SESSION   	abr_session,
						      XULONG 		expiring_in_milli);
    
    static void ABRExposeStatusCallback(ABR_SESSION abr_session,
					const ABR_FEEDBACK_DETAIL *p_abr_diagnostic);
    
    static int ABRPreProcessChunk(ABR_SESSION abr_session,
				  const ABR_PREPROCESS_INFO *const preProcessInfo, 
				  const unsigned char *const sourceData,
				  unsigned char *const intermediateBuffer,
				  unsigned char *const destinationBuffer,
				  const unsigned long dataLength, 
				  ABR_PREPROCESS_RESULT *const result);
    void NotifyAbrThatChunkWasProcessed(unsigned int chunk_size,MS_STATUS ms_status);

    static void AbrLogger(const char *file, 
			  const int   line, 
			  const int   logLevel, 
			  const char *logEntry);	
    
    /* ABR event handlers */
    void  HandleStartChunkABREvent(MS_CHUNK_INFO    *p_ms_chunk_info);
    
    void  HandleStreamingReadyABREvent(MS_CHUNK_INFO    *p_ms_chunk_info);
    
    void  HandleChunkInfo(MS_CHUNK_INFO  *p_ms_chunk_info);
    
    void  HandleDeliveryModeChangedABREvent(const ABR_DELIVERY_MODE_INFO *p_abr_delivery_mode_info);
    
    void  HandleDelayStartABREvent(MS_CHUNK_INFO    *p_ms_chunk_info);
    
    void  HandleFirstChunkIsLossABREvent();

    void  HandleStartOfContentABREvent(void);
    
    void  HandleEndOfContentABREvent(void);    

    void  HandleEndChunkABREvent(void);
    
    void  HandleStatusCatcherABREvent(_in_ int   abr_status_catcher_code);      

    void HandleChunklossABREvent(void);

    void HandleRefreshSubChannelsList(ABR_SUB_CHANNELS_INFO *p_sub_channels_info); 

    void HandleRefreshStreamAbrEvent(ABR_STREAM_DETAIL 	*p_stream_details,
				     XULONG  		 num_components);
    
    void HandlePositionExpiredABREvent();
    
    MS_STATUS RaisePatPmtToClient(_in_ char                   	*p_pat,
				   _in_ int                      pat_length,
				   _in_ char 			*p_pmt,
				   _in_ int                      pmt_length,
				   _in_ const XI64 	        *p_pat_start_packet64,
				   _in_ const XI64 			*p_pmt_start_packet64);
    
    MS_STATUS RaiseEcmsToClient(_in_ unsigned char    **p_ecms,
				_in_ const XULONG      *p_ecm_lengths,
				_in_ XULONG 		ecm_count,
				_in_ XI64 	        *p_ecm_start_packet);           

    /* job handlers */
    static void HandlePrepareBufferJob(uint32_t        	 job_id, 
				       JOB_OPERATION   	 operation,
				       void           	*p_job_owner);

    static void HandleOpenABRSessionJob(uint32_t        	 job_id, 
					JOB_OPERATION   	 operation,
					void           	*p_job_owner);

    
    static void HandleSetAbrUriJob(uint32_t        	 job_id, 
				   JOB_OPERATION   	 operation,
				   void           	*p_job_owner);
    
    static void HandleStartABRSessionJob(uint32_t        	 job_id, 
					 JOB_OPERATION   	 operation,
					 void           	*p_job_owner);
    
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
    
    void ReleaseAbrFreeChunkSemaphore(void);        

    void ReleaseAbrPTSCallbackSemaphore(void);
    
    void ReleaseAbrCancelSemaphoreIfNeeded(void);
    
    void ReleaseAbrRefreshStreamSemaphore(void);

    void ReleaseAbrRenderDataSemaphore(void);

    void ReleaseAbrDiagnosticSemaphore(void);

  
    void PerformCancelChunkCleanup(XBOOL is_release_buffer_sem_needed);

    void PushData(_in_ ABR_DELIVERY_DATA *p_abr_delivery_data);
    
    void PushTSData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data);
    
    void PushEsPlayBackData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data);

     void PushEsDownloadData(_in_ const ABR_DELIVERY_DATA *p_abr_delivery_data);     

    void StepIframe();
    
    void SendSetSpeedCommand(XBOOL is_send_cmd_to_destination,
			     XBOOL is_send_cmd_to_abrlib);
         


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

    void ContinueReadingNextChunkInterval();
    
    SPEED_TRANSITION_TYPE SetSpeedTransitionType(int old_speed, int new_speed);

    static void EventManagerCallbackDispatcher(EVENTMGR_NFY_DATA data);    

    static void ABRThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data);
    
    static void NetworkReaderCallback(NET_LAYER::NET_NFY_INFO *p_info);
    
    static  void FilterGetPositionCallback(_in_ void                    *p_user_data,
					   _in_ XBOOL     	         has_advanced,
					   _in_ FILTER_GET_POSITION_DATA pos_data,
					   _in_ MS_STATUS 	         ms_status);
        
    static void DownloadDoneCallback(MS_STATUS ms_status, void* p_user_data); 
    
    static  void InternalSetPositionDelayStartTimerCallback(_in_ TIMER_EVENT  event,
							    _in_ void         *p_timer_owner);
        
        
    MS_COMPONENT_TYPE 		AbrStreamType2MsStreamType(ABR_STREAM_TYPE abr_stream_type);
    MS_COMPONENT_ENCODING_TYPE 	FourCC2MsEncodingType(const char *p_fourcc);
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
	int            sectionInfoFlag);
    
    DRM_CLIENT::DRM_CHUNK_POLARITY 	ConvertAbrPolarityToDrmPolarity(char polarity);
    
    uint32_t  				ConvertAbrSectionFlagToDrmSectionFlag(int sectionInfoFlag);

    void HandleStopAsynchronousDone();
    
    static void CopyABRFeedbackURIList(ABR_FEEDBACK_URI *p_dst_uri_list, ABR_FEEDBACK_URI *p_src_uri_list, char *uri_buffer, const int max);

    /* Printing functions */   
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *AbrSrcBufferStateToString(_in_ BUFFER_FSM_STATE buffer_fsm_state);
    static const char *AbrSrcBufferFsmEventToString(_in_ BUFFER_FSM_EVENT buffer_fsm_event);    
    static const char *AbrSrcPumpStateToString(_in_ PUMP_FSM_STATE pump_fsm_state);
    static const char *AbrSrcPumpFsmEventToString(_in_ PUMP_FSM_EVENT pump_fsm_event);    
    static const char *AbrStreamingMode2String(_in_ MS_ABR_STREAMING_MODE abr_streaming_mode);
    static const char *SpeedTransitionTypeToString(_in_ SPEED_TRANSITION_TYPE transition_type);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
    static const char *AbrCallToString(_in_ ABR_CALL_REQUEST_TYPE  abr_command_type);	
	};
};

#endif

#endif /* ABRSRC_H */
