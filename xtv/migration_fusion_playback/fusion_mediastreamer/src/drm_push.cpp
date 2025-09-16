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
#include "drm_push.hpp"
#include "ms_common.hpp"
#include "cmd_manager.hpp"
#include "drm_license_buffer_mgr.hpp"


using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_PUSH_FILTER_FILE_ID, "DRM_PUSH_FILTER");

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
MS_STATUS DRM_PUSH_FILTER::Init(void)
{
    /*TODO: implentation... */
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_PUSH_FILTER::Init");
    MS_STATUS 			ms_status 	       = MS_STATUS_OK;

    XDEBUG_TRACE1_0("In");
    
    /* most of the jobs performed by this filter are common for another DRM filter and which may be 
       part of the same filter chain, so they're handled as item jobs. The MS_JOB_GET_DRM_INFO is 
       currently being performed only by this filter so we're registering it here as always */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_GET_DRM_INFO,
				   E_MS_FILTER_TYPE_DRM_PUSH_FILTER,
				   HandleGetDrmInfoJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_DTCP_DRM_NEW_GET_REQUEST,
				   E_MS_FILTER_TYPE_DRM_PUSH_FILTER,
				   HandleDtcpDrmNewGetRequestJob);

    return ms_status;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");

    /* this filter is not registering jobs. job handlers will be called via item to 
       enable performing the same jobs by more then one DRM filtger in a chain */

    XDEBUG_TRACE1_0("In");

}

/*===========================================================================*/
MS_STATUS DRM_PUSH_FILTER::DeclareMemory(int num_instances)
{
    MS_STATUS                   ms_status;
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	sizeof(MAX_DRM_CLIENT_OBJECT_SIZE), num_instances);
    
    return ms_status;
}


/*===========================================================================*/
DRM_PUSH_FILTER::DRM_PUSH_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
/*     XDEBUG_DEFINE_FUNC_INFO("DRM_PUSH_FILTER_Construct"); */

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_DRM_PUSH_FILTER;

    /* save pointer to item */
    m_p_item = p_item;

    /* set initial state in state machine */
    m_state = E_FSM_STATE_IDLE;

    m_num_operations = DRM_CLIENT::E_DRM_NUM_OPERATIONS_INVALID;

    memset(&m_cached_read_needed, 0, sizeof(m_cached_read_needed));

    /* AKATZ, todo - should be have some invalid value to this handles ??*/
/*     m_mdi_index_handle = invalid; */

    m_is_inplace 		 = true;
    m_cmd_buffer_size 		 = 0x0;
    m_cmd_buffer_address 	 = NULL;
    m_cmd_buffer_initial_address = NULL;
    m_cmd_buffer_offset 	 = 0x0;
    m_should_flush_cmd_before_dma = false;
    
    /* default is DRM EBC encryption (IV is needed only for CBC) */
    m_is_iv_needed = false;

    /* preparing the DRM info pointers to point to the relevant member buffres of this object */
    memset(&m_drm_info_buffers, 0, sizeof(m_drm_info_buffers));
    m_drm_info_buffers.p_sub_license_buf  = m_sub_license_index_buffer;
    m_drm_info_buffers.p_raw_license_buf  = m_p_raw_license_buffer;
    m_drm_info_buffers.p_iv_buf 	  = m_current_iv_buffer;
    m_drm_info_buffers.p_dtcp_header_buf  = m_DTCP_header_buffer;

    /* the defalut value will be sublicense for backwoard compatibility. */
    m_license_info_type = E_DRM_INFO_TYPE_INVALID;

    m_was_first_iv_sent = XFALSE;
    m_is_during_seek 	= false;

    /* reset the DRM info operation bitmask */
    m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_INVALID;

    /* by deafault we'll configure VGDRM to decide internaly whether the session should perform 
       Decryption or Encryption */
    m_drm_session_mode = E_DRM_SESSION_MODE_INTERNAL;

    m_is_performing_job = false;
    
    /* Default error handling mode */
    m_drm_error_handling_mode = DRM_ERROR_HANDLING_MODE_IGNORE_AUTHORIZATION_ERROR;
    
    m_is_dtcp_client = false;

    m_is_first_read = true;

    m_is_raw_license_required = false;
    m_p_raw_license_buffer = NULL;
    m_raw_license_buffer_size = 0U;

    CreateDRMClient();
}

/*===========================================================================*/
DRM_PUSH_FILTER::~DRM_PUSH_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("~DRM_PUSH_FILTER_Destructor");

    m_drm_info_buffers.p_raw_license_buf  = NULL;
    if(m_p_raw_license_buffer != NULL)
    {
        XDEBUG_TRACE1_0("Freeing memory for DRM raw license buffer");
        MEMORY_MGR::free(m_p_raw_license_buffer);
    }
    
    FreeDRMClient();
}

void DRM_PUSH_FILTER::HandleJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_PUSH_FILTER::HandleJob");

    switch(job_id)
    {	
	case MS_JOB_ID_CONFIGURE_DRM:
	    HandleConfigureDRMJob(operation);
	    break;
	    
	case MS_JOB_ID_RESOLVE_CMD_DEVICES:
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
void DRM_PUSH_FILTER::SetDrmSessionMode(DRM_SESSION_MODE 	 drm_session_mode,
					char 			*p_buffer_device_name)
    
{
    XDEBUG_DEFINE_FUNC_INFO("SetDrmSessionMode");
    
    /* sanity check that the drm_session_mode is in its expected values range */
    MS_ASSERT((drm_session_mode > E_DRM_SESSION_MODE_INVALID) && (drm_session_mode < E_DRM_SESSION_MODE_LAST));
    
    XDEBUG_TRACE1_1("DRM session mode is %s",
		    DRM_CLIENT::DrmSessionModeToString(drm_session_mode));
    
    m_drm_session_mode = drm_session_mode;  /* indicates whether the filter is encrypting 
					       or decrypting data */
    
    strncpy(m_device_name, p_buffer_device_name, strlen(p_buffer_device_name));	    
    
    return;	    
}

/*---------------------------------------------------------------------------*/
void DRM_PUSH_FILTER::SetDrmBuffers(DRM_BUFFER_INFO *p_drm_buffer_info,
				    DRM_PUSH_SET_BUFFERS_DONE_CB callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SetDrmBuffers");

    DeviceInstance source_device_instance;
    DeviceInstance destination_device_instance;

    m_set_buffers_done_cb = callback;
    
    source_device_instance = p_drm_buffer_info->device_instance;
    
    if (false == m_is_inplace)
    {
	destination_device_instance = CMDManager::GetDeviceInstance();
    }
    else
    {
	destination_device_instance = p_drm_buffer_info->device_instance;
    }

    XDEBUG_TRACE1_6("srcAddress = 0x%X, srcSize = %lu source_device_instance=%X, "
		    "setting destAddress = 0x%X, destSize = %lu destination_device_instance=%X",
		    p_drm_buffer_info->address, 	      
		    p_drm_buffer_info->size, 	     		    
		    source_device_instance, 
		    m_cmd_buffer_address, 
		    m_cmd_buffer_size,
		    destination_device_instance);

    m_p_drm_client->SetBuffers(
	p_drm_buffer_info->address, 	      
	p_drm_buffer_info->size, 	     
	source_device_instance,
	m_cmd_buffer_address, 
	m_cmd_buffer_size,
	destination_device_instance);

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_PUSH_FILTER::PrepareForSeek(void 			*p_user_data,
				      PREPARE_SEEK_CALLBACK_CB   callback)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareForSeek");
    
    FSM_EVENT event;

    XDEBUG_TRACE1_0("in PrepareForSeek");    
    
    /* signal that in the next read needed, we should send the license, sub_license and IV
       as these things should be sent by the sink filter to the network */
    m_is_during_seek = true;
    /* saving the caller info so we'll be able to use after retrieving the needed info asychronusly from DRM */
    m_preapare_seek_caller.p_user_data = p_user_data;
    m_preapare_seek_caller.callback    = callback;
    

    event.type = E_FSM_EVENT_PREPARE_FOR_SEEK;
    Fsm(&event);

    return;
}
/*---------------------------------------------------------------------------*/
void DRM_PUSH_FILTER::SetDRMErrorHandlingMode(DRM_ERROR_HANDLING_MODE mode)
{
    XDEBUG_DEFINE_FUNC_INFO("SetDRMErrorHandlingMode");
    FSM_EVENT event;
    XDEBUG_TRACE2_1("this=%p. In.", this);
    event.type = E_FSM_EVENT_SET_DRM_ERROR_HANDLING_MODE;
    event.data.drm_error_handling_mode_data.mode = mode;
    Fsm(&event);
}

/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
void DRM_PUSH_FILTER::AttachFilter(_in_ ITEM                 *p_item,
				   _in_ ATTACH_FILTER_TYPE   type,
				   _in_ void                 *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
		    E_ATTACH_SOURCE_PUSH,
		    (MS_SRC_PUSH*)this);
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item,
		    this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
		    E_ATTACH_DEST_PUSH,
		    (MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    p_other_src_push->AttachDest(p_item,
		    this);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
	    break;
    }
    return;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::DetachFilter(_in_ ITEM                 *p_item,
				   _in_ ATTACH_FILTER_TYPE   type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type) {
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
	    MS_ASSERT_ZERO("invalid detach filter type");
	    break;
    }
    return;
}

/*===========================================================================*/
MS_FILTER *DRM_PUSH_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return m_p_attached_src->SrcPushCast2Filter();
}

/*===========================================================================*/
MS_FILTER *DRM_PUSH_FILTER::GetDest(_in_ ITEM         *p_item)
{
    return m_p_attached_dest->DestPushCast2Filter();
}

/*===========================================================================*/
void DRM_PUSH_FILTER::Command(_in_ CMD          *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("Command");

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

/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
void DRM_PUSH_FILTER::AttachDest(_in_ ITEM         *p_item,
				 _in_ MS_DEST_PUSH *p_attached_dest)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushAttachDest");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x, "
		    "p_attached_dest= 0x%x\n", this, p_item,
		    p_attached_dest);

    m_p_attached_dest = p_attached_dest;

    return;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::DetachDest(_in_ ITEM        *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_1("IN  p_item = 0x%x\n", 
		    p_item);

    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;

    return;
}


/*===========================================================================*/
void DRM_PUSH_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
			      _in_ const SRC_CMD        *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");
    SRC_CMD new_command;
    uint32_t temp_address;
    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {

	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    /* copy the given command*/
	    new_command = *p_command;
	    
	    XDEBUG_TRACE1_2("dest pass command with: quantum_size_bytes of %d, , "
			    "required_alignment = %d",
			    p_command->data.read_requirements_info.quantum_size_bytes,
			    p_command->data.read_requirements_info.alignment_bytes);

	    if (p_command->data.read_requirements_info.alignment_bytes > m_required_alignment)
	    {
		XDEBUG_WARN1_2("Dest filter alignment is more strict. changing alignment "
			       "from %d to %d", 
			       m_required_alignment,
			       p_command->data.read_requirements_info.alignment_bytes);

		m_required_alignment = p_command->data.read_requirements_info.alignment_bytes;
	    }

	    new_command.data.read_requirements_info.alignment_bytes = m_required_alignment;


	    /* calc new quantum_size_bytes size and pass to dest */
	    m_quantum_size_bytes = MSUTILS::Lcm(p_command->data.read_requirements_info.quantum_size_bytes,
						m_quantum_size_bytes);
	    
	    new_command.data.read_requirements_info.quantum_size_bytes = m_quantum_size_bytes;

	    XDEBUG_TRACE1_1("new quantum_size_bytes = %d",
			    new_command.data.read_requirements_info.quantum_size_bytes);



	    if (!m_is_inplace)
	    {
		MS_ASSERT(m_cmd_buffer_size >= new_command.data.read_requirements_info.quantum_size_bytes);
		/* Fix the cmd buffer base address and max size according to the quantum 
		   size and alignment address */

		if (!IS_ALIGNED(m_cmd_buffer_address, m_required_alignment))
		{
		    temp_address = (uint32_t)m_cmd_buffer_address & ALIGNMENT_MASK(m_required_alignment);
		    temp_address += m_required_alignment;
		    m_cmd_buffer_offset += (temp_address - (uint32_t)m_cmd_buffer_address); /* m_cmd_buffer_offset is for UPC GPDMA. 
											     The member stands for the absolute offset from the 
											     CMD manager buffer base address */
		    m_cmd_buffer_size -= (temp_address - (uint32_t)m_cmd_buffer_address);
		    m_cmd_buffer_address = (char*)temp_address;
		}

		if (new_command.data.read_requirements_info.quantum_size_bytes != 0x1)
		{
		    m_cmd_buffer_size -= (m_cmd_buffer_size % new_command.data.read_requirements_info.quantum_size_bytes);
		}
		

		XDEBUG_TRACE1_3("m_cmd_buffer_address = %p, m_required_alignment = %d, m_cmd_buffer_size = %d",
				m_cmd_buffer_address, m_required_alignment, m_cmd_buffer_size);
	    }	    

	    /* update max_buffer_size in the command, based on m_cmd_buffer_size */
	    if ((p_command->data.read_requirements_info.max_buffer_size == 0) ||
		(p_command->data.read_requirements_info.max_buffer_size > m_cmd_buffer_size))
	    {
		new_command.data.read_requirements_info.max_buffer_size = m_cmd_buffer_size;
	    }
 
	    XDEBUG_TRACE1_3("passing to source filter: .alignment_bytes = %d, quantum_size_bytes = %d, max_buffer_size = %lu",
			    new_command.data.read_requirements_info.alignment_bytes,
			    new_command.data.read_requirements_info.quantum_size_bytes,
		            new_command.data.read_requirements_info.max_buffer_size);
	    

	    m_p_attached_src->Command(this, &new_command);
	    break;
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_FRAME_DECODED:
	    /* nothing to be done besides passing them on */
	    m_p_attached_src->Command(this, p_command);
	    break;
	case E_SRC_CMD_RANGE_INFO:	    
	    XDEBUG_TRACE1_0("new request on persistent connection, set m_is_first_read = true");
	    m_is_first_read = true;
	    break;
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    /* all the rest should not occur */
	    MS_ASSERT_ZERO("unexpected command");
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

/*===========================================================================*/
void DRM_PUSH_FILTER::QueryProp(
    _in_     MS_DEST_PUSH       *p_caller,
    _in_out_ SRC_PUSH_QUERY     *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
/* passing on to source */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;

	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
/*
 * Invalid query
 */
	    MS_ASSERT_ZERO("Invalid query in DIAGNOSTIC");
	    break;
    }
    return;

}


/*===========================================================================*/
void DRM_PUSH_FILTER::DataWasRead(_in_ MS_DEST_PUSH *p_caller,
				  _in_ MS_STATUS ms_status,
				  _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
{
    FSM_EVENT event;
    event.type = E_FSM_EVENT_DATA_WAS_READ;
    event.data.data_was_read_data.p_info = p_info;
    event.data.data_was_read_data.ms_status = ms_status;
    Fsm(&event);
}


/*===========================================================================*/
void DRM_PUSH_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
			  _in_ XULONG num_bytes)
{
    /* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;

}

/*===========================================================================*/
void DRM_PUSH_FILTER::EmptyBuffersDone(_in_ MS_DEST_PUSH *p_caller,
				       _in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushEmptyBuffersDone");
    XDEBUG_TRACE3_0("");

/* send event up stream */
    m_p_attached_src->EmptyBuffersDone(this, ms_status);
}

/*===========================================================================*/
MS_FILTER *DRM_PUSH_FILTER::SrcPushCast2Filter()
{
    return this;
}


/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
void DRM_PUSH_FILTER::AttachSource(
    _in_ ITEM           *p_item,
    _in_ MS_SRC_PUSH    *p_src)
{
    m_p_attached_src = p_src;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::DetachSource(
    _in_ ITEM           *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::Command(
    _in_ MS_SRC_PUSH    *p_caller,
    _in_ const DEST_CMD *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    /*
      first pass the command ownwards
       better to do this before handling the command so that
       we will not get events related to the status before the command
       after we chagned our status
    */
    m_p_attached_dest->Command(this, p_command);

    switch (p_command->tag)
    {
	case E_DEST_CMD_SET_SPEED_TAG:
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
 	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STREAMING_MODE:
	case E_DEST_CMD_STEP_IFRAME:
	    /* ignore */
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;

}

/*===========================================================================*/
void DRM_PUSH_FILTER::ReadNeeded(_in_ MS_SRC_PUSH *p_caller,
				 _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    FSM_EVENT event;
    event.type = E_FSM_EVENT_READ_NEEDED;
    event.data.read_needed_data.p_info = p_info;
    Fsm(&event);
}

/*===========================================================================*/
void DRM_PUSH_FILTER::QueryProp(   _in_ MS_SRC_PUSH              *p_caller,
				   _in_out_   DEST_QUERY        *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");
    uint32_t temp_address;

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_MAX_SPEED:
            /*
             * Forward the query.
             */
            m_p_attached_dest->QueryProp(this, p_query);
            break;
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
            /*
             * Forward the query.
             */
            m_p_attached_dest->QueryProp(this, p_query);

	    XDEBUG_TRACE1_2("src retrun quantum size = %d, alignment = 0x%X",
			    p_query->data.read_requirements_data.quantum_size_bytes,
			    p_query->data.read_requirements_data.alignment_bytes);

	    if (p_query->data.read_requirements_data.alignment_bytes > m_required_alignment)
	    {
		m_required_alignment = p_query->data.read_requirements_data.alignment_bytes;
	    }
	    else
	    {
		p_query->data.read_requirements_data.alignment_bytes = m_required_alignment;
	    }



	    m_quantum_size_bytes = 
		MSUTILS::Lcm(p_query->data.read_requirements_data.quantum_size_bytes,
						m_quantum_size_bytes);
	    p_query->data.read_requirements_data.quantum_size_bytes = m_quantum_size_bytes;

	    XDEBUG_TRACE1_2("new parameters: quantum size = %d, alignment = 0x%X",
			    p_query->data.read_requirements_data.quantum_size_bytes,
			    p_query->data.read_requirements_data.alignment_bytes);

	    if (!m_is_inplace)
	    {
		/* Fix the cmd buffer base address and max size according to the quantum 
		   size and alignment address */

		if (!IS_ALIGNED(m_cmd_buffer_address, m_required_alignment))
		{
		    temp_address = (uint32_t)m_cmd_buffer_address & ALIGNMENT_MASK(m_required_alignment);
		    temp_address += m_required_alignment;
		    m_cmd_buffer_offset += (temp_address - (uint32_t)m_cmd_buffer_address); /* m_cmd_buffer_offset is for UPC GPDMA. 
											     The member stands for the absolute offset from the 
											     CMD manager buffer base address */
		    m_cmd_buffer_size -= (temp_address - (uint32_t)m_cmd_buffer_address);
		    m_cmd_buffer_address = (char*)temp_address;
		}

		if (p_query->data.read_requirements_data.quantum_size_bytes != 0x1)
		{
		    m_cmd_buffer_size -= (m_cmd_buffer_size % p_query->data.read_requirements_data.quantum_size_bytes);
		}
		

		XDEBUG_TRACE1_3("m_cmd_buffer_address = %p, m_required_alignment = %d, m_cmd_buffer_size = %d",
				m_cmd_buffer_address, m_required_alignment, m_cmd_buffer_size);
	    }	    


            break;
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
            /*
             * Forward the query.
             */
            m_p_attached_dest->QueryProp(this, p_query);
            break;
        case E_DEST_QUERY_TAG_FILE_SIZE:
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid query");
            break;
    }
    
    return;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::EmptyBuffers(MS_SRC_PUSH* p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}


/*===========================================================================*/
void DRM_PUSH_FILTER::CancelReadNeeded(
    _in_ MS_SRC_PUSH *p_caller)
{
    FSM_EVENT event;
    event.type = E_FSM_EVENT_CANCEL_READ_NEEDED;
    Fsm(&event);
}


/*===========================================================================*/
MS_FILTER *DRM_PUSH_FILTER::DestPushCast2Filter()
{
    return this;
}


/*<<<<<<<<<<<<<<<<<<<<<<<< class private static functions >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/

/*<<<<<<<<<<<<<<<<<<<<<<<< class private methods >>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
void DRM_PUSH_FILTER::SetFsmState(_in_ FSM_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");
    XDEBUG_TRACE1_2("from %s, to %s",
		    DrmStateToString(m_state),
		    DrmStateToString(state));
    
    m_state = state;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::Fsm(_in_ FSM_EVENT *p_event)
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
	case E_FSM_EVENT_READ_NEEDED:
	    HandleReadNeededEvent(p_event->data.read_needed_data.p_info);
	    break;
	case E_FSM_EVENT_DATA_WAS_READ:
	    HandleDataWasReadEvent(&p_event->data.data_was_read_data);
	    break;
	case E_FSM_EVENT_DRM_CHUNK_PROCESSED:
	    HandleDRMChunkProcessedEvent(p_event->data.drm_chunk_processed_data);
	    break;
	case E_FSM_EVENT_GOT_INFO:
	    HandleGotDrmInfoEvent(p_event->data.got_drm_info_data.ms_status);
	    break;
	case E_FSM_EVENT_CANCEL_READ_NEEDED:
	    HandleCancelReadNeededEvent();
	    break;
	case E_FSM_EVENT_GET_INFO_OUT_OF_BAND:
	    HandleGetDRMInfoOutBand(p_event->data.get_drm_info_out_of_band_data);
	    break;
	case E_FSM_EVENT_PREPARE_FOR_SEEK:
	    HandlePrepareForSeek();
	    break;
	case E_FSM_EVENT_SET_DRM_ERROR_HANDLING_MODE:
	    HandleSetErrorHandlingMode(p_event->data.drm_error_handling_mode_data);
	    break;
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Unexpected event");
	    break;
    }
}


/*===========================================================================*/
void DRM_PUSH_FILTER::HandleDRMClientNotifyEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMClientNotifyEvent");
    XDEBUG_TRACE1_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PREPARING_FOR_SEEK:
	case E_FSM_STATE_PASS_THROUGH:
	case E_FSM_STATE_WAITING_READ_NEEDED:
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO:
	case E_FSM_STATE_GETTING_NEW_INFO_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	    XDEBUG_WARN1_0("got error from MS_DRM");
	    break;
	case E_FSM_STATE_ERROR:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}


/*===========================================================================*/
void DRM_PUSH_FILTER::HandleDataWasReadEvent(_in_ DATA_WAS_READ_DATA *p_dwr_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");
    XDEBUG_TRACE2_0("In");

    /* this member will be used for DLNA error handleing */
    m_is_first_read = false;

    switch (m_state)
    {	
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_FSM_STATE_CANCELING_READ_NEEDED:

	    if(m_is_iv_needed == true)
	    {
		/* copy the next IV into the current IV buffre to be used for the next push cycle */
		memcpy(m_current_iv_buffer,
		       m_next_iv_buffer,
		       16);
	    }
	    
	    
	    if ((p_dwr_data->ms_status == MS_STATUS_OK) && 
		(XFALSE == p_dwr_data->p_info->processing_done))
	    {
		MS_ASSERT_ZERO("Cannot handle processing_done==XFALSE. ignoring");
	    }
	    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
	    m_p_attached_src->DataWasRead(this, p_dwr_data->ms_status, p_dwr_data->p_info);
	    break;

	case E_FSM_STATE_PASS_THROUGH:
	    m_p_attached_src->DataWasRead(this, p_dwr_data->ms_status, p_dwr_data->p_info);
	    break;

	case E_FSM_STATE_WAITING_READ_NEEDED:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_GETTING_NEW_INFO:
	case E_FSM_STATE_GETTING_NEW_INFO_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PREPARING_FOR_SEEK:
	case E_FSM_STATE_ERROR:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");
    XULONG   			 aligned_split_point;
    char 			*dest_address;
    char 			*src_address;
    uint32_t 			 length;
    uint32_t 			 garbage_before;
    uint32_t 			 garbage_after;
    SRC_PUSH_DATA_WAS_READ_INFO  empty_data_was_read_info;
    bool                         should_flush_cmd_buff = false;
    
    XDEBUG_TRACE2_0("In");
    
    switch (m_state)
    {
	case E_FSM_STATE_WAITING_READ_NEEDED:
	    
	    memcpy(&m_cached_read_needed,
		   p_info,
		   sizeof(DEST_PUSH_READ_NEEDED_INFO));
	    if ((false == m_is_inplace) && (m_num_operations != DRM_CLIENT::E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS))
	    {
		/* If the CMD buffer is too small, then fix the request params to fit the size */
		if (m_cmd_buffer_size < 
                    DESTINATION_HEADER_GET_TOTAL_BYTES(m_cached_read_needed.header))
		{
		    /* split the header according to m_cmd_buffer_size rounded down to packet size (CQ1100617) */
		    aligned_split_point = m_cmd_buffer_size - (m_cmd_buffer_size % MPEG_PACKET_SIZE);
		    XDEBUG_TRACE1_3("Splitting header since total bytes is greater than cmd buffer."
				    "m_cmd_buffer_size=%d, total_bytes = %d, split point (packet aligned) = %d",
				    m_cmd_buffer_size,
				    DESTINATION_HEADER_GET_TOTAL_BYTES(m_cached_read_needed.header), aligned_split_point);
		    MSUTILS::SplitHeader(&m_cached_read_needed.header,
					 MPEG_PACKET_SIZE,
					 aligned_split_point,
					 &m_cached_read_needed.header,
					 NULL);
		}
		
		/* The address of m_cached_read_needed.header.p_src should be the address of the 
		   cmd buffer, as it will be sent to the dest filter afterwards */
		m_cached_read_needed.header.p_src = m_cmd_buffer_address;
		src_address = p_info->header.p_src;
		dest_address = m_cmd_buffer_address;
		should_flush_cmd_buff = m_should_flush_cmd_before_dma;
	    }
	    else
	    {
		src_address = m_cached_read_needed.header.p_src;
		dest_address = m_cached_read_needed.header.p_src;
		should_flush_cmd_buff = false;
	    }
	    
	    if (!IS_ALIGNED(m_cached_read_needed.header.num_bytes, m_required_alignment))
	    {
		if (m_cached_read_needed.header.is_end_of_file == XTRUE)
		{
		    /* In that case the chunk will be trimmed to fit the quantume size.
		       This is an expected scenario, as indexing_sync is uncapable of trimming 
		       the last chunk, yet. 
		       The other case is not expected and will be caught by the concrete DRM object. */
		    length = (m_cached_read_needed.header.num_bytes) & ~(m_required_alignment - 1);
		    XDEBUG_WARN1_2("Trimming chunk length to fit required alignment. original = %d, current = %d",
				   m_cached_read_needed.header.num_bytes,
				   length);
		    if (length == 0)
		    {
			XDEBUG_WARN1_0("Last chunk smaller than required alignment. memsetting the chunk and pushing forward (NO DRM PROCESS)");
			memset(src_address, 0x0, m_cached_read_needed.header.num_bytes);
			SetFsmState(E_FSM_STATE_WAITING_DATA_WAS_READ);
			m_p_attached_dest->ReadNeeded(this, &m_cached_read_needed);			
			break;
		    }
		}
		else
		{
		    XDEBUG_ERR1_1("Cannot trim chunk length to fit quantum size. chunk length = %d",
				  m_cached_read_needed.header.num_bytes);
		    length = m_cached_read_needed.header.num_bytes;
		}
	    }
	    else
	    {
		length = m_cached_read_needed.header.num_bytes;
	    }
	    
	    if (length != 0)
	    {		
		/* Common case */ 
		SetFsmState(E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK);

		MSUTILS::GetSrcGarbageBytesFromHeader(&m_cached_read_needed.header,
						      &garbage_before,
						      &garbage_after);
		ProcessChunk(src_address, 
			     dest_address, 
			     length,
			     should_flush_cmd_buff,
			     (uint8_t*)m_next_iv_buffer,
			     garbage_before,
			     garbage_after);
	    }
	    else
	    {
		XDEBUG_WARN1_1("this=%p. Skipping DRM operation and returning DataWasRead as the calulated size for the opertaion is zero", this);
		memset(&empty_data_was_read_info, 0, sizeof(empty_data_was_read_info));
		empty_data_was_read_info.processing_done = XTRUE;
            /* Note: the filter remians in the same state,E_FSM_STATE_WAITING_READ_NEEDED */
		m_p_attached_src->DataWasRead(this, MS_STATUS_OK, &empty_data_was_read_info);
	    }			 	    
	    break;

	case E_FSM_STATE_PASS_THROUGH:
	    m_p_attached_dest->ReadNeeded(this, p_info);	
	    break;

	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO:
	case E_FSM_STATE_GETTING_NEW_INFO_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PREPARING_FOR_SEEK:
	case E_FSM_STATE_ERROR:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleCancelReadNeededEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadNeededEvent");
    XDEBUG_TRACE2_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	    SetFsmState(E_FSM_STATE_CANCELING_READ_NEEDED);
	    m_p_attached_dest->CancelReadNeeded(this);
	    break;

	case E_FSM_STATE_PASS_THROUGH:
	    /* trust source- it knows ot state and will pass cancel only when needed */
	    m_p_attached_dest->CancelReadNeeded(this);
	    break;
	    
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO:
	case E_FSM_STATE_GETTING_NEW_INFO_AUX:
	    SetFsmState(E_FSM_STATE_CANCELING_READ_NEEDED);	   
	    break;
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PREPARING_FOR_SEEK:
	case E_FSM_STATE_WAITING_READ_NEEDED:	    	    
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	case E_FSM_STATE_ERROR:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleDRMChunkProcessedNoError(
    _in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMChunkProcessedNoError");
    MS_STATUS 	ms_status = MS_STATUS_OK;
    char * 	src_address; 
    char * 	dest_address; 
    uint32_t 	length;
    uint32_t 	garbage_before;
    uint32_t 	garbage_after;
    bool        should_flush_cmd_buff = false;

    XDEBUG_TRACE2_0("In");
    if (m_state == E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK)
    {
	if (m_cached_read_needed.header.num_bytes_aux > 0)
	{
	    if ((false == m_is_inplace) && (m_num_operations != DRM_CLIENT::E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS))
	    {
		/* Copy the address of the source aux buffer as we need to reset it before calling to ProcessChunk */
		src_address = m_cached_read_needed.header.p_src_aux;
		dest_address = (m_cmd_buffer_address + m_cached_read_needed.header.num_bytes);			
		
		/* Set the address of the aux buffer in m_cached_read_needed to be the curresponding address 
		   of the cnd buffer */
		m_cached_read_needed.header.p_src_aux = m_cmd_buffer_address + m_cached_read_needed.header.num_bytes;
		should_flush_cmd_buff = m_should_flush_cmd_before_dma;
	    }
	    else
	    {
		src_address = m_cached_read_needed.header.p_src_aux;
		dest_address = m_cached_read_needed.header.p_src_aux;
                should_flush_cmd_buff = false;
	    }
	    
	    if (!IS_ALIGNED(m_cached_read_needed.header.num_bytes_aux, m_required_alignment))
	    {
		if (m_cached_read_needed.header.is_end_of_file == XTRUE)
		{
		    /* In that case the chunk will be trimmed to fit the quantume size.
		       This is an expected scenario, as indexing_sync is uncapable of trimming 
		       the last chunk, yet. 
		       The other case is not expected and will be caught by the concrete DRM object. */
		    length = (m_cached_read_needed.header.num_bytes_aux) & ~(m_required_alignment - 1);
		    XDEBUG_WARN1_2("Trimming chunk length to fit quantum size. original = %d, current = %d",
				   m_cached_read_needed.header.num_bytes_aux,
				   length);
		}
		else
		{
		    XDEBUG_ERR1_1("Cannot trim chunk length to fit quantum size. chunk length = %d",
				  m_cached_read_needed.header.num_bytes_aux);
		    length = m_cached_read_needed.header.num_bytes_aux;
		}
	    }
	    else
	    {
		length = m_cached_read_needed.header.num_bytes_aux;
	    }
	    
	    if (length != 0)
	    {
		/* Common case */
		SetFsmState(E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX);
		
		MSUTILS::GetAuxGarbageBytesFromHeader(&m_cached_read_needed.header,
						      &garbage_before,
						      &garbage_after);		
		ProcessChunk(src_address,
			     dest_address, 
			     length,
			     should_flush_cmd_buff,
			     (uint8_t*)m_next_iv_buffer,
			     garbage_before,
			     garbage_after);
	    }	    
	    else
	    {
		XDEBUG_WARN1_1("this=%p. Skipping DRM operation for the aux buffer and issuing ReadNeeded as the calulated size for the opertaion is zero", this);
		/* Split the header as the auxilary buffer will not be processed */
		MSUTILS::SplitHeader(&m_cached_read_needed.header,
				 MPEG_PACKET_SIZE,
				 m_cached_read_needed.header.num_bytes,
				 &m_cached_read_needed.header,
				     NULL);
		ms_status = MS_STATUS_OK;
		SetFsmState(E_FSM_STATE_WAITING_DATA_WAS_READ);
		m_p_attached_dest->ReadNeeded(this, &m_cached_read_needed);			
	    }
	    
	}
	else
	{
	    ms_status = MS_STATUS_OK;
	    SetFsmState(E_FSM_STATE_WAITING_DATA_WAS_READ);
	    /* pass RN to the following filter */
	    SendReadNeededRequest(&m_cached_read_needed);
	}
    }
    else
    {
	/* m_state == E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX */
	SetFsmState(E_FSM_STATE_WAITING_DATA_WAS_READ);
	/* pass RN to the following filter */
	SendReadNeededRequest(&m_cached_read_needed);						
    } 
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleDRMChunkProcessedNewInfo(
    _in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMChunkProcessedNewInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_status = MS_STATUS_OK;
    if (m_state == E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK)
    {
	SetFsmState(E_FSM_STATE_GETTING_NEW_INFO);
    }
    else if(m_state == E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX)
    {
	SetFsmState(E_FSM_STATE_GETTING_NEW_INFO_AUX);
    }
    else
    {
	MS_ASSERT_ZERO("Invalid state for this action");
    }
    
    if (drm_chunk_processed_data.op_status == DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX)
    {
	m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_INVALID; /* 0x0 */
	if(m_license_info_type & E_DRM_INFO_TYPE_SUB_LICENSE)
	{
	    m_current_drm_info_operation_bitmask |= E_DRM_INFO_TYPE_SUB_LICENSE;
	}
	if(m_license_info_type & E_DRM_INFO_TYPE_DTCP_HEADER)
	{
	    m_current_drm_info_operation_bitmask |= E_DRM_INFO_TYPE_DTCP_HEADER;
	}
    }
    else if(drm_chunk_processed_data.op_status == DRM_CLIENT::MS_DRM_STATUS_NEW_LICENSE)
    {
    if(true == m_is_raw_license_required)
    {
	m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_RAW_LICENSE;
    }
    else
    {
	m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_INVALID; /* 0x0 */
    }
    }
    else if(drm_chunk_processed_data.op_status == DRM_CLIENT::MS_DRM_STATUS_NEW_INDEX_AND_LICENSE)
    {
	m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_SUB_LICENSE;
    if(true == m_is_raw_license_required)
    {
	m_current_drm_info_operation_bitmask |= E_DRM_INFO_TYPE_RAW_LICENSE;
    }
    }
    else if (drm_chunk_processed_data.op_status == DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX)
    {
	XDEBUG_WARN1_0(" we are in authentication error case");
	m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_SUB_LICENSE;
    }
    
    
    /* the size params are in/out params of the GetDrmInfoByType so we have to set it before the call with the max sizes */
    m_drm_info_buffers.raw_license_buf_size = m_raw_license_buffer_size;
    m_drm_info_buffers.sub_license_buf_size = DRM_CLIENT_SUBLICENSE_INDEX_LEN;
    
    m_p_drm_client->GetDrmInfoByType(m_current_drm_info_operation_bitmask, 
				     &m_drm_info_buffers);    
}
/*===========================================================================*/
void DRM_PUSH_FILTER::HandleDRMChunkProcessedAuthError(
    _in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMChunkProcessedAuthError");
    switch(m_drm_error_handling_mode)
    {
	
	case DRM_ERROR_HANDLING_MODE_IGNORE_AUTHORIZATION_ERROR:
	    HandleDRMChunkProcessedNoError(drm_chunk_processed_data);
	    break;
	case DRM_ERROR_HANDLING_MODE_FAIL_STREAMING_AUTHORIZATION_ERROR:
	    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
	    m_p_attached_src->DataWasRead(this,MS_STATUS_DRM_AUTH_ERROR,NULL);
	    break;
	case DRM_ERROR_HANDLING_MODE_DLNA_AUTHORIZATION_ERROR:
	    HandleDRMChunkProcessedAuthError_DLNA(drm_chunk_processed_data);
	    break;
	case DRM_ERROR_HANDLING_MODE_FAIL_ALL_AUTHORIZATION_ERROR:	    
	case DRM_ERROR_HANDLING_MODE_INVALID:
	case DRM_ERROR_HANDLING_MODE_LAST:
	    MS_ASSERT_ZERO("Unexpected DRM error handling mode");
	    break;
    }

}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleDRMChunkProcessedAuthErrorNewIndex(
    _in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMChunkProcessedAuthErrorNewIndex");
    switch(m_drm_error_handling_mode)
    {
	
	case DRM_ERROR_HANDLING_MODE_IGNORE_AUTHORIZATION_ERROR:
	    HandleDRMChunkProcessedNewInfo(drm_chunk_processed_data);
	    break;
	case DRM_ERROR_HANDLING_MODE_FAIL_STREAMING_AUTHORIZATION_ERROR:
	    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
	    m_p_attached_src->DataWasRead(this,MS_STATUS_DRM_AUTH_ERROR,NULL);
	    break;
	case DRM_ERROR_HANDLING_MODE_DLNA_AUTHORIZATION_ERROR:
	    HandleDRMChunkProcessedAuthError_DLNA(drm_chunk_processed_data);
	    break;
	case DRM_ERROR_HANDLING_MODE_FAIL_ALL_AUTHORIZATION_ERROR:	    
	case DRM_ERROR_HANDLING_MODE_INVALID:
	case DRM_ERROR_HANDLING_MODE_LAST:
	    MS_ASSERT_ZERO("Unexpected DRM error handling mode");
	    break;
    }

}

void DRM_PUSH_FILTER::HandleDRMChunkProcessedAuthError_DLNA(
    _in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMChunkProcessedAuthError_DLNA");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    XDEBUG_TRACE1_0("in");    

    if(m_is_first_read)
    {
	XDEBUG_WARN1_0("Got DRM AUTH error, before sending reply to the DLNA client. return DataWasRead with MS_STATUS_DRM_AUTH_ERROR");
	/* This will trigger item to raise MSSI. On Close stage netdest will send 403 error responses to the client */
	SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
	m_p_attached_src->DataWasRead(this,MS_STATUS_DRM_AUTH_ERROR,NULL);
    }
    else if(DESTINATION_HEADER_IS_FILE_DONE(m_cached_read_needed.header) || /* EOF/BOF/EOC */
	   (m_cached_read_needed.header.is_end_of_chunk = XTRUE))
    {
	XDEBUG_WARN1_0("Got DRM AUTH error,and EOF/BOF/EOC flag. set ignore_data = true and sent id to dest. netdest will treat it like a normal EOF");
	SetFsmState(E_FSM_STATE_WAITING_DATA_WAS_READ);
	m_cached_read_needed.header.ignore_data = XTRUE;
	/* pass RN to the following filter */
	SendReadNeededRequest(&m_cached_read_needed);		
    }
    else
    {
	XDEBUG_WARN1_0("Got DRM AUTH error, while streaming. discarding the data. return DataWasRead with MS_STATUS_OK");
	SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);

	/* create the data was read info to discarde all the data*/
	data_was_read_info.processing_done = XTRUE;
	data_was_read_info.bytes_read = DESTINATION_HEADER_GET_TOTAL_BYTES(m_cached_read_needed.header);
	
	/* send DataWasRead */
	m_p_attached_src->DataWasRead(this,
				      MS_STATUS_OK,
				      &data_was_read_info);

    }
}


/*===========================================================================*/
void DRM_PUSH_FILTER::HandleDRMChunkProcessedEvent(
    _in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMChunkProcessedEvent");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;  /* wil be used for data was read in case of canceling state */
    
    XDEBUG_TRACE2_0("In");

    if((m_is_iv_needed == true) && (drm_chunk_processed_data.p_iv != NULL))
    {
	/* copying the iv for the next chunk process */
	memcpy(m_next_iv_buffer,
	       drm_chunk_processed_data.p_iv,
	       16);
    }
    
    switch (m_state)
    {
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:

	    switch(drm_chunk_processed_data.op_status)
	    {
		case DRM_CLIENT::MS_DRM_STATUS_OK:
		    HandleDRMChunkProcessedNoError(drm_chunk_processed_data);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR: /* Authentication errors are being ignored by drm_push */
		    HandleDRMChunkProcessedAuthError(drm_chunk_processed_data);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX: /* Authentication errors are being ignored by drm_push */
		    HandleDRMChunkProcessedAuthErrorNewIndex(drm_chunk_processed_data);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_LICENSE:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_INDEX_AND_LICENSE:	    
		    HandleDRMChunkProcessedNewInfo(drm_chunk_processed_data);		    
		break;
		case DRM_CLIENT::MS_DRM_STATUS_HW_ERROR:
		    XDEBUG_WARN1_0("DRM operation failed, HW error");
		    m_p_attached_src->DataWasRead(this, MS_STATUS_DRM_HW_ERROR, NULL);
		    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_ERROR:
		    XDEBUG_WARN1_0("DRM operation failed");
		    m_p_attached_src->DataWasRead(this,MS_STATUS_ERROR, NULL);
		    /* AKATZ - should we enter error state?? */
		    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_LAST:
		    MS_ASSERT_ZERO("Unexpected status");
		    break;		    
	    }
	    break;
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	    switch(drm_chunk_processed_data.op_status)
	    {
		case DRM_CLIENT::MS_DRM_STATUS_OK:
		    HandleDRMChunkProcessedNoError(drm_chunk_processed_data);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR: /* Authentication errors are being ignored by drm_push */
		    HandleDRMChunkProcessedAuthError(drm_chunk_processed_data);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_LICENSE:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_INDEX_AND_LICENSE:
		    HandleDRMChunkProcessedNewInfo(drm_chunk_processed_data);
		    break;
/* Authentication errors are being ignored by drm_push */
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX: 
		    HandleDRMChunkProcessedAuthErrorNewIndex(drm_chunk_processed_data);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_HW_ERROR:
		    XDEBUG_WARN1_0("DRM operation failed, HW error");
		    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
		    m_p_attached_src->DataWasRead(this,MS_STATUS_DRM_HW_ERROR, NULL);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_ERROR:
		    XDEBUG_WARN1_0("DRM operation failed");
		    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
		    m_p_attached_src->DataWasRead(this,MS_STATUS_ERROR, NULL);
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_LAST:
		    MS_ASSERT_ZERO("Unexpected status");
		    break;		    
	    }
	    break;
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	    /* cancel read needed request was issued, just return an empty data was read */
	    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
	    memset(&data_was_read_info, 0, sizeof(data_was_read_info));
	    data_was_read_info.processing_done = XTRUE; 
	    m_p_attached_src->DataWasRead(this,
					  MS_STATUS_OK,
					  &data_was_read_info);
	    break;
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PREPARING_FOR_SEEK:
	case E_FSM_STATE_PASS_THROUGH:
	case E_FSM_STATE_WAITING_READ_NEEDED:
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_FSM_STATE_GETTING_NEW_INFO:
	case E_FSM_STATE_GETTING_NEW_INFO_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
	case E_FSM_STATE_ERROR:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
    return;    
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleGotDrmInfoEvent(MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGotDrmInfoEvent");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;  /* wil be used for data was read in case of canceling state */

    XDEBUG_TRACE2_0("In");

    switch (m_state)
    {
        case E_FSM_STATE_GETTING_NEW_INFO:
            /* ignoring aux */
            XDEBUG_TRACE1_0("Ignoring aux. removing the aux from DCH, since we got new info (index) on the src buffer");
	    MSUTILS::RemoveAuxFromHeader(&m_cached_read_needed.header);

            /* The case is planned to continue to the next case!!! */
        case E_FSM_STATE_GETTING_NEW_INFO_AUX:
            MS_ASSERT(ms_status == MS_STATUS_OK);
            /* Ignoring MSM_INDEXER ==> Add the new sublicense 
               index to the DEST_CONTENT_HEADER */


            if(m_current_drm_info_operation_bitmask & E_DRM_INFO_TYPE_SUB_LICENSE)
            {		
                m_cached_read_needed.header.drm_info.sub_license_info.is_valid = XTRUE;
                m_cached_read_needed.header.drm_info.sub_license_info.length   = m_drm_info_buffers.sub_license_buf_size;

                memcpy(m_cached_read_needed.header.drm_info.sub_license_info.info, 
                        (uint8_t*)m_drm_info_buffers.p_sub_license_buf,
                        m_drm_info_buffers.sub_license_buf_size);		
            }

            if(m_current_drm_info_operation_bitmask & E_DRM_INFO_TYPE_RAW_LICENSE)
            {
                m_cached_read_needed.header.drm_info.raw_license_info.is_valid = XTRUE;
                m_cached_read_needed.header.drm_info.raw_license_info.p_buf    = (uint8_t*)m_p_raw_license_buffer; 		    
                m_cached_read_needed.header.drm_info.raw_license_info.length   = m_drm_info_buffers.raw_license_buf_size;		
            }

            if(m_current_drm_info_operation_bitmask & E_DRM_INFO_TYPE_DTCP_HEADER)
            {
                m_cached_read_needed.header.drm_info.dtcp_header_info.is_valid = XTRUE;
                m_cached_read_needed.header.drm_info.dtcp_header_info.p_buf    = (uint8_t*)m_drm_info_buffers.p_dtcp_header_buf;
                m_cached_read_needed.header.drm_info.dtcp_header_info.length   = m_drm_info_buffers.dtcp_header_buf_size;
                XDEBUG_TRACE1_1("Got new DTCP header. length=%d header buffer:",m_drm_info_buffers.dtcp_header_buf_size);
            }


            SetFsmState(E_FSM_STATE_WAITING_DATA_WAS_READ);
            /* pass RN to the following filter */
            SendReadNeededRequest(&m_cached_read_needed);
            break;
        case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
            XDEBUG_TRACE1_2("this = %p, user_data = %p. Calling the caller of GetDRMInfo",
                    this,
                    m_drm_info_caller.user_data);

            m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_INVALID;
            SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
            if (m_drm_info_caller.callback != NULL) /* Sanity check */
            {
                m_drm_info_caller.callback(m_drm_info_caller.user_data,
                        m_drm_info_buffers.p_raw_license_buf,
                        m_drm_info_buffers.raw_license_buf_size,
                        m_drm_info_buffers.p_sub_license_buf,		       
                        m_drm_info_buffers.sub_license_buf_size,
                        MS_STATUS_OK);
            }
            else
            {
                MS_ASSERT_ZERO("m_drm_info_caller.callback == NULL");
            }
            break;
        case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
            XDEBUG_TRACE1_2("this = %p, user_data = %p. Calling the caller of GetDRMInfo",
                    this,
                    m_drm_info_caller.user_data);

            m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_INVALID;
            SetFsmState(E_FSM_STATE_PASS_THROUGH);

            if (m_drm_info_caller.callback != NULL) /* Sanity check */
            {
                m_drm_info_caller.callback(m_drm_info_caller.user_data,
                        m_drm_info_buffers.p_raw_license_buf,
                        m_drm_info_buffers.raw_license_buf_size,
                        m_drm_info_buffers.p_sub_license_buf,
                        m_drm_info_buffers.sub_license_buf_size,
                        MS_STATUS_OK);
            }
            else
            {
                MS_ASSERT_ZERO("m_drm_info_caller.callback == NULL");
            }
            break;
        case E_FSM_STATE_PASS_THROUGH:

            if(m_is_performing_job == true)
            {

                m_p_item->JobDone(MS_JOB_ID_GET_DRM_INFO,
                        ms_status);	    

                m_is_performing_job = false;

            }

            break;

        case E_FSM_STATE_WAITING_READ_NEEDED:

            /* info from DRM during E_FSM_STATE_WAITING_READ_NEEDED state is expected only 
               during performing the MS_JOB_GET_DRM_INFO job */
            MS_ASSERT((m_is_performing_job == true) && 
                    (m_current_drm_info_operation_bitmask & E_DRM_INFO_TYPE_IV));


            m_is_performing_job = false;

            MS_ASSERT(ms_status == MS_STATUS_OK);

            /* for the first time the current and next IVs are the same */
            memcpy(m_next_iv_buffer,
                    m_current_iv_buffer,
                    16);

            m_p_item->JobDone(MS_JOB_ID_GET_DRM_INFO,
                    ms_status);	    
            break;
        case E_FSM_STATE_PREPARING_FOR_SEEK:

            MS_ASSERT((m_preapare_seek_caller.callback != NULL) &&
                    (m_current_drm_info_operation_bitmask & E_DRM_INFO_TYPE_IV));

            /* after seek the  current and next IVs are the same */
            memcpy(m_next_iv_buffer,
                    m_current_iv_buffer,
                    16);	   	    

            SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);

            if(m_preapare_seek_caller.callback != NULL)
            {
                m_preapare_seek_caller.callback(m_preapare_seek_caller.p_user_data, 
                        MS_STATUS_OK);
            }

            m_preapare_seek_caller.callback = NULL;	    
            break;

        case E_FSM_STATE_CANCELING_READ_NEEDED:
            /* cancel read needed request was issued, just return an empty data was read */
            SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
            memset(&data_was_read_info, 0, sizeof(data_was_read_info));
	    data_was_read_info.processing_done = XTRUE;
            m_p_attached_src->DataWasRead(this,
                    MS_STATUS_OK,
                    &data_was_read_info);
            break;

        case E_FSM_STATE_IDLE:
        case E_FSM_STATE_WAITING_DATA_WAS_READ:
        case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
        case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
        case E_FSM_STATE_ERROR:
        case E_FSM_STATE_INVALID:
        case E_FSM_STATE_LAST:
            MS_ASSERT_ZERO("Event at unexpected state");
            break;
    }

    /* clearing the info operation bitmask for the next time info will be retrieved form DRM */
    m_current_drm_info_operation_bitmask = 0;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::SendReadNeededRequest(DEST_PUSH_READ_NEEDED_INFO  *p_read_needed_info)
{
    XDEBUG_DEFINE_FUNC_INFO("SendReadNeededRequest");

    if((m_is_iv_needed == true) && (m_was_first_iv_sent == XFALSE))
    {
	XDEBUG_TRACE1_0("adding IV to the dest content header");

	m_was_first_iv_sent = XTRUE;
	/* adding the iv to the dest content header in case it's neede to be 
	   sent to a remote client */
	p_read_needed_info->header.drm_info.iv_info.is_valid = XTRUE;
	p_read_needed_info->header.drm_info.iv_info.p_buf    = (uint8_t*)m_current_iv_buffer;
	p_read_needed_info->header.drm_info.iv_info.length   = 16;
    }
    else if((m_is_iv_needed == true)/*cbc*/ && (m_is_during_seek == true))
    {
	/* clearing.. */
	m_is_during_seek = false;
	
	XDEBUG_TRACE1_0("fisrt read neeeded after seek, adding IV, license and license info to the dest content header");
		
	/* adding the iv to the dest content header as it should be sent to a remote client */
	p_read_needed_info->header.drm_info.iv_info.is_valid = XTRUE;
	p_read_needed_info->header.drm_info.iv_info.p_buf    = (uint8_t*)m_current_iv_buffer;
	p_read_needed_info->header.drm_info.iv_info.length   = 16;
	
	/* adding the sub license to the dest content header as it should be sent to a remote client */
	p_read_needed_info->header.drm_info.sub_license_info.is_valid = XTRUE;
	p_read_needed_info->header.drm_info.sub_license_info.length   = m_drm_info_buffers.sub_license_buf_size;	

	memcpy(p_read_needed_info->header.drm_info.sub_license_info.info, 
	       (uint8_t*)m_drm_info_buffers.p_sub_license_buf,
	       m_drm_info_buffers.sub_license_buf_size);		
    
	/* adding the license to the dest content header as it should be sent to a remote client */
	p_read_needed_info->header.drm_info.raw_license_info.is_valid = XTRUE;
	p_read_needed_info->header.drm_info.raw_license_info.p_buf    = (uint8_t*)m_p_raw_license_buffer;
	p_read_needed_info->header.drm_info.raw_license_info.length   = m_drm_info_buffers.raw_license_buf_size;			   	
    }
    
    m_p_attached_dest->ReadNeeded(this, p_read_needed_info);

    return;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleConfigureDRMJob( _in_ JOB_OPERATION   operation)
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
void DRM_PUSH_FILTER::DoConfigureDRMJob(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DoConfigureDRMJob");

    ITEM_VARIABLE 	item_var;
    MS_STATUS       ms_status;
    DRM_CLIENT::DRM_IDENTIFIER 	drm_identifier;
    XDEBUG_TRACE1_0("In");


#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
    /* Get the license identifier from ITEM. Item will receive the license identifier 
       from a CASI object */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER,
			  &item_var);

    drm_identifier.license_identifier 	  = item_var.u.drm_identifier.license_identifier;
    drm_identifier.license_identifier_len = item_var.u.drm_identifier.license_identifier_len;
    
    XDEBUG_TRACE1_1("got var from item. len = %d",
		    item_var.u.drm_identifier.license_identifier_len);

#else 
    drm_identifier.license_identifier = NULL;
    drm_identifier.license_identifier_len = 0;
#endif    

    /* Determine if it is horizontal client using NDS DRM and
       allocate raw license buffer if required */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT,
			  &item_var);
    if(true == item_var.u.is_horizontal_client.value)
    {
        m_p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_CLIENT_TYPE,
    			  &item_var);
        if(DRM_CLIENT_TYPE_VGC == item_var.u.drm_client_type.drm_push_client_type)
        {
            m_is_raw_license_required = true;
        }
    }

    if((true == m_is_raw_license_required) && (NULL == m_p_raw_license_buffer))
    {
        XDEBUG_TRACE1_0("Allocating memory for DRM raw license buffer");
        ms_status = DRM_LICENSE_BUFFER_MGR::AllocBuffer(&m_p_raw_license_buffer, &m_raw_license_buffer_size);
        if(MS_STATUS_OK != ms_status)
        {
            XDEBUG_ERR1_0("Failed to alloate raw license buffer");
            this->m_p_item->DrmJobDone(MS_JOB_ID_CONFIGURE_DRM, MS_STATUS_ERROR);
            return;
        }
        else
        {
            /* Update buffer pointer in drm info buffers */
            m_drm_info_buffers.p_raw_license_buf  = m_p_raw_license_buffer;
        }
    }

    XDEBUG_TRACE1_1("calling prepare, user_data = %x", this);
    m_p_drm_client->Configure(this,
			      &MSDRMClientNotifyCb,
			      drm_identifier,
			      m_device_name,
			      0,
			      m_cmd_dev_name,
			      m_cmd_buffer_offset,
			      m_p_item->GetXconnection(),
			      m_drm_session_mode);
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleGetDrmInfoJob(uint32_t        	 job_id, 
					  JOB_OPERATION   	 operation,
					  void           	*p_job_owner)    
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetDrmInfoJob");

    DRM_PUSH_FILTER 	*p_drm_push  = (DRM_PUSH_FILTER*)p_job_owner;

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_GET_DRM_INFO);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    /* currently this job is not expected to be performed if 
	       IV is not requiered (CBC encryption standard) */
	    if(p_drm_push->m_is_iv_needed == true)
	    {
		XDEBUG_TRACE1_0("going to retrieve initial IV and raw license from VGDRM");
		p_drm_push->m_is_performing_job = true;
		
		p_drm_push->m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_IV;
		
		/* the size is in/out param of the GetDrmInfoByType function so we have to set it */
		p_drm_push->m_drm_info_buffers.iv_buf_size = 16;		
		
		p_drm_push->m_p_drm_client->GetDrmInfoByType(
		    p_drm_push->m_current_drm_info_operation_bitmask, 
		    &p_drm_push->m_drm_info_buffers);
	    }
	    else
	    {
		/* can happen only during integration when NO_ENCRYPTION flag is set */
		p_drm_push->m_p_item->JobDone(MS_JOB_ID_GET_DRM_INFO,
					      MS_STATUS_OK);	    
		
		MS_ASSERT_ZERO("if this job was called m_is_iv_needed is expected to be true");
	    }	    

	    break;

	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    return;
}


/*===========================================================================*/
void DRM_PUSH_FILTER::HandleDtcpDrmNewGetRequestJob(uint32_t        	 job_id, 
						    JOB_OPERATION   	 operation,
						    void           	*p_job_owner)    
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDtcpDrmNewGetRequestJob");
    
    DRM_PUSH_FILTER 	*p_drm_push  = (DRM_PUSH_FILTER*)p_job_owner;
    
    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_DTCP_DRM_NEW_GET_REQUEST);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (p_drm_push->m_is_dtcp_client == true)
	    {
		XDEBUG_TRACE1_0("going to SetChunkProperties with VGC_DRM_CONTENT_DTCP_FLAG_NEW_HTTP_GET");
		p_drm_push->m_is_performing_job = true;
		
		/* currently this job is expected only for DTCP clients */
		p_drm_push->m_p_drm_client->SetChunkProperties(0, 
							       DRM_CLIENT::DRM_CHUNK_POLARITY_INVALID,
							       true /* DTCP flag */);	   
		XDEBUG_TRACE1_0("new GET request , set m_is_first_read = true");
		p_drm_push->m_is_first_read = true;	    
	    }
	    else
	    {
		/* only relevant if dtcp client */
		p_drm_push->m_p_item->JobDone(MS_JOB_ID_DTCP_DRM_NEW_GET_REQUEST,
					      MS_STATUS_OK);    
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    return;
}

/*===========================================================================*/
void DRM_PUSH_FILTER::UndoConfigureDRMJob(void)
{
    XDEBUG_DEFINE_FUNC_INFO("UndoConfigureDRMJob");
    XDEBUG_TRACE1_0("In");
    m_p_drm_client->Unconfigure();
}


/*===========================================================================*/
void DRM_PUSH_FILTER::HandleResolveCMDDeviceJob(_in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveCMDDeviceJob");
    MS_DEVICE_TYPE cmd_to_resolve[] = { E_MS_DEV_TYPE_CMD};
    XDEBUG_TRACE1_0("In");
    
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE1_0("Requesting the device resolver to resolve the devices");
	    /* Ask the device resolver to resolve the devices */
	    DEVRESOLVER_ResolveDevice(m_p_item->GetXconnection(),
				      cmd_to_resolve,
				      1,
				      this,
				      ResolveCMDDeviceCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandlePrepareForSeek()
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareForSeek");
    XDEBUG_TRACE1_0("in");

    MS_ASSERT((m_state > E_FSM_STATE_INVALID) ||
	      (m_state < E_FSM_STATE_LAST));
    
    
    MS_ASSERT(m_preapare_seek_caller.callback != NULL);
    
    switch(m_state)
    {
	case E_FSM_STATE_PASS_THROUGH:	    	
	    
	    m_is_during_seek = false;
	    
	    if(m_preapare_seek_caller.callback != NULL)
	    {
		m_preapare_seek_caller.callback(m_preapare_seek_caller.p_user_data, 
						MS_STATUS_OK);
	    }
	    else
	    {
		MS_ASSERT_ZERO("prepare seek CB is NULL!!!"); 	   
	    }
	    
	    m_preapare_seek_caller.callback = NULL;	    
	    
	    break;    
	case E_FSM_STATE_WAITING_READ_NEEDED:
	    
	    /* during seek we'll need all of the info to be sent to the client (license. license info and IV).
	       but we should already have the license and license info cached in the filter, 
	       just need to retrieve fresh IV */
	    m_current_drm_info_operation_bitmask = E_DRM_INFO_TYPE_IV;
	    m_drm_info_buffers.iv_buf_size 	 = 16;
	    
	    SetFsmState(E_FSM_STATE_PREPARING_FOR_SEEK);
	    
	    m_p_drm_client->GetDrmInfoByType(m_current_drm_info_operation_bitmask, 
					     &m_drm_info_buffers);	    	    
	    break;
	    
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_PREPARING_FOR_SEEK:
	case E_FSM_STATE_IDLE:	    
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	case E_FSM_STATE_GETTING_NEW_INFO:
	case E_FSM_STATE_GETTING_NEW_INFO_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_ERROR:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Unexpected state"); 	   

	    if(m_preapare_seek_caller.callback != NULL)
	    {
		m_preapare_seek_caller.callback(m_preapare_seek_caller.p_user_data, 
						MS_STATUS_OK);
	    }
	    else
	    {
		MS_ASSERT_ZERO("prepare seek CB is NULL!!!"); 	   
	    }
	    
	    m_preapare_seek_caller.callback = NULL;
	    break;
    }	    
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleGetDRMInfoOutBand(GET_DRM_INFO_OUT_OF_BAND caller_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetDRMInfoOutBand");
    XDEBUG_TRACE1_0("in");
    MS_ASSERT((m_state > E_FSM_STATE_INVALID) ||
	      (m_state < E_FSM_STATE_LAST));
    switch(m_state)
    {
	case E_FSM_STATE_PASS_THROUGH:
	    /* In passthrough state: 
	       get the DRM info and go back to passthrough mode*/
	    m_drm_info_caller = caller_info;
	    m_current_drm_info_operation_bitmask = 
		E_DRM_INFO_TYPE_SUB_LICENSE;
        if(true == m_is_raw_license_required)
        {
	        m_current_drm_info_operation_bitmask |= E_DRM_INFO_TYPE_RAW_LICENSE;
        }
	    m_drm_info_buffers.sub_license_buf_size = DRM_CLIENT_SUBLICENSE_INDEX_LEN;
	    m_drm_info_buffers.raw_license_buf_size = m_raw_license_buffer_size;
	    
	    
	    SetFsmState(E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH);
	    m_p_drm_client->GetDrmInfoByType(m_current_drm_info_operation_bitmask, 
					     &m_drm_info_buffers);	    
	    break;
	case E_FSM_STATE_WAITING_READ_NEEDED:
	    /* In waiting read needed state: 
	       get the DRM info and go back to waiting read needed mode*/
	    m_drm_info_caller = caller_info;
	    m_current_drm_info_operation_bitmask = 
		E_DRM_INFO_TYPE_SUB_LICENSE;
        if(true == m_is_raw_license_required)
        {
	        m_current_drm_info_operation_bitmask |= E_DRM_INFO_TYPE_RAW_LICENSE;
        }
	    m_drm_info_buffers.sub_license_buf_size = DRM_CLIENT_SUBLICENSE_INDEX_LEN;
	    m_drm_info_buffers.raw_license_buf_size = m_raw_license_buffer_size;
	    
	    SetFsmState(E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND);
	    m_p_drm_client->GetDrmInfoByType(m_current_drm_info_operation_bitmask, 
					     &m_drm_info_buffers);	    
	    break;
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_IDLE:
	case E_FSM_STATE_PREPARING_FOR_SEEK:
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	case E_FSM_STATE_GETTING_NEW_INFO:
	case E_FSM_STATE_GETTING_NEW_INFO_AUX:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	case E_FSM_STATE_ERROR:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Unexpected state");
	    caller_info.callback(caller_info.user_data, 
				 NULL, 
				 0x0, 
				 NULL, 
				 0x0, 
				 MS_STATUS_ERROR);
	    break;
    }
}

/*===========================================================================*/
void DRM_PUSH_FILTER::HandleSetErrorHandlingMode(DRM_ERROR_HANDLING_MODE_DATA drm_mode_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetErrorHandlingMode");
    if (m_state == E_FSM_STATE_IDLE)
    {
	XDEBUG_TRACE1_2("this=%p. Setting error handling mode to %s", 
			this,
			DrmErrorHandlingModeToString(drm_mode_data.mode));
	MS_ASSERT((drm_mode_data.mode > DRM_ERROR_HANDLING_MODE_INVALID) &&
		  (drm_mode_data.mode < DRM_ERROR_HANDLING_MODE_LAST));
	switch(drm_mode_data.mode)
	{
	    
	    case DRM_ERROR_HANDLING_MODE_IGNORE_AUTHORIZATION_ERROR:
	    case DRM_ERROR_HANDLING_MODE_FAIL_STREAMING_AUTHORIZATION_ERROR:
	    case DRM_ERROR_HANDLING_MODE_DLNA_AUTHORIZATION_ERROR:
		m_drm_error_handling_mode = drm_mode_data.mode;
		break;
	    case DRM_ERROR_HANDLING_MODE_FAIL_ALL_AUTHORIZATION_ERROR:
		/* Failure on all operations (configuration/processing) upon authorization 
		   is not supported at the current */
		MS_ASSERT_ZERO("DRM_ERROR_HANDLING_MODE_FAIL_ALL_AUTHORIZATION_ERROR "
			       "is not supported");
		break;
	    case DRM_ERROR_HANDLING_MODE_INVALID:
	    case DRM_ERROR_HANDLING_MODE_LAST:
		MS_ASSERT_ZERO("Unexpected DRM error handling mode");
		break;
	}
    }
    else
    {
	MS_ASSERT_ZERO("Cannot set the DRM error handling mode outside of IDLE state");
    }
}

/*===========================================================================*/

void DRM_PUSH_FILTER::ResolveCMDDeviceCallback(
    void                  *p_user_data,
    XCONNECTION            xconn,
    RESOLVE_DEVICE_RESULT *p_results,
    int                    num_results)
{
    return ((DRM_PUSH_FILTER*)p_user_data)->ResolveCMDDeviceCallbackHandler(xconn,
									    p_results,
									    num_results);
}
/*===========================================================================*/
void DRM_PUSH_FILTER::ResolveCMDDeviceCallbackHandler(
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
void DRM_PUSH_FILTER::HandleAllocateCMDBufferJob(_in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAllocateCMDBufferJob");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	    CMDManager::alloc(&m_cmd_buffer_address, &m_cmd_buffer_offset, &m_cmd_buffer_size);
	    if (NULL == m_cmd_buffer_address)
	    {
		MS_ASSERT_ZERO("Failed to allocate a CMD buffer");
		ms_status = MS_STATUS_ERROR;
		m_is_inplace = true;
	    }
	    else
	    {
		XDEBUG_TRACE1_1("Allocated buffer length = %d", m_cmd_buffer_size);
		m_is_inplace = false;
		ms_status = MS_STATUS_OK;
		m_cmd_buffer_initial_address = m_cmd_buffer_address;
		m_should_flush_cmd_before_dma = CMDManager::ShouldFlushBeforeDMA();
	    }
	    m_p_item->DrmJobDone(MS_JOB_ID_ALLOCATE_CMD_BUFFER, ms_status);    
	    break;
	case E_JOB_OPERATION_UNDO:
	    if (NULL != m_cmd_buffer_initial_address)
	    {
		CMDManager::free(m_cmd_buffer_initial_address);
		m_cmd_buffer_size = 0x500000;
		m_cmd_buffer_address = NULL;
		m_cmd_buffer_initial_address = NULL;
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

void DRM_PUSH_FILTER::ProcessChunk(_in_ char *p_src, 
				   _in_ char *p_dest, 
				   _in_ uint32_t length,
				   _in_ bool should_flush_cmd_buff,
				   _in_ uint8_t *p_iv,
				   _in_ uint32_t garbage_before,
				   _in_ uint32_t garbage_after)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessChunk");
    FLUSH_INFO                   flush_info;

    XDEBUG_TRACE1_0("In");
    
    switch(m_num_operations)
    {
	case DRM_CLIENT::E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS:
	case DRM_CLIENT::E_DRM_NUM_OPERATIONS_ONE_OPERATIONS:

        XDEBUG_TRACE1_4("calling process chunk with: num_ops=%d p_src=0x%x, p_dest=0x%x, length=%lu", m_num_operations, p_src, p_dest, length);
	
	memset(&flush_info, 0, sizeof(FLUSH_INFO));
	flush_info.should_flush = should_flush_cmd_buff;
	if (should_flush_cmd_buff == true)
	{
	    /* in drm push CMD buffer is the dest */
	    flush_info.p_buffer_address = p_dest;
	    flush_info.length = length;
	}

	if(!m_is_dtcp_client)
        {
            m_p_drm_client->ProcessChunk(p_src,
					 NULL,
					 p_dest,
					 length,
					 &flush_info,
					 (m_is_iv_needed == true)?p_iv:NULL);
        }
        else
        {
            /* for DLNA client using DTCP header we need to send the garbage as null packets. */
            /* drm dtcp client will null them before caliing ProcessChunk */
            m_p_drm_client->ProcessChunk(p_src,
					 NULL,
					 p_dest,
					 length,
					 &flush_info,
					 NULL, /* m_is_iv_needed */
					 garbage_before,
					 garbage_after);
        }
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
void DRM_PUSH_FILTER::MSDRMClientNotifyCb(_in_ void           *p_user_data,
					  _in_ DRM_CLIENT::MS_DRM_STATUS ms_drm_status,
					  _in_ DRM_CLIENT::OPERATION_INFO operation_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSDRMClientNotifyCb");
    FSM_EVENT 		 event;
    MS_STATUS 		 ms_status;
    DRM_PUSH_FILTER     *p_drm_push = (DRM_PUSH_FILTER*)p_user_data;

    XDEBUG_TRACE1_0("In");

    XDEBUG_TRACE1_1("client notify, user_data = %x", p_user_data);
    switch (operation_info.type)
    {
	case DRM_CLIENT::E_DRM_OPERATION_CONFIGURE:
	    ms_status = MS_STATUS_ERROR;
	    XDEBUG_TRACE1_2("this=%p. operation , status = %s", 
			    p_drm_push, 
			    MS_COMMON::StatusToString(
				DRM_CLIENT::ConvertMsDrmStatusToMsStatus(ms_drm_status)));
	    /* Override the status: Authorization errors are considered to be OK by MS. The 
	       handling of such errors is done by a third-party. Hence, MS shall not fail the job
	       for such errors */
	    switch(ms_drm_status)
	    {
		case DRM_CLIENT::MS_DRM_STATUS_OK:
		case DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_LICENSE:
		case DRM_CLIENT::MS_DRM_STATUS_NEW_INDEX_AND_LICENSE:
		    ms_status = MS_STATUS_OK;
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR: 
		case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX: 
		    XDEBUG_WARN1_0("Got AUTH_ERROR on E_DRM_OPERATION_CONFIGURE! ignoring. setting status to MS_STATUS_OK" );
		    ms_status = MS_STATUS_OK;
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_HW_ERROR:
		    ms_status = MS_STATUS_DRM_HW_ERROR;
		    break;
		case DRM_CLIENT::MS_DRM_STATUS_ERROR:
		case DRM_CLIENT::MS_DRM_STATUS_LAST:
		    MS_ASSERT_ZERO("Unexpected status");
		    ms_status = MS_STATUS_ERROR;
		    break;
	    }
	    if (ms_status == MS_STATUS_OK)
        {
            p_drm_push->m_inplace_supported  	       
                = operation_info.u.configure_op_info.inplace_supported;
            p_drm_push->m_required_alignment 	       = operation_info.u.configure_op_info.alignment;
            p_drm_push->m_quantum_size_bytes 	       
                = operation_info.u.configure_op_info.quantum_size_bytes;
            p_drm_push->m_num_operations     	       
                = operation_info.u.configure_op_info.num_op;
            p_drm_push->m_is_iv_needed 	     	       
                = operation_info.u.configure_op_info.is_iv_needed;
            p_drm_push->m_drm_info_buffers.iv_buf_size = 
                operation_info.u.configure_op_info.iv_length;

            XDEBUG_TRACE1_4("got params : alignment = %d, quantum_size_bytes = %d, "
                    "inplace_supported = %d, num_op_required = %s",
                    p_drm_push->m_required_alignment,
                    p_drm_push->m_quantum_size_bytes,
                    p_drm_push->m_inplace_supported,
                    DRM_CLIENT::DrmModeToString(p_drm_push->m_num_operations));

            MS_ASSERT((p_drm_push->m_state == E_FSM_STATE_IDLE) 
                    || (p_drm_push->m_state == E_FSM_STATE_PASS_THROUGH));

            if (p_drm_push->m_num_operations == DRM_CLIENT::E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS)
            {
                XDEBUG_TRACE1_0("NOT entring pass-through mode - ProcessChunk needed to check SLI status");
            }

            if(p_drm_push->m_state != E_FSM_STATE_PASS_THROUGH)
            {
                p_drm_push->SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
            }

        }	    
		p_drm_push->m_license_info_type =
                    operation_info.u.configure_op_info.license_info_type;
	    p_drm_push->m_p_item->DrmJobDone(MS_JOB_ID_CONFIGURE_DRM, ms_status);    
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_UNCONFIGURE:
	    p_drm_push->SetFsmState(E_FSM_STATE_IDLE);
	    ms_status = DRM_CLIENT::ConvertMsDrmStatusToMsStatus(ms_drm_status);
	    p_drm_push->m_p_item->DrmJobUnDone(MS_JOB_ID_CONFIGURE_DRM);    
	    break;

 	case DRM_CLIENT::E_DRM_OPERATION_PROCESS_CHUNK:
	    event.type = E_FSM_EVENT_DRM_CHUNK_PROCESSED;
	    event.data.drm_chunk_processed_data.op_status   = ms_drm_status; 
	    event.data.drm_chunk_processed_data.dest_length = 
		operation_info.u.chunk_processed_info.chunk_size;
	    event.data.drm_chunk_processed_data.p_iv 	    = 
		operation_info.u.chunk_processed_info.p_iv;
 	
	    p_drm_push->Fsm(&event);  
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_GET_DRM_INFO:
	    event.type 					  = E_FSM_EVENT_GOT_INFO;
	    event.data.got_drm_info_data.ms_status 	  = 
		DRM_CLIENT::ConvertMsDrmStatusToMsStatus(ms_drm_status);	    	  	    

	    /* update the raw and sublicense sizes only if we retrieved them now,
	       otherwise we want to save the cached sizes valuse in the filter members */
	    if(p_drm_push->m_current_drm_info_operation_bitmask & E_DRM_INFO_TYPE_RAW_LICENSE)
	    {
		p_drm_push->m_drm_info_buffers.raw_license_buf_size  = 
		    operation_info.u.got_info.raw_license_size;
		
	    }
	    
	    if(p_drm_push->m_current_drm_info_operation_bitmask & E_DRM_INFO_TYPE_SUB_LICENSE)
	    {
		/*  cashing the info sizes in our m_drm_info_buffers  member*/
		p_drm_push->m_drm_info_buffers.sub_license_buf_size = 
		    operation_info.u.got_info.sub_license_size;	    	    
	    }
	    /* iv size is constant and was set already as part of the conmficure action */
	    p_drm_push->Fsm(&event);  
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_NOTIFICATION:
    	    event.type = E_FSM_EVENT_DRM_CLIENT_NOTIFY;
	    p_drm_push->Fsm(&event);
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_SET_SUBLICENSE:
	    MS_ASSERT_ZERO("shouldn't reach here");
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_SET_BUFFERS:
	    p_drm_push->m_set_buffers_done_cb(p_drm_push->m_p_item,
					      DRM_CLIENT::ConvertMsDrmStatusToMsStatus(ms_drm_status));				  
	    break;

	case DRM_CLIENT::E_DRM_OPERATION_SET_CHUNK_PROPERTIES:
	    if(p_drm_push->m_is_performing_job == true)
	    {		
		p_drm_push->m_p_item->JobDone(MS_JOB_ID_DTCP_DRM_NEW_GET_REQUEST,
					      DRM_CLIENT::ConvertMsDrmStatusToMsStatus(ms_drm_status));	    
		
		p_drm_push->m_is_performing_job = false;
		
	    }
	    break;
	case DRM_CLIENT::E_DRM_OPERATION_INVALID:
	case DRM_CLIENT::E_DRM_OPERATION_LAST:
	    MS_ASSERT_ZERO("illeagl operation type");
	    break;
    }
}

void DRM_PUSH_FILTER::FreeDRMClient()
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


void DRM_PUSH_FILTER::CreateDRMClient()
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

    switch(item_var.u.drm_client_type.drm_push_client_type)
    {
	/* construct the drm client */
	case DRM_CLIENT_TYPE_VGC:
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	    m_p_drm_client = new(m_p_drm_client_inplace) DRM_VGC_CLIENT(this);    
#endif
	    break;
	case DRM_CLIENT_TYPE_DTCP:
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	    m_p_drm_client = new(m_p_drm_client_inplace) DRM_DTCP_CLIENT(this);
	    m_is_dtcp_client = true;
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

/*===========================================================================*/
void DRM_PUSH_FILTER::SetPassThroughMode()
{
    XDEBUG_DEFINE_FUNC_INFO("SetPassThroughMode");
    XDEBUG_TRACE1_0("In");
    SetFsmState(E_FSM_STATE_PASS_THROUGH);
}

/*===========================================================================*/
void DRM_PUSH_FILTER::GetDRMInfo(void *user_data, 
				 GET_DRM_INFO_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDRMInfo");
    FSM_EVENT event;
    XDEBUG_TRACE1_0("In");
    event.type = E_FSM_EVENT_GET_INFO_OUT_OF_BAND;
    event.data.get_drm_info_out_of_band_data.user_data = user_data;
    event.data.get_drm_info_out_of_band_data.callback = callback;
    Fsm(&event);
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
const char* DRM_PUSH_FILTER::DrmEventToString(_in_ FSM_EVENT_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmEventToString");
    switch (type)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
	case E_FSM_EVENT_DRM_CLIENT_NOTIFY:
	    return "E_FSM_EVENT_DRM_CLIENT_NOTIFY";
	case E_FSM_EVENT_DRM_CHUNK_PROCESSED:
	    return "E_FSM_EVENT_DRM_CHUNK_PROCESSED";
	case E_FSM_EVENT_READ_NEEDED:
	    return "E_FSM_EVENT_READ_NEEDED";
	case E_FSM_EVENT_DATA_WAS_READ:
	    return "E_FSM_EVENT_DATA_WAS_READ";
	case E_FSM_EVENT_GET_INFO_OUT_OF_BAND:
	    return "E_FSM_EVENT_GET_INFO_OUT_OF_BAND";
	case E_FSM_EVENT_GOT_INFO:
	    return "E_FSM_EVENT_GOT_INFO";
	case E_FSM_EVENT_PREPARE_FOR_SEEK:
	    return "E_FSM_EVENT_PREPARE_FOR_SEEK";
	case E_FSM_EVENT_CANCEL_READ_NEEDED:
	    return "E_FSM_EVENT_CANCEL_READ_NEEDED";
	case E_FSM_EVENT_SET_DRM_ERROR_HANDLING_MODE:
	    return "E_FSM_EVENT_SET_DRM_ERROR_HANDLING_MODE";
	case E_FSM_EVENT_LAST:
	    return "E_FSM_EVENT_LAST";
    }
    MS_ASSERT_ZERO("Invalid FSM_EVENT_TYPE to print");
    return "Illegal FSM_EVENT_TYPE";
}

/*===========================================================================*/
const char* DRM_PUSH_FILTER::DrmStateToString(_in_ FSM_STATE state)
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
	case E_FSM_STATE_WAITING_READ_NEEDED:
	    return "E_FSM_STATE_WAITING_READ_NEEDED";
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	    return "E_FSM_STATE_WAITING_DATA_WAS_READ";
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	    return "E_FSM_STATE_CANCELING_READ_NEEDED";
	case E_FSM_STATE_GETTING_NEW_INFO_AUX:
	    return "E_FSM_STATE_GETTING_NEW_INFO_AUX";
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND:
	    return "E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND";
	case E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH:
	    return "E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH";
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK:
	    return "E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK";
	case E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX:
	    return "E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX";
	case E_FSM_STATE_GETTING_NEW_INFO:
	    return "E_FSM_STATE_GETTING_NEW_INFO";
	case E_FSM_STATE_PREPARING_FOR_SEEK:
	    return "E_FSM_STATE_PREPARING_FOR_SEEK";
	case E_FSM_STATE_ERROR:
	    return "E_FSM_STATE_ERROR";
	case E_FSM_STATE_LAST:
	    return "E_FSM_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid FSM_STATE to print");
    return "Illegal FSM_STATE";
}

const char* DRM_PUSH_FILTER::DrmErrorHandlingModeToString(_in_ DRM_ERROR_HANDLING_MODE mode)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmErrorHandlingModeToString");
    switch(mode)
    {
	case DRM_ERROR_HANDLING_MODE_INVALID:
	    return "DRM_ERROR_HANDLING_MODE_INVALID";
	case DRM_ERROR_HANDLING_MODE_IGNORE_AUTHORIZATION_ERROR:
	    return "DRM_ERROR_HANDLING_MODE_IGNORE_AUTHORIZATION_ERROR";
	case DRM_ERROR_HANDLING_MODE_FAIL_STREAMING_AUTHORIZATION_ERROR:
	    return "DRM_ERROR_HANDLING_MODE_FAIL_STREAMING_AUTHORIZATION_ERROR";
	case DRM_ERROR_HANDLING_MODE_FAIL_ALL_AUTHORIZATION_ERROR:
	    return "DRM_ERROR_HANDLING_MODE_FAIL_ALL_AUTHORIZATION_ERROR";
	case DRM_ERROR_HANDLING_MODE_DLNA_AUTHORIZATION_ERROR:
	    return "DRM_ERROR_HANDLING_MODE_DLNA_AUTHORIZATION_ERROR";
	case DRM_ERROR_HANDLING_MODE_LAST:
	    return "DRM_ERROR_HANDLING_MODE_LAST";
    }
    MS_ASSERT_ZERO("Invalid DRM_ERROR_HANDLING_MODE");
    return "Illegal DRM_ERROR_HANDLING_MODE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


