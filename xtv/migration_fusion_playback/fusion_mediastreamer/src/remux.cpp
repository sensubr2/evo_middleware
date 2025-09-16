/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This filter implements SrcPush interface.
  The remux shall query it's destination for it's quantum size. This size
  shall be taken into account when sizing the remux buffer. The buffer size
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
#include "remux.hpp"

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
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_REMUX_FILE_ID, "REMUX");

/*****************************************************************************\
  \Constants
\*****************************************************************************/
MS_DEVICE_TYPE output_dev_type = E_MS_DEV_TYPE_DEMUX_OUTPUT;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XLONG 	REMUX_FILTER::MaxDemuxOutputBufferSize130;
XLONG 	REMUX_FILTER::MaxDemuxOutputBufferSize188;
XLONG 	REMUX_FILTER::WriteThresholdPercentage;
XULONG           REMUX_FILTER::InitialBurstTimeoutFactor;
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<< Remux interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS REMUX_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("REMUX_Init");

    MS_STATUS ms_status;

    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_BUFFER_SIZE,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_OUTPUT_DEVICES,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_OUTPUT_DEVICES,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_FLUSH_BUFFER,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_OUTPUT,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SHARE_BUFFER_INFO,
            E_MS_FILTER_TYPE_REMUX,
            HandleJob);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void REMUX_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS REMUX_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
void REMUX_FILTER::SetItemRunningJobs(_in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SetItemRunningJobs");
    
    XDEBUG_TRACE1_1("Item with xcon=%d, is now about to start doing/undoing jobs", 
		    p_item->GetXconnection());
    
    m_p_item_running_jobs = p_item;
}
/*===========================================================================*/
    void REMUX_FILTER::GetDeviceParams(_out_ char 	 **p_demux_output_name,
				       _out_ char      **p_p_address, 
				       _out_ uint32_t   *p_size,
				       _out_ DeviceInstance *p_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO("GetBufferParams");
    
    *p_demux_output_name = m_demux_output_dev_name;
    *p_p_address = m_remux_mmaped_buffer.p_buffer;
    *p_size = m_remux_mmaped_buffer.buffer_capacity;
    *p_device_instance = m_remux_dev_instance;
    XDEBUG_TRACE1_4("In remux, demux_output_name = %s," 
		    "buffer_address %x, buffer_size = %d, "
                    "device_instance %x",
		    m_demux_output_dev_name,
		    m_remux_mmaped_buffer.p_buffer,
		    m_remux_mmaped_buffer.buffer_capacity,
		    m_remux_dev_instance);

}

/*===========================================================================*/
void REMUX_FILTER::RegisterErrorNfyCb(_in_ void          *p_user_data,
				      _in_ ERROR_NFY_CB 	 error_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterErrorNfyCb");
    
    XDEBUG_TRACE1_0("Register new error nfy cb");
    
    m_p_error_user_data = p_user_data;
    m_error_nfy_cb = error_cb;
}

/*===========================================================================*/
/* Note: Constructor assumes we use custom "new" function that clears memory */
REMUX_FILTER::REMUX_FILTER(_in_ ITEM            *p_item) :
    MS_FILTER(p_item), MS_SRC_PUSH()
{
    uint32_t index;

    /* init super classes */
    m_type = E_MS_FILTER_TYPE_REMUX;
    m_num_items = 0;

    /* set the initial item */
    m_p_item_running_jobs = NULL;

    /* setting hard coded value for packet size */
    m_packet_size = MPEG_PACKET_SIZE; 

    /* initialize CDI devices fds */
    m_demux_output_fd = -1;
    m_remux_fd = -1;

    /* initialize event manager registration handle to invalid value */
    m_demux_output_event_reg_handle = 0;
#ifdef REMUX_PRINTOUTS
    m_remux_printouts_timeout_reg_handle = 0;
#endif
    m_should_register_to_demux_output_event = XFALSE;

    m_flushing_buffer_to_disk = XFALSE;
    m_cleaning_buffer 	      = XFALSE;
    m_push_threshold 	      = 0;
    m_p_attached_dest 	      = (MS_DEST_PUSH*)XNULL;
    m_p_attached_src 	      = (MS_FILTER*)XNULL;
    m_fsm_state 	      = E_REMUX_FSM_STATE_IDLE;
    m_is_hit_me 	      = XFALSE;
    m_dest_quantum_size       = 0;	/* AKATZ, is it enough to set it here? */

    /* reset the jobs status to mark that no jobs were done */
    for (index=0; index < REMUX_FILTER_MAX_JOBS ; ++index)
    {
	m_jobs_status[index].job_id = MS_JOB_ID_INVALID;
	m_jobs_status[index].ref_count = 0;
    }

    m_remux_dev_instance = DEVICE_INSTANCE_INVALID;
    
    m_remux_mmaped_buffer.buffer_capacity = 0;
    m_remux_mmaped_buffer.p_buffer = NULL;
    m_bytes_wait_release = 0;
    m_last_offset_into_packet_read = 0;
    
    
    m_error_nfy_cb = NULL;
    m_dest_read_timeout = 0;
    m_bytes_waiting_dwr = 0;
    m_p_error_user_data = NULL;

}

/*===========================================================================*/
REMUX_FILTER::~REMUX_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("REMUX_Destruct");

    /* in this filter all CDI/FS calls are visible in FSM,
       so we can verify we have no pending calls */
    MS_ASSERT((m_fsm_state == E_REMUX_FSM_STATE_IDLE) ||
	      (m_fsm_state == E_REMUX_FSM_STATE_ERROR));
}

/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::AttachFilter(_in_ ITEM                  *p_item,
        _in_ ATTACH_FILTER_TYPE    type,
        _in_ void                  *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER           *p_other_filter;
    MS_DEST_PUSH        *p_other_dest_push;

    switch(type)
    {
    case E_ATTACH_DEST_FILTER:
        XDEBUG_TRACE1_0("Remux: attaching dest filter\n");
        p_other_filter = (MS_FILTER*)p_other;
        p_other_filter->AttachFilter(
                p_item,
                E_ATTACH_SOURCE_PUSH,
                (MS_SRC_PUSH*)this);
        XDEBUG_TRACE1_0("Remux: done attaching dest filter\n");
        break;

    case E_ATTACH_DEST_PUSH:
        p_other_dest_push = (MS_DEST_PUSH*)p_other;
        p_other_dest_push->AttachSource(
                p_item,
                this);
        break;

    case E_ATTACH_SOURCE_FILTER:
	XDEBUG_TRACE1_1("attaching filter in address %p as src to remux filter",p_other);
	m_p_attached_src = (MS_FILTER*)p_other;
	break;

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
void REMUX_FILTER::DetachFilter(_in_ ITEM                  *p_item,
        _in_ ATTACH_FILTER_TYPE    type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch(type)
    {
    case E_ATTACH_DEST_FILTER:
        DetachDest(p_item);
        break;

    case E_ATTACH_SOURCE_FILTER:
	m_p_attached_src = (MS_FILTER*)XNULL;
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
MS_FILTER *REMUX_FILTER::GetSource(_in_ ITEM         *p_item)
{
    return (MS_FILTER *)m_p_attached_src;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *REMUX_FILTER::GetDest(_in_ ITEM         *p_item)
{
    return m_p_attached_dest->DestPushCast2Filter();
}

/*<<<<<<<<<<<<<<<<<<<< src push interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::AttachDest(_in_ ITEM            	*p_item,
        _in_ MS_DEST_PUSH   *p_dest)
{
    m_p_attached_dest = p_dest;
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::DetachDest(_in_ ITEM           *p_item)
{
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *REMUX_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::Command(_in_ MS_DEST_PUSH     	*p_caller,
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
	    m_dest_quantum_size = 
		MSUTILS::Lcm(p_command->data.read_requirements_info.quantum_size_bytes, 
			     m_packet_size);

	    m_dest_read_timeout = p_command->data.read_requirements_info.read_timeout;
	    XDEBUG_TRACE1_3("got read_requirements_info from dest : "
			    "quantum_size_bytes = %d (after lcm with m_packet_size(%d))"
			    "dest_read_timeout = %d", 
			    m_dest_quantum_size,
			    m_packet_size,
			    m_dest_read_timeout);

	    if ((current_read_timeout != m_dest_read_timeout) &&
		(m_demux_output_event_reg_handle != 0) )
	    {
		MS_ASSERT(m_fsm_state == E_REMUX_FSM_STATE_IDLE);
		XDEBUG_TRACE1_2("need to unregister from timeout %d, and re-register with timer %d",
				current_read_timeout,
				m_dest_read_timeout);

		if (m_should_register_to_demux_output_event)
		{
		    XDEBUG_TRACE1_0("cancel the registeration");
		    EVENTMGR::UnregisterEventNfyFunc(m_demux_output_event_reg_handle);
		}
		
	    }


	    break;
	    
	    /*TBD: until CDI implementation of remux reset,do nothing*/
	case E_SRC_CMD_REMUX_RESET:
	    XDEBUG_TRACE1_0("remux: got E_SRC_CMD_REMUX_RESET");
	    /* in fusion iteam fatal error will cause for remux reset,in evolution do nothing */
	    NotifyError(MS_STATUS_REMUX_RESET);
	    break;
	    
	case E_SRC_CMD_HIT_ME:
	    Fsm(E_FSM_EVENT_HIT_ME,
                &fsm_data);
	    break;
	    
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    XDEBUG_ERR1_1("Invalid command in Remux %d", p_command->tag);
	    MS_ASSERT_ZERO("Invalid command in Remux");
	    break;
	default:
	    XDEBUG_TRACE1_1("ignoring command (%d)." , p_command->tag);
	    break;
    }
    return;
    
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::QueryProp(_in_     MS_DEST_PUSH      *p_caller,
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
		m_remux_mmaped_buffer.buffer_capacity;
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
	    MS_ASSERT_ZERO("Invalid query in Remux");
	    break; 
	    
    case E_SRC_PUSH_QUERY_TAG_INVALID:
    case E_SRC_PUSH_QUERY_TAG_LAST:
        /*
         * Invalid query
         */
        MS_ASSERT_ZERO("Invalid query in Remux");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::SetThreshold(_in_ MS_DEST_PUSH    *p_caller,
        _in_ XULONG          size)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushSetThreshold");

    /* make sure push threshold is only set once.
       If given size is zero, unset the previous threshold */
    if ((m_push_threshold > 0) && (size != 0))
    {
        MS_ASSERT_ZERO("Remux threshold is already set");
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
void REMUX_FILTER::DataWasRead(
        _in_ MS_DEST_PUSH                         	*p_caller,
        _in_ MS_STATUS                               ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO    	*p_info)
{
    FSM_DATA           fsm_data;

    fsm_data.ms_status = ms_status;
    fsm_data.u.p_data_was_read_info = p_info;

    Fsm(E_FSM_EVENT_DATA_WAS_READ, &fsm_data);
}

/*<<<<<<<<<<<<<<<<<<<<<<<<< Remux FSM implementation >>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::SetFsmState(_in_ REMUX_FSM_STATE    new_state)
/*!<
  \Description: Changes state of Remux FSM
  \Parameters:
  \- new_state: the state to switch to
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");

    XDEBUG_TRACE1_2(
            "Changing Remux FSM state: "
            "from old state = %s to new state = %s",
            RemuxFsmStateToString(m_fsm_state),
            RemuxFsmStateToString(new_state));

    m_fsm_state = new_state;
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::Fsm(_in_ FSM_EVENT       event,
        _in_ FSM_DATA        *p_data)
/*!<
  \Description: Final state machine of Remux filter
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE2_2("Remux %#x in FSM state = %s",
            this,
            RemuxFsmStateToString(m_fsm_state));

    /* sanity checks */
    MS_ASSERT((m_fsm_state > E_REMUX_FSM_STATE_INVALID) &&
            (m_fsm_state < E_REMUX_FSM_STATE_LAST));

    MS_ASSERT((event > E_FSM_EVENT_INVALID) &&
            (event < E_FSM_EVENT_LAST));

    switch (m_fsm_state)
    {
    case E_REMUX_FSM_STATE_INVALID:
    case E_REMUX_FSM_STATE_LAST:
        break;

    case E_REMUX_FSM_STATE_IDLE:
        FsmIdleState(event,
                p_data);
        break;

    case E_REMUX_FSM_STATE_WAIT_STATUS_AND_EVENTS:
        FsmWaitStatusAndEventsState(event,
                p_data);
        break;

    case E_REMUX_FSM_STATE_WAIT_DATA_WAS_READ:
        FsmWaitDataWasReadState(event,
                p_data);
        break;

    case E_REMUX_FSM_STATE_WAIT_CHUNK_RELEASED:
        FsmWaitChunkReleasedState(event,
                p_data);
        break;

    case E_REMUX_FSM_STATE_ERROR:
        FsmErrorState(event,
                p_data);
        break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::FsmIdleState(_in_ FSM_EVENT       event,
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

    XDEBUG_TRACE3_1("Remux FSM event = %s",
            RemuxFsmEventToString(event));

    switch(event)
    {
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_DATA_DISCARDED:
	case E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_CHUNK_RELEASED:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmIdleState");
	    break;
	
	case E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT:
	case E_FSM_EVENT_FLUSH_BUFFER_TO_DISK:

	    
	    SetFsmState(E_REMUX_FSM_STATE_WAIT_STATUS_AND_EVENTS);

	    CDISERVER_GetDemuxOutputStatus(m_demux_output_fd,
					   CDIServerCallback,
					   this);
	    break;

	case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
	    /* going to cdi server to clean all of the data from the demux output buffer 
	       staying in idle state (remux and pumping should be stopped already when this event happen so we're no expecting more streaming activities)*/
	    CDISERVER_CleanDemuxOutputBuffer(
		m_demux_output_fd,
		CDIServerCallback,
		this);	    
	    break;
	    
	case E_FSM_EVENT_HIT_ME:
	    m_is_hit_me = XTRUE;
	    /* send the event manager an unregister request in order
	       to prevent time out/tresh hold to come up in other state */
	    if(m_demux_output_event_reg_handle != 0)
	    {
		EVENTMGR::UnregisterEventNfyFunc(m_demux_output_event_reg_handle);
	    }
	    
	    SetFsmState(E_REMUX_FSM_STATE_WAIT_STATUS_AND_EVENTS);
	    
	    CDISERVER_GetDemuxOutputStatus(m_demux_output_fd,
					   CDIServerCallback,
					   this);
	    break;
	    
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::FsmWaitStatusAndEventsState(_in_ FSM_EVENT       event,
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

    XDEBUG_TRACE3_1("Remux FSM event = %s",
            RemuxFsmEventToString(event));

    switch(event)
    {
    case E_FSM_EVENT_INVALID:
    case E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT:
    case E_FSM_EVENT_DATA_WAS_READ:
    case E_FSM_EVENT_CHUNK_RELEASED:
    case E_FSM_EVENT_LAST:
        MS_ASSERT_ZERO("Invalid event in FsmWaitStatusAndEventsState");
        break;

	case E_FSM_EVENT_HIT_ME:
	    m_is_hit_me = XTRUE;	
        break;
    case E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED:

        /* verify that the CDI calls were successful */
        if (p_data->ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("Error in 'Get Status and Events'!");

            ReportErrorAndGoToErrorState(p_data->ms_status);
        }
        else
        {
            /* we are during cancel job, remux is not running: we have to
		   empty demux output buffer if necessary, and afterwards we can
		   declare cancel job (flush buffer to disk) was done */
            if(m_flushing_buffer_to_disk == XTRUE)
            {
                XDEBUG_TRACE1_1("remux is stopped, fd = %d", m_remux_fd);

                FlushBufferAndCancelJob (p_data->u.p_next_chunk_data);
            }
            /* Regular flow: we got this message due to
		   POLLPRI event from the device, i.e. threshold crossed.
		   (if we are not flushing the buffer, it means we didn't get
		   that Cancel Job, and the remux is still running) */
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

    case E_FSM_EVENT_DATA_DISCARDED:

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
	
	case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
	    
	    MS_ASSERT_ZERO("We're not expecting any streaming activity when the CLEAN_DEMUX_OUTPUT_LAST_BUFFER is executed");
	    m_cleaning_buffer = XFALSE;
	    NotifyJobUndone(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER);    	    
	    break;

	case E_FSM_EVENT_FLUSH_BUFFER_TO_DISK:
	    /* ignore this now, we will refer to the flag (set to true already)
	       when we receive demux output buffer status */
	    break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::FsmWaitDataWasReadState(_in_ FSM_EVENT       event,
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
    
    XDEBUG_TRACE3_1("Remux FSM event = %s",
		    RemuxFsmEventToString(event));

    switch(event)
    {
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT:
	case E_FSM_EVENT_DATA_DISCARDED:
	case E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED:
	case E_FSM_EVENT_CHUNK_RELEASED:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitDataWasReadState");
	    break;	    
	    
	case E_FSM_EVENT_DATA_WAS_READ:	
	    /* verify that the info of the "data_was_read" is valid */
	    if (p_data->ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Error in 'Data Was Read'!");
		
		ReportErrorAndGoToErrorState(p_data->ms_status);
	    }
	    else
	    {
		SetFsmState(E_REMUX_FSM_STATE_WAIT_CHUNK_RELEASED);
		
		ReleaseChunk(p_data->u.p_data_was_read_info);
	    }	    
	    break;
	    
	case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
	    MS_ASSERT_ZERO("We're not expecting any streaming activity when the CLEAN_DEMUX_OUTPUT_LAST_BUFFER is executed");
	    m_cleaning_buffer = XFALSE;
	    NotifyJobUndone(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER);    
	    break;
	    
	case E_FSM_EVENT_FLUSH_BUFFER_TO_DISK:

	    /* ignore this now, we will refer to the flag (set to true already)
	       when we receive the chunk released event */
	    break;
	case E_FSM_EVENT_HIT_ME:
	    /*ignore this now, read neaded already sent*/
        break;
	
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::FsmWaitChunkReleasedState(_in_ FSM_EVENT       event,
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

    XDEBUG_TRACE3_1("Remux FSM event = %s",
            RemuxFsmEventToString(event));

    switch(event)
    {
    case E_FSM_EVENT_INVALID:
    case E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT:
    case E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED:
    case E_FSM_EVENT_DATA_WAS_READ:
    case E_FSM_EVENT_LAST:
        MS_ASSERT_ZERO("Invalid event in FsmWaitChunkReleasedState");
        break;

    case E_FSM_EVENT_HIT_ME:
        m_is_hit_me = XTRUE;
        break;

    case E_FSM_EVENT_CHUNK_RELEASED:

        /* verify that the CDI calls were successful */
        if (p_data->ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("Error in 'Chunk Released'!");

            ReportErrorAndGoToErrorState(p_data->ms_status);
        }
        else
        {

            /* We are in cancel job of flushing the buffer to disk
		   (after the remux was stopped).
		   We have to empty demux output buffer if necessary */
            if(m_flushing_buffer_to_disk == XTRUE)
            {
                XDEBUG_TRACE1_1("remux is stopped, fd = %d", m_remux_fd);
		
                FlushBufferAndCancelJob (p_data->u.p_next_chunk_data);
            }	    
            /* Remux running: go back to waiting for POLLPRI events,
		   unless the buffer meanwhile filled above threshold */
            else
            {
                CheckEnoughDataAndIssueReadNeeded(
                        p_data->u.p_next_chunk_data,
                        m_push_threshold);
            }
        }
        break;

    case E_FSM_EVENT_DATA_DISCARDED:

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

	case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
	    
	    MS_ASSERT_ZERO("We're not expecting any streaming activity when the CLEAN_DEMUX_OUTPUT_LAST_BUFFER is executed");
	    m_cleaning_buffer = XFALSE;
	    NotifyJobUndone(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER);    
	    break;

	case E_FSM_EVENT_FLUSH_BUFFER_TO_DISK:
	    /* ignore this now, we will refer to the flag (set to true already)
	       when we receive the chunk released event */
        break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::FsmErrorState(_in_ FSM_EVENT       event,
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

    XDEBUG_TRACE3_1("Remux FSM event = %s",
            RemuxFsmEventToString(event));

    switch(event)
    {
    case E_FSM_EVENT_INVALID:
    case E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT:
    case E_FSM_EVENT_DATA_DISCARDED:
    case E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED:
    case E_FSM_EVENT_DATA_WAS_READ:
    case E_FSM_EVENT_CHUNK_RELEASED:
    case E_FSM_EVENT_HIT_ME:
    case E_FSM_EVENT_LAST:
        MS_ASSERT_ZERO("Invalid event in FsmErrorState");
        break;

	case E_FSM_EVENT_FLUSH_BUFFER_TO_DISK:
#if 0 /* KTAL - problematic fix ? */
        /*
	       although we are in error state,
	       we can try to flush the rest of the data in the demux output
	       buffer.
	       Once we finish writing everything, the filter will notify that
	       the FLUSH_BUFFER_TO_DISK job is undone because of the
	       flushing_buffer_to_disk flag
         */
        SetFsmState(E_REMUX_FSM_STATE_WAIT_STATUS_AND_EVENTS);

        CDISERVER_GetDemuxOutputStatus(m_demux_output_fd,
                CDIServerCallback,
                this);
#endif /* 0 */

        /* we are left at error state, who cares. */
	NotifyJobUndone(MS_JOB_ID_FLUSH_BUFFER);
	
        break;
	
	case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
	    /* going to cdi server to clean all of the data from the demux output buffer.
	       cleanining the buffer is needed normally in order to leave an empty buffer for the next media connection.
	       so there should not be problem to perform it in err state also.
	       staying in Err state! */
	    CDISERVER_CleanDemuxOutputBuffer(
		m_demux_output_fd,
		CDIServerCallback,
		this);	    		
		
	    break;
	    

    }/* switch */
}

/*<<<<<<<<<<<<<<<<<<<< private functions implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
MS_STATUS REMUX_FILTER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager and perform
  sanity checks
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* load MaxDemuxOutputBufferSize130 */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxDemuxOutputBufferSize130",
					       &MaxDemuxOutputBufferSize130);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    /* load MaxDemuxOutputBufferSize188 */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxDemuxOutputBufferSize188",
					       &MaxDemuxOutputBufferSize188);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    /* load WriteThresholdPercentage */
    ms_status = CONFIG_MGR_GetValueSignedInt32("WriteThresholdPercentage",
					       &WriteThresholdPercentage);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load InitialBurstTimeoutFactor */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("InitialBurstTimeoutFactor",
						 &InitialBurstTimeoutFactor);
    XDEBUG_TRACE1_1("InitialBurstTimeoutFactor=%u",InitialBurstTimeoutFactor);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE3_0("Remux initiated");

    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::ReportErrorAndGoToErrorState(_in_ MS_STATUS        error_stat)
/*!<
  \Description: Call ITEM_FatalError and goto error state (unless in end state)
  \Parameters:
  \- error_stat: error status to report to item.
  \Temporal Properties: Synchronous, Short
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    DEST_CMD cmd;

    SetFsmState(E_REMUX_FSM_STATE_ERROR);

    if(m_flushing_buffer_to_disk == XTRUE)
    {
        /* We got here due to DATA_DISCARDED,
	   or due to error in  DEMUX_OUTPUT_STATUS_ARRIVED,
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

    /* send error notification command to source filter, as remux won't issue additional RN */
    cmd.tag = E_DEST_CMD_ERROR_NOTIFICATION;
    cmd.data.error_notification_data.ms_status = error_stat;
    m_p_attached_dest->Command(this, &cmd);
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::IssueReadNeeded(
        _in_ const NEXT_CHUNK_DATA    *p_next_chunk_data)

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
	m_remux_mmaped_buffer.p_buffer +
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
                m_remux_mmaped_buffer.p_buffer;
	    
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

	    read_needed_info.header.p_src = m_remux_mmaped_buffer.p_buffer + offset;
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

    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.first_packet_time_stamp,
            &ms_minus_one64);

    read_needed_info.header.offset_into_first_packet =
            m_last_offset_into_packet_read;

    read_needed_info.header.packet_bytes_data =
            read_needed_info.header.num_bytes + read_needed_info.header.num_bytes_aux;

    /* marking packet time stamp as not supported */
    XI64Set(&read_needed_info.header.last_packet_time_stamp,
            &ms_minus_one64);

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

	if(XTRUE == p_next_chunk_data->is_threshold_crossed)
	{
		read_needed_info.should_consume_all_data = XTRUE;
	}
	else
	{
		read_needed_info.should_consume_all_data = XFALSE;
	}
	
    XDEBUG_TRACE2_6("Remux issued read needed request: num_bytes = %u, "
		    "p_src = %p, num_bytes_aux = %u, p_src_aux = %p"
		    "1st packet = (%ld, %lu)",
		    read_needed_info.header.num_bytes,
		    read_needed_info.header.p_src,
		    read_needed_info.header.num_bytes_aux,
		    read_needed_info.header.p_src_aux,
		MSUTILS::XI64Hi(&read_needed_info.header.first_packet_number),
	    MSUTILS::XI64Low(&read_needed_info.header.first_packet_number));
		    

    XDEBUG_TRACE1_2("remux issued read needed request: %s, while m_bytes_waiting_dwr = %d",
		    MSUTILS::HeaderPointersToString(&read_needed_info.header),
		    m_bytes_waiting_dwr);
    /* issue read needed request to dest */
    m_p_attached_dest->ReadNeeded(this,
				  &read_needed_info);
}
/*---------------------------------------------------------------------------*/
void REMUX_FILTER::ReleaseChunk(
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO    *p_data_was_read_info)
/*!<
  \Description: Performs the ReleaseChunk after the
  E_FSM_EVENT_DATA_WAS_READ event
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
    CDISERVER_DemuxOutputReleaseChunk(m_demux_output_fd,
				      bytes_to_release,
				      CDIServerCallback,
				      this);
    
#ifdef REMUX_PRINTOUTS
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
void REMUX_FILTER::HandleDemuxOutputStatusAndEvents(
        _in_ MS_STATUS                           cdi_status,
        _in_ int                                 events,
        _in_ NEXT_CHUNK_DATA           *p_next_chunk)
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
    XDEBUG_DEFINE_FUNC_INFO("HandleDemuxOutputStatusAndEvents");

    FSM_DATA                       fsm_data;
#ifdef REMUX_PRINTOUTS
    unsigned int                   current_data_discarded_time;
#endif

    XDEBUG_TRACE3_2("events %d %s", events,
            (events & DEMUX_EVENT_DATA_DISCARDED) ?
                    "DEMUX_EVENT_DATA_DISCARDED" :
                    ((events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED) ?
                            "DEMUX_EVENT_HIGH_THRESHOLD_CROSSED" :
                            "NO DEMUX EVENT"));


    /* We do not validate that one of the demux output events is on,
       as we also receive this callback after closing the remux,
       when we do not expect events bits to be on. */
	
	fsm_data.ms_status = cdi_status;

    XDEBUG_TRACE3_4("-MS_DEMUX_BUFFER- demux output buffer data:"
            " status %d offset %d, len %d, aux %d",
            cdi_status,
            p_next_chunk->offset,
            p_next_chunk->length,
            p_next_chunk->length_aux);


    /* if demux output buffer overflow, fire data discarded event */
    if ((cdi_status == MS_STATUS_OK) &&
            ((unsigned)events & DEMUX_EVENT_DATA_DISCARDED))
    {
#ifdef REMUX_PRINTOUTS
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
		fsm_data.u.p_next_chunk_data = p_next_chunk;

        XDEBUG_ERR1_1("-MS_DEMUX_BUFFER- Remux filter %p: Overflow detected "
                "data has been discarded!!!", this);
        MS_PRINT(("-MS_DEMUX_BUFFER- Remux filter %p: Overflow detected "
                "data has been discarded!!!\n", this));

        Fsm(E_FSM_EVENT_DATA_DISCARDED,
                &fsm_data);
    }

    /* if no error, fire status arrived (used to be threshold crossed) event */
    else
    {
        /* if high threshold has been crossed, print a warning */
        if ((unsigned)events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED)
        {
	    	p_next_chunk->is_threshold_crossed = XTRUE;

			XDEBUG_WARN1_2("-MS_DEMUX_BUFFER- demux output buffer high "
                    "threshold %lu, has been crossed! The buffer size "
                    "is %lu, beware it is nearing overflow...",
                    m_push_threshold,
                    m_remux_mmaped_buffer.buffer_capacity);
        }
			
		fsm_data.u.p_next_chunk_data = p_next_chunk;

        XDEBUG_TRACE3_0("firing FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED");

        Fsm(E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED,
                &fsm_data);
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleChunkReleased(
        _in_ MS_STATUS                           cdi_status,
        _in_ int                                 events,
        _in_ NEXT_CHUNK_DATA           *p_next_chunk_data)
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
#ifdef REMUX_PRINTOUTS
    unsigned int                   current_data_discarded_time;
#endif

    XDEBUG_TRACE3_2("events %d %s", events,
            (events & DEMUX_EVENT_DATA_DISCARDED) ?
                    "DEMUX_EVENT_DATA_DISCARDED" :
                    ((events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED) ?
                            "DEMUX_EVENT_HIGH_THRESHOLD_CROSSED" :
                            "NO DEMUX EVENT"));

    /* We do not validate that one of the demux output events is on,
       as we receive this callback after chunk was released,
       when we do not expect events bits to be on. */


    /* we already checked the status we got from the CDI server
       in the callback function, and called ITEM_FatalError there. */
    fsm_data.ms_status = cdi_status;

    XDEBUG_TRACE1_3("-MS_DEMUX_BUFFER- demux output buffer data:"
            " offset %d, len %d, aux %d",
            p_next_chunk_data->offset,
            p_next_chunk_data->length,
            p_next_chunk_data->length_aux);


    /* if demux output buffer overflow, fire data discarded event */
    if ((cdi_status == MS_STATUS_OK) &&
            ((unsigned)events & DEMUX_EVENT_DATA_DISCARDED))
    {
#ifdef REMUX_PRINTOUTS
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
        XDEBUG_ERR1_1("-MS_DEMUX_BUFFER- Remux filter %p: Overflow detected "
                "data has been discarded!!!", this);
        MS_PRINT(("-MS_DEMUX_BUFFER- Remux filter %p: Overflow detected "
                "data has been discarded!!!\n", this));
		
		fsm_data.u.p_next_chunk_data = p_next_chunk_data;

        Fsm(E_FSM_EVENT_DATA_DISCARDED,
                &fsm_data);
    }

    /* if no error, fire chunk released event */
    else
    {
        /* if high threshold has been crossed, print a warning */
        if ((unsigned)events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED)
        {
			p_next_chunk_data->is_threshold_crossed = XTRUE;
			
			XDEBUG_WARN1_2("-MS_DEMUX_BUFFER- demux output buffer high "
                    "threshold %lu, has been crossed! The buffer "
                    "size is %lu, beware it is nearing overflow...",
                    m_push_threshold,
                    m_remux_mmaped_buffer.buffer_capacity);
        }

        XDEBUG_TRACE3_0("firing FSM_EVENT_CHUNK_RELEASED");
		fsm_data.u.p_next_chunk_data = p_next_chunk_data;
        Fsm(E_FSM_EVENT_CHUNK_RELEASED,
                &fsm_data);
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::CheckEnoughDataAndIssueReadNeeded(
        _in_ const NEXT_CHUNK_DATA     *p_next_chunk,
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
    XDEBUG_TRACE1_4("p_next_chunk->length = %d, p_next_chunk->length_aux = %d, m_bytes_waiting_dwr = %d, data_atomic_unit = %d",
		    p_next_chunk->length,
		    p_next_chunk->length_aux,
		    m_bytes_waiting_dwr,
		    data_atomic_unit);

    if (((p_next_chunk->length + p_next_chunk->length_aux - m_bytes_waiting_dwr) <
            data_atomic_unit) && !(m_is_hit_me))
    {
        SetFsmState(E_REMUX_FSM_STATE_IDLE);

        if (m_should_register_to_demux_output_event)
        {
	    EVENTMGR::RegisterEventNfyFunc(DemuxOutputEventHandler,
                    m_demux_output_fd,
                    MS_PORT_POLLPRI,
                    m_dest_read_timeout,
                    this,
                    &m_demux_output_event_reg_handle);
        }
        else
        {
            XDEBUG_TRACE1_0("going to IDLE state without registering at EVENTMGR");
        }
    }
    else
    {
        SetFsmState(E_REMUX_FSM_STATE_WAIT_DATA_WAS_READ);

#ifdef REMUX_PRINTOUTS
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
                    ((NEXT_CHUNK_DATA*)p_next_chunk)->length_aux -= remainder;
                }
                else{
                    ((NEXT_CHUNK_DATA*)p_next_chunk)->length -= (remainder - p_next_chunk->length_aux);
                    ((NEXT_CHUNK_DATA*)p_next_chunk)->length_aux = 0;
                }
            }
        }
        IssueReadNeeded(p_next_chunk);
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::FlushBufferAndCancelJob(
        _in_ const NEXT_CHUNK_DATA    *p_next_chunk)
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
    if((((p_next_chunk->length + p_next_chunk->length_aux) - m_bytes_wait_release) == 0)  
            && !(m_is_hit_me))
    {
        XDEBUG_TRACE2_2("-MS_DEMUX_BUFFER- Remux closing,quantum_size = %d "
			"demux output buffer level = %d",
			m_dest_quantum_size,
			p_next_chunk->length + p_next_chunk->length_aux);
	
        SetFsmState(E_REMUX_FSM_STATE_IDLE);

	NotifyJobUndone(MS_JOB_ID_FLUSH_BUFFER);
    }
    else /* demux output buffer NOT empty */
    {
        XDEBUG_TRACE2_1("-MS_DEMUX_BUFFER- Remux closing, emptying buffer,"
                "demux output buffer level = %d",
                p_next_chunk->length + p_next_chunk->length_aux);

        SetFsmState(E_REMUX_FSM_STATE_WAIT_DATA_WAS_READ);

        IssueReadNeeded(p_next_chunk);
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::CDIServerCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: CDI server callback function
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CDIServerCallback");

    REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;
    NEXT_CHUNK_DATA    next_chunk_data;

    XDEBUG_TRACE3_0("IN");

    switch(p_data->type)
    {
    case E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_STATUS:

        XDEBUG_TRACE3_0("E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_STATUS");

        if(p_data->ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("Fail to query demux output status "
                    "and events");
        }

        next_chunk_data.events =
                p_data->data.demux_output_status_data.events;
        next_chunk_data.offset =
                p_data->data.demux_output_status_data.offset;
        next_chunk_data.length =
                p_data->data.demux_output_status_data.length;
        next_chunk_data.length_aux =
                p_data->data.demux_output_status_data.length_aux;
        next_chunk_data.is_threshold_crossed = XFALSE;


        /* The status is passed to the FSM and handled there,
	       according to state and remux_started flag.
	       ITEM_FatalError is called there if necessary.
         */
        p_remux->HandleDemuxOutputStatusAndEvents(
                p_data->ms_status,
                p_data->data.demux_output_status_data.events,
                &next_chunk_data);

        break;

    case E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_CHUNK_RELEASED:

        XDEBUG_TRACE1_0(
                "E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_CHUNK_RELEASED");

        if(p_data->ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("Fail to release chunk from demux output");
        }

        next_chunk_data.events =
                p_data->data.demux_output_status_data.events;
        next_chunk_data.offset =
                p_data->data.demux_output_status_data.offset;
        next_chunk_data.length =
                p_data->data.demux_output_status_data.length;
        next_chunk_data.length_aux =
                p_data->data.demux_output_status_data.length_aux;		
	next_chunk_data.is_threshold_crossed = XFALSE;

        /* The status is passed to the FSM and handled there,
	       according to state and remux_started flag.
	       ITEM_FatalError is called there if necessary.
         */
        p_remux->HandleChunkReleased(
                p_data->ms_status,
                p_data->data.demux_output_chunk_released_data.events,
                &next_chunk_data);

        break;
	
	case E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_BUFFER_CLEANED:
	    
	    p_remux->m_cleaning_buffer = XFALSE;
	    p_remux->NotifyJobUndone(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER);    
	    break;

    default:
        MS_ASSERT_ZERO("Invalid notification type from CDI Server");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::DemuxOutputEventHandler(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Event manager callback function
  \Parameters:
  \- data: Event manager notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DemuxOutputEventHandler");

    FSM_DATA               fsm_data;
    REMUX_FILTER           *p_remux;
    MS_STATUS              ms_status = MS_STATUS_OK;

    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
        /* demux output event occured */
        p_remux = (REMUX_FILTER*)data.data.event_occured_data.p_user_data;

        /* mark that we are no longer registered at the event manager,
	   as we are not going to re-register here immediately! so we should be
	   aware of this state, in case we are requested to Unregister now. */
        p_remux->m_demux_output_event_reg_handle = 0;

        if (data.data.event_occured_data.fd == -1)
        {
            MS_XERR_AB(data.data.event_occured_data.fd != -1);
            XERR_RAISE(ms_status,MS_STATUS_ERROR);
        }

        if ((data.data.event_occured_data.events != MS_PORT_POLLPRI) &&
	    (p_remux->m_dest_read_timeout <=0) )
        {
            MS_XERR_AB((data.data.event_occured_data.events == MS_PORT_POLLPRI) ||
		       (p_remux->m_dest_read_timeout > 0));
            XERR_RAISE(ms_status,MS_STATUS_ERROR);
        }

        /* fire an E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT */
        fsm_data.ms_status = MS_STATUS_OK;
        p_remux->Fsm(E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT,
                &fsm_data);
    }

    else  /* data.type != E_EVENTMGR_NFY_TYPE_EVENT_OCCURED */
    {
        MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);

        p_remux = (REMUX_FILTER*)data.data.registration_cancel_data.p_user_data;

        /* mark that we are no longer registered at the event manager,
	   even though on UndoJob this is not really useful.. */
        p_remux->m_demux_output_event_reg_handle = 0;

	/* in case cancel was done while still should be register to the event, re-register
	   e.g. getting read_requirements_info command while running. */
	if ((p_remux->m_should_register_to_demux_output_event) && (p_remux->m_is_hit_me == XFALSE))
	{
	    XDEBUG_TRACE1_0("re-register after cancel");
	    EVENTMGR::RegisterEventNfyFunc(DemuxOutputEventHandler,
					   p_remux->m_demux_output_fd,
					   MS_PORT_POLLPRI,
					   p_remux->m_dest_read_timeout,
					   p_remux,
					   &p_remux->m_demux_output_event_reg_handle);
	}
	else 
	{
	    
	    
	    /* if this callback was called as a result of hit me event,no need to
	       undo the job, since we are no longer registered */
	    if(p_remux->m_is_hit_me == XFALSE)
	    {
		p_remux->NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS);
	    }
	}
    }

    XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	p_remux->NotifyError(ms_status);
    }
}

#ifdef REMUX_PRINTOUTS
/*---------------------------------------------------------------------------*/
void REMUX_FILTER::EventManagerTimeoutCallback(EVENTMGR_NFY_DATA data)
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
    REMUX_FILTER       *p_remux;
    DemuxBufferChunk   chunk_info;
    unsigned int       current_timeout_cback_time = MS_PORT_GetTimeInMilli();

    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {

        p_remux = (REMUX_FILTER*)data.data.event_occured_data.p_user_data;

        /* get next chunk */
        res = MS_ioctl(p_remux->m_demux_output_fd,
                DEMUX_OUTPUT_NEXT_CHUNK,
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
                        p_remux->m_last_timeout_cback_time),
                        (chunk_info.length + chunk_info.lengthAux));

        p_remux->m_last_timeout_cback_time = current_timeout_cback_time;

        /* do not register after the cancel job. don't think it may happen here anyway. */
        if (p_remux->m_should_register_to_demux_output_event == XTRUE)
        {
	    EVENTMGR::RegisterEventNfyFunc(EventManagerTimeoutCallback,
                    -1, /* no fd */
                    0, /* no events */
                    100, /* timeout in msec */
                    p_remux, /* user data */
                    &p_remux->m_remux_printouts_timeout_reg_handle);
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
void REMUX_FILTER::HandleSetBufferSizeJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SET_BUFFER_SIZE job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be do).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetBufferSizeJob");

    int lcm;
    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_SET_BUFFER_SIZE);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    /*@hack, since there is a GPDMA , I need to have buffer aligned to 16 , 
       	16, @tbd, shali, ask erez why he put here this value ?  
      This should be in config file..*/
    XDEBUG_TRACE1_1("Dest quantum size is %d",p_remux->m_dest_quantum_size);

    /* @tbd set buffer size should be internal calculation to remux 
       with out depending on other dest filter (as in remux sharing the dest quantum size info can change during running) 
       So the buffer size remux alloc should fit to all available dest and should be kind of 
       lcm for all possiable dest_quantum_size - for now hard coded value of the max - 4k */
    XDEBUG_TRACE1_1("ignore dest quantum size, and use disk sector size=%d", DISK_SECTOR_SIZE_4K);
    lcm = MSUTILS::Lcm(DISK_SECTOR_SIZE_4K, 
		      p_remux->m_packet_size);

    /* CDI defines that the buffer size must be multiples of page size */
    lcm = MSUTILS::Lcm(lcm, MS_PORT_GetPageSize());

    if(p_remux->m_packet_size == 130)
    {
        p_remux->m_remux_mmaped_buffer.buffer_capacity =
                MaxDemuxOutputBufferSize130 - (MaxDemuxOutputBufferSize130 % lcm);
    }
    else /* packet size == 188  */
    {
        p_remux->m_remux_mmaped_buffer.buffer_capacity =
                MaxDemuxOutputBufferSize188 - (MaxDemuxOutputBufferSize188 % lcm);
    }


    XDEBUG_TRACE1_2("-MS_DEMUX_BUFFER- Demux output buffer size will be %d , lcm is %d",
		    p_remux->m_remux_mmaped_buffer.buffer_capacity,
		    lcm);
    p_remux->m_push_threshold =  (p_remux->m_remux_mmaped_buffer.buffer_capacity * WriteThresholdPercentage) / 100;


    XDEBUG_TRACE1_1("-set threshold to %d",p_remux->m_push_threshold); 
    p_remux->NotifyJobDone(job_id, MS_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleResolveDevicesJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_OUTPUT_DEVICES job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be do).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveDevicesJob");

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;

    MS_DEVICE_TYPE devs_to_resolve[] = { E_MS_DEV_TYPE_REMUX, E_MS_DEV_TYPE_DEMUX_OUTPUT};

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_OUTPUT_DEVICES);

    switch (operation)
    {
		
	case E_JOB_OPERATION_DO:
            /* Ask the device resolver to resolve the devices */
            XDEBUG_TRACE2_0("Requesting the device resolver to resolve the devices");
            DEVRESOLVER_ResolveDevice(p_remux->m_p_item_running_jobs->GetXconnection(),
                              devs_to_resolve,
                              2,
                              p_remux,
                              ResolveDevicesCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	    memset(p_remux->m_remux_dev_name,
		   '\0',
		   NDS_MAX_DEV_LENGTH);
	    memset(p_remux->m_demux_output_dev_name,
		   '\0',
		   NDS_MAX_DEV_LENGTH);
	    p_remux->NotifyJobUndone(job_id); 
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::ResolveDevicesCallback(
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

    REMUX_FILTER     *p_remux = (REMUX_FILTER*)p_user_data;
    MS_STATUS         status = MS_STATUS_OK;
    int               i;
    XBOOL             resolved_remux = XFALSE;
    XBOOL             resolved_output = XFALSE;

    MS_ASSERT(p_remux != NULL);
    MS_ASSERT(num_results == 2);

    for (i=0 ; i<num_results ; ++i)
    {
        if (p_results[i].resolve_status != MS_STATUS_OK)
        {
            XERR_RAISE(status, p_results[i].resolve_status);
        }

        switch (p_results[i].dev_type)
        {
	    case E_MS_DEV_TYPE_REMUX:
		memcpy(p_remux->m_remux_dev_name,
		       p_results[i].dev_path,
		       strlen(p_results[i].dev_path));
		resolved_remux = XTRUE;
		XDEBUG_TRACE1_1("Resolved remux is %s",
				p_remux->m_remux_dev_name);
		break;
	    case E_MS_DEV_TYPE_DEMUX_OUTPUT:
		memcpy(p_remux->m_demux_output_dev_name,
		       p_results[i].dev_path,
		       strlen(p_results[i].dev_path));
		resolved_output = XTRUE;
		XDEBUG_TRACE1_1("Resolved demux output is %s",
				p_remux->m_demux_output_dev_name);
		break;
		
	    case E_MS_DEV_TYPE_CHUNK_INPUT:
	    case E_MS_DEV_TYPE_VIDEO_DECODER:
	    case E_MS_DEV_TYPE_AUDIO_DECODER:
	    case E_MS_DEV_TYPE_CLOCK_SYNC:
	    case E_MS_DEV_TYPE_IP_FRONTEND:
	    case E_MS_DEV_TYPE_IP_DGREADER:
	    case E_MS_DEV_TYPE_GPDMA:
	    case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    case E_MS_DEV_TYPE_CMD:
	    case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	    case E_MS_DEV_TYPE_IPTV_INPUT:	    
	    case E_MS_DEV_TYPE_TRANSCODER:
	    case E_MS_DEV_TYPE_MUXER:
	    case E_MS_DEV_TYPE_VIDEO_ENCODER:
	    case E_MS_DEV_TYPE_AUDIO_ENCODER:
		MS_ASSERT_ZERO("Did not expect to resolve this device");
		XERR_RAISE(status, MS_STATUS_ERROR);
		break;
		
	    case E_MS_DEV_TYPE_INVALID:
	    case E_MS_DEV_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid dev type");
		XERR_RAISE(status, MS_STATUS_ERROR);
		break;
        }
    }

    if (!resolved_remux || !resolved_output)
    {
        MS_ASSERT_ZERO("Did not resolve all the required devices");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }


    XDEBUG_EXIT_POINT:
    p_remux->NotifyJobDone(MS_JOB_ID_RESOLVE_OUTPUT_DEVICES,status);
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandlePrepareRecordDevicesJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_PREPARE_OUTPUT_DEVICES job.
  This job will open remux, open output, set output buffer size and mmap output
  buffer.

  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (do or undo).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareRecordDevicesJob");

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_OUTPUT_DEVICES);

    switch (operation)
    {
    case E_JOB_OPERATION_DO:
        CDISERVER_PrepareOutputDevices(
	    output_dev_type,
	    p_remux->m_demux_output_dev_name,
	    p_remux->m_remux_mmaped_buffer.buffer_capacity,
	    p_remux->m_remux_dev_name,
	    PrepareRecordDevicesCallback,
	    p_remux);
        break;
    case E_JOB_OPERATION_UNDO:
        CDISERVER_TerminateOutputDevices(
	    output_dev_type,
	    p_remux->m_demux_output_fd,
	    p_remux->m_remux_mmaped_buffer.p_buffer,
	    p_remux->m_remux_mmaped_buffer.buffer_capacity,
	    p_remux->m_remux_fd,
	    TerminateRecordDevicesCallback,
	    p_remux);
        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid operatino");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::PrepareRecordDevicesCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from CDI server when the preapre record devices
  request is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareRecordDevicesCallback");

    REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_READY);

    p_remux->m_demux_output_fd =
            p_data->data.output_ready_data.output_fd;
    p_remux->m_remux_mmaped_buffer.p_buffer =
            (char*)p_data->data.output_ready_data.output_mmaped_buffer;
    MS_ASSERT(p_remux->m_remux_mmaped_buffer.p_buffer != 0);
    p_remux->m_remux_fd = p_data->data.output_ready_data.mux_fd;
    p_remux->m_remux_dev_instance = 
	p_data->data.output_ready_data.device_instance;

    /* if cdi device preparation failed, p_data->ms_status will hold
       the error status and the prepare_job will fail */

     p_remux->NotifyJobDone(MS_JOB_ID_PREPARE_OUTPUT_DEVICES,
			    p_data->ms_status);
}



/*---------------------------------------------------------------------------*/
void MSCPP::REMUX_FILTER::TerminateRecordDevicesCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server when the record devices have
  been terminated.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateRecordDevicesCallback");

    REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_TERMINATED);

    if(p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("terminating record devices failed!!");
    }
    p_remux->NotifyJobUndone(MS_JOB_ID_PREPARE_OUTPUT_DEVICES);
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleOuputSetThresholdSubscribeEventsJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS job.
  This job will set output threshold and subscribe to events.

  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (do or undo).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOuputSetThresholdSubscribeEventsJob");

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;
    MS_ASSERT(job_id == MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS);

    switch (operation)
    {
    case E_JOB_OPERATION_DO:
	CDISERVER_OutputSetThresholdAndSubEvents(
	    output_dev_type,
            p_remux->m_demux_output_fd,
            p_remux->m_push_threshold,
            DEMUX_EVENT_HIGH_THRESHOLD_CROSSED |
            DEMUX_EVENT_DATA_DISCARDED,
            OutputSetThresholdSubscribeEventsCallback,
            p_remux);
        break;
    case E_JOB_OPERATION_UNDO:
	/* No operation is required for UNDO, but it is still need to be called - in order 
	   to update the ref-count of this job */
	p_remux->NotifyJobUndone(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS);
        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid operatino");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::OutputSetThresholdSubscribeEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the threshold has been set
  and events have been subscribed
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OutputSetThresholdSubscribeEventsCallback");

    REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_THRESHOLD_SET);

    if (p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("Failed to to set threshold and subscribe events");
    }
    p_remux->NotifyJobDone(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS,
			   p_data->ms_status);
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleRegisterForRemuxEventsJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be od).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterForRemuxEventsJob");

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS);

    switch (operation)
    {
    case E_JOB_OPERATION_DO:
        p_remux->DoRegisterForRemuxEvents();
        break;
    case E_JOB_OPERATION_UNDO:
        p_remux->UndoRegisterForRemuxEvents();
        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid operatino");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::DoRegisterForRemuxEvents()
/*!<
  \Description: Initial events registration (for record) job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoRegisterForRemuxEvents");

    MS_STATUS ms_status = MS_STATUS_OK;

    if (m_demux_output_fd == -1)
    {
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE3_1(
            "Registering at the events manager for read events on the demux_output_fd: %d",
            m_demux_output_fd);

    m_should_register_to_demux_output_event = XTRUE;

    /* make initial registration for demux output events */
    /*first we want to check if we are in live to net connection or record [problematic for 1386] we do that by checking the the dest quantum size*/
    if(m_dest_quantum_size < 250)
    {
        XDEBUG_TRACE1_1(
            "Initial burst - register on initial timeout of %d",
            m_dest_read_timeout*InitialBurstTimeoutFactor);

	EVENTMGR::RegisterEventNfyFunc(DemuxOutputEventHandler,
                                      m_demux_output_fd,
                                      MS_PORT_POLLPRI,
                                      m_dest_read_timeout*InitialBurstTimeoutFactor,
                                      this,
                                      &m_demux_output_event_reg_handle);
    }
    else
    {
	EVENTMGR::RegisterEventNfyFunc(DemuxOutputEventHandler,
				      m_demux_output_fd,
				      MS_PORT_POLLPRI,
				      m_dest_read_timeout,
				      this,
				      &m_demux_output_event_reg_handle);
    }
    /*
   Following registration was ifdef'ed to disable the buffer level
   printouts every 100msec;
   To enable it -> define REMUX_PRINTOUTS..
     */
#ifdef REMUX_PRINTOUTS
    EVENTMGR::RegisterEventNfyFunc(EventManagerTimeoutCallback,
            -1, /* no fd */
            0, /* no events */
            100, /* timeout in msec */
            this, /* user data */
            &m_remux_printouts_timeout_reg_handle);
#endif

    /* all jobs are completed => can move to initial state */
    SetFsmState(E_REMUX_FSM_STATE_IDLE);

XDEBUG_EXIT_POINT:
    NotifyJobDone(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS,
		  ms_status);
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::UndoRegisterForRemuxEvents()
/*!<
  \Description: Cancel events registration (after record) job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UndoRegisterForRemuxEvents");

    /* mark not to re-registaer no matter what the flow later will be */
    m_should_register_to_demux_output_event = XFALSE;

    m_is_hit_me = XFALSE;

#ifdef REMUX_PRINTOUTS
    /* in case we are registered (after run job, always registered) */
    if (m_remux_printouts_timeout_reg_handle != 0)
    {
        /* unregister printouts timer, to avoid it popping after we closed. */
	EVENTMGR::UnregisterEventNfyFunc(m_remux_printouts_timeout_reg_handle);
    }
#endif

    /* in case we are registered (after run job and then only while in IDLE state) */
    if (m_demux_output_event_reg_handle != 0)
    {
        /* send the event manager an unregister request */
	EVENTMGR::UnregisterEventNfyFunc(m_demux_output_event_reg_handle);
    }
    else
    {
        /* nothing to do, report job cancelled */
        XDEBUG_TRACE1_0("no need to call EVENTMGR_UnregisterEventNfyFunc");

	NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS);
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleFlushBufferToDiskJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_FLUSH_BUFFER_TO_DISK job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be undo).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFlushBufferToDiskJob");

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;
    FSM_DATA               fsm_data;

    MS_ASSERT(job_id == MS_JOB_ID_FLUSH_BUFFER);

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
	    XDEBUG_TRACE1_0("doing Flush job, notify done"); 

	    p_remux->NotifyJobDone(MS_JOB_ID_FLUSH_BUFFER,
				   MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* flag that we are flushing the buffer.
	       This flag is necessary in order not to duplicate many states in the FSM */
	    p_remux->m_flushing_buffer_to_disk = XTRUE;
	    /* fire flush buffer to disk event  */
	    fsm_data.ms_status = MS_STATUS_OK;
	    p_remux->Fsm(E_FSM_EVENT_FLUSH_BUFFER_TO_DISK,
			 &fsm_data);	    
	    
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    break;
    }    
}

		
/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleCleanBufferJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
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

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;
    FSM_DATA               fsm_data;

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
	    
	    p_remux->NotifyJobDone(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
				   MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* flag that we are flushing the buffer.
	       This flag is necessary in order not to duplicate many states in the FSM */
	    p_remux->m_cleaning_buffer = XTRUE;
	    /* fire clean buffer event  
	       the only difference between this event and the flush data to disk event is that here we'll discard the data rather then push it to the destination filter (needed in case we just wasnt to clean the demux output buffer) */
	    fsm_data.ms_status = MS_STATUS_OK;
	    p_remux->Fsm(E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
			 &fsm_data);	    
	    
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    break;
    }    
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleShareBufferInfoJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SHARE_BUFFER_INFO job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be od).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleShareBufferInfoJob");

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;
    DEST_CMD cmd;
    MS_ASSERT(job_id == MS_JOB_ID_SHARE_BUFFER_INFO);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    cmd.tag = E_DEST_CMD_UPDATE_BUFFER_INFO;
	    cmd.data.update_buffer_info_data.p_buffer = p_remux->m_remux_mmaped_buffer.p_buffer;
	    cmd.data.update_buffer_info_data.size = p_remux->m_remux_mmaped_buffer.buffer_capacity;

	    p_remux->m_p_attached_dest->Command(p_remux, &cmd);
	    p_remux->NotifyJobDone(MS_JOB_ID_SHARE_BUFFER_INFO,
				   MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* @todo - do we want in undo to send the same command but with null pointer, so the dest won't use it by mistake ? */
	    p_remux->NotifyJobUndone(MS_JOB_ID_SHARE_BUFFER_INFO);

	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
}




/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleStartRemuxJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_START_OUTPUT job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be od).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartRemuxJob");

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_START_OUTPUT);

    switch (operation)
    {
    case E_JOB_OPERATION_DO:
	/* sanity check - till this stage the dest should have send it read requirements info */
	MS_ASSERT(p_remux->m_dest_quantum_size != 0);

        /* TODO: remove this from here */
        p_remux->SetFsmState(E_REMUX_FSM_STATE_IDLE);

        p_remux->m_flushing_buffer_to_disk = XFALSE;

        /* resetting the internal parameters for the remux packet counting,
	   so after signal lost/remux reset (which the remux is resetting),
	   the counting will start over, and not continue from teh last packet read */
        XI64SetLong(&p_remux->m_last_whole_packet_read,0,0);
        p_remux->m_bytes_wait_release = 0;
        p_remux->m_last_offset_into_packet_read = 0;
	p_remux->m_bytes_waiting_dwr = 0;

        CDISERVER_StartOutput(output_dev_type,
			      p_remux->m_p_item_running_jobs->GetXconnection(),
			      p_remux->m_demux_output_fd,
			      p_remux->m_remux_fd,
			      StartRemuxCallback,
			      p_remux);
        break;
    case E_JOB_OPERATION_UNDO:
        CDISERVER_StopOutput(output_dev_type,
			     p_remux->m_p_item_running_jobs->GetXconnection(),
			     p_remux->m_demux_output_fd,
			     p_remux->m_remux_fd,
			     StopRemuxCallback,
			     p_remux);
        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid operatino");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::StartRemuxCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the start remux request
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartRemuxCallback");

    REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_STARTED);

    if (p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to start remux");
    }

    p_remux->NotifyJobDone(MS_JOB_ID_START_OUTPUT,
			   p_data->ms_status);
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::StopRemuxCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server when the remux stop request
  is complete
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopRemuxCallback");

    REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED);

    XDEBUG_TRACE3_0("E_CDISERVER_NFY_TYPE_REMUX_STOPPED");

    if(p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to stop remux");
    }
    else
    {
        XDEBUG_TRACE1_1("remux has stopped, fd = %d", p_remux->m_remux_fd);
    }

    p_remux->NotifyJobUndone(MS_JOB_ID_START_OUTPUT);
}


/*---------------------------------------------------------------------------*/
uint32_t REMUX_FILTER::GetJobRefCount(uint32_t job_id)
/*!<
  \Description: Returns the number of times the give job_id was done
  \Parameters:
  \- job_id : ID of the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetJobRefCount");

    for (uint32_t i=0; i<REMUX_FILTER_MAX_JOBS; ++i)
    {
	if (m_jobs_status[i].job_id == job_id)
	{
	    XDEBUG_TRACE1_2("Job: %s has ref count of %d",
			    MS_JobIDToString(job_id),
			    m_jobs_status[i].ref_count);
	    return m_jobs_status[i].ref_count;
 	}
    }
    
    XDEBUG_TRACE2_1("Job %s was never done, it has therefore ref count 0",
		    MS_JobIDToString(job_id));
    return 0;
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::NotifyJobDone(
    uint32_t        job_id,
    MS_STATUS       result)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyJobDone");
    
    if (result == MS_STATUS_OK)
    {
	uint32_t i;
	/* on success increment the job ref count */
	for (i=0; i<REMUX_FILTER_MAX_JOBS; ++i)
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
	if (i == REMUX_FILTER_MAX_JOBS) 
	{
	    /* Job was never registered in the jobs_status array - register it now */
	    for (i=0; i<REMUX_FILTER_MAX_JOBS; ++i)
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
	    if (i == REMUX_FILTER_MAX_JOBS)
	    {
		/* couldn't find empty spot */
		MS_ASSERT_ZERO("couldn't find empty spot in the job array");
	    }
	}	
    }
    m_p_item_running_jobs->JobDone(job_id, result);
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::NotifyJobUndone(
    uint32_t        job_id)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyJobUndone");

    /* decrement job ref count */
    for (uint32_t i=0; i<REMUX_FILTER_MAX_JOBS; ++i)
    {
	if (m_jobs_status[i].job_id == job_id)
	{
	    --m_jobs_status[i].ref_count;
	    XDEBUG_TRACE1_2("Job: %s was incremented to ref count of %d",
			    MS_JobIDToString(job_id),
			    m_jobs_status[i].ref_count);

	    MS_ASSERT(m_jobs_status[i].ref_count >= 0);
	    break;
 	}
    }

    m_p_item_running_jobs->JobUndone(job_id);
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleJob(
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

    REMUX_FILTER *p_remux = (REMUX_FILTER*)p_user_data;
    bool handle_job = false;

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (p_remux->GetJobRefCount(job_id) == 0)
	    {		
		handle_job = true;
	    }
	    else
	    {
		p_remux->NotifyJobDone(job_id, MS_STATUS_OK);
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	    if (p_remux->GetJobRefCount(job_id) == 1)
	    {
		handle_job = true;
	    }
	    else
	    {
		p_remux->NotifyJobUndone(job_id);
	    }		
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }

    if (handle_job)
    {
	switch (job_id)
	{
	    case MS_JOB_ID_SET_BUFFER_SIZE:
		HandleSetBufferSizeJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_RESOLVE_OUTPUT_DEVICES:
		HandleResolveDevicesJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_PREPARE_OUTPUT_DEVICES:
		HandlePrepareRecordDevicesJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS:
		HandleOuputSetThresholdSubscribeEventsJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS:
		HandleRegisterForRemuxEventsJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_FLUSH_BUFFER:
		HandleFlushBufferToDiskJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
		HandleCleanBufferJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_START_OUTPUT:
		HandleStartRemuxJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_SHARE_BUFFER_INFO:
		HandleShareBufferInfoJob(job_id, operation, p_user_data);
		break;
	    default:
		XDEBUG_ASSERT_ZERO("Unexptected job");
		break;
	}
    }
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::NotifyError(_in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyError");

    if (m_error_nfy_cb!= NULL)
    {
	XDEBUG_WARN1_0("remux calling the error cb");
	m_error_nfy_cb(m_p_error_user_data, ms_status);
    }
    else
    {
	XDEBUG_TRACE1_0("There is an error in remux, but nobudy is register to cb");
    }
}




/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *REMUX_FILTER::RemuxFsmEventToString(
        _in_ FSM_EVENT fsm_event)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RemuxFsmEventToString");

    switch (fsm_event)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
	case E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT:
	    return "E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT";
	case E_FSM_EVENT_DATA_DISCARDED:
	    return "E_FSM_EVENT_DATA_DISCARDED";
	case E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED:
	    return "E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED";
	case E_FSM_EVENT_DATA_WAS_READ:
	    return "E_FSM_EVENT_DATA_WAS_READ";
	case E_FSM_EVENT_CHUNK_RELEASED:
	    return "E_FSM_EVENT_CHUNK_RELEASED";
	case E_FSM_EVENT_FLUSH_BUFFER_TO_DISK:
	    return "E_FSM_EVENT_FLUSH_BUFFER_TO_DISK";
	case E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER:
	    return "E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFERg";
	case E_FSM_EVENT_HIT_ME:
	    return "E_FSM_EVENT_HIT_ME";
	case E_FSM_EVENT_LAST:
	    return "E_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid FSM_EVENT to print");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *REMUX_FILTER::RemuxFsmStateToString(
        _in_ REMUX_FSM_STATE remux_fsm_state)
/*!<
  \Description: translate state enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RemuxFsmStateToString");

    switch (remux_fsm_state)
    {
    case E_REMUX_FSM_STATE_INVALID:
        return "E_REMUX_FSM_STATE_INVALID";
    case E_REMUX_FSM_STATE_IDLE:
        return "E_REMUX_FSM_STATE_IDLE";
    case E_REMUX_FSM_STATE_WAIT_STATUS_AND_EVENTS:
        return "E_REMUX_FSM_STATE_WAIT_STATUS_AND_EVENTS";
    case E_REMUX_FSM_STATE_WAIT_DATA_WAS_READ:
        return "E_REMUX_FSM_STATE_WAIT_DATA_WAS_READ";
    case E_REMUX_FSM_STATE_WAIT_CHUNK_RELEASED:
        return "E_REMUX_FSM_STATE_WAIT_CHUNK_RELEASED";
    case E_REMUX_FSM_STATE_ERROR:
        return "E_REMUX_FSM_STATE_ERROR";
    case E_REMUX_FSM_STATE_LAST:
        return "E_REMUX_FSM_STATE_LAST";

    }

    MS_ASSERT_ZERO("Invalid REMUX_FSM_STATE to print");
    return "Illegal REMUX_FSM_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
