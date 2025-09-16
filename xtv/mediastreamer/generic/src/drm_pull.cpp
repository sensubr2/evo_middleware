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
  VSS last change:    $Author: akatz    $Date: 1/4/2012    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "graphs.h"
#include "config_mgr.h"
#include "memory_mgr.hpp"

} // extern "C"

#include "ms_utils.hpp"
#include "item.hpp"
#include "drm_pull.hpp"
#include "ms_common.hpp"
#include "cmd_manager.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_PULL_FILTER_FILE_ID, "DRM_PULL_FILTER");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/

/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
MS_STATUS DRM_PULL_FILTER::Init(void)
{
    /*TODO: implentation... */
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_PULL_FILTER::Init");
    MS_STATUS                   ms_status              = MS_STATUS_OK;

    XDEBUG_TRACE1_0("In");

    /* this filter is not registering jobs. 
       job handlers will be called via item to enable performing the same jobs by more then one DRM filtger in a chain*/

    return ms_status;
}

/*===========================================================================*/
void DRM_PULL_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");

    XDEBUG_TRACE1_0("In");
}

/*===========================================================================*/
MS_STATUS DRM_PULL_FILTER::DeclareMemory(int num_instances)
{
    MS_STATUS                   ms_status;
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	sizeof(MAX_DRM_CLIENT_OBJECT_SIZE), num_instances);
    
    return ms_status;
}


/*===========================================================================*/
DRM_PULL_FILTER::DRM_PULL_FILTER(_in_ ITEM                     *p_item) :
    MS_FILTER(p_item)
{
/*     XDEBUG_DEFINE_FUNC_INFO("DRM_PULL_FILTER_Construct"); */

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_DRM_PULL_FILTER;

    /* save pointer to item */
    m_p_item = p_item;

    /* set initial state in state machine */
    m_state = E_FSM_STATE_IDLE;

    m_drm_mode = DRM_CLIENT::E_DRM_NUM_OPERATIONS_INVALID;

    memset(&m_cached_read_done, 0, sizeof(m_cached_read_done));
    memset(&m_cached_read, 0, sizeof(m_cached_read));

    m_should_halt_on_error = false; /* The default value is false, meaning that playback
				       error handling will be used. */
    m_required_alignment=1;
    
    m_cmd_buffer_size = 0x0;
    m_cmd_buffer_address = NULL;
    m_cmd_buffer_offset = 0x0;
    m_quantum_size_bytes = 0x1;
    m_should_flush_cmd_before_dma = false;

    /* by deafault we'll configure VGDRM to decide internaly whether the session should perform Decryption or Encryption */
    m_drm_session_mode = E_DRM_SESSION_MODE_INTERNAL;

    CreateDRMClient();

}

/*===========================================================================*/
DRM_PULL_FILTER::~DRM_PULL_FILTER()
{
    FreeDRMClient();
}

/*---------------------------------------------------------------------------*/

void DRM_PULL_FILTER::HandleJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_PULL_FILTER::HandleJob");

    switch(job_id)
    {	
	case  MS_JOB_ID_CONFIGURE_DRM:
	    HandleConfigureDRMJob(operation);
	    break;
	    
	case  MS_JOB_ID_RESOLVE_CMD_DEVICES:
	    HandleResolveCMDDeviceJob(operation);
	    break;
	    
	case MS_JOB_ID_ALLOCATE_CMD_BUFFER:
	    HandleAllocateCMDBufferJob(operation);
	    break;
	    	    
	default:
	    MS_ASSERT_ZERO("invalid job type reached drm_pull filter");	    
    }    
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::SetDrmSessionMode(DRM_SESSION_MODE 	 drm_session_mode,
					char 			*p_buffer_device_name)
    
{
    XDEBUG_DEFINE_FUNC_INFO("SetDrmSessionMode");
    
    /* sanity check that the drm_session_mode is in its expected values range */
    MS_ASSERT((drm_session_mode > E_DRM_SESSION_MODE_INVALID) && (drm_session_mode < E_DRM_SESSION_MODE_LAST));
    
    XDEBUG_TRACE1_1("DRM session mode is %s",
		    DRM_CLIENT::DrmSessionModeToString(drm_session_mode));
    
    m_drm_session_mode = drm_session_mode;  /* indicates whether the filter is encrypting or decrypting data */
    
    if(p_buffer_device_name != NULL)
    {
	strncpy(m_device_name, p_buffer_device_name, strlen(p_buffer_device_name));	    
    }
    else
    {
	m_device_name[0] = 0; /* no need for device name just adding nul terminor for safety */
    }

    
    return;	    
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::SetDrmBuffers(DRM_BUFFER_INFO 		*p_drm_buffer_info,
				    DRM_PULL_SET_BUFFERS_DONE_CB  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SetDrmBuffers");

    DeviceInstance source_device_instance;
    char * source_device_address;
    uint32_t source_device_size;

    m_set_buffers_done_cb = callback;
    
    if (false == m_is_inplace)
    {
	source_device_instance = CMDManager::GetDeviceInstance();
	source_device_address  = m_cmd_buffer_address;
	source_device_size     = m_cmd_buffer_size;
    }
    else
    {
	source_device_instance = p_drm_buffer_info->device_instance;
	source_device_address  = p_drm_buffer_info->address;
	source_device_size     = p_drm_buffer_info->size;        
    }

    XDEBUG_TRACE1_6("srcAddress = 0x%X, srcSize = %lu source_device_instance=%X, setting destAddress = 0x%X, destSize = %lu destination_device_instance=%X",
		    source_device_address,
                    source_device_size,
		    source_device_instance, 
		    p_drm_buffer_info->address, 
		    p_drm_buffer_info->size,
		    p_drm_buffer_info->device_instance);
        
    m_p_drm_client->SetBuffers(
	source_device_address,
	source_device_size,
	source_device_instance,
	p_drm_buffer_info->address,
	p_drm_buffer_info->size,
	p_drm_buffer_info->device_instance);

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::AttachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER *p_other_filter;
    MS_SRC_PULL *p_other_src_pull;
    MS_DEST_PULL *p_other_dest_pull;

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(
		p_item,
		E_ATTACH_DEST_PULL,
		(MS_DEST_PULL*)this);
            break;
        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(
		p_item,
		E_ATTACH_SOURCE_PULL,
		(MS_SRC_PULL*)this);
            break;
        case E_ATTACH_SOURCE_PULL:
            p_other_src_pull = (MS_SRC_PULL*)p_other;
            p_other_src_pull->AttachDest(
		p_item,
		this);
            break;
        case E_ATTACH_DEST_PULL:
            p_other_dest_pull = (MS_DEST_PULL*)p_other;
            p_other_dest_pull->AttachSource(
		p_item,
		this);
            break;
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::DetachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;
        case E_ATTACH_DEST_FILTER:
            DetachDest(p_item);
            break;
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid detach filter type");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DRM_PULL_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return m_p_attached_src->SrcPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DRM_PULL_FILTER::GetDest(_in_ ITEM       *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_SOURCE:
	    Command(NULL, &p_cmd->data.src_cmd);
	    break;
	case E_CMD_TYPE_DEST:
	    Command(NULL, &p_cmd->data.dest_cmd);
	    break;
	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid command type");
	    break;
    }

    return;
}

/*****************************************************************************\
  \SrcPull interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::AttachDest(_in_ ITEM     *p_item,
				 _in_ MS_DEST_PULL *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = 0;

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
			      _in_ const SRC_CMD       *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");

    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag <= E_SRC_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
        case E_SRC_CMD_SET_POSITION_TAG:
        case E_SRC_CMD_FILE_READY:
        case E_SRC_CMD_REMUX_RESET:
        case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_FRAME_DECODED:
            MS_ASSERT_ZERO("Command not expected");
            break;
        case E_SRC_CMD_FRAME_PROCESSED_TAG:
            m_p_attached_src->Command(this, p_command);
            break;
        case E_SRC_CMD_UNDEF_TAG:
        case E_SRC_CMD_LAST_TAG:
            XDEBUG_ERR1_1("Invalid command in GENERAL_PULL %d", p_command->tag);
            MS_ASSERT_ZERO("Invalid command in GENERAL_PULL");
            break;
        default:
            if (NULL != m_p_attached_src)
            {
                XDEBUG_TRACE1_1("passing command (%d) to src" , p_command->tag);
                m_p_attached_src->Command(this, p_command);
            }
            break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::QueryProp(_in_ MS_DEST_PULL      *p_caller,
			      _in_out_ SRC_PULL_QUERY    *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PULL_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PULL_QUERY_TAG_LAST));

    switch (p_query->tag)
    {
        case E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE:
            /* pass query upstream */
            m_p_attached_src->QueryProp(this, p_query);

	    XDEBUG_TRACE1_2("src retrun quantum size = %d, alignment = 0x%X",
			    p_query->data.quantum_data.num_bytes,
			    p_query->data.alignment_data.alignment_size);

	    if (p_query->data.alignment_data.alignment_size > m_required_alignment)
	    {
		m_required_alignment = p_query->data.alignment_data.alignment_size;
	    }
	    else
	    {
		p_query->data.alignment_data.alignment_size = m_required_alignment;
	    }
	    
	    m_quantum_size_bytes = MSUTILS::Lcm(p_query->data.quantum_data.num_bytes,
						m_quantum_size_bytes);
	    p_query->data.quantum_data.num_bytes = m_quantum_size_bytes;

	    XDEBUG_TRACE1_2("new parameters: quantum size = %d, alignment = 0x%X",
			    p_query->data.quantum_data.num_bytes,
			    p_query->data.alignment_data.alignment_size);

            break;
	case E_SRC_PULL_QUERY_TAG_ALIGNMENT:
	    /* pass query upstream */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;

	case E_SRC_PULL_QUERY_TAG_INVALID:
	case E_SRC_PULL_QUERY_TAG_LAST:
            MS_ASSERT_ZERO("Illegal Query in Positioner");
            break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::Read(_in_ MS_DEST_PULL  *p_caller,
			 _in_ const SRC_PULL_READ_INFO *p_info)
{
    FSM_EVENT event;

    /* wrap the read request and fire it the reading fsm */
    event.type = E_FSM_EVENT_READ;
    event.data.read_data.p_read_info = p_info;
    Fsm(&event);
}


/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::CancelRead(_in_ MS_DEST_PULL *p_caller)
{
    /* wrap the cancel request and fire it to fsm */
    FSM_EVENT event;
    event.type = E_FSM_EVENT_CANCEL_READ;
    Fsm(&event);
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DRM_PULL_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*****************************************************************************\
  \DestPull interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::AttachSource(_in_ ITEM     *p_item,
				   _in_ MS_SRC_PULL *p_attached_src)
{
    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::DetachSource(_in_ ITEM     *p_item)
{
    m_p_attached_src = 0;

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::Command(_in_ MS_SRC_PULL  *p_caller,
			      _in_ const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case  E_DEST_CMD_SET_SPEED_TAG:
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
            m_p_attached_dest->Command(this, p_command);
	    break;
	case E_DEST_CMD_STREAMING_MODE:
	    switch(p_command->data.streaming_mode.mode)
	    {
		case E_STREAMING_MODE_LIVE:
		    XDEBUG_TRACE1_0("Streaming mode is LIVE");
		    m_should_halt_on_error = true;
		    break;
		case E_STREAMING_MODE_PLAYBACK:
		    XDEBUG_TRACE1_0("Streaming mode is PLAYBACK");
		    m_should_halt_on_error = false;
		    break;
		case E_STREAMING_MODE_INVALID:
		case E_STREAMING_MODE_LAST:
		    MS_ASSERT_ZERO("Unexpected STREAMING_MODE value");
		    break;
	    }
            m_p_attached_dest->Command(this, p_command);
	    break;
        case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STEP_IFRAME:
            /*
	      command not supposed to arrive to this filter.
	    */
            MS_ASSERT_ZERO("Command not expected");
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("Illegal Command in Positioner");
	    break;

    }
    return;
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::QueryProp(_in_ MS_SRC_PULL       *p_caller,
				 _in_out_   DEST_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_MAX_SPEED:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_FILE_SIZE:
            MS_ASSERT_ZERO("query not expected");
            break;
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Illegal Query in Positioner");
            break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_PULL_FILTER::ReadDone(
    _in_ MS_SRC_PULL              	*p_caller,
    _in_ MS_STATUS                 	 ms_status,
    _in_ const DEST_PULL_READ_DONE_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadDone");
    FSM_EVENT event;

    XDEBUG_TRACE1_1("header is %s", MSUTILS::HeaderPointersToString(&p_info->header));
    /* Wrap the read done response and fire it to the fsm  */
    event.type = E_FSM_EVENT_READ_DONE;
    event.data.read_done_data.ms_status = ms_status;
    event.data.read_done_data.p_read_done_info = p_info;
    Fsm(&event);
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DRM_PULL_FILTER::DestPullCast2Filter()
{
    return this;
}



/*<<<<<<<<<<<<<<<<<<<<<<<< class private methods >>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
void DRM_PULL_FILTER::SetFsmState(_in_ FSM_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");
    XDEBUG_TRACE1_2("from %s, to %s",
		    DrmStateToString(m_state),
		    DrmStateToString(state));
    
    m_state = state;
}

/*===========================================================================*/
void DRM_PULL_FILTER::Fsm(_in_ FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    /* sanity check */
    MS_ASSERT((m_state > E_FSM_STATE_INVALID) &&
	      (m_state < E_FSM_STATE_LAST));
    MS_ASSERT((p_event->type > E_FSM_EVENT_INVALID) &&
	      (p_event->type < E_FSM_EVENT_LAST));

    XDEBUG_TRACE1_3("this= %#x received event %s at state %s",
		    this,
                    DrmEventToString(p_event->type),
		    DrmStateToString(m_state));

    switch(p_event->type)
    {
	case E_FSM_EVENT_DRM_CLIENT_NOTIFY:
	    HandleDRMClientNotifyEvent();
	    break;
	case E_FSM_EVENT_READ:
	    HandleReadEvent(p_event->data.read_data.p_read_info);
	    break;
	case E_FSM_EVENT_READ_DONE:
	    HandleReadDoneEvent(&p_event->data.read_done_data);
	    break;
	case E_FSM_EVENT_DRM_CHUNK_PROCESSED:
	    HandleDRMChunkProcessedEvent(p_event->data.drm_chunk_processed_data);
	    break;
	case E_FSM_EVENT_DRM_SET_SUBLICENSE_DONE:
	    HandleSetSublicenseDoneEvent(p_event->data.set_sublicense_done_data);
	    break;
	case E_FSM_EVENT_CANCEL_READ:
	    HandleCancelReadEvent();
	    break;
	case E_FSM_EVENT_INVALID:	    
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Unexpected event");
	    break;
    }
}


/*===========================================================================*/
void DRM_PULL_FILTER::HandleDRMClientNotifyEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMClientNotifyEvent");
    XDEBUG_TRACE1_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PASS_THROUGH:
	case E_FSM_STATE_WAITING_READ:
	case E_FSM_STATE_WAITING_READ_DONE:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE:
	case E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE:
	case E_FSM_STATE_CANCELING_SET_SUBLICENSE:
	case E_FSM_STATE_CANCELING_PROCESS_CHUNK:
	    XDEBUG_WARN1_0("got error from MS_DRM");
	    break;
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_PULL_FILTER::HandleReadEvent(_in_ const SRC_PULL_READ_INFO  *p_read_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");


    XDEBUG_TRACE2_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_WAITING_READ:
	    SetFsmState(E_FSM_STATE_WAITING_READ_DONE);

		memcpy(&m_cached_read,
		       p_read_info,
		       sizeof(SRC_PULL_READ_INFO));

	    if(false == m_is_inplace)
	    {

		SRC_PULL_READ_INFO  tmp_read_info;
		XDEBUG_TRACE1_5("m_cached_read.num_bytes=%d, m_cached_read.p_dest=%X, m_cached_read.max_bytes=%d, m_cached_read.p_dest_aux=%X, m_cached_read.max_bytes_aux=%d",
				m_cached_read.num_bytes,
				m_cached_read.p_dest,
				m_cached_read.max_bytes,
				m_cached_read.p_dest_aux,
				m_cached_read.max_bytes_aux);

		/* num_bytes will not exceed the m_cmd_buffer_size */
		tmp_read_info.num_bytes = MIN(m_cached_read.num_bytes, m_cmd_buffer_size);
		/* read only to first buffer(CMD) all the data(src+aux)*/
		tmp_read_info.max_bytes = tmp_read_info.num_bytes;
		/* read to cmd buffer */
		tmp_read_info.p_dest = m_cmd_buffer_address;
		/* no aux */
		tmp_read_info.max_bytes_aux = 0;
		tmp_read_info.p_dest_aux = NULL;		

		XDEBUG_TRACE1_5("tmp_read_info.num_bytes=%d, tmp_read_info.p_dest=%X, tmp_read_info.max_bytes=%d, tmp_read_info.p_dest_aux=%X, tmp_read_info.max_bytes_aux=%d",
				tmp_read_info.num_bytes,
				tmp_read_info.p_dest,
				tmp_read_info.max_bytes,
				tmp_read_info.p_dest_aux,
				tmp_read_info.max_bytes_aux);

		/* Pass the tmp_read_info to next filter */
		m_p_attached_src->Read(this, &tmp_read_info);
	    }
	    else
	    {
		/* Pass the original read header */
		m_p_attached_src->Read(this, p_read_info);
	    }
	    break;
	case E_FSM_STATE_PASS_THROUGH:
	    m_p_attached_src->Read(this, p_read_info);
	    break;
	case E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE:
	case E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE:
	case E_FSM_STATE_WAITING_READ_DONE:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_CANCELING_SET_SUBLICENSE:
	case E_FSM_STATE_CANCELING_PROCESS_CHUNK:
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_PULL_FILTER::HandleReadDoneEvent(_in_ READ_DONE_DATA *p_read_done_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");
    XDEBUG_TRACE2_0("In");
    switch (m_state)
    {
	case E_FSM_STATE_WAITING_READ_DONE:	    
	    if (MS_STATUS_OK == p_read_done_data->ms_status)
	    {
		memcpy(&m_cached_read_done,
		       p_read_done_data->p_read_done_info,
		       sizeof(DEST_PULL_READ_DONE_INFO));
		if (XTRUE == m_cached_read_done.header.drm_info.sub_license_info.is_valid)
		{
		    SetFsmState(E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE);
		    m_p_drm_client->SetSublicenseIndex((uint8_t*)m_cached_read_done.header.drm_info.sub_license_info.info,
						       m_cached_read_done.header.drm_info.sub_license_info.length);
		    m_cached_read_done.header.drm_info.sub_license_info.is_valid = XFALSE;
		}
		else if (p_read_done_data->p_read_done_info->header.num_bytes == 0)
		{
		    SetFsmState(E_FSM_STATE_WAITING_READ);
		    /* pass ReadDone to the following filter */
		    m_p_attached_dest->ReadDone(this, MS_STATUS_OK, p_read_done_data->p_read_done_info);
		    
		}
		else
		{
		    SetFsmState(E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK);
		    if(false == m_is_inplace)
		    {
			/* the length at first location */
			uint32_t num_bytes_at_first_buf = MIN(m_cached_read.max_bytes,
							      p_read_done_data->p_read_done_info->header.num_bytes);			

			XDEBUG_TRACE1_3("m_cmd_buffer_address=%X, m_cached_read.p_dest=%X, num_bytes_at_first_buf=%d",
					m_cmd_buffer_address,
					m_cached_read.p_dest,
					num_bytes_at_first_buf);

			ProcessChunk(m_cmd_buffer_address,
				     m_cached_read.p_dest,
                     num_bytes_at_first_buf,
				     m_should_flush_cmd_before_dma);
			
		    }
		    else
		    {
			ProcessChunk(p_read_done_data->p_read_done_info->header.p_src,
				     p_read_done_data->p_read_done_info->header.p_src,
				     p_read_done_data->p_read_done_info->header.num_bytes,
#ifdef ENABLE_MSYNC_DISABLED_DRIVER_SUPPORT
				     true /* should flush buffer since driver had disabled msync call,
					       * issue: macroblock seen for live and playback in IP Client */
#else
				     false/* should not flush */
#endif
				     );
		    }
		}
	    }
	    else
	    {
		SetFsmState(E_FSM_STATE_WAITING_READ);
		m_p_attached_dest->ReadDone(
		    this, 
		    p_read_done_data->ms_status, 
		    p_read_done_data->p_read_done_info);		
	    }
	    break;
	case E_FSM_STATE_PASS_THROUGH:
    
	    if (XTRUE == p_read_done_data->p_read_done_info->header.drm_info.sub_license_info.is_valid)
	    {
		XDEBUG_TRACE1_0("New sublicense index. Setting sublicense index");
		memcpy(&m_cached_read_done,
		       p_read_done_data->p_read_done_info,
		       sizeof(DEST_PULL_READ_DONE_INFO));
		SetFsmState(E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE);

		m_p_drm_client->SetSublicenseIndex((uint8_t*)m_cached_read_done.header.drm_info.sub_license_info.info,
						   m_cached_read_done.header.drm_info.sub_license_info.length);

		
	    }
	    else
	    {
		if (p_read_done_data->p_read_done_info->header.drm_info.sub_license_info.is_valid)
		{
		    XDEBUG_TRACE1_0("drm_info.sub_license_info.is_valid");
		}
		
		m_p_attached_dest->ReadDone(
		    this, 
		    p_read_done_data->ms_status, 
		    p_read_done_data->p_read_done_info);
	    }
	    break;
	case E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE:
	case E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE:
	case E_FSM_STATE_WAITING_READ:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_CANCELING_SET_SUBLICENSE:
	case E_FSM_STATE_CANCELING_PROCESS_CHUNK:
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}


/*===========================================================================*/
void DRM_PULL_FILTER::HandleCancelReadEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadEvent");
    XDEBUG_TRACE2_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_WAITING_READ_DONE:
	    m_p_attached_src->CancelRead(this);
	    break;
	case E_FSM_STATE_WAITING_READ:
	case E_FSM_STATE_PASS_THROUGH:
	    /* trust source- it knows ot state and will pass cancel only when needed */
	    m_p_attached_src->CancelRead(this);
	    break;
	
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	    SetFsmState(E_FSM_STATE_CANCELING_PROCESS_CHUNK);
	    CancelProcessChunk();	    
	    break;
	case E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE:
	    SetFsmState(E_FSM_STATE_CANCELING_SET_SUBLICENSE);
	    break;
	case E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE:
	    XDEBUG_WARN1_0("Need to implement");
	    break;	
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
/*===========================================================================*/
void DRM_PULL_FILTER::UnsetSublicenseIndex()
{
      XDEBUG_DEFINE_FUNC_INFO("UnsetSublicenseIndex");
	/* set this flag when sublicense has to be curbed before passing on the header info to destination, needed in case of pass through chain */
	m_unset_sub_license = XTRUE;
}
#endif
/*===========================================================================*/
void DRM_PULL_FILTER::HandleDRMChunkProcessedEvent(_in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMChunkProcessedEvent");
    MS_STATUS ms_status = MS_STATUS_OK;
    bool issue_read_done = true;
    XDEBUG_TRACE2_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	    switch(drm_chunk_processed_data.op_status)
	    {
		case DRM_CLIENT::MS_DRM_STATUS_OK:
		    issue_read_done = true;
		    if (m_state == E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK)
		    {
			if(false == m_is_inplace)
			{
			    /* the length at first location */
			    uint32_t num_bytes_at_first_buf = MIN(m_cached_read.max_bytes,
								  m_cached_read_done.header.num_bytes);
			    
			    
			    
			    m_cached_read_done.header.p_src = m_cached_read.p_dest;
			    
			    if(m_cached_read_done.header.num_bytes > num_bytes_at_first_buf)
			    {			
				XDEBUG_TRACE1_0("Has Aux Buffer!");
				issue_read_done = false;
				m_cached_read_done.header.p_src_aux = m_cached_read.p_dest_aux;			
				m_cached_read_done.header.num_bytes_aux = m_cached_read_done.header.num_bytes - num_bytes_at_first_buf;
				m_cached_read_done.header.num_bytes = num_bytes_at_first_buf;	
				
				XDEBUG_TRACE1_1("header is %s", MSUTILS::HeaderPointersToString(&m_cached_read_done.header));
				
				/* we have aux */
				SetFsmState(E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX);
				
				XDEBUG_TRACE1_3("m_cmd_buffer_address + num_bytes_at_first_buf=%X, m_cached_read_done.header.p_src_aux=%X, m_cached_read_done.header.num_bytes_aux=%d",
						m_cmd_buffer_address + num_bytes_at_first_buf,
						m_cached_read_done.header.p_src_aux,
						m_cached_read_done.header.num_bytes_aux);
				
				ProcessChunk(m_cmd_buffer_address + num_bytes_at_first_buf,
					     m_cached_read_done.header.p_src_aux,
					     m_cached_read_done.header.num_bytes_aux,
					     m_should_flush_cmd_before_dma);
			    }
			}
			else
			{
			    if (m_cached_read_done.header.num_bytes_aux > 0)
			    {
				issue_read_done = false;
				SetFsmState(E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX);
				ProcessChunk(m_cached_read_done.header.p_src_aux, 
					     m_cached_read_done.header.p_src_aux, 
					     m_cached_read_done.header.num_bytes_aux,
#ifdef ENABLE_MSYNC_DISABLED_DRIVER_SUPPORT
					     true /* should flush buffer since driver had disabled msync call,
						       * issue: macroblock seen for live and playback in IP Client */
#else
					     false /* should_flush_cmd_buff */
#endif
					     );

			    }
			}
		    }
		    if (issue_read_done)
		    {
			ms_status = MS_STATUS_OK;
			SetFsmState(E_FSM_STATE_WAITING_READ);
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
			if(m_unset_sub_license == XTRUE)
			{
			    m_cached_read_done.header.drm_info.sub_license_info.is_valid = XFALSE;
			}
#endif
			/* pass ReadDone to the following filter */
			m_p_attached_dest->ReadDone(this, MS_STATUS_OK, &m_cached_read_done);
		    }
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR:
		    if (m_should_halt_on_error)
		    {
			XDEBUG_WARN1_0("ProcessChunk failed due to authorization issue."
				       "Reissuing Read request to the source filter");
			SetFsmState(E_FSM_STATE_WAITING_READ_DONE);
			m_p_attached_src->Read(this, &m_chached_read_info);			
		    }
		    else
		    {
			/* Issue ReadDone(error) */
			SetFsmState(E_FSM_STATE_WAITING_READ);
			m_p_attached_dest->ReadDone(this, MS_STATUS_DRM_AUTH_ERROR, NULL);
		    }
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_HW_ERROR:
		    /* Issue ReadDone(error) */
		    ms_status = MS_STATUS_DRM_HW_ERROR;
		    SetFsmState(E_FSM_STATE_WAITING_READ);
		    m_p_attached_dest->ReadDone(this, ms_status, NULL);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_ERROR:
		    ms_status = MS_STATUS_ERROR;
		    XDEBUG_WARN1_0("DRM operation failed");
		    m_p_attached_dest->ReadDone(this,ms_status,NULL);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX:
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_INDEX_AND_LICENSE:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_LICENSE:
		case DRM_CLIENT::MS_DRM_STATUS_LAST:
		    MS_ASSERT_ZERO("DRM return invalid return value!");
		    /* Issue ReadDone(error) */
		    SetFsmState(E_FSM_STATE_WAITING_READ);
		    m_p_attached_dest->ReadDone(this, MS_STATUS_ERROR, NULL);
		    break;
	    }
	    break;
	case E_FSM_STATE_CANCELING_PROCESS_CHUNK:
            XDEBUG_TRACE1_0("Got DRMChunkProcessedEvent while in state CANCELING_PROCESS_CHUNK  - Sending Empty ReadDone");
            SetFsmState(E_FSM_STATE_WAITING_READ);
            /* send the dest an empty read done struct */
            /* allways return MS_STATUS_OK - canceling, Don`t care if store succeeded */
            CreateAndSendEmptyReadDone(MS_STATUS_OK);
	    break;
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PASS_THROUGH:
	case E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE:
	case E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE:
	case E_FSM_STATE_WAITING_READ:
	case E_FSM_STATE_WAITING_READ_DONE:
	case E_FSM_STATE_CANCELING_SET_SUBLICENSE:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }

    return;    
}

/*===========================================================================*/
void DRM_PULL_FILTER::HandleSetSublicenseDoneEvent(_in_ DRM_SET_SUBLICENSE_DONE data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSublicenseDoneEvent");
    MS_STATUS       ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");
    switch (m_state)
    {
	case E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE:
	    ms_status = DRM_CLIENT::ConvertMsDrmStatusToMsStatus(data.op_status);
	    MS_ASSERT(MS_STATUS_OK == ms_status);
	    if (m_cached_read_done.header.num_bytes == 0)
	    {
		SetFsmState(E_FSM_STATE_WAITING_READ);
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
		if(m_unset_sub_license == XTRUE){
			m_cached_read_done.header.drm_info.sub_license_info.is_valid = XFALSE;
		}
#endif
		/* pass ReadDone to the following filter */
		m_p_attached_dest->ReadDone(this, MS_STATUS_OK, &m_cached_read_done);
	    }
	    else
	    {
		SetFsmState(E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK);
		if(false == m_is_inplace)
		{
		    /* the length at first location */
		    uint32_t num_bytes_at_first_buf = MIN(m_cached_read.max_bytes,
							  m_cached_read_done.header.num_bytes);
		    XDEBUG_TRACE1_3("m_cmd_buffer_address=%X, m_cached_read.p_dest=%X, "
				    "num_bytes_at_first_buf=%d",
				    m_cmd_buffer_address,
				    m_cached_read.p_dest,
				    num_bytes_at_first_buf);

		    ProcessChunk(m_cached_read_done.header.p_src,
				 m_cached_read.p_dest,
				 num_bytes_at_first_buf,
				 m_should_flush_cmd_before_dma);
		}
		else
		{
		    ProcessChunk(m_cached_read_done.header.p_src,
				 m_cached_read_done.header.p_src,
				 m_cached_read_done.header.num_bytes,
#ifdef ENABLE_MSYNC_DISABLED_DRIVER_SUPPORT
				 true /* should flush buffer since driver had disabled msync call,
				       * issue: macroblock seen for live and playback in IP Client */
#else
				 false/* should not flush */
#endif
				 );
		}
	    }
	    break;
	case E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE:
	    ms_status = DRM_CLIENT::ConvertMsDrmStatusToMsStatus(data.op_status);
	    MS_ASSERT(MS_STATUS_OK == ms_status);
	    SetFsmState(E_FSM_STATE_PASS_THROUGH);
	    XDEBUG_TRACE1_0("resuming pass-through mode");
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
	    if(m_unset_sub_license == XTRUE){
		    m_cached_read_done.header.drm_info.sub_license_info.is_valid = XFALSE;
	    }
#endif
	    m_p_attached_dest->ReadDone(this, ms_status, &m_cached_read_done);
	    break;
        case E_FSM_STATE_CANCELING_SET_SUBLICENSE:
            SetFsmState(E_FSM_STATE_WAITING_READ);
            XDEBUG_TRACE1_0("Got SetSublicenseDoneEvent while in state CANCELING_SET_SUBLICENSE  - Sending Empty ReadDone");
            /* send the dest an empty read done struct */
            /* allways return MS_STATUS_OK - canceling, Don`t care if store succeeded */
            CreateAndSendEmptyReadDone(MS_STATUS_OK);
	    break;
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PASS_THROUGH:
	case E_FSM_STATE_WAITING_READ:
	case E_FSM_STATE_WAITING_READ_DONE:
	case E_FSM_STATE_CANCELING_PROCESS_CHUNK:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }

    return;    
}

/*===========================================================================*/
void DRM_PULL_FILTER::HandleConfigureDRMJob(_in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureDRMJob");

    XDEBUG_TRACE1_0("In");

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	    DoConfigureDRMJob();
	    break;
	case E_JOB_OPERATION_UNDO:
	    UndoConfigureDRMJob();
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*===========================================================================*/
void DRM_PULL_FILTER::DoConfigureDRMJob(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DoConfigureDRMJob");

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
    ITEM_VARIABLE 	item_var;
#endif

    DRM_CLIENT::DRM_IDENTIFIER 	drm_identifier;
    XDEBUG_TRACE1_0("In");

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
    /* Get the license identifier from ITEM. Item will receive the license identifier 
       from a CASI object */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER,
			  &item_var);

    drm_identifier.license_identifier = item_var.u.drm_identifier.license_identifier;
    drm_identifier.license_identifier_len = item_var.u.drm_identifier.license_identifier_len;
#else
    drm_identifier.license_identifier = NULL;
    drm_identifier.license_identifier_len = 0;
#endif

    m_p_drm_client->Configure(this,
			   &MSDRMClientNotifyCb,
			      drm_identifier,			      
			      m_cmd_dev_name,
			      m_cmd_buffer_offset,
			      m_device_name,
			      0,
			      m_p_item->GetXconnection(),
			      m_drm_session_mode);
}


/*===========================================================================*/
void DRM_PULL_FILTER::UndoConfigureDRMJob(void)
{
    XDEBUG_DEFINE_FUNC_INFO("UndoConfigureDRMJob");
    XDEBUG_TRACE1_0("In");
    m_p_drm_client->Unconfigure();
}

/*===========================================================================*/
void DRM_PULL_FILTER::HandleResolveCMDDeviceJob(_in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveCMDDeviceJob");

    MS_DEVICE_TYPE cmd_to_resolve[] = { E_MS_DEV_TYPE_CMD};

    XDEBUG_TRACE1_0("In");
    
    switch (operation)
    {

	case E_JOB_OPERATION_DO:
		XDEBUG_TRACE1_0("Requesting the device resolver to resolve the devices");
#ifdef SYSTEM_TYPE_FUSION
		/* Ask the device resolver to resolve the devices */
		DEVRESOLVER_ResolveDevice(m_p_item->GetXconnection(),
					  cmd_to_resolve,
					  1,
					  this,
					  ResolveCMDDeviceCallback);
#else
		m_p_item->DrmJobDone(MS_JOB_ID_RESOLVE_CMD_DEVICES,
			MS_STATUS_OK);
#endif
	    break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
 
/*===========================================================================*/
void DRM_PULL_FILTER::ResolveCMDDeviceCallback(
    void                  *p_user_data,
    XCONNECTION            xconn,
    RESOLVE_DEVICE_RESULT *p_results,
    int                    num_results)
{
    return ((DRM_PULL_FILTER*)p_user_data)->ResolveCMDDeviceCallbackHandler(xconn,
									    p_results,
									    num_results);
}
/*===========================================================================*/
void DRM_PULL_FILTER::ResolveCMDDeviceCallbackHandler(
    XCONNECTION            xconn,
    RESOLVE_DEVICE_RESULT *p_results,
    int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveCMDDeviceCallback");
    
    MS_STATUS         status = MS_STATUS_OK;
    
    MS_ASSERT(num_results == 1);
    
    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(status, p_results[0].resolve_status);
    }
    
    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(status, p_results[0].resolve_status);
    }
    
    switch(p_results[0].dev_type)
    {
	case E_MS_DEV_TYPE_CMD:
	    strcpy (m_cmd_dev_name, p_results[0].dev_path);
	    XDEBUG_TRACE1_2("xconn %d, Resulted dev_path is %s",
			    xconn ,p_results[0].dev_path);
	    XDEBUG_TRACE1_1("Resolved cmd is %s",
			    m_cmd_dev_name);
	    break;
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_REMUX:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_IP_DGREADER:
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
    
XDEBUG_EXIT_POINT:
    m_p_item->DrmJobDone(MS_JOB_ID_RESOLVE_CMD_DEVICES,
		       status);
}

/*===========================================================================*/
void DRM_PULL_FILTER::HandleAllocateCMDBufferJob(_in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAllocateCMDBufferJob");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_VARIABLE   	item_var;

    XDEBUG_TRACE1_0("In");

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	    CMDManager::alloc(&m_cmd_buffer_address, &m_cmd_buffer_offset, &m_cmd_buffer_size);
	    if (NULL == m_cmd_buffer_address)
	    {
		MS_ASSERT_ZERO("Failed to allocate a CMD buffer");
		ms_status = MS_STATUS_ERROR;
	    }
	    else
	    {
		XDEBUG_TRACE1_1("Allocated buffer length = %d", m_cmd_buffer_size);
		m_should_flush_cmd_before_dma = CMDManager::ShouldFlushBeforeDMA();
		item_var.type 		   = E_ITEM_VAR_TYPE_CMD_BUFFER;
		item_var.u.cmd_buffer.size = m_cmd_buffer_size;
		m_p_item->SetVariable(&item_var);
		
		ms_status = MS_STATUS_OK;
	    }
	    m_p_item->DrmJobDone(MS_JOB_ID_ALLOCATE_CMD_BUFFER, ms_status);    
	    break;
	case E_JOB_OPERATION_UNDO:
	    if (NULL != m_cmd_buffer_address)
	    {
		CMDManager::free(m_cmd_buffer_address);
		m_cmd_buffer_size = 0x500000;
		m_cmd_buffer_address = NULL;
		m_cmd_buffer_offset = 0x0;
		m_should_flush_cmd_before_dma = false;
	    }
	    m_p_item->DrmJobUnDone(MS_JOB_ID_ALLOCATE_CMD_BUFFER);    
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}



/*===========================================================================*/
void DRM_PULL_FILTER::ProcessChunk(_in_ char *p_src, 
				   _in_ char *p_dest, 
				   _in_ uint32_t num_bytes,
				   _in_ bool should_flush_cmd_buff)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessChunk");
    FLUSH_INFO  flush_info;
    XDEBUG_TRACE1_0("In");

    switch(m_drm_mode)
    {
	case DRM_CLIENT::E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS:
	case DRM_CLIENT::E_DRM_NUM_OPERATIONS_ONE_OPERATIONS:
    XDEBUG_TRACE1_4("calling process chunk with: num_ops=%s, p_src=0x%x, p_dest=0x%x, length=%lu", DRM_CLIENT::DrmModeToString(m_drm_mode), p_src, p_dest, num_bytes);
	    memset(&flush_info, 0, sizeof(FLUSH_INFO));
	    flush_info.should_flush = should_flush_cmd_buff;
	    if (should_flush_cmd_buff == true)
	    {
		/* in drm pull CMD buffer is the src */
		flush_info.p_buffer_address = p_src;
		flush_info.length = num_bytes;
	    }
	    m_p_drm_client->ProcessChunk(p_src,
				      NULL,
					 p_dest,
					 num_bytes,
					 &flush_info);
	    break;
	case DRM_CLIENT::E_DRM_NUM_OPERATIONS_TWO_OPERATIONS:
	    MS_ASSERT_ZERO("not supported yet");
	    break;
	case DRM_CLIENT::E_DRM_NUM_OPERATIONS_INVALID:
	case DRM_CLIENT::E_DRM_NUM_OPERATIONS_LAST:
	    MS_ASSERT_ZERO("illegal drm mode");
	    break;
    }

}

/*===========================================================================*/
void DRM_PULL_FILTER::CancelProcessChunk()
{
    XDEBUG_DEFINE_FUNC_INFO("CancelProcessChunk");
    XDEBUG_TRACE1_0("In");
    m_p_drm_client->CancelProcessChunk();
}

/*===========================================================================*/
void DRM_PULL_FILTER::CreateAndSendEmptyReadDone(_in_ MS_STATUS        ms_status)
/*!<
  \Description: If a read was cancelled at this filter, send the dest
  an empty read done struct.
  \Parameters:
  \- ms_status:  MS_STATUS_OK if all is well, MS_STATUS_ERROR if error occured
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CreateAndSendEmptyReadDone");
    XDEBUG_TRACE1_0("In");

	DEST_PULL_READ_DONE_INFO read_done_info;
	/* store empty read done */
	memset(&read_done_info, 0, sizeof(DEST_PULL_READ_DONE_INFO));

    /* issue empty ReadDone */	    
    m_p_attached_dest->ReadDone(this, 
				ms_status, 
				&read_done_info);
}
/*===========================================================================*/
void DRM_PULL_FILTER::MSDRMClientNotifyCb(_in_ void           		*p_user_data,
					  _in_ DRM_CLIENT::MS_DRM_STATUS 	 ms_drm_status,
					  _in_ DRM_CLIENT::OPERATION_INFO 	 operation_info,_in_ int streamId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSDRMClientNotifyCb");
    DRM_PULL_FILTER 	*p_drm_pull = (DRM_PULL_FILTER*)p_user_data;
    FSM_EVENT 		 event;
    MS_STATUS 		 ms_status;    
    XDEBUG_TRACE1_0("In");

    switch (operation_info.type)
    {
	case DRM_CLIENT::E_DRM_OPERATION_CONFIGURE:
	    XDEBUG_TRACE1_2("this=%p. operation , status = %s", 
			    p_drm_pull,
			    MS_COMMON::StatusToString(
				DRM_CLIENT::ConvertMsDrmStatusToMsStatus(ms_drm_status)));
	    /* Override the status: Authorization errors are considered to be OK by MS. The 
	       handling of such errors is done by a third-party. Hence, MS shall not fail the job
	       for such errors */
	    switch(ms_drm_status)
	    {
		case DRM_CLIENT::MS_DRM_STATUS_OK:
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR:
		    ms_status = MS_STATUS_OK;
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_HW_ERROR:
		    ms_status = MS_STATUS_DRM_HW_ERROR;
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX:
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX:
  		case DRM_CLIENT::MS_DRM_STATUS_NEW_LICENSE:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_INDEX_AND_LICENSE:
		case DRM_CLIENT::MS_DRM_STATUS_ERROR:
		case DRM_CLIENT::MS_DRM_STATUS_LAST:
		    ms_status = MS_STATUS_ERROR;
		    break;
		default:
		    MS_ASSERT_ZERO("Unknown status");
		    ms_status = MS_STATUS_ERROR;
	    }
	    if (ms_status == MS_STATUS_OK)
	    {
	    p_drm_pull->m_inplace_supported = operation_info.u.configure_op_info.inplace_supported;
	    p_drm_pull->m_required_alignment = operation_info.u.configure_op_info.alignment;
	    p_drm_pull->m_quantum_size_bytes = operation_info.u.configure_op_info.quantum_size_bytes;
	    p_drm_pull->m_drm_mode = operation_info.u.configure_op_info.num_op;
	    
	    XDEBUG_TRACE1_4("got params : alignment = %d, quantum size = %d, inplace_supported = %d, num_op_required = %s",
			    p_drm_pull->m_required_alignment,
			    p_drm_pull->m_quantum_size_bytes,
			    p_drm_pull->m_inplace_supported,
			    DRM_CLIENT::DrmModeToString(p_drm_pull->m_drm_mode));

	    if(p_drm_pull->m_inplace_supported == false)
	    {
		p_drm_pull->m_is_inplace = false;
		if(p_drm_pull->m_cmd_buffer_address == NULL)
		{
		    ms_status = MS_STATUS_ERROR; /* fail the job !! */
		    MS_ASSERT_ZERO("DRM requires non inplace but we don't have CMD buffer!!");
		}
	    }
	    else
	    {	       
		p_drm_pull->m_is_inplace = true;
	    }
	    

	    MS_ASSERT((p_drm_pull->m_state == E_FSM_STATE_IDLE) || (p_drm_pull->m_state == E_FSM_STATE_PASS_THROUGH));

	    if (p_drm_pull->m_drm_mode == DRM_CLIENT::E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS)
	    {
		    XDEBUG_TRACE1_0("Not entering pass-through mode");
	    }
		if(p_drm_pull->m_state != E_FSM_STATE_PASS_THROUGH)
		{
			p_drm_pull->SetFsmState(E_FSM_STATE_WAITING_READ);
	    }
	    }
	    p_drm_pull->m_p_item->DrmJobDone(MS_JOB_ID_CONFIGURE_DRM, ms_status);    
	    break;
	case DRM_CLIENT::E_DRM_OPERATION_UNCONFIGURE:
	    p_drm_pull->SetFsmState(E_FSM_STATE_IDLE);
	    ms_status = DRM_CLIENT::ConvertMsDrmStatusToMsStatus(ms_drm_status);
	    p_drm_pull->m_p_item->DrmJobUnDone(MS_JOB_ID_CONFIGURE_DRM);    
	    break;
 	case DRM_CLIENT::E_DRM_OPERATION_PROCESS_CHUNK:
	    event.type = E_FSM_EVENT_DRM_CHUNK_PROCESSED;
	    event.data.drm_chunk_processed_data.op_status = ms_drm_status; 
	    event.data.drm_chunk_processed_data.dest_length = operation_info.u.chunk_processed_info.chunk_size;
	    p_drm_pull->Fsm(&event);  
	    break;
	case DRM_CLIENT::E_DRM_OPERATION_GET_DRM_INFO:
	    MS_ASSERT_ZERO("Not expected");
	    break;
	case DRM_CLIENT::E_DRM_OPERATION_NOTIFICATION:
    	    event.type = E_FSM_EVENT_DRM_CLIENT_NOTIFY;
	    p_drm_pull->Fsm(&event);
	    break;
	case DRM_CLIENT::E_DRM_OPERATION_SET_SUBLICENSE:	   
	    event.type = E_FSM_EVENT_DRM_SET_SUBLICENSE_DONE;
	    event.data.set_sublicense_done_data.op_status = ms_drm_status;
	    p_drm_pull->Fsm(&event);
	    break;
	case DRM_CLIENT::E_DRM_OPERATION_SET_BUFFERS:
	    p_drm_pull->m_set_buffers_done_cb(p_drm_pull->m_p_item,
					  DRM_CLIENT::ConvertMsDrmStatusToMsStatus(ms_drm_status));
	    
	    break;
        case DRM_CLIENT::E_DRM_OPERATION_CANCEL_PROCESS_CHUNK:
	    XDEBUG_TRACE1_0("Got OPERATION_CANCEL_PROCESS_CHUNK Done from drm_client, Do nothing! wait for process chunk done.");
	    break;
	case DRM_CLIENT::E_DRM_OPERATION_SET_CHUNK_PROPERTIES:
	case DRM_CLIENT::E_DRM_OPERATION_INVALID:
	case DRM_CLIENT::E_DRM_OPERATION_LAST:
	    MS_ASSERT_ZERO("illeagl operation type");
	    break;
    }

}


void DRM_PULL_FILTER::FreeDRMClient()
{
    if (m_p_drm_client != XNULL)
    {
        m_p_drm_client->~DRM_CLIENT();
    }
    if (m_p_drm_client_inplace != XNULL)
    {
	MEMORY_MGR::free(m_p_drm_client_inplace);
    }
}


void DRM_PULL_FILTER::CreateDRMClient()
{
    XDEBUG_DEFINE_FUNC_INFO("CreateDRMClient");
    ITEM_VARIABLE       item_var;
    XDEBUG_TRACE1_0("In");

    m_p_drm_client_inplace = MEMORY_MGR::malloc(sizeof(MAX_DRM_CLIENT_OBJECT_SIZE));
    if (m_p_drm_client_inplace == XNULL)
    {
        MS_ASSERT_ZERO("DRM Client allocation failed.");
        return;
    }

    m_p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_CLIENT_TYPE,
                          &item_var);

    switch(item_var.u.drm_client_type.drm_client_type)
    {
        /* construct the drm client */
        case DRM_CLIENT_TYPE_VGC:
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
            m_p_drm_client = new(m_p_drm_client_inplace) DRM_VGC_CLIENT(this);
#endif
            break;
        case DRM_CLIENT_TYPE_GPDMA:
#ifdef MS_ENABLE_DRM_WITH_GPDMA
	    m_p_drm_client = new(m_p_drm_client_inplace) DRM_GPDMA_CLIENT(this);
#endif
	    break;
        case DRM_CLIENT_TYPE_INVALID:
        case DRM_CLIENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid DRM_CLIENT_TYPE");
            break;
    }
}


void DRM_PULL_FILTER::SetPassThroughMode()
{
    XDEBUG_DEFINE_FUNC_INFO("SetPassThroughMode");
    SRC_CMD cmd;
    XDEBUG_TRACE1_0("In");

    SetFsmState(E_FSM_STATE_PASS_THROUGH);
    XDEBUG_TRACE1_0("entring pass-through mode and issue NO_ENCRYPTION command to src");
	cmd.tag = E_SRC_CMD_NO_ENCRYPTION;
	m_p_attached_src->Command(this,&cmd);
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
const char* DRM_PULL_FILTER::DrmEventToString(_in_ FSM_EVENT_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmEventToString");
    switch (type)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
	case E_FSM_EVENT_DRM_CLIENT_NOTIFY:
	    return "E_FSM_EVENT_DRM_CLIENT_NOTIFY";
	case E_FSM_EVENT_DRM_SET_SUBLICENSE_DONE:
	    return "E_FSM_EVENT_DRM_SET_SUBLICENSE_DONE";
	case E_FSM_EVENT_DRM_CHUNK_PROCESSED:
	    return "E_FSM_EVENT_DRM_CHUNK_PROCESSED";
	case E_FSM_EVENT_READ:
	    return "E_FSM_EVENT_READ";
	case E_FSM_EVENT_READ_DONE:
	    return "E_FSM_EVENT_READ_DONE";
	case E_FSM_EVENT_CANCEL_READ:
	    return "E_FSM_EVENT_CANCEL_READ";
	case E_FSM_EVENT_LAST:
	    return "E_FSM_EVENT_LAST";
    }
    MS_ASSERT_ZERO("Invalid FSM_EVENT_TYPE to print");
    return "Illegal FSM_EVENT_TYPE";
}

/*===========================================================================*/
const char* DRM_PULL_FILTER::DrmStateToString(_in_ FSM_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmStateToString");
    switch (state)
    {
	case E_FSM_STATE_INVALID:
	    return "E_FSM_STATE_INVALID";
	case E_FSM_STATE_IDLE:
	    return "E_FSM_STATE_IDLE";
	case E_FSM_STATE_PASS_THROUGH:
	    return "E_FSM_STATE_PASS_THROUGH";
	case E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE:
	    return "E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE";
	case E_FSM_STATE_WAITING_READ:	    
	    return "E_FSM_STATE_WAITING_READ";
	case E_FSM_STATE_WAITING_READ_DONE:
	    return "E_FSM_STATE_WAITING_READ_DONE";
	case E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE:
	    return "E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE";
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	    return "E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK";
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	    return "E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX";
	case E_FSM_STATE_CANCELING_SET_SUBLICENSE:
	    return "E_FSM_STATE_CANCELING_SET_SUBLICENSE";
	case E_FSM_STATE_CANCELING_PROCESS_CHUNK:
	    return "E_FSM_STATE_CANCELING_PROCESS_CHUNK";
	case E_FSM_STATE_LAST:
	    return "E_FSM_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid FSM_STATE to print");
    return "Illegal FSM_STATE";
}


#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


