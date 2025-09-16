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
#include "ms_types.h"
#include "graphs.h"
#include "config_mgr.h"

#include "systemconfig.h"   /* Fusion system config file. */
#include "mdi_server.h"

} // extern "C"

#include "ms_utils.hpp"
#include "item.hpp"
#include "drm_license_store.hpp"
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_LICENSE_STORE_FILTER_FILE_ID, "DRM_LICENSE_STORE_FILTER");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/
uint8_t DRM_LICENSE_STORE_FILTER::s_index_name[MDI_SERVER_INDEXER_MAX_NAME_SIZE];
size_t 	DRM_LICENSE_STORE_FILTER::s_index_name_length = MDI_SERVER_INDEXER_MAX_NAME_SIZE;


/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
MS_STATUS DRM_LICENSE_STORE_FILTER::Init(void)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_LICENSE_STORE_FILTER::Init");
    SYSTEM_STATUS 		sys_status;
    MS_STATUS 			ms_status 	       = MS_STATUS_OK;
    SYSTEMCONFIG_HANDLE 	systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;

    XDEBUG_TRACE1_0("In");

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CREATE_DRM_LICENSE_INDEX,
				   E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER,
				   HandleCreateDrmLicenseIndexJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CONFIGURE_DRM_LICENSE_STORE_AS_IV_ONLY,
				   E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER,
				   HandleConfigureIVOnlyStorageJob);
#ifdef SYSTEM_TYPE_FUSION                                   
   /* Open the SYSTEMCOMMON config file*/
    sys_status = SYSTEMCONFIG_OpenFile(DRM_SYSTEMCOMMON_CONFIG_FILE, &systemcommon_conf_file);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        MS_ASSERT_ZERO("Failed to open systemcommon config file");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* Get the streaming path*/
    sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
					     SYSTEMCOMMON_CONFIG_FILE_DRM_INDEX_SECTION,
					     SYSTEMCOMMON_CONFIG_FILE_DRM_INDEX_NAME,
					     (uint32_t *)&s_index_name_length,
					     (char*)s_index_name);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to get string var %s from config file!", SYSTEMCOMMON_CONFIG_FILE_DRM_INDEX_NAME);
	ms_status = MS_STATUS_ERROR;
    }
    else
    {
	XDEBUG_TRACE1_1("s_index_name=%s", s_index_name);
    }
    /* Close the SYSTEMCOMMON config file*/
    sys_status = SYSTEMCONFIG_CloseFile(systemcommon_conf_file);
    
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
	XDEBUG_WARN1_1("Failed to close config file %s!", DRM_SYSTEMCOMMON_CONFIG_FILE);
	ms_status = MS_STATUS_ERROR;
    }
#endif


XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");

    XDEBUG_TRACE1_0("In");

}

/*===========================================================================*/
MS_STATUS DRM_LICENSE_STORE_FILTER::DeclareMemory(int num_instances)
{
    return MS_STATUS_OK;
}


/*===========================================================================*/
DRM_LICENSE_STORE_FILTER::DRM_LICENSE_STORE_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER;

    /* save pointer to item */
    m_p_item = p_item;

    /* set initial state in state machine */
    m_state = E_FSM_STATE_UNCONFIGURED;

    memset(&m_cached_read_needed, 0, sizeof(m_cached_read_needed));

    m_should_store_sublicense = XTRUE ;
    m_should_store_iv = XFALSE ;

	XI64SetLong(&m_assignment_packet_number,0,0); 
	memset((void*)&m_mdi_assignment, 0, sizeof(MDI_SERVER_DATA_ASSIGNMENT));

}

/*===========================================================================*/
DRM_LICENSE_STORE_FILTER::~DRM_LICENSE_STORE_FILTER()
{

}


/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::AttachFilter(_in_ ITEM                 *p_item,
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
void DRM_LICENSE_STORE_FILTER::DetachFilter(_in_ ITEM                 *p_item,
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
MS_FILTER *DRM_LICENSE_STORE_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return m_p_attached_src->SrcPushCast2Filter();
}

/*===========================================================================*/
MS_FILTER *DRM_LICENSE_STORE_FILTER::GetDest(_in_ ITEM         *p_item)
{
    return m_p_attached_dest->DestPushCast2Filter();
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::Command(_in_ CMD          *p_cmd)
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
void DRM_LICENSE_STORE_FILTER::AttachDest(_in_ ITEM         *p_item,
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
void DRM_LICENSE_STORE_FILTER::DetachDest(_in_ ITEM        *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_1("IN  p_item = 0x%x\n", 
		    p_item);

    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;

    return;
}


/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
				       _in_ const SRC_CMD        *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {

	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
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
void DRM_LICENSE_STORE_FILTER::QueryProp(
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
	    MS_ASSERT_ZERO("Invalid query");
	    break;
    }
    return;

}


/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::DataWasRead(_in_ MS_DEST_PUSH *p_caller,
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
void DRM_LICENSE_STORE_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
					    _in_ XULONG num_bytes)
{
    /* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;

}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::EmptyBuffersDone(_in_ MS_DEST_PUSH *p_caller,
						_in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushEmptyBuffersDone");
    XDEBUG_TRACE3_0("");

/* send event up stream */
    m_p_attached_src->EmptyBuffersDone(this, ms_status);
}

/*===========================================================================*/
MS_FILTER *DRM_LICENSE_STORE_FILTER::SrcPushCast2Filter()
{
    return this;
}


/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::AttachSource(
    _in_ ITEM           *p_item,
    _in_ MS_SRC_PUSH    *p_src)
{
    m_p_attached_src = p_src;
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::DetachSource(
    _in_ ITEM           *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::Command(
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
	case E_DEST_CMD_STEP_IFRAME:
	case E_DEST_CMD_STREAMING_MODE:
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
void DRM_LICENSE_STORE_FILTER::ReadNeeded(_in_ MS_SRC_PUSH *p_caller,
					  _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    FSM_EVENT event;
    event.type = E_FSM_EVENT_READ_NEEDED;
    event.data.read_needed_data.p_info = p_info;
    Fsm(&event);
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::QueryProp(_in_ MS_SRC_PUSH              *p_caller,
					 _in_out_   DEST_QUERY        *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_MAX_SPEED:            
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:            
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
        case E_DEST_QUERY_TAG_FILE_SIZE:
        case E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS:
            /*
             * Forward the query.
             */
            m_p_attached_dest->QueryProp(this, p_query);
            break;
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid query");
            break;
    }
    
    return;
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::EmptyBuffers(MS_SRC_PUSH* p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}


/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::CancelReadNeeded(
    _in_ MS_SRC_PUSH *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("CancelReadNeeded");
    XDEBUG_TRACE1_0("in");
    FSM_EVENT event;
    event.type = E_FSM_EVENT_CANCEL_READ_NEEDED;
    Fsm(&event);
}


/*===========================================================================*/
MS_FILTER *DRM_LICENSE_STORE_FILTER::DestPushCast2Filter()
{
    return this;
}


/*<<<<<<<<<<<<<<<<<<<<<<<< class private static functions >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::HandleCreateDrmLicenseIndexJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
{
    DRM_LICENSE_STORE_FILTER *p_drm_license_store = (DRM_LICENSE_STORE_FILTER*)p_user_data;
    p_drm_license_store->HandleCreateDrmLicenseIndexJob(job_id, operation);
}

/*===========================================================================*/
#undef STAT
#define  STAT Static
void DRM_LICENSE_STORE_FILTER::HandleConfigureIVOnlyStorageJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
{
    DRM_LICENSE_STORE_FILTER *p_drm_license_store = (DRM_LICENSE_STORE_FILTER*)p_user_data;
    p_drm_license_store->HandleConfigureIVOnlyStorageJob(job_id, operation);
}
#undef STAT
#define  STAT

/*<<<<<<<<<<<<<<<<<<<<<<<< class private methods >>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::SetFsmState(_in_ FSM_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");
    XDEBUG_TRACE2_2("from %s, to %s",
		    DrmStateToString(m_state),
		    DrmStateToString(state));
    
    m_state = state;
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::Fsm(_in_ FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    /* sanity check */
    MS_ASSERT((m_state > E_FSM_STATE_INVALID) &&
	      (m_state < E_FSM_STATE_LAST));
    MS_ASSERT((p_event->type > E_FSM_EVENT_INVALID) &&
	      (p_event->type < E_FSM_EVENT_LAST));

    XDEBUG_TRACE2_3("this= %#x received event %s at state %s",
		    this,
                    DrmEventToString(p_event->type),
		    DrmStateToString(m_state));

    switch(p_event->type)
    {
	case E_FSM_EVENT_READ_NEEDED:
	    HandleReadNeededEvent(p_event->data.read_needed_data.p_info);
	    break;
	case E_FSM_EVENT_DATA_WAS_READ:
	    HandleDataWasReadEvent(&p_event->data.data_was_read_data);
	    break;
	case E_FSM_EVENT_INDEX_STORED:
	    HandleIndexStoredEvent(p_event->data.index_stored_data);
	    break;
	case E_FSM_EVENT_CANCEL_READ_NEEDED:
	    HandleCancelReadNeededEvent();
	    break;	    
	case E_FSM_EVENT_INVALID:	    
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Unexpected event");
	    break;
    }
}


/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::HandleDataWasReadEvent(_in_ DATA_WAS_READ_DATA *p_dwr_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");
    XDEBUG_TRACE2_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
	    m_p_attached_src->DataWasRead(this, p_dwr_data->ms_status, p_dwr_data->p_info);
	    break;
	case E_FSM_STATE_WAITING_READ_NEEDED:
	case E_FSM_STATE_STORING_NEW_INDEX:
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	case E_FSM_STATE_UNCONFIGURED:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");
    XDEBUG_TRACE2_0("In");

    ITEM_VARIABLE item_var;

    switch (m_state)
    {
	case E_FSM_STATE_WAITING_READ_NEEDED:
	    /* if we have a new valid sublicense */
	  if((p_info->header.drm_info.sub_license_info.is_valid) &&
	     (m_should_store_sublicense== XTRUE))
	    {
		memcpy(&m_cached_read_needed,
		       p_info,
		       sizeof(DEST_PUSH_READ_NEEDED_INFO));				
		
		SetFsmState(E_FSM_STATE_STORING_NEW_INDEX);

		XDEBUG_TRACE2_3("going to store index at size %d, at packet (%ld, %lu)",
				m_cached_read_needed.header.drm_info.sub_license_info.length,
				MSUTILS::XI64Hi(&m_cached_read_needed.header.first_packet_number),
				MSUTILS::XI64Low(&m_cached_read_needed.header.first_packet_number));	
		
                /* store the sub license at msm_indexer */
		MDI_SERVER_StoreDRMLicenseIndexByPacket(
		    MdiStoreDRMIndexCallback,
		    this,
		    m_mdi_index_handle,
		    m_cached_read_needed.header.drm_info.sub_license_info.length,
		    m_cached_read_needed.header.drm_info.sub_license_info.info,
		    m_cached_read_needed.header.first_packet_number);
		break;	
	    }
                /* store the IV with MDI, if there's valid IV */
	   else if((p_info->header.drm_info.iv_info.is_valid) &&
		   (m_should_store_iv == XTRUE))
	    {
	
		memcpy(&m_cached_read_needed,
		       p_info,
		       sizeof(DEST_PUSH_READ_NEEDED_INFO));				
		
		SetFsmState(E_FSM_STATE_STORING_NEW_INDEX);

		XDEBUG_TRACE2_3("going to store IV of size %d, at packet (%ld, %lu)",
				m_cached_read_needed.header.drm_info.iv_info.length,
				MSUTILS::XI64Hi(&m_cached_read_needed.header.first_packet_number),
				MSUTILS::XI64Low(&m_cached_read_needed.header.first_packet_number));		
		
		/* MS is agnostic to the assignment append point, i.e. its MDI responsiblity
		   for adding append packet number of the assignment, thus packet number will be set to 0 */
		XI64SetLong(&m_assignment_packet_number,0,0); 
		memset((void*)&m_mdi_assignment, 0, sizeof(MDI_SERVER_DATA_ASSIGNMENT));

		/* Make sure that assignment buffer has enough space for IV buffer, assert if it doens't*/
		MS_ASSERT(m_cached_read_needed.header.drm_info.iv_info.length <= MDI_SERVER_IV_ASSIGNMENT_MAX_BUF_SIZE);

		/* Store IV data in mdi server assignment structure */
		m_mdi_assignment.mask |= MDI_SERVER_ASSIGNMENT_MASK_IV;
		memcpy(m_mdi_assignment.u.iv.iv_buffer,
		    m_cached_read_needed.header.drm_info.iv_info.p_buf,
		    m_cached_read_needed.header.drm_info.iv_info.length);
		m_mdi_assignment.u.iv.iv_buf_size = m_cached_read_needed.header.drm_info.iv_info.length;

		/* Check it's an append session, if so update mdi server assignment accordingly */
 		m_p_item->GetVariable(E_ITEM_VAR_TYPE_IS_APPEND_FILE, &item_var);	
		if(item_var.u.is_append_file.result == XTRUE)
		{
		    /* use same assignment for append point  */
		    m_mdi_assignment.mask |= MDI_SERVER_ASSIGNMENT_MASK_APPEND_POINT;
		}
		m_mdi_assignment.packet_num = m_assignment_packet_number;
	
		MDI_SERVER_StoreAssignment(
		    MdiStoreDRMIndexCallback,
		    this,
		    m_mdi_index_handle,
		    &m_mdi_assignment);
		break;	
	    }
	    else
	    {
		SetFsmState(E_FSM_STATE_WAITING_DATA_WAS_READ);
		m_p_attached_dest->ReadNeeded(this, p_info);
	    }
	    	   
	    break;
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_FSM_STATE_STORING_NEW_INDEX:
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	case E_FSM_STATE_UNCONFIGURED:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::HandleCancelReadNeededEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadNeededEvent");
    XDEBUG_TRACE2_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	    m_p_attached_dest->CancelReadNeeded(this);
	    break;
	case E_FSM_STATE_STORING_NEW_INDEX:
	    SetFsmState(E_FSM_STATE_CANCELING_READ_NEEDED);	    
	    break;
	case E_FSM_STATE_WAITING_READ_NEEDED:
	case E_FSM_STATE_CANCELING_READ_NEEDED:	    
	case E_FSM_STATE_UNCONFIGURED:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}


/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::HandleIndexStoredEvent(INDEX_STORED_DATA index_stored_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleIndexStoredEvent");
    XDEBUG_TRACE2_0("In");

    switch (m_state)
    {
	case E_FSM_STATE_STORING_NEW_INDEX:
	    /* if store failed - Do nothing only assert */
	    MS_ASSERT(index_stored_data.ms_status == MS_STATUS_OK);

	    SetFsmState(E_FSM_STATE_WAITING_DATA_WAS_READ);
	    /* pass RN to the following filter */
	    m_p_attached_dest->ReadNeeded(this, &m_cached_read_needed);
	    break;

	case E_FSM_STATE_CANCELING_READ_NEEDED:
	    MS_ASSERT(index_stored_data.ms_status == MS_STATUS_OK);
	    SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);

	    XDEBUG_TRACE1_0("Got IndexStoredEvent while in state CANCELING_READ_NEEDED - Sending Empty DataWasRead");
	    /* send the source an empty data was read struct */	    
	    /* allways return MS_STATUS_OK - canceling, Don`t care if store succeeded */
	    CreateAndSendEmptyDataWasRead(MS_STATUS_OK);
	    break;
	case E_FSM_STATE_WAITING_READ_NEEDED:
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_FSM_STATE_UNCONFIGURED:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
#undef STAT
#define  STAT Static
void DRM_LICENSE_STORE_FILTER::HandleConfigureIVOnlyStorageJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureIVOnlyStorageJob");
    ITEM_VARIABLE item_var;

    XDEBUG_TRACE1_0("In");

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	  
	  /* mark that we should not store license but only IV */
	  m_should_store_sublicense = XFALSE;
	  m_should_store_iv = XTRUE ;

	  /* DRM IV has to be stored with the same context as the side-loading one */
	  m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT_FOR_SIDELOADING, &item_var);	  
	  m_mdi_index_handle.context = item_var.u.metadata_context_4sideloading.context;

	  SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
	  m_p_item->JobDone(MS_JOB_ID_CONFIGURE_DRM_LICENSE_STORE_AS_IV_ONLY, MS_STATUS_OK);    
	    break;

	case E_JOB_OPERATION_UNDO:
	  SetFsmState(E_FSM_STATE_UNCONFIGURED);
	  m_p_item->JobUndone(MS_JOB_ID_CONFIGURE_DRM_LICENSE_STORE_AS_IV_ONLY);    

	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
#undef STAT
#define  STAT

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::HandleCreateDrmLicenseIndexJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCreateDrmLicenseIndexJob");

    XDEBUG_TRACE1_0("In");

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	
#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)

	/*get the MDI context*/
	ITEM_VARIABLE  item_var;		
	memset(&item_var,0x00,sizeof(ITEM_VARIABLE));		
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT,&item_var);
	m_mdi_index_handle.context = item_var.u.metadata_context.context;
	MDI_SERVER_CreateDRMLicenseIndex(		
		MdiCreateDRMIndexCallback,		
		this,		
		m_mdi_index_handle); 
#else
	    XDEBUG_TRACE1_1("create msm indexer with name = %s", s_index_name);
	    /* call MSM_INDEXER, Create sublicense index */
	    MDI_SERVER_CreateDRMLicenseIndex(
		MdiCreateDRMIndexCallback,
		this,
		s_index_name,
		m_p_item->GetXconnection());
#endif
	    break;
	case E_JOB_OPERATION_UNDO:
	    MDI_SERVER_CloseDRMLicenseIndex(
		MdiCloseDRMIndexCallback,
		this,
		m_mdi_index_handle);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::MdiCreateDRMIndexCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiCreateDRMIndexCallback");
    DRM_LICENSE_STORE_FILTER      	*p_drm_license_store = (DRM_LICENSE_STORE_FILTER*)user_data;
    MS_STATUS                            ms_status  = MS_STATUS_OK;


    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
 #ifndef MS_ENABLE_EVOLUTION_DRM_RECORD_PB
	p_drm_license_store->m_mdi_index_handle = p_info->u.drm_data.handle;
#endif
	XDEBUG_TRACE1_1("Create DRM license succeeded. handle=%p",p_drm_license_store->m_mdi_index_handle);
    }
    else
    {
	  ms_status = MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status);
	  XDEBUG_ERR1_1("Create DRM license failed with error %l",p_info->ms_meta_status);
    }

    p_drm_license_store->SetFsmState(E_FSM_STATE_WAITING_READ_NEEDED);
    p_drm_license_store->m_p_item->JobDone(MS_JOB_ID_CREATE_DRM_LICENSE_INDEX, ms_status);    

}

/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::MdiCloseDRMIndexCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiCloseDRMIndexCallback");
    DRM_LICENSE_STORE_FILTER      	*p_drm_license_store = (DRM_LICENSE_STORE_FILTER*)user_data;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_0("Close DRM license succeeded");
    }
    else
    {
	XDEBUG_WARN1_0("Close DRM license failed");
    }
    p_drm_license_store->SetFsmState(E_FSM_STATE_UNCONFIGURED);
    p_drm_license_store->m_p_item->JobUndone(MS_JOB_ID_CREATE_DRM_LICENSE_INDEX);    
}


/*===========================================================================*/
void DRM_LICENSE_STORE_FILTER::MdiStoreDRMIndexCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiStoreDRMIndexCallback");
    DRM_LICENSE_STORE_FILTER     *p_drm_license_store = (DRM_LICENSE_STORE_FILTER*)user_data;
    MS_STATUS            ms_status  = MS_STATUS_OK;
    FSM_EVENT 		 event;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_0("Store DRM license index succeeded");
    }
    else
    {
	ms_status = MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status);
	XDEBUG_ERR1_1("Store DRM license failed with error %l",p_info->ms_meta_status);
    }

    event.type = E_FSM_EVENT_INDEX_STORED;
    event.data.index_stored_data.ms_status = ms_status;
    p_drm_license_store->Fsm(&event);
}


/*---------------------------------------------------------------------------*/
void DRM_LICENSE_STORE_FILTER::CreateAndSendEmptyDataWasRead(_in_ MS_STATUS        ms_status)
/*!<
  \Description: If a read needed was cancelled at this filter, send the source
  an empty data was read struct.
  \Parameters:
  \- ms_status:  MS_STATUS_OK if all is well, MS_STATUS_ERROR if error occured
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CreateAndSendEmptyDataWasRead");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    XDEBUG_TRACE1_0("in");

    /* create the data was read info */
    data_was_read_info.processing_done = XTRUE;
    data_was_read_info.bytes_read = 0;

    /* send DataWasRead */
    m_p_attached_src->DataWasRead(this,
			ms_status,
			&data_was_read_info);
}



#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
const char* DRM_LICENSE_STORE_FILTER::DrmEventToString(_in_ FSM_EVENT_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmEventToString");
    switch (type)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
	case E_FSM_EVENT_READ_NEEDED:
	    return "E_FSM_EVENT_READ_NEEDED";
	case E_FSM_EVENT_DATA_WAS_READ:
	    return "E_FSM_EVENT_DATA_WAS_READ";
	case E_FSM_EVENT_INDEX_STORED:
	    return "E_FSM_EVENT_INDEX_STORED";
	case E_FSM_EVENT_CANCEL_READ_NEEDED:
	    return "E_FSM_EVENT_CANCEL_READ_NEEDED";
	case E_FSM_EVENT_LAST:
	    return "E_FSM_EVENT_LAST";
    }
    MS_ASSERT_ZERO("Invalid FSM_EVENT_TYPE to print");
    return "Illegal FSM_EVENT_TYPE";
}

/*===========================================================================*/
const char* DRM_LICENSE_STORE_FILTER::DrmStateToString(_in_ FSM_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmStateToString");
    switch (state)
    {
	case E_FSM_STATE_INVALID:
	    return "E_FSM_STATE_INVALID";
	case E_FSM_STATE_UNCONFIGURED:
	    return "E_FSM_STATE_UNCONFIGURED";
	case E_FSM_STATE_WAITING_READ_NEEDED:
	    return "E_FSM_STATE_WAITING_READ_NEEDED";
	case E_FSM_STATE_WAITING_DATA_WAS_READ:
	    return "E_FSM_STATE_WAITING_DATA_WAS_READ";
	case E_FSM_STATE_STORING_NEW_INDEX:
	    return "E_FSM_STATE_STORING_NEW_INDEX";
	case E_FSM_STATE_CANCELING_READ_NEEDED:
	    return "E_FSM_STATE_CANCELING_READ_NEEDED";
	case E_FSM_STATE_LAST:
	    return "E_FSM_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid FSM_STATE to print");
    return "Illegal FSM_STATE";
}


#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


