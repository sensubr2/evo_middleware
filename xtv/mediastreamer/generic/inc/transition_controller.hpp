/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
    The transition controller is responsible of managing the transition
    between speed and positions. It is also responsible of setting the
    initial speed and position.
    Durint a transition - the controller performs a sequence of actions
    which are required for that transition. Some of the actions are
    asynchronous and therefore the controller will change state and wait
    for the action to complete. The controller does not have a state
    machine but has a states for the position in the current sequence.

    When the transition needs to perform some action it can:
    (a) Send a command to the first/last filter in the chain.
    (b) Ask the item to perform some action and wait for the callback.
          Callbacks are implemented by exposing a function that the item
          calls when the action is done.

  ===========================================================================
  VSS file:           $Workfile:  $    $Revision: 5 $
  VSS last change:    $Author:  $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef TRANSITION_CONTROLLER_H
#define TRANSITION_CONTROLLER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#ifdef __cplusplus 
extern "C"
{
#endif
#include "ms_types.h"
#include "meta_def.h"
#include "mdi_server.h"
#include "fs_server.h"

#ifdef ENABLE_STREAM_TO_NETWORK /* ENABLE_EVOLUTION_TRANSCODING */
#include "httpserver_api.h"
#endif /* ENABLE_STREAM_TO_NETWORK */ /* ENABLEEVOLUTION_TRANSCODING */


#ifdef __cplusplus
}
#endif 
#include "positioner.hpp" /* for POSITIONER_CONFIG_PARAMS*/
#include "command_handler.hpp"
#ifdef __cplusplus
namespace MSCPP
{
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef void (*TRANSCONT_PREPARE_INITIAL_STRATEGY_COMPLETE)(ITEM 	*p_item,
					                    MS_STATUS    result);
typedef void (*TRANSCONT_SET_SPEED_COMPLETE)(ITEM *p_item,
					     uint32_t speed,
					     MS_STATUS result);
typedef void (*TRANSCONT_SET_POSITION_COMPLETE)(ITEM *p_item,
						XI64 position_milli,
						MS_STATUS result);
typedef void (*TRANSCONT_GET_POSITION_COMPLETE)(ITEM *p_item,
						XI64  position_milli,
						MS_STATUS result);
typedef void (*TRANSCONT_JOB_COMPLETE)(void *p_user_data,
				       MS_STATUS result);

/* The playback strategy is the trick strategy for the requested speed */
struct PLAYBACK_STRATEGY
{
    int32_t               	speed;	/* target speed */
    int                         key_frame_display_interval; /* when streaming I-frames,
							       the amount of time each I-frame
							       should be displayed */
    POSITIONER_CONFIG_PARAMS  	positioner_config; /* the current configuration
						  of the positioner filter */

};

/* args for HandlePrepareInitialStrategy */
struct INITIAL_PARAMS
{
    int32_t             initial_speed;
    XI64                start_time64;
    MS_REF_POINT        ref_point;
};

/* The state of the transition - see class description above */
enum TRANSITION_STATE
{
    E_TRANS_ST_INVALID,
    
    E_TRANS_ST_PREPARE_PENDING,
    E_TRANS_ST_PREPARE_RESET_SECURITY_PENDING,
    E_TRANS_ST_PREPARING_CONVERTING_TIME,
    E_TRANS_ST_IDLE,

    E_TRANS_ST_POS_CHANGE_PENDING,
    E_TRANS_ST_CHANGING_POS_HALTING_PUMPING,
    E_TRANS_ST_CHANGING_POS_HALTING_BUFFERING,
    E_TRANS_ST_CHANGING_POS_SET_PLAYBACK_TIME,
    E_TRANS_ST_CHANGING_POS_QUERYING_USER_POS,
    E_TRANS_ST_CHANGING_POS_RESOLVE_USER_TIME,
    E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS,
    E_TRANS_ST_CHANGING_POS_RESET_SECURITY_PENDING,
    E_TRANS_ST_CHANGING_POS_EMPTYING_BUFFERS,
    E_TRANS_ST_CHANGING_POS_RESUMING_BUFFERING,
    E_TRANS_ST_CHANGING_POS_RESUMING_PUMPING,

    E_TRANS_ST_SPEED_CHANGE_PENDING,
    E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING,
    E_TRANS_ST_CHANGING_SPEED_RESET_SECURITY_PENDING,
    E_TRANS_ST_CHANGING_SPEED_HALTING_PUMPING,
    E_TRANS_ST_CHANGING_SPEED_QUERYING_USER_POS,
    E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_TIME,
    E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_POS,
    E_TRANS_ST_CHANGING_SPEED_EMPTYING_BUFFERS,
#ifdef ENABLE_STREAM_TO_NETWORK
    E_TRANS_ST_CHANGING_SPEED_WAIT_FOR_CLIENT_RESPONSE,
    E_TRANS_ST_CHANGING_POSITION_WAIT_FOR_CLIENT_RESPONSE,
#endif
    E_TRANS_ST_CHANGING_SPEED_RESUMING_PUMPING,
    E_TRANS_ST_CHANGING_SPEED_RESUMING_BUFFERING,

    E_TRANS_ST_RESTART_PENDING,
    E_TRANS_ST_HALTING_FOR_RESTART,
    E_TRANS_ST_EMPTYING_BUFFERS_FOR_RESTART,

    E_TRANS_ST_LAST
};



/* we have a mini-fsm used for getting the current position */
enum GET_POSITION_STATE
{
    E_GET_POS_ST_INVALID = 0,

    E_GET_POS_ST_IDLE,
    E_GET_POS_ST_QUERYING_POS,
    E_GET_POS_ST_RESOLVE_USER_TIME,

    E_GET_POS_ST_LAST
};

struct USER_POSITION_INFO
{
    XBOOL 			has_advanced;
    GET_POSITION_METHOD 	method;
    FILTER_GET_POSITION_DATA 	pos_data;
};

struct USER_TIME_INFO
{
    XI64 time64;
    XI64 new_packet_num64; /* new packet_num, for after_eof or before_bof  */
};

struct TIME_CONVERSION_RESULTS
{
    const XI64 *p_packet_num64;
    const XI64 *p_new_time64;
};

struct TRANSITION_HANDLE_PREPARE_ARG
{
    union
    {
	INITIAL_PARAMS          *p_initial_params;
	TIME_CONVERSION_RESULTS *p_conversion_results;

    } arg;
};

/* args for HandleSetPosition */
struct POSITION_INFO
{
    MS_POSITION_TYPE       type;
    XI64                   packet64;
    XI64                   time64;
    MS_REF_POINT           ref_point;
};

struct TRANSITION_HANDLE_SET_POS_ARG
{
    union
    {
	POSITION_INFO           *p_position_info;
	USER_POSITION_INFO      *p_user_position_info;
	USER_TIME_INFO          *p_user_time;
	TIME_CONVERSION_RESULTS *p_conversion_results;

    } arg;
};

/* args for HandleSetSpeed */
struct SET_SPEED_PARAMS
{
    int32_t                  new_speed;
};

struct TRANSITION_HANDLE_SET_SPEED_ARG
{
    union
    {
	SET_SPEED_PARAMS   	*p_set_speed_params;
	USER_POSITION_INFO 	*p_user_position_info;
	USER_TIME_INFO     	*p_user_time;
	TIME_CONVERSION_RESULTS *p_converted_packet_num;
    } arg;
};

struct GET_POSITION_ARG
{
    union
    {
	USER_POSITION_INFO  *p_user_position_info;
	USER_TIME_INFO      *p_user_time;
    } arg;
};

/* item object */
#ifdef __cplusplus


class TRANSITION_CONTROLLER : public TRACE_ASSOCIATION
{
public:

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
static MS_STATUS Init(void);
/*!<
  \Description: Inits the transition controller type
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
TRANSITION_CONTROLLER(
    _in_  ITEM  			*p_item,
    _in_  BUFFERPUMP_FILTER 		*p_buffer_pump,
    _in_  POSITIONER_FILTER     	*p_positioner,
    _in_  POSITION_TRACKER_FILTER       *p_position_tracker,
    _in_  MS_FILTER          		*p_sink_filter) ;

TRANSITION_CONTROLLER(
    _in_  ITEM  			*p_item,
    _in_  BUFFERPUMP_FILTER 		*p_buffer_pump,
    _in_  POSITIONER_FILTER     	*p_positioner,
    _in_  SECURITY_FILTER       	*p_security,
    _in_  MS_FILTER          		*p_sink_filter) ;

/*!<
  \Description: Constructs the transition controller object
  \Parameters:
  \- p_item : Pointer to the item which owns this controller.
  \- p_buffer_pump : pointer to the buffer pump filter. The transition
  controller uses this filter to control the streaming (buffering and pumping)
  and in order to empty the buffers.
  \- p_positioner : pointer to the position filter which the transition
  controller uses to configure trick modes.
  \- p_position_tracker: pointer to the position tracker filter 
  (this filter replacing the security in projects that there is no NDS CA)
  \- p_sink_filter : pointer to the sink filter. The transition controler uses
  this filter to query the viewing position.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
~TRANSITION_CONTROLLER();
/*!<
  \Description: Destructs the transition controller.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/


#ifdef ENABLE_STREAM_TO_NETWORK
MS_STATUS ConstructCommandHandler(
    _out_ COMMAND_HANDLER 		**p_command,
    _in_ int 				  command_socket_fd,
    _in_ HTTPSERVER_API_Connection_t      httpserver_command_handle);

MS_STATUS ResetCommandHandlerConnection(
    _in_ int 				  command_socket_fd,
    _in_ HTTPSERVER_API_Connection_t      httpserver_command_handle);	

MS_STATUS OpenCommandHandler(_in_ TRANSCONT_JOB_COMPLETE  callback);

MS_STATUS CloseCommandHandler(_in_ TRANSCONT_JOB_COMPLETE  callback);

MS_STATUS DestructCommandHandler();

    /* This function send set speed command to the client during run, according to m_current_strategy.speed.
       This function is a complementary operation for set speed operation which was done during prepare ("PrepareInitialStrategy"),
       m_current_strategy was already resolved, and the speed in the server was already set.
       The reason for sending the command only now (and not on prepare), because only on run we know for sure a client was already connected. */ 
void InitialSetSpeedOverTheNet(
    _in_  TRANSCONT_SET_SPEED_COMPLETE 	 callback);

#endif
/*===========================================================================*/
void DecideGetPositionMethod(
    _in_ XBOOL 			 is_pts_indexing_supported,
    _in_ XBOOL 			 is_tpid_monitoring_supoorted,
    _in_ uint32_t                max_smooth_reverse_injection_size,
    _in_ SMOOTH_REVERSE_OVERLAP  smooth_reverse_overlap_mode);

/*!<
  \Description: Let transition controller know which method are supported 
  and ask it to decided which method to use in get position requst 
    \Parameters:
  \- p_this : Pointer to this object
  \- is_pts_indexing_supported : true if pts indexing is supported by MDI
  \- is_tpid_monitoring_supoorted : true if TPID monitoring is supported by the drivers
  \- max_reverse_injection_size : Max reverse injection size\
  \- smooth_reverse_overlap_mode : defines the overlap mode (none/1frame/1GOP/etc)
  \*===========================================================================*/

/*===========================================================================*/
void ConfigureTpidMonitor(
    _in_  TRANSCONT_JOB_COMPLETE  	 callback);
/*!<
  \Description: ask transition controller to configure tpid monitoring if needed 
    \Parameters:
  \- callback : which will be called whent he operation completes
  be calculated.
  \*===========================================================================*/


/*===========================================================================*/
void PrepareInitialStrategy(
    _in_  int32_t                     			 initial_speed,
    _in_  XI64                        			 start_time,
    _in_  MS_REF_POINT                			 ref_point,
    _in_  TRANSCONT_PREPARE_INITIAL_STRATEGY_COMPLETE  	 callback);
/*!<
  \Description: Asks the transition controller to prepare the initial
  positioner configuration.
  strategy for the playback.
  \Parameters:
  \- initial_speed : The initial speed for the item.
  \- start_time64 : The initial start position measured in time from the
  specified reference point.
  \- ref_point : Reference point from which the specified time offset will
  \- callback : which will be called whent he operation completes
  be calculated.
  \*===========================================================================*/

/*===========================================================================*/
void HandleBufferingJob(
    _in_  XBOOL                  	 is_buffering_enabled,
    _in_  TRANSCONT_JOB_COMPLETE 	 callback,
    _in_  void                           *p_user_data);
/*!<
  \Description: Tells the transition controller whether to enable or disable
  buffering. The transition controller will call item when it finished
  making the change.
  \Pre: If buffering is enabled, it cannot be enabled again. If buffering
  is disabled it cannot be disabled again.
  \Parameters:
  \- is_buffering_enabled : If true, the transition controller will start
  \- callback : which will be called whent he operation completes
  buffering. If false, the transition controller will stop buffering.
  \*===========================================================================*/

/*===========================================================================*/
void HandlePumpingJob(
    _in_  XBOOL                  	 is_pumping_enabled,
    _in_  TRANSCONT_JOB_COMPLETE 	 callback,
    _in_  void                           *p_user_data);
/*!<
  \Description: Tells the transition controller whether to enable or disable
  pumping. The transition controller will call item when it finished
  making the change.
  \Pre: If pumping is enabled, it cannot be enabled again. If pumping
  is disabled it cannot be disabled again.
  \Parameters:
  \- is_pumping_enabled : If true, the transition controller will start
  pumping. If false, the transition controller will stop pumping.
  \- callback : which will be called whent he operation completes
  \*===========================================================================*/

/*===========================================================================*/
void SetPosition(
    _in_  MS_POSITION_TYPE                 position_type,
    _in_  XI64                             packet64,
    _in_  XI64                   	   time64,
    _in_  MS_REF_POINT           	   ref_point,
    _in_  TRANSCONT_SET_POSITION_COMPLETE  callback);
/*!<
  \Description: Asks the transition controller to change the position to the
  specified time offset.
  \Parameters:
  \- position_type : By time or by packet
  \- packet64 : The position measured in packet from the specified reference point.
  \- time64 : The position measured in time from the specified reference point.
  \- ref_point : Reference point from which the specified time offset will
  be calculated.
  \- callback : which will be called whent he operation completes
\*===========================================================================*/

/*===========================================================================*/
void SetSpeed(
    _in_  int32_t            	 	 new_speed,
    _in_  TRANSCONT_SET_SPEED_COMPLETE 	 callback);
/*!<
  \Description: Asks the transition controller to change the playback speed to
 the specified speed.
  \Parameters:
  \- new_speed : The new playback speed
  \- callback : which will be called whent he operation completes
  \*===========================================================================*/

/*===========================================================================*/
int32_t GetSpeed();
/*!<
  \Description: Gets the current speed.
  \Parameters:
  \Returns: current speed
  \- callback : which will be called whent he operation completes
  \*===========================================================================*/

/*===========================================================================*/
void GetPosition(
    _in_  TRANSCONT_GET_POSITION_COMPLETE  callback);
/*!<
  \Description: Gets the current position.
  \Parameters:
  \- p_this : Pointer to this object
  \- callback : which will be called whent he operation completes
  \*===========================================================================*/
    
void SendStreamingMode(_in_ STREAMING_MODE        streaming_mode,
		       _in_ TRANSCONT_JOB_COMPLETE    callback);
/*!<
  \Description: sends the given streaming type ro the client.
  \Parameters:
  \- streaqming mode to send to the client
  \- callback : which will be called whent he operation completes
\*===========================================================================*/


MS_STATUS ResolveTrickplayStrategy(
	_in_  int32_t                       new_speed,
	_out_ PLAYBACK_STRATEGY     	*p_strategy);

    
static void Term(void);
/*!<
  \Description: Terminates the Transition Controller class.
\*===========================================================================*/
    
/** 
* @brief declare the amount of memory needed by this object. 
* 
* @temporal synchronous, immediate 
*/
static MS_STATUS DeclareMemory(int num_instances);


static void SetPlaybackTimeCallback(
    _in_ void *                 p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info);

static void GetRequestedTimeInOffsetFromStartCallback(
    _in_ void *                 p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info);

static void ResolveMDIEndTimeCallback(
    _in_ void *                 p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info);

static void ResolveFileSizeCallback(
    _in_ FSSERVER_CLIENT_RESPONSE  *p_response);

static void ResolveStreamFileEndTimeCallback(
    _in_ void *                 p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info);

static void ResolveFinalPlaybackTimeCallback(
    _in_ void *                 p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info);

static void ResolveUserTimeCallback(
    _in_ void *                 p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info);

static void ResolveUserPacketCallback(
    _in_ void *                  p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info);
    
static void BufferingHaltedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status);

static void PumpingHaltedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status);

static void BufferingResumedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status);

static void PumpingResumedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status);

static void BuffersEmptiedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status);
static void FilterResetedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status);
static void FilterGetPositionCallback(
    _in_ void                   *p_user_data,
    _in_ XBOOL     	          has_advanced,
    _in_ FILTER_GET_POSITION_DATA data,
    _in_ MS_STATUS 	          ms_status);

static void BufferPumpJobCompleteCallback(void *p_user_data, MS_STATUS result);

protected:

    ITEM                  		*m_p_item;	/* pointer the item that uses this controller */
    PLAYBACK_STRATEGY     		 m_current_strategy;	/* The current playback strategy */
    PLAYBACK_STRATEGY     		 m_pending_strategy;	/* The current playback strategy */
    TRANSITION_STATE      		 m_transition_state;	/* current state of the transition */
    GET_POSITION_STATE    		 m_get_position_state;	/* curent state of get position query */
    XI64                  		 m_pending_position_time64;
    XI64                                 m_pending_position_packet64;
    MS_POSITION_TYPE                     m_pending_position_type;
    MS_REF_POINT          		 m_pending_position_ref_point;
    MDI_SERVER_CONVERT_DATA 	         m_mdi_time_conversion_results;

    /* variables for get position by differnets methods */
    GET_POSITION_METHOD                  m_get_pos_priority_array[MAX_GET_POSITION_METHODS];
    int32_t 		                 m_get_pos_priority_index;
    GET_POSITION_METHOD                  m_last_used_get_pos_method;

    /*
       Temp variables stored in the aysnc calls
       betwween ResolvePlaybackTimeAndPacket to ResolveFinalPlaybackTimeCallback
    */
    XI64                                 m_requested_playback_time;
    XI64                                 m_mdi_end_time;
    XI64                                 m_file_end_time;

    /* two flags that note whether the item allowed buffering and pumping */
    XBOOL                                m_is_buffering_enabled;
    XBOOL                                m_is_pumping_enabled;

    /*
      pointers to filters that the transition controller uses to make
      the transitions
    */
    BUFFERPUMP_FILTER   	         *m_p_buffer_pump;
    POSITIONER_FILTER   	         *m_p_positioner;
    SECURITY_FILTER     	         *m_p_security;
    MS_FILTER           	         *m_p_sink_filter;
    POSITION_TRACKER_FILTER              *m_p_position_tracker;

    INITIAL_PARAMS                       m_initial_params;

#ifdef ENABLE_STREAM_TO_NETWORK
    NETDEST_FILTER              *m_p_netdest_filter;
    COMMAND_HANDLER             *m_p_command_handler;
    int                          m_command_sync_number;
    XBOOL                        m_is_while_canceling_command;
#endif
 
    /* current operation callback (set speed, control buffering, etc) */
    struct
    {
        void                                            *user_data;
        union
        {
	    TRANSCONT_PREPARE_INITIAL_STRATEGY_COMPLETE     prepare_complete;
	    TRANSCONT_SET_SPEED_COMPLETE    		set_speed_complete;
	    TRANSCONT_SET_POSITION_COMPLETE 		set_position_complete;
	    TRANSCONT_GET_POSITION_COMPLETE 		get_position_complete;
	    TRANSCONT_JOB_COMPLETE    			job_complete;
        }u;
    }m_callback;

    uint32_t                    m_max_smooth_reverse_injection_size;
    SMOOTH_REVERSE_OVERLAP      m_smooth_reverse_overlap_mode;



private:



/*****************************************************************************\
  \Variables
\*****************************************************************************/

    static XLONG Mpeg2GopSizeInMilli;
    static XLONG Mpeg4GopSizeInMilli;
    static XLONG HEVCGopSizeInMilli;	
    
    static XLONG DsffLengthInMillis;
    static XLONG DsffSpeed;
    static XBOOL UseDsff;
    
    static XLONG IFramesPerSecAudio ;
    
    static XLONG Mpeg2ArrayLength;
    
    static XLONG Mpeg2Limit0BitRate;
    static XLONG Mpeg2Limit0MaxSmoothForward;
    static XLONG Mpeg2Limit0MaxSpeedForward;
    static XLONG Mpeg2Limit0MaxSmoothBackward;
    static XLONG Mpeg2Limit0MaxSpeedBackward;
    static XLONG Mpeg2Limit0MaxIFramesPerSec;
    
    static XLONG Mpeg2Limit1BitRate;
    static XLONG Mpeg2Limit1MaxSmoothForward;
    static XLONG Mpeg2Limit1MaxSpeedForward;
    static XLONG Mpeg2Limit1MaxSmoothBackward;
    static XLONG Mpeg2Limit1MaxSpeedBackward;
    static XLONG Mpeg2Limit1MaxIFramesPerSec;
    
    static XLONG Mpeg2Limit2BitRate;
    static XLONG Mpeg2Limit2MaxSmoothForward;
    static XLONG Mpeg2Limit2MaxSpeedForward;
    static XLONG Mpeg2Limit2MaxSmoothBackward;
    static XLONG Mpeg2Limit2MaxSpeedBackward;
    static XLONG Mpeg2Limit2MaxIFramesPerSec;
    
    static XLONG Mpeg2Limit3BitRate;
    static XLONG Mpeg2Limit3MaxSmoothForward;
    static XLONG Mpeg2Limit3MaxSpeedForward;
    static XLONG Mpeg2Limit3MaxSmoothBackward;
    static XLONG Mpeg2Limit3MaxSpeedBackward;
    static XLONG Mpeg2Limit3MaxIFramesPerSec;
    
    static XLONG Mpeg4ArrayLength;
    
    static XLONG Mpeg4Limit0BitRate;
    static XLONG Mpeg4Limit0MaxSmoothForward;
    static XLONG Mpeg4Limit0MaxSpeedForward;
    static XLONG Mpeg4Limit0MaxSmoothBackward;
    static XLONG Mpeg4Limit0MaxSpeedBackward;
    static XLONG Mpeg4Limit0MaxIFramesPerSec;
    
    static XLONG Mpeg4Limit1BitRate;
    static XLONG Mpeg4Limit1MaxSmoothForward;
    static XLONG Mpeg4Limit1MaxSpeedForward;
    static XLONG Mpeg4Limit1MaxSmoothBackward;
    static XLONG Mpeg4Limit1MaxSpeedBackward;
    static XLONG Mpeg4Limit1MaxIFramesPerSec;
    
    static XLONG HEVCArrayLength;
	
    static XLONG HEVCLimit0BitRate;
    static XLONG HEVCLimit0MaxSmoothForward;
    static XLONG HEVCLimit0MaxSpeedForward;
    static XLONG HEVCLimit0MaxSmoothBackward;
    static XLONG HEVCLimit0MaxSpeedBackward;
    static XLONG HEVCLimit0MaxIFramesPerSec;
    			
    static XLONG SmoothRewindGopOverlapInGopPercent;
    
    static XLONG PtsMaxVideoSearchLength; /* Max MDI PTS window search for video streams */
    static XLONG PtsMaxAudioSearchLength; /* Max MDI PTS window search for audio only streams */
    static XLONG GetPosPtsPriority;
    static XLONG GetPosTpidPriority;
    static XLONG GetPosHeuristicPriority;
    
    static XI64 MinPlayOffsetFromEOF64;
    XI64 m_last_valid_position;
    
    
    static MS_STATUS LoadConfiguration(void);
    
    void Construct(
	_in_  ITEM  		*p_item,
	_in_  BUFFERPUMP_FILTER *p_buffer_pump,
	_in_  POSITIONER_FILTER *p_positioner,
	_in_  MS_FILTER         *p_sink_filter);
	
    
    MS_STATUS GetMaxSpeedSmoothForward(
	_in_  ITEM_VIDEO_ENCODING_TYPE     video_enc_type,
	_in_  long                         bitrate,
	_out_ int                         *p_speed);
    
    MS_STATUS GetMaxSpeedSmoothBackward(
	_in_  ITEM_VIDEO_ENCODING_TYPE     video_enc_type,
	_in_  long                         bitrate,
	_out_ int                         *p_speed);
    
    void GetSmoothRewindParams(
	_in_  long                        gop_size_in_milli,
	_out_ XBOOL                       *p_smooth_rewind_supported,
	_out_ unsigned int                *p_max_reverse_injection,
	_out_ unsigned int                *p_reverse_overlap);
    
    MS_STATUS GetMaxIFramesPerSecForward(
	_in_  XLONG                        speed,
	_in_  ITEM_VIDEO_ENCODING_TYPE     video_enc_type,
	_in_  long                         bitrate,
	_out_ int                         *p_max_i_frames_per_sec);
    
    MS_STATUS GetMaxIFramesPerSecBackward(
	_in_  XLONG                        speed,
	_in_  ITEM_VIDEO_ENCODING_TYPE     video_enc_type,
	_in_  long                         bitrate,
	_out_ int                         *p_max_i_frames_per_sec);
    
    void HandlePrepareInitialStrategy(
	_in_ MS_STATUS                            ms_status,
	_in_ const TRANSITION_HANDLE_PREPARE_ARG *p_arg);
    
    void QueryDisplayedPosition();

    void QueryInjectionPosition();

    void ResetInjectionPosition();
    
    void HandleSetPosition(
	_in_ MS_STATUS                      ms_status,
	_in_ TRANSITION_HANDLE_SET_POS_ARG *p_arg);
    
    void HandleGetPosition(
    _in_ MS_STATUS              ms_status,
    _in_ GET_POSITION_ARG      *p_get_pos_arg);

    void AddToVirtualBoundaryStartOffset(
    _in_    XI64    in_position,
    _in_    XI64    in_pkt_offset,
    _out_   XI64    *p_out_position,
    _out_   XI64    *p_out_pkt_offset);
    
    void HandleSetSpeed(
	_in_ MS_STATUS                        ms_status,
	_in_ TRANSITION_HANDLE_SET_SPEED_ARG *p_arg);
    
    void HandleSetSpeedKeepContent(
	_in_ MS_STATUS              ms_status);
    
    void HandleSetSpeedDiscardContent(
	_in_ MS_STATUS                        ms_status,
	_in_ TRANSITION_HANDLE_SET_SPEED_ARG *p_arg);
    
    void SendSetSpeedCommand(
	_in_ const PLAYBACK_STRATEGY *p_strategy);
    
    void SetPlaybackTime(
	XI64                  time64,
	MS_REF_POINT          ref_point);
    
    void SetPlaybackTimeCallback(
	_in_ const MDI_SERVER_INFO  *p_info);
    
    void ResolvePlaybackTimeAndPacket(
	XI64                  time64,
	MS_REF_POINT          ref_point);
    
    void GetRequestedTimeInOffsetFromStartCallback(
	_in_ const MDI_SERVER_INFO  *p_info);
    
    void ResolveMDIEndTimeCallback(
	_in_ const MDI_SERVER_INFO  *p_info);
    
    void ResolveFileSizeCallbackHandler(
	_in_ FSSERVER_CLIENT_RESPONSE  *p_response);
    
    void ResolveStreamFileEndTimeCallback(
	_in_ const MDI_SERVER_INFO  *p_info);
    
    void ResolvePlayablePosition();
    
    void ResolveFinalPlaybackTimeCallback(
	_in_ const MDI_SERVER_INFO  *p_info);
    
    void FinishResolvePlaybackTimeAndPacket(
	_in_ MS_STATUS   ms_status,
	_in_ const XI64 *packet_num64 ,
	_in_ const XI64 *new_time64);
    
    void ResolveUserTime(
	_in_ const USER_POSITION_INFO 	*p_pos_info);
    
    void ResolveUserTimeByPacket(
	_in_ const XI64 		*p_packet_number64);
    
    void ResolveUserTimeByPts(
	_in_ const XI64		*p_pts64);
    
    MS_STATUS ResolveUserTimeByPTSSynchronous(
	_in_ XI64		*p_pts64); 
    void ResolveUserPlayPacket(
	_in_ USER_POSITION_INFO 	 *p_pos_info);
    
    void ResolveUserTimeCallback(
	_in_ const MDI_SERVER_INFO  *p_info);
    
    void BufferingHaltedCallbackHandler(
	_in_ MS_STATUS              ms_status);
    
    void PumpingHaltedCallbackHandler(
	_in_ MS_STATUS              ms_status);
    
    void BufferingResumedCallbackHandler(
	_in_ MS_STATUS              ms_status);
    
    void PumpingResumedCallbackHandler(
	_in_ MS_STATUS              ms_status);
    
    void BuffersEmptiedCallbackHandler(
	_in_ MS_STATUS              ms_status);
    void FilterResetedCallbackHandler(
	_in_ MS_STATUS              ms_status);
    void FilterGetPositionCallbackHandler(
	_in_ XBOOL     	          has_advanced,
	_in_ FILTER_GET_POSITION_DATA data,
	_in_ MS_STATUS 	          ms_status);
    
    void BufferPumpJobComplete(
	MS_STATUS result);
    
    void NotifyPrepareInitialStrategyComplete(
	MS_STATUS 	 		 result);
    
    void NotifySetSpeedComplete(
	uint32_t                     speed,
	MS_STATUS 			 result);
    
    void NotifyGetPositionComplete(
	XI64         		 position_milli,
	MS_STATUS 	 		 result);
    
    void NotifySetPositionComplete(
	XI64         		 position_milli,
	MS_STATUS 	 		 result);

#ifdef ENABLE_STREAM_TO_NETWORK
	
	static void ServerPBOpenDoneCommandCallback(_in_ void 		*p_user_data,
					   _in_ MS_STATUS 	 status);
	static void ServerPBCloseDoneCommandCallback(_in_ void 	*p_user_data,
					      _in_ MS_STATUS 	 status);
	static void ServerPBCommandErrorCallback(_in_ void 	*p_user_data,
					_in_ MS_STATUS 	 status);

	static void ServerPBCommandRecivedCallback(_in_ void  		*p_user_data,
					  _in_ COMMAND_PARAMS  command_params);

	static void ServerPBSpeedCommandComplete(_in_ TRANSITION_CONTROLLER           *p_this,
					_in_ MS_STATUS                        ms_status ); 

	static void ServerPBPositionCommandComplete(_in_ TRANSITION_CONTROLLER *p_this,
					     _in_ MS_STATUS              ms_status ); 
#endif

    const char* TransitionStateToString(_in_ TRANSITION_STATE transition_state);
    
};
};
#endif

#endif /* TRANSITION_CONTROLLER_H */
