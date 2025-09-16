/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd. 

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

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
#include <string.h>
#include <stdlib.h>


#include "ms_common.hpp"


extern "C"{
#include "mdi_server.h"
#include "meta_def.h"
#include "meta_rpl.h"
#include "fs_server.h"
}
#include "ms_utils.hpp"
#include "display_chunk.hpp"
extern "C"{
#include "ms_xdebug.h"
}
#include "filter_chain_factory.hpp"
#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "positioner.hpp"
#include "diskdest.hpp"
#include "event_mgr.hpp"
#include "item.hpp"
extern "C"{
#include "config_mgr.h"
}
#include "transition_controller.hpp"
#include "memory_mgr.hpp"

#ifdef ENABLE_STREAM_TO_NETWORK
#include "command_handler.hpp"
#include "netdest.hpp"
#include "position_tracker.hpp"
#endif
#if !defined(ENABLE_SECONDARY_SCRAMBLING)
#include "security.hpp"
#else
#include "position_tracker.hpp"
#endif

#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)
#include "position_tracker.hpp"
#endif


using namespace MSCPP;

/* this declaration is because we can't include the mfs_low.h file 
since it includes another file which calls a parameter with the cpp saved word "class" */
#ifdef FUSION_MDI
extern "C"
{
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_StreamFile_ByName(XCHAR*       file_name, 
						       XCHAR*	    file_path);
}
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_TRANSITION_CONTROLLER_FILE_ID, "TRANSCONT");



XLONG TRANSITION_CONTROLLER::Mpeg2GopSizeInMilli;
XLONG TRANSITION_CONTROLLER::Mpeg4GopSizeInMilli;
XLONG TRANSITION_CONTROLLER::HEVCGopSizeInMilli;
XLONG TRANSITION_CONTROLLER::DsffLengthInMillis;
XLONG TRANSITION_CONTROLLER::DsffSpeed;
XBOOL TRANSITION_CONTROLLER::UseDsff;
XLONG TRANSITION_CONTROLLER::IFramesPerSecAudio ;
XLONG TRANSITION_CONTROLLER::Mpeg2ArrayLength;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit0BitRate;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit0MaxSmoothForward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit0MaxSpeedForward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit0MaxSmoothBackward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit0MaxSpeedBackward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit0MaxIFramesPerSec;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit1BitRate;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit1MaxSmoothForward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit1MaxSpeedForward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit1MaxSmoothBackward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit1MaxSpeedBackward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit1MaxIFramesPerSec;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit2BitRate;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit2MaxSmoothForward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit2MaxSpeedForward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit2MaxSmoothBackward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit2MaxSpeedBackward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit2MaxIFramesPerSec;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit3BitRate;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit3MaxSmoothForward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit3MaxSpeedForward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit3MaxSmoothBackward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit3MaxSpeedBackward;
XLONG TRANSITION_CONTROLLER::Mpeg2Limit3MaxIFramesPerSec;
XLONG TRANSITION_CONTROLLER::Mpeg4ArrayLength;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit0BitRate;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit0MaxSmoothForward;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit0MaxSpeedForward;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit0MaxSmoothBackward;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit0MaxSpeedBackward;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit0MaxIFramesPerSec;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit1BitRate;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit1MaxSmoothForward;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit1MaxSpeedForward;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit1MaxSmoothBackward;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit1MaxSpeedBackward;
XLONG TRANSITION_CONTROLLER::Mpeg4Limit1MaxIFramesPerSec;
XLONG TRANSITION_CONTROLLER::HEVCArrayLength;
XLONG TRANSITION_CONTROLLER::HEVCLimit0BitRate;
XLONG TRANSITION_CONTROLLER::HEVCLimit0MaxSmoothForward;
XLONG TRANSITION_CONTROLLER::HEVCLimit0MaxSpeedForward;
XLONG TRANSITION_CONTROLLER::HEVCLimit0MaxSmoothBackward;
XLONG TRANSITION_CONTROLLER::HEVCLimit0MaxSpeedBackward;
XLONG TRANSITION_CONTROLLER::HEVCLimit0MaxIFramesPerSec;
XLONG TRANSITION_CONTROLLER::SmoothRewindGopOverlapInGopPercent;
XLONG TRANSITION_CONTROLLER::PtsMaxVideoSearchLength; 
XLONG TRANSITION_CONTROLLER::PtsMaxAudioSearchLength; 
XLONG TRANSITION_CONTROLLER::GetPosPtsPriority;
XLONG TRANSITION_CONTROLLER::GetPosTpidPriority;
XLONG TRANSITION_CONTROLLER::GetPosHeuristicPriority;
XI64  TRANSITION_CONTROLLER::MinPlayOffsetFromEOF64;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS TRANSITION_CONTROLLER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TRANSCONT_Init");

    MS_STATUS ms_status = MS_STATUS_OK;

    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void TRANSITION_CONTROLLER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS TRANSITION_CONTROLLER::DeclareMemory(int num_instances)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DeclareMemory");
    XDEBUG_TRACE1_0("IN");

    MS_STATUS ms_status= MS_STATUS_OK;

    /* This filter has no additional allocations */
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	sizeof(TRANSITION_CONTROLLER), num_instances);


    return ms_status;
}

/*===========================================================================*/
TRANSITION_CONTROLLER::TRANSITION_CONTROLLER(
    _in_  ITEM  			*p_item,
    _in_  BUFFERPUMP_FILTER 		*p_buffer_pump,
    _in_  POSITIONER_FILTER     	*p_positioner,
    _in_  POSITION_TRACKER_FILTER       *p_position_tracker,
    _in_  MS_FILTER          		*p_sink_filter)
{

    m_p_position_tracker = p_position_tracker;
    m_p_security = NULL;
    Construct(p_item, p_buffer_pump, p_positioner, p_sink_filter);

}


/*===========================================================================*/
TRANSITION_CONTROLLER::TRANSITION_CONTROLLER(
    _in_  ITEM  			*p_item,
    _in_  BUFFERPUMP_FILTER 		*p_buffer_pump,
    _in_  POSITIONER_FILTER     	*p_positioner,
    _in_  SECURITY_FILTER       	*p_security,
    _in_  MS_FILTER          		*p_sink_filter)
{
    m_p_position_tracker = NULL;
    m_p_security 	       = p_security;
    Construct(p_item, p_buffer_pump, p_positioner, p_sink_filter);

}

/*===========================================================================*/
void TRANSITION_CONTROLLER::Construct(
    _in_  ITEM  			*p_item,
    _in_  BUFFERPUMP_FILTER 		*p_buffer_pump,
    _in_  POSITIONER_FILTER     	*p_positioner,
    _in_  MS_FILTER          		*p_sink_filter)
{
    int i;

    SetParentTraceAssociation(p_item);

    m_p_item 	       = p_item;
    m_p_buffer_pump      = p_buffer_pump;
    m_p_positioner       = p_positioner;
    m_p_sink_filter      = p_sink_filter;
    m_transition_state   = E_TRANS_ST_IDLE;
    m_get_position_state = E_GET_POS_ST_IDLE;
    
    m_pending_strategy.key_frame_display_interval = 0;
    m_pending_strategy.speed = 0;   
    m_current_strategy.key_frame_display_interval = 0;  
    m_current_strategy.speed = 0;       
                
    m_pending_position_ref_point = MS_REF_POINT_INVALID;
    m_pending_position_type = MS_POSITION_TYPE_INVALID;        
    m_is_pumping_enabled = XFALSE;
    m_is_buffering_enabled = XFALSE;        
    m_callback.user_data = NULL;       
    m_max_smooth_reverse_injection_size = 0;        
    m_last_used_get_pos_method = E_GET_POS_METHOD_INVALID;       
    m_smooth_reverse_overlap_mode = SMOOTH_REVERSE_OVERLAP_INVALID;      
    m_get_pos_priority_index = 0;
    /* set the last position to invalid */
    XI64Set(&m_last_valid_position,&ms_minus_one64);
               
    for(i=0; i < MAX_GET_POSITION_METHODS; i++)
    {
	m_get_pos_priority_array[i] = E_GET_POS_METHOD_INVALID;
    }

    /*Just to be sure , zero the initial_params parameter.*/
    memset(&m_initial_params , 0 , sizeof(INITIAL_PARAMS));

#ifdef ENABLE_STREAM_TO_NETWORK

    m_p_netdest_filter = (NETDEST_FILTER*)m_p_item->GetFilter(E_MS_FILTER_TYPE_NET_DEST);
    m_p_command_handler = NULL;
    m_command_sync_number = INITIAL_COMMAND_SYNC_NUMBER; 
    m_is_while_canceling_command = XFALSE;

#endif /* ENABLE_STREAM_TO_NETWORK */

}


#ifdef ENABLE_STREAM_TO_NETWORK
MS_STATUS TRANSITION_CONTROLLER::ConstructCommandHandler(
						    _out_ COMMAND_HANDLER 		**p_command,
						    _in_ int 				  command_socket_fd,
						    _in_ HTTPSERVER_API_Connection_t      httpserver_command_handle)
{

    XDEBUG_DEFINE_FUNC_INFO("TRANSCONT_ConstructCommandHandler");
    ITEM_VARIABLE       item_var_network_layer_type;
    MS_STATUS 		ms_status = MS_STATUS_OK;   
    XDEBUG_TRACE1_0("In"); 

    if(m_p_command_handler != NULL)
    {
	XDEBUG_WARN1_0("command handler already set. ");
	/* This specific error code (although a bit abused...) - will indicate the caller
	   that the command_handler object is already exist (should be reset) */
	ms_status = MS_STATUS_NETWORK_RESET; 
    }
    else
    {
	/* get network layer type , for now using the same network layer type as the data channel */
	m_p_item->GetVariable(
			 E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
			 &item_var_network_layer_type);

	XDEBUG_TRACE1_0("constructing command handler. "); 

	m_p_command_handler= (COMMAND_HANDLER*) MEMORY_MGR::malloc(sizeof(COMMAND_HANDLER));
	new(m_p_command_handler) COMMAND_HANDLER(
	    command_socket_fd,
	    httpserver_command_handle,
	    item_var_network_layer_type.u.network_layer_type.network_layer_type,
	    ServerPBOpenDoneCommandCallback,
	    ServerPBCloseDoneCommandCallback,
	    ServerPBCommandErrorCallback,
	    ServerPBCommandRecivedCallback,
	    XFALSE,
	    this,
	    this);
	
	XDEBUG_TRACE1_1("Using command handler at 0x%x" ,m_p_command_handler ); 
	*p_command = m_p_command_handler ; 

/* 	m_p_command_handler = *p_command; */
	XDEBUG_TRACE1_0("Command  handler was constructred"); 
	m_command_sync_number = INITIAL_COMMAND_SYNC_NUMBER;
	
	m_p_netdest_filter->SetChunkSyncNumber(m_command_sync_number); 
	ms_status = MS_STATUS_OK;
    }
       
    return ms_status;     
}

MS_STATUS TRANSITION_CONTROLLER::ResetCommandHandlerConnection(
    _in_ int 				  command_socket_fd,
    _in_ HTTPSERVER_API_Connection_t      httpserver_command_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCONT_ResetCommandHandlerConnection");
    MS_STATUS 		ms_status = MS_STATUS_OK;   
    ITEM_VARIABLE       item_var_network_layer_type;
    XDEBUG_TRACE1_0("In"); 

    if(m_p_command_handler != NULL)
    {
	/* get network layer type , for now using the same network layer type as the data channel */
	m_p_item->GetVariable(
			 E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
			 &item_var_network_layer_type);

	XDEBUG_TRACE1_0("reseting connection within command handler"); 

	ms_status = m_p_command_handler->ResetConnection(
	    command_socket_fd,
	    httpserver_command_handle,
	    item_var_network_layer_type.u.network_layer_type.network_layer_type);
    }
    else
    {
	XDEBUG_WARN1_0("Operation is not allowed. command_handler object does not exist");
	ms_status = MS_STATUS_NOT_ALLOWED;
    }
    
    MS_ASSERT(ms_status == MS_STATUS_OK);
    return ms_status;
}

MS_STATUS TRANSITION_CONTROLLER::OpenCommandHandler(_in_ TRANSCONT_JOB_COMPLETE  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCONT_OpenCommandHandler");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("-IN");

    if (m_callback.u.job_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, MS_STATUS_ERROR);
    }
    else 
    {
	if (m_p_command_handler != NULL) 
	{
	    /* save callback */
	    m_callback.u.job_complete = callback;
	    /* call open */
	    m_p_command_handler->Open();
	}
	else
	{
	    XDEBUG_ASSERT_ZERO("command_handler was not constructed yet!");
	    callback(m_p_item, MS_STATUS_ERROR);
	}
    }
    return ms_status ;
}


MS_STATUS TRANSITION_CONTROLLER::CloseCommandHandler(_in_ TRANSCONT_JOB_COMPLETE  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCONT_CloseCommandHandler");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("-IN");

    if (m_callback.u.job_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, MS_STATUS_ERROR);
    }
    else 
    {
	if ((m_p_command_handler != NULL) && (m_p_command_handler->IsActive())) 
	{	
	    /* save callback */
	    m_callback.u.job_complete = callback;	
	    XDEBUG_TRACE1_0("calling COMMAND_HANDLER_Cancel");
	    m_is_while_canceling_command = XTRUE;
	    m_p_command_handler->Cancel();
	    /* ms_status = m_p_command_handler->Close(); */
	}
	else
	{
	    XDEBUG_ASSERT_ZERO("command_handler does not exist!");
	    callback(m_p_item, MS_STATUS_ERROR);
	}
    }
    return ms_status ;
}

MS_STATUS TRANSITION_CONTROLLER::DestructCommandHandler()
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCONT_DestructCommandHandler");
    XDEBUG_TRACE1_0("IN");

    if (m_p_command_handler != NULL)
    {
	m_p_command_handler->~COMMAND_HANDLER();
	
	MEMORY_MGR::free(m_p_command_handler);
	m_p_command_handler = NULL;
    }

    return MS_STATUS_OK;
}
/*===========================================================================*/
void TRANSITION_CONTROLLER::SendStreamingMode(_in_ STREAMING_MODE            streaming_mode,
					      _in_ TRANSCONT_JOB_COMPLETE    callback)
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCONT_SendStreamingMode");
    XDEBUG_TRACE1_0("IN");
    COMMAND_PARAMS params;
    if ((m_p_command_handler != NULL) && (m_p_command_handler->IsActive()))
    {
	m_callback.u.job_complete = callback;
	params.type = E_COMMAND_TYPE_SET_STREAMING_MODE;
	params.u.set_streaming_mode_params.streaming_mode = streaming_mode;
	m_p_command_handler->Send(params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("command_handler is not active. not sending streaming-mode,");
	callback(m_p_item, MS_STATUS_ERROR);
    }
}

#endif
/*===========================================================================*/
TRANSITION_CONTROLLER::~TRANSITION_CONTROLLER()
{
    XDEBUG_DEFINE_FUNC_INFO("DTOR");
    XDEBUG_TRACE1_0("IN");

    /* Release */
    MEMORY_MGR::free(this);
}

/*===========================================================================*/
void TRANSITION_CONTROLLER::DecideGetPositionMethod(
    _in_ XBOOL 			 is_pts_indexing_supported,
    _in_ XBOOL 			 is_tpid_monitoring_supoorted,
    _in_ uint32_t                max_smooth_reverse_injection_size,
    _in_ SMOOTH_REVERSE_OVERLAP  smooth_reverse_overlap_mode) 
{
    XDEBUG_DEFINE_FUNC_INFO("DecideGetPositionMethod");
    int tmp_array[MAX_GET_POSITION_METHODS];
    int i,j;

    /* save the properties */
    m_max_smooth_reverse_injection_size = max_smooth_reverse_injection_size;
    m_smooth_reverse_overlap_mode = smooth_reverse_overlap_mode;

#ifdef ENABLE_STREAM_TO_NETWORK

    if(m_p_item->GetXconType() == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
    {
	XDEBUG_TRACE1_0("USe only one method PTS in case of Stream to Net");
	/* TO DO: DISPLAYED_PTS method is proper method to get position, Need
	to change the method back after checking throughly.*/
	m_get_pos_priority_array[0] = E_GET_POS_METHOD_HEURISTIC;
	m_get_pos_priority_index = 0;
	return; 
    }
#endif
    
#ifdef MS_ENABLE_PLAY_FROM_NON_TS    
    if(m_p_item->GetXconType() == MS_XCON_TYPE_PLAY_USER_CONTENT)
    {
	XDEBUG_TRACE1_0("Use only one method PTS in case of User Content");
	m_get_pos_priority_array[0] = E_GET_POS_METHOD_DISPLAYED_PTS;
	m_get_pos_priority_index = 0;
	return; 
    }
 #endif    

    for(i=0; i<MAX_GET_POSITION_METHODS; i++)
    {
	tmp_array[i]=E_GET_POS_METHOD_INVALID;
    }

    XDEBUG_TRACE1_3("GetPosHeuristicPriority = %d, GetPosTpidPriority = %d, GetPosPtsPriority = %d",
		    GetPosHeuristicPriority,
		    GetPosTpidPriority,
		    GetPosPtsPriority);
    /* verify at least one is set */
    MS_ASSERT((GetPosHeuristicPriority != 0) || (GetPosTpidPriority != 0) || (GetPosPtsPriority != 0));
    
    if((is_pts_indexing_supported == XTRUE) && (GetPosPtsPriority != 0 ))
    {
	tmp_array[GetPosPtsPriority] = E_GET_POS_METHOD_DISPLAYED_PTS;
    }

    if((is_tpid_monitoring_supoorted == XTRUE) && (GetPosTpidPriority != 0))
    {
	MS_ASSERT (GetPosTpidPriority != GetPosPtsPriority);
	tmp_array[GetPosTpidPriority] = E_GET_POS_METHOD_TPID_MONITORING;
    }

    if(GetPosHeuristicPriority != 0)
    {
	MS_ASSERT (GetPosHeuristicPriority != GetPosTpidPriority);
	tmp_array[GetPosHeuristicPriority] = E_GET_POS_METHOD_HEURISTIC;
    }

    for(i=0; i < MAX_GET_POSITION_METHODS; i++)
    {
	XDEBUG_TRACE1_2("before Method[%d] = %d ", i, tmp_array[i]);
    }

    for(i=0,j=0; i < MAX_GET_POSITION_METHODS; i++)
    {
	if (tmp_array[i] != E_GET_POS_METHOD_INVALID)
	{
	    XDEBUG_TRACE1_2("valid value at %d, save it to %d", i,j);
	    m_get_pos_priority_array[j] = (GET_POSITION_METHOD)tmp_array[i];
	    j++;
	}
    }

    for(i=0; i < MAX_GET_POSITION_METHODS; i++)
    {
	XDEBUG_TRACE1_2("Method[%d] = %d ", i, m_get_pos_priority_array[i]);
    }

    m_get_pos_priority_index = 0;
    MS_ASSERT(m_get_pos_priority_array[m_get_pos_priority_index] != E_GET_POS_METHOD_INVALID);
    
    XDEBUG_TRACE1_3("support methods are is_pts_indexing_supported = %s,"
		    "is_tpid_monitoring_supoorted = %s"
		    "choose to use method %d",
		    XBOOL_TO_STRING(is_pts_indexing_supported),
		    XBOOL_TO_STRING(is_tpid_monitoring_supoorted),
		    m_get_pos_priority_array[m_get_pos_priority_index]);
}

/*===========================================================================*/
void TRANSITION_CONTROLLER::ConfigureTpidMonitor(
    _in_  TRANSCONT_JOB_COMPLETE  	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("ConfigureTpidMonitor");
    XBOOL using_tpid = XFALSE;
    int i;
    
    /* check if tpid monitoring is one of our options to use */
    for (i=0; i < MAX_GET_POSITION_METHODS; i++)
    {
	if (m_get_pos_priority_array[i] == E_GET_POS_METHOD_TPID_MONITORING)
	{
	    using_tpid=XTRUE;
	}
    }

    /* need to let the test know what we are using*/
    MS_TEST_HOOKS_NOTIFY_VALUE(E_MS_TEST_HOOKS_VAR_NAME_TPID_MONITORING_SUPPORTED,
			       using_tpid);
    if (using_tpid)
    {
	XDEBUG_TRACE1_0("using tpid, configure it");
	/* need to configure the drivers in order to use tpid monitoring */
	((DISPLAY_FILTER*)m_p_sink_filter)->ConfigureTpidMonitor(
				     callback,
	    (void*)m_p_item);
    }
    else
    {
	XDEBUG_TRACE1_0("NOT using tpid, no need to configure it");
	/* no need to configure, as t.c won't use it*/
	callback(m_p_item, MS_STATUS_OK);
    }

}
 

/*===========================================================================*/
void TRANSITION_CONTROLLER::PrepareInitialStrategy(
    _in_  int32_t                     			 initial_speed,
    _in_  XI64                        			 start_time,
    _in_  MS_REF_POINT                			 ref_point,
    _in_  TRANSCONT_PREPARE_INITIAL_STRATEGY_COMPLETE  	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareInitialStrategy");

    if (m_callback.u.prepare_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, MS_STATUS_ERROR);
    }
    else
    {
	TRANSITION_HANDLE_PREPARE_ARG prepare_arg;
	INITIAL_PARAMS initial_params ;
	XDEBUG_ASSERT(!m_is_buffering_enabled && !m_is_pumping_enabled);

	/* save callback */
	m_callback.u.prepare_complete = callback;

	/* must be idle before start a new transition */
	MS_ASSERT(m_transition_state == E_TRANS_ST_IDLE);

	/* set the state to the start of the prepare sequence */
	m_transition_state = E_TRANS_ST_PREPARE_PENDING;

	/* wrap the params and pass them to the handler */
	prepare_arg.arg.p_initial_params = &initial_params;
	initial_params.initial_speed = initial_speed;
	initial_params.start_time64 = start_time;
	initial_params.ref_point = ref_point;

	HandlePrepareInitialStrategy(MS_STATUS_OK, &prepare_arg);
    }
}


/*===========================================================================*/
void TRANSITION_CONTROLLER::HandleBufferingJob(
    _in_  XBOOL                  	 is_buffering_enabled,
    _in_  TRANSCONT_JOB_COMPLETE 	 callback,
    _in_  void                      *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferingJob");

    if (m_callback.u.job_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(p_user_data, MS_STATUS_ERROR);
    }
    else if (m_is_buffering_enabled == is_buffering_enabled) /* already in required state */
    {
	XDEBUG_ASSERT_ZERO("Buffering is already in the required mode");
	callback(p_user_data, MS_STATUS_OK);
    }
    else
    {
	/* save callback */
	m_callback.u.job_complete = callback;

	/* save user_data */
	m_callback.user_data = p_user_data;

	m_is_buffering_enabled = is_buffering_enabled;
	m_p_buffer_pump->ControlBuffering(
	    is_buffering_enabled,
	    BufferPumpJobCompleteCallback,
	    this);
    }
}

/*===========================================================================*/
void TRANSITION_CONTROLLER::HandlePumpingJob(
    _in_  XBOOL                  is_pumping_enabled,
    _in_  TRANSCONT_JOB_COMPLETE callback,
    _in_  void                   *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCONT_HandlePumpingJob");

    if (m_callback.u.job_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(p_user_data, MS_STATUS_ERROR);
    }
    else if (m_is_pumping_enabled == is_pumping_enabled) /* already in required state */
    {
	XDEBUG_ASSERT_ZERO("Pumping is already in the required mode");
	callback(p_user_data, MS_STATUS_OK);
    }
    else
    {
	/* save callback */
	m_callback.u.job_complete = callback;

	/* save user_data */
	m_callback.user_data = p_user_data;

	m_is_pumping_enabled = is_pumping_enabled;
	m_p_buffer_pump->ControlPumping(
	    is_pumping_enabled,
	    BufferPumpJobCompleteCallback,
	    this);
    }
}


/*===========================================================================*/
void TRANSITION_CONTROLLER::SetPosition(
    _in_  MS_POSITION_TYPE                       position_type,
    _in_  XI64                                   packet64,
    _in_  XI64                   		 time64,
    _in_  MS_REF_POINT           		 ref_point,
    _in_  TRANSCONT_SET_POSITION_COMPLETE  	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SetPosition");

    if (m_callback.u.set_position_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, ms_max64, MS_STATUS_ERROR);
    }
    else
    {
	TRANSITION_HANDLE_SET_POS_ARG set_pos_arg;
	POSITION_INFO position_info;

	/* save callback */
	m_callback.u.set_position_complete = callback;
	m_get_pos_priority_index = 0;

	/* must be idle before start a new transition */
	MS_ASSERT(m_transition_state == E_TRANS_ST_IDLE);

	/* set the state to the start of the set position sequence */
	m_transition_state = E_TRANS_ST_POS_CHANGE_PENDING;

	/* wrap the params and pass them to the handler */
	set_pos_arg.arg.p_position_info = &position_info;
	position_info.type = position_type;
	position_info.packet64 = packet64;
	position_info.time64 = time64;

    AddToVirtualBoundaryStartOffset(
                                time64, 
                                packet64, 
                                &position_info.time64, 
                                &position_info.packet64);

	position_info.ref_point = ref_point;
	HandleSetPosition(MS_STATUS_OK, &set_pos_arg);
    }
}

/*===========================================================================*/
void TRANSITION_CONTROLLER::SetSpeed(
    _in_  int32_t            	 	 new_speed,
    _in_  TRANSCONT_SET_SPEED_COMPLETE 	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeed");

    /* check if speed is really changed */
    if (new_speed == m_current_strategy.speed)
    {
	XDEBUG_TRACE1_0(
	    "Set speed called with the old speed. No change needed. Return OK");
	callback(m_p_item, new_speed, MS_STATUS_OK);
    }
    else if (m_callback.u.set_speed_complete != NULL) /* check if we are not already handling something */
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, new_speed, MS_STATUS_ERROR);
    }
    else /* continue to do the transition */
    {
	TRANSITION_HANDLE_SET_SPEED_ARG set_speed_arg;
	SET_SPEED_PARAMS                set_speed_params;
	MS_STATUS ms_status = MS_STATUS_OK;

	/* save callback */
	m_callback.u.set_speed_complete = callback;
	m_get_pos_priority_index = 0;

	MS_ASSERT(m_transition_state == E_TRANS_ST_IDLE);

	/* Change state to speed change pending */
	m_transition_state = E_TRANS_ST_SPEED_CHANGE_PENDING;

	/* 	   resolve the pending strategy - the pending strategy
		   will be remembered as long as the transition is in progress
	*/
	ms_status = ResolveTrickplayStrategy(new_speed,
					     &m_pending_strategy);

	if (ms_status != MS_STATUS_OK)
	{
	    /* return to idle and report error to item */
	    m_transition_state = E_TRANS_ST_IDLE;
	    NotifySetSpeedComplete(new_speed, ms_status);
	}
	else
	{
	    /* update current position in strategy */
	    m_pending_strategy.positioner_config.start_packet_num64 =
		m_current_strategy.positioner_config.start_packet_num64;
	    m_pending_strategy.positioner_config.start_time64 =
		m_current_strategy.positioner_config.start_time64;

	    /* wrap the params and pass them to the handler */
	    set_speed_arg.arg.p_set_speed_params = &set_speed_params;
	    set_speed_params.new_speed = new_speed;
	    HandleSetSpeed(MS_STATUS_OK, &set_speed_arg);
	}
    }
}

/*===========================================================================*/

#ifdef ENABLE_STREAM_TO_NETWORK
void TRANSITION_CONTROLLER::InitialSetSpeedOverTheNet(
    _in_  TRANSCONT_SET_SPEED_COMPLETE 	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("InitialSetSpeedOverTheNet");

    if (m_callback.u.set_speed_complete != NULL) /* check if we are not already handling something */
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, m_current_strategy.speed, MS_STATUS_ERROR);
    }
    MS_ASSERT(
	(m_p_item->GetXconType() == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
	(m_p_command_handler != NULL) && 
	(m_p_command_handler->IsActive())); 
    
    m_callback.u.set_speed_complete = callback;
    
    MS_ASSERT(m_transition_state == E_TRANS_ST_IDLE);

    /* Change state to speed change pending */
    m_transition_state = E_TRANS_ST_SPEED_CHANGE_PENDING;

    COMMAND_PARAMS net_command;
    XDEBUG_TRACE1_1("going to call set speed  with p_command_handler = %d", m_p_command_handler);
    net_command.type = E_COMMAND_TYPE_SET_SPEED; 
    net_command.u.set_speed_params.speed = m_current_strategy.speed; 
    /* This is the first time we set the speed in the client side, so no need to flush buffers. */
    net_command.u.set_speed_params.should_flush = XFALSE; 
    if ((m_current_strategy.positioner_config.mode == E_PB_MODE_I_FRAMES_REVERSE) ||
	(m_current_strategy.positioner_config.mode == E_PB_MODE_I_FRAMES_FORWARD))
    {
	net_command.u.set_speed_params.is_key_frame = XTRUE;
    }
    else
    {
	net_command.u.set_speed_params.is_key_frame = XFALSE;
    }
    net_command.u.set_speed_params.key_frame_display_interval = m_current_strategy.key_frame_display_interval; 
    net_command.u.set_speed_params.sync_num = INITIAL_COMMAND_SYNC_NUMBER;
    m_p_command_handler->Send(net_command);
    
}
#endif /* ENABLE_STREAM_TO_NETWORK */

/*===========================================================================*/
int32_t TRANSITION_CONTROLLER::GetSpeed()
{
    return m_current_strategy.speed;
}

/*===========================================================================*/
void TRANSITION_CONTROLLER::GetPosition(
    _in_  TRANSCONT_GET_POSITION_COMPLETE 	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPosition");
    META_TIME 		edge_of_file_time;
    META_PACKET_NUM 	edge_of_file_packet_num;

    MS_ASSERT((m_transition_state != E_TRANS_ST_INVALID) &&
	      (m_get_position_state != E_GET_POS_ST_INVALID));

    if (m_callback.u.get_position_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, ms_max64, MS_STATUS_ERROR);
    }
    else
    {
	/* save callback */
	m_callback.u.get_position_complete = callback;
	m_get_pos_priority_index = 0;

	if (m_get_position_state != E_GET_POS_ST_IDLE)
	{
	    XDEBUG_ERR1_0("can't get position, in the middle of previous request");
	    MS_ASSERT_ZERO("can't get position, "
			   "in the middle of previous request");
	    NotifyGetPositionComplete(ms_zero64, MS_STATUS_ERROR);
	}
	else
	{
	    /* check if item is in the midst of a tranition */
	    if (m_transition_state != E_TRANS_ST_IDLE)
	    {
		/* no point in querying last filter, just return last position set */
		NotifyGetPositionComplete(
		    m_current_strategy.positioner_config.start_time64,
		    MS_STATUS_OK);
	    }
	    else if (m_p_item->IsAtEdgeOfFile())
	    {
		/* get edge of file information from Item */
		m_p_item->GetEdgeOfFileInfo(&edge_of_file_time,
					    &edge_of_file_packet_num);

		/* notify item that get position has been completed */
		NotifyGetPositionComplete(  
		    edge_of_file_time,
		    MS_STATUS_OK);
	    }
	    else
	    {
		/* advance to next state */
		m_get_position_state = E_GET_POS_ST_QUERYING_POS;
		/* query last filter position */
		QueryDisplayedPosition();
	    }
	}
    }
}


/*****************************************************************************\
  \Functions for asychronous replies
\*****************************************************************************/



/*---------------------------------------------------------------------------*/
MS_STATUS TRANSITION_CONTROLLER::LoadConfiguration()
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status;
    XLONG min_play_offset_from_eof; /* temp variable, value is saved staticly in 64 */

    /*
       Load GOP rate in streams
    */
    /* Load Mpeg2GopSizeInMilli */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2GopSizeInMilli",
					       &Mpeg2GopSizeInMilli);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2GopSizeInMilli > 0);

    /* Load StreamGOPsRateSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4GopSizeInMilli",
					       &Mpeg4GopSizeInMilli);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg4GopSizeInMilli > 0);

    /* Load HEVCGopSizeInMilli */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HEVCGopSizeInMilli",
					       &HEVCGopSizeInMilli);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(HEVCGopSizeInMilli > 0);
	
    XDEBUG_TRACE1_3("Mpeg2GopSizeInMilli is %d, Mpeg4GopSizeInMilli is %d HEVCGopSizeInMilli is %d",
		    Mpeg2GopSizeInMilli, Mpeg4GopSizeInMilli, HEVCGopSizeInMilli);

    /* Load UseDsff */
    ms_status = CONFIG_MGR_GetValueBool("UseDsff",
					&UseDsff);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load DsffLengthInMillis */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DsffLengthInMillis",
					       &DsffLengthInMillis);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* each chunk in DSFF should be more than 1 second and less than 10 seconds long */
    MS_ASSERT((DsffLengthInMillis >= 1000) &&
	      (DsffLengthInMillis <= 10000));

    /* Load DsffSpeed */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DsffSpeed",
					       &DsffSpeed);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Playback speed in DSFF should be at least x2 and should be less than x4 */
    MS_ASSERT((DsffSpeed >= 2000) &&
	      (DsffSpeed <= 4000));

    /* Load Mpeg2IFrameChunkInGopPercent to a local variable:
       relevant to smooth rewind overlap, when required overlap is 1 GOP (broadcom)  */
    ms_status = CONFIG_MGR_GetValueSignedInt32("SmoothRewindGopOverlapInGopPercent",
					       &SmoothRewindGopOverlapInGopPercent);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load trickmode matrix
       Billy TBD: make a function that loops values into array.
       modify search functions. */

    /* Load IFramesPerSecAudio */
    ms_status = CONFIG_MGR_GetValueSignedInt32("IFramesPerSecAudio",
					       &IFramesPerSecAudio);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    /* Load Mpeg2ArrayLength */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2ArrayLength",
					       &Mpeg2ArrayLength);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2ArrayLength == 4);


    /* Load Mpeg2Limit0BitRate */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit0BitRate",
					       &Mpeg2Limit0BitRate);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit0MaxSmoothForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit0MaxSmoothForward",
					       &Mpeg2Limit0MaxSmoothForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2Limit0MaxSmoothForward >= 1000);
    /* Load Mpeg2Limit0MaxSpeedForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit0MaxSpeedForward",
					       &Mpeg2Limit0MaxSpeedForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit0MaxSmoothBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit0MaxSmoothBackward",
					       &Mpeg2Limit0MaxSmoothBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2Limit0MaxSmoothBackward >= 0);
    /* Load Mpeg2Limit0MaxSpeedBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit0MaxSpeedBackward",
					       &Mpeg2Limit0MaxSpeedBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit0MaxIFramesPerSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit0MaxIFramesPerSec",
					       &Mpeg2Limit0MaxIFramesPerSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    /* Load Mpeg2Limit1BitRate */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit1BitRate",
					       &Mpeg2Limit1BitRate);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit1MaxSmoothForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit1MaxSmoothForward",
					       &Mpeg2Limit1MaxSmoothForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2Limit1MaxSmoothForward >= 1000);
    /* Load Mpeg2Limit1MaxSpeedForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit1MaxSpeedForward",
					       &Mpeg2Limit1MaxSpeedForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit1MaxSmoothBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit1MaxSmoothBackward",
					       &Mpeg2Limit1MaxSmoothBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2Limit1MaxSmoothBackward >= 0);
    /* Load Mpeg2Limit1MaxSpeedBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit1MaxSpeedBackward",
					       &Mpeg2Limit1MaxSpeedBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit1MaxIFramesPerSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit1MaxIFramesPerSec",
					       &Mpeg2Limit1MaxIFramesPerSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    /* Load Mpeg2Limit2BitRate */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit2BitRate",
					       &Mpeg2Limit2BitRate);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit2MaxSmoothForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit2MaxSmoothForward",
					       &Mpeg2Limit2MaxSmoothForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2Limit2MaxSmoothForward >= 1000);
    /* Load Mpeg2Limit2MaxSpeedForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit2MaxSpeedForward",
					       &Mpeg2Limit2MaxSpeedForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit2MaxSmoothBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit2MaxSmoothBackward",
					       &Mpeg2Limit2MaxSmoothBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2Limit2MaxSmoothBackward >= 0);
    /* Load Mpeg2Limit2MaxSpeedBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit2MaxSpeedBackward",
					       &Mpeg2Limit2MaxSpeedBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit2MaxIFramesPerSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit2MaxIFramesPerSec",
					       &Mpeg2Limit2MaxIFramesPerSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    /* Load Mpeg2Limit3BitRate */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit3BitRate",
					       &Mpeg2Limit3BitRate);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit3MaxSmoothForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit3MaxSmoothForward",
					       &Mpeg2Limit3MaxSmoothForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2Limit3MaxSmoothForward >= 1000);
    /* Load Mpeg2Limit3MaxSpeedForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit3MaxSpeedForward",
					       &Mpeg2Limit3MaxSpeedForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit3MaxSmoothBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit3MaxSmoothBackward",
					       &Mpeg2Limit3MaxSmoothBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2Limit3MaxSmoothBackward >= 0);
    /* Load Mpeg2Limit3MaxSpeedBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit3MaxSpeedBackward",
					       &Mpeg2Limit3MaxSpeedBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg2Limit3MaxIFramesPerSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2Limit3MaxIFramesPerSec",
					       &Mpeg2Limit3MaxIFramesPerSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    if((Mpeg2Limit0MaxSmoothBackward==0) &&
       (Mpeg2Limit1MaxSmoothBackward==0) &&
       (Mpeg2Limit2MaxSmoothBackward==0) &&
       (Mpeg2Limit3MaxSmoothBackward==0))
    {
	MS_MIL_DBG_0("Smooth Rewind Trick Modes were turned off by config file");
    }


    /* Load Mpeg4ArrayLength */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4ArrayLength",
					       &Mpeg4ArrayLength);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg4ArrayLength == 2);

    /* Load Mpeg4Limit0BitRate */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit0BitRate",
					       &Mpeg4Limit0BitRate);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg4Limit0MaxSmoothForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit0MaxSmoothForward",
					       &Mpeg4Limit0MaxSmoothForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg4Limit0MaxSmoothForward >= 1000);
    /* Load Mpeg4Limit0MaxSpeedForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit0MaxSpeedForward",
					       &Mpeg4Limit0MaxSpeedForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg4Limit0MaxSmoothBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit0MaxSmoothBackward",
					       &Mpeg4Limit0MaxSmoothBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg4Limit0MaxSmoothBackward >= 0);
    /* Load Mpeg4Limit0MaxSpeedBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit0MaxSpeedBackward",
					       &Mpeg4Limit0MaxSpeedBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg4Limit0MaxIFramesPerSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit0MaxIFramesPerSec",
					       &Mpeg4Limit0MaxIFramesPerSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load Mpeg4Limit1BitRate */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit1BitRate",
					       &Mpeg4Limit1BitRate);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg4Limit1MaxSmoothForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit1MaxSmoothForward",
					       &Mpeg4Limit1MaxSmoothForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg4Limit1MaxSmoothForward >= 1000);
    /* Load Mpeg4Limit1MaxSpeedForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit1MaxSpeedForward",
					       &Mpeg4Limit1MaxSpeedForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg4Limit1MaxSmoothBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit1MaxSmoothBackward",
					       &Mpeg4Limit1MaxSmoothBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg4Limit1MaxSmoothBackward >= 0);
    /* Load Mpeg4Limit1MaxSpeedBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit1MaxSpeedBackward",
					       &Mpeg4Limit1MaxSpeedBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Load Mpeg4Limit1MaxIFramesPerSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg4Limit1MaxIFramesPerSec",
					       &Mpeg4Limit1MaxIFramesPerSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load HEVCArrayLength */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HEVCArrayLength",
					       &HEVCArrayLength);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(HEVCArrayLength == 1);
	
    /* Load HEVCLimit0BitRate */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HEVCLimit0BitRate",
					       &HEVCLimit0BitRate);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
	
    /* Load HEVCLimit0MaxSmoothForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HEVCLimit0MaxSmoothForward",
					       &HEVCLimit0MaxSmoothForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(HEVCLimit0MaxSmoothForward >= 1000);

    /* Load HEVCLimit0MaxSpeedForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HEVCLimit0MaxSpeedForward",
					       &HEVCLimit0MaxSpeedForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
	
    /* Load HEVCLimit0MaxSmoothBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HEVCLimit0MaxSmoothBackward",
					       &HEVCLimit0MaxSmoothBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(HEVCLimit0MaxSmoothBackward >= 0);
	
    /* Load HEVCLimit0MaxSpeedBackward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HEVCLimit0MaxSpeedBackward",
					       &HEVCLimit0MaxSpeedBackward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);  
	
    /* Load HEVCLimit0MaxIFramesPerSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HEVCLimit0MaxIFramesPerSec",
					       &HEVCLimit0MaxIFramesPerSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);	    

    /* Load GetPositionMethodPts */
    ms_status = CONFIG_MGR_GetValueSignedInt32("GetPosPtsPriority",
					       &GetPosPtsPriority);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load GetPositionMethodTpid */
    ms_status = CONFIG_MGR_GetValueSignedInt32("GetPosTpidPriority",
					       &GetPosTpidPriority);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load GetPositionMethodHeuristic */
    ms_status = CONFIG_MGR_GetValueSignedInt32("GetPosHeuristicPriority",
					       &GetPosHeuristicPriority);
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    /* Load PtsMaxVideoSearchLength */
    ms_status = CONFIG_MGR_GetValueSignedInt32("PtsMaxVideoSearchLength",
					       &PtsMaxVideoSearchLength);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load PtsMaxAudioSearchLength */
    ms_status = CONFIG_MGR_GetValueSignedInt32("PtsMaxAudioSearchLength",
					       &PtsMaxAudioSearchLength);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load MinPlayOffsetFromEOF */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MinPlayOffsetFromEOF",
					       &min_play_offset_from_eof);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(min_play_offset_from_eof >= 0);
    XI64SetLong(&MinPlayOffsetFromEOF64, 0, min_play_offset_from_eof);

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
MS_STATUS TRANSITION_CONTROLLER::ResolveTrickplayStrategy(
    _in_  int32_t                   new_speed,
    _out_ PLAYBACK_STRATEGY         *p_strategy)
/*!<
  \Description: Resolve the proper strategy for the given speed.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveTrickplayStrategy");

    MS_STATUS                 	ms_status = MS_STATUS_OK;
    ITEM_VARIABLE             	item_var;
    ITEM_VARIABLE             	item_var_enc; /* for video encoding */
    XBOOL                       has_video = XFALSE;
    ITEM_VIDEO_ENCODING_TYPE  	video_enc_type = E_ITEM_VIDEO_ENCODING_TYPE_INVALID;
    long                        bitrate = -1 ; /*Invalid bitrate*/
    int                         max_speed = -1;
    int                         max_i_frames_per_sec = -1;
    unsigned int                max_reverse_injection;
    unsigned int                reverse_overlap;
    XBOOL                       smooth_rewind_supported;
    /* default gop size is mpeg2 gop size, so it catches case of audio only */
    long                        gop_size_in_milli = Mpeg2GopSizeInMilli;

    /* check whether there are audio and video in the stream */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_HAS_VIDEO,
			  &item_var);

    has_video = item_var.u.has_video.result;

    if (has_video == XFALSE)
    {
	if ((new_speed == 1000) ||  (new_speed == 0))
	{
	    p_strategy->positioner_config.mode = E_PB_MODE_SMOOTH;
	}
	else if(new_speed > 1000 )
	{
	    /* set mode to forward i-frames,will be configured afterwards */
	    p_strategy->positioner_config.mode =
		E_PB_MODE_I_FRAMES_FORWARD;
	}
	else /* new speed < 0 */
	{
	    /* set mode to forward i-frames,will be configured afterwards */
	    p_strategy->positioner_config.mode =
		E_PB_MODE_I_FRAMES_REVERSE;
	}
    }

    /* there is video - go on choosing the appropriate mode for required speed */
    else
    {
	/* get video encoding */
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
			 &item_var_enc);

	MS_ASSERT(item_var_enc.u.video_encoding.type !=
		  E_ITEM_VIDEO_ENCODING_TYPE_INVALID);
	video_enc_type = item_var_enc.u.video_encoding.type;

	switch(video_enc_type)
	{
	    case E_ITEM_VIDEO_ENCODING_TYPE_MPEG2:
		gop_size_in_milli = Mpeg2GopSizeInMilli;
		break;
	    case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4:
		gop_size_in_milli = Mpeg4GopSizeInMilli;
		break;
	    case E_ITEM_VIDEO_ENCODING_TYPE_HEVC:
		gop_size_in_milli = HEVCGopSizeInMilli;
		break;
	    case E_ITEM_VIDEO_ENCODING_TYPE_MPEG1:
	    case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2:
	    case E_ITEM_VIDEO_ENCODING_TYPE_VC1:
		MS_ASSERT_ZERO("video encoding type not expected");

	    case E_ITEM_VIDEO_ENCODING_TYPE_INVALID:
	    case E_ITEM_VIDEO_ENCODING_TYPE_LAST:
		MS_ASSERT_ZERO("invalid video encoding type");
		break;
	}

	/* get bitrate - it will be 0 if never initialized */
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_STREAM_BITRATE,
			 &item_var);

	bitrate = item_var.u.stream_bitrate.bitrate;
	XDEBUG_TRACE1_1("got bitrate from item = %d",bitrate);

	/* pick strategy: */
	if (new_speed == 0) /* pause */
	{
	    p_strategy->positioner_config.mode = E_PB_MODE_SMOOTH;
	}
	else if (new_speed > 0) /* forward */
	{
	    /* check max smooth forward speed */
	    ms_status = GetMaxSpeedSmoothForward(video_enc_type,
						 bitrate,
						 &max_speed);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    /* Check if can run in smooth. */
	    if (new_speed <= max_speed)
	    {
		/* update strategy to smooth */
		p_strategy->positioner_config.mode = E_PB_MODE_SMOOTH;
	    }
	    else /* can only run in i-frames only mode or DSFF.*/
	    {
		if (UseDsff)
		{
		    /* configure to DSFF mode */
		    p_strategy->positioner_config.mode = E_PB_MODE_DSFF;
		    p_strategy->positioner_config.params.
			dsff_config_params.time_length_of_chunk = (XUSHORT)DsffLengthInMillis;
		    p_strategy->positioner_config.params.
			dsff_config_params.time_between_skips =
			(XUSHORT)((DsffLengthInMillis*new_speed)/DsffSpeed);
		}
		else
		{
		    /* set mode to forward i-frames,will be configured afterwards */
		    p_strategy->positioner_config.mode =
			E_PB_MODE_I_FRAMES_FORWARD;
		}
	    }
	}
	else /* rewind */
	{
	    /* check max smooth reverse speed. */
	    ms_status = GetMaxSpeedSmoothBackward(video_enc_type,
						  bitrate,
						  &max_speed);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    /* check if can run in smooth reverse. */
	    if (abs(new_speed) <= max_speed)
	    {
		/* get smooth rewind parameters as returned from the drivers */
		GetSmoothRewindParams(gop_size_in_milli,
				      &smooth_rewind_supported,
				      &max_reverse_injection,
				      &reverse_overlap);

		if (smooth_rewind_supported)
		{
		    XDEBUG_TRACE1_2("Smooth rewind supported. overlap=%dms, "
				    "max injection=%d.",
				    reverse_overlap, max_reverse_injection);
		    /* update strategy to reverse mode */
		    p_strategy->positioner_config.mode = E_PB_MODE_REVERSE_BLOCKS;
		    p_strategy->positioner_config.params.reverse_blocks_config_params.
			max_injection = max_reverse_injection;
		    p_strategy->positioner_config.params.reverse_blocks_config_params.
			overlap_in_milli = reverse_overlap;
		}
		else
		{
		    /* if drivers don't support smooth rewind (old), revert to iframes */
		    XDEBUG_WARN2_0("Smooth Rewind is not supported by the drivers!");
		    p_strategy->positioner_config.mode =E_PB_MODE_I_FRAMES_REVERSE;
		}
	    }
	    else /* can only run in i-frames only reverse */
	    {
		/* set mode to reverse i-frames - will be configured afterwards */
		p_strategy->positioner_config.mode = E_PB_MODE_I_FRAMES_REVERSE;
	    }
	}
    }

    /* if in i-frames mode,calculate more paremters that define the strategy */
    if ((p_strategy->positioner_config.mode == E_PB_MODE_I_FRAMES_FORWARD) ||
	(p_strategy->positioner_config.mode == E_PB_MODE_I_FRAMES_REVERSE))
    {
	if(has_video)
	{
	    if (p_strategy->positioner_config.mode == E_PB_MODE_I_FRAMES_FORWARD)
	    {
		/* check max i-frames the dest can handle per second */
		GetMaxIFramesPerSecForward(new_speed,
					   video_enc_type,
					   bitrate,
					   &max_i_frames_per_sec);
	    }
	    else
	    {
		/* check max i-frames the dest can handle per second */
		GetMaxIFramesPerSecBackward(new_speed,
					    video_enc_type,
					    bitrate,
					    &max_i_frames_per_sec);
	    }
	}
	else
	{
	    max_i_frames_per_sec = IFramesPerSecAudio;
	}
	XERR_GO(ms_status == MS_STATUS_OK);

	/*
	  run in max unless stream does not have enough i-frames per second
	  when running in the requested speed
	  If enough IFrames: display interval = 1000 / frames_per_second
	  (e.g. for 8 frames per second, display interval is 125 milliseconds)
	*/
	p_strategy->key_frame_display_interval = 1000 / max_i_frames_per_sec;
	if ((abs(new_speed) / gop_size_in_milli) < max_i_frames_per_sec)
	{
	    /*
	      set to max frames possible in this stream in this speed.
	      Note that cast to XUSHORT is OK because the if checked if it is
	      less than max_i_frames_per_sec
	    */
	    p_strategy->key_frame_display_interval = (gop_size_in_milli * 1000) / abs(new_speed);
	    XDEBUG_WARN1_1("reducing number of I-frames due to thin stream, "
			   "iframe display interval=%dms",
			   p_strategy->key_frame_display_interval);
	}

	if (p_strategy->key_frame_display_interval > 1000)
	{
	    XDEBUG_ERR1_0("IFrame Trick modes: This stream has so little IFrames "
			  "that less than a frame per second will be displayed!");
	}
	/*
	   choose the skip according to the speed and the  number of
	   frames that will be displayed per second.
	   E.g. - for display_interval of 125ms and speed 8000,
	   time between skips = (8000 * 125) / 1000 = 1000 ms
	*/
 	p_strategy->positioner_config.params.
	    i_frames_config_params.time_between_skips =
	    (abs(new_speed) * p_strategy->key_frame_display_interval) / 1000;
    }
    else
    {
	p_strategy->key_frame_display_interval = 0; /* not in IFrame TM */
    }

    /* store the new speed */
    p_strategy->speed = new_speed;

XDEBUG_EXIT_POINT:
    MS_MIL_DBG_7("-MS_STREAM- xcon %lu, has_video %s, encoding %s, bitrate %ld, "
		   "strategy %s, speed %d, iframe display interval=%dms",
		   m_p_item->GetXconnection(),
		   XBOOL_TO_STRING(has_video),
		   (video_enc_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2 ?
		    "E_ITEM_VIDEO_ENCODING_TYPE_MPEG2" :
		    (video_enc_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4 ?
		     "E_ITEM_VIDEO_ENCODING_TYPE_MPEG4" :
		    (video_enc_type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC?
		     "E_ITEM_VIDEO_ENCODING_TYPE_HEVC" :
		     "E_ITEM_VIDEO_ENCODING_TYPE_INVALID"))),
		   bitrate,
		   MSUTILS::PlaybackModeToString(p_strategy->positioner_config.mode),
		   p_strategy->speed,
		   p_strategy->key_frame_display_interval);
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS TRANSITION_CONTROLLER::GetMaxSpeedSmoothForward(
    _in_  ITEM_VIDEO_ENCODING_TYPE     video_enc_type,
    _in_  long                         bitrate,
    _out_ int                         *p_speed)
/*!<
  \Description: Gets the maximum speed for smooth forward for streams
  with the given video encoding (MPEG2/MPEG4) and definition (SD/HD),
  detected by stream bitrate, as it is not supplied - it is known to
  decoder when decoding only.
  \Parameters:
  \- video_enc_type : The video enoding type (MPEG2/MPEG4)
  \- bitrate : stream bitrate, used instead of the video definition (SD/HD)
  \- p_speed : Will store the maximum speed
  \Returns: MS_STATUS_OK on success, MS_STATUS_ERROR if encoding is not valid.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetMaxSpeedSmoothForward");

    MS_STATUS ms_status = MS_STATUS_OK;

    switch (video_enc_type)
    {
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG2:
	    MS_ASSERT(Mpeg2ArrayLength == 4);
	    if (bitrate < Mpeg2Limit0BitRate)
	    {
		*p_speed = Mpeg2Limit0MaxSmoothForward;
	    }
	    else if (bitrate < Mpeg2Limit1BitRate)
	    {
		*p_speed = Mpeg2Limit1MaxSmoothForward;
	    }
	    else if (bitrate < Mpeg2Limit2BitRate)
	    {
		*p_speed = Mpeg2Limit2MaxSmoothForward;
	    }
	    else if (bitrate < Mpeg2Limit3BitRate)
	    {
		*p_speed = Mpeg2Limit3MaxSmoothForward;
	    }
	    else
	    {
		*p_speed = Mpeg2Limit3MaxSmoothForward;
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4:
	    MS_ASSERT(Mpeg4ArrayLength == 2);
	    if (bitrate < Mpeg4Limit0BitRate)
	    {
		*p_speed = Mpeg4Limit0MaxSmoothForward;
	    }
	    else if (bitrate < Mpeg4Limit1BitRate)
	    {
		*p_speed = Mpeg4Limit1MaxSmoothForward;
	    }
	    else
	    {
		/* on MPEG-4 the default is the 0 place in the array -
		   the minimum effort to drivers :-) */
		*p_speed = Mpeg4Limit1MaxSmoothForward;
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_HEVC:
	    MS_ASSERT(HEVCArrayLength == 1);

            *p_speed = HEVCLimit0MaxSmoothForward;
	    if (bitrate > HEVCLimit0BitRate)
	    {
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }	    	    
	    break;
		
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG1:
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2:
	case E_ITEM_VIDEO_ENCODING_TYPE_VC1:
	    MS_ASSERT_ZERO("video encoding type not expected");
	    
	case E_ITEM_VIDEO_ENCODING_TYPE_INVALID:
	case E_ITEM_VIDEO_ENCODING_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid video encoding - "
			   "cannot determine speed");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}



/*---------------------------------------------------------------------------*/
MS_STATUS TRANSITION_CONTROLLER::GetMaxSpeedSmoothBackward(
    _in_ ITEM_VIDEO_ENCODING_TYPE     video_enc_type,
    _in_  long                         bitrate,
    _out_ int                         *p_speed)
/*!<
  \Description: Gets the maximum speed for smooth backward for streams
  with the given video encoding (MPEG2/MPEG4) and definition (SD/HD),
  detected by stream bitrate, as it is not supplied - it is known to
  decoder when decoding only.
  \Parameters:
  \- video_enc_type : The video enoding type (MPEG2/MPEG4)
  \- bitrate : stream bitrate, used instead of the video definition (SD/HD)
  \- p_speed : Will store the maximum speed
  \Returns: MS_STATUS_OK on success, MS_STATUS_ERROR if encoding is not valid.

  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetMaxSpeedSmoothBackward");

    MS_STATUS ms_status = MS_STATUS_OK;

    switch (video_enc_type)
    {
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG2:
	    MS_ASSERT(Mpeg2ArrayLength == 4);
	    if (bitrate < Mpeg2Limit0BitRate)
	    {
		*p_speed = Mpeg2Limit0MaxSmoothBackward;
	    }
	    else if (bitrate < Mpeg2Limit1BitRate)
	    {
		*p_speed = Mpeg2Limit1MaxSmoothBackward;
	    }
	    else if (bitrate < Mpeg2Limit2BitRate)
	    {
		*p_speed = Mpeg2Limit2MaxSmoothBackward;
	    }
	    else if (bitrate < Mpeg2Limit3BitRate)
	    {
		*p_speed = Mpeg2Limit3MaxSmoothBackward;
	    }
	    else
	    {
		*p_speed = Mpeg2Limit3MaxSmoothBackward;
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4:
	    MS_ASSERT(Mpeg4ArrayLength == 2);
	    if (bitrate < Mpeg4Limit0BitRate)
	    {
		*p_speed = Mpeg4Limit0MaxSmoothBackward;
	    }
	    else if (bitrate < Mpeg4Limit1BitRate)
	    {
		*p_speed = Mpeg4Limit1MaxSmoothBackward;
	    }
	    else
	    {
		/* on MPEG-4 the default is the 0 place in the array -
		   the minimum effort to drivers :-) */
		*p_speed = Mpeg4Limit1MaxSmoothBackward;
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_HEVC:
	    MS_ASSERT(HEVCArrayLength == 1);

            *p_speed = HEVCLimit0MaxSmoothBackward;
	    if (bitrate > HEVCLimit0BitRate)
	    {
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }	    	    
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG1:
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2:
	case E_ITEM_VIDEO_ENCODING_TYPE_VC1:
	    MS_ASSERT_ZERO("video encoding type not expected");
	    

	case E_ITEM_VIDEO_ENCODING_TYPE_INVALID:
	case E_ITEM_VIDEO_ENCODING_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid video encoding - "
			   "cannot determine speed");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::GetSmoothRewindParams(
    _in_  long                        gop_size_in_milli,
    _out_ XBOOL                       *p_smooth_rewind_supported,
    _out_ unsigned int                *p_max_reverse_injection,
    _out_ unsigned int                *p_reverse_overlap)
/*!<
  \Description: returns smooth rewing info from the drivers and
  whether it is supported.
  \Parameters:
  \- p_smooth_rewind_supported: whether smooth rewind are supported by drivers
  \- p_max_reverse_injection: max size of data injection (bytes) between a reverse
  discontinuity command and end of data injection.
  \- p_reverse_overlap: required smooth rewind overlap between 2 contiguous
  data injections in milliseconds
  Note: p_max_reverse_injection and p_reverse_overlap are valid only if
  *p_smooth_rewind_supported==XTRUE
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetSmoothRewindParams");
    int overlap_in_gop_percentage = 0;

    /* supported unless received otherwise from drivers */
    *p_smooth_rewind_supported = XTRUE;

    MS_ASSERT(gop_size_in_milli != 0);

    /* sanity of required overlap */
    MS_ASSERT(
	(m_smooth_reverse_overlap_mode > SMOOTH_REVERSE_OVERLAP_INVALID) &&
	(m_smooth_reverse_overlap_mode < SMOOTH_REVERSE_OVERLAP_LAST));

    /* calculate the required overlap time */
    switch(m_smooth_reverse_overlap_mode)
    {
	case SMOOTH_REVERSE_OVERLAP_UNSUPPORTED:
	    /* video decoder does not support smooth rewind */
	    *p_smooth_rewind_supported = XFALSE;
	    break;
	case SMOOTH_REVERSE_OVERLAP_NONE:
	    XDEBUG_WARN1_0("smooth rewind requires no overlap");
	    overlap_in_gop_percentage = 0; /* no need for overlap */
	    break;
	case SMOOTH_REVERSE_OVERLAP_1_FRAME:
	    MS_ASSERT_ZERO("overlap of 1 frame in smooth rewind was never seen."
			   "smooth trick modes should be checked.");
	    overlap_in_gop_percentage = 25; /* 25% of gop size would certainly
					       contain 1 whole frame */
	    break;
	case SMOOTH_REVERSE_OVERLAP_1_GOP:
	    /* read from configuration.
	       We are reading a configurable value because:
	       1. the CDI says 1 GOP. It means we'll have to inject 2 GOPs' size,
	       in order to make sure there a whole was containted in the injection.
	       2. Broadcom have said that what they really need, is an overlap
	       of the first 3 frames of the GOP. In this case, maybe injecting
	       1.5 GOPs' size would be enough.
	    */
	    XDEBUG_TRACE1_0("smooth rewind requires an overlap of 1 gop.");
	    overlap_in_gop_percentage = SmoothRewindGopOverlapInGopPercent;
	    break;
	case SMOOTH_REVERSE_OVERLAP_2_GOPS:
	    MS_ASSERT_ZERO("overlap of 2 gops in smooth rewind was never seen."
			   "smooth trick modes should be checked.");
	    overlap_in_gop_percentage = 300; /* 300% of gop size would certainly
						contain 2 GOPs */
	    break;
	case SMOOTH_REVERSE_OVERLAP_INVALID:
	case SMOOTH_REVERSE_OVERLAP_LAST:
	    MS_ASSERT_ZERO("Illegal overlap type");
	    break;
    }

    if(*p_smooth_rewind_supported == XTRUE)
    {
	/* calculate the overlap time in milli.
	   overlap_in_milli = GopSize (in milli seconds) * HowManyGopsSizes
	   e.g. -
	   For Gops of 500ms and a required overlap of 1.5 Gop size
	   (overlap_in_gop_percentage = 150%) overlap will be 750ms
	*/
	*p_reverse_overlap =
	    (gop_size_in_milli * overlap_in_gop_percentage) / 100;

	XDEBUG_TRACE1_2("-MS_SMOOTH_REWIND- reverse overlap gop percentage is %d, "
			"time is %dms", overlap_in_gop_percentage, *p_reverse_overlap);

	if(m_max_smooth_reverse_injection_size == 0)
	{
	    /* demux chunk input does not support smooth rewind */
	    *p_smooth_rewind_supported = XFALSE;
	    XDEBUG_WARN2_0(
		"How come chunk input does not support "
		"smooth trick modes while video decoder does?");
	}
	else
	{
	    XDEBUG_TRACE1_1("max injection from item_var is: %d",
			    m_max_smooth_reverse_injection_size);
	    *p_max_reverse_injection =
		m_max_smooth_reverse_injection_size;
	    /* both video decoder and chunk input supports smooth
	       rewind */
	    *p_smooth_rewind_supported = XTRUE;
	}
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_STATUS TRANSITION_CONTROLLER::GetMaxIFramesPerSecForward(
    _in_  XLONG                        speed,
    _in_  ITEM_VIDEO_ENCODING_TYPE     video_enc_type,
    _in_  long                         bitrate,
    _out_ int                         *p_max_i_frames_per_sec)
/*!<
  \Description: Gets the maximum iframe per sec forward for streams
  with the given video encoding (MPEG2/MPEG4) and stream bitrate.
  The demux throughput is limiting us, and the fact that in mpeg2
  i-frames are not indexed and therefor quite big.
  \Parameters:
  \- speed
  \- video_enc_type : The video enoding type (MPEG2/MPEG4)
  \- bitrate : stream bitrate, used instead of the video definition (SD/HD)
  \- p_max_i_frames_per_sec : WIll store the val
  \Returns: MS_STATUS_OK on success, MS_STATUS_ERROR if encoding is not valid.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetMaxIFramesPerSecForward");

    MS_STATUS ms_status = MS_STATUS_OK;

    switch (video_enc_type)
    {
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG2:
	    MS_ASSERT(Mpeg2ArrayLength == 4);
	    if (bitrate < Mpeg2Limit0BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit0MaxIFramesPerSec;
	    }
	    else if (bitrate < Mpeg2Limit1BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit1MaxIFramesPerSec;
	    }
	    else if (bitrate < Mpeg2Limit2BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit2MaxIFramesPerSec;
	    }
	    else if (bitrate < Mpeg2Limit3BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit3MaxIFramesPerSec;
	    }
	    else
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit3MaxIFramesPerSec;
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4:
	    MS_ASSERT(Mpeg4ArrayLength == 2);
	    if (bitrate < Mpeg4Limit0BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg4Limit0MaxIFramesPerSec;
	    }
	    else if (bitrate < Mpeg4Limit1BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg4Limit1MaxIFramesPerSec;
	    }
	    else
	    {
		/* on MPEG-4 the default is the 0 place in the array -
		   the minimum effort to drivers :-) */
		*p_max_i_frames_per_sec = Mpeg4Limit1MaxIFramesPerSec;
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_HEVC:
	    MS_ASSERT(HEVCArrayLength == 1);

            *p_max_i_frames_per_sec = HEVCLimit0MaxIFramesPerSec;
	    if (bitrate > HEVCLimit0BitRate)
	    {
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }	    	    
	    break;
		
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG1:
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2:
	case E_ITEM_VIDEO_ENCODING_TYPE_VC1:
	    MS_ASSERT_ZERO("video encoding type not expected");
	    

	case E_ITEM_VIDEO_ENCODING_TYPE_INVALID:
	case E_ITEM_VIDEO_ENCODING_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid video encoding - "
			   "cannot determine i-frames num");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS TRANSITION_CONTROLLER::GetMaxIFramesPerSecBackward(
    _in_  XLONG                        speed,
    _in_  ITEM_VIDEO_ENCODING_TYPE     video_enc_type,
    _in_  long                         bitrate,
    _out_ int                         *p_max_i_frames_per_sec)
/*!<
  \Description: Gets the maximum iframe per sec backward for streams
  with the given video encoding (MPEG2/MPEG4) and stream bitrate.
  The demux throughput is limiting us, and the fact that in mpeg2
  i-frames are not indexed and therefor quite big.
  \Parameters:
  \- speed
  \- video_enc_type : The video enoding type (MPEG2/MPEG4)
  \- bitrate : stream bitrate, used instead of the video definition (SD/HD)
  \- p_max_i_frames_per_sec : WIll store the val
  \Returns: MS_STATUS_OK on success, MS_STATUS_ERROR if encoding is not valid.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetMaxIFramesPerSecBackward");

    MS_STATUS ms_status = MS_STATUS_OK;

    switch (video_enc_type)
    {
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG2:
	    MS_ASSERT(Mpeg2ArrayLength == 4);
	    if (bitrate < Mpeg2Limit0BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit0MaxIFramesPerSec;
	    }
	    else if (bitrate < Mpeg2Limit1BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit1MaxIFramesPerSec;
	    }
	    else if (bitrate < Mpeg2Limit2BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit2MaxIFramesPerSec;
	    }
	    else if (bitrate < Mpeg2Limit3BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit3MaxIFramesPerSec;
	    }
	    else
	    {
		*p_max_i_frames_per_sec = Mpeg2Limit3MaxIFramesPerSec;
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4:
	    MS_ASSERT(Mpeg4ArrayLength == 2);
	    if (bitrate < Mpeg4Limit0BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg4Limit0MaxIFramesPerSec;
	    }
	    else if (bitrate < Mpeg4Limit1BitRate)
	    {
		*p_max_i_frames_per_sec = Mpeg4Limit1MaxIFramesPerSec;
	    }
	    else
	    {
		*p_max_i_frames_per_sec = Mpeg4Limit1MaxIFramesPerSec;
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_HEVC:
	    MS_ASSERT(HEVCArrayLength == 1);

            *p_max_i_frames_per_sec = HEVCLimit0MaxIFramesPerSec;
	    if (bitrate > HEVCLimit0BitRate)
	    {
		XDEBUG_WARN1_1("unpredicted bitrate %ld", bitrate);
	    }	    	    
	    break;

	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG1:
	case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2:
	case E_ITEM_VIDEO_ENCODING_TYPE_VC1:
	    MS_ASSERT_ZERO("video encoding type not expected");


	case E_ITEM_VIDEO_ENCODING_TYPE_INVALID:
	case E_ITEM_VIDEO_ENCODING_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid video encoding - "
			   "cannot determine speed");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::HandlePrepareInitialStrategy(
    _in_ MS_STATUS                            ms_status,
    _in_ const TRANSITION_HANDLE_PREPARE_ARG *p_arg)
/*!<
  \Description: Resolve the proper strategy for the given speed
  \Parameters:
  \- p_arg : prepare arguments
  \- ms_status : The status so far.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareInitialStrategy");

    switch (m_transition_state)
    {
	case E_TRANS_ST_PREPARE_PENDING:
	    /* everthing should be ok at the beginning */
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	
	    /*none of the initial_param's vars are pointer  */
	    m_initial_params = *(p_arg->arg.p_initial_params) ; 
	    
	    /* notify security/position_tracker filter that the next new packet offset is the
	       first one */
	    XDEBUG_TRACE1_0(
		"HandlePrepareInitialStrategy , moving state to E_TRANS_ST_PREPARE_RESET_SECURITY_PENDING"
		"waiting for reset to completed");    

	    m_transition_state = 
		    E_TRANS_ST_PREPARE_RESET_SECURITY_PENDING ; 

	    ResetInjectionPosition();
	    break;
	case E_TRANS_ST_PREPARE_RESET_SECURITY_PENDING:	   
	    /*
               first resolve the strategy for the initial
               speed and set it to be the current strategy
	    */
            XDEBUG_TRACE1_0("state E_TRANS_ST_PREPARE_RESET_SECURITY_PENDING");
            ms_status = ResolveTrickplayStrategy(
                m_initial_params.initial_speed,
                &m_current_strategy);
            XERR_GO(ms_status == MS_STATUS_OK);

            m_current_strategy.positioner_config.start_time64 =
                m_initial_params.start_time64;

            SendSetSpeedCommand(&m_current_strategy);

            /*
               Ask metadata to convert the initial time to packet number
               change state and wait for the response
	    */
            m_transition_state = E_TRANS_ST_PREPARING_CONVERTING_TIME;
            ResolvePlaybackTimeAndPacket(m_initial_params.start_time64,
                                         m_initial_params.ref_point);
		break;
	case E_TRANS_ST_PREPARING_CONVERTING_TIME:
	    /* if conversion failed - go to exit point */
	    XERR_GO(ms_status == MS_STATUS_OK);
	    
	    /* update the strategy with the initial time and packet number */
	    m_current_strategy.positioner_config.start_packet_num64 =
		*p_arg->arg.p_conversion_results->p_packet_num64;
	    m_current_strategy.positioner_config.start_time64 =
		*p_arg->arg.p_conversion_results->p_new_time64;
	    
	    /* set the strategy and return to idle state */
	    ms_status = m_p_positioner->Configure(&m_current_strategy.positioner_config);

	    XERR_GO(ms_status == MS_STATUS_OK);
	    
	    m_transition_state = E_TRANS_ST_IDLE;
	    /* notify item that initial strategy is prepared */
	    NotifyPrepareInitialStrategyComplete(ms_status);
	    break;
	    
	default:
	    MS_ASSERT_ZERO(
		"Unexpected state transition controller when preparing");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* go back to idle state */
	m_transition_state = E_TRANS_ST_IDLE;
	/* notify item that the prepare job has finished */
	NotifyPrepareInitialStrategyComplete(ms_status);
    }
}

/*---------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::HandleSetPosition(
    _in_ MS_STATUS                      ms_status,
    _in_ TRANSITION_HANDLE_SET_POS_ARG *p_arg)
/*!<
  \Description: Changes the position in the current strategy.
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetPosition");

    XI64 		time_offset64;
    META_TIME 		edge_of_file_time;
    META_PACKET_NUM 	edge_of_file_packet_num;

    XDEBUG_TRACE1_1("-MS_TRANSITION- state=%s", TransitionStateToString(m_transition_state));

    /* if status is not OK, jump straight to end */
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    switch (m_transition_state)
    {
	case E_TRANS_ST_POS_CHANGE_PENDING:
	    /* store the request*/
	    m_pending_position_time64 =
		p_arg->arg.p_position_info->time64;
	    m_pending_position_ref_point =
		p_arg->arg.p_position_info->ref_point;
	    m_pending_position_packet64 =
		p_arg->arg.p_position_info->packet64;
	    m_pending_position_type =
		p_arg->arg.p_position_info->type;

	    /* If needed halt the pumping */
	    if (m_is_pumping_enabled)
	    {
		m_transition_state = E_TRANS_ST_CHANGING_POS_HALTING_PUMPING;
		m_p_buffer_pump->ControlPumping(XFALSE, PumpingHaltedCallback,(void*)this);
	    }
	    else
	    {
		/* if both buffer and pumping are disabled, then there's no need for transition -
		   just store the new position */
		XDEBUG_ASSERT(m_is_buffering_enabled);
		m_transition_state = E_TRANS_ST_CHANGING_POS_HALTING_BUFFERING;
		m_p_buffer_pump->ControlBuffering(XFALSE, BufferingHaltedCallback,(void*)this);
	    }
	    break;

	case E_TRANS_ST_CHANGING_POS_HALTING_PUMPING:
	    /* if both buffer and pumping are disabled, then there's no need for transition -
	       just store the new position */
	    XDEBUG_ASSERT(m_is_buffering_enabled);
	    m_transition_state = E_TRANS_ST_CHANGING_POS_HALTING_BUFFERING;
	    m_p_buffer_pump->ControlBuffering(XFALSE, BufferingHaltedCallback,(void*)this);
	    break;

	case E_TRANS_ST_CHANGING_POS_HALTING_BUFFERING:
	    /* we also need to halt the positioner which may still
	       be active searching for the next trick position
	       and issueing new packet offset commands */
	    ms_status = m_p_positioner->UnConfigure();
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* notify security/position_tracker filter that the next new packet offset is the
	       first one after the speed change */
	    XDEBUG_WARN1_0(
		"HandleSetPosition , moving state to E_TRANS_ST_CHANGING_POS_RESET_SECURITY_PENDING "
		"waiting for reset to completed");
	        
	    m_transition_state =
		E_TRANS_ST_CHANGING_POS_RESET_SECURITY_PENDING;
	    
	    ResetInjectionPosition();
	    break;
		    
	case E_TRANS_ST_CHANGING_POS_RESET_SECURITY_PENDING:
	    XDEBUG_WARN1_0(" state E_TRANS_ST_CHANGING_POS_RESET_SECURITY_PENDING");

	    if (m_pending_position_ref_point == MS_REF_POINT_CURRENT_INJECTION)
	    {
		XDEBUG_TRACE1_3("Set position from last injection point: type=%d, "
				"packet_offset=[%d, %lu].",
				m_pending_position_type,
				MSUTILS::XI64Hi(&m_pending_position_packet64),
				MSUTILS::XI64Low(&m_pending_position_packet64));

		/* if the set position is by time, or if it is by packet, and packet
		   offset is not zero, need to resolve the user's time after getting the
		   position. In all other cases, we have the position in packet
		   and corresponding time */
		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_QUERYING_USER_POS;
				
		QueryInjectionPosition();
	    }
	    else if (m_pending_position_ref_point != MS_REF_POINT_CURRENT)
	    {
		/* Ask metadata to set playback to the new position.
		   Note: This is a bit of a workaround for Holy VFILEs. When
		   setting position after skipping a hole, we have to update MDI,
		   so that all mdi conversions are done according to the new segment.
		   It can be done only after halting, and before any conversion for
		   the new segment.
		   ref point is not current because in fusion ref is always absolute */
		/* @todo if all MetaSetPlaybackTime are called from trans_cont/item
		   then we can remove the mechanism in security, that does that after
		   first NewPacketOffset after reset */
		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_SET_PLAYBACK_TIME;
		XDEBUG_TRACE2_3("Set playback time: pending_position_time64=[%ld, %lu], "
				"pending_position_ref_point=%d.",
				MSUTILS::XI64Hi(&m_pending_position_time64),
				MSUTILS::XI64Low(&m_pending_position_time64),
				m_pending_position_ref_point);
		SetPlaybackTime(m_pending_position_time64,
				m_pending_position_ref_point);
	    }
	    else if (m_p_item->IsAtEdgeOfFile()) /* ref point is current
							     and we're at edge of
							     file */
	    {
		/* get edge of file information from Item */
		m_p_item->GetEdgeOfFileInfo(
				       &edge_of_file_time,
				       &edge_of_file_packet_num);

		/* if moving from edge of file, lower eof flag */
		if (! XI64Equal0(&m_pending_position_time64))
		{
		    /* lower the eof flag in the Item, since we have moved to
		       a position away from eof */
		    m_p_item->SetEofStatus(XFALSE, XFALSE);
		}

		/* update the strategy with the initial time and packet number */
		m_current_strategy.positioner_config.start_packet_num64 =
		    edge_of_file_packet_num;
		m_current_strategy.positioner_config.start_time64 =
		    edge_of_file_time;

		/* convert the time to packet */
		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS;

		/* add requested time to current time, in order to get
		   absolute time */
		XI64Add(
		    &time_offset64,
 		    &m_current_strategy.positioner_config.start_time64,
		    &m_pending_position_time64);
		/* convert absolute time to packet */
		ResolvePlaybackTimeAndPacket(time_offset64,
					     MS_REF_POINT_START);
	    }
	    else /* ref point is current, we're not at edge of file */
	    {
		/* Ask the item to query the position of the user
		   (in packets) */
		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_QUERYING_USER_POS;
		QueryDisplayedPosition();
	    }
	    break;

	case E_TRANS_ST_CHANGING_POS_SET_PLAYBACK_TIME:
	    /* ref_point must not be ms_ref_point_current*/ /* BILLY REBASE this is not in MOR */

	    /* if we were at edge of file, lower the flag */ /* BILLY REBASE this if-block is not in MOR too */
	    if (m_p_item->IsAtEdgeOfFile())
	    {
		m_p_item->SetEofStatus(XFALSE, XFALSE);
	    }

	    /* if we are asked to set position to edge of file
	       (begin or end) and we are currently at speed 0, raise the
	       edge_of_file flag in the Item. If the speed is not 0, the
	       flag will be raised by the buffer_pump upon need.
	    */
	    if (XI64Equal0(&m_pending_position_time64) && /* edge of file */
		(m_current_strategy.speed == 0))  /* speed == 0 */
	    {
		m_p_item->SetEofStatus(
		    XTRUE,
		    XBOOLIFY(m_pending_position_ref_point ==
			     MS_REF_POINT_START));
	    }

            /*
               Ask metadata to convert the new time to packet number
               change state and wait for the response
            */
            m_transition_state =
                E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS;

            ResolvePlaybackTimeAndPacket(m_pending_position_time64,
                                         m_pending_position_ref_point);
	    break;

	case E_TRANS_ST_CHANGING_POS_QUERYING_USER_POS:
	    /* we are only resolving user time and position when we
	       are trying to set position relative to current position */
	    MS_ASSERT((m_pending_position_ref_point ==
		       MS_REF_POINT_CURRENT) ||
		      (m_pending_position_ref_point ==
		       MS_REF_POINT_CURRENT_INJECTION));

	    if (m_pending_position_type == MS_POSITION_TYPE_BY_PACKET)
	    {
		/* at this point, we got the injection packet number.
		   need to add the packet offset to the current position */

		/* add the required packet offset to the given position by packet */
		XI64Add(&m_pending_position_packet64,
			&m_pending_position_packet64,
			&p_arg->arg.p_user_position_info->pos_data.u.packet_number);

		if (XI64Negative(&m_pending_position_packet64))
		{
		    XDEBUG_WARN1_4("Trying to Set Position backwards from current "
				   "to a negative position. current=[%ld,%lu]"
				   "offset=[%ld,%lu]. Using offset 0 from start instead",
				   MSUTILS::XI64Hi(&m_current_strategy.positioner_config.start_packet_num64),
				   MSUTILS::XI64Low(&m_current_strategy.positioner_config.start_packet_num64),
				   MSUTILS::XI64Hi(&m_pending_position_packet64),
				   MSUTILS::XI64Low(&m_pending_position_packet64));
		    XI64Set(&m_pending_position_packet64, &ms_zero64);
		}

		XDEBUG_TRACE1_2("Set position from last injection point by packet. "
				"packet=[%d, %lu].",
				MSUTILS::XI64Hi(&m_pending_position_packet64),
				MSUTILS::XI64Low(&m_pending_position_packet64));

		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_RESOLVE_USER_TIME;
		/* resolve the time for the new position */
		ResolveUserTimeByPacket(&m_pending_position_packet64);
	    }
	    else if (p_arg->arg.p_user_position_info->has_advanced)
	    {
		/* set position by time */
		/* if we have advanced, convert the packet number to time */
		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_RESOLVE_USER_TIME;
		ResolveUserTime(p_arg->arg.p_user_position_info);
	    }
	    else /* otherwise add the requested offset to current
		    time, in order to get abosolute value,
		    and convert it to packet */
	    {
		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS;

		/* add requested time to current time, in order to get
		   absolute time */
		XI64Add(
		    &time_offset64,
 		    &m_current_strategy.positioner_config.start_time64,
		    &m_pending_position_time64);

		/* @todo this check should be done in other cases as well*/
		/* verify that we have a positive time offset.
		   Otherwise, we use time 0, to set position at BOF */
		if (XI64Negative (&time_offset64))
		{
		    XDEBUG_WARN1_4("Trying to Set Position backwards from current "
				   "to a negative position. current=[%ld,%lu]"
				   "offset=[%ld,%lu]. Using offset 0 from start instead",
				   MSUTILS::XI64Hi(&m_current_strategy.positioner_config.start_time64),
				   MSUTILS::XI64Low(&m_current_strategy.positioner_config.start_time64),
				   MSUTILS::XI64Hi(&m_pending_position_time64),
				   MSUTILS::XI64Low(&m_pending_position_time64));
		    XI64Set(&time_offset64, &ms_zero64);
		}

		/* convert absolute time to packet */
		ResolvePlaybackTimeAndPacket(time_offset64,
					     MS_REF_POINT_START);
	    }
	    break;

	case E_TRANS_ST_CHANGING_POS_RESOLVE_USER_TIME:
	    /* we are only resolving user time and position when we
	       are trying to set position relative to current position */
	    MS_ASSERT((m_pending_position_ref_point ==
		       MS_REF_POINT_CURRENT) ||
		      (m_pending_position_ref_point ==
		       MS_REF_POINT_CURRENT_INJECTION));

	    if (m_pending_position_type == MS_POSITION_TYPE_BY_PACKET)
	    {
		/* we already have the packet number from the get position,
		   and we have resolved the time. No need for further
		   resolve, So can continue.. */
		/* update the strategy with the initial time and packet number */
		/* @todo check here if returned new_packet_num64 is equal to the packet
		   m_pending_position_packet64 that was requested in the set position? */
		m_current_strategy.positioner_config.start_packet_num64 =
		    p_arg->arg.p_user_time->new_packet_num64;
		m_current_strategy.positioner_config.start_time64 =
		    p_arg->arg.p_user_time->time64;		

		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_EMPTYING_BUFFERS;    
		m_p_buffer_pump->EmptyBuffers(XTRUE,BuffersEmptiedCallback,(void*)this);
	    }
	    else
	    {
		/*
		   we now have the current user time,
		   add the requested offset to the time, in order to get absolute
		   time and convert it to packet
		*/
		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS;
		/* add requested time to current user time, in order to get
		   absolute time */
		XI64Add(&time_offset64,
			&p_arg->arg.p_user_time->time64,
			&m_pending_position_time64);
		/* convert time to packet */
		ResolvePlaybackTimeAndPacket(time_offset64,
					     MS_REF_POINT_START);
	    }
	    break;

	case E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS:
	    /* update the strategy with the initial time and packet number */
	    m_current_strategy.positioner_config.start_packet_num64 =
		*p_arg->arg.p_conversion_results->p_packet_num64;
	    m_current_strategy.positioner_config.start_time64 =
		*p_arg->arg.p_conversion_results->p_new_time64;

	    XDEBUG_TRACE1_4("-MS_TRANSITION- initial time set to (%ld,%lu), packet (%ld,%lu)",
			    MSUTILS::XI64Hi(&m_current_strategy.positioner_config.start_time64),
			    MSUTILS::XI64Low(&m_current_strategy.positioner_config.start_time64),
			    MSUTILS::XI64Hi(&m_current_strategy.positioner_config.start_packet_num64),
			    MSUTILS::XI64Low(&m_current_strategy.positioner_config.start_packet_num64));

#ifdef ENABLE_STREAM_TO_NETWORK

	    if((m_p_item->GetXconType() == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) && 
	       (m_p_command_handler != NULL) && (m_p_command_handler->IsActive())) 
	    {
		COMMAND_PARAMS net_command;
		XDEBUG_TRACE1_1("going to call set positoin on client with p_command_handler = %d", m_p_command_handler);
		net_command.type = E_COMMAND_TYPE_FLUSH; 
		net_command.u.flush_params.sync_num = ++m_command_sync_number; 
		m_transition_state =
		    E_TRANS_ST_CHANGING_POSITION_WAIT_FOR_CLIENT_RESPONSE;
		m_p_command_handler->Send(net_command);
		m_p_netdest_filter->SetChunkSyncNumber(m_command_sync_number);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("Continue set position with empty buffers");
		m_transition_state =
		    E_TRANS_ST_CHANGING_POS_EMPTYING_BUFFERS;
		
		m_p_buffer_pump->EmptyBuffers(XTRUE, BuffersEmptiedCallback,(void*)this);
	    }
	    break ;
	case E_TRANS_ST_CHANGING_POSITION_WAIT_FOR_CLIENT_RESPONSE:

#endif	    
	    m_transition_state =
		E_TRANS_ST_CHANGING_POS_EMPTYING_BUFFERS;

	    m_p_buffer_pump->EmptyBuffers(XTRUE, BuffersEmptiedCallback,(void*)this);

	    break;
	case E_TRANS_ST_CHANGING_POS_EMPTYING_BUFFERS:
	    /*
	       Inform the new strategy, resume streaming and return
	       to idle state
	    */
	    ms_status = m_p_positioner->Configure(&m_current_strategy.positioner_config);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* resume buffering */
	    XDEBUG_ASSERT(m_is_buffering_enabled);
	    m_transition_state = E_TRANS_ST_CHANGING_POS_RESUMING_BUFFERING;
	    m_p_buffer_pump->ControlBuffering(XTRUE, BufferingResumedCallback, (void*)this);
	    break;

	case E_TRANS_ST_CHANGING_POS_RESUMING_BUFFERING:
	    if (m_is_pumping_enabled)
	    {
		m_transition_state = E_TRANS_ST_CHANGING_POS_RESUMING_PUMPING;
		m_p_buffer_pump->ControlPumping(XTRUE, PumpingResumedCallback, (void*)this);
	    }
	    else
	    {
		m_transition_state = E_TRANS_ST_IDLE;

		/* Notify the item that the position has been changed */
		NotifySetPositionComplete(
		    m_current_strategy.positioner_config.start_time64,
		    ms_status);
	    }
	    break;

	case E_TRANS_ST_CHANGING_POS_RESUMING_PUMPING:
	    m_transition_state = E_TRANS_ST_IDLE;

	    /* Notify the item that the position has been changed */
	    NotifySetPositionComplete(
		m_current_strategy.positioner_config.start_time64,
		ms_status);

	    break;

	default:
	    MS_ASSERT_ZERO(
		"Unexpected state in transcontroller when changing pos");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* Go back to idle and return an error */
	m_transition_state = E_TRANS_ST_IDLE;
	NotifySetPositionComplete(ms_zero64, ms_status);
    }
}


/*---------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::HandleSetSpeed(
    _in_ MS_STATUS                        ms_status,
    _in_ TRANSITION_HANDLE_SET_SPEED_ARG *p_arg)
/*!<
  \Description: Resolve the proper strategy for the given speed
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSpeed");

    /*
       Resolve the transition that is need to perform the
       requested speed change
    */
    switch (m_current_strategy.positioner_config.mode)
    {
	/* we were in smooth */
	case E_PB_MODE_SMOOTH:
	    switch (m_pending_strategy.positioner_config.mode)
	    {
		case E_PB_MODE_SMOOTH:
		    /* smooth to smooth - we can keep the content */
		    HandleSetSpeedKeepContent(ms_status);
		    break;
		case E_PB_MODE_I_FRAMES_FORWARD:
		case E_PB_MODE_I_FRAMES_REVERSE:
		case E_PB_MODE_DSFF:
		case E_PB_MODE_REVERSE_BLOCKS:
		    /* smooth to all other modes - discard content*/
		    HandleSetSpeedDiscardContent(ms_status, p_arg);
		    break;
		default:
		    MS_ASSERT_ZERO("Invalid playback mode");
		    break;
	    }
	    break;

	    /* we were in reverse GOPs */
	case E_PB_MODE_REVERSE_BLOCKS:
	    switch (m_pending_strategy.positioner_config.mode)
	    {
		case E_PB_MODE_REVERSE_BLOCKS:
		    /* smooth to smooth */
		    HandleSetSpeedKeepContent(ms_status);
		    break;
		case E_PB_MODE_SMOOTH:
		case E_PB_MODE_I_FRAMES_REVERSE:
		case E_PB_MODE_DSFF:
		case E_PB_MODE_I_FRAMES_FORWARD:
		    /* change from non-smooth to another mode of non-smooth */
		    HandleSetSpeedDiscardContent(ms_status, p_arg);
		    break;
		default:
		    MS_ASSERT_ZERO("Invalid playback mode");
		    break;
	    }
	    break;

	    /* we were in i-frames or DSFF */
	case E_PB_MODE_I_FRAMES_FORWARD:
	case E_PB_MODE_I_FRAMES_REVERSE:
	case E_PB_MODE_DSFF:
	    switch (m_pending_strategy.positioner_config.mode)
	    {
		case E_PB_MODE_I_FRAMES_FORWARD:
		case E_PB_MODE_SMOOTH:
		case E_PB_MODE_I_FRAMES_REVERSE:
		case E_PB_MODE_DSFF:
		case E_PB_MODE_REVERSE_BLOCKS:
		    /* change from non-smooth to another mode of non-smooth */
		    HandleSetSpeedDiscardContent(ms_status, p_arg);
		    break;
		default:
		    MS_ASSERT_ZERO("Invalid playback mode");
		    break;
	    }
	    break;

	default:
	    MS_ASSERT_ZERO("Invalid playback mode");
	    break;
    }
}

/*------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::HandleSetSpeedKeepContent(
    _in_ MS_STATUS              ms_status)
/*!<
  \Description:
  \Parameters:
  \-
  \-Returns:
  \*-------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSpeedKeepContent");

    XDEBUG_TRACE1_0("-MS_TRANSITION-");

    XERR_GO(ms_status == MS_STATUS_OK);

    /* update current strategy (besides current position and time),
       send the set speed command and  return back to idle.
       @note the pending strategy holds the current position */
    m_current_strategy = m_pending_strategy;

    /* If we changed speed to something other than 0, we assumet that
       we are not at edge of file, hence lower the edge_of_file flag.
       This flag will be raised by buffer_pump, when we reach
       edge of file again */
    if ((m_p_item->IsAtEdgeOfFile()) &&
	(m_current_strategy.speed != 0))
    {
	m_p_item->SetEofStatus(XFALSE, XFALSE);
    }

#ifdef ENABLE_STREAM_TO_NETWORK
    if((m_p_item->GetXconType() == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
       (m_p_command_handler != NULL) && (m_p_command_handler->IsActive())) 
    {
	COMMAND_PARAMS net_command;
	XDEBUG_TRACE1_1("going to call set speed  with p_command_handler = %d", m_p_command_handler);
	net_command.type = E_COMMAND_TYPE_SET_SPEED; 
	net_command.u.set_speed_params.speed = m_p_item->GetParams()->speed ; 
	net_command.u.set_speed_params.should_flush = XFALSE; 
	net_command.u.set_speed_params.is_key_frame = XFALSE; 
	net_command.u.set_speed_params.sync_num = m_command_sync_number; 
	m_p_command_handler->Send(net_command);
    }
    else
    {
#endif
	
	/* First notify item that we are done changing speed
	   and only then call SendSetSpeedCommand.
	   Note: The SendSetSpeedCommand can lead to raising EOCI,
	   therefore we would like to call it only after the NotifySetSpeedComplete.
	   So we will first raise the speed done notification to the client,
	   and only after that raise the EOCI (which was trigered from this set speed) */
	m_transition_state = E_TRANS_ST_IDLE;
	
	/* if we are done changing speed - notify item */
	NotifySetSpeedComplete(
	    m_current_strategy.speed,
			       ms_status);
	
	/*@tbd ,think where this should be if we are about to send a commnad over the network. */
	SendSetSpeedCommand(&m_current_strategy);
#ifdef ENABLE_STREAM_TO_NETWORK
    }
#endif
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* Go back to idle and return an error */
	m_transition_state = E_TRANS_ST_IDLE;
	NotifySetSpeedComplete(
	    m_current_strategy.speed,
			       ms_status);
    }
}

#ifdef ENABLE_STREAM_TO_NETWORK

void TRANSITION_CONTROLLER::ServerPBOpenDoneCommandCallback(_in_ void 		*p_user_data,
					     _in_ MS_STATUS 	 status)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ServerPBOpenDoneCommandCallback");
    TRANSITION_CONTROLLER *p_this = (TRANSITION_CONTROLLER*)p_user_data; 
    /* restore callback */
    TRANSCONT_JOB_COMPLETE callback =
	p_this->m_callback.u.job_complete;
    XDEBUG_TRACE1_0("-IN-");

    p_this->m_callback.u.job_complete = NULL;

    /* get back to item */
    callback(p_this->m_p_item, status);
}

void TRANSITION_CONTROLLER::ServerPBCloseDoneCommandCallback(_in_ void 	*p_user_data,
					      _in_ MS_STATUS 	 status)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ServerPBCloseDoneCommandCallback");
    TRANSITION_CONTROLLER *p_this = (TRANSITION_CONTROLLER*)p_user_data; 
    /* restore callback */
    TRANSCONT_JOB_COMPLETE callback =
	p_this->m_callback.u.job_complete;
    XDEBUG_TRACE1_0("-IN-");

    p_this->m_callback.u.job_complete = NULL;

    /* get back to item */
    callback(p_this->m_p_item, status);
}


void TRANSITION_CONTROLLER::ServerPBCommandErrorCallback(_in_ void 		*p_user_data,
							 _in_ MS_STATUS 	 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ServerPBCommandErrorCallback");
    TRANSITION_CONTROLLER *p_transition_controller = (TRANSITION_CONTROLLER*)p_user_data; 
    TRANSCONT_JOB_COMPLETE callback;

    XDEBUG_WARN1_1("got error cb from command handler, status = %s", MS_COMMON::StatusToString(ms_status));

    /* sanity check */
    MS_ASSERT((p_transition_controller->m_p_command_handler != NULL) && (p_transition_controller->m_p_command_handler->IsActive()));

    if(p_transition_controller->m_is_while_canceling_command == XTRUE)
    {
	XDEBUG_TRACE1_0("got error cb while canceling - call close.");
	p_transition_controller->m_is_while_canceling_command = XFALSE;
	p_transition_controller->m_p_command_handler->Close();
    }
    else
    {
	if ((p_transition_controller->m_transition_state == E_TRANS_ST_CHANGING_SPEED_WAIT_FOR_CLIENT_RESPONSE) ||
	    (p_transition_controller->m_transition_state == E_TRANS_ST_CHANGING_SPEED_QUERYING_USER_POS) ||
	    (p_transition_controller->m_transition_state == E_TRANS_ST_SPEED_CHANGE_PENDING))
	{
	    /* Notify the actions was failed and raise a fatal error (since MSSI should be raised in this case) */
	    p_transition_controller->HandleSetSpeed(ms_status, NULL);
	    (p_transition_controller->m_p_item)->FatalError(ms_status);
	}
	else if ((p_transition_controller->m_transition_state == E_TRANS_ST_CHANGING_POSITION_WAIT_FOR_CLIENT_RESPONSE) ||
		 (p_transition_controller->m_transition_state == E_TRANS_ST_CHANGING_POS_QUERYING_USER_POS))
	{
	    /* Notify the actions was failed and raise a fatal error (since MSSI should be raised in this case) */
	    p_transition_controller->HandleSetPosition(ms_status, NULL);
	    (p_transition_controller->m_p_item)->FatalError(ms_status);
	}
	else if(p_transition_controller->m_get_position_state == E_GET_POS_ST_QUERYING_POS)
	{
	    /* Notify the actions was failed and raise a fatal error (since MSSI should be raised in this case) */
	    p_transition_controller->HandleGetPosition(ms_status, NULL);
	    (p_transition_controller->m_p_item)->FatalError(ms_status);
	}
	else if (p_transition_controller->m_callback.u.job_complete != NULL )
	{
	    callback = p_transition_controller->m_callback.u.job_complete;
	    p_transition_controller->m_callback.u.job_complete = NULL;
	    callback(p_transition_controller->m_p_item, ms_status);
	}
	else
	{
	    XDEBUG_TRACE1_0("got error cb, while no operation is being done. probably from keep-alive mechanism.");
	    (p_transition_controller->m_p_item)->FatalError(ms_status);
	}
    }
}


void TRANSITION_CONTROLLER::ServerPBCommandRecivedCallback(_in_ void  		*p_user_data,
							   _in_ COMMAND_PARAMS  command_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ServerPBCommandRecivedCallback");
    TRANSITION_CONTROLLER *p_transition_controller = (TRANSITION_CONTROLLER*)p_user_data;	
	NETDEST_FILTER *p_netdest_filter = (NETDEST_FILTER*)p_transition_controller->m_p_item->GetFilter(E_MS_FILTER_TYPE_NET_DEST);
    FILTER_GET_POSITION_DATA position; 
    XBOOL has_advanced = XTRUE;
    TRANSCONT_JOB_COMPLETE callback;
    MS_STATUS status;
    ITEM_VARIABLE item_var;
    position.type = E_FILTER_GET_POSITION_DATA_TYPE_INVALID; /* prevent a compiler warning */

    XDEBUG_TRACE1_1("In, command type = %s", p_transition_controller->m_p_command_handler->CommandTypeToString(command_params.type));

    switch (command_params.type)
    {
	case E_COMMAND_TYPE_SET_SPEED:
	case E_COMMAND_TYPE_FLUSH:
	case E_COMMAND_TYPE_GET_POSITION:
	case E_COMMAND_TYPE_SET_STREAMING_MODE:
	    MS_ASSERT_ZERO("COMMAND: the server should NOT reach here");
	    break;
	case E_COMMAND_TYPE_POSITION_RETRIVED:
	    XDEBUG_TRACE1_3("-MS_GET_API- SERVER_NETWORK GET POSITION RESPONSE : position retrieved is (%ld, %lu), status = %s",
			    MSUTILS::XI64Hi(&command_params.u.pos_retrived_params.position_value),
			    MSUTILS::XI64Low(&command_params.u.pos_retrived_params.position_value),
			    MS_COMMON::StatusToString(command_params.u.pos_retrived_params.result));
	    
	    position.u.pts = command_params.u.pos_retrived_params.position_value; 
	    
	    switch(p_transition_controller->m_last_used_get_pos_method)
	    {		
		case E_GET_POS_METHOD_HEURISTIC:
		case E_GET_POS_METHOD_TPID_MONITORING:
		case E_GET_POS_METHOD_INJECTED_PACKET:
		    position.type = E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER;
		    break;

		case E_GET_POS_METHOD_DISPLAYED_PTS:
		    position.type = E_FILTER_GET_POSITION_DATA_TYPE_PTS;
		    break;
		    
		case E_GET_POS_METHOD_INVALID:
		case E_GET_POS_METHOD_LAST:
		    MS_ASSERT("shouldn't happened");
	    }
	    
	    /*@tbd , shali: the is a generic callback which can revert to different mechanism to retrive the position 
	      if the current position is not acceptable (e.g. MDI couldn't find it ) . 
	      maybe for better usage , we need to add entry in the position algorithm array which will spceify 
	      proper behavior in falure cases. */
	    
	    if(command_params.u.pos_retrived_params.result != MS_STATUS_OK)
	    {
		XDEBUG_TRACE1_0("position retrived return with error, set has_advanced = false");
		has_advanced = XFALSE;
	    }
	    
	    FilterGetPositionCallback(p_transition_controller,
				      has_advanced,
				      position,
				      MS_STATUS_OK);
	    break;
	case E_COMMAND_TYPE_ESTABLISH_CONNECTION:
	    XDEBUG_TRACE1_0("COMMAND:command channel established callback , do nothing...");
			   
	    break;
	case E_COMMAND_TYPE_COMMAND_COMPLETED:
	    status = command_params.u.command_compleated_params.result;
	    switch(command_params.u.command_compleated_params.concrete_command_complete_type)
		{
		    case  E_CONCRETE_COMMAND_COMPLETED_SPEED: 
			XDEBUG_TRACE1_0("COMMAND: callback on set speed returned...");
			ServerPBSpeedCommandComplete(p_transition_controller, status); 
			break;
		    case  E_CONCRETE_COMMAND_COMPLETED_FLUSH:
			XDEBUG_TRACE1_0("COMMAND: callback on set position returned...");
			ServerPBPositionCommandComplete(p_transition_controller,status); 
			break;
		    case E_CONCRETE_COMMAND_COMPLETED_SET_STREAMING_MODE:
			XDEBUG_TRACE1_0("COMMAND: callback on set streaming type returned...");
			
			/*set the jitter for future use  */
			item_var.type = E_ITEM_VAR_TYPE_CLOCKSYNC_JITTER_SET_ON_CLIENT;
			item_var.u.clocksync_jitter_set_on_client.value = command_params.u.command_compleated_params.jitter_set_on_client;
			(p_transition_controller->m_p_item)->SetVariable(&item_var);

			/* set has_video type of IP client */
			item_var.type = E_ITEM_VAR_TYPE_HAS_VIDEO;
			item_var.u.has_video.result= command_params.u.command_compleated_params.client_has_video;
			(p_transition_controller->m_p_item)->SetVariable(&item_var);
			

			/* set encoding type of IP client */
			item_var.type = E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE;
			item_var.u.video_encoding.type = command_params.u.command_compleated_params.client_video_encoding_type;
			(p_transition_controller->m_p_item)->SetVariable(&item_var);

			XDEBUG_TRACE1_1("COMMAND: client_buffer size=%ld",command_params.u.command_compleated_params.client_buffer_size);

			if (command_params.u.command_compleated_params.client_buffer_size <=0)
			{
				MS_ASSERT_ZERO("invalid client buffer size received");
			}
			else
			{		
				p_netdest_filter->SetMaxChunkSize(command_params.u.command_compleated_params.client_buffer_size);
			}
			
			/*notify item  */
			callback = p_transition_controller->m_callback.u.job_complete;
			p_transition_controller->m_callback.u.job_complete = NULL;
			callback(p_transition_controller->m_p_item, status);
			break;
		    case E_CONCRETE_COMMAND_COMPLETED_LAST:
		    case E_CONCRETE_COMMAND_COMPLETED_INVALID:
			MS_ASSERT_ZERO("invalid concrete type of operation complete recived");		    
		    break;
		}
	    break;
	case E_COMMAND_TYPE_INVALID:
	case E_COMMAND_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid type of command recived");
	    break;
	    
    }

}

void TRANSITION_CONTROLLER::ServerPBSpeedCommandComplete(_in_ TRANSITION_CONTROLLER           *p_this,
					_in_ MS_STATUS                        ms_status )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ServerPBSpeedCommandComplete");
    XDEBUG_TRACE1_0("COMMAND: Speed changed received from client..notify complete...");
    if(p_this->m_transition_state == E_TRANS_ST_CHANGING_SPEED_WAIT_FOR_CLIENT_RESPONSE) 
    {    /* Need to call the state machine of transition controller to keep the flow from there ... */
	p_this->HandleSetSpeedDiscardContent(
				     ms_status,
	    NULL);
    }
    else if (p_this->m_transition_state == E_TRANS_ST_SPEED_CHANGE_PENDING)
    {
	/* this was keep content speed change , now return to idle*/

	p_this->m_transition_state = E_TRANS_ST_IDLE;
	/* if we are done changing speed - notify item */
	p_this->NotifySetSpeedComplete(
	    p_this->m_current_strategy.speed,
			       ms_status);
	
	/*@tbd ,think where this should be if we are about to send a commnad over the network. */
	p_this->SendSetSpeedCommand(&p_this->m_current_strategy);
    }
    else
    {
	/* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	MS_ASSERT_ZERO("shouldn't be here");
    }
}


/** 
 * @brief callback received once flush request returned from client (via net) 
 * 
 * @param p_this  transition contoller object. 
 * @param ms_status  operation status. 
 * 
 * @temporal synchronous, immediate 
 */
void TRANSITION_CONTROLLER::ServerPBPositionCommandComplete(_in_ TRANSITION_CONTROLLER *p_this,
					     _in_ MS_STATUS              ms_status )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ServerPBPositionCommandComplete");
    XDEBUG_TRACE1_0("COMMAND: flush done received from client..continue set position flow.....");
    XDEBUG_ASSERT(p_this->m_transition_state == E_TRANS_ST_CHANGING_POSITION_WAIT_FOR_CLIENT_RESPONSE) ;
    /*continue the set position flow...*/
    p_this->HandleSetPosition(ms_status,NULL);
}

#endif
/*---------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::HandleSetSpeedDiscardContent(
    _in_ MS_STATUS                        ms_status,
    _in_ TRANSITION_HANDLE_SET_SPEED_ARG *p_arg)
/*!<
  \Description:
  \Parameters:
  \-
  \-Returns:
  \*-------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSpeedDiscardContent");
    META_TIME 		edge_of_file_time;
    META_PACKET_NUM 	edge_of_file_packet_num;

    XDEBUG_TRACE1_2("-MS_TRANSITION- state=%s, status=%s",
		    TransitionStateToString(m_transition_state),
		    MS_COMMON::StatusToString(ms_status));

    /* First check the given status */
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    switch (m_transition_state)
    {
	/**
	   @bug (hack) We get first get the position and only then halt the streaming
	   due to a limitation in Broadcom drivers.
	   Halt streaming stops the ES filters during the flush of the chunk
	   input and currently broadcom empty the rate buffers when the ES filter
	   is stopped. This causes the get position after the halt to return 0
	   bytes. Therefore we first get the position and then halt the streaming
	*/
	case E_TRANS_ST_SPEED_CHANGE_PENDING:
	    /* special handling for edge of file */
	    if (m_p_item->IsAtEdgeOfFile())
	    {
		/* get edge of file information from Item */
		m_p_item->GetEdgeOfFileInfo(&edge_of_file_time,
				       &edge_of_file_packet_num);

		if ((p_arg == NULL) || (p_arg->arg.p_set_speed_params == NULL))
		{
		    XDEBUG_ERR1_0("E_TRANS_ST_SPEED_CHANGE_PENDING: "
				  "required arguments are NULL!");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		/* If we changed speed to something other than 0, we assumet that
		   we are not at edge of file, hence lower the edge_of_file flag.
		   This flag will be raised by buffer_pump, when we reach
		   edge of file again */
		if (p_arg->arg.p_set_speed_params->new_speed != 0)
		{
		    m_p_item->SetEofStatus(XFALSE, XFALSE);
		}

		/* keep users position in the pending strategy */
		m_pending_strategy.positioner_config.start_time64 =
		    edge_of_file_time;
		m_pending_strategy.positioner_config.start_packet_num64 =
		    edge_of_file_packet_num;

		/* halt the streaming and wait for the chain to halt */
		/* If needed halt the pumping */
		if (m_is_pumping_enabled)
		{
		    m_transition_state = E_TRANS_ST_CHANGING_SPEED_HALTING_PUMPING;
		    m_p_buffer_pump->ControlPumping(XFALSE, PumpingHaltedCallback,(void*)this);
		}
		else
		{
		    /* if both buffer and pumping are disabled, then there's no need for transition -
		       just store the new speed */
		    XDEBUG_ASSERT(m_is_buffering_enabled);
		    m_transition_state = E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING;
		    m_p_buffer_pump->ControlBuffering(XFALSE, BufferingHaltedCallback,(void*)this);
		}
	    }
	    else /* not edge of file */
	    {
		/* Query the position of the user (in packets) */
		m_transition_state =
		    E_TRANS_ST_CHANGING_SPEED_QUERYING_USER_POS;
		QueryDisplayedPosition();
	    }
	    break;

	case E_TRANS_ST_CHANGING_SPEED_QUERYING_USER_POS:
	    /*
	       Update position in packets and Convert the user position in
	       packets to position in time
	    */
	    if ((p_arg == NULL) || (p_arg->arg.p_user_position_info == NULL))
	    {
		XDEBUG_ERR1_0("E_TRANS_ST_CHANGING_SPEED_QUERYING_USER_POS: "
			      "required arguments are NULL!");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }

	    if (p_arg->arg.p_user_position_info->has_advanced)
	    {
		m_transition_state =
		    E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_TIME;
		
		switch(p_arg->arg.p_user_position_info->pos_data.type)
		{		       
		    case E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER:
		    case E_FILTER_GET_POSITION_DATA_TYPE_PTS:
			ResolveUserTime( p_arg->arg.p_user_position_info);
			break;
		    case E_FILTER_GET_POSITION_DATA_TYPE_TIME:
			/*even if we got the position time itself we're going to get the packet number,
			  as we may need it later in case the 'last known position' will be needed */
			XDEBUG_TRACE1_0("get position return time. going to convert it to packet so we'll have full position info");
			ResolveUserPlayPacket(p_arg->arg.p_user_position_info);
			break;
			
		    case E_FILTER_GET_POSITION_DATA_TYPE_INVALID:
		    case E_FILTER_GET_POSITION_DATA_TYPE_LAST:
			MS_ASSERT("shouldn't be here with invalid position data type");
			break;
		}
	    }
	    /* if position didn't advance, use latest position instead */
	    else
	    {
		m_transition_state =
		    E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_POS;
		ResolvePlaybackTimeAndPacket(
		    m_current_strategy.positioner_config.start_time64,
		    MS_REF_POINT_START);
	    }
	    break;

	case E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_TIME:
	    if ((p_arg == NULL) || (p_arg->arg.p_user_time == NULL))
	    {
		XDEBUG_ERR1_0("E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_TIME: "
			      "required arguments are NULL!");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }

	    /* Keep the users current position in the pending strategy */
	    m_pending_strategy.positioner_config.start_time64 =
		p_arg->arg.p_user_time->time64;
	    m_pending_strategy.positioner_config.start_packet_num64 =
		p_arg->arg.p_user_time->new_packet_num64;

	    /* halt the streaming and wait for the chain to halt */
	    /* If needed halt the pumping */
	    if (m_is_pumping_enabled)
	    {
		m_transition_state = E_TRANS_ST_CHANGING_SPEED_HALTING_PUMPING;
		m_p_buffer_pump->ControlPumping(XFALSE, PumpingHaltedCallback,(void*)this);
	    }
	    else
	    {
		/* if both buffer and pumping are disabled, then there's no need for transition -
		   just store the new speed */
		XDEBUG_ASSERT(m_is_buffering_enabled);
		m_transition_state = E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING;
		m_p_buffer_pump->ControlBuffering(XFALSE, BufferingHaltedCallback,(void*)this);
	    }
	    break;

	case E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_POS:
	    if ((p_arg == NULL) || (p_arg->arg.p_converted_packet_num == NULL))
	    {
		XDEBUG_ERR1_0("E_TRANS_ST_CHANGING_SPEED_RESOLVE_USE_POS: "
			      "required arguments are NULL!");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    /* keep users position in the pending strategy */
	    m_pending_strategy.positioner_config.start_time64 =
		*p_arg->arg.p_converted_packet_num->p_new_time64;
	    m_pending_strategy.positioner_config.start_packet_num64 =
		*p_arg->arg.p_converted_packet_num->p_packet_num64;

	    /* halt the streaming and wait for the chain to halt */
	    /* If needed halt the pumping */
	    if (m_is_pumping_enabled)
	    {
		m_transition_state = E_TRANS_ST_CHANGING_SPEED_HALTING_PUMPING;
		m_p_buffer_pump->ControlPumping(XFALSE, PumpingHaltedCallback,(void*)this);
	    }
	    else
	    {
		/* if both buffer and pumping are disabled, then there's no need for transition -
		   just store the new speed */
		XDEBUG_ASSERT(m_is_buffering_enabled);
		m_transition_state = E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING;
		m_p_buffer_pump->ControlBuffering(XFALSE, BufferingHaltedCallback,(void*)this);
	    }
	    break;

 	case E_TRANS_ST_CHANGING_SPEED_HALTING_PUMPING:
	    /* continue to halt the buffering */
	    XDEBUG_ASSERT(m_is_buffering_enabled);
	    m_transition_state = E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING;
	    m_p_buffer_pump->ControlBuffering(XFALSE, BufferingHaltedCallback,(void*)this);
	    break;

	case E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING:
	    /* we also need to halt the positioner which may still
	       be active searching for the next trick position
	       and issueing new packet offset commands */
	    ms_status = m_p_positioner->UnConfigure();
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* notify security/position_tracker filter that the next new packet offset is the
	       first one after a change position */
	    XDEBUG_TRACE2_0(
		" HandleSetSpeed , moving state to E_TRANS_ST_CHANGING_SPEED_RESET_SECURITY_PENDING"
		"waiting for reset to completed");
	    m_transition_state =
		E_TRANS_ST_CHANGING_SPEED_RESET_SECURITY_PENDING;    

	    ResetInjectionPosition();
	    break;
	case E_TRANS_ST_CHANGING_SPEED_RESET_SECURITY_PENDING:
	    XDEBUG_TRACE2_0(" state E_TRANS_ST_CHANGING_SPEED_RESET_SECURITY_PENDING");
	    /* we can now empty the buffers */
#ifdef ENABLE_STREAM_TO_NETWORK
	    if((m_p_item->GetXconType() == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
	       (m_p_command_handler != NULL) && (m_p_command_handler->IsActive())) 
	    {
		   
		COMMAND_PARAMS net_command;

		m_transition_state =
		    E_TRANS_ST_CHANGING_SPEED_WAIT_FOR_CLIENT_RESPONSE;

		XDEBUG_TRACE1_1("COMMAND: going to call set speed with flush.   = %d", m_p_command_handler);
		net_command.type = E_COMMAND_TYPE_SET_SPEED; 
		net_command.u.set_speed_params.speed = m_p_item->GetParams()->speed ; 
		net_command.u.set_speed_params.should_flush = XTRUE; 
		net_command.u.set_speed_params.is_key_frame = (XBOOL)((m_pending_strategy.positioner_config.mode == E_PB_MODE_I_FRAMES_REVERSE) ||
								(m_pending_strategy.positioner_config.mode == E_PB_MODE_I_FRAMES_FORWARD));
		net_command.u.set_speed_params.key_frame_display_interval = m_pending_strategy.key_frame_display_interval; 
		net_command.u.set_speed_params.sync_num = (++m_command_sync_number); 
		XDEBUG_TRACE1_1("COMMAND: sent command with sync number : %d " , net_command.u.set_speed_params.sync_num);
		
		m_p_netdest_filter->SetChunkSyncNumber(net_command.u.set_speed_params.sync_num);
		
		m_p_command_handler->Send(net_command);
	    }
	    /* In case of local playback in network environment... */
	    else
	    {
		m_transition_state =
		    E_TRANS_ST_CHANGING_SPEED_EMPTYING_BUFFERS;
		m_p_buffer_pump->EmptyBuffers(XTRUE, BuffersEmptiedCallback ,(void*)this);
	    }
	    break; 

	case E_TRANS_ST_CHANGING_SPEED_WAIT_FOR_CLIENT_RESPONSE: 
#endif
	    m_transition_state =
		E_TRANS_ST_CHANGING_SPEED_EMPTYING_BUFFERS;
	    m_p_buffer_pump->EmptyBuffers(XTRUE, BuffersEmptiedCallback ,(void*)this);
	    break;

	case E_TRANS_ST_CHANGING_SPEED_EMPTYING_BUFFERS:
	    /*
	      send the speed command, resume streaming and change state back to idle.
	      note that we set speed before we configure positioner,
	      so that we know the play direction when a "new packet
	      offset" is sent (result of positioner configure).
	    */
	    /*
	       NOTE: We cannot update the current_strategy with the pending_strategy
	       until we finish the transition and get back to idle.
	       The reason is that this function is recalled after each step, and
	       we reach this function only if the current_strategy is different than
	       the pending_strategy.
	       This should be fixed when the code moves to state machines.
	    */
	    /* @note error handling, Yanor:
	       Set speed is not waiting for async cdi calls to return.
	       in case of failure, display is raising an ITEM_FatalError.
	       It is ok, because it is done only after the setspeed
	       is finished, and callback sent to client.
	       If there would be an async work after this cmd, then it
	       is possible that a FatalError will arrive to shim BEFORE
	       the setspeed callback, WHICH WILL MESS SHIM'S CODE.
	    */

	    SendSetSpeedCommand(&m_pending_strategy);
	    ms_status =m_p_positioner->Configure(&m_pending_strategy.positioner_config);
	    XERR_GO(ms_status == MS_STATUS_OK);

	    /* resume buffering */
	    XDEBUG_ASSERT(m_is_buffering_enabled);
	    m_transition_state = E_TRANS_ST_CHANGING_SPEED_RESUMING_BUFFERING;
	    m_p_buffer_pump->ControlBuffering(XTRUE, BufferingResumedCallback,(void*)this);
	    break;

	case E_TRANS_ST_CHANGING_SPEED_RESUMING_BUFFERING:
	    if (m_is_pumping_enabled)
	    {
		m_transition_state = E_TRANS_ST_CHANGING_SPEED_RESUMING_PUMPING;
		m_p_buffer_pump->ControlPumping(XTRUE, PumpingResumedCallback,(void*)this);
	    }
	    else
	    {
		m_transition_state = E_TRANS_ST_IDLE;

		/* keep the updated speed and position in the current strategy struct */
		m_current_strategy = m_pending_strategy;

		/* we are done changing speed - notify item */
		NotifySetSpeedComplete(
		    m_current_strategy.speed,
		    ms_status);
	    }
	    break;

	case E_TRANS_ST_CHANGING_SPEED_RESUMING_PUMPING:
	    m_transition_state = E_TRANS_ST_IDLE;

	    /* keep the updated speed and position in the current strategy struct */
	    m_current_strategy = m_pending_strategy;

	    /* we are done changing speed - notify item */
	    NotifySetSpeedComplete(
		m_current_strategy.speed,
				   ms_status);
	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected state in the speed controller"
			   " when changing speed");
	    break;
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* Go back to idle and return an error */
	m_transition_state = E_TRANS_ST_IDLE;
	NotifySetSpeedComplete(m_current_strategy.speed,
			       ms_status);
    }
}

void TRANSITION_CONTROLLER::AddToVirtualBoundaryStartOffset(
                                        _in_    XI64    in_position,
                                        _in_    XI64    in_pkt_offset,
                                        _out_    XI64    *p_out_position,
                                        _out_    XI64    *p_out_pkt_offset)
{
    XDEBUG_DEFINE_FUNC_INFO("SubstractFromVirtualBoundaryStartOffset");
    XI64    temp_time;
    XI64    temp_position;
    
    XI64SetLong(&temp_time, (XLONG) 0x00, (XULONG) 0x00);
    XI64SetLong(&temp_position, (XLONG) 0x00, (XULONG) 0x00);
    
    m_p_item->GetLowerVirtualBoundary(&temp_time, &temp_position);
    
    XI64Add(p_out_position, &in_position, &temp_time);
    XI64Add(p_out_pkt_offset, &in_pkt_offset, &temp_position);
}


/*-------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::HandleGetPosition(
    _in_ MS_STATUS              ms_status,
    _in_ GET_POSITION_ARG      *p_get_pos_arg)
/*!<
  \Description:
  \Parameters:
  \-
  \-Returns:
  \*-------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetPosition");

    /* if have error status, jump to end */
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    switch(m_get_position_state)
    {
	case E_GET_POS_ST_QUERYING_POS:
            /* check if filters have advanced more than last set_position */
            if (! p_get_pos_arg->arg.p_user_position_info->has_advanced)
            {
                XI64    position;

                XI64SetLong(&position, (XLONG) 0x00, (XULONG) 0x00);

                /* go back to idle state */
                m_get_position_state = E_GET_POS_ST_IDLE;

                if(XI64Equal(&m_last_valid_position,&ms_minus_one64))
                {
                    /* return last position set */
                    XI64Set(&position, &m_current_strategy.positioner_config.start_time64);
                }
                else
                {
                    /* return last valid position */
                    XI64Set(&position, &m_last_valid_position);
                }
                NotifyGetPositionComplete(
                        position,
                        ms_status);
            }
	    else
	    {
		if(p_get_pos_arg->arg.p_user_position_info->pos_data.type == E_FILTER_GET_POSITION_DATA_TYPE_TIME)
                {
                    /* go back to idle state */
		    m_get_position_state  = E_GET_POS_ST_IDLE;
		    
                    /* notify item that get position has been completed */
                    NotifyGetPositionComplete(p_get_pos_arg->arg.p_user_position_info->pos_data.u.time,
                                              ms_status);
                }
                else /* going to convert packet/pts of the position to time */
                {
		    /* go to next state */
		    m_get_position_state = E_GET_POS_ST_RESOLVE_USER_TIME;
		    
		    /* convert last filter position to time */
		    ResolveUserTime(
			p_get_pos_arg->arg.p_user_position_info);
                }
		
	    }
	    break;

	case E_GET_POS_ST_RESOLVE_USER_TIME:
	    /* go back to idle state */
	    m_get_position_state = E_GET_POS_ST_IDLE;

	    /* notify item that get position has been completed */
	    NotifyGetPositionComplete(p_get_pos_arg->arg.p_user_time->time64,
				      ms_status);
	    break;

	default:
	    MS_ASSERT_ZERO("event at unexpected state");
	    break;
    }

XDEBUG_EXIT_POINT:
    /* if error - inform to item */
    if (ms_status != MS_STATUS_OK)
    {
	/* Go back to idle and return an error */
	m_get_position_state = E_GET_POS_ST_IDLE;
	NotifyGetPositionComplete(ms_zero64, ms_status);
    }
}



/**
 * @brief Gets time and playback from which playback can run for the given time.
 * The given time may only change if it is not possible to play
 * in that time. This can happen because:
 * a) the given time is before the beginning
 * b) the given time is after the end of the recording
 * c) the given time is too close to the end of the recording.
 *
 * @param time64 the time to convert.
 * @param ref_point defines whether the specified time is from the beginning,
 *
 * @temporal asynchronous, long
 * @sa
 */
void TRANSITION_CONTROLLER::ResolvePlaybackTimeAndPacket(
    XI64                  time64,
    MS_REF_POINT          ref_point)
{

    XDEBUG_DEFINE_FUNC_INFO("ResolvePlaybackTimeAndPacket");

    ITEM_VARIABLE                item_var;

    XDEBUG_ASSERT(ref_point == MS_REF_POINT_START ||
		  ref_point == MS_REF_POINT_END);

    /* get meta context */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    /* If request is relative to end - first get offset from start */
    if (ref_point == MS_REF_POINT_END)
    {
	MDI_SERVER_MetaMstConvertTime(
	    GetRequestedTimeInOffsetFromStartCallback,
	    this, /* user data */
	    item_var.u.metadata_context.context,
	    (int)META_ORIGIN_END,
	    time64);

    }
    else if (ref_point == MS_REF_POINT_START)
    {
	/* otherwise we can store it */
	m_requested_playback_time = time64;

	/* continue to get the end time from MDI */
	MDI_SERVER_MetaMstConvertTime(
	    ResolveMDIEndTimeCallback,
	    this, /* user data */
	    item_var.u.metadata_context.context,
	    (int)META_ORIGIN_END,
	    ms_zero64);
    }
    else
    {
	/*
	   cannot handle ref point current, this should be done by first
	   checking in MS what is the current position from and
	   add/reduce the required offset
	*/

	XDEBUG_ASSERT_ZERO("Should not happen");

	/* continue with transition with an error */
	FinishResolvePlaybackTimeAndPacket(MS_STATUS_ERROR,
                                           NULL,
                                           NULL);
    }
}

/**
 * @brief Callback from conversion of the requested time from ref point from end.
 *
 * @param p_info Result from MDI server
 *
 * @temporal asynchronous, immediate
 * @sa
 */
void TRANSITION_CONTROLLER::GetRequestedTimeInOffsetFromStartCallback(
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetRequestedTimeInOffsetFromStartCallback");

    ITEM_VARIABLE                item_var;

    if ((p_info->ms_meta_status == MS_META_SUCCESS) ||
	(p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
	(p_info->ms_meta_status == MS_META_WARN_AFTER_END))
    {
	/* save the time from start */
	m_requested_playback_time = p_info->u.convert_data.new_time;

	/* get meta context */
	m_p_item->GetVariable(
	    E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

	/* continue to get the end time from MDI */
	MDI_SERVER_MetaMstConvertTime(
	    ResolveMDIEndTimeCallback,
	    this, /* user data */
	    item_var.u.metadata_context.context,
	    (int)META_ORIGIN_END,
	    ms_zero64);
    }
    else /* error */
    {
	XDEBUG_ASSERT_ZERO("Should not happen");

	/* continue with transition with an error */
	FinishResolvePlaybackTimeAndPacket(MS_STATUS_MDI_ERROR,
                                           NULL,
                                           NULL);
    }
}

/**
 * @brief Callback from mdi returning the end time from MDI
 *
 * @param p_info Result from MDI server
 *
 * @temporal asynchronous, immediate
 * @sa
 */
void TRANSITION_CONTROLLER::ResolveMDIEndTimeCallback(
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveMDIEndTimeCallback");

    MS_STATUS                    ms_status = MS_STATUS_OK;
#ifndef MS_STREAM_IMPORT_FUSION
    ITEM_VARIABLE                item_var;
    const char *                 p_path_name;
#endif /* not MS_STREAM_IMPORT_FUSION */
    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* if the operation was completed successfully - send the event */
    if ((p_info->ms_meta_status == MS_META_SUCCESS) ||
	(p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
	(p_info->ms_meta_status == MS_META_WARN_AFTER_END))
    {
	/* save the end time from mdi */
	m_mdi_end_time = p_info->u.convert_data.new_time;

#ifndef MS_STREAM_IMPORT_FUSION
	/* continue to get the file end time - first we get the file size */
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_SOURCE_FILE_NAME,
			      &item_var);

        MS_ASSERT(item_var.u.source_file.p_name != NULL);

	p_path_name = item_var.u.source_file.p_name;

	FS_SERVER_GetSize(ResolveFileSizeCallback,
                          p_path_name,
                          this);

#else /* MS_STREAM_IMPORT_FUSION */
	/* Can't call FS_SERVER_GetSize, since vfile is not locally exist on SP-client, so store mdi_end_time in file end time */
	m_file_end_time = m_mdi_end_time;

	/* find the last playback position which is before the file end */
	ResolvePlayablePosition();
#endif
    }
    else /* error */
    {
        XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
    }

XDEBUG_EXIT_POINT:

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ASSERT_ZERO("Should not happen");

	/* continue with transition with an error */
	FinishResolvePlaybackTimeAndPacket(ms_status,
                                           NULL,
                                           NULL);
    }
}


/**
 * @brief get the file size callback function.
 * callback for FS_SERVER_GetSize.
 * @param p_response - contains the file size and the status.
 *
 * @temporal synchronous, immediate
 */
void TRANSITION_CONTROLLER::ResolveFileSizeCallbackHandler(
    _in_ FSSERVER_CLIENT_RESPONSE  *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveFileSizeCallback");
    ITEM_VARIABLE  item_var;
    XI64           size_on_disk_in_packets64;
    XI64           packet_size64;

    /* check the status */
    if(p_response->response.response_get_size.size_stat ==
       E_FSSERVER_STATUS_SUCCESS)
    {
	/* get meta context */
	m_p_item->GetVariable(
	    E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

	/* convert the size returned to packet size in XI64 form*/
	XI64SetLong(&packet_size64 ,0 ,m_p_item->GetPacketSize());

	/* calculate number of packets on disk */
	XI64Div(&size_on_disk_in_packets64 ,
		&p_response->response.response_get_size.size,
		&packet_size64);

	/* continue to convert the file size to time */
	MDI_SERVER_MetaConvertPacketToTime_MsPacketCount(
	    ResolveStreamFileEndTimeCallback,
	    this, /* user data */
	    item_var.u.metadata_context.context,
	    size_on_disk_in_packets64);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Should not happen");

	/* continue with transition with an error */
	FinishResolvePlaybackTimeAndPacket(MS_STATUS_FILE_ERROR,
                                           NULL,
                                           NULL);
    }
}


/**
 * @brief Callback from mdi returning the end time of the file size
 *
 * @param p_info Result from MDI server
 *
 * @temporal synchronous, immediate
 */
 void TRANSITION_CONTROLLER::ResolveStreamFileEndTimeCallback(
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveStreamFileEndTimeCallback");

    /* must return ok because */
    if ((p_info->ms_meta_status == MS_META_SUCCESS) ||
	(p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
	(p_info->ms_meta_status == MS_META_WARN_AFTER_END))
    {
	XDEBUG_TRACE1_4("packet 2 time conversion complete - "
			"result is newTime=(%ld, %lu), packet=(%ld, %lu)",
			MSUTILS::XI64Hi(&p_info->u.convert_data.new_time),
			MSUTILS::XI64Low(&p_info->u.convert_data.new_time),
			MSUTILS::XI64Hi(&p_info->u.convert_data.new_packet_num),
			MSUTILS::XI64Low(&p_info->u.convert_data.new_packet_num));

	/* store file end time */
	m_file_end_time = p_info->u.convert_data.new_time;

	/* find the last playback position which is before the file end */
	ResolvePlayablePosition();
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Should not happen");

	/* continue with transition */
	FinishResolvePlaybackTimeAndPacket(MS_STATUS_MDI_ERROR,
                                           NULL,
                                           NULL);
    }
}



/**
 * @brief resolves the time and packet of the position which playback can start from.
 * This function is called after the stream file was found to be shorter than MDI.
 * In this case we do not want to start from the exact EOF, since we may not have any data
 * to stream. In I-frame TMs this could cause streaming to get stuck without raising EOF.
 * @hack This is actually a hack since the chain should be able to recover from this. This
 * solution does not solve the problem of showing the last I-frame when reaching EOF in
 * I-frame TMs. The best solution is that disk source will somehow communicate it's end
 * point to positioner which can make the adjustment in order to show the last I-frame.
 * @param p_packet_number64 pointer to packet number to convert
 *
 * @temporal asynchronous, long

*/
void TRANSITION_CONTROLLER::ResolvePlayablePosition()
{
    XDEBUG_DEFINE_FUNC_INFO("ResolvePlayablePosition");

    ITEM_VARIABLE item_var;
    XI64 time64;
    XI64 temp64;

    /* set time64 to be in the min time between MDI and stream */
    if (XI64GR(&m_mdi_end_time, &m_file_end_time))
    {
	time64 = m_file_end_time;
    }
    else
    {
	time64 = m_mdi_end_time;
    }

    /*
       subtract MinPlayOffsetFromEOF64 so that time64 is the
       highest time we can playfrom
    */
    XI64Sub(&time64,
	    &time64,
	    &MinPlayOffsetFromEOF64);

    /*
       set the time to the requested time only if is before the last
       playback position
    */
    if (XI64GR(&time64, &m_requested_playback_time))
    {
	time64 = m_requested_playback_time;
    }

    XDEBUG_TRACE1_10("requested_playback_time=[%ld, %lu], mdi_end_time=[%ld, %lu], "
		     "file_end_time=[%ld, %lu], MinPlayOffsetFromEOF=[%ld, %lu], "
		     "time64=[%ld, %lu].",
 		     MSUTILS::XI64Hi(&m_requested_playback_time),
 		     MSUTILS::XI64Low(&m_requested_playback_time),
 		     MSUTILS::XI64Hi(&m_mdi_end_time),
 		     MSUTILS::XI64Low(&m_mdi_end_time),
 		     MSUTILS::XI64Hi(&m_file_end_time),
 		     MSUTILS::XI64Low(&m_file_end_time),
 		     MSUTILS::XI64Hi(&MinPlayOffsetFromEOF64),
 		     MSUTILS::XI64Low(&MinPlayOffsetFromEOF64),
 		     MSUTILS::XI64Hi(&time64),
 		     MSUTILS::XI64Low(&time64));

    /* @hack continue to reduce in case of I-frame trick modes */
    switch (m_current_strategy.positioner_config.mode)
    {
	case E_PB_MODE_SMOOTH:
	case E_PB_MODE_REVERSE_BLOCKS:
	case E_PB_MODE_I_FRAMES_REVERSE:
	    /* no need to go further back */
	    break;

	case E_PB_MODE_I_FRAMES_FORWARD:
	    /*
	      Mimit positioner behavior and go one skip back
	      so that it won't reach EOF when streaming the first I-frame
	      (which is acutally the last in the stream)
	    */
	    XI64SetLong(&temp64, 0,
			m_current_strategy.positioner_config.params.i_frames_config_params.time_between_skips);
	    if(XI64GE(&time64 , &temp64))
	    {
		XI64Sub(&time64,
			&time64,
			&temp64);
		XDEBUG_TRACE3_3("In I-frame FW, new time=[%ld, %lu], time_between_skips=%lu",
				MSUTILS::XI64Hi(&time64),
				MSUTILS::XI64Low(&time64),
				m_current_strategy.positioner_config.params.i_frames_config_params.time_between_skips);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("IN IFRAME but last_playable_position is less then time_between_skip, CAN'T go back");
	    }
	    break;

	case E_PB_MODE_DSFF:
	case E_PB_MODE_INVALID:
	case E_PB_MODE_LAST:
	    MS_ASSERT_ZERO("invalid strategy");
	    break;
    }

    /* cannot go before zero offset of the recording */
    if (XI64Negative(&time64))
    {
	XDEBUG_TRACE1_0("time is negtive! put 0 instead");
	XI64SetLong(&time64, 0, 0);
    }

    /* get meta context */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    /* convert the new time to packet */
    MDI_SERVER_MetaMstConvertTime(
	ResolveFinalPlaybackTimeCallback,
	this, /* user data */
	item_var.u.metadata_context.context,
	(int)META_ORIGIN_RECORD_BEGIN,
	time64);
}

/**
 * @brief Callback when we resolve the final playback
 * after possibly reducing the time so that it will be in playable position.
 *
 * @param p_info Result from MDI server
 *
 * @temporal synchronous, immediate
 * @sa ResolvePlayablePosition
 */
void TRANSITION_CONTROLLER::ResolveFinalPlaybackTimeCallback(
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveFinalPlaybackTimeCallback");

    MS_STATUS ms_status = MS_STATUS_OK;

    if ((p_info->ms_meta_status != MS_META_SUCCESS) &&
	(p_info->ms_meta_status != MS_META_WARN_BEFORE_BEGIN) &&
	(p_info->ms_meta_status != MS_META_WARN_AFTER_END))
    {
	XDEBUG_ASSERT_ZERO("Not possible");
	XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
    }

    XDEBUG_TRACE1_4("time 2 packet conversion complete - "
		    "result packet is [%ld, %lu], time=[%ld, %lu].",
		    MSUTILS::XI64Hi(&p_info->u.convert_data.new_packet_num),
		    MSUTILS::XI64Low(&p_info->u.convert_data.new_packet_num),
		    MSUTILS::XI64Hi(&p_info->u.convert_data.new_time),
		    MSUTILS::XI64Low(&p_info->u.convert_data.new_time));

XDEBUG_EXIT_POINT:
    /* continue with transition */
    FinishResolvePlaybackTimeAndPacket(ms_status,
                                       &p_info->u.convert_data.new_packet_num,
                                       &p_info->u.convert_data.new_time);
}

/**
 * @brief after receiving the time and packet
 * (possibly after adjustment according to end of file), continue
 * accroding to transition state.
 *
 * @param[in] packet_num64    packet in XI64 format
 * @param[in] new_time64      time in XI64 format
 *
 * @temporal synchronous, immediate
 */
void TRANSITION_CONTROLLER::FinishResolvePlaybackTimeAndPacket(_in_ MS_STATUS   ms_status,
						_in_ const XI64 *packet_num64,
						_in_ const XI64 *new_time64)
{
    XDEBUG_DEFINE_FUNC_INFO("FinishResolvePlaybackTimeAndPacket");

    TRANSITION_HANDLE_PREPARE_ARG 	prepare_arg;
    GET_POSITION_ARG 			get_pos_arg;
    TRANSITION_HANDLE_SET_POS_ARG 	set_pos_arg;
    TRANSITION_HANDLE_SET_SPEED_ARG 	set_speed_arg;
    USER_TIME_INFO 			user_time_info;
    TIME_CONVERSION_RESULTS 		results;

    results.p_packet_num64 = packet_num64;
    results.p_new_time64   = new_time64;

    if (NULL!=packet_num64 && NULL!=new_time64)
    {
	XDEBUG_TRACE2_5("packet number=[%ld, %lu], time=[%ld, %lu], transition state=%s.",
			MSUTILS::XI64Hi(packet_num64),
			MSUTILS::XI64Low(packet_num64),
			MSUTILS::XI64Hi(new_time64),
			MSUTILS::XI64Low(new_time64),
			TransitionStateToString(m_transition_state));
    }
    else
    {
	XDEBUG_WARN1_2("MS_Status = %s, transition state = %s",MS_COMMON::StatusToString(ms_status),TransitionStateToString(m_transition_state));
    }


    switch(m_transition_state)
    {
	case E_TRANS_ST_PREPARING_CONVERTING_TIME:
	    prepare_arg.arg.p_conversion_results = &results;
	    HandlePrepareInitialStrategy(ms_status, &prepare_arg);
	    break;

	case E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS:
	    set_pos_arg.arg.p_conversion_results = &results;
	    HandleSetPosition(ms_status, &set_pos_arg);
	    break;

	case E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_POS:
	    set_speed_arg.arg.p_converted_packet_num = &results;
	    HandleSetSpeed(ms_status, &set_speed_arg);
	    break;

	default:
	    if (m_get_position_state == E_GET_POS_ST_RESOLVE_USER_TIME)
	    {
		XDEBUG_TRACE2_0("Get position state");
		user_time_info.time64 = *results.p_new_time64;
		/* corrected packet_num is not used currently in get position,
		   but update anyhow */
		user_time_info.new_packet_num64 = *results.p_packet_num64;
		get_pos_arg.arg.p_user_time = &user_time_info;
		HandleGetPosition(ms_status, &get_pos_arg);
	    }
	    else
	    {
		MS_ASSERT_ZERO("Convert time not expected at this state");
	    }
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::SendSetSpeedCommand(
    _in_ const PLAYBACK_STRATEGY *p_strategy)
/*!<
  \Description: Send a speed command for the current strategy to the source
  of the chain.
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendSetSpeedCommand");

    CMD command;

    /* build the command according to the current strategy */
    command.type = E_CMD_TYPE_DEST;
    command.data.dest_cmd.tag = E_DEST_CMD_SET_SPEED_TAG;
    command.data.dest_cmd.data.set_speed_data.p_item = m_p_item;
    command.data.dest_cmd.data.set_speed_data.speed = p_strategy->speed;
    command.data.dest_cmd.data.set_speed_data.display_slave_mode = false;

    switch (p_strategy->positioner_config.mode)
    {
	case E_PB_MODE_SMOOTH:
	    command.data.dest_cmd.data.set_speed_data.is_reverse_blocks = XFALSE;
	    command.data.dest_cmd.data.set_speed_data.is_key_frame = XFALSE;
	    break;
	case E_PB_MODE_REVERSE_BLOCKS:
	    command.data.dest_cmd.data.set_speed_data.is_reverse_blocks = XTRUE;
	    command.data.dest_cmd.data.set_speed_data.is_key_frame = XFALSE;
	    break;
	case E_PB_MODE_DSFF:
	    command.data.dest_cmd.data.set_speed_data.is_reverse_blocks = XFALSE;
	    command.data.dest_cmd.data.set_speed_data.is_key_frame = XFALSE;
	    /* override speed to dsff speed */
	    command.data.dest_cmd.data.set_speed_data.speed = DsffSpeed;
	    break;
	case E_PB_MODE_I_FRAMES_FORWARD:
	case E_PB_MODE_I_FRAMES_REVERSE:
	    command.data.dest_cmd.data.set_speed_data.is_reverse_blocks = XFALSE;
	    command.data.dest_cmd.data.set_speed_data.is_key_frame = XTRUE;
	    command.data.dest_cmd.data.set_speed_data.key_frame_display_interval =
		p_strategy->key_frame_display_interval;
	    command.data.dest_cmd.data.set_speed_data.is_key_frame = XTRUE;
	    break;
	case E_PB_MODE_INVALID:
	case E_PB_MODE_LAST:
	    MS_ASSERT_ZERO("invalid strategy");
	    break;
    }

    /* fire the command */
    (m_p_item->GetFirstFilter())->Command(&command);

    return;
}

/*---------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::SetPlaybackTime(
    XI64                  time64,
    MS_REF_POINT          ref_point)
/*!<
  \Description: Request the mdi server to notify MDI where we are playing (using SetPlaybackTime)
  number. The response will be recieved in SetPlaybackTimeCallback function.
  \Parameters:
  \- time64 : the time to set.
  \- ref_point : defines whether the specified time is from the beginning,
  current location, or end fo the file
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetPlaybackTime");

    /*
      Set the default to file begin since
      there no invalid value to this enum
    */
    int meta_origin = (int)META_ORIGIN_RECORD_BEGIN;
    ITEM_VARIABLE item_var;

    switch (ref_point)
    {
	case MS_REF_POINT_START:
	    meta_origin = (int)META_ORIGIN_RECORD_BEGIN;
	    break;
	case MS_REF_POINT_END:
	    meta_origin = (int)META_ORIGIN_END;
	    break;
	case MS_REF_POINT_CURRENT:
	    if (XI64Negative(&time64))
	    {
		meta_origin = (int)META_ORIGIN_BACKWARD;
		XI64Mul(&time64, &time64, &ms_minus_one64);
	    }
	    else
	    {
		meta_origin = (int)META_ORIGIN_FORWARD;
	    }
	    break;
	default:
	    XDEBUG_ERR1_1("meta_origin %d, invalid", meta_origin);
	    XDEBUG_ASSERT_ZERO("meta_origin invalid");
	    break;
    }

    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    MDI_SERVER_MetaSetPlaybackTime(
	SetPlaybackTimeCallback,
	this, /* user data */
	item_var.u.metadata_context.context,
	meta_origin,
	time64);

}

/**
 * @brief resolves the given position(packet/pts), and returns to the
 * ResolveUserTimeCallback function
 *
 * @param pos_data pointer to position to convert
 *
 * @temporal asynchronous, long
 */

void TRANSITION_CONTROLLER::ResolveUserTime(
    _in_ const USER_POSITION_INFO 	 *p_pos_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveUserTime");

    switch (p_pos_info->method)
    {
	case E_GET_POS_METHOD_HEURISTIC:
	case E_GET_POS_METHOD_TPID_MONITORING:
	case E_GET_POS_METHOD_INJECTED_PACKET:
	    ResolveUserTimeByPacket(&p_pos_info->pos_data.u.packet_number);
	    break;
	case E_GET_POS_METHOD_DISPLAYED_PTS:
	    ResolveUserTimeByPts(&p_pos_info->pos_data.u.pts);
	    break;

	case E_GET_POS_METHOD_INVALID:
	case E_GET_POS_METHOD_LAST:
	    MS_ASSERT("shouldn't happened");
	    break;
    }
    return;
}

/**
 * @brief resolves the given packet to time, and returns to the
 * ResolveUserTimeCallback function
 *
 * @param p_packet_number64 pointer to packet number to convert
 *
 * @temporal asynchronous, long
 */
void TRANSITION_CONTROLLER::ResolveUserTimeByPacket(
    _in_ const XI64		*p_packet_number64)
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveUserTimeByPacket");
    ITEM_VARIABLE item_var;

    /* get meta context */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    XDEBUG_TRACE1_2("call packet 2 time conversion for packet=(%ld, %lu)",
		    MSUTILS::XI64Hi(p_packet_number64), MSUTILS::XI64Low(p_packet_number64));

    MDI_SERVER_MetaConvertPacketToTime_MsPacketCount(
	ResolveUserTimeCallback,
	this, /* user data */
	item_var.u.metadata_context.context,
	*p_packet_number64);
}



/**
 * @brief resolves the given pts to packet & time, and returns to the
 * ResolveUserTimeCallback function
 *
 * @param p_pts64 pointer to pts to convert
 *
 * @temporal asynchronous, long
 */
void TRANSITION_CONTROLLER::ResolveUserTimeByPts(
    _in_ const XI64		*p_pts64)
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveUserTimeByPts");
    ITEM_VARIABLE item_var;
    uint32_t search_window = 0x0;
    
    /* Resolve the steram type (audio only/video). For video, use
       PtsMaxVideoSearchLength as the search window. For audio, use 
       PtsMaxAudioSearchLength as the search window. */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_VIDEO_PID, &item_var);
    if (item_var.u.video_pid.pid == MS_INVALID_PID)
    {
	search_window = PtsMaxAudioSearchLength;
	XDEBUG_TRACE1_1("Audio only stream (video pid invalid). Using a %d msecs window for MDI search.", search_window);
    }
    else
    {
	search_window = PtsMaxVideoSearchLength;
    }

    /* get meta context */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    XDEBUG_TRACE1_3("call pts 2 packet & time conversion for pts=(%ld, %lu)"
		    "with search window = %d",
		    MSUTILS::XI64Hi(p_pts64), 
		    MSUTILS::XI64Low(p_pts64),
		    search_window);

    MDI_SERVER_MetaConvertPtsToPacketAndTime(
	ResolveUserTimeCallback,
	this,
	item_var.u.metadata_context.context,
	*p_pts64,
	MS_META_PLAYBACK_ORIGIN_INJECTION_POSITION,
	XTRUE, /* isTimeSet*/
	ms_zero64,
	ms_zero64,
	XFALSE,
	search_window);


}
MS_STATUS TRANSITION_CONTROLLER::ResolveUserTimeByPTSSynchronous(_in_ XI64		*p_pts64)
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveUserTimeByPTSSynchronous");
    ITEM_VARIABLE 	item_var;
    MS_STATUS 		ms_status; 
    META_PACKET_NUM     new_packet_num; 
    META_TIME           new_time;
    META_STATUS         meta_stat; 
    uint32_t search_window = 0x0;
    
    /* Resolve the steram type (audio only/video). For video, use
       PtsMaxVideoSearchLength as the search window. For audio, use 
       PtsMaxAudioSearchLength as the search window. */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_VIDEO_PID, &item_var);
    if (item_var.u.video_pid.pid == MS_INVALID_PID)
    {
	search_window = PtsMaxAudioSearchLength;
	XDEBUG_TRACE1_1("Audio only stream (video pid invalid). Using a %d msecs window for MDI search.", search_window);
    }
    else
    {
	search_window = PtsMaxVideoSearchLength;
    }

    /* get meta context */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    XDEBUG_WARN1_3("call SYNC Convert against MDI . "
		      "pts 2 packet & time conversion for pts=(%ld, %lu)"
		   "with search window = %d",
		   MSUTILS::XI64Hi(p_pts64), 
		   MSUTILS::XI64Low(p_pts64),
		   search_window);

    meta_stat = MetaMstConvertPtsToTimeAndPacket(
	item_var.u.metadata_context.context,
	p_pts64,
	(META_PLAYBACK_ORIGIN)MS_META_PLAYBACK_ORIGIN_INJECTION_POSITION,
	&ms_zero64,
	NULL,
	XFALSE,
	search_window,
	&new_time,
	&new_packet_num);      
    ms_status = (MS_STATUS)MDI_SERVER_Convert2MsMetaStatus(meta_stat);
    
    XDEBUG_TRACE1_8(
	"called MetaConvertPtsToTimeAndPacket (context=%lu,"
	" pts=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
	" new packet=(%ld, %lu))",
	item_var.u.metadata_context.context,
	MSUTILS::XI64Hi(p_pts64),
	MSUTILS::XI64Low(p_pts64),
	meta_stat,
	MSUTILS::XI64Hi(&new_time),
	MSUTILS::XI64Low(&new_time),
	MSUTILS::XI64Hi(&new_packet_num),
	MSUTILS::XI64Low(&new_packet_num));  
    return ms_status; 
}


/*---------------------------------------------------------------------------*/
void TRANSITION_CONTROLLER::ResolveUserTimeCallback(_in_ const MDI_SERVER_INFO  *p_info)
/*!<
  \Description: Callback function for the MetaConvertPacket. Forwards
  the result to the current handler of the transition.
  \Parameters:
  \- user_data : pointer to the filter
  \- p_info : results of the conversion.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveUserTimeCallback");

    USER_TIME_INFO                  user_time_info;
    TRANSITION_HANDLE_SET_SPEED_ARG set_speed_arg;
    TRANSITION_HANDLE_SET_POS_ARG   set_pos_arg;
    GET_POSITION_ARG                get_position_arg;
    MS_STATUS                       ms_status = MS_STATUS_OK;

    switch(p_info->ms_meta_status)
    {
	case MS_META_SUCCESS:
	    XDEBUG_TRACE3_4("conversion complete - "
			    "result is time=(%ld,%lu), newPacketNum=(%ld,%lu)",
			    MSUTILS::XI64Hi(&p_info->u.convert_data.new_time),
			    MSUTILS::XI64Low(&p_info->u.convert_data.new_time),
			    MSUTILS::XI64Hi(&p_info->u.convert_data.new_packet_num),
			    MSUTILS::XI64Low(&p_info->u.convert_data.new_packet_num));
	    break;
	case MS_META_WARN_BEFORE_BEGIN:
	case MS_META_WARN_AFTER_END:
	    XDEBUG_TRACE1_5("ResolveUserTime got %s, updating packet_num."
			    "time=(%ld,%lu), newPacketNum=(%ld,%lu)",
			    MsMetaStatusToString(p_info->ms_meta_status),
			    MSUTILS::XI64Hi(&p_info->u.convert_data.new_time),
			    MSUTILS::XI64Low(&p_info->u.convert_data.new_time),
			    MSUTILS::XI64Hi(&p_info->u.convert_data.new_packet_num),
			    MSUTILS::XI64Low(&p_info->u.convert_data.new_packet_num));
	    break;

	default:
	    /* an error occurred, set status variable but don't jump to end of
	       function so the appropriate handler will be called */
	    ms_status = MS_STATUS_MDI_ERROR;
	    XDEBUG_ERR1_1("MDI_SERVER_MetaConvertPacketToTime_MsPacketCount "
			  "returned with ms_meta_status %d",
			  p_info->ms_meta_status);
	    break;
    }

    user_time_info.time64 = p_info->u.convert_data.new_time;
    /* update also packet num, for the case we tried to convert after_eof or before_bof */
    user_time_info.new_packet_num64 = p_info->u.convert_data.new_packet_num;

    if (m_transition_state ==
	E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_TIME)
    {
	/* if the operation was completed successfully - send the event */
	set_speed_arg.arg.p_user_time = &user_time_info;
	HandleSetSpeed(ms_status, &set_speed_arg);
    }
    else
    {
	if (m_transition_state ==
	     E_TRANS_ST_CHANGING_POS_RESOLVE_USER_TIME)
	{
	    /* if the operation was completed successfully - send the event */
	    set_pos_arg.arg.p_user_time = &user_time_info;
	    HandleSetPosition(ms_status, &set_pos_arg);
	}
    }

    /* in any case - check if we are getting position */
    if(m_get_position_state == E_GET_POS_ST_RESOLVE_USER_TIME)
    {
	get_position_arg.arg.p_user_time = &user_time_info;
	HandleGetPosition(ms_status, &get_position_arg);
    }
}

void TRANSITION_CONTROLLER::ResolveUserPlayPacket(_in_ USER_POSITION_INFO 	 *p_pos_info)
{
     XDEBUG_DEFINE_FUNC_INFO("ResolveUserPlayPacket");

    ITEM_VARIABLE item_var;

    /* get meta context */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    XDEBUG_TRACE1_2("call time 2 packet conversion for time=(%ld, %lu)",
		    XI64Hi(&p_pos_info->pos_data.u.time), XI64Low(&p_pos_info->pos_data.u.time));

	MDI_SERVER_MetaMstConvertTime(
	    ResolveUserPacketCallback,
	    this, /* user data */
	    item_var.u.metadata_context.context,
	    (int)META_ORIGIN_RECORD_BEGIN,
	    p_pos_info->pos_data.u.time);
     
     return;
}

void TRANSITION_CONTROLLER::ResolveUserPacketCallback(
    _in_ void *                  p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveUserPacketCallback");

    TRANSITION_CONTROLLER 		*p_this = (TRANSITION_CONTROLLER*)p_user_data;
    USER_TIME_INFO                  	 user_time_info;
    TRANSITION_HANDLE_SET_SPEED_ARG 	 set_speed_arg;
    MS_STATUS                       ms_status = MS_STATUS_OK;
    
    switch(p_info->ms_meta_status)
    {
	case MS_META_SUCCESS:
	    XDEBUG_TRACE3_4("conversion complete - "
			    "result is time=(%ld,%lu), newPacketNum=(%ld,%lu)",
			    XI64Hi(&p_info->u.convert_data.new_time),
			    XI64Low(&p_info->u.convert_data.new_time),
			    XI64Hi(&p_info->u.convert_data.new_packet_num),
			    XI64Low(&p_info->u.convert_data.new_packet_num));
	    break;
	case MS_META_WARN_BEFORE_BEGIN:
	case MS_META_WARN_AFTER_END:
	    XDEBUG_TRACE1_5("ResolveUserTime got %s, updating packet_num."
			    "time=(%ld,%lu), newPacketNum=(%ld,%lu)",
			    MsMetaStatusToString(p_info->ms_meta_status),
			    XI64Hi(&p_info->u.convert_data.new_time),
			    XI64Low(&p_info->u.convert_data.new_time),
			    XI64Hi(&p_info->u.convert_data.new_packet_num),
			    XI64Low(&p_info->u.convert_data.new_packet_num));
	    break;

	default:
	    /* an error occurred, set status variable but don't jump to end of
	       function so the appropriate handler will be called */
	    ms_status = MS_STATUS_MDI_ERROR;
	    XDEBUG_ERR1_1("MDI_SERVER_MetaConvertPacketToTime_MsPacketCount "
			  "returned with ms_meta_status %d",
			  p_info->ms_meta_status);
	    break;
    }

    user_time_info.new_packet_num64 = p_info->u.convert_data.new_packet_num;
    /* we're updating the time also in case it was updated by MDI */   
    user_time_info.time64 = p_info->u.convert_data.new_time;


    if (p_this->m_transition_state == E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_TIME)
    {
	/* if the operation was completed successfully - send the event */
	set_speed_arg.arg.p_user_time = &user_time_info;
	p_this->HandleSetSpeed(ms_status, &set_speed_arg);
    }
    else
    {
	MS_ASSERT("currently this CB is used for changing speed action only");
    }
    
    return;
}

void TRANSITION_CONTROLLER::SetPlaybackTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    ((TRANSITION_CONTROLLER*)user_data)->SetPlaybackTimeCallback(p_info);
}

void TRANSITION_CONTROLLER::ResolveMDIEndTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    ((TRANSITION_CONTROLLER*)user_data)->ResolveMDIEndTimeCallback(p_info); 
}


void TRANSITION_CONTROLLER::GetRequestedTimeInOffsetFromStartCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    ((TRANSITION_CONTROLLER*)user_data)->GetRequestedTimeInOffsetFromStartCallback(p_info);
}

void TRANSITION_CONTROLLER::ResolveFileSizeCallback(
    _in_ FSSERVER_CLIENT_RESPONSE  *p_response)
{
    TRANSITION_CONTROLLER *p_this = (TRANSITION_CONTROLLER *) (p_response->p_user_data);

    p_this->ResolveFileSizeCallbackHandler(p_response);
}

void TRANSITION_CONTROLLER::ResolveStreamFileEndTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    ((TRANSITION_CONTROLLER*)user_data)->ResolveStreamFileEndTimeCallback(p_info);
}

void TRANSITION_CONTROLLER::ResolveFinalPlaybackTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    ((TRANSITION_CONTROLLER*)user_data)->ResolveFinalPlaybackTimeCallback(p_info);
}

void TRANSITION_CONTROLLER::ResolveUserTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    ((TRANSITION_CONTROLLER*)user_data)->ResolveUserTimeCallback(p_info);
}

void TRANSITION_CONTROLLER::BufferingHaltedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status)
{
    ((TRANSITION_CONTROLLER*)p_user_data)->BufferingHaltedCallbackHandler(ms_status);
}

void TRANSITION_CONTROLLER::PumpingHaltedCallback(
    _in_ void                   *p_user_data,    
    _in_ MS_STATUS              ms_status)
{
    ((TRANSITION_CONTROLLER*)p_user_data)->PumpingHaltedCallbackHandler(ms_status);
}

void TRANSITION_CONTROLLER::BufferingResumedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status)
{
    ((TRANSITION_CONTROLLER*)p_user_data)->BufferingResumedCallbackHandler(ms_status);
}

void TRANSITION_CONTROLLER::PumpingResumedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status)
{
    ((TRANSITION_CONTROLLER*)p_user_data)->PumpingResumedCallbackHandler(ms_status);
}

void TRANSITION_CONTROLLER::BuffersEmptiedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status)
{
    ((TRANSITION_CONTROLLER*)p_user_data)->BuffersEmptiedCallbackHandler(ms_status);
}
void TRANSITION_CONTROLLER::FilterResetedCallback(
    _in_ void                   *p_user_data,
    _in_ MS_STATUS              ms_status)
{
    ((TRANSITION_CONTROLLER*)(((ITEM*)p_user_data)->m_p_transition_controller))->FilterResetedCallbackHandler(ms_status);
}
void TRANSITION_CONTROLLER::FilterGetPositionCallback(
    _in_ void                   *p_user_data,
    _in_ XBOOL     	          has_advanced,
    _in_ FILTER_GET_POSITION_DATA data,
    _in_ MS_STATUS 	          ms_status)
{
    ((TRANSITION_CONTROLLER*)p_user_data)->FilterGetPositionCallbackHandler(has_advanced,data,ms_status);
}

/**
 * @brief Callback function for the SetPlaybackTime.
 *
 * @param user_data pointer to the transition controller
 * @param p_info results
 *
 */
void TRANSITION_CONTROLLER::SetPlaybackTimeCallback(_in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetPlaybackTimeCallback");

    MS_STATUS                    ms_status = MS_STATUS_OK;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_0("Informed MDI of playback position");
    }
    else
    {
	XDEBUG_ERR1_1("Failed to inform MDI of playback position. "
		      "ms_meta_status=%s",
		      MsMetaStatusToString(p_info->ms_meta_status));
	ms_status = MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status);
    }

    HandleSetPosition(ms_status, NULL);

}



/**
 * @brief Callback from buffer pump that buffering is now halted.
 *
 * @param ms_status Result of halting buffering
 *
 */
void TRANSITION_CONTROLLER::BufferingHaltedCallbackHandler(
    _in_ MS_STATUS              ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("BufferingHaltedCallback");

    XDEBUG_TRACE3_0("");

    /* Notify the handler of the current transition */
    switch (m_transition_state)
    {
	case E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING:
	    HandleSetSpeed(ms_status, NULL);
	    break;

	case E_TRANS_ST_CHANGING_POS_HALTING_BUFFERING:
	    HandleSetPosition(ms_status, NULL);
	    break;

	default:
	    m_transition_state = E_TRANS_ST_IDLE;
	    m_p_item->FatalError(MS_STATUS_ERROR);
	    break;
    }
}

/**
 * @brief Callback from pump pump that pumping is now halted.
 *
 * @param p_item Pointer to the item
 * @param ms_status Result of halting pumping
 *
 */
void TRANSITION_CONTROLLER::PumpingHaltedCallbackHandler(
    _in_ MS_STATUS              ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("PumpingHaltedCallbackHandler");

    XDEBUG_TRACE3_0("");

    /* Notify the handler of the current transition */
    switch (m_transition_state)
    {
	case E_TRANS_ST_CHANGING_SPEED_HALTING_PUMPING:
	    HandleSetSpeed(ms_status, NULL);
	    break;

	case E_TRANS_ST_CHANGING_POS_HALTING_PUMPING:
	    HandleSetPosition(ms_status, NULL);
	    break;

	default:
	    m_transition_state = E_TRANS_ST_IDLE;
	    m_p_item->FatalError(MS_STATUS_ERROR);
	    break;
    }
}

/**
 * @brief Callback from buffer pump that buffering is now resumed.
 *
 * @param ms_status Result of resuming buffering
 *
 */
void TRANSITION_CONTROLLER::BufferingResumedCallbackHandler(
    _in_ MS_STATUS              ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("BufferingResumedCallbackHandler");

    XDEBUG_TRACE3_0("");

    /* Notify the handler of the current transition */
    switch (m_transition_state)
    {
	case E_TRANS_ST_CHANGING_SPEED_RESUMING_BUFFERING:
	    HandleSetSpeed(ms_status, NULL);
	    break;

	case E_TRANS_ST_CHANGING_POS_RESUMING_BUFFERING:
	    HandleSetPosition(ms_status, NULL);
	    break;

	default:
	    m_transition_state = E_TRANS_ST_IDLE;
	    m_p_item->FatalError(MS_STATUS_ERROR);
	    break;
    }
}

/**
 * @brief Callback from pump pump that pumping is now resumed.
 *
 * @param ms_status Result of resuming pumping
 *
 */
void TRANSITION_CONTROLLER::PumpingResumedCallbackHandler(
    _in_ MS_STATUS              ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("PumpingResumedCallbackHandler");

    XDEBUG_TRACE3_0("");

    /* Notify the handler of the current transition */
    switch (m_transition_state)
    {
	case E_TRANS_ST_CHANGING_SPEED_RESUMING_PUMPING:
	    HandleSetSpeed(ms_status, NULL);
	    break;

	case E_TRANS_ST_CHANGING_POS_RESUMING_PUMPING:
	    HandleSetPosition(ms_status, NULL);
	    break;

	default:
	    m_transition_state = E_TRANS_ST_IDLE;
	    m_p_item->FatalError(MS_STATUS_ERROR);
	    break;
    }
}

/**
 * @brief Callback from pump pump that pumping is now resumed.
 *
 * @param ms_status Result of resuming pumping
 *
 */
void TRANSITION_CONTROLLER::BuffersEmptiedCallbackHandler(
    _in_ MS_STATUS              ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("BuffersEmptiedCallbackHandler");

    XDEBUG_TRACE3_0("");

    /* Notify the handler of the current transition */
    switch (m_transition_state)
    {
	case E_TRANS_ST_CHANGING_SPEED_EMPTYING_BUFFERS:
	    HandleSetSpeed(ms_status, NULL);
	    break;

	case E_TRANS_ST_CHANGING_POS_EMPTYING_BUFFERS:
	    HandleSetPosition(ms_status, NULL);
	    break;

	default:
	    m_transition_state = E_TRANS_ST_IDLE;
	    m_p_item->FatalError(MS_STATUS_ERROR);
	    break;
    }
}
/**
 * @brief Callback from pump pump that pumping is now resumed.
 *
 * @param ms_status Result of security reset
 *
 */
void TRANSITION_CONTROLLER::FilterResetedCallbackHandler(
    _in_ MS_STATUS              ms_status)
{

    /* Notify the handler of the current transition */
    switch (m_transition_state)
    {
	case E_TRANS_ST_PREPARE_RESET_SECURITY_PENDING:
	    HandlePrepareInitialStrategy(ms_status, NULL);
	    break;

	case E_TRANS_ST_CHANGING_POS_RESET_SECURITY_PENDING:
	    HandleSetPosition(ms_status ,
			      NULL) ;
	    break;

	case E_TRANS_ST_CHANGING_SPEED_RESET_SECURITY_PENDING:
	    HandleSetSpeedDiscardContent(ms_status,
					 NULL);
	    break;

	default:
	    m_transition_state = E_TRANS_ST_IDLE;
	    m_p_item->FatalError(MS_STATUS_ERROR);
	    break;
    }
}

void TRANSITION_CONTROLLER::ResetInjectionPosition()
{
    XDEBUG_DEFINE_FUNC_INFO("ResetInjectionPosition");
    XDEBUG_TRACE1_0("In");

	/* Either the security filter object or positioner tracker filter object is intilized in the constructor of Transition Controller */

    if (NULL != m_p_security)
   {
    	m_p_security->Reset(FilterResetedCallback);
   }
   /*Since Position Tracker filter is intilized only if ENABLE_STREAM_TO_NETWORK  is enable*/
#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)
	else if(NULL  != m_p_position_tracker)
    {
		m_p_position_tracker->Reset(FilterResetedCallback);
    }
#endif
    else
    {
		MS_ASSERT_ZERO("Both security and positioner is NULL, this is not expected");
    }

    XDEBUG_TRACE1_0("ResetInjectionPosition, reset last saved position");
    XI64Set(&m_last_valid_position,&ms_minus_one64);
    		
}


void TRANSITION_CONTROLLER::QueryInjectionPosition()
{
    XDEBUG_DEFINE_FUNC_INFO("QueryInjectionPosition");

    XDEBUG_TRACE1_0("In");
    m_last_used_get_pos_method = E_GET_POS_METHOD_INJECTED_PACKET;

	/* Either the security filter object or positioner tracker filter object is intilized in the constructor of Transition Controller */

	if (NULL != m_p_security)
    {
		m_p_security->GetPosition(
	    E_GET_POS_METHOD_INJECTED_PACKET,
	    FilterGetPositionCallback,
	    this);
    }
   /*Since Position Tracker filter is intilized only if ENABLE_STREAM_TO_NETWORK  is enable*/
#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)
	else if(NULL  != m_p_position_tracker)
    {
	m_p_position_tracker->GetPosition( 
	    E_GET_POS_METHOD_INJECTED_PACKET,
	    FilterGetPositionCallback,
	    this);
    }
#endif
   else
   {
		MS_ASSERT_ZERO("Both security and positioner is NULL, this is not expected");
    }

}


/**
 * @brief dispatch the get position request according to the current played stratgey.
 *
 * @temporal synchronous, immediate
 * @sa FILTER_GetPosition
 */

void TRANSITION_CONTROLLER::QueryDisplayedPosition()
{
    XDEBUG_DEFINE_FUNC_INFO("QueryDisplayedPosition");
    
    switch (m_current_strategy.positioner_config.mode)
    {
	case E_PB_MODE_SMOOTH:
	case E_PB_MODE_REVERSE_BLOCKS:
	    m_last_used_get_pos_method = m_get_pos_priority_array[0];
	    
		
	    break;
	case E_PB_MODE_I_FRAMES_FORWARD:
	case E_PB_MODE_I_FRAMES_REVERSE:
	    m_last_used_get_pos_method = E_GET_POS_METHOD_HEURISTIC;
	    break;
	case E_PB_MODE_DSFF:
	case E_PB_MODE_INVALID:
	case E_PB_MODE_LAST:
	    MS_ASSERT_ZERO("Invalid playback mode");
	    break;
    }

    if(m_p_item->GetXconType() != MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
    {
	m_p_sink_filter->GetPosition(m_last_used_get_pos_method,
				     FilterGetPositionCallback,
				     this);
    }
    else
    {
#ifdef ENABLE_STREAM_TO_NETWORK
	if ((m_p_command_handler != NULL) && (m_p_command_handler->IsActive()))
	{
	    COMMAND_PARAMS net_command;
	    XDEBUG_TRACE1_1("going to call get position with p_command_handler = %p",m_p_command_handler);
	    net_command.type = E_COMMAND_TYPE_GET_POSITION; 
	    net_command.u.get_position_params.method = m_last_used_get_pos_method;
	    m_p_command_handler->Send(net_command);
	}
	else
	{
	    /* command_handler is not active (might be destructed due to 'stop' after exception on the server).
	       hence, get the server's last injected position from netdest filter, instead of the client's display-position. */
	    XDEBUG_TRACE1_0("command_handler is not active. get local injected position");
	    m_last_used_get_pos_method = E_GET_POS_METHOD_INJECTED_PACKET;    
	    m_p_netdest_filter->GetPosition(E_GET_POS_METHOD_INJECTED_PACKET,
					    FilterGetPositionCallback,
					    this);
	}
#endif /* ENABLE_STREAM_TO_NETWORK */
    }

}

/**
 * @brief Callback from the sink filter with the results of the get position.
 *
 * @param has_advanced If true the filter advanced. If not he position
 *                     is still the initial position.
 * @param p_packet_number Pointer to the viewing position packet number
 * @param p_packet_time Pointer to the viewing position time offset.
 * @param ms_status Result of the query. Above values are only valid on success.
 *
 * @temporal synchronous, immediate
 * @sa FILTER_GetPosition
 */
void TRANSITION_CONTROLLER::FilterGetPositionCallbackHandler(
    _in_ XBOOL     	          has_advanced,
    _in_ FILTER_GET_POSITION_DATA pos_data,
    _in_ MS_STATUS 	          ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetPositionCallbackHandler");

    TRANSITION_HANDLE_SET_POS_ARG   set_pos_arg;
    TRANSITION_HANDLE_SET_SPEED_ARG set_speed_arg;
    GET_POSITION_ARG                get_pos_arg;
    USER_POSITION_INFO              user_position_info;
    
    /* @note Important!! packet time is only available for CLIENT VOD xcon type!
       For other xcon types (normal playback) the item transition controller
       is taking the time from MDI. */

    XDEBUG_TRACE1_3("xcon = %d, has_advanced = %s, get ms_status = %s ",
		    m_p_item->GetXconnection(),
		    XBOOL_TO_STRING(has_advanced),
		    MS_COMMON::StatusToString(ms_status));

    /* if we have a valid answer, copy the results */
    if (ms_status == MS_STATUS_OK )
    {
	if((m_last_used_get_pos_method == E_GET_POS_METHOD_DISPLAYED_PTS )  && (has_advanced == XTRUE) )
	{
	    if(ResolveUserTimeByPTSSynchronous(&pos_data.u.pts) != MS_STATUS_OK) 
	    {
		XDEBUG_WARN1_0("Failed converting PTS received from ClockSync.");
		has_advanced = XFALSE; 
	    }  
	} 
 	user_position_info.has_advanced = has_advanced;
	user_position_info.method = m_last_used_get_pos_method;
	user_position_info.pos_data = pos_data;
    }
    else
    {
	/* check if can switch to some other get position method*/
	if (((m_get_pos_priority_index + 1) < MAX_GET_POSITION_METHODS) && 
	    (m_get_pos_priority_array[m_get_pos_priority_index+1] != E_GET_POS_METHOD_INVALID))
	{
	    XDEBUG_WARN1_0("ms_status not ok, switch to fallback");
	    m_get_pos_priority_index++;
	    m_last_used_get_pos_method = m_get_pos_priority_array[m_get_pos_priority_index];

	    m_p_sink_filter->GetPosition(
			       m_get_pos_priority_array[m_get_pos_priority_index],
			       FilterGetPositionCallback,
			       this);
	}
	else /* there is no fallback , replay with has advance false*/
	{
	    XDEBUG_WARN1_0("return has_advanced false");
	    user_position_info.has_advanced = XFALSE;
	    user_position_info.method = E_GET_POS_METHOD_INVALID;
	    user_position_info.pos_data = pos_data;
	    ms_status = MS_STATUS_OK;
	}
    }

    /* if the answer is valid (or we set it to ms_status_ok in case there is no fallback), 
       dispatch it to handle's functions */
    if (ms_status == MS_STATUS_OK)
    {
	/* user position may be queried in speed change */
	if (m_transition_state ==
	    E_TRANS_ST_CHANGING_SPEED_QUERYING_USER_POS)
	{
	    /* wrap the params and pass them to the set speed handler */
	    set_speed_arg.arg.p_user_position_info = &user_position_info;
	    HandleSetSpeed(ms_status, &set_speed_arg);
	}
	/* user pos may be queried for set position */
	else
	{
	    if (m_transition_state ==
		E_TRANS_ST_CHANGING_POS_QUERYING_USER_POS)
	    {
		/* wrap the params and pass them to the set speed handler */
		set_pos_arg.arg.p_user_position_info = &user_position_info;
		HandleSetPosition(ms_status, &set_pos_arg);
	    }
	}
	/* user pos may be queried for get position */
	if (m_get_position_state ==
	    E_GET_POS_ST_QUERYING_POS)
	{
	    /* wrap the params and pass them to the get position handler */
	    get_pos_arg.arg.p_user_position_info = &user_position_info;
	    HandleGetPosition(ms_status, &get_pos_arg);
	}
    }

}


/**
 * @brief Callback from buffer pump when the it finished performing the call
 * from the transition controller
 *
 * @param result Pointer to the result
 *
 */
void TRANSITION_CONTROLLER::BufferPumpJobComplete(
    MS_STATUS result)
{
    /* restore callback */
    TRANSCONT_JOB_COMPLETE callback =
	m_callback.u.job_complete;
    m_callback.u.job_complete = NULL;

    /* get back to item */
    callback(m_p_item, result);
}

/**
 * @brief Notifies item that set speed is now complete
 *
 * @param p_item Pointer to the item
 * @param result result of the set speed
 *
 */
void TRANSITION_CONTROLLER::NotifyPrepareInitialStrategyComplete(
    MS_STATUS 			 result)
{
    /* restore callback */
    TRANSCONT_PREPARE_INITIAL_STRATEGY_COMPLETE callback =
	m_callback.u.prepare_complete;
    m_callback.u.prepare_complete = NULL;

    /* notify item */
    callback(m_p_item, result);
}

/**
 * @brief Notifies item that set speed is now complete
 *
 * @param result result of the set speed
 *
 */
void TRANSITION_CONTROLLER::NotifySetSpeedComplete(
    uint32_t                     speed,
    MS_STATUS 			 result)
{
    /* restore callback */
    TRANSCONT_SET_SPEED_COMPLETE callback =
	m_callback.u.set_speed_complete;
    m_callback.u.set_speed_complete = NULL;

    /* notify item */
    callback(m_p_item, speed, result);
}

/**
 * @brief Notifies item that get position is now complete
 *
 * @param result result of the get position
 *
 */
void TRANSITION_CONTROLLER::NotifyGetPositionComplete(
    XI64         		 position_milli,
    MS_STATUS 	 		 result)
{
    /* restore callback */
    TRANSCONT_GET_POSITION_COMPLETE callback =
	m_callback.u.get_position_complete;
    m_callback.u.get_position_complete = NULL;

    if(result == MS_STATUS_OK)
    {   /* Store the last valid position*/
        XI64Set(&m_last_valid_position, &position_milli);
    }

    /* notify item */
    callback(m_p_item, position_milli, result);
}

/**
 * @brief Notifies item that set position is now complete
 *
 * @param result result of the set position
 *
 */
void TRANSITION_CONTROLLER::NotifySetPositionComplete(
    XI64         		 position_milli,
    MS_STATUS 	 		 result)
{
    /* restore callback */
    TRANSCONT_SET_POSITION_COMPLETE callback =
	m_callback.u.set_position_complete;
    m_callback.u.set_position_complete = NULL;

    /* notify item */
    callback(m_p_item, position_milli, result);
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char* TRANSITION_CONTROLLER::TransitionStateToString(_in_ TRANSITION_STATE transition_state)
/*!<
  \Description: returns a string representation of the TRANSITION_STATE
  \Parameters:
  \- transition_state: a TRANSITION_STATE
  \Returns: a string matching the transition_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TransitionStateToString");
    switch(transition_state)
    {
	case E_TRANS_ST_INVALID:
	    return "E_TRANS_ST_INVALID";

	case E_TRANS_ST_PREPARE_PENDING:
	    return "E_TRANS_ST_PREPARE_PENDING";
	case E_TRANS_ST_PREPARING_CONVERTING_TIME:
	    return "E_TRANS_ST_PREPARING_CONVERTING_TIME";
	case E_TRANS_ST_IDLE:
	    return "E_TRANS_ST_IDLE";

	case E_TRANS_ST_POS_CHANGE_PENDING:
	    return "E_TRANS_ST_POS_CHANGE_PENDING";
	case E_TRANS_ST_CHANGING_POS_HALTING_PUMPING:
	    return "E_TRANS_ST_CHANGING_POS_HALTING_PUMPING";
	case E_TRANS_ST_CHANGING_POS_HALTING_BUFFERING:
	    return "E_TRANS_ST_CHANGING_POS_HALTING_BUFFERING";
	case E_TRANS_ST_CHANGING_POS_SET_PLAYBACK_TIME:
	    return "E_TRANS_ST_CHANGING_POS_SET_PLAYBACK_TIME";
	case E_TRANS_ST_CHANGING_POS_QUERYING_USER_POS:
	    return "E_TRANS_ST_CHANGING_POS_QUERYING_USER_POS";
	case E_TRANS_ST_CHANGING_POS_RESOLVE_USER_TIME:
	    return "E_TRANS_ST_CHANGING_POS_RESOLVE_USER_TIME";
	case E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS:
	    return "E_TRANS_ST_CHANGING_POS_RESOLVE_USER_POS";
	case E_TRANS_ST_CHANGING_POS_EMPTYING_BUFFERS:
	    return "E_TRANS_ST_CHANGING_POS_EMPTYING_BUFFERS";
	case E_TRANS_ST_CHANGING_POS_RESUMING_BUFFERING:
	    return "E_TRANS_ST_CHANGING_POS_RESUMING_BUFFERING";
	case E_TRANS_ST_CHANGING_POS_RESUMING_PUMPING:
	    return "E_TRANS_ST_CHANGING_POS_RESUMING_PUMPING";

	case E_TRANS_ST_SPEED_CHANGE_PENDING:
	    return "E_TRANS_ST_SPEED_CHANGE_PENDING";
	case E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING:
	    return "E_TRANS_ST_CHANGING_SPEED_HALTING_BUFFERING";
	case E_TRANS_ST_CHANGING_SPEED_HALTING_PUMPING:
	    return "E_TRANS_ST_CHANGING_SPEED_HALTING_PUMPING";
	case E_TRANS_ST_CHANGING_SPEED_QUERYING_USER_POS:
	    return "E_TRANS_ST_CHANGING_SPEED_QUERYING_USER_POS";
	case E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_TIME:
	    return "E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_TIME";
	case E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_POS:
	    return "E_TRANS_ST_CHANGING_SPEED_RESOLVE_USER_POS";
	case E_TRANS_ST_CHANGING_SPEED_EMPTYING_BUFFERS:
	    return "E_TRANS_ST_CHANGING_SPEED_EMPTYING_BUFFERS";
#ifdef ENABLE_STREAM_TO_NETWORK
	case E_TRANS_ST_CHANGING_SPEED_WAIT_FOR_CLIENT_RESPONSE:
	    return "E_TRANS_ST_CHANGING_SPEED_WAIT_FOR_CLIENT_RESPONSE";
	case E_TRANS_ST_CHANGING_POSITION_WAIT_FOR_CLIENT_RESPONSE:
	    return "E_TRANS_ST_CHANGING_POSITION_WAIT_FOR_CLIENT_RESPONSE";
#endif
	case E_TRANS_ST_CHANGING_SPEED_RESUMING_PUMPING:
	    return "E_TRANS_ST_CHANGING_SPEED_RESUMING_PUMPING";
	case E_TRANS_ST_CHANGING_SPEED_RESUMING_BUFFERING:
	    return "E_TRANS_ST_CHANGING_SPEED_RESUMING_BUFFERING";

	case E_TRANS_ST_RESTART_PENDING:
	    return "E_TRANS_ST_RESTART_PENDING";
	case E_TRANS_ST_HALTING_FOR_RESTART:
	    return "E_TRANS_ST_HALTING_FOR_RESTART";
	case E_TRANS_ST_EMPTYING_BUFFERS_FOR_RESTART:
	    return "E_TRANS_ST_EMPTYING_BUFFERS_FOR_RESTART";
	case E_TRANS_ST_PREPARE_RESET_SECURITY_PENDING:
	    return "E_TRANS_ST_PREPARE_RESET_SECURITY_PENDING";
	case E_TRANS_ST_CHANGING_POS_RESET_SECURITY_PENDING:
	    return "E_TRANS_ST_CHANGING_POS_RESET_SECURITY_PENDING";
	case E_TRANS_ST_CHANGING_SPEED_RESET_SECURITY_PENDING:
	    return "E_TRANS_ST_CHANGING_SPEED_RESET_SECURITY_PENDING";

	case E_TRANS_ST_LAST:
	    return "E_TRANS_ST_LAST";
    }
    MS_ASSERT_ZERO("Invalid TRANSITION_STATE to print");
    return "Illegal TRANSITION_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

void TRANSITION_CONTROLLER::BufferPumpJobCompleteCallback(
    _in_ void                   *p_user_data,
    MS_STATUS result)
{
    ((TRANSITION_CONTROLLER*)p_user_data)->BufferPumpJobComplete(result);
} 
