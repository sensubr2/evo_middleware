/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This filter implements SrcPush interface.
  The remux/transcoder shall query it's destination for it's quantum size. This size
  shall be taken into account when sizing the output buffer. The buffer size
  should be a whole multiple of lcm(destpush->quantum, packet_size), because
  the data is inserted in the buffer in whole transport packets and the dest
  will read the buffer in whole quantums.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7  */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stddef.h>    /* for using the 'offsetof' function */
#include <string.h>    /* for using the 'memset' function */

/* project include files */
extern "C" {
#include "ms_xdebug.h"
#include "ms_types.h"
#include "destination.hpp"
#include "cdi_server.h"
#include "config_mgr.h"
#include "ioctl_debug.h"
#include "graphs.h"
#include "device_resolver.h"
#include "ms_port.h"
}

#include "item_mgr.hpp"
#include "event_mgr.hpp"
#include "item.hpp"
#include "filter.hpp"
#include "outputbuffer.hpp"
/* CDI includes */
extern "C" {
#include "demuxoutput.h"
}
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_OUTPUTBUFF_FILE_ID, "OUTPUTBUFF");

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define IS_TRANSCODER() (E_MS_FILTER_TYPE_TRANSCODER == m_type)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XULONG  OUTPUTBUFF_FILTER::InitialBurstTimeoutFactor; 


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<< Output buffer interface  >>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS OUTPUTBUFF_FILTER::InitGeneric(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OUTPUTBUFF_Init");
    XDEBUG_TRACE1_0("");
    MS_STATUS ms_status = MS_STATUS_OK;;

    ms_status = LoadConfigurationGeneric();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void OUTPUTBUFF_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");
    XDEBUG_TRACE1_0("");
}

/*---------------------------------------------------------------------------*/
MS_STATUS OUTPUTBUFF_FILTER::LoadConfigurationGeneric(void)
/*!<
  \Description: Loads global params from the configuration manager and perform
  sanity checks
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfigurationGeneric");

    MS_STATUS ms_status = MS_STATUS_OK;
    /* load InitialBurstTimeoutFactor */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("InitialBurstTimeoutFactor",
												 &OUTPUTBUFF_FILTER::InitialBurstTimeoutFactor);
    XDEBUG_TRACE1_1("InitialBurstTimeoutFactor=%u",InitialBurstTimeoutFactor);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_0("OutputBuff Filter initiated");

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void OUTPUTBUFF_FILTER::SetItemRunningJobs(_in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SetItemRunningJobs");
    
    XDEBUG_TRACE1_1("Item with xcon=%d, is now about to start doing/undoing jobs", 
					p_item->GetXconnection());
    
    m_p_item_running_jobs = p_item;
}
/*===========================================================================*/
void OUTPUTBUFF_FILTER::GetDeviceParams(_in_ char 	**p_output_buff_name,
										_in_ char     	**p_p_address, 
										_in_ uint32_t  	 *p_size,
										_out_ DeviceInstance *p_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDeviceParams");

    *p_output_buff_name = m_output_buff_dev_name;
    *p_p_address 	 = m_mmaped_output_buffer.p_buffer;
    *p_size 		 = m_mmaped_output_buffer.buffer_capacity;
	*p_device_instance = m_outputbuffer_dev_instance;
    XDEBUG_TRACE1_4("In output buffer, output_buff_name = %s," 
					"buffer_address %x, buffer_size = %d"
                    "device_instance %x",
					m_output_buff_dev_name,
					m_mmaped_output_buffer.p_buffer,
					m_mmaped_output_buffer.buffer_capacity,
					m_outputbuffer_dev_instance);
}

/*===========================================================================*/
void OUTPUTBUFF_FILTER::RegisterErrorNfyCb(_in_ void          *p_user_data,
										   _in_ ERROR_NFY_CB 	 error_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterErrorNfyCb");
    
    XDEBUG_TRACE1_0("Register new error nfy cb");
    
    m_p_error_user_data = p_user_data;
    m_error_nfy_cb = error_cb;
}

/*===========================================================================*/
OUTPUTBUFF_FILTER::OUTPUTBUFF_FILTER(_in_ ITEM            *p_item) :
    MS_FILTER(p_item), MS_SRC_PUSH()
{
    uint32_t index;

    /* this filter should never be instantiated, so it has no type */
    m_type = E_MS_FILTER_TYPE_UNDEFINED;
    m_num_items = 0;
    /* set the initial item */
    m_p_item_running_jobs = NULL;

    /* setting hard coded value for packet size */
    m_packet_size = MPEG_PACKET_SIZE; 

    /* initialize CDI devices fds */
    m_output_buff_fd = -1;
    m_mux_fd = -1;

    /* initialize event manager registration handle to invalid value */
    m_output_buff_event_reg_handle = 0;
#ifdef OUTPUTBUFF_PRINTOUTS
    m_output_printouts_timeout_reg_handle = 0;
#endif
    m_should_register_to_output_buff_event = XFALSE;

    m_flushing_buffer_to_disk = XFALSE;
    m_push_threshold = 0;
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    m_fsm_state = E_OUTPUTBUFF_FSM_STATE_IDLE;
    m_is_hit_me = XFALSE;
    m_dest_quantum_size = 0; /* AKATZ, is it enough to set it here? */
    m_workaround_for_truncate_sharing_wp = false; 
    m_outputbuffer_dev_instance = DEVICE_INSTANCE_INVALID;

    m_during_graceful_halt = false;

    memset(m_mux_dev_name, '\0', NDS_MAX_DEV_LENGTH);
    memset(m_output_buff_dev_name, '\0', NDS_MAX_DEV_LENGTH);

    /* reset the jobs status to mark that no jobs were done */
    for (index=0; index < OUTPUTBUFF_FILTER_MAX_JOBS ; ++index)
    {
		m_jobs_status[index].job_id = MS_JOB_ID_INVALID;
		m_jobs_status[index].ref_count = 0;
    }
	
}

/*===========================================================================*/
OUTPUTBUFF_FILTER::~OUTPUTBUFF_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("OUTPUTBUFF_Destruct");
    /* in this filter all CDI/FS calls are visible in FSM,
       so we can verify we have no pending calls */
    MS_ASSERT((m_fsm_state == E_OUTPUTBUFF_FSM_STATE_IDLE) ||
			  (m_fsm_state == E_OUTPUTBUFF_FSM_STATE_ERROR));
}

/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::AttachFilter(_in_ ITEM                  *p_item,
									 _in_ ATTACH_FILTER_TYPE    type,
									 _in_ void                  *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER           *p_other_filter;
    MS_DEST_PUSH        *p_other_dest_push;
	MS_SRC_PUSH         *p_other_src_push;
    switch(type) {
	case E_ATTACH_DEST_FILTER:
		p_other_filter = (MS_FILTER*)p_other;
		p_other_filter->AttachFilter(p_item,
                                             E_ATTACH_SOURCE_PUSH,
                                             (MS_SRC_PUSH*)this);
                break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item, this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
                                         E_ATTACH_DEST_FILTER,
                                         (MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    p_other_src_push->AttachDest(p_item, (MS_DEST_PUSH*)this);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::DetachFilter(_in_ ITEM                  *p_item,
									 _in_ ATTACH_FILTER_TYPE    type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch(type)
    {
    case E_ATTACH_DEST_FILTER:
        DetachDest(p_item);
        break;

    case E_ATTACH_SOURCE_FILTER:
		DetachSource(p_item);
		break;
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
MS_FILTER *OUTPUTBUFF_FILTER::GetSource(_in_ ITEM         *p_item)
{
	XDEBUG_DEFINE_FUNC_INFO("GetSource");
    MS_XERR_AB(m_p_attached_src != NULL);
    return m_p_attached_src->SrcPushCast2Filter();
XDEBUG_EXIT_POINT:
	return NULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *OUTPUTBUFF_FILTER::GetDest(_in_ ITEM         *p_item)
{
    return m_p_attached_dest->DestPushCast2Filter();
}

/*<<<<<<<<<<<<<<<<<<<< src push interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::AttachDest(_in_ ITEM            	*p_item,
								   _in_ MS_DEST_PUSH   *p_dest)
{
    m_p_attached_dest = p_dest;
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::DetachDest(_in_ ITEM           *p_item)
{
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
}

void OUTPUTBUFF_FILTER::DetachSource(_in_ ITEM            *p_item)
{
	m_p_attached_src = (MS_SRC_PUSH*)NULL;
}


/*---------------------------------------------------------------------------*/
MS_FILTER *OUTPUTBUFF_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::Command(_in_ MS_DEST_PUSH     	*p_caller,
                                _in_ const SRC_CMD    	*p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");
    FSM_DATA  fsm_data;
    XLONG current_read_timeout;

    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) && 
			  (p_command->tag <= E_SRC_CMD_LAST_TAG));

    switch (p_command->tag)
    {
		/*TBD: what to do with these commands?*/
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_FRAME_DECODED:
	    break;
	    

	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:

	    current_read_timeout = m_dest_read_timeout;
	    m_dest_quantum_size = p_command->data.read_requirements_info.quantum_size_bytes;  
	    m_dest_read_timeout = p_command->data.read_requirements_info.read_timeout;
	    XDEBUG_TRACE1_2("got read_requirements_info from dest : quantum_size_bytes = %d "
						"dest_read_timeout = %d", 
						m_dest_quantum_size,
						m_dest_read_timeout);

	    if ((current_read_timeout != m_dest_read_timeout) &&
			(m_output_buff_event_reg_handle != 0) )
	    {
		MS_ASSERT(m_fsm_state == E_OUTPUTBUFF_FSM_STATE_IDLE);
		XDEBUG_TRACE1_2("need to unregister from timeout %d, and re-register with timer %d",
				current_read_timeout,
				m_dest_read_timeout);
		
		if (m_should_register_to_output_buff_event)
		{
		    XDEBUG_TRACE1_0("cancel the registration");
		    EVENTMGR::UnregisterEventNfyFunc(m_output_buff_event_reg_handle);
		}
		
	    }
	    
	    
	    break;
	    
	    /*TBD: until CDI implementation of remux reset,do nothing*/
	case E_SRC_CMD_REMUX_RESET:
	    MS_ASSERT(E_MS_FILTER_TYPE_REMUX==m_type);
	    XDEBUG_TRACE1_0("outputbuff: got E_SRC_CMD_REMUX_RESET");
	    /* in fusion item fatal error will cause for remux reset,in evolution do nothing */
	    NotifyError(MS_STATUS_REMUX_RESET);
	    break;
	    
	case E_SRC_CMD_HIT_ME:
	    MS_ASSERT(E_MS_FILTER_TYPE_REMUX==m_type);
	    Fsm(E_FSM_EVENT_OB_HIT_ME,
			&fsm_data);
	    break;
	    
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	default:
	    XDEBUG_ERR1_1("Invalid command in Remux/Transcoder %d", p_command->tag);
	    MS_ASSERT_ZERO("Invalid command in Remux/Transcoder");
	    break;
    }
    return;
    
}

void OUTPUTBUFF_FILTER::Command (_in_ CMD* p_command) 
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    XDEBUG_TRACE1_0("Received a command from src. pass it onwards");
   
    MS_ASSERT(p_command->data.dest_cmd.tag  == E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE); 
    
    m_p_attached_dest->Command(this, &p_command->data.dest_cmd);

}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::AttachSource(_in_ ITEM            	*p_item,
									 _in_ MS_SRC_PUSH   *p_src)
{
    m_p_attached_src = p_src;
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::QueryProp(_in_     MS_DEST_PUSH      *p_caller,
								  _in_out_ SRC_PUSH_QUERY    *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

/*     XI64 bytes_waiting64;  */

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
			  (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));
    
    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	    p_query->data.buffer_data.buffer_size =
		m_mmaped_output_buffer.buffer_capacity;
	    break;
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
	    p_query->data.read_requirements.quantum = m_dest_quantum_size;
	    p_query->data.read_requirements.alignment = m_dest_quantum_size;
	    break;
	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
/* 	    XI64SetLong(&bytes_waiting64, 0, m_last_offset_into_packet_read);  */
/* 	    XI64Add(&p_query->data.read_needed_data.next_packet_number64, */
/* 		    &m_last_whole_packet_read, */
/* 		    &bytes_waiting64); */
/* 	    XI64Add(&p_query->data.read_needed_data.next_packet_number64, */
/* 		    &p_query->data.read_needed_data.next_packet_number64, */
/* 		    &ms_one64); */
	    MS_ASSERT_ZERO("Invalid query in Remux/Transcoder");
	    break; 
	    
    case E_SRC_PUSH_QUERY_TAG_INVALID:
    case E_SRC_PUSH_QUERY_TAG_LAST:
        /*
         * Invalid query
         */
        MS_ASSERT_ZERO("Invalid query in Remux/Transcoder");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::SetThreshold(_in_ MS_DEST_PUSH    *p_caller,
									 _in_ XULONG          size)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushSetThreshold");

    /* make sure push threshold is only set once.
       If given size is zero, unset the previous threshold */
    if ((m_push_threshold > 0) && (size != 0))
    {
        MS_ASSERT_ZERO("Output buffer threshold is already set");
    }
    /* shali @tbd It seems that the threshold and the read quantum are confusing. 
       the threshold should have indicated the minimum buffer needed to issue a read request, however
       diskdest returned half size of the demux output buffer where the netdest incase of live to net returned
       188 which caused interupts on each 188 bytes. 
       the change was to set the threshold upon setting the buffer size job, and remove the set threshold 
       from the desitnation. 
       currnetly , I don't remove the function as I want to make sure it's not required. */
    XDEBUG_WARN1_1("Set threshold called with %d .. value ignored..", size); 
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::DataWasRead(
	_in_ MS_DEST_PUSH                         	*p_caller,
	_in_ MS_STATUS                               ms_status,
	_in_ const SRC_PUSH_DATA_WAS_READ_INFO    	*p_info)
{
    FSM_DATA           fsm_data;

    fsm_data.ms_status = ms_status;
    fsm_data.u.p_data_was_read_info = p_info;

    Fsm(E_FSM_EVENT_OB_DATA_WAS_READ, &fsm_data);
}

/*<<<<<<<<<<<<<<<<<<<<<<<<< [Remux] FSM implementation >>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::SetFsmState(_in_ OUTPUTBUFF_FSM_STATE    new_state)
/*!<
  \Description: Changes state of FSM
  \Parameters:
  \- new_state: the state to switch to
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");

    XDEBUG_TRACE1_2(
		"Changing OutputBuffer FSM state: "
		"from old state = %s to new state = %s",
		OutputBuffFsmStateToString(m_fsm_state),
		OutputBuffFsmStateToString(new_state));
    m_fsm_state = new_state;
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::Fsm(_in_ FSM_EVENT_OB     event,
							_in_ FSM_DATA        *p_data)
/*!<
  \Description: Final state machine of OutputBuffer filter
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE1_2("OutputBuffer %#x in FSM state = %s",
					this,
					OutputBuffFsmStateToString(m_fsm_state));

    /* sanity checks */
    MS_ASSERT((m_fsm_state > E_OUTPUTBUFF_FSM_STATE_INVALID) &&
			  (m_fsm_state < E_OUTPUTBUFF_FSM_STATE_LAST));

    MS_ASSERT((event > E_FSM_EVENT_OB_INVALID) &&
			  (event < E_FSM_EVENT_OB_LAST));

    switch (m_fsm_state)
    {
    case E_OUTPUTBUFF_FSM_STATE_INVALID:
    case E_OUTPUTBUFF_FSM_STATE_LAST:
        break;

    case E_OUTPUTBUFF_FSM_STATE_IDLE:
        FsmIdleState(event,
					 p_data);
        break;

    case E_OUTPUTBUFF_FSM_STATE_WAIT_STATUS_AND_EVENTS:
        FsmWaitStatusAndEventsState(event,
									p_data);
        break;

    case E_OUTPUTBUFF_FSM_STATE_WAIT_DATA_WAS_READ:
        FsmWaitDataWasReadState(event,
								p_data);
        break;

    case E_OUTPUTBUFF_FSM_STATE_WAIT_CHUNK_RELEASED:
        FsmWaitChunkReleasedState(event,
								  p_data);
        break;
	case E_OUTPUTBUFF_FSM_STATE_ERROR:
        FsmErrorState(event,
					  p_data);
        break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::FsmIdleState(_in_ FSM_EVENT_OB     event,
				     _in_ FSM_DATA        *p_data)
/*!<
  \Description: Final state machine for idle state
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmIdleState");

    XDEBUG_TRACE1_1("OutputBuffer FSM event = %s",
					OutputBuffFsmEventToString(event));

    switch(event)
    {
	case E_FSM_EVENT_OB_INVALID:
	case E_FSM_EVENT_OB_DATA_DISCARDED:
	case E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED:
	case E_FSM_EVENT_OB_DATA_WAS_READ:
	case E_FSM_EVENT_OB_CHUNK_RELEASED:
	case E_FSM_EVENT_OB_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmIdleState");
	    break;	    
	case E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT:
	case E_FSM_EVENT_OB_FLUSH_BUFFER:    
	    SetFsmState(E_OUTPUTBUFF_FSM_STATE_WAIT_STATUS_AND_EVENTS);	    
		GetOutputBufferStatus();
		break;
	case E_FSM_EVENT_OB_HIT_ME:
	    m_is_hit_me = XTRUE;	    
	    MS_ASSERT(E_MS_FILTER_TYPE_REMUX == m_type); /*currently, no HITM_ME expected for transcoder*/
	    /* send the event manager an unregister request in order
	       to prevent time out/tresh hold to come up in other state */
	    if(m_output_buff_event_reg_handle != 0)
	    {
		EVENTMGR::UnregisterEventNfyFunc(m_output_buff_event_reg_handle);
	    }	    
	    SetFsmState(E_OUTPUTBUFF_FSM_STATE_WAIT_STATUS_AND_EVENTS);	    
	    GetOutputBufferStatus();
	    break;
	case E_FSM_EVENT_OB_GRACEFUL_HALT:
	    HandleGracefulHalt(&p_data->u.graceful_halt_data);
	    break;

    case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
        /* going to cdi server to clean all of the data from the demux output buffer
           staying in idle state (remux and pumping should be stopped already when this event happen so we're no expecting more streaming activities)*/
        CDISERVER_CleanDemuxOutputBuffer(m_output_buff_fd,
                                         CleanBufferCallback,
                                         this);
        break;
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::FsmWaitStatusAndEventsState(_in_ FSM_EVENT_OB     event,
													_in_ FSM_DATA        *p_data)
/*!<
  \Description: Final state machine for wait threshold crossed state
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitStatusAndEventsState");

    XDEBUG_TRACE1_1("OutputBuffer FSM event = %s",
					OutputBuffFsmEventToString(event));

    switch(event)
    {
	case E_FSM_EVENT_OB_INVALID:
	case E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT:
	case E_FSM_EVENT_OB_DATA_WAS_READ:
	case E_FSM_EVENT_OB_CHUNK_RELEASED:
	case E_FSM_EVENT_OB_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitStatusAndEventsState");
	    break;
	    
	case E_FSM_EVENT_OB_HIT_ME:
	    m_is_hit_me = XTRUE;
	    break;
	case E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED:
	    
	    /* verify that the CDI calls were successful */
	    if (p_data->ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Error in 'Get Status and Events'!");
		
		ReportErrorAndGoToErrorState(p_data->ms_status);
	    }
	    else
	    {
		/* we are during cancel job, filter is not running: we have to
		   empty demux output buffer if necessary, and afterwards we can
		   declare cancel job (flush buffer to disk) was done */
		if(m_flushing_buffer_to_disk == XTRUE)
		{
		    XDEBUG_TRACE1_1("pre-output is stopped, fd = %d", m_mux_fd);
		    
		    FlushBufferAndCancelJob (p_data->u.p_next_chunk_data);
		}
		
		/* Regular flow: we got this message due to
		   POLLPRI event from the device, i.e. threshold crossed.
		   (if we are not flushing the buffer, it means we didn't get
		   that Cancel Job, and the filter is still running) */
		else
		{
		    /* We expect that -
		       1. the threshold to be indeed crossed,
		       2. or we have a timeout on the demux output fd
		       3. or hit_me */
		    MS_ASSERT(((p_data->u.p_next_chunk_data->length +
				p_data->u.p_next_chunk_data->length_aux) >=
			       m_push_threshold) ||
			      (m_dest_read_timeout > 0) ||
			      (m_is_hit_me));
		    
		    CheckEnoughDataAndIssueReadNeeded(
			p_data->u.p_next_chunk_data,
			m_dest_quantum_size);
		}
	    }
	    
	    break;
	    
	case E_FSM_EVENT_OB_DATA_DISCARDED:
	    
	    /* if demux output buffer overflow =>
	       notify the Item with this error and stop recording */
	    /* if data was discarded, we do not flush the
	       buffer content into disk, as it might be discontinuous.
	       ********************************************************
	       NOTE TODO: we may want to flush the contents,
	       except for the part of it that is waiting to be released,
	       if any, as this part might have been filled with data
	       after some data was discarded.
	       ********************************************************
	       */
	    ReportErrorAndGoToErrorState(MS_STATUS_DEMUX_OUTPUT_OVERFLOW);
	    break;
	    
	case E_FSM_EVENT_OB_FLUSH_BUFFER:
	    /* ignore this now, we will refer to the flag (set to true already)
	       when we receive demux output buffer status */
	    break;
 	case E_FSM_EVENT_OB_GRACEFUL_HALT:
	    HandleGracefulHalt(&p_data->u.graceful_halt_data);
		break;

    case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
        MS_ASSERT_ZERO("We're not expecting any streaming activity when the CLEAN_DEMUX_OUTPUT_LAST_BUFFER is executed");
        /* Intentionally don't report the job as undone so that the error case will be caught by the job getting stuck. */
        break;
	    
    }/* switch */
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::FsmWaitDataWasReadState(_in_ FSM_EVENT_OB     event,
						_in_ FSM_DATA        *p_data)
/*!<
  \Description: Final state machine for wait data was read state
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitDataWasReadState");

    XDEBUG_TRACE1_1("OutputBuffer FSM event = %s",
					OutputBuffFsmEventToString(event));

    switch(event)
    {
	case E_FSM_EVENT_OB_INVALID:
	case E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT:
	case E_FSM_EVENT_OB_DATA_DISCARDED:
	case E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED:
	case E_FSM_EVENT_OB_CHUNK_RELEASED:
	case E_FSM_EVENT_OB_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitDataWasReadState");
	    break;	    	    
	case E_FSM_EVENT_OB_DATA_WAS_READ:
	    /* verify that the info of the "data_was_read" is valid */
	    if (p_data->ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Error in 'Data Was Read'!");
		/*
		  ilya come here : if we're transcoder and client disconnects, netdest would send an error here
		  what shall we do with it? */
		ReportErrorAndGoToErrorState(p_data->ms_status);
	    }
	    else
	    {
		SetFsmState(E_OUTPUTBUFF_FSM_STATE_WAIT_CHUNK_RELEASED);
		
		ReleaseChunk(p_data->u.p_data_was_read_info);
	    }
	    break;	    
	case E_FSM_EVENT_OB_FLUSH_BUFFER:
	    /* ignore this now, we will refer to the flag (set to true already)
	       when we receive the chunk released event */
	    break;
	case E_FSM_EVENT_OB_HIT_ME:
	    /*ignore this now, read neaded already sent*/
	    break;    
 	case E_FSM_EVENT_OB_GRACEFUL_HALT:
	    HandleGracefulHalt(&p_data->u.graceful_halt_data);
	    break;

    case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
        /* Need to wait for read needed and chunk released to complete before responding */
        break;
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::FsmWaitChunkReleasedState(_in_ FSM_EVENT_OB     event,
						  _in_ FSM_DATA        *p_data)
/*!<
  \Description: Final state machine for wait chunk released state
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitChunkReleasedState");

    XDEBUG_TRACE1_1("OutputBuffer FSM event = %s",
		    OutputBuffFsmEventToString(event));

    switch(event)
    {
	case E_FSM_EVENT_OB_INVALID:
	case E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT:
	case E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED:
	case E_FSM_EVENT_OB_DATA_WAS_READ:
	case E_FSM_EVENT_OB_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitChunkReleasedState");
	    break;
	    
	case E_FSM_EVENT_OB_HIT_ME:
	    m_is_hit_me = XTRUE;
	    break;
	    
	case E_FSM_EVENT_OB_CHUNK_RELEASED:
	    
	    /* verify that the CDI calls were successful */
	    if (p_data->ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Error in 'Chunk Released'!");
		
		ReportErrorAndGoToErrorState(p_data->ms_status);
	    }
	    else
	    {
                ChunkReleased(p_data->u.p_next_chunk_data);
	    }
	    break;
	    
	case E_FSM_EVENT_OB_DATA_DISCARDED:
	    
	    /* if demux output buffer overflow =>
	       notify the Item with this error and stop recording */
	    /* if data was discarded, we do not flush the
	       buffer content into disk, as it might be discontinuous.
	       ********************************************************
	       NOTE TODO: we may want to flush the contents,
	       except for the part of it that is waiting to be released,
	       if any, as this part might have been filled with data
	       after some data was discarded.
	       ********************************************************
	       */
	    
	    ReportErrorAndGoToErrorState(MS_STATUS_DEMUX_OUTPUT_OVERFLOW);
	    
	    break;
	    
	    
	case E_FSM_EVENT_OB_FLUSH_BUFFER:
	    /* ignore this now, we will refer to the flag (set to true already)
	       when we receive the chunk released event */
	    break;
 	case E_FSM_EVENT_OB_GRACEFUL_HALT:
	    HandleGracefulHalt(&p_data->u.graceful_halt_data);
		break;

    case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
        /* Need to wait for read needed and chunk released to complete before responding */
        break;
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::FsmErrorState(_in_ FSM_EVENT_OB     event,
				      _in_ FSM_DATA        *p_data)
/*!<
  \Description: Final state machine for error state
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmErrorState");

    XDEBUG_TRACE1_1("OutputBuffer FSM event = %s",
		    OutputBuffFsmEventToString(event));

    switch(event)
    {
	case E_FSM_EVENT_OB_INVALID:
	case E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT:
	case E_FSM_EVENT_OB_DATA_DISCARDED:
	case E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED:
	case E_FSM_EVENT_OB_DATA_WAS_READ:
	case E_FSM_EVENT_OB_CHUNK_RELEASED:
	case E_FSM_EVENT_OB_HIT_ME:
	case E_FSM_EVENT_OB_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmErrorState");
	    break;	    
	case E_FSM_EVENT_OB_FLUSH_BUFFER:
#if 0 /* KTAL - problematic fix ? */
	    /*
	      although we are in error state,
	      we can try to flush the rest of the data in the demux output
	      buffer.
	      Once we finish writing everything, the filter will notify that
	      the FLUSH_BUFFER job is undone because of the
	      flushing_buffer_to_disk flag
	    */
	    SetFsmState(E_OUTPUTBUFF_FSM_STATE_WAIT_STATUS_AND_EVENTS);
	    
	    GetOutputBufferStatus();
#endif /* 0 */
	    /* we are left at error state, who cares. */
	    NotifyJobUndone(MS_JOB_ID_FLUSH_BUFFER);
		break;
 	case E_FSM_EVENT_OB_GRACEFUL_HALT:
	    HandleGracefulHalt(&p_data->u.graceful_halt_data);
		break;
 	case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
 	    m_cleaning_buffer = XFALSE;
 	    NotifyJobUndone(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER);
 	    break;
    }/* switch */
}

/*<<<<<<<<<<<<<<<<<<<< private functions implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::ReportErrorAndGoToErrorState(_in_ MS_STATUS        error_stat)
/*!<
  \Description: Call ITEM_FatalError and goto error state (unless in end state)
  \Parameters:
  \- error_stat: error status to report to item.
  \Temporal Properties: Synchronous, Short
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    SetFsmState(E_OUTPUTBUFF_FSM_STATE_ERROR);

    /* Ensure we inform ITEM that the graceful halt has completed */
    if (m_during_graceful_halt)
    {
        FinalizeGracefulHalt();
    }

    if(m_flushing_buffer_to_disk == XTRUE)
    {
        /* We got here due to DATA_DISCARDED,
           or due to error in  OUTPUT_BUFF_STATUS_ARRIVED,
           or in CHUNK_RELEASED,
           so we cannot go on emptying the buffer,
           so we cancel the job here. */
        
		NotifyJobUndone(MS_JOB_ID_FLUSH_BUFFER);
        /* Note: we do not report an error, it is the end of the recording */
    }
    else
    {
        NotifyError(error_stat);
    }
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::IssueReadNeeded(
    _in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk_data)
    
/*!<
  \Description: Issue a read needed request to destination
  \Parameters:
  \- p_next_chunk_data: Pointer to next chunk data
  \Temporal Properties: Asynchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IssueReadNeeded");
    
    DEST_PUSH_READ_NEEDED_INFO read_needed_info;
    memset(&read_needed_info,0,sizeof(read_needed_info));
    XULONG offset;
    /*
      TODO: for read implementation (in the future)
      -> check alignment of pushed data
    */

    /* prepare read needed info: */
    read_needed_info.header.p_src =
		m_mmaped_output_buffer.p_buffer +
		p_next_chunk_data->offset +
		m_bytes_wait_release;

    /* can be equal when sending respond for hit me with 0 bytes */
    MS_ASSERT(p_next_chunk_data->length >= m_bytes_wait_release);

    /* push all the data from the output buffer */
    read_needed_info.header.num_bytes =
		p_next_chunk_data->length -
		m_bytes_wait_release;
    
    /* adjust the p_src & p_aux according to m_bytes_waiting_dwr */
    if(p_next_chunk_data->length_aux)
    {
        if(read_needed_info.header.num_bytes > m_bytes_waiting_dwr )
        {
            /* offset in to the first chunk */
            /* advance the p_src to send */
            XDEBUG_TRACE1_3("offset in first chunk, m_bytes_waiting_dwr = %d, num_bytes = %d, p_src = %p",
                            m_bytes_waiting_dwr,
                            read_needed_info.header.num_bytes,
                            read_needed_info.header.p_src);
            read_needed_info.header.p_src += m_bytes_waiting_dwr;
            read_needed_info.header.num_bytes -= m_bytes_waiting_dwr;
            XDEBUG_TRACE1_2("after manipulating num_bytes = %d, p_src = %p",
                            read_needed_info.header.num_bytes,
                            read_needed_info.header.p_src);
            read_needed_info.header.p_src_aux =
                m_mmaped_output_buffer.p_buffer;
	    
            read_needed_info.header.num_bytes_aux =
                p_next_chunk_data->length_aux;
        }
        else
        {
            offset = m_bytes_waiting_dwr - read_needed_info.header.num_bytes;
            
            /* offset in to the second chunk */
            XDEBUG_TRACE1_4("offset in second chunk, m_bytes_waiting_dwr = %d, offset = %d, num_bytes = %d, p_src = %p",
                            m_bytes_waiting_dwr,
                            offset,
                            read_needed_info.header.num_bytes,
                            read_needed_info.header.p_src);
            
            read_needed_info.header.p_src = m_mmaped_output_buffer.p_buffer + offset;
            read_needed_info.header.num_bytes = p_next_chunk_data->length_aux - offset;
            XDEBUG_TRACE1_2("after manipulating num_bytes = %d, p_src = %p",
                            read_needed_info.header.num_bytes,
                            read_needed_info.header.p_src);
            
            read_needed_info.header.p_src_aux = 0;
            read_needed_info.header.num_bytes_aux = 0;
        }
    }
    else
    {
        /* advance the p_src to send */
        XDEBUG_TRACE1_3("offset in first chunk, m_bytes_waiting_dwr = %d, num_bytes = %d, p_src = %p",
                        m_bytes_waiting_dwr,
                        read_needed_info.header.num_bytes,
                        read_needed_info.header.p_src);
        read_needed_info.header.p_src += m_bytes_waiting_dwr;
        read_needed_info.header.num_bytes -= m_bytes_waiting_dwr;
        
        XDEBUG_TRACE1_2("after manipulating num_bytes = %d, p_src = %p",
                        read_needed_info.header.num_bytes,
                        read_needed_info.header.p_src);
        
        read_needed_info.header.p_src_aux = 0;
        read_needed_info.header.num_bytes_aux = 0;
    }
    
    /* prepare read needed info header: */
    read_needed_info.header.is_begin_of_file = XFALSE;
    read_needed_info.header.garbage_bytes_before = 0;
    
    XI64Add(&read_needed_info.header.first_packet_number,
            &m_last_whole_packet_read,
            &ms_one64);
    
    XI64Set(&read_needed_info.header.first_packet_time_stamp,
		&p_next_chunk_data->first_packet_time_stamp);
    
    XI64Set(&read_needed_info.header.last_packet_time_stamp,
	    &p_next_chunk_data->last_packet_time_stamp);
    
    read_needed_info.header.offset_into_first_packet =
        m_last_offset_into_packet_read;
    
    read_needed_info.header.packet_bytes_data =
		read_needed_info.header.num_bytes + read_needed_info.header.num_bytes_aux;

    read_needed_info.header.is_end_of_reverse_block = XFALSE;
    read_needed_info.header.is_end_of_key_frame = XFALSE;
    read_needed_info.header.garbage_bytes_after = 0;
    read_needed_info.header.is_discontinuity = XFALSE;

    /*
	  if in flushing last buffer to disk job -
	  send EOF, to notify the destination that this
	  is the last chunk that can be pushed
	*/
    if (m_flushing_buffer_to_disk == XTRUE)
    {
        read_needed_info.header.is_end_of_file = XTRUE;
    }
    else
    {
        read_needed_info.header.is_end_of_file = XFALSE;
    }

    /* every read needed unsets the hit_me request, if requester wants another
       read me, he can send again a hit me command */
    m_is_hit_me = XFALSE;
    
    /* update the number of bytes we are expecting dwr on it */
    m_bytes_waiting_dwr += read_needed_info.header.packet_bytes_data;

    XDEBUG_TRACE1_6("Filter issued read needed request: num_bytes = %u, "
                    "p_src = %p, num_bytes_aux = %u, p_src_aux = %p"
                    "1st packet = (%ld, %lu)",
                    read_needed_info.header.num_bytes,
                    read_needed_info.header.p_src,
                    read_needed_info.header.num_bytes_aux,
                    read_needed_info.header.p_src_aux,
                    MSUTILS::XI64Hi(&read_needed_info.header.first_packet_number),
                    MSUTILS::XI64Low(&read_needed_info.header.first_packet_number));
    
    
    XDEBUG_TRACE1_2("Filter issued read needed request: %s, while m_bytes_waiting_dwr = %d",
                    MSUTILS::HeaderPointersToString(&read_needed_info.header),
                    m_bytes_waiting_dwr);
#ifdef ENABLE_TRANSCODING
	XI64Set(&read_needed_info.header.encoded_PTS, &p_next_chunk_data->encoded_PTS);
#endif /*ENABLE_TRANSCODING*/
    /* issue read needed request to dest */
    m_p_attached_dest->ReadNeeded(this,
                                  &read_needed_info);
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::ChunkReleased(
    _in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk)
/*!<
  \Description: Chunk has been released after the
  E_FSM_EVENT_OB_CHUNK_RELEASED event
  \Parameters:
  \- p_next chunk: Pointer to demux output buffer status received from CDI srvr.
  \Temporal Properties: Asynchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ChunkReleased");

    /* We are in cancel job of flushing the buffer to disk
       (after the filter was stopped).
       We have to empty demux output buffer if necessary */
    if(m_flushing_buffer_to_disk == XTRUE)
    {
        XDEBUG_TRACE1_1("remux/transcoder is stopped, fd = %d", m_mux_fd);
    
        FlushBufferAndCancelJob(p_next_chunk);
    }
	
    /* Filter running: go back to waiting for POLLPRI events,
       unless the buffer meanwhile filled above threshold */
    else
    {
       CheckEnoughDataAndIssueReadNeeded(
	   p_next_chunk,
	   m_push_threshold);
    }
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::ReleaseChunk(
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO    *p_data_was_read_info)
/*!<
  \Description: Performs the ReleaseChunk after the
  E_FSM_EVENT_OB_DATA_WAS_READ event
  \Parameters:
  \- p_data_was_read_info: Pointer to the data was read info struct
  \Temporal Properties: Asynchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseChunk");

    XULONG          whole_packets_read;
    XI64            whole_packets_read64;

    /*
      total number of bytes to release before enforcing
      the packet size alignment limitation on demux
      output release chunk
    */
    XULONG bytes_need_release;
    XULONG bytes_advanced;
    /*
      total number of bytes to release after enforcing
      the packet size alignment limitation on demux
      output release chunk
    */
    XULONG          bytes_to_release;

    XDEBUG_TRACE1_3("Bytes read = %d with processing_done = %s, m_bytes_waiting_dwr = %d",
                    p_data_was_read_info->bytes_read,
                    XBOOL_TO_STRING(p_data_was_read_info->processing_done),
                    m_bytes_waiting_dwr);
    
    if(p_data_was_read_info->processing_done == XTRUE)
    {
        bytes_need_release = p_data_was_read_info->bytes_read;
        m_bytes_waiting_dwr = 0;
        XDEBUG_TRACE1_1("calc bytes_need_release = %d", bytes_need_release);
    }
    else
    {
        MS_ASSERT(m_bytes_waiting_dwr >= p_data_was_read_info->bytes_read);
        bytes_need_release = p_data_was_read_info->bytes_read;
        m_bytes_waiting_dwr -= bytes_need_release;
        XDEBUG_TRACE1_1("calc bytes_need_release = %d", bytes_need_release);
    }
    
    bytes_need_release += m_bytes_wait_release;
    
    m_bytes_wait_release =
        bytes_need_release % m_packet_size;
    
    bytes_to_release =
        bytes_need_release - m_bytes_wait_release;
    
    
    XDEBUG_TRACE1_2("going to release chunk in size %d, m_bytes_waiting_dwr = %d", 
                    bytes_to_release,
                    m_bytes_waiting_dwr);
    
    /* send the request to release chunk to CDI server */
    OutputBuffReleaseChunk(bytes_to_release);
    
#ifdef OUTPUTBUFF_PRINTOUTS
    m_last_release_chunk_time = MS_PORT_GetTimeInMilli();
    XDEBUG_TRACE1_2("Time from threshold crossed event to release"
                    " chunk is: %u milli seconds. "
                    "Current released chunk size is: %d bytes\n",
                    (m_last_release_chunk_time -
                     m_threshold_crossed_time),
                    bytes_to_release);
#endif
    
    bytes_advanced = bytes_need_release + m_bytes_waiting_dwr;
    
    /*
      if pushed data size does not divides by packet size,
      we save the 'leftover' bytes to update the next read
      needed request header (as offset_into_first_packet)
    */
    m_last_offset_into_packet_read =
        (bytes_advanced % m_packet_size);
    
    /*
      this exhausting XI64 calculation comes to update the
      number of whole packets that we read up until now:
      
      whole_packets_read +=
      (bytes_read - (bytes_read % packet_size))/ packet_size
    */
    whole_packets_read =
        ((bytes_advanced -
          (bytes_advanced % m_packet_size)) /
         m_packet_size);
    
    XI64SetLong(&whole_packets_read64,
                0,
                whole_packets_read);
    
    XI64Add(&(m_last_whole_packet_read),
            &(m_last_whole_packet_read),
            &whole_packets_read64);
    
    
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleOutputBufferStatusAndEvents(
    _in_ MS_STATUS           cdi_status,
    _in_ int                 events,
    _in_ NEXT_CHUNK_DATA_EX    *p_next_chunk)
/*!<
  \Description: Handles the "status arrived" notification
  (Checks for Data discarded, otherwise fires FSM event).
  \Parameters:
  \- events: events bitmask received from CDI server
  \- p_next_chunk_data: Pointer to next chunk data received from CDI srvr.
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOutputBufferStatusAndEvents");
    
    FSM_DATA                       fsm_data;
#ifdef OUTPUTBUFF_PRINTOUTS
    unsigned int                   current_data_discarded_time;
#endif
    if(IsDataDiscardedEvent(events) ||IsHighThresholdCrossedEvent(events))
    {
        XDEBUG_TRACE1_2("events %d %s", 
                        events,
                        IsDataDiscardedEvent(events) ?
                        "EVENT_DATA_DISCARDED":                   
                        "EVENT_HIGH_THRESHOLD_CROSSED" );
    }
    
    if(IsMetadataMonitorOverflow(events) || IsMetadataMonitorThresholdReached(events))
	{
		XDEBUG_ASSERT(E_MS_FILTER_TYPE_TRANSCODER==m_type);
		XDEBUG_TRACE1_2("events %d %s", 
                        events,
                        IsMetadataMonitorThresholdReached(events)?
                        "MONITOR_THRESHOLD_REACHED":                   
                        "MONITOR_DATA_OVERFLOW" );
    }
    /* We do not validate which one of the output events is on,
       as we also receive this callback after closing the output,
       when we do not expect events bits to be on. */
     
    fsm_data.ms_status = cdi_status;
    fsm_data.u.p_next_chunk_data = p_next_chunk;
    
    XDEBUG_TRACE1_5("-MS_DEMUX_BUFFER- output buffer data: events %d"
                    " status %d offset %d, len %d, aux %d",
                    cdi_status,
					p_next_chunk->events,
                    p_next_chunk->offset,
                    p_next_chunk->length,
                    p_next_chunk->length_aux);
    
    
    /* if demux output buffer overflow, fire data discarded event */
    if ((cdi_status == MS_STATUS_OK) && (IsDataDiscardedEvent(events)))
    {
#ifdef OUTPUTBUFF_PRINTOUTS
        current_data_discarded_time = MS_PORT_GetTimeInMilli();
        XDEBUG_TRACE1_2("Time from last release chunk to current"
                        " data discarded event is: %u milli seconds."
                        "Time from last timeout c'back to current"
                        " data discarded event is: %u milli seconds\n",
                        (current_data_discarded_time -
                         m_last_release_chunk_time),
                        (current_data_discarded_time -
                         m_last_timeout_cback_time));
#endif
        XDEBUG_ERR1_1("-MS_DEMUX_BUFFER- OutputBuffer filter %p: Overflow detected "
                      "data has been discarded!!!", this);
        MS_PRINT(("-MS_DEMUX_BUFFER- OutputBuffer filter %p: Overflow detected "
				  "data has been discarded!!!\n", this));        
        Fsm(E_FSM_EVENT_OB_DATA_DISCARDED,
            &fsm_data);
    }

    /* if no error, fire status arrived (used to be threshold crossed) event */
    else
    {
        /* if high threshold has been crossed, print a warning */
        if (IsHighThresholdCrossedEvent(events))
        {
            XDEBUG_WARN1_2("-MS_DEMUX_BUFFER- demux output buffer high "
                           "threshold %lu, has been crossed! The buffer size "
                           "is %lu, beware it is nearing overflow...",
                           m_push_threshold,
                           m_mmaped_output_buffer.buffer_capacity);
        }
        
        XDEBUG_TRACE1_0("firing FSM_EVENT_OUTPUT_BUFF_STATUS_ARRIVED");
        
        Fsm(E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED,
            &fsm_data);
    }
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleChunkReleased(
    _in_ MS_STATUS                           cdi_status,
    _in_ int                                 events,
    _in_ NEXT_CHUNK_DATA_EX           *p_next_chunk_data)
/*!<
  \Description: Handles the chunk released and status arrived notifications
  (Checks for Data discarded, otherwise fires FSM event).
  \Parameters:
  \- events: events bitmask received from CDI server
  \- p_next_chunk_data: Pointer to next chunk data received from CDI srvr.
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleChunkReleased");
    
    FSM_DATA                       fsm_data;
#ifdef OUTPUTBUFF_PRINTOUTS
    unsigned int                   current_data_discarded_time;
#endif
    if (events)
	{
		XDEBUG_TRACE1_2("events %d %s", events,
						IsDataDiscardedEvent(events) ?
						"EVENT_DATA_DISCARDED" :
						"EVENT_HIGH_THRESHOLD_CROSSED");

    }
	else
	{
		XDEBUG_TRACE3_0("events 0: NO_EVENT");
	}
    /* We do not validate that one of the demux output events is on,
       as we receive this callback after chunk was released,
       when we do not expect events bits to be on. */
    
    
    /* we already checked the status we got from the CDI server
       in the callback function, and called ITEM_FatalError there. */
    fsm_data.ms_status = cdi_status;
    fsm_data.u.p_next_chunk_data = p_next_chunk_data;
    
    XDEBUG_TRACE1_3("-MS_DEMUX_BUFFER- demux output buffer data:"
                    " offset %d, len %d, aux %d",
					p_next_chunk_data->offset,
					p_next_chunk_data->length,
					p_next_chunk_data->length_aux);


    /* if demux output buffer overflow, fire data discarded event */
    if ((cdi_status == MS_STATUS_OK) &&	IsDataDiscardedEvent(events))
    {
#ifdef OUTPUTBUFF_PRINTOUTS
        current_data_discarded_time = MS_PORT_GetTimeInMilli();
        XDEBUG_TRACE1_2("Time from last release chunk to current"
						" data discarded event is: %u milli seconds. "
						"Time from last timeout c'back to current"
						" data discarded event is: %u milli seconds\n",
						(current_data_discarded_time -
						 m_last_release_chunk_time),
                        (current_data_discarded_time -
						 m_last_timeout_cback_time));
#endif
        XDEBUG_ERR1_1("-MS_DEMUX_BUFFER- OutputBuffer filter %p: Overflow detected "
					  "data has been discarded!!!", this);
        MS_PRINT(("-MS_DEMUX_BUFFER- OutputBuffer filter %p: Overflow detected "
				  "data has been discarded!!!\n", this));
        Fsm(E_FSM_EVENT_OB_DATA_DISCARDED,
			&fsm_data);
    }
    /* if no error, fire chunk released event */
    else
    {
        /* if high threshold has been crossed, print a warning */
        if ((unsigned)events & IsHighThresholdCrossedEvent(events))
        {
            XDEBUG_WARN1_2("-MS_DEMUX_BUFFER- demux output buffer high "
						   "threshold %lu, has been crossed! The buffer "
						   "size is %lu, beware it is nearing overflow...",
						   m_push_threshold,
						   m_mmaped_output_buffer.buffer_capacity);
        }

        XDEBUG_TRACE1_0("firing FSM_EVENT_CHUNK_RELEASED");

        Fsm(E_FSM_EVENT_OB_CHUNK_RELEASED,
			&fsm_data);
    }
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::CheckEnoughDataAndIssueReadNeeded(
	_in_ const NEXT_CHUNK_DATA_EX     *p_next_chunk,
	_in_ XULONG                    data_atomic_unit)
/*!<
  \Description: If threshold crossed, issues read.
  Otherwise, re-registers to event manager.
  \Parameters:
  \- p_next chunk: Pointer to demux output buffer status received from CDI srvr.
  \- minimum_data_to_write: do not flush to disk if there's less than that
  in the demux output buffer.
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CheckEnoughDataAndIssueReadNeeded");
    XULONG remainder;
    /* if threshold was not crossed, go back waiting for messages */
    /* if hit_me was requested, then pass any amount */
    XDEBUG_TRACE1_4("p_next_chunk->length = %d, p_next_chunk->length_aux = %d, m_bytes_waiting_dwr = %d, "
					"data_atomic_unit = %d",
					p_next_chunk->length,
					p_next_chunk->length_aux,
					m_bytes_waiting_dwr,
					data_atomic_unit);

    if (((p_next_chunk->length + p_next_chunk->length_aux - m_bytes_waiting_dwr) <
         data_atomic_unit) && !(m_is_hit_me))
    {
        SetFsmState(E_OUTPUTBUFF_FSM_STATE_IDLE);
        if (m_should_register_to_output_buff_event)
        {
            EVENTMGR::RegisterEventNfyFunc(OutputBufferEventHandler,
                                           m_output_buff_fd,
                                           MS_PORT_POLLPRI,
                                           m_dest_read_timeout,
                                           this,
                                           &m_output_buff_event_reg_handle);
        }
        else
        {
            /* Ensure we inform ITEM that the graceful halt has completed */
            if (m_during_graceful_halt)
            {
                FinalizeGracefulHalt();
            }

            if (XTRUE == m_cleaning_buffer)
            {
                FSM_DATA fsm_data;

                /* Inject the delayed E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER event into the FSM now */
                fsm_data.ms_status = MS_STATUS_OK;
                Fsm(E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
                     &fsm_data);
            }

            XDEBUG_TRACE1_0("going to IDLE state without registering at EVENTMGR");
        }
    }
    else
    {
        SetFsmState(E_OUTPUTBUFF_FSM_STATE_WAIT_DATA_WAS_READ);
        
#ifdef OUTPUTBUFF_PRINTOUTS
        m_threshold_crossed_time = MS_PORT_GetTimeInMilli();
        XDEBUG_TRACE1_2("Time from last release chunk to current "
                        "threshold crossed event is: %u milli seconds. "
                        "time from last timeout c'back to current "
                        "threshold crossed event is: %u milli seconds",
                        (m_threshold_crossed_time -
                         m_last_release_chunk_time),
                        (m_threshold_crossed_time -
                         m_last_timeout_cback_time));
#endif

        /*Make sure that that data is in complete multiple of data_atomic_unit*/
        if (XFALSE == m_is_hit_me)   /* if we're not in a hit_me state... BDL (hit_me) will not be dealt in this block */
        {
            remainder = (p_next_chunk->length + p_next_chunk->length_aux)%data_atomic_unit;
            if (remainder != 0){
                if (p_next_chunk->length_aux >= remainder){
                    ((NEXT_CHUNK_DATA_EX*)p_next_chunk)->length_aux -= remainder;
                }
                else{
                    ((NEXT_CHUNK_DATA_EX*)p_next_chunk)->length -= (remainder - p_next_chunk->length_aux);
                    ((NEXT_CHUNK_DATA_EX*)p_next_chunk)->length_aux = 0;
                }
            }
        }
        IssueReadNeeded(p_next_chunk);
    }
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::FlushBufferAndCancelJob(
	_in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk)
/*!<
  \Description: Empties the demux output buffer if not empty,
  otherwise cancells job
  \Parameters:
  \- p_next chunk: Pointer to demux output buffer status received from CDI srvr.
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FlushBufferAndCancelJob");

    /* if demux output buffer is empty */
    if(((((p_next_chunk->length + p_next_chunk->length_aux) - m_bytes_wait_release) == 0)  
		&& !(m_is_hit_me)) || 
       (m_workaround_for_truncate_sharing_wp == true))
    {
		if(m_workaround_for_truncate_sharing_wp == true)
		{
			XDEBUG_TRACE1_0("m_workaround_for_truncate_sharing_wp is true, stop looping on the state machine");
		}
        XDEBUG_TRACE1_2("-MS_DEMUX_BUFFER- Output closing,quantum_size = %d "
						"demux output buffer level = %d",
						m_dest_quantum_size,
						p_next_chunk->length + p_next_chunk->length_aux);
	
        SetFsmState(E_OUTPUTBUFF_FSM_STATE_IDLE);
		m_flushing_buffer_to_disk = XFALSE;
		m_workaround_for_truncate_sharing_wp=false;
	
		NotifyJobUndone(MS_JOB_ID_FLUSH_BUFFER);
    }
    else /* demux output buffer NOT empty */
    {
		XDEBUG_TRACE1_0("set m_workaround_for_truncate_sharing_wp to true"); 
		m_workaround_for_truncate_sharing_wp = true ; 
        XDEBUG_TRACE1_1("-MS_DEMUX_BUFFER- Output closing, emptying buffer,"
						"demux output buffer level = %d",
						p_next_chunk->length + p_next_chunk->length_aux);

        SetFsmState(E_OUTPUTBUFF_FSM_STATE_WAIT_DATA_WAS_READ);

        IssueReadNeeded(p_next_chunk);
    }
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::OutputBufferEventHandler(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Event manager callback function
  \Parameters:
  \- data: Event manager notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OutputBufferEventHandler");

    FSM_DATA             fsm_data;
    OUTPUTBUFF_FILTER   *p_this;
    MS_STATUS            ms_status = MS_STATUS_OK;

    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
        /* demux output event occured */
        p_this = (OUTPUTBUFF_FILTER*)data.data.event_occured_data.p_user_data;

        /* mark that we are no longer registered at the event manager,
		   as we are not going to re-register here immediately! so we should be
		   aware of this state, in case we are requested to Unregister now. */
        p_this->m_output_buff_event_reg_handle = 0;

        if (data.data.event_occured_data.fd == -1)
        {
            MS_XERR_AB(data.data.event_occured_data.fd != -1);
            XERR_RAISE(ms_status,MS_STATUS_ERROR);
        }

        if ((data.data.event_occured_data.events != MS_PORT_POLLPRI) &&
			(p_this->m_dest_read_timeout <=0) )
        {
            MS_XERR_AB((data.data.event_occured_data.events == MS_PORT_POLLPRI) ||
					   (p_this->m_dest_read_timeout > 0));
            XERR_RAISE(ms_status,MS_STATUS_ERROR);
        }
		/*ilya could we divide event from timeout here anyhow?*/

        /* fire an E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT */
        fsm_data.ms_status = MS_STATUS_OK;
        p_this->Fsm(E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT, &fsm_data);
    }

    else  /* data.type != E_EVENTMGR_NFY_TYPE_EVENT_OCCURED */
    {
        MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);

        p_this = (OUTPUTBUFF_FILTER*)data.data.registration_cancel_data.p_user_data;

        /* mark that we are no longer registered at the event manager,
		   even though on UndoJob this is not really useful.. */
        p_this->m_output_buff_event_reg_handle = 0;

	/* in case cancel was done while still should be register to the event, re-register
	   e.g. getting read_requirements_info command while running. */
	if ((p_this->m_should_register_to_output_buff_event) && (p_this->m_is_hit_me == XFALSE))
	{
	    XDEBUG_TRACE1_0("re-register after cancel");
	    EVENTMGR::RegisterEventNfyFunc(OutputBufferEventHandler,
					   p_this->m_output_buff_fd,
					   MS_PORT_POLLPRI,
					   p_this->m_dest_read_timeout,
					   p_this,
					   &p_this->m_output_buff_event_reg_handle);
	}
	else if(p_this->m_during_graceful_halt)
	{
	    p_this->FinalizeGracefulHalt();
	}
	else
	{	    	    
	    /* if this callback was called as a result of hit me event,no need to
	       undo the job, since we are no longer registered */
	    if(p_this->m_is_hit_me == XFALSE)
	    {
		p_this->NotifyOutputBufferEventsJobUndone();
	    }
	}
    }
    
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	p_this->NotifyError(ms_status);
    }
}

#ifdef OUTPUTBUFF_PRINTOUTS
/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::EventManagerTimeoutCallback(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Event manager timeout callback function
  \Parameters:
  \- data: Event manager notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EventManagerTimeoutCallback");

    int                res;
    OUTPUTBUFF_FILTER       *p_this;
    DemuxBufferChunk   chunk_info;
    unsigned int       current_timeout_cback_time = MS_PORT_GetTimeInMilli();

    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {

        p_this = (OUTPUTBUFF_FILTER*)data.data.event_occured_data.p_user_data;

        /* get next chunk */
        res = MS_ioctl(p_this->m_output_buff_fd,
					   OUTPUT_BUFF_NEXT_CHUNK,
					   &chunk_info);

        if(res != 0)
        {
            MS_ASSERT_ZERO("Failed to get next chunk from demux output");
        }

        XDEBUG_TRACE1_2("-MS_DEMUX_BUFFER- Time from last timeout c'back "
						"to current "
						"timeout c'back is: %u milli seconds"
						"Current buffer level is: %d bytes\n",
						(current_timeout_cback_time -
						 p_this->m_last_timeout_cback_time),
                        (chunk_info.length + chunk_info.lengthAux));

        p_this->m_last_timeout_cback_time = current_timeout_cback_time;

        /* do not register after the cancel job. don't think it may happen here anyway. */
        if (p_this->m_should_register_to_output_buff_event == XTRUE)
        {
			EVENTMGR::RegisterEventNfyFunc(EventManagerTimeoutCallback,
										   -1, /* no fd */
										   0, /* no events */
										   100, /* timeout in msec */
										   p_this, /* user data */
										   &p_this->m_output_printouts_timeout_reg_handle);
        }
    }
    else  /* data.type != E_EVENTMGR_NFY_TYPE_EVENT_OCCURED */
    {
        MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
    }
}
#endif



/*---------------------------------------------------------------------------*/
/* Job handlers                                                              */
/*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::ResolveDevicesCallback(
	void                  *p_user_data,
	XCONNECTION            xconn,
	RESOLVE_DEVICE_RESULT *p_results,
	int                    num_results)
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveDevicesCallback");

    OUTPUTBUFF_FILTER *p_this = (OUTPUTBUFF_FILTER*)p_user_data;    
    MS_ASSERT(p_this != NULL);
    
    p_this->HandleDevicesResolved(p_results, num_results);
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleSetBufferSizeJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SET_BUFFER_SIZE job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be do).
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetBufferSizeJob");

    /* different buffer sizes for different child objects (remux, or xcode_output) */
    m_mmaped_output_buffer.buffer_capacity = CalculateBufferSize();
    
    XDEBUG_TRACE1_1("-MS_DEMUX_BUFFER- output buffer size will be %d",
					m_mmaped_output_buffer.buffer_capacity);
    
    NotifyJobDone(job_id, MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleFlushBufferJob(
	uint32_t        job_id,
	JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_FLUSH_BUFFER job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be undo).
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFlushBufferJob");

    FSM_DATA               fsm_data;

    MS_ASSERT(job_id == MS_JOB_ID_FLUSH_BUFFER);

    switch (operation)
    
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE1_0("Flush do , hack , notify done"); 
	    m_workaround_for_truncate_sharing_wp = false; 
	    NotifyJobDone(MS_JOB_ID_FLUSH_BUFFER,
					  MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* flag that we are flushing the buffer.
	       This flag is necessary in order not to duplicate many states in the FSM */
	    m_flushing_buffer_to_disk = XTRUE;
	    /* fire flush buffer to disk event  */
	    fsm_data.ms_status = MS_STATUS_OK;
	    Fsm(E_FSM_EVENT_OB_FLUSH_BUFFER,
			&fsm_data);	    /* AKATZ - do we want in undo to pass null ?*/
	    
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    break;
    }    
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleShareBufferInfoJob(
	uint32_t        job_id,
	JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SHARE_BUFFER_INFO job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be od).
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleShareBufferInfoJob");

    DEST_CMD cmd;
    MS_ASSERT(job_id == MS_JOB_ID_SHARE_BUFFER_INFO);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    cmd.tag = E_DEST_CMD_UPDATE_BUFFER_INFO;
	    cmd.data.update_buffer_info_data.p_buffer = m_mmaped_output_buffer.p_buffer;
	    cmd.data.update_buffer_info_data.size = m_mmaped_output_buffer.buffer_capacity;

	    m_p_attached_dest->Command(this, &cmd);
	    NotifyJobDone(MS_JOB_ID_SHARE_BUFFER_INFO,
					  MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* AKATZ - do we want in undo to pass null ?*/
	    NotifyJobUndone(MS_JOB_ID_SHARE_BUFFER_INFO);

	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
uint32_t OUTPUTBUFF_FILTER::GetJobRefCount(uint32_t job_id)
/*!<
  \Description: Returns the number of times the give job_id was done
  \Parameters:
  \- job_id : ID of the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetJobRefCount");

    for (uint32_t i=0; i<OUTPUTBUFF_FILTER_MAX_JOBS; ++i)
    {
		if (m_jobs_status[i].job_id == job_id)
		{
			XDEBUG_TRACE1_2("Job: %s has ref count of %d",
							MS_JobIDToString(job_id),
							m_jobs_status[i].ref_count);
			return m_jobs_status[i].ref_count;
		}
    }
    
    XDEBUG_TRACE1_1("Job %s was never done, it has therefore ref count 0",
					MS_JobIDToString(job_id));
    return 0;
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::NotifyJobDone(
    uint32_t        job_id,
    MS_STATUS       result)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyJobDone");

    
    if (result == MS_STATUS_OK)
    {
		uint32_t i;
		/* on success increment the job ref count */
		for (i=0; i<OUTPUTBUFF_FILTER_MAX_JOBS; ++i)
		{
			if (m_jobs_status[i].job_id == job_id)
			{
				++m_jobs_status[i].ref_count;
				XDEBUG_TRACE1_2("Job: %s was incremented to ref count of %d",
								MS_JobIDToString(job_id),
								m_jobs_status[i].ref_count);
				break;
			}
		}

		/* if job was not found, register it now and set ref count to 1 */
		if (i == OUTPUTBUFF_FILTER_MAX_JOBS) 
		{
			/* Job was never registered in the jobs_status array - register it now */
			for (i=0; i<OUTPUTBUFF_FILTER_MAX_JOBS; ++i)
			{
				/* look for an empty slot */
				if (m_jobs_status[i].job_id == MS_JOB_ID_INVALID)
				{
					m_jobs_status[i].job_id = job_id;
					m_jobs_status[i].ref_count = 1;
					XDEBUG_TRACE1_1("Job: %s was registered and ref count set to 1",
									MS_JobIDToString(job_id));
					break;
				}
			}
			if (i == OUTPUTBUFF_FILTER_MAX_JOBS)
			{
				/* couldn't find empty spot */
				MS_ASSERT_ZERO("couldn't find empty spot in the job array");
			}
		}	
    }
    m_p_item_running_jobs->JobDone(job_id, result);
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::NotifyJobUndone(
    uint32_t        job_id)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyJobUndone");

    /* decrement job ref count */
    for (uint32_t i=0; i<OUTPUTBUFF_FILTER_MAX_JOBS; ++i)
    {
		if (m_jobs_status[i].job_id == job_id)
		{
			--m_jobs_status[i].ref_count;
			XDEBUG_TRACE1_2("Job: %s was decremented to ref count of %d",
							MS_JobIDToString(job_id),
							m_jobs_status[i].ref_count);

			MS_ASSERT(m_jobs_status[i].ref_count >= 0);
			break;
		}
    }

    m_p_item_running_jobs->JobUndone(job_id);
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the jobs for this filter
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleJob");

    OUTPUTBUFF_FILTER *p_this = (OUTPUTBUFF_FILTER*)p_user_data;

    XDEBUG_TRACE1_0("");

    bool handle_job = false;
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (p_this->GetJobRefCount(job_id) == 0)
	    {		
			handle_job = true;
	    }
	    else
	    {
			p_this->NotifyJobDone(job_id, MS_STATUS_OK);
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    if (p_this->GetJobRefCount(job_id) == 1)
	    {
			handle_job = true;
	    }
	    else
	    {
			p_this->NotifyJobUndone(job_id);
	    }		
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
	XDEBUG_TRACE1_1("handle_job = %s", (handle_job)?"true":"false");
    if (handle_job)
    {
		switch (job_id)
		{
		case MS_JOB_ID_SET_BUFFER_SIZE:
			p_this->HandleSetBufferSizeJob(job_id, operation);
			break;
		case MS_JOB_ID_FLUSH_BUFFER:
			p_this->HandleFlushBufferJob(job_id, operation);
			break;
		case MS_JOB_ID_SHARE_BUFFER_INFO:
			p_this->HandleShareBufferInfoJob(job_id, operation);
			break;
		case MS_JOB_ID_PREPARE_OUTPUT_DEVICES:
			p_this->HandlePrepareOutputDevicesJob(job_id, operation);
			break;
		case MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS:
			p_this->HandleRegisterForOutputEventsJob(job_id, operation);
			break;
		case MS_JOB_ID_START_OUTPUT:
			p_this->HandleStartOutputJob(job_id, operation);
			break;
		case MS_JOB_ID_CANCEL_READ_NEEDED:
			p_this->HandleCancelReadNeeededJob(job_id, operation);
			XDEBUG_TRACE1_0("HandleCancelReadNeeededJob returned");
			break;
		case MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
		    p_this->HandleCleanBufferJob(job_id, operation);
		    break;
		default:
			p_this->HandleJobInternal(job_id, operation);
			break;
		}
    }
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandlePrepareOutputDevicesJob(
	uint32_t        job_id,
	JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_PREPARE_OUTPUT_DEVICES job.
  This job will open the output(xcode or remux), set its buffer's size and mmap output
  buffer.

  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (do or undo).
  \- p_user_data : Pointer to the filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareOutputDevicesJob");

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_OUTPUT_DEVICES);
    MS_DEVICE_TYPE output_dev_type = IS_TRANSCODER()?E_MS_DEV_TYPE_TRANSCODER:E_MS_DEV_TYPE_DEMUX_OUTPUT;
    
    switch (operation)
    {
    case E_JOB_OPERATION_DO:
        CDISERVER_PrepareOutputDevices(
			output_dev_type,
			m_output_buff_dev_name,
			m_mmaped_output_buffer.buffer_capacity,
			m_mux_dev_name,
			PrepareOutputDevicesCallback,
			this);
        break;
    case E_JOB_OPERATION_UNDO:
        CDISERVER_TerminateOutputDevices(
			output_dev_type,
			m_output_buff_fd,
			m_mmaped_output_buffer.p_buffer,
			m_mmaped_output_buffer.buffer_capacity,
			m_mux_fd,
			TerminateOutputDevicesCallback,
			this);

        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid operation");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::PrepareOutputDevicesCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from CDI server when the preapre output devices
  request is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareOutputDevicesCallback");

    OUTPUTBUFF_FILTER      *p_output = (OUTPUTBUFF_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE1_0("IN");
	MS_ASSERT(E_CDISERVER_NFY_TYPE_OUTPUT_READY==p_data->type);
    p_output->m_output_buff_fd =
		p_data->data.output_ready_data.output_fd;
    p_output->m_mmaped_output_buffer.p_buffer =
		(char*)p_data->data.output_ready_data.output_mmaped_buffer;
    MS_ASSERT(p_output->m_mmaped_output_buffer.p_buffer != 0);
    p_output->m_mux_fd = p_data->data.output_ready_data.mux_fd;

    /* if cdi device preparation failed, p_data->ms_status will hold
       the error status and the prepare_job will fail */
	/*device instance below is not retrieved for transcoder in prepare in fact*/
	p_output->m_outputbuffer_dev_instance = p_data->data.output_ready_data.device_instance;
    p_output->NotifyJobDone(MS_JOB_ID_PREPARE_OUTPUT_DEVICES,
							p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::TerminateOutputDevicesCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server when the record/transcoding devices have
  been terminated.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateOutputDevicesCallback");

    OUTPUTBUFF_FILTER      *p_this = (OUTPUTBUFF_FILTER *)p_data->p_user_data;

	uint32_t job_id = MS_JOB_ID_PREPARE_OUTPUT_DEVICES;
    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_TERMINATED);

    if(p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("terminating record devices failed!!");
    }
    p_this->NotifyJobUndone(job_id);
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleRegisterForOutputEventsJob(
	uint32_t        job_id,
	JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be od).
  \- p_user_data : Pointer to the output filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterForOutputEventsJob");

    MS_ASSERT(job_id == MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS);

    switch (operation)
    {
    case E_JOB_OPERATION_DO:
        DoRegisterForOutputEvents();
        break;
    case E_JOB_OPERATION_UNDO:
        UndoRegisterForOutputEvents();
        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid operation");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::DoRegisterForOutputEvents()
/*!<
  \Description: Initial events registration (for output) job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoRegisterForOutputEvents");

    MS_STATUS ms_status = MS_STATUS_OK;

    if (m_output_buff_fd == -1)
    {
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_1(
		"Registering at the events manager for read events on the output_fd: %d",
		m_output_buff_fd);

    m_should_register_to_output_buff_event = XTRUE;

    /* make initial registration for demux output events */
    /*first we want to check if we are in live to net connection or transcoder [problematic for 1386] we do that by checking the dest quantum size*/
	EVENTMGR::RegisterEventNfyFunc(OutputBufferEventHandler,
									   m_output_buff_fd,
									   MS_PORT_POLLPRI,
									   m_dest_read_timeout,
									   this,
									   &m_output_buff_event_reg_handle);
    
    /*
	  Following registration was ifdef'ed to disable the buffer level
	  printouts every 100msec;
	  To enable it -> define TRANSCODER_PRINTOUTS..
	*/
#ifdef XCODE_PRINTOUTS
    EVENTMGR::RegisterEventNfyFunc(EventManagerTimeoutCallback,
				   -1, /* no fd */
				   0, /* no events */
				   100, /* timeout in msec */
				   this, /* user data */
				   &m_xcode_printouts_timeout_reg_handle);
#endif
    
XDEBUG_EXIT_POINT:
    NotifyJobDone(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS,
				   ms_status);
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::UndoRegisterForOutputEvents()
/*!<
  \Description: Cancel events registration (after output) job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UndoRegisterForOutputEvents");

    /* mark not to re-registaer no matter what the flow later will be */
    m_should_register_to_output_buff_event = XFALSE;
    uint32_t job_id = MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS;
    if(m_is_hit_me == true) 
    {
        XDEBUG_TRACE1_0("m_is_hit_me was set to true , this might be due to a race condition in stop seqence "
                        " on shared connection. settting back to false"); 
        m_is_hit_me = XFALSE; 
    }
#ifdef XCODE_PRINTOUTS
    /* in case we are registered (after run job, always registered) */
    if (m_xcode_printouts_timeout_reg_handle != 0)
    {
        /* unregister printouts timer, to avoid it popping after we closed. */
		EVENTMGR::UnregisterEventNfyFunc(m_xcode_printouts_timeout_reg_handle);
    }
#endif

    /* in case we are registered (after run job and then only while in IDLE state) */
    if (m_output_buff_event_reg_handle != 0)
    {
        /* send the event manager an unregister request */
		EVENTMGR::UnregisterEventNfyFunc(m_output_buff_event_reg_handle);
    }
    else
    {
        /* nothing to do, report job cancelled */
        XDEBUG_TRACE1_0("no need to call EVENTMGR_UnregisterEventNfyFunc");

		NotifyJobUndone(job_id);
    }
}

/*!<
  \Description: Handles the MS_JOB_ID_START_OUTPUT job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be od).
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleStartOutputJob(
	uint32_t        job_id,
	JOB_OPERATION   operation)

{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartOutputJob");

    MS_ASSERT(job_id == MS_JOB_ID_START_OUTPUT);
    MS_DEVICE_TYPE output_dev_type = IS_TRANSCODER()?E_MS_DEV_TYPE_TRANSCODER:E_MS_DEV_TYPE_DEMUX_OUTPUT;
    
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* sanity check - till this stage the dest should have send it read requirements info */
	    MS_ASSERT(m_dest_quantum_size != 0);
	    
	    SetFsmState(E_OUTPUTBUFF_FSM_STATE_IDLE);
	    
	    m_flushing_buffer_to_disk = XFALSE;
	    
	    /* resetting the internal parameters for the transcoder packet counting,
	       so after signal lost/output  reset (which the output is resetting),
	       the counting will start over, and not continue from the last packet read */
	    XI64SetLong(&m_last_whole_packet_read,0,0);
	    m_bytes_wait_release = 0;
	    m_last_offset_into_packet_read = 0;
	    m_bytes_waiting_dwr = 0;
	    
	    CDISERVER_StartOutput(output_dev_type,
							  m_p_item_running_jobs->GetXconnection(),
							  m_output_buff_fd,
							  m_mux_fd,
							  StartOutputDevicesCallback,
							  this);
	    break;
	case E_JOB_OPERATION_UNDO:

	    CDISERVER_StopOutput(output_dev_type,
							 m_p_item_running_jobs->GetXconnection(),
							 m_output_buff_fd,
							 m_mux_fd,
							 StopOutputDevicesCallback,
							 this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    break;
    }
}

/*!<
  \Description: Handles the MS_JOB_ID_CANCEL_READ_NEEDED job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be od).
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleCancelReadNeeededJob(
	uint32_t        job_id,
	JOB_OPERATION   operation)

{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadNeeededJob");
	FSM_DATA fsm_data;
	fsm_data.ms_status = MS_STATUS_OK;
	
    MS_ASSERT(job_id == MS_JOB_ID_CANCEL_READ_NEEDED);
	MS_ASSERT(m_type == E_MS_FILTER_TYPE_TRANSCODER);
	switch 	(operation)
	{
	case E_JOB_OPERATION_UNDO:
		/*have to add an event to the loop for this?*/
		switch (m_fsm_state) /*ugly but really degraded case*/
		{
		case E_OUTPUTBUFF_FSM_STATE_INVALID:
		case E_OUTPUTBUFF_FSM_STATE_LAST:
		case E_OUTPUTBUFF_FSM_STATE_IDLE:
		case E_OUTPUTBUFF_FSM_STATE_ERROR:
		case E_OUTPUTBUFF_FSM_STATE_WAIT_STATUS_AND_EVENTS:
		case E_OUTPUTBUFF_FSM_STATE_WAIT_CHUNK_RELEASED:
			XDEBUG_TRACE1_1("FSM State is %s, doing nothing to cancel RN", OutputBuffFsmStateToString(m_fsm_state));
			break;
			
		case E_OUTPUTBUFF_FSM_STATE_WAIT_DATA_WAS_READ:
			XDEBUG_TRACE1_1("FSM State is %s, issuing cancel RN, move to E_OUTPUTBUFF_FSM_STATE_IDLE", OutputBuffFsmStateToString(m_fsm_state));
			m_p_attached_dest->CancelReadNeeded(this);
			m_bytes_waiting_dwr = 0;
			/*m_bytes_wait_release = 0;*/
			
			SetFsmState(E_OUTPUTBUFF_FSM_STATE_IDLE);
			break;
		} /*switch state*/
		NotifyJobUndone(MS_JOB_ID_CANCEL_READ_NEEDED); /*maybe move to DWR?*/
		break;
	case E_JOB_OPERATION_DO:
		NotifyJobDone(MS_JOB_ID_CANCEL_READ_NEEDED, MS_STATUS_OK);
		break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
		MS_ASSERT_ZERO("Wrong operation");
		break;
	}/* switch operation*/
		
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::StartOutputDevicesCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the start output request
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartOutputDevicesCallback");

    OUTPUTBUFF_FILTER      *p_output = (OUTPUTBUFF_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_STARTED);

    if (p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to start output");
    }

    p_output->NotifyJobDone(MS_JOB_ID_START_OUTPUT,
							p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::StopOutputDevicesCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the start output request
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopOutputDevicesCallback");

    OUTPUTBUFF_FILTER      *p_output = (OUTPUTBUFF_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE1_0("IN");

	p_output->StopOutputDevicesCallbackHandler(p_data);
}



/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::NotifyError(_in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyError");

    if (m_error_nfy_cb!= NULL)
    {
		XDEBUG_WARN1_0("OutputBuffer calling the error cb");
		m_error_nfy_cb(m_p_error_user_data, ms_status);
    }
    else
    {
		XDEBUG_TRACE1_0("There is an error in output buffer, but nobudy is register to call back");
    }
}

/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::GracefulHalt(_in_ void                   *p_user_data,
				     _in_ GRACEFUL_HALT_CALLBACK callback)
{
    FSM_DATA  fsm_data;
    fsm_data.u.graceful_halt_data.user_data = p_user_data;
    fsm_data.u.graceful_halt_data.callback = callback;
    Fsm(E_FSM_EVENT_OB_GRACEFUL_HALT, &fsm_data);
}


/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::HandleGracefulHalt(const GRACEFUL_HALT_DATA *p_graceful_halt_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGracefulHalt");
    XDEBUG_TRACE2_0("in");
    m_during_graceful_halt = true;
    m_graceful_halt_callback = p_graceful_halt_data->callback;
    m_graceful_halt_caller = p_graceful_halt_data->user_data;
    
    m_should_register_to_output_buff_event = XFALSE;
    if(m_is_hit_me == true) 
    {
        XDEBUG_TRACE1_0("m_is_hit_me was set to true , this might be due to a race condition "
			"in stop seqence on shared connection. settting back to false"); 
        m_is_hit_me = XFALSE; 
    }
#ifdef XCODE_PRINTOUTS
    /* in case we are registered (after run job, always registered) */
    if (m_xcode_printouts_timeout_reg_handle != 0)
    {
        /* unregister printouts timer, to avoid it popping after we closed. */
	/* Note: the callback of the unregister call is being ignored. */
	EVENTMGR::UnregisterEventNfyFunc(m_xcode_printouts_timeout_reg_handle);
    }
#endif
    FinalizeGracefulHalt();
}
/*---------------------------------------------------------------------------*/
void OUTPUTBUFF_FILTER::FinalizeGracefulHalt()
{
    XDEBUG_DEFINE_FUNC_INFO("FinalizeGracefulHalt");
    bool should_callback = true;
    XDEBUG_TRACE2_0("in");
    /* The caller of GracefulHalt will be called back only if all the following conditions are true: 
       a. Not registered to events. 
       b. In IDLE/ERROR state. 
    */


    /* in case we are registered (after run job and then only while in IDLE state) */
    if (m_output_buff_event_reg_handle != 0)
    {
	should_callback = false;
        /* send the event manager an unregister request */
	EVENTMGR::UnregisterEventNfyFunc(m_output_buff_event_reg_handle);
    }
    if ((m_fsm_state != E_OUTPUTBUFF_FSM_STATE_IDLE) && 
	(m_fsm_state != E_OUTPUTBUFF_FSM_STATE_ERROR))
    {
	should_callback = false;
    }

    if (should_callback)
    {
	m_during_graceful_halt = false;
	m_graceful_halt_callback(m_graceful_halt_caller);
    }
    
}

void OUTPUTBUFF_FILTER::HandleCleanBufferJob(uint32_t        job_id,
                                             JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be undo).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCleanBufferJob");

    FSM_DATA fsm_data;

    MS_ASSERT(job_id == MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER);

    switch (operation)

    {
        case E_JOB_OPERATION_DO:
            /*
               @hack this job should be undo job only,
               but due to reference counting mechanisem a job which is undo only won't be performed
               as the undo operation will update the ref_count from 0 to -1 and this change doesn't trigger doing the job
               (only update from 1 to 0 triger actually doing it).
               In order to overcome this we changed the job to do & undo until the reference counting mechanisem will support undo only jobs.
            */
            XDEBUG_TRACE1_0("doing Clean Buffer job, notify done");
            NotifyJobDone(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
                          MS_STATUS_OK);
            break;
        case E_JOB_OPERATION_UNDO:
            /* flag that we are flushing the buffer.
               This flag is necessary in order not to duplicate many states in the FSM */
            m_cleaning_buffer = XTRUE;
            /* fire clean buffer event
               the only difference between this event and the flush data to disk event is that here we'll discard the data rather then push it to the destination filter (needed in case we just wasnt to clean the demux output buffer) */
            fsm_data.ms_status = MS_STATUS_OK;
            Fsm(E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
                &fsm_data);

            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid operation");
            break;
    }
}

void OUTPUTBUFF_FILTER::CleanBufferCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the clean buffer request
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
     XDEBUG_DEFINE_FUNC_INFO_STATIC("CleanBufferCallback");

     OUTPUTBUFF_FILTER *p_this = (OUTPUTBUFF_FILTER *)p_data->p_user_data;

     XDEBUG_TRACE3_0("IN");

     MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_BUFFER_CLEANED);

     if (p_data->ms_status != MS_STATUS_OK)
     {
          MS_ASSERT_ZERO("failed to clean output buffer");
     }

     p_this->m_cleaning_buffer = XFALSE;
     p_this->NotifyJobUndone(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER);
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *OUTPUTBUFF_FILTER::OutputBuffFsmEventToString(
	_in_ FSM_EVENT_OB fsm_event)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OutputBuffFsmEventToString");

    switch (fsm_event)
    {
	case E_FSM_EVENT_OB_INVALID:
	    return "E_FSM_EVENT_OB_INVALID";
	case E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT:
	    return "E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT";
	case E_FSM_EVENT_OB_DATA_DISCARDED:
	    return "E_FSM_EVENT_OB_DATA_DISCARDED";
	case E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED:
	    return "E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED";
	case E_FSM_EVENT_OB_DATA_WAS_READ:
	    return "E_FSM_EVENT_OB_DATA_WAS_READ";
	case E_FSM_EVENT_OB_CHUNK_RELEASED:
	    return "E_FSM_EVENT_OB_CHUNK_RELEASED";
	case E_FSM_EVENT_OB_FLUSH_BUFFER:
	    return "E_FSM_EVENT_OB_FLUSH_BUFFER";
	case E_FSM_EVENT_OB_HIT_ME:
	    return "E_FSM_EVENT_OB_HIT_ME";
	case E_FSM_EVENT_OB_GRACEFUL_HALT:
	    return "E_FSM_EVENT_OB_GRACEFUL_HALT";
	case E_FSM_EVENT_OB_LAST:
	    return "E_FSM_EVENT_OB_LAST";
	case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
	    return "E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER";
    }
    
    MS_ASSERT_ZERO("Invalid FSM_EVENT to print");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *OUTPUTBUFF_FILTER::OutputBuffFsmStateToString(
	_in_ OUTPUTBUFF_FSM_STATE outputbuffer_fsm_state)
/*!<
  \Description: translate state enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OutputBuffFsmStateToString");

    switch (outputbuffer_fsm_state)
    {
    case E_OUTPUTBUFF_FSM_STATE_INVALID:
        return "E_OUTPUTBUFF_FSM_STATE_INVALID";
    case E_OUTPUTBUFF_FSM_STATE_IDLE:
        return "E_OUTPUTBUFF_FSM_STATE_IDLE";
    case E_OUTPUTBUFF_FSM_STATE_WAIT_STATUS_AND_EVENTS:
        return "E_OUTPUTBUFF_FSM_STATE_WAIT_STATUS_AND_EVENTS";
    case E_OUTPUTBUFF_FSM_STATE_WAIT_DATA_WAS_READ:
        return "E_OUTPUTBUFF_FSM_STATE_WAIT_DATA_WAS_READ";
    case E_OUTPUTBUFF_FSM_STATE_WAIT_CHUNK_RELEASED:
        return "E_OUTPUTBUFF_FSM_STATE_WAIT_CHUNK_RELEASED";
    case E_OUTPUTBUFF_FSM_STATE_ERROR:
        return "E_OUTPUTBUFF_FSM_STATE_ERROR";
    case E_OUTPUTBUFF_FSM_STATE_LAST:
        return "E_OUTPUTBUFF_FSM_STATE_LAST";

    }

    MS_ASSERT_ZERO("Invalid OUTPUTBUFF_FSM_STATE to print");
    return "Illegal OUTPUTBUFF_FSM_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
