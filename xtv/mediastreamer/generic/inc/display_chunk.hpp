/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: header file for the display filter

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef _DISPLAY_HPP_
#define _DISPLAY_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "destpush.hpp"
#include "srcpush.hpp"
#include "item.hpp"
#include "timer.hpp"   /* for the TIMER object */
#include "transition_controller.hpp"
#include "event_mgr.hpp"


#ifdef __cplusplus
extern "C" {
#endif
#include "device_resolver.h"
#include "ms_utils.hpp"
#include "ms_port.h" /* for NDS_MAX_DEV_LENGTH */
#include "ms_types.h"
#include "cdi_server.h"
#ifdef __cplusplus
}
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/**
 * @brief The amount of data in the history should be enough to remember all
 * the bytes in the decoder rate buffers + all the bytes in the chunk input
 * buffer. Currently we push chunks of 2048 packets a time, 2048*188= ~380K
 * The max decoder rate buffer is estimated at 6MB, the chunk input buffer
 * can be about 2MB, so history is at least 25 chunks long (25*380KB = ~9MB)
 *
 * Note: enlarged to 40, as PTSs for the chunks might arrive much after viewed.
 * i.e. after chunk input buffer, after rate buffers, and after frame buffers..
 *
 * Later enlarged to 60 and then 100, as it was empirically proven that the
 * table was too small.
 */
#define MAX_RELEASE_HISTORY   (100)

/* Defines how many jobs the display filter should monitor.
   Today the filter has around 20 jobs, if jobs are added the define
   should have a larger value to make sure all jobs can be monitored
   in the m_jobs_status array */
#define DISPLAY_FILTER_MAX_JOBS 25


/* the states of the main state machine of the display with chunk */
enum DISPLAY_STATE
{
    E_DISPLAY_ST_INVALID,
    E_DISPLAY_ST_WAIT_READ_Q_EMPTY,
    E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q,
    E_DISPLAY_ST_Q_FULL,
    E_DISPLAY_ST_EMPTYING_Q,
    E_DISPLAY_ST_EMPTYING_RATE_BUFFERS,
    E_DISPLAY_ST_MAX_I_FRAMES_RELEASED,
    E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED,
    E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q,
    E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS,
    E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING,
    E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME,
    E_DISPLAY_ST_ERROR,
    E_DISPLAY_ST_LAST
};

/* the states of the stepping state machine */
enum DISPLAY_STEP_STATE
{
    E_DISPLAY_STEP_ST_INVALID,
    E_DISPLAY_STEP_ST_IDLE,
    E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME,
    E_DISPLAY_STEP_ST_STEPPING,
    E_DISPLAY_STEP_ST_SLEEPING,
    E_DISPLAY_STEP_ST_LAST
};

/* the states of the jitter buffer state machine */
enum DISPLAY_JITTER_STATE
{
    E_DISPLAY_JITTER_ST_INVALID,
    E_DISPLAY_JITTER_ST_IDLE,
    E_DISPLAY_JITTER_ST_INITIAL_BUFFERING,
    E_DISPLAY_JITTER_ST_DECODER_RUNNING,
    E_DISPLAY_JITTER_ST_LAST
};

/* Rate buffers monitor FSM */
enum DISPLAY_DECODER_MONITOR_STATE
{
    E_DISPLAY_DECODER_MONITOR_ST_INVALID,
    E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY,
    E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH,
    E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH,
    E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY,
    E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON,
    E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER,
    E_DISPLAY_DECODER_MONITOR_ST_LAST
};

struct RELEASE_INFO
{
    XI64    first_packet_number;
    XI64    last_packet_number;
    XI64    first_packet_time_stamp;
    XI64    last_packet_time_stamp;
    XI64    pts;
    XULONG  size;
    XULONG  garbage_bytes;
    XULONG  chunk_id;
    XBOOL   is_discontinuity;
    /* if set, means added to release history, but not released to demux,
       because we are flushing previous chunks */
    XBOOL   chunk_released;
    XCONNECTION release_xcon;  /* the xcon of the connection that "injected" this chunk */
};

struct SPEED_INFO
{
    XBOOL           		is_reverse_blocks;
    XBOOL           		is_key_frame;
    XLONG           		decoding_speed;
    XUSHORT         		step_interval;
};

/* struct to hold information for get position heuristic at smooth rewind  */
struct SMOOTH_REWIND_HEURISTIC_INFO
{
    XI64 	initial_stream_time;
    uint32_t 	initial_system_time;
    XBOOL 	found_stream_start_time; /* if true, found a value to set in initial_stream_time */
};


typedef void (*TRANSITION_JOB_COMPLETE)(void *p_user_data,
					MS_STATUS result);
/* acall back function for the set jitter function. returns status and the jitter that we set*/
typedef void (*CONFIGURE_JITTER_CALLBACK)(void 		*p_user_data,
					  MS_STATUS 	 result,
					  uint32_t 	 jitter_set);

/* CB prototype to be used for flush rate buffer client call */
typedef void (*FLUSH_RATE_BUFFERS_CB)(void 	*p_user_data,
				      MS_STATUS  result);

typedef struct _FLUSH_RATE_BUFFERS_CALLER_INFO
{
    FLUSH_RATE_BUFFERS_CB 	 callback;
    void 			*p_user_data;
} FLUSH_RATE_BUFFERS_CALLER_INFO;

namespace MSCPP
{

/* display filter object */
class DISPLAY_FILTER : public MS_FILTER, public MS_DEST_PUSH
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
    virtual void Command(_in_ CMD          *p_cmd) ;
    virtual void GetPosition(_in_ GET_POSITION_METHOD      	method,
			     _in_ FILTER_GET_POSITION_CALLBACK  callback,
			     _in_ void                          *p_user_data);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
	_in_ ITEM         *p_item,
	_in_ MS_SRC_PUSH  *p_src);

    virtual void DetachSource(
	_in_ ITEM         *p_item);

    virtual MS_FILTER *DestPushCast2Filter();

    virtual void Command(
	_in_ MS_SRC_PUSH  *p_caller,
	_in_ const DEST_CMD     *p_command);

    virtual void QueryProp(
	_in_ MS_SRC_PUSH       *p_caller,
	_in_ DEST_QUERY        *p_query);

    virtual void ReadNeeded(
	_in_ MS_SRC_PUSH                *p_caller,
	_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    virtual void EmptyBuffers(
	_in_ MS_SRC_PUSH   *p_caller);

    virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    DISPLAY_FILTER(_in_ ITEM            *p_item);
    ~DISPLAY_FILTER();
    MS_STATUS AdvanceSingleFrame();
    void ConfigureTpidMonitor(TRANSITION_JOB_COMPLETE callback, void* p_user_data);
    void SetItemRunningJobs(_in_ ITEM *p_item);
    void SetDisplayedXcon(_in_ XCONNECTION xcon);
    XBOOL IsEnhancedCapabilities(void);

    void SetVideoEncodingType(_in_ ITEM_VIDEO_ENCODING_TYPE video_encoding_type);
    void ConfigureComponents(_in_ XCONNECTION xcon,
			     _in_ uint32_t    video_pid,
			     _in_ uint32_t    audio_pid);
    void GetCaps(_in_ XBOOL    			*p_is_tpid_monitor_supported,
		 _in_ uint32_t 			*p_max_smooth_reverse_injection,
		 _in_ SMOOTH_REVERSE_OVERLAP 	*p_smooth_reverse_overlap_mode);
    void GetBufferParams(_in_ char **p_p_address,
			 _in_ uint32_t *p_size,
			 _out_ DeviceInstance *p_device_instance);

    void GetChunkInputName(_in_ char **p_chunk_input_name);

    void ConfigureClockSyncJitterWithoutESFilterReset(
        XCONNECTION                     connection,
        STREAMING_MODE                  streaming_mode,
        void*                           user_data,
        CONFIGURE_JITTER_CALLBACK       callback);


    void ConfigureClockSyncJitterWithESFilterReset(
	XCONNECTION 			connection,
	STREAMING_MODE  		streaming_mode,
	void*           		user_data,
	CONFIGURE_JITTER_CALLBACK 	callback);

    void GetDecodersFds(_out_ int           *p_video_decoder_fd,
			_out_ int           *p_audio_decoder_fd);

    void ShouldSetAudioEventsOn(XBOOL should_turn_events_on) ;

    void SetChunkInputBufferSize(XULONG buffer_size);

    void FlushRateBuffers(void                  *p_user_data,
			  FLUSH_RATE_BUFFERS_CB  cb_func);

    void GetPtsFromVideoDecoder(_in_ FILTER_GET_POSITION_CALLBACK   callback,
				_in_ void                           *p_user_data);

    void GetPtsFromClockSync(_in_ FILTER_GET_POSITION_CALLBACK   callback,
			     _in_ void                           *p_user_data);

    void SetPartOfLiveChain();

	void SendEofCmdToDestIfNeeded();

protected:
    XCONNECTION                 m_current_xcon;
    XCONNECTION                 m_displayed_xcon;
    XCONNECTION                 m_primary_xcon;
    ITEM                        *m_p_item_running_jobs;
    MS_SRC_PUSH                 *m_p_attached_src;
    MS_FILTER                   *m_p_attached_dest; /* Dest is attached in projects that need to read data from the DemuxOutputBuffer, e.g. Transcoding.
						       The dest attachment here is special - the dest does not receive data from its source-filter but only commands */
    DISPLAY_STATE               m_state;
    DISPLAY_STEP_STATE          m_step_state;
    DISPLAY_JITTER_STATE        m_jitter_state;

    /* callback to call when get position is done */
    FILTER_GET_POSITION_CALLBACK  	m_p_get_pos_callback;
    void                                *m_p_get_pos_user_data;
    /* callback to call when get pts is done */
    FILTER_GET_POSITION_CALLBACK  	m_p_get_pts_callback;
    void                                *m_p_get_pts_user_data;

    TRANSITION_JOB_COMPLETE  		m_configure_tpid_cb;
    CONFIGURE_JITTER_CALLBACK  		m_configure_clock_cb;
    void*                               m_configeure_tpid_p_user_data;
    void*                               m_configure_clock_user_data;
    DISPLAY_DECODER_MONITOR_STATE m_decoder_monitor_state;
    int                           m_video_decoder_registered_events;
    int                           m_audio_decoder_registered_events;

    XULONG                      m_demux_chunk_event_reg_handle;
    XULONG                      m_video_decoder_event_reg_handle;
    XULONG                      m_audio_decoder_event_reg_handle;

    XBOOL           		m_is_decoding; /* true if decoding started */
    XBOOL                       m_is_flushing_Q;
                                /* true between the FlushQ and the CDI callback*/
    XBOOL                       m_was_video_decoding_mode_set;

    SPEED_INFO                  m_current_speed; /* current speed */

    FLUSH_RATE_BUFFERS_CALLER_INFO m_flush_rate_buffer_caller_info;

    DEST_PUSH_READ_NEEDED_INFO  m_pending_read_needed_info;
    /*saves the last jitter that was set in the clovk sync  */
    uint32_t                    m_jitter_set_in_clocksync;
    /* flag to mark wheter we shall inject first reverse discontinuity before injecting smooth rewind content
       true between changing speed to smooth rewind until first data injection */
    XBOOL 	                m_should_inject_first_reverse_discontinuity;

    /* flag to mark whether we shall re-register to chunk input events.
       it is XFALSE after we called Unregister. Same for decoder events. */
    XBOOL                       m_register_demux_input_events;
    XBOOL                       m_register_video_decoder_events;
    XBOOL                       m_register_audio_decoder_events;

    /* initialization variables */
    char                    	m_demux_chunk_input_dev_name[NDS_MAX_DEV_LENGTH];
    char                    	m_video_decoder_dev_name[NDS_MAX_DEV_LENGTH];
    char                    	m_audio_decoder_dev_name[NDS_MAX_DEV_LENGTH];
    char                    	m_clock_sync_dev_name[NDS_MAX_DEV_LENGTH];

    /* cdi info */
    XBOOL                       m_is_video_enabled;
    XBOOL                       m_is_audio_enabled;
    int 			m_video_decoder_fd;
    int                         m_video_decoding_modes;
    int 			m_audio_decoder_fd;
    int 			m_chunk_input_fd;
    int 			m_clock_sync_fd;
    int                         m_clock_sync_features;
    uint32_t                    m_clock_sync_pcr_modes;
    uint32_t                    m_clock_sync_max_jitter;
    char			*m_p_buffer;
    uint32_t                    m_chunk_input_buffer_size;
    uint32_t                    m_max_chunks;
    uint32_t                    m_reserved_chunks_bitmask;
    int                         m_reserved_chunk_size;
    uint32_t                    m_max_pids_to_monitor;
    XBOOL                       m_is_tpid_monitor_supported;
    uint32_t                    m_max_smooth_reverse_injection;
    SMOOTH_REVERSE_OVERLAP      m_smooth_reverse_overlap_mode;
    uint32_t                    m_selected_tpid_monitor_pid;
    uint32_t                    m_video_pid;
    ITEM_VIDEO_ENCODING_TYPE    m_video_encoding_type;
    uint32_t                    m_audio_pid;
    uint32_t                    m_delayed_data_was_read_bytes ;
    XBOOL                       m_is_video_decoder_support_pts;
    XBOOL                       m_is_video_decoder_support_enhanced_modes;
    XBOOL                       m_is_video_decoder_support_enhanced_modes_initialized;
    /* release history */
    RELEASE_INFO            	m_release_history[MAX_RELEASE_HISTORY];
    int                     	m_next_release_index;
    uint32_t                    m_num_chunks_in_q;
    XULONG                      m_chunks_counter;
    XULONG                      m_last_completed_chunk_id;
    XULONG                      m_num_i_frames_released;
    /* chunk input required alignment and quantum size */
    XULONG                      m_chunk_input_required_alignment;

    int                         m_last_video_decoder_buffer_level;
    int                         m_last_audio_decoder_buffer_level;

    /* params for the step fsm */
    XBOOL                       m_is_first_i_frame;
    XULONG                      m_step_interval;
    XULONG                      m_steps_start_time;
    XULONG                      m_steps_counter;
    TIMER                       m_sleep_timer;
    TIMER                       m_frame_decoded_timeout_timer;
    TIMER                       m_missing_I_frame_starvation_timer;
    XULONG                      m_last_i_frame_id;
    XBOOL                       m_last_i_frame_was_dvb;


    /* params for jitter fsm */
    XBOOL                       m_enable_jitter_buffer;
    TIMER                       m_initial_buffering_timer;
    uint32_t                    m_initial_buffering_begin_time;
    uint32_t                    m_initial_buffering_time_left;
    XBOOL                       m_should_video_decoder_be_started;
    XBOOL                       m_should_audio_decoder_be_started;

    /*keeps track on whether last chunk injected to chunk input.
      this is required for transcoding project where we would like to send command to the
      'next' filter that decoder consumed all data. however, the decoder event might arrive
       at the begining of play as we didn't manage to send data on time. this is a case we would
       like to ignore. we can ignore it by monitoring the flag and only when EOF was sent as a chunk we
       take the 'no_frame_to_preset' event. */

    bool                        m_is_edge_of_file_injected ;

	/* in transcoding project - when the playback reaches EOF, MS logic is to try to read the file repeatedly. Which means that this filter will receive src_reached_eof cmd repeatedly. However, this cmd should be passed to the destination filters only the first time it is received. This flag is set when this filter send the EOF cmd to the dest filters and reset when this filter injects some data to the chunkinput device - i.e. if there was a seek to a different position and the transcoding was restarted */
	bool                        m_was_EOF_sent_to_dest;

    /* signals that the display filter will be instructed by a command when to render I frames, so trick FSM will behave in a "slave" way */
    bool                        m_is_slave_iframe_mode;
    bool                        m_is_injection_done_in_slave_mode;

    /* additional timers */
    TIMER                       m_decoder_monitor_timer; /* timer which is used
							for periodically
							checking the buffer
							level when the
							monitor is on */
    TIMER                       m_monitor_level_timer; /* timer which is used
							for periodically
							checking the buffer
							level when the
							monitor is on */
    XLONG                       m_last_rate_buffers_level; /* record the last
							    level of the
							    rate buffers */
    uint32_t                    m_step_monitor_id;

    uint32_t                    m_last_cancelled_step_monitor_id;

    SMOOTH_REWIND_HEURISTIC_INFO 	m_smooth_rewind_heuristic_info;	/* info for get position heuristic at smooth rewind*/
    XBOOL 				m_audio_event_registration_required_by_connection;  /* sometimes according to connection type, no need to register
																		even when config file allows. */
    XBOOL           			m_audio_registration_required_by_connection;
    /* this member holds the size of the chunkinput buffer size we need to set
     it is initialized in the ctor and can be changed by an external API*/
    XULONG                              m_buffer_size_to_set;

    /* this flag indicates if display chunk is part of a live chain,
     which requires specific behavior in handling the decoders*/
    XBOOL m_is_in_live_chain;

    /* jobs status - since the filter is shared it should only do the job
       on the first time it is called - afterwards it just return OK and raise the reference count.
       Similary for undo - it should only decrease the reference count and undo the job when the counter
       reaches zero */
    JOB_STATUS m_jobs_status[DISPLAY_FILTER_MAX_JOBS];

    XBOOL          m_is_get_device_instance_supported;
    DeviceInstance m_device_instance;

    static void HandleJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);

private:
    /* Events of the display when working demux chunk */
    typedef enum _DISPLAY_READ_EVENT_TYPE
    {
        E_DISPLAY_READ_EV_INVALID,
        E_DISPLAY_READ_EV_READ,
        E_DISPLAY_READ_EV_ADD_CHUNK_FAILED,
        E_DISPLAY_READ_EV_COMPLETED,
        E_DISPLAY_READ_EV_CANCEL_READ,
        E_DISPLAY_READ_EV_Q_EMPTY,
        E_DISPLAY_READ_EV_EMPTY_BUFFERS_COMMAND,
        E_DISPLAY_READ_EV_EMPTY_BUFFERS_DONE,
        E_DISPLAY_READ_EV_SET_SPEED_COMMAND,
        E_DISPLAY_READ_EV_STEP_COMPLETED,
        E_DISPLAY_READ_EV_LAST
    } DISPLAY_READ_EVENT_TYPE;

    typedef struct _DISPLAY_READ_EVENT
    {
        DISPLAY_READ_EVENT_TYPE 	type;
        MS_STATUS               	status;
        union
        {
            const DEST_PUSH_READ_NEEDED_INFO 	*p_read_needed_info;
    	XULONG                           	last_completed_chunk_id;
            const DEST_CMD_SET_SPEED_DATA    	*p_set_speed_command;
        } u;
    } DISPLAY_READ_EVENT;

    /* Events of the stepping fsm */
    typedef enum _DISPLAY_STEP_EVENT_TYPE
    {
        E_DISPLAY_STEP_EV_INVALID,
        E_DISPLAY_STEP_EV_START,
        E_DISPLAY_STEP_EV_RESET,
        E_DISPLAY_STEP_EV_STOP,
        E_DISPLAY_STEP_EV_I_FRAME_RELEASED,
        E_DISPLAY_STEP_EV_FRAME_DECODED,
        E_DISPLAY_STEP_EV_FRAME_DECODED_TIMEOUT,
        E_DISPLAY_STEP_EV_SLEEP_DONE,
        E_DISPLAY_STEP_EV_MISSING_I_FRAME_TIMER_TICK,
        E_DISPLAY_STEP_EV_LAST
    } DISPLAY_STEP_EVENT_TYPE;

    typedef struct _STEP_START_DATA
    {
        XULONG step_interval;
    } STEP_START_DATA;

    typedef struct _DISPLAY_STEP_EVENT
    {
        DISPLAY_STEP_EVENT_TYPE type;
        union
        {
	    STEP_START_DATA            step_start_data;
        } u;
    } DISPLAY_STEP_EVENT;

    typedef struct _START_DECODER_DATA
    {
        XBOOL is_video;
        XBOOL is_audio;
    } START_DECODER_DATA;

    typedef struct _STOP_DECODER_DATA
    {
        XBOOL is_video;
        XBOOL ignore_video_failure;
        XBOOL is_audio;
        XBOOL ignore_audio_failure;
    } STOP_DECODER_DATA;

    typedef struct _EMPTY_BUFFERS_DATA
    {
        XBOOL                 empty_video_rate_buffer;
        XBOOL                 empty_audio_rate_buffer;
        CDI_SERVER_NFY_FUNC   p_func;
    } EMPTY_BUFFERS_DATA;

    /* Events of the jitter fsm */
    typedef enum _DISPLAY_JITTER_EVENT_TYPE
    {
        E_DISPLAY_JITTER_EV_INVALID,
        E_DISPLAY_JITTER_EV_START_DECODER,
        E_DISPLAY_JITTER_EV_STOP_DECODER,
        E_DISPLAY_JITTER_EV_TIMER_EXPIRED,
        E_DISPLAY_JITTER_EV_EMPTY_BUFFERS,
        E_DISPLAY_JITTER_EV_LAST
    } DISPLAY_JITTER_EVENT_TYPE;

    typedef struct _DISPLAY_JITTER_EVENT
    {
        DISPLAY_JITTER_EVENT_TYPE type;
        union
        {
	    START_DECODER_DATA 	start_decoder_data;
	    STOP_DECODER_DATA 	stop_decoder_data;
	    EMPTY_BUFFERS_DATA      empty_buffers_data;
        } u;
    } DISPLAY_JITTER_EVENT;

    typedef struct _MONITOR_LEVEL_QUERIED_DATA
    {
        XLONG level;
    } MONITOR_LEVEL_QUERIED_DATA;

    /* Events of the monitoring decoders fsm */
    typedef enum _DISPLAY_DECODER_MONITOR_EVENT_TYPE
    {
        E_DISPLAY_DECODER_MONITOR_EV_INVALID,
        E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STARTED,
        E_DISPLAY_DECODER_MONITOR_EV_CHUNKS_RELEASED,
        E_DISPLAY_DECODER_MONITOR_EV_Q_EMPTIED,
        E_DISPLAY_DECODER_MONITOR_EV_EVENT_ARRIVED,
        E_DISPLAY_DECODER_MONITOR_EV_TIMER_TICKED,
        E_DISPLAY_DECODER_MONITOR_EV_QUREY_LEVEL_TIMER_TICKED,
        E_DISPLAY_DECODER_MONITOR_EV_LEVEL_QUERIED,
        E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STOPPED,
        E_DISPLAY_DECODER_MONITOR_EV_LAST
    } DISPLAY_DECODER_MONITOR_EVENT_TYPE;

    typedef struct _DISPLAY_DECODER_MONITOR_EVENT
    {
        DISPLAY_DECODER_MONITOR_EVENT_TYPE type;
        union
        {
	    MONITOR_LEVEL_QUERIED_DATA  level_queried_data;
        } u;
    } DISPLAY_DECODER_MONITOR_EVENT;

    typedef struct _CHUNK_RELEASE_INFO
    {
        char              *start_address;
        XULONG            num_bytes;
        XULONG            garbage_bytes;
        MS_PACKET_NUMBER  first_packet_number;
        MS_PACKET_NUMBER  last_packet_number;
        XI64              first_packet_time_stamp;
        XI64              last_packet_time_stamp;
    } CHUNK_RELEASE_INFO;

    typedef struct _VIDEO_DECODER_EVENT_INFO
    {
        int event ;
        uint32_t step_monitor_handle;
    } VIDEO_DECODER_EVENT_INFO;

    typedef struct _AUDIO_DECODER_EVENT_INFO
    {
        int event ;
    } AUDIO_DECODER_EVENT_INFO;

    static XLONG ClientDemuxInputBufferSize130;
    static XLONG ClientDemuxInputBufferSize188;
    static XLONG LocalDemuxInputBufferSize130;
    static XLONG LocalDemuxInputBufferSize188;
    static XLONG AbrLiveDemuxInputBufferSize;
    static XULONG MaxClockSyncJitter;

    static XLONG DemuxInputBufferMaxQueueSize;
    static XLONG VideoDecoderCriticalBufferLevel;
    static XLONG AudioDecoderCriticalBufferLevel;
    static XLONG DisplayStepTimeoutPercentage;
    static XLONG DisplayStepTimeoutAudio;
    static XLONG DisplayIFrameDelayForRecovery;
    static XLONG DisplayMaxIFramesReleasedToDemux;
    static XLONG DemuxSrcThreshold;
    static XLONG DisplayJitterInitialBufferTime;
    static XLONG DecoderLevelMonitorDelay;
    static XLONG DecoderEventMonitorDelay;
    static XBOOL QueryRBLevelInForwardHeuristic; /* flag to detemine if smooth forward heurisitc
    						works with dynamic query of the rate buffers
    						level, or with a static estimate */
    static XLONG VideoDecoderEstimatedRateBufferSizeMpeg2;
    static XLONG VideoDecoderEstimatedRateBufferSizeMpeg4;
    static XLONG AudioDecoderEstimatedRateBufferSize;
    static XLONG MaxAcceptedPTSDisorder;

    /* Turning on/off unstable features */
    static XBOOL MSFeatureUseVideoDecoderEvents;

    static XBOOL UseVideoDecoderPTS;

    static XBOOL UseAudioDecoderEventForEOF;

#ifdef CDI_ISSUE_10_SUPPORT
    static XBOOL  MSFeatureCdiIssue8Support;
#else /* !CDI_ISSUE_10_SUPPORT */
    static XBOOL  MSFeatureCdiIssue8Support;
#endif /* CDI_ISSUE_10_SUPPORT */

    static XBOOL  	MSFeatureUseEofDecodersEvents;
    static XBOOL  	DisableTPIDMonitoringAndForceHeuristic;

    static XBOOL    UseFallbackHeuristicForTPIDMonitoring;

    static XBOOL DecoderOldModesetForce;

	/* applicable only to transcode to network */
	static XBOOL NoESFilterStopStartInChunkInputFlush;
    /* proc FS debug */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static TIMER  	DriverDebugTimer;
    static XULONG 	DriverDebugFrequency;
    static uint32_t    	DriverDebugTimerUsersCounter;
    static XBOOL  	ReleaseHistoryDebugEnabled;
#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    /*****************************************************************************\
      \DISPLAY private methods
    \*****************************************************************************/

    /* state machine of the display filter */
    void ReadFsm(_in_ DISPLAY_READ_EVENT    event);

    void ReadFsm_SetState(_in_ DISPLAY_STATE          new_state);

    void ReadFsm_HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    void ReadFsm_HandleAddChunkFailedEvent(_in_ MS_STATUS 	 cdi_stat);

    void ReadFsm_HandleChunkCompletedEvent(_in_ const XULONG   last_completed_chunk_id);

    void ReadFsm_HandleCancelReadNeededEvent();

    void ReadFsm_HandleQueueEmptyEvent(_in_ MS_STATUS 	 cdi_status,
				       _in_ const XULONG   last_completed_chunk_id);

    void ReadFsm_HandleEmptyBuffersCommand();

    void ReadFsm_HandleEmptyBuffersDoneEvent(_in_ MS_STATUS 	 cdi_status);

    void ReadFsm_HandleSetSpeedCommand(_in_ const DEST_CMD_SET_SPEED_DATA *p_speed_data);

    void ReadFsm_HandleStepCompleted();

    /* state machine of the stepping mechanism */
    void StepFsm(_in_ DISPLAY_STEP_EVENT    event);

    void StepFsm_SetState(_in_ DISPLAY_STEP_STATE     new_state);

    void StepFsm_HandleStartEvent(_in_ XULONG            step_interval);

    void StepFsm_HandleStopEvent();

    void StepFsm_HandleResetEvent();

    void StepFsm_HandleIFrameReleasedEvent();

    void StepFsm_HandleFrameDecodedEvent();

    void StepFsm_HandleFrameDecodedTimeoutEvent();

    void StepFsm_HandleSleepDoneEvent();

    void StepFsm_HandleMissingIFrameTimerTick();

    /* state machine of the jitter buffer mechanism */
    void JitterFsm(_in_ DISPLAY_JITTER_EVENT   *p_event);

    void JitterFsm_SetState(_in_ DISPLAY_JITTER_STATE   new_state);

    void JitterFsm_HandleStartDecoderEvent(_in_ const START_DECODER_DATA 	*p_start_data);

    void JitterFsm_HandleStopDecoderEvent(_in_ const STOP_DECODER_DATA 	*p_stop_data);

    void JitterFsm_HandleTimerExpiredEvent();

    void JitterFsm_HandleEmptyBuffersEvent(_in_ const EMPTY_BUFFERS_DATA             *p_empty_buffers);

    void StartDecoders(
	_in_ XCONNECTION xcon,
        _in_ XBOOL start_video_decoder,
        _in_ XBOOL start_audio_decoder);

    void StartDecodersInternal(
	_in_ XCONNECTION xcon,
        _in_ XBOOL start_video_decoder,
        _in_ XBOOL start_audio_decoder);

    void RaiseDecoderStartedFlags(
        _in_ XBOOL is_video,
        _in_ XBOOL is_audio);

    void StopDecoders(
	_in_ XCONNECTION xcon,
        _in_ XBOOL stop_video_decoder,
        _in_ XBOOL ignore_video_failure,
        _in_ XBOOL stop_audio_decoder,
        _in_ XBOOL ignore_audio_failure);

    void StopDecodersInternal(
	_in_ XCONNECTION xcon,
        _in_ XBOOL stop_video_decoder,
        _in_ XBOOL ignore_video_failure,
        _in_ XBOOL stop_audio_decoder,
        _in_ XBOOL ignore_audio_failure);

    void LowerDecoderStartedFlags(
        _in_ XBOOL is_video,
        _in_ XBOOL is_audio);

    void EmptyBuffers(
        _in_  XBOOL                 empty_video_rate_buffer,
        _in_  XBOOL                 stop_video_decoder,
        _in_  XBOOL                 empty_audio_rate_buffer,
        _in_  XBOOL                 stop_audio_decoder,
        _in_  CDI_SERVER_NFY_FUNC   p_func);

    void EmptyBuffersInternal(
        _in_  XBOOL                 empty_video_rate_buffer,
        _in_  XBOOL                 stop_video_decoder,
        _in_  XBOOL                 empty_audio_rate_buffer,
        _in_  XBOOL                 stop_audio_decoder,
        _in_  CDI_SERVER_NFY_FUNC   p_func);

    void SetInitialBufferingTimer();

    void HandleChunkInputTPIDMonitorData(const CDISERVER_TPID_DATA *p_tpid_data);

    /* <<<<<<<<<<<<< Decoder Events Monitor FSM >>>>>>>>>>> */
    /* state machine of the decoders' finised consuming data
       events monitoring mechanism */
    void DecoderMonitorFsm(_in_  const DISPLAY_DECODER_MONITOR_EVENT *p_event);

    void DecoderMonitorFsm_SetState(_in_ DISPLAY_DECODER_MONITOR_STATE   new_state);

    void DecoderMonitorFsm_HandleSmoothStartedEvent();

    void DecoderMonitorFsm_HandleChunksReleasedEvent();

    void DecoderMonitorFsm_HandleQueueEmptiedEvent();

    void DecoderMonitorFsm_HandleDecoderEventArrived();

    void DecoderMonitorFsm_HandleTimerTicked();

    void DecoderMonitorFsm_HandleQueryLevelTimerTicked();

    void DecoderMonitorFsm_HandleLevelQueried(_in_ XLONG           buffer_level);

    void DecoderMonitorFsm_HandleSmoothStoppedEvent();

    /* register EOF decoders' events and query level monitoring */
    MS_STATUS StartDecoderMonitoring();

    MS_STATUS StopDecoderMonitoring();

    MS_STATUS AddDecodersFinishedConsumeDataEvents();

    MS_STATUS RemoveDecodersFinishedConsumeDataEvents();

    MS_STATUS RegisterVideoDecoderEvents(_in_ int             events);

    MS_STATUS RegisterAudioDecoderEvents(_in_ int             events);

    MS_STATUS UnregisterVideoDecoderEvents(_in_ int             events);

    MS_STATUS UnregisterAudioDecoderEvents(_in_ int             events);

    /* callback functions */
    static void DemuxEventHandler (EVENTMGR_NFY_DATA data);

    static void EmptyBuffersCallback(CDISERVER_NFY_DATA *p_data);

    static void PrepareChunkInputCallback(CDISERVER_NFY_DATA *p_data);

    static void PrepareVideoDecoderCallback(CDISERVER_NFY_DATA *p_data);

    static void PrepareAudioDecoderCallback(CDISERVER_NFY_DATA *p_data);

    static void FlushRateBuffersCallback(CDISERVER_NFY_DATA *p_data);

    static void PrepareClockSyncCallback(CDISERVER_NFY_DATA *p_data);

    static void PrepareVideoESFilterCallback(CDISERVER_NFY_DATA *p_data);

    static void TermVideoESFilterCallback(CDISERVER_NFY_DATA *p_data);

    static void PrepareAudioESFilterCallback(CDISERVER_NFY_DATA *p_data);

    static void TermAudioESFilterCallback(CDISERVER_NFY_DATA *p_data);

    static void SetVideoDecodingModeCallback(CDISERVER_NFY_DATA *p_data);

    static void StartDecodersCallback(CDISERVER_NFY_DATA *p_data);

    static void StopDecodersCallback(CDISERVER_NFY_DATA *p_data);

    static void CDIServerCallback(CDISERVER_NFY_DATA *p_data);

    static void SetSpeedCallback(CDISERVER_NFY_DATA *p_data);

    static void GetChunkInputEventsCallback(CDISERVER_NFY_DATA *p_data);

    static void ChunkInputTPMonitorConfigCallback(CDISERVER_NFY_DATA *p_data);

    static void ChunkInputTPMonitorUpdateCallback(CDISERVER_NFY_DATA *p_data);

    static void AddChunkToChunkInputCallback(CDISERVER_NFY_DATA *p_data);

    static void EmptyChunkInputQueueCallback(CDISERVER_NFY_DATA *p_data);

    static void QueryRBsCallbackForUserPos(CDISERVER_NFY_DATA *p_data);

    static void GetPtsCallbackForUserPosByPacket(CDISERVER_NFY_DATA *p_data);

    static void GetPtsCallbackForUserPosByPts(CDISERVER_NFY_DATA *p_data);

    static void GetPtsFromDeviceCallback(CDISERVER_NFY_DATA *p_data);

    static void QueryRateBufferForMonitoringLevel(CDISERVER_NFY_DATA *p_data);

    static void TerminateChunkInputCallback(CDISERVER_NFY_DATA *p_data);

    static void TerminateVideoDecoderCallback(CDISERVER_NFY_DATA *p_data);

    static void TerminateAudioDecoderCallback(CDISERVER_NFY_DATA *p_data);

    static void TerminateClockSyncCallback(CDISERVER_NFY_DATA *p_data);

    static void RegisterDecoderEventsCallback(CDISERVER_NFY_DATA *p_data);

    static void ClockSyncConfigPcrCallback(CDISERVER_NFY_DATA *p_data);

    static void SleepTimerCallback (_in_ TIMER_EVENT       event,
    				 _in_ void              *p_timer_owner);

    static void MissingIFrameTimerCallback (_in_ TIMER_EVENT       event,
    					 _in_ void              *p_timer_owner);

    static void FrameDecodedTimeoutTimer (_in_ TIMER_EVENT       event,
    				       _in_ void              *p_timer_owner);

    static void InitialBufferingTimer (_in_ TIMER_EVENT       event,
    				    _in_ void              *p_timer_owner);

    static void DecoderMonitorSleepTimerTick (
        _in_ TIMER_EVENT event,
        _in_ void *p_timer_owner);

    static void DecoderMonitorRateBuffersLevelTimerTick(
        _in_ TIMER_EVENT event,
        _in_ void *p_timer_owner);

    static void ResolveChunkInputCallback(void                  *p_user_data,
    				       XCONNECTION            xconn,
    				       RESOLVE_DEVICE_RESULT *p_results,
    				       int                    num_results);

    static void ResolveClockSyncCallback(void                  *p_user_data,
    				      XCONNECTION            xconn,
    				      RESOLVE_DEVICE_RESULT *p_results,
    				      int                    num_results);

    static void ResolveVideoDecoderCallback(void                  *p_user_data,
    					 XCONNECTION            xconn,
    					 RESOLVE_DEVICE_RESULT *p_results,
    					 int                    num_results);

    static void ResolveAudioDecoderCallback(void                  *p_user_data,
    					 XCONNECTION            xconn,
    					 RESOLVE_DEVICE_RESULT *p_results,
    					 int                    num_results);

    /* when we are in an environment that the cdi proxy can't poll on the events
       for us, we'll do it directly */
#if defined (MS_POLLING_VIDEO_DECODER)
    static void no_cdiproxy_VideoDecoderEventHandler (EVENTMGR_NFY_DATA data);
    static void no_cdiproxy_GetVideoDecoderEventsCallback(CDISERVER_NFY_DATA *p_data);

    static void no_cdiproxy_AudioDecoderEventHandler (EVENTMGR_NFY_DATA data);
    static void no_cdiproxy_GetAudioDecoderEventsCallback(CDISERVER_NFY_DATA *p_data);

#else /* defined (MS_POLLING_VIDEO_DECODER) */

    static void cdiproxy_ctx_CdiProxyMonitorCallback(
        int    fd,
        void  *p_user_data,
        int    events,
        int    step_monitor_handle);

    static void with_cdiproxy_VideoDecoderEventHandler(EVENTMGR_NFY_DATA nfy_data);
    static void with_cdiproxy_AudioDecoderEventHandler(EVENTMGR_NFY_DATA nfy_data);

#endif /* defined (MS_POLLING_VIDEO_DECODER) */

    static void cdiserver_ctx_StepToNextIframe(
        _in_ void   *p_user_data);

#if ! defined(MS_USES_ES_FILTERS)
    static void cdiserver_ctx_StopDecoderAfterStepCallback(
        _in_ void   *p_user_data);
#endif

    static void cdiserver_ctx_AbortDecoderAfterStepCallback(
        _in_ void   *p_user_data);
    static void HandleErrorNotification(EVENTMGR_NFY_DATA nfy_data);

    /* other private functions */
    static MS_STATUS LoadConfiguration(void);

    void PerformStep(_in_ XBOOL          reset_clock);

    void ContinueToNextStep();

    void FlushChunkInputQ();

#if defined(MS_USES_ES_FILTERS)

    void ResumeESFiltersAfterChunkInputFlush();

    void StopESFiltersBeforeChunkInputFlush();

#endif

    void UpdateAvDevicesStatus(
	_in_ XCONNECTION     xcon,
        _in_ XBOOL           is_key_frame,
        _in_ XBOOL           is_reverse_blocks,
        _in_ XLONG           speed,
        _in_ XUSHORT         step_interval,
        _in_ XBOOL           enable_video,
        _in_ XBOOL           enable_audio);

    static void ResolveAvDevicesStatus(
        _in_  XBOOL                         has_video_component,
        _in_  XBOOL                         has_audio_component,
        _in_  XBOOL           		is_key_frame,
        _in_  XLONG           		speed,
        _in_  XUSHORT         		step_interval,
        _in_  XBOOL                         is_video_enabled,
        _in_  XBOOL                         is_audio_enabled,
        _out_ XBOOL           		*p_is_video_decoder_running,
        _out_ XBOOL           		*p_is_video_ES_filter_running,
        _out_ XBOOL           		*p_is_audio_decoder_running,
        _out_ XBOOL           		*p_is_audio_ES_filter_running,
        _out_ XBOOL                         *p_is_audio_discard_enabled);

    void HandleInBandCommand(
	_in_ const DEST_IN_BAND_CMD      *p_in_band_command,
	_in_ DEST_IN_BAND_CMD_ACTION_TIME current_time);
#ifdef ENABLE_DYNAMIC
	void InjectSpliceDiscontinuity(_in_ const DemuxChunkSpliceInfo *p_splice_discont_data);
	void InjectStreamDiscontinuity(void);
#endif

    void ProcessReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    void RequestMoreDataFromSource();

    void SendDataWasRead(
        _in_ XBOOL           discard_uncompleted_chunks,
        _in_ XBOOL           consider_all_data_completed,
        _in_ XBOOL           modify_fsm_state);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static void PrintReservedBitmask(_in_ uint32_t chunks_bitmask,
    				  _in_ uint32_t bitmask_size);
#endif

    void AddChunksToChunkInput(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    void DoPageAlignedMemSync(
        _in_ char*  p_chunk_start_addr,
        _in_ XULONG chunk_size);

    void ResolveChunksAlignments(
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info,
        _in_ CHUNK_RELEASE_INFO               *chunks);

    void AddChunkTimeStamps(
        _in_ const DEST_CONTENT_HEADER        *p_header,
        _in_ CHUNK_RELEASE_INFO               *p_chunk);

    void FinishStep(_in_ XBOOL           was_frame_decoded);

    void EmptyVideoDecoderRateBufferAfterStep();

    XBOOL CheckPTSFromDrivers(
        _in_  const XI64           *p_pts,
        _in_  int                   pts_index);

    uint32_t AddReleaseToHistory(
        _in_ const XI64     *p_first_packet_number,
        _in_ const XI64     *p_last_packet_number,
        _in_ const XI64     *p_first_packet_time_stamp,
        _in_ const XI64     *p_last_packet_time_stamp,
        _in_ const XI64     *p_pts,
        _in_ XULONG          size,
        _in_ XULONG          garbage_bytes,
        _in_ XBOOL           is_discontinuity,
        _in_ XBOOL           chunk_released);

    XBOOL IsChunkInputQFull();

    XBOOL IsDemuxInputQEmpty();

    void CalcUserPosBySizeAndNotifyItem(
        _in_ XULONG 		 buffer_size,
        _in_ XBOOL                   notify_position);

    void CalcUserPosByPtsAndNotifyItem(
        _in_ uint32_t                pts_high,
        _in_ uint32_t                pts_low);

#ifdef ENABLE_PVR
    void ReportSmoothHeuristicTime();

    void ReportSmoothForwardHeuristicTime();

    void ReportSmoothRewindHeuristicTime();


    void ReportIFrameEndTime();
#endif /* ENABLE_PVR */

    XBOOL GetPacketAndTimeFromHistory_ByPts(
        _in_  XI64                  *p_pts,
        _out_ XI64            	*p_packet_number,
        _out_ XI64                  *p_packet_time);

    void FindChunksForPTSInterpolation(
        _in_  XI64                  *p_pts,
        _out_ int              	*p_start_chunk_index,
        _out_ int              	*p_end_chunk_index);

    static XBOOL IsPtsDiffReasonable(_in_ const XI64   *p_low_pts,
    				  _in_ const XI64   *p_high_pts);

    void GetPacketAndTimeFromHistory_BySize(
        _in_  XULONG           	 size,
        _out_ XI64            	*p_packet_number,
        _out_ XI64                  *p_packet_time);

    void ClearReleaseHistory();

    XLONG CalcBufSizeWithReserved();


    /* jobs */
    uint32_t GetJobRefCount(uint32_t job_id);
    void NotifyJobDone(uint32_t job_id, MS_STATUS result);
    void NotifyJobUndone(uint32_t job_id);

    static void HandleDetermineBufSizeForPlaybackJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleDetermineBufSizeForNetJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);


    static void HandleDetermineBufSizeForAbrLiveJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleSetPushThresholdJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    /* chunk input jobs */
    static void HandleResolveChunkInputJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleOpenAndConfigureChunkInputJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleRegisterForChunkInputEventsJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandlePrepareChunkInputForInjectionJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);

    /* video decoder jobs */
    static void HandleResolveVideoDecoderJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandlePrepareVideoDecoderJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleStartVideoESFilterJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleUpdateTpidMonitoringJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

    static void HandleStartVideoDecoderJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    /* audio decoder jobs */
    static void HandleResolveAudioDecoderJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandlePrepareAudioDecoderJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleStartAudioESFilterJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleStartAudioDecoderJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    /* clock sync jobs */
    static void HandleResolveClockSyncJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandlePrepareClockSyncJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    /* jitter fsm jobs */
    static void HandleEnableJitterBufferJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void MmapChunkInputCallback(CDISERVER_NFY_DATA *p_data);
    static void UnmapChunkInputCallback(CDISERVER_NFY_DATA *p_data);



    /* functions for smooth rewind get position heuristic (when there isn't tpid monitoring */
    void SaveInitialInfo(_in_ XI64 		 initial_stream_time64);

    void CalculateStreamNewPosition(_out_ XI64 			*new_time);

    void UpdateSmoothRewindHeuristicInfo(_in_ DEST_CONTENT_HEADER	 header );

    /**
     * @brief  Function returns whether to retrive the PTS from the video decoder
     *         or from the clock sync.
     * @pre    PrepareVideoDecoderCallback
     * @return The source to be used.
     *
     * @temporal synchronous, immediate
     */
    PTS_SOURCE GetPTSSource()const ;

    MS_STATUS PrepareForClockSyncSet(
	_in_  STREAMING_MODE                  streaming_mode,
	_in_ void*                           user_data,
	_in_ CONFIGURE_JITTER_CALLBACK       callback);


    /* Printing functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

    static const char *DisplayStateToString(
        _in_ DISPLAY_STATE display_state);

    static const char *DisplayReadEventTypeToString(
        _in_ DISPLAY_READ_EVENT_TYPE display_read_event_type);

    static const char *DisplayStepStateToString(
        _in_ DISPLAY_STEP_STATE display_step_state);

    static const char *DisplayStepEventTypeToString(
        _in_ DISPLAY_STEP_EVENT_TYPE display_step_event_type);

    static const char *DisplayJitterEventTypeToString(
        _in_ DISPLAY_JITTER_EVENT_TYPE display_jitter_event_type);

    static const char *DisplayDecoderMonitorStateToString(
        _in_ DISPLAY_DECODER_MONITOR_STATE display_monitor_state);

    static const char *DisplayDecoderMonitorEventTypeToString(
        _in_ DISPLAY_DECODER_MONITOR_EVENT_TYPE display_monitor_event_type);

    static const char *DisplayJitterStateToString(
        _in_ DISPLAY_JITTER_STATE display_jitter_state);

    static void DriverDebugTimerTick(_in_ TIMER_EVENT event,
    				  _in_ void *p_timer_owner);

    void PrintReleaseHistory();

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};
};
#endif  /* _DISPLAY_HPP */
