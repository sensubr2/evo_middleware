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

/* searchforthis remove after the integartion */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) 
#undef XDEBUG_CONFIG_COMPILE_LEVEL
#define XDEBUG_CONFIG_COMPILE_LEVEL 7
#endif 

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

#ifdef SYSTEM_TYPE_FUSION
  #include "xi64_conversion.h"
#endif /* SYSTEM_TYPE_FUSION  */

} // extern "C"

#include "ms_utils.hpp"
#include "item.hpp"
#include "drm_pull.hpp"
#include "ms_common.hpp"
#include "drm_license_mgr.hpp"
#include "ms_utils.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_LICENSE_MGR_FILTER_FILE_ID, "DRM_LICENSE_MGR_FILTER");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/
uint8_t DRM_LICENSE_MGR_FILTER::s_index_name[MDI_SERVER_INDEXER_MAX_NAME_SIZE];
size_t 	DRM_LICENSE_MGR_FILTER::s_index_name_length = MDI_SERVER_INDEXER_MAX_NAME_SIZE;


/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
MS_STATUS DRM_LICENSE_MGR_FILTER::Init(void)
{
    /*TODO: implentation... */
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_LICENSE_MGR_FILTER::Init");
    SYSTEM_STATUS 		sys_status;
    MS_STATUS 			ms_status 	       = MS_STATUS_OK;
    SYSTEMCONFIG_HANDLE 	systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;

    XDEBUG_TRACE1_0("In");

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_DRM_LICENSE_INDEX,
				   E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER,
				   HandleOpenDrmLicenseIndexJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_DRM_LICENSE_GET_PACKET_SIZE,
				   E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER,
				   HandleGetDRMLicensePacketSizeJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_DRM_LICENSE_LISTENER,
				   E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER,
				   HandleRegisterDRMLicenseListenerJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CONFIGURE_DRM_LICENSE_MGR_FOR_TRANSFER,
				   E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER,
				   HandleConfigureForTransferJob);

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
void DRM_LICENSE_MGR_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");

    XDEBUG_TRACE1_0("In");
}

/*===========================================================================*/
MS_STATUS DRM_LICENSE_MGR_FILTER::DeclareMemory(int num_instances)
{
    return MS_STATUS_OK;
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::SetPassThroughMode()
{
	FSM_RRD_EVENT            RRD_event;
	XDEBUG_DEFINE_FUNC_INFO("SetPassThroughMode");
    XDEBUG_TRACE1_0("In");

	RRD_event.type = E_FSM_RRD_EVENT_SET_PASS_THROUGH_MODE;
	Fsm_RRD(&RRD_event);
}

/*===========================================================================*/
DRM_LICENSE_MGR_FILTER::DRM_LICENSE_MGR_FILTER(_in_ ITEM                     *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_LICENSE_MGR_FILTER_Construct"); 
    XDEBUG_TRACE1_0("In");
    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER;

    /* save pointer to item */
    m_p_item = p_item;

    /* set initial state in state machine */
    m_RRD_state = E_FSM_RRD_STATE_UNCONFIGURED;
    m_LQ_state  = E_FSM_LQ_STATE_IDLE;

    memset(&m_cached_read, 0, sizeof(m_cached_read));
    memset(&m_cached_read_done, 0, sizeof(m_cached_read_done));

    memset(m_assignment_array_after,0,sizeof(m_assignment_array_after));
    memset(m_assignment_array_before,0,sizeof(m_assignment_array_before));

    ZeroTheLicenseArray();

    m_source_quantum_size = 0u;    
    
    XI64SetLong(&m_curr_offset64,0,0); /* XI64_ZERO; */
    m_speed_direction = DRM_L_MGR_SPEED_DIRECTION_PAUSE;
    m_array_direction = DRM_L_MGR_SPEED_DIRECTION_FORWARD;

    m_is_transferring_transcoded_content = false;
    m_num_returned_transfer_assignments = 0;
}

/*===========================================================================*/
DRM_LICENSE_MGR_FILTER::~DRM_LICENSE_MGR_FILTER()
{

}

/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::AttachFilter(_in_ ITEM    *p_item,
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
void DRM_LICENSE_MGR_FILTER::DetachFilter(_in_ ITEM    *p_item,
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
MS_FILTER *DRM_LICENSE_MGR_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return m_p_attached_src->SrcPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DRM_LICENSE_MGR_FILTER::GetDest(_in_ ITEM       *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::Command(_in_ CMD       *p_cmd)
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
void DRM_LICENSE_MGR_FILTER::AttachDest(_in_ ITEM     *p_item,
				 _in_ MS_DEST_PULL *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = 0;

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
				     _in_ const SRC_CMD       *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");

    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag <= E_SRC_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case E_SRC_CMD_SET_POSITION_TAG:
	    HandleSetPositionCommand(p_command);
	    m_p_attached_src->Command(this, p_command);
            break;

	case E_SRC_CMD_NO_ENCRYPTION:
	    XDEBUG_TRACE1_0("got NO_ENCRYPTION command (not passing it backward).");
	    SetPassThroughMode();
	    break;

	case E_SRC_CMD_FILE_READY:
	    MS_ASSERT_ZERO("File ready command not expected");
	    break;

	case E_SRC_CMD_REMUX_RESET:
	    /* should not reach this filter. */
	    MS_ASSERT_ZERO("Remux reset command not expected");
	    break;
	    
	case E_SRC_CMD_HIT_ME:
	    MS_ASSERT_ZERO("Hit me command not expected");
	    break;

	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    MS_ASSERT_ZERO("read requeriment command not expected");
	    break;

        case E_SRC_CMD_FRAME_PROCESSED_TAG:
	    MS_ASSERT_ZERO("frame proccessed command not expected");
	    break;

	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    MS_ASSERT_ZERO("Destination finished consuming data command not expected");
	    break;
	case E_SRC_CMD_FRAME_DECODED:
	    MS_ASSERT_ZERO("FRAME_DECODED command not expected");
	    break;
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    XDEBUG_ERR1_1("Invalid command in Positioner %d", p_command->tag);
            MS_ASSERT_ZERO("Invalid command in Positioner");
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
void DRM_LICENSE_MGR_FILTER::QueryProp(_in_ MS_DEST_PULL      *p_caller,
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

	    m_source_quantum_size = p_query->data.quantum_data.num_bytes;	    

	    MS_ASSERT(m_source_quantum_size != 0u);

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
void DRM_LICENSE_MGR_FILTER::Read(_in_ MS_DEST_PULL  *p_caller,
			 _in_ const SRC_PULL_READ_INFO *p_info)
{
    FSM_RRD_EVENT event;

    /* wrap the read request and fire it the reading fsm */
    event.type = E_FSM_RRD_EVENT_READ;
    event.data.read_data.p_read_info = p_info;
    Fsm_RRD(&event);
}


/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::CancelRead(_in_ MS_DEST_PULL *p_caller)
{
    /* wrap the cancel request and fire it to fsm */
    FSM_RRD_EVENT event;
    event.type = E_FSM_RRD_EVENT_CANCEL_READ;
    Fsm_RRD(&event);
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DRM_LICENSE_MGR_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*****************************************************************************\
  \DestPull interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::AttachSource(_in_ ITEM     *p_item,
				   _in_ MS_SRC_PULL *p_attached_src)
{
    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::DetachSource(_in_ ITEM     *p_item)
{
    m_p_attached_src = 0;

    return;
}

/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::Command(_in_ MS_SRC_PULL  *p_caller,
			      _in_ const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case  E_DEST_CMD_SET_SPEED_TAG:
	    HandleSetSpeedCommand(p_command->data.set_speed_data.speed);
	    m_p_attached_dest->Command(this, p_command);
            break;
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STREAMING_MODE:
            m_p_attached_dest->Command(this, p_command);
	    break;
        case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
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
void DRM_LICENSE_MGR_FILTER::QueryProp(_in_ MS_SRC_PULL       *p_caller,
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
void DRM_LICENSE_MGR_FILTER::ReadDone(
    _in_ MS_SRC_PULL              	*p_caller,
    _in_ MS_STATUS                 	 ms_status,
    _in_ const DEST_PULL_READ_DONE_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadDone");
    FSM_RRD_EVENT event;

    XDEBUG_TRACE2_1("header is %s", MSUTILS::HeaderPointersToString(&p_info->header));
    /* Wrap the read done response and fire it to the fsm  */
    event.type = E_FSM_RRD_EVENT_READ_DONE;
    event.data.read_done_data.ms_status = ms_status;
    event.data.read_done_data.p_read_done_info = (DEST_PULL_READ_DONE_INFO *)p_info;
    Fsm_RRD(&event);
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DRM_LICENSE_MGR_FILTER::DestPullCast2Filter()
{
    return this;
}



/*<<<<<<<<<<<<<<<<<<<<<<<< class private static functions >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleOpenDrmLicenseIndexJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
{
    DRM_LICENSE_MGR_FILTER *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)p_user_data;
    p_drm_license_mgr->HandleOpenDrmLicenseIndexJob(job_id, operation);
}
/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::HandleGetDRMLicensePacketSizeJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
{
    DRM_LICENSE_MGR_FILTER *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)p_user_data;
    p_drm_license_mgr->HandleGetDRMLicensePacketSizeJob(job_id, operation);
}
/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::HandleRegisterDRMLicenseListenerJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
{
    DRM_LICENSE_MGR_FILTER *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)p_user_data;
    p_drm_license_mgr->HandleRegisterDRMLicenseListenerJob(job_id, operation);
}
/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::HandleConfigureForTransferJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
/*!<
  \Description: Handles the job MS_JOB_ID_CONFIGURE_DRM_LICENSE_MGR_FOR_TRANSFER
  \Parameters:
  \- job_id : ID of the job - MS_JOB_ID_CONFIGURE_DRM_LICENSE_MGR_FOR_TRANSFER
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    DRM_LICENSE_MGR_FILTER *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)p_user_data;
    p_drm_license_mgr->HandleConfigureForTransferJob(job_id, operation);
}

/*<<<<<<<<<<<<<<<<<<<<<<<< class private methods >>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
/*=====================  READ_REDA_DONE FSM  ================================*/
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::SetFsmState_RRD(_in_ FSM_RRD_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState_RRD");
    XDEBUG_TRACE2_2("from %s, to %s",
		    DrmRRDStateToString(m_RRD_state),
		    DrmRRDStateToString(state));
    
    m_RRD_state = state;
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::Fsm_RRD(_in_ FSM_RRD_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm_RRD");

    /* sanity check */
    MS_ASSERT((m_RRD_state > E_FSM_RRD_STATE_INVALID) &&
	      (m_RRD_state < E_FSM_RRD_STATE_LAST));
    MS_ASSERT((p_event->type > E_FSM_RRD_EVENT_INVALID) &&
	      (p_event->type < E_FSM_RRD_EVENT_LAST));

    XDEBUG_TRACE2_3("this= %#x received event %s at state %s",
		    this,
                    DrmRRDEventToString(p_event->type),
		    DrmRRDStateToString(m_RRD_state));

    switch(p_event->type)
    {
	case E_FSM_RRD_EVENT_MDI_HANDLER_OPENED:
	    HandleMDIHandlerOpened();
	    break;
	case E_FSM_RRD_EVENT_MDI_HANDLER_CLOSED:
	    HandleMDIHandlerClosed();
	    break;
	case E_FSM_RRD_EVENT_READ:
	    HandleReadEvent(p_event->data.read_data.p_read_info);
	    break;
	case E_FSM_RRD_EVENT_READ_DONE:
	    HandleRRDReadDoneEvent(&(p_event->data.read_done_data));
            break;
	case E_FSM_RRD_EVENT_CANCEL_READ:
	    HandleCancelReadEvent();
            break;
	case E_FSM_RRD_EVENT_QUERY_DONE:
	    HandleRRDQueryDoneEvent();
	    break;	   
	case E_FSM_RRD_EVENT_SET_PASS_THROUGH_MODE:
	    HandleSetPassThroughModeEvent();
	    break;
	case E_FSM_RRD_EVENT_INVALID:	    
	case E_FSM_RRD_EVENT_LAST:
	    MS_ASSERT_ZERO("Unexpected event");
	    break;
    }
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleReadEvent(_in_ const SRC_PULL_READ_INFO  *p_read_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");
    FSM_LQ_EVENT            event;    
    XDEBUG_TRACE2_0("In");
    switch (m_RRD_state)
    {
	
	case E_FSM_RRD_STATE_WAITING_READ:
	    if(IsRangeInArrayTrimmIfNeeded(p_read_info,&m_cached_read))
	    {
		SetFsmState_RRD(E_FSM_RRD_STATE_WAITING_READ_DONE);
		m_p_attached_src->Read(this, &m_cached_read);
	    }
	    else
	    {
		/* store the Read */
		memcpy(&m_cached_read,
		       p_read_info,
		       sizeof(m_cached_read));		
		SetFsmState_RRD(E_FSM_RRD_STATE_WAITING_RANGE);
		/* send event to License Query FSM */
		event.type = E_FSM_LQ_EVENT_NEED_RANGE;
		Fsm_LQ(&event);		
	    }
	    break;
	case E_FSM_RRD_STATE_PASS_THROUGH:
		m_p_attached_src->Read(this, p_read_info);
	    break;
	case E_FSM_RRD_STATE_UNCONFIGURED:
	case E_FSM_RRD_STATE_WAITING_RANGE:
	case E_FSM_RRD_STATE_WAITING_READ_DONE:
	case E_FSM_RRD_STATE_INVALID:
	case E_FSM_RRD_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleRRDReadDoneEvent(_in_ READ_DONE_DATA *p_read_done_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRRDReadDoneEvent");
    FSM_LQ_EVENT            event;
    bool ret;
    XDEBUG_TRACE2_0("In");

    switch (m_RRD_state)
    {
	case E_FSM_RRD_STATE_WAITING_READ_DONE:
	    MS_ASSERT(MS_STATUS_OK == p_read_done_data->ms_status);

	    ret = IsReadInOneRange(p_read_done_data->p_read_done_info->header.packet_bytes_data);
	    if(ret == false)
	    {
		/* sanity check - this read is all in one sublicense */
		MS_ASSERT_ZERO("IsReadInOneRange returned false.");
	    }

	    /* update the Dest Content Header (if a new sublicense)*/
	    UpdateDCHIfNeeded(p_read_done_data->p_read_done_info);	    	    
	    /* change state */
	    SetFsmState_RRD(E_FSM_RRD_STATE_WAITING_READ);
	    /* send event to License Query FSM */
	    event.type = E_FSM_LQ_EVENT_READ_DONE;
	    event.data.read_done_data = *p_read_done_data;	    
	    Fsm_LQ(&event);
	    /* pass the read done downstream */
	    m_p_attached_dest->ReadDone(this,
					p_read_done_data->ms_status,
					p_read_done_data->p_read_done_info);
	    break;
	case E_FSM_RRD_STATE_PASS_THROUGH:
	    m_p_attached_dest->ReadDone(this,
					p_read_done_data->ms_status,
					p_read_done_data->p_read_done_info);
	    break;
	case E_FSM_RRD_STATE_UNCONFIGURED:
        case E_FSM_RRD_STATE_WAITING_RANGE:
	case E_FSM_RRD_STATE_WAITING_READ:

        case E_FSM_RRD_STATE_INVALID:
        case E_FSM_RRD_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}


/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleCancelReadEvent()
{ 
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadEvent");
    XDEBUG_TRACE1_0("In");

    switch (m_RRD_state)
    {
	case E_FSM_RRD_STATE_WAITING_READ_DONE:
	case E_FSM_RRD_STATE_PASS_THROUGH:
	    XDEBUG_TRACE1_0("got Cancel Event - pass the cancel read upstream .");
	    /* pass the cancel read upstream */
	    m_p_attached_src->CancelRead(this);
	    break;	       
	case E_FSM_RRD_STATE_WAITING_RANGE:
	    /* change state */
	    SetFsmState_RRD(E_FSM_RRD_STATE_WAITING_READ);
	    /* store empty read done */
            memset(&m_cached_read_done,0,sizeof(m_cached_read_done));
	    /* issue empty ReadDone */	    
	    m_p_attached_dest->ReadDone(this, MS_STATUS_OK, &m_cached_read_done);
	    break;

	case E_FSM_RRD_STATE_UNCONFIGURED:        
        case E_FSM_RRD_STATE_WAITING_READ:        
        case E_FSM_RRD_STATE_INVALID:
        case E_FSM_RRD_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

void DRM_LICENSE_MGR_FILTER::HandleRRDQueryDoneEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRRDQueryDoneEvent");
    XDEBUG_TRACE2_0("In");
    switch (m_RRD_state)
    {
	case E_FSM_RRD_STATE_WAITING_RANGE:	    
	    if(IsRangeInArrayTrimmIfNeeded(&m_cached_read, &m_cached_read))
            {
                SetFsmState_RRD(E_FSM_RRD_STATE_WAITING_READ_DONE);
                m_p_attached_src->Read(this, &m_cached_read);
            }
            else
            {
		MS_ASSERT_ZERO("No Range for this read request");
	    }
            break;
	case E_FSM_RRD_STATE_WAITING_READ:
	case E_FSM_RRD_STATE_WAITING_READ_DONE:
        case E_FSM_RRD_STATE_PASS_THROUGH:
	    break;
        case E_FSM_RRD_STATE_UNCONFIGURED:
        case E_FSM_RRD_STATE_INVALID:
        case E_FSM_RRD_STATE_LAST:
            MS_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

void DRM_LICENSE_MGR_FILTER::HandleSetPassThroughModeEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetPassThroughModeEvent");
    XDEBUG_TRACE2_0("In");
    switch (m_RRD_state)
    {
        case E_FSM_RRD_STATE_UNCONFIGURED:        
        case E_FSM_RRD_STATE_WAITING_READ:
        case E_FSM_RRD_STATE_PASS_THROUGH:
        case E_FSM_RRD_STATE_WAITING_RANGE: /* ? */	 
            SetFsmState_RRD(E_FSM_RRD_STATE_PASS_THROUGH);
            break; 
        case E_FSM_RRD_STATE_WAITING_READ_DONE:
        case E_FSM_RRD_STATE_INVALID:
        case E_FSM_RRD_STATE_LAST:
            MS_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

void DRM_LICENSE_MGR_FILTER::HandleMDIHandlerOpened()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMDIHandlerOpened");
    XDEBUG_TRACE1_0("In");
    switch (m_RRD_state)
    {
	case E_FSM_RRD_STATE_UNCONFIGURED:
	    /* change state */
	    SetFsmState_RRD(E_FSM_RRD_STATE_WAITING_READ);
	    break;
	case E_FSM_RRD_STATE_PASS_THROUGH:
	    XDEBUG_TRACE1_0("in pass through mode, ignoring.");
	    break;
        case E_FSM_RRD_STATE_WAITING_RANGE:
        case E_FSM_RRD_STATE_WAITING_READ:
        case E_FSM_RRD_STATE_WAITING_READ_DONE:
        case E_FSM_RRD_STATE_INVALID:
        case E_FSM_RRD_STATE_LAST:
            MS_ASSERT_ZERO("Event at unexpected state");
            break;
    }

}

void DRM_LICENSE_MGR_FILTER::HandleMDIHandlerClosed()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMDIHandlerClosed");
    XDEBUG_TRACE1_0("In");
    switch (m_RRD_state)
    {
        case E_FSM_RRD_STATE_WAITING_READ:
        case E_FSM_RRD_STATE_PASS_THROUGH:
	    /* change state */
	    SetFsmState_RRD(E_FSM_RRD_STATE_UNCONFIGURED);
	    break;
	case E_FSM_RRD_STATE_UNCONFIGURED:
        case E_FSM_RRD_STATE_WAITING_RANGE:
        case E_FSM_RRD_STATE_WAITING_READ_DONE:
        case E_FSM_RRD_STATE_INVALID:
        case E_FSM_RRD_STATE_LAST:
            MS_ASSERT_ZERO("Event at unexpected state");
            break;
    }

}


/*===========================================================================*/
/*=====================  LICENSE QUERY FSM  =================================*/
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::SetFsmState_LQ(_in_ FSM_LQ_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState_LQ");
    XDEBUG_TRACE2_2("from %s, to %s",
		    DrmLQStateToString(m_LQ_state),
		    DrmLQStateToString(state));
    
    m_LQ_state = state;
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::Fsm_LQ(_in_ FSM_LQ_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm_LQ");

    /* sanity check */
    MS_ASSERT((m_LQ_state > E_FSM_LQ_STATE_INVALID) &&
	      (m_LQ_state < E_FSM_LQ_STATE_LAST));
    MS_ASSERT((p_event->type > E_FSM_LQ_EVENT_INVALID) &&
	      (p_event->type < E_FSM_LQ_EVENT_LAST));

    XDEBUG_TRACE2_3("this= %#x received event %s at state %s",
		    this,
                    DrmLQEventToString(p_event->type),
		    DrmLQStateToString(m_LQ_state));

    switch(p_event->type)
    {

	case E_FSM_LQ_EVENT_QUERY_DONE:
	    HandleLQQueryDoneEvent();
	    break;
	case E_FSM_LQ_EVENT_UPDATE_ARRAY:
	    HandleUpdateArrayEvent();
	    break;
	case E_FSM_LQ_EVENT_MDI_INDEXER_NEW_SUBLICENSE:
	    HandleMDIIndexerNewSublicenseEvent();
	    break;
	case E_FSM_LQ_EVENT_SET_POS_OR_INVERT_SPEED:
	    HandleSetPosOrInvertSpeedEvent();
	    break;
	case E_FSM_LQ_EVENT_READ_DONE:
	    HandleLQReadDoneEvent(&(p_event->data.read_done_data));
	    break;
	case E_FSM_LQ_EVENT_NEED_RANGE:
	    HandleNeedRangeEvent();
	    break;
	case E_FSM_LQ_EVENT_UNREGISTER:
	    HandleUnregisterEvent();
	    break;
	case E_FSM_LQ_EVENT_UNREGISTER_DONE:
	    HandleUnregisterDoneEvent();
	    break;
	case E_FSM_LQ_EVENT_INVALID:	    
	case E_FSM_LQ_EVENT_LAST:	    
	    MS_ASSERT_ZERO("Unexpected event");
	    break;
    }
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleLQQueryDoneEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleLQQueryDoneEvent");
    FSM_RRD_EVENT            RRD_event;
    FSM_LQ_EVENT            LQ_event;
    XDEBUG_TRACE2_0("In");
    switch (m_LQ_state)
    {
	case E_FSM_LQ_STATE_WAITING_QUERY:
	    /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_IDLE);
	    /* send event to Read/Read Done FSM */
            RRD_event.type = E_FSM_RRD_EVENT_QUERY_DONE;
            Fsm_RRD(&RRD_event);
	    break;
	case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
	    /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_UNREGISTERING);

	    /* Do Unregister */
	    DoUnregisterDRMListener();
	    break;

	case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:
	    UpdateArrayValidity();
	    /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_IDLE);
            /* send event to License Query FSM */
            LQ_event.type = E_FSM_LQ_EVENT_UPDATE_ARRAY;
            Fsm_LQ(&LQ_event);
	    break;       
        case E_FSM_LQ_STATE_IDLE:	
	case E_FSM_LQ_STATE_UNREGISTERING:
	case E_FSM_LQ_STATE_INVALID:
	case E_FSM_LQ_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleUpdateArrayEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUpdateArrayEvent");
    FSM_RRD_EVENT            RRD_event;
    XDEBUG_TRACE2_0("In");
    switch (m_LQ_state)
    {	
        case E_FSM_LQ_STATE_IDLE:

	    if( (!HasEnoughRanges()) && (!m_already_read_all_sublicenses) )
	    {
		/* change state */
		SetFsmState_LQ(E_FSM_LQ_STATE_WAITING_QUERY);
		/* call MSM indexer for needed query */
		QueryLicense();
	    }
	    else
	    {
		/* TODO: hack - RRD FSM failed to get the query_done event. This a workaround for that. (EREZ)*/
		/* send event to Read/Read Done FSM */
		RRD_event.type = E_FSM_RRD_EVENT_QUERY_DONE;
		Fsm_RRD(&RRD_event);	
	    }
	    break;
	case E_FSM_LQ_STATE_WAITING_QUERY:
	case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:
	case E_FSM_LQ_STATE_UNREGISTERING:
	case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
	case E_FSM_LQ_STATE_INVALID:
	case E_FSM_LQ_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleMDIIndexerNewSublicenseEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMDIIndexerNewSublicenseEvent");
    FSM_LQ_EVENT            LQ_event;
    XDEBUG_TRACE1_0("In");

    /* mark that we have nor read all sublicenses */
    m_already_read_all_sublicenses = false;

    switch (m_LQ_state)
    {
        case E_FSM_LQ_STATE_IDLE:
	    /* send event to License Query FSM */
            LQ_event.type = E_FSM_LQ_EVENT_UPDATE_ARRAY;
            Fsm_LQ(&LQ_event);
	    break;
	case E_FSM_LQ_STATE_WAITING_QUERY:
	    /* change state */
	    SetFsmState_LQ(E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE);
	    break;
	case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:	
	case E_FSM_LQ_STATE_UNREGISTERING:    
	case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
	    /* Do Nothing */
	    break;
	case E_FSM_LQ_STATE_INVALID:
	case E_FSM_LQ_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleSetPosOrInvertSpeedEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetPosOrInvertSpeedEvent");
    FSM_LQ_EVENT            LQ_event;
    XDEBUG_TRACE1_0("In");
    
    /* new pos Or Invert Speed -> need to reQuery */
    m_already_read_all_sublicenses = false;

    switch (m_LQ_state)
    {
        case E_FSM_LQ_STATE_IDLE:
	    UpdateArrayValidity(); 
	    /* send event to License Query FSM */
            LQ_event.type = E_FSM_LQ_EVENT_UPDATE_ARRAY;
            Fsm_LQ(&LQ_event);
            break;
	case E_FSM_LQ_STATE_WAITING_QUERY:
	    /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE);
            break;
	case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:
	    /* Do Nothing */
            break;
	case E_FSM_LQ_STATE_UNREGISTERING:
        case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
	case E_FSM_LQ_STATE_INVALID:
	case E_FSM_LQ_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleLQReadDoneEvent(_in_ READ_DONE_DATA *p_read_done_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleLQReadDoneEvent");
    FSM_LQ_EVENT            LQ_event;
    XDEBUG_TRACE2_0("In");
    switch (m_LQ_state)
    {
        case E_FSM_LQ_STATE_IDLE:
	    AddToCurrPos(p_read_done_data->p_read_done_info->header.packet_bytes_data);
	    UpdateArrayValidity();
	    /* send event to License Query FSM */
            LQ_event.type = E_FSM_LQ_EVENT_UPDATE_ARRAY;
            Fsm_LQ(&LQ_event);
	    break;
	case E_FSM_LQ_STATE_WAITING_QUERY:
	    AddToCurrPos(p_read_done_data->p_read_done_info->header.packet_bytes_data);
	    /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE);
            break;
	case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:
	    AddToCurrPos(p_read_done_data->p_read_done_info->header.packet_bytes_data);
	    break;

	case E_FSM_LQ_STATE_UNREGISTERING:
        case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
	case E_FSM_LQ_STATE_INVALID:
	case E_FSM_LQ_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleNeedRangeEvent(){
    XDEBUG_DEFINE_FUNC_INFO("HandleNeedRangeEvent");
    FSM_LQ_EVENT            LQ_event;
    XDEBUG_TRACE1_0("In");

    /* no reason for new sublicenses but if the RRD ask for it we will query */
    m_already_read_all_sublicenses = false;

    switch (m_LQ_state)
    {
        case E_FSM_LQ_STATE_IDLE:
	    /* send event to License Query FSM */
            LQ_event.type = E_FSM_LQ_EVENT_UPDATE_ARRAY;
            Fsm_LQ(&LQ_event);
	    break;
	case E_FSM_LQ_STATE_WAITING_QUERY:
	    /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE);
	    break;
	case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:
	    /* Do Nothing */
	    break;
	    
	case E_FSM_LQ_STATE_UNREGISTERING:
        case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
	case E_FSM_LQ_STATE_INVALID:
	case E_FSM_LQ_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleUnregisterEvent(){
    XDEBUG_DEFINE_FUNC_INFO("HandleUnregisterEvent");
    XDEBUG_TRACE1_0("In");
    switch (m_LQ_state)
    {
        case E_FSM_LQ_STATE_IDLE:
	    /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_UNREGISTERING);
	    /* Do Unregister */
	    DoUnregisterDRMListener();
	    break;
	case E_FSM_LQ_STATE_WAITING_QUERY:
	case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:
	    /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY);
            break;
	case E_FSM_LQ_STATE_UNREGISTERING:
        case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
	case E_FSM_LQ_STATE_INVALID:
	case E_FSM_LQ_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleUnregisterDoneEvent(){
    XDEBUG_DEFINE_FUNC_INFO("HandleUnregisterDoneEvent");
    XDEBUG_TRACE1_0("In");
    switch (m_LQ_state)
    {
        case E_FSM_LQ_STATE_UNREGISTERING:	    
            /* change state */
            SetFsmState_LQ(E_FSM_LQ_STATE_IDLE);
            /* issue job Done */
	    m_p_item->JobUndone(MS_JOB_ID_REGISTER_DRM_LICENSE_LISTENER);
            break;
        case E_FSM_LQ_STATE_WAITING_QUERY:
        case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:
        case E_FSM_LQ_STATE_IDLE:
        case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
        case E_FSM_LQ_STATE_INVALID:
        case E_FSM_LQ_STATE_LAST:
            MS_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}


/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleSetPositionCommand(_in_ const SRC_CMD       *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetPositionCommand");
    FSM_LQ_EVENT            LQ_event;
    XDEBUG_TRACE1_0("In");    

    /* calculate offset in file in bytes */
    XI64Mul(&m_curr_offset64,
	    &p_command->data.set_position_data.position,
	    &m_packet_size64);
  
    /* send event to License Query FSM */
    LQ_event.type = E_FSM_LQ_EVENT_SET_POS_OR_INVERT_SPEED;
    Fsm_LQ(&LQ_event);    

}


/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleSetSpeedCommand(_in_ XLONG new_speed)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSpeedCommand");
    FSM_LQ_EVENT            LQ_event;
    int prev_speed_direction = m_speed_direction;    

    XDEBUG_TRACE1_2("In. new_speed=%d m_speed_direction=%d",new_speed,m_speed_direction);
    if(new_speed > 0)
    {
	m_speed_direction = DRM_L_MGR_SPEED_DIRECTION_FORWARD;
    }
    else if(new_speed < 0)
    {
	m_speed_direction = DRM_L_MGR_SPEED_DIRECTION_BACKWARD;
    }
    else /* (new_speed == 0) */
    {
	m_speed_direction = DRM_L_MGR_SPEED_DIRECTION_PAUSE;
    }

    /* if Is Invert Speed Direction */
    if ((prev_speed_direction != m_speed_direction) &&
	(m_speed_direction != DRM_L_MGR_SPEED_DIRECTION_PAUSE))
    {
	XDEBUG_TRACE1_1("speed Direction Inverted sending %s event.",
			DrmLQEventToString(E_FSM_LQ_EVENT_SET_POS_OR_INVERT_SPEED));
	/* send event to License Query FSM */
	LQ_event.type = E_FSM_LQ_EVENT_SET_POS_OR_INVERT_SPEED;
	Fsm_LQ(&LQ_event);    
    }
}



bool DRM_LICENSE_MGR_FILTER::IsReadInOneRange(XULONG num_read_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("IsReadInOneRange");
    XI64    tmp_start_packet64, tmp_end_packet64;
    int i;
    bool ret = true;
    XDEBUG_TRACE2_1("In num_read_bytes=%d",num_read_bytes); 

    /* calculate packet number in current position */
    getCurrOffsetInPackets(&tmp_start_packet64);

    XDEBUG_TRACE2_1("tmp_start_packet64=%s",XI64ToChar(&tmp_start_packet64));
    XDEBUG_TRACE2_1("m_curr_offset64=%s",XI64ToChar(&m_curr_offset64));
    XDEBUG_TRACE2_1("m_packet_size64=%s",XI64ToChar(&m_packet_size64));

    /* calculate packet number in (current position + num_bytes)    */
    XI64SetLong(&tmp_end_packet64,
                0 , (num_read_bytes/m_packet_size));

    XDEBUG_TRACE2_1("tmp_end_packet64=%s",XI64ToChar(&tmp_end_packet64));

    XI64Add(&tmp_end_packet64,
            &tmp_start_packet64,&tmp_end_packet64);

    XDEBUG_TRACE2_1("After add tmp_end_packet64=%s",XI64ToChar(&tmp_end_packet64));
    
    i = GetCellForPacket(&tmp_start_packet64);
    if((i >= 0) && (i < LICENSE_MGR_DATA_ARRAY_SIZE))
    {
	/* found cell for this packet */
	XDEBUG_TRACE2_1("comparing if tmp_end_packet64=%s",XI64ToChar(&tmp_end_packet64));
	XDEBUG_TRACE2_1("is GR from m_license_mgr_data[i].last_packet=%s",XI64ToChar(&m_license_mgr_data[i].last_packet));

	/* if the requested range ends after this cell - need to trimm(this range is across two licences) */
	if(XI64GR(&tmp_end_packet64, &m_license_mgr_data[i].last_packet))
	{
	    XDEBUG_TRACE1_0("ERROR - This Read is across 2 sublicenses (read done stage).");
	    ret = false;
	}
    }
    else
    {
        /* no cell for this packet */
	XDEBUG_TRACE1_0("No valid sublicense for this requested Range.");
    }
    XDEBUG_TRACE2_1("returning %s",BOOL_TO_STRING(ret));
    return ret;    


}

/*===========================================================================*/
bool DRM_LICENSE_MGR_FILTER::IsRangeInArrayTrimmIfNeeded(_in_ const SRC_PULL_READ_INFO  *p_read_info,
							    _out_ SRC_PULL_READ_INFO  *p_out_read_info)
{
    XDEBUG_DEFINE_FUNC_INFO("IsRangeInArrayTrimmIfNeeded");
    int i = m_data_start_idx;
    bool ret = false;    
    XI64 	tmp_start_packet64, tmp_end_packet64, tmp_XI64;    
    XLONG high,num_bytes = p_read_info->num_bytes;
    XULONG low;

    XDEBUG_TRACE2_0("In");        

    /* copy the Read info*/
    memcpy(p_out_read_info,
	   p_read_info,
	   sizeof(SRC_PULL_READ_INFO));

    /* calculate packet number in current position */
    getCurrOffsetInPackets(&tmp_start_packet64);
    
    /* calculate packet number in (current position + num_bytes)    */
    XI64SetLong(&tmp_end_packet64, 
		0 , (num_bytes/m_packet_size));
    XI64Add(&tmp_end_packet64,
	    &tmp_start_packet64,&tmp_end_packet64);
   
    i = GetCellForPacket(&tmp_start_packet64);
    if((i >= 0) && (i < LICENSE_MGR_DATA_ARRAY_SIZE))
    {
        /* found cell for this packet */
	
	/* if the requested range ends after this cell - need to trimm(this range is across two licences) */	
	if(XI64GR(&tmp_end_packet64, &m_license_mgr_data[i].last_packet))
	{
	    /* calc the extra read length - the value from cell end to request end */
	    XI64Sub(&tmp_XI64, &tmp_end_packet64, &m_license_mgr_data[i].last_packet);
	    XI64GetLong(&tmp_XI64, &high , &low);
	    /* if high != 0 then there is some calc error */
	    MS_ASSERT(high==0);
	    
	    XDEBUG_TRACE2_2("low=%d m_packet_size=%d",low,m_packet_size);
	    /* trimm the read request */
	    p_out_read_info->num_bytes -= (low*m_packet_size);
	    

	    /* if we have room in the first location */
	    if(p_out_read_info->max_bytes > p_out_read_info->num_bytes)
	    {
		p_out_read_info->max_bytes  = ROUND_UP(p_out_read_info->num_bytes, m_source_quantum_size);
	    }
	    else
	    {
		p_out_read_info->max_bytes_aux  = ROUND_UP(p_out_read_info->num_bytes, m_source_quantum_size) - p_out_read_info->max_bytes;
	    }


	    
	    XDEBUG_TRACE2_6("Trimm read request to fit sublicense end " \
			    "original num_bytes=%d new num_bytes=%d "\
			    "original max_bytes=%d new max_bytes=%d" \
			    "original max_bytes_aux=%d new max_bytes_aux=%d",
			    p_read_info->num_bytes,
			    p_out_read_info->num_bytes,
			    p_read_info->max_bytes,
			    p_out_read_info->max_bytes,
			    p_read_info->max_bytes_aux,
                            p_out_read_info->max_bytes_aux);
	}
	else
	{
	    XDEBUG_TRACE2_3("No Trimm is needed for this requested Range. " \
			    "num_bytes=%d "				\
			    "max_bytes=%d "				\
			    "max_bytes_aux=%d ",			    
			    p_out_read_info->num_bytes,
			    p_out_read_info->max_bytes,
                            p_out_read_info->max_bytes_aux);

/* 	    /\* debug prints of all the array *\/ */
	    /* TODO searchforthis this was in comments. Add back to comments again. */	    
	    printCurrentStatus();

	}
	ret = true;
    }
    else
    {
        /* no cell for this packet */
		XDEBUG_TRACE1_1("No valid %s for this requested Range.", (m_is_transferring_transcoded_content == true)?"transcode-transfer assignment":"sublicense");
    }
    
    XDEBUG_TRACE2_1("returning IsRangeInArray=%s",BOOL_TO_STRING(ret)); 
    return ret;    
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::UpdateDCHIfNeeded(_in_ DEST_PULL_READ_DONE_INFO      *p_read_done_info)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateDCHIfNeeded");
    XDEBUG_TRACE2_0("In");

    XDEBUG_TRACE2_1("m_is_new_sublicense=%s",BOOL_TO_STRING(m_is_new_sublicense));

    if(m_is_new_sublicense)
    {	    
	/* sanity check */
	MS_ASSERT(m_license_mgr_data[m_data_curr_idx].license_state == E_LICENSE_VALID);
	
	/* for playback - update the sublicense in the read done info */
	if (m_is_transferring_transcoded_content == false)
	  {
	p_read_done_info->header.drm_info.sub_license_info.is_valid = XTRUE;
	p_read_done_info->header.drm_info.sub_license_info.length = m_license_mgr_data[m_data_curr_idx].data_length;
	memcpy(p_read_done_info->header.drm_info.sub_license_info.info,
	       m_license_mgr_data[m_data_curr_idx].sublicense_buffer,
	       m_license_mgr_data[m_data_curr_idx].data_length);
	
	XDEBUG_TRACE1_3("Update DCH with new valid Sublicense is_valid=%s length=%d sublicense_buffer=%s",
			XBOOL_TO_STRING(p_read_done_info->header.drm_info.sub_license_info.is_valid),
			p_read_done_info->header.drm_info.sub_license_info.length,
			SublicenseToString(p_read_done_info->header.drm_info.sub_license_info.info,
					   p_read_done_info->header.drm_info.sub_license_info.length));                
	  }

	/* when transferring transcoded content, update the IV and the append points into the read done info, 
	   based on the assigment mask */
	else
	  {
		
			XDEBUG_TRACE1_3("Got Read Done, We have a new transfer assignment or sublicense. m_data_curr_idx=%d mask of this index=%d packet number of assignment=%s", 
							m_data_curr_idx, 
							m_transfer_assignments[m_data_curr_idx].mask, 
							XI64ToChar(&m_transfer_assignments[m_data_curr_idx].packet_num));

			
			/* if IV is pressent, copy it. */
			if (m_transfer_assignments[m_data_curr_idx].mask & MDI_SERVER_ASSIGNMENT_MASK_IV)
			{
				MS_ASSERT(m_transfer_assignments[m_data_curr_idx].u.iv.iv_buf_size == 16);

				/* TODO: Searchforthis: Check if the IV should be copied into the DCH - if there's no gauruntee that the pointer to IV's buffer will be valid all the time, this will not work and then we'll have to copy the IV into a buffer inside the DCH... This depends on if the m_data_curr_idx keeps increasing with new queries for new assignments ( Then we are OK )or if it overwrites them on every query. (We may have a problem) */  
			
				/* memcpy(p_read_done_info->header.drm_info.iv_info.p_buf, m_transfer_assignments[m_data_curr_idx].u.iv.iv_buffer, m_transfer_assignments[m_data_curr_idx].u.iv.iv_buf_size); 	 */

				p_read_done_info->header.drm_info.iv_info.p_buf = m_transfer_assignments[m_data_curr_idx].u.iv.iv_buffer;
				p_read_done_info->header.drm_info.iv_info.is_valid 	 = XTRUE;
				p_read_done_info->header.drm_info.iv_info.length     = m_transfer_assignments[m_data_curr_idx].u.iv.iv_buf_size;
			}
			
			/* Set the append point to true if needed	 */
			if (m_transfer_assignments[m_data_curr_idx].mask & MDI_SERVER_ASSIGNMENT_MASK_APPEND_POINT)
			{
				p_read_done_info->header.is_transcode_discontinuity 	 = XTRUE;
			}
	  }
	m_is_new_sublicense = false;

	/*searchforthis remove this print after integration*/
    XDEBUG_TRACE1_1("DRM info in this header = %s",
		    MSUTILS::HeaderDrmInfoToString(&p_read_done_info->header));

    }
	/* TODO searchforthis remove print after integration*/
	else
	{
		XDEBUG_TRACE1_1("Got Read Done, not a new transfer assignment or sublicense. m_is_new_sublicense=%d", m_is_new_sublicense);
		/*searchforthis remove this print after integration*/
		XDEBUG_TRACE1_1("DRM info in this header = %s",
						MSUTILS::HeaderDrmInfoToString(&p_read_done_info->header));
    }
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::UpdateArrayValidity()
{
/* need to find current position in array (set current idx) else all array is invalid*/
/* if array direction != speed direction then all other celles are invalid(can be improved to switch valid cells to correct position) */
/*   else - all cells from this point until end idx are valid.(no need to do anything) */
/*          all cells NUM_LICENSES_BEFORE_CURR_POS position befoe this point and not before start are valid */
    XDEBUG_DEFINE_FUNC_INFO("UpdateArrayValidity");
    int j,i = m_data_start_idx;
    XI64    tmp_start_packet64;    
    XDEBUG_TRACE2_0("In");
 
    /* calculate packet number in current position */
    getCurrOffsetInPackets(&tmp_start_packet64);
    
    /* find current position in array */
    i = GetCellForPacket(&tmp_start_packet64);
    if(i != DRM_L_MGR_INVALID_INDEX)
    {
	XDEBUG_TRACE2_1("got index i=%d",i);
        /* found packet cell */
	/* if new sublicense */
	if(m_data_curr_idx != i ||
	   m_license_mgr_data[m_data_curr_idx].license_state != E_LICENSE_VALID)
	{
	    /* set current idx */
	    m_data_curr_idx = i;
	    m_is_new_sublicense = true;
	    XDEBUG_TRACE2_1("setting m_is_new_sublicense to true. m_data_curr_idx=%d",m_data_curr_idx);
	}
	if((m_array_direction == m_speed_direction) ||
	   (m_speed_direction == DRM_L_MGR_SPEED_DIRECTION_PAUSE))
	{
	    XDEBUG_TRACE2_0("array in same direction.");
	    /* same direction */
	    /* if I have too much ranges before */
	    if(GetIndexInRange(m_data_curr_idx - m_data_start_idx) > NUM_LICENSES_BEFORE_CURR_POS)
	    {
		/* go from start to curr - NUM_LICENSES_BEFORE_CURR_POS and invalid the cells */	    	   
		while(m_data_start_idx != 
		      (GetIndexInRange(m_data_curr_idx - NUM_LICENSES_BEFORE_CURR_POS)))
		{
		    m_license_mgr_data[m_data_start_idx].license_state = E_LICENSE_INVALID;
		    /* the array is a cyclic array */
		    m_data_start_idx = GetIndexInRange(m_data_start_idx + 1);
		}
	    }
	}
	else
	{
	    XDEBUG_TRACE2_0("array in changed direction.");
            /* switch direction */
	    /* invalidate all the array besides curr idx*/
	    for(j=0; j<LICENSE_MGR_DATA_ARRAY_SIZE; j++)
	    {
		m_license_mgr_data[j].license_state = E_LICENSE_INVALID;
	    }

	    m_license_mgr_data[m_data_curr_idx].license_state = E_LICENSE_VALID;
	    m_data_start_idx = m_data_curr_idx;
	    m_data_end_idx = m_data_curr_idx;

	}
    }
    else
    {
	XDEBUG_TRACE2_0("no cell for this packet.");
	/* no cell for this packet */
	/* invalidate all the array */
	ZeroTheLicenseArray();
    }    
}

void DRM_LICENSE_MGR_FILTER::ZeroTheLicenseArray()
{
    memset(m_license_mgr_data,0,sizeof(m_license_mgr_data));

    m_data_curr_idx  = 0;
    m_data_start_idx = 0;
    m_data_end_idx   = 0;    

    m_is_new_sublicense = true;
    m_already_read_all_sublicenses = false;
}

/*===========================================================================*/
bool DRM_LICENSE_MGR_FILTER::HasEnoughRanges()
{
    XDEBUG_DEFINE_FUNC_INFO("HasEnoughRanges");
    XDEBUG_TRACE2_0("In");
    /* TODO remove this print after the integration */
    /* TODO: make sure that this function is not called on every read() from the destination filter. */
    XDEBUG_TRACE1_3("remove me: m_data_curr_idx = %d m_data_start_idx=%d m_data_end_idx=%d", m_data_curr_idx, m_data_start_idx, m_data_end_idx);

    bool ret = ((GetIndexInRange(m_data_curr_idx - m_data_start_idx) >= NUM_LICENSES_BEFORE_CURR_POS) &&
		(GetIndexInRange(m_data_end_idx  - m_data_curr_idx)  >= MIN_LICENSES_AFTER_CURR_POS)   &&
		(m_license_mgr_data[m_data_curr_idx].license_state != E_LICENSE_INVALID));

    XDEBUG_TRACE2_1("returning %s",BOOL_TO_STRING(ret));
    return ret;
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::SetArrayDirection()
{
    XDEBUG_DEFINE_FUNC_INFO("SetArrayDirection");
    if(m_speed_direction != DRM_L_MGR_SPEED_DIRECTION_PAUSE)
    {
	m_array_direction = m_speed_direction;
    }
    XDEBUG_TRACE2_1("m_array_direction=%d",m_array_direction);      
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::SetLastPackets()
{
    XDEBUG_DEFINE_FUNC_INFO("SetLastPackets");
    XDEBUG_TRACE2_0("In");
    int i;
    /* will be (num licenses - 1) */
    int num_licenses_to_set_last_packet = GetIndexInRange(m_data_end_idx  - m_data_start_idx);

    /* set all cells to max */
    for(i=0; i<LICENSE_MGR_DATA_ARRAY_SIZE; i++)
    {
	XI64Set(&m_license_mgr_data[i].last_packet, &ms_max64);
    } 

    if(m_array_direction == DRM_L_MGR_SPEED_DIRECTION_FORWARD)
    {
	/* set the last_packet field */
	for(i=0; i<num_licenses_to_set_last_packet; i++)
	{
	    XI64Set(&m_license_mgr_data[GetIndexInRange(m_data_start_idx + i)].last_packet,
                    &m_license_mgr_data[GetIndexInRange(m_data_start_idx + i + 1)].first_packet);
	}
    }
    else /* m_array_direction == DRM_L_MGR_SPEED_DIRECTION_BACKWARD */
    {
	/* set the last_packet field */
        for(i=0; i<num_licenses_to_set_last_packet; i++)
        {
	    XI64Set(&m_license_mgr_data[GetIndexInRange(m_data_end_idx - i)].last_packet,
                    &m_license_mgr_data[GetIndexInRange(m_data_end_idx - (i + 1))].first_packet);
	}
    }
}
/*===========================================================================*/
/* searchforthis: may be there should be a second function called query transfer assignments? -- but the logic will be in 2 functions...  */
void DRM_LICENSE_MGR_FILTER::QueryLicense()
{
    XDEBUG_DEFINE_FUNC_INFO("QueryLicense");
    int i,index;
    int num_of_valid_cells_from_curr_pos, 
	num_of_valid_cells_before_curr_pos,
	num_after_to_query,
	num_before_to_query;

    DRM_LICENSE_QUERY_PARAMS query_before,query_after;

    XDEBUG_TRACE1_1("In, m_is_transferring_transcoded_content=%s", BOOL_TO_STRING(m_is_transferring_transcoded_content));

    /* the number of valid cells from current to end (include current cell) */
    num_of_valid_cells_from_curr_pos  = GetIndexInRange(m_data_end_idx  - m_data_curr_idx);
    if(m_license_mgr_data[m_data_curr_idx].license_state == E_LICENSE_VALID)
    {	
	num_of_valid_cells_from_curr_pos++;
    }
    /* the number of valid cells from current to start (NOT include current cell) */
    num_of_valid_cells_before_curr_pos = GetIndexInRange(m_data_curr_idx - m_data_start_idx);
    
    /* the number of cells need to be requested */
    num_after_to_query  = (LICENSE_MGR_DATA_ARRAY_SIZE - (num_of_valid_cells_from_curr_pos + NUM_LICENSES_BEFORE_CURR_POS));
    num_before_to_query = (NUM_LICENSES_BEFORE_CURR_POS - num_of_valid_cells_before_curr_pos);

    /* TODO: hack - make sure that num_after_to_query and num_before_to_query are not negative */
    num_after_to_query = (num_after_to_query < 0)? 0:num_after_to_query;
    num_before_to_query = (num_after_to_query < 0)? 0:num_before_to_query;


    XDEBUG_TRACE2_4("num_of_valid_cells_from_curr_pos=%d, "	\
		    "num_of_valid_cells_before_curr_pos=%d, "	\
		    "num_after_to_query=%d, "			\
		    "num_before_to_query=%d",
		    num_of_valid_cells_from_curr_pos,
		    num_of_valid_cells_before_curr_pos,
		    num_after_to_query,
		    num_before_to_query);

    /* prepare the first read (y after data end index) */
    for(i=0; i < num_after_to_query; i++)
    {
	index = GetIndexInRange(m_data_curr_idx + num_of_valid_cells_from_curr_pos + i);
        /* set the buffer pointers */

        /* TODO: searchforthis pData and data_length need to be different for the case of transer. 
		 think of the best way to implement it */
	if (m_is_transferring_transcoded_content == false )
	  {
        m_assignment_array_after[i].pData = m_license_mgr_data[index].sublicense_buffer;
	m_assignment_array_after[i].data_length = DRM_CLIENT_SUBLICENSE_INDEX_LEN;
	  }
	/*searchforthis is this really needeD? */
	else
	  {
		  /* set only start of the assignments array into the ptr passed to MDI query */
		  if (i == 0)
		  {
			  m_p_transfer_assignment = &m_transfer_assignments[index];
		  }
	    m_assignment_array_after[i].pData = (uint8_t *)&m_transfer_assignments[index];
	    m_assignment_array_after[i].data_length = sizeof(MDI_SERVER_DATA_ASSIGNMENT);
	  }
        /* set the cells state to E_LICENSE_REQUESTED */
        m_license_mgr_data[index].license_state = E_LICENSE_REQUESTED;
    }
    
    if(m_license_mgr_data[m_data_end_idx].license_state == E_LICENSE_VALID)
    {
	/* set query params */
	XI64Set(&query_after.position_by_packet,
		&m_license_mgr_data[m_data_end_idx].first_packet);
	query_after.include_current = XFALSE;
    }
    else
    {
	/* calculate packet number in current position */
	getCurrOffsetInPackets(&query_after.position_by_packet);
	query_after.include_current = XTRUE;
    }
    query_after.requested_assignments_count = num_after_to_query;
    query_after.pAssignment_array = m_assignment_array_after;
    XDEBUG_TRACE2_4("query_after.position_by_packet=%s "		\
		    "query_after.include_current=%s "			\
		    "query_after.requested_assignments_count=%d "	\
		    "query_after.pAssignment_array=%p",
		    XI64ToChar(&query_after.position_by_packet),
		    XBOOL_TO_STRING(query_after.include_current),
		    query_after.requested_assignments_count,
		    query_after.pAssignment_array);

    /* TODO: searchforthis: Note- for transfer there's no query before.... */
	//TODO - this code should be under if !transfer -- start 
    /* prepare the second read (x before curr position) */
    for(i=0; i < num_before_to_query; i++)
    {
	/* the +1 is to skip current range (current is included in query of ranges after current position */
	index = GetIndexInRange(m_data_curr_idx - (num_of_valid_cells_before_curr_pos + i + 1));
	/* set the buffer pointers */
	if (m_is_transferring_transcoded_content == false )
	  {

	m_assignment_array_before[i].pData = m_license_mgr_data[index].sublicense_buffer;
	m_assignment_array_before[i].data_length = DRM_CLIENT_SUBLICENSE_INDEX_LEN;
	  }
	else
	  {
		  /* In transfer of transcoded content, there's no backwards playback. So we don't execute a "query befoer" */
		  XDEBUG_TRACE1_0("we're in transfer of transcoded content. num_before_to_query is ignored.");
	  }
	/* set the cells state to E_LICENSE_REQUESTED */
	m_license_mgr_data[index].license_state = E_LICENSE_REQUESTED;
    }
    if(m_license_mgr_data[m_data_start_idx].license_state == E_LICENSE_VALID)
    {
	/* set query params */
	XI64Set(&query_before.position_by_packet,
		&m_license_mgr_data[m_data_start_idx].first_packet);
    }
    else
    {
	/* calculate packet number in current position */
	getCurrOffsetInPackets(&query_before.position_by_packet);
    }
    /* always false - query_after will take care of current INVALID range */
    query_before.include_current = XFALSE;
    query_before.requested_assignments_count = num_before_to_query;
    query_before.pAssignment_array = m_assignment_array_before;        

    XDEBUG_TRACE2_4("query_before.position_by_packet=%s "		\
		    "query_before.include_current=%s "			\
		    "query_before.requested_assignments_count=%d "	\
		    "query_before.pAssignment_array=%p",
		    XI64ToChar(&query_before.position_by_packet),
		    XBOOL_TO_STRING(query_before.include_current),
		    query_before.requested_assignments_count,
		    query_before.pAssignment_array);
	//TODO - this code should be under if !transfer - end 

    /* set the array direction from the speed direction */
    SetArrayDirection();
    
    /* query the next and prev sub license from msm_indexer */
    if( m_array_direction == DRM_L_MGR_SPEED_DIRECTION_FORWARD )
    {	
      if (m_is_transferring_transcoded_content == false )
	{

	MDI_SERVER_GetNextAndPrevDRMLicenseIndex(
	    MdiGetNextAndPrevDRMIndexCallback,
	    this,
	    m_mdi_index_handle,
	    query_after,
	    query_before);
    }
      else
	{
	  /*searchforthis call new API here with new callback*/
/* 	  TODO:  */
/* 	  1. See how this API expects the data ptrs to be arranged..; It's not expecting array of ptrs but array of assignment data itself. */
/*           2. Think of how to deal with the case where less than requested number of assignments were returned. */
/*           3. MDI server places a limit of 4 assignments -- is this required really? Can this be increased?  */ 
	  m_num_returned_transfer_assignments = 0;
	  MDI_SERVER_GetAssignmentsFromPacket(
					      MdiGetNextAssignmentsCallback,
					      this, 
					      m_mdi_index_handle,
					      MDI_SERVER_ASSIGNMENT_MASK_IV | MDI_SERVER_ASSIGNMENT_MASK_APPEND_POINT,
					      query_after.position_by_packet,
					      query_after.requested_assignments_count,
					      m_p_transfer_assignment,
					      &m_num_returned_transfer_assignments);
	}
    }
    else /* m_array_direction == DRM_L_MGR_SPEED_DIRECTION_BACKWARD */
    {
      if (m_is_transferring_transcoded_content == false )
	{

	MDI_SERVER_GetNextAndPrevDRMLicenseIndex(
            MdiGetNextAndPrevDRMIndexCallback,
            this,
            m_mdi_index_handle,
            query_before,
            query_after);
    }
      else
	{
	  MS_ASSERT_ZERO("we're in transfer of transcoded content but direction is reverse? Shouldn't happen!");	    
	}
    }
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::MdiGetNextAndPrevDRMIndexCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiGetNextAndPrevDRMIndexCallback");
    DRM_LICENSE_MGR_FILTER              *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)user_data;
    XDEBUG_TRACE2_0("In");
    p_drm_license_mgr->HandleMdiGetNextAndPrevDRMIndex(p_info);
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleMdiGetNextAndPrevDRMIndex(
    _in_ const MDI_SERVER_INFO  *p_info)
{
    
    XDEBUG_DEFINE_FUNC_INFO("HandleMdiGetNextAndPrevDRMIndex");
#if defined(SYSTEM_TYPE_FUSION) || defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)
    int 		i,index;
    int num_of_valid_cells_from_curr_pos, 
	num_of_valid_cells_before_curr_pos,
	num_after_to_query,
	num_before_to_query;
    FSM_LQ_EVENT        event;
    int next_license_count, prev_license_count;

    XDEBUG_TRACE2_0("In");

    /* the number of valid cells from current to end (include current cell) */
    num_of_valid_cells_from_curr_pos  = GetIndexInRange(m_data_end_idx  - m_data_curr_idx);
    if(m_license_mgr_data[m_data_curr_idx].license_state == E_LICENSE_VALID)
    {	
	num_of_valid_cells_from_curr_pos++;
    }
    /* the number of valid cells from current to start (NOT include current cell) */
    num_of_valid_cells_before_curr_pos = GetIndexInRange(m_data_curr_idx - m_data_start_idx); 
    
    /* the number of cells need to be requested */
    num_after_to_query  = (LICENSE_MGR_DATA_ARRAY_SIZE - (num_of_valid_cells_from_curr_pos + NUM_LICENSES_BEFORE_CURR_POS));
    num_before_to_query = (NUM_LICENSES_BEFORE_CURR_POS - num_of_valid_cells_before_curr_pos);

    XDEBUG_TRACE2_4("num_of_valid_cells_from_curr_pos=%d, "	\
		    "num_of_valid_cells_before_curr_pos=%d, "	\
		    "num_after_to_query=%d, "			\
		    "num_before_to_query=%d",
		    num_of_valid_cells_from_curr_pos,
		    num_of_valid_cells_before_curr_pos,
		    num_after_to_query,
		    num_before_to_query);
    
    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	/* TODO: hack - if the speed is negative, then treat the next as prev and vice versa */
	if (m_speed_direction < 0)
	{
	    prev_license_count = p_info->u.get_next_prev_drm_license.next_license_count;
	    next_license_count = p_info->u.get_next_prev_drm_license.prev_license_count;
	}
	else
	{
	    next_license_count = p_info->u.get_next_prev_drm_license.next_license_count;
	    prev_license_count = p_info->u.get_next_prev_drm_license.prev_license_count;
	}
        XDEBUG_TRACE1_2("Get DRM license index succeeded, with size next=%d prev=%d",
			next_license_count,
			prev_license_count);
	
	/* go over all requested cells after */
	for(i=0; i < num_after_to_query; i++)
	{
	    index = GetIndexInRange(m_data_curr_idx + num_of_valid_cells_from_curr_pos + i);
	    /* if we got license for this range from msm indexer */
	    if(i < next_license_count)
	    {
		/* set the license parameters */
		m_license_mgr_data[index].data_length = m_assignment_array_after[i].data_length;
		/* convert the position_by_packet to first_packet */
#ifdef SYSTEM_TYPE_FUSION
		xint64_t_to_XI64(&m_assignment_array_after[i].position_by_packet,
				 &(m_license_mgr_data[index].first_packet));
#else
		m_license_mgr_data[index].first_packet = m_assignment_array_after[i].position_by_packet;
#endif

		/* this if is to handle the case of empty array and not increase m_data_end_idx */
		if(m_license_mgr_data[m_data_end_idx].license_state == E_LICENSE_VALID)
		{
		    /* increase the m_data_end_idx */
		    m_data_end_idx = GetIndexInRange(m_data_end_idx + 1);
		}
		m_license_mgr_data[index].license_state = E_LICENSE_VALID;
 		XDEBUG_TRACE2_1("Validating entry, index = %d", index);
	    }
	    else
	    {
		/* change from E_LICENSE_REQUESTED to E_LICENSE_INVALID */
		m_license_mgr_data[index].license_state = E_LICENSE_INVALID;
 		XDEBUG_TRACE2_1("Invalidating entry, index = %d", index);
	    }
	}

	/* go over all requested cells before */
	for(i=0; i < num_before_to_query; i++)
        {	    
	    /* the +1 is to skip current range (current is included in query of ranges after current position */
	    index = GetIndexInRange(m_data_curr_idx - (num_of_valid_cells_before_curr_pos + i + 1));
            if(i < prev_license_count)
            {
		/* set the license parameters */
                m_license_mgr_data[index].data_length = m_assignment_array_before[i].data_length;

		/* convert the position_by_packet to first_packet */
#ifdef SYSTEM_TYPE_FUSION
		xint64_t_to_XI64(&(m_assignment_array_before[i].position_by_packet), 
				 &(m_license_mgr_data[index].first_packet));
#else
		m_license_mgr_data[index].first_packet = m_assignment_array_before[i].position_by_packet;
#endif
                m_license_mgr_data[index].license_state = E_LICENSE_VALID;
		/* decrease the m_data_start_idx */
                m_data_start_idx = GetIndexInRange(m_data_start_idx - 1);
 		XDEBUG_TRACE2_1("Validating entry, index = %d", index);
            }
            else
            {
		/* change from E_LICENSE_REQUESTED to E_LICENSE_INVALID */
                m_license_mgr_data[index].license_state = E_LICENSE_INVALID;
 		XDEBUG_TRACE2_1("Invalidating entry, index = %d", index);
            }
        }

	/* will go over the array (in the right direction) ad set the last packet field */
	SetLastPackets();
		
	/* if we recived less then we asked for (need to query on before also ??)*/
	if (next_license_count < num_after_to_query) 	   
	{
	    m_already_read_all_sublicenses = true;
	}

	/* debug prints of all the array */
	if(next_license_count > 0 || 
	    prev_license_count > 0)
	{
	    printCurrentStatus();
	}
	else
	{
	    XDEBUG_TRACE2_0("No change to the array.");
	}

	if(m_license_mgr_data[m_data_curr_idx].license_state != E_LICENSE_VALID)
	{
	    XDEBUG_WARN1_0("No Valid license at current index. Invalidate all the License Array.");
	    /* invalidate all the array */
	    ZeroTheLicenseArray();
	}

	/* send event to License Query FSM */
	event.type = E_FSM_LQ_EVENT_QUERY_DONE;
	Fsm_LQ(&event);

    }
    else
    {
        MS_ASSERT_ZERO("Get DRM license index failed");
	/* what to do ??*/
    }
#else 	
     MS_ASSERT_ZERO("ERROR : function should not be called. Only supported in Fusion of DRM Playback.");	
#endif /* SYSTEM_TYPE_FUSION */
}

/*===========================================================================*/
/* TODO searchforthis - consider using the same callback handler, HandleMdiGetNextAndPrevDRMIndex, after deleting the xint64t references from evolution build, to avoid logic replication.*/
void DRM_LICENSE_MGR_FILTER::MdiGetNextAssignmentsCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("MdiGetNextAssignmentsCallback");
    DRM_LICENSE_MGR_FILTER              *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)user_data;
    XDEBUG_TRACE2_0("In");
    p_drm_license_mgr->HandleMdiGetNextAssignmentsCallback(p_info);
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleMdiGetNextAssignmentsCallback(
    _in_ const MDI_SERVER_INFO  *p_info)
{
    
    XDEBUG_DEFINE_FUNC_INFO("HandleMdiGetNextAssignmentsCallback");
    int 		i,index;
    int num_of_valid_cells_from_curr_pos, 
	num_of_valid_cells_before_curr_pos,
	num_after_to_query,
	num_before_to_query;
    FSM_LQ_EVENT        event;
    int next_assignments_count;

    XDEBUG_TRACE2_0("In");


    MS_ASSERT(m_is_transferring_transcoded_content == true);

    /* the number of valid cells from current to end (include current cell) */
    num_of_valid_cells_from_curr_pos  = GetIndexInRange(m_data_end_idx  - m_data_curr_idx);
    if(m_license_mgr_data[m_data_curr_idx].license_state == E_LICENSE_VALID)
    {	
		num_of_valid_cells_from_curr_pos++;
    }
    /* the number of valid cells from current to start (NOT include current cell) */
    num_of_valid_cells_before_curr_pos = GetIndexInRange(m_data_curr_idx - m_data_start_idx); 
    
    /* the number of cells need to be requested */
    num_after_to_query  = (LICENSE_MGR_DATA_ARRAY_SIZE - (num_of_valid_cells_from_curr_pos + NUM_LICENSES_BEFORE_CURR_POS));
    num_before_to_query = (NUM_LICENSES_BEFORE_CURR_POS - num_of_valid_cells_before_curr_pos);

    XDEBUG_TRACE2_4("num_of_valid_cells_from_curr_pos=%d, "	\
					"num_of_valid_cells_before_curr_pos=%d, "	\
					"num_after_to_query=%d, "			\
					"num_before_to_query=%d",
					num_of_valid_cells_from_curr_pos,
					num_of_valid_cells_before_curr_pos,
					num_after_to_query,
					num_before_to_query);
    
    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
		/* searchforthis - remove this  commented code after integration */ 
/* 	/\* TODO: hack - if the speed is negative, then treat the next as prev and vice versa *\/ */
/* 	if (m_speed_direction < 0) */
/* 	{ */
/* 	    prev_license_count = p_info->u.get_next_prev_drm_license.next_license_count; */
/* 	    next_license_count = p_info->u.get_next_prev_drm_license.prev_license_count; */
/* 	} */
/* 	else */
/* 	{ */
		next_assignments_count = m_num_returned_transfer_assignments;
/* 	    prev_license_count = p_info->u.get_next_prev_drm_license.prev_license_count; */
/* 	} */
        XDEBUG_TRACE1_1("Get transfer assignments from MDI succeeded, with next_assignments_count=%d",
						next_assignments_count);
	

		/* go over all requested cells after */
		for(i=0; i < num_after_to_query; i++)
		{
			index = GetIndexInRange(m_data_curr_idx + num_of_valid_cells_from_curr_pos + i);
			/* if we got license for this range from msm indexer */
			if(i < next_assignments_count)
			{
				/* set the transfer assignment parameters */
				if (i == 0)
				{
					/* sanity check on the MDI API - check if the to the start of the array is indeed what was passed. */
					MS_ASSERT(m_p_transfer_assignment == &m_transfer_assignments[index]);
				}
				/* convert the position_by_packet to first_packet */
				XI64Set(&m_license_mgr_data[index].first_packet, &m_transfer_assignments[index].packet_num);
				XDEBUG_TRACE1_3("Index entry=%d. first_packet=%s mask=0x%x",index, XI64ToChar(&m_transfer_assignments[index].packet_num),m_transfer_assignments[index].mask);    

				/* copy the IV length only if there's valid IV  */
				if (m_transfer_assignments[index].mask & MDI_SERVER_ASSIGNMENT_MASK_IV)
				{
					XDEBUG_TRACE1_1("IV is valid for this assignment, length=%d", m_transfer_assignments[index].u.iv.iv_buf_size);    
					m_license_mgr_data[index].data_length = m_transfer_assignments[index].u.iv.iv_buf_size;
					MSUTILS::PrintPacket("---IV is:---",  (char *)m_transfer_assignments[index].u.iv.iv_buffer, 
										 m_transfer_assignments[index].u.iv.iv_buf_size); 				
				}

				if (m_transfer_assignments[index].mask & MDI_SERVER_ASSIGNMENT_MASK_APPEND_POINT)
				{
					XDEBUG_TRACE1_0("append point is valid for this assignment");    
				}


				/* this if is to handle the case of empty array and not increase m_data_end_idx */
				if(m_license_mgr_data[m_data_end_idx].license_state == E_LICENSE_VALID)
				{
					/* increase the m_data_end_idx */
					m_data_end_idx = GetIndexInRange(m_data_end_idx + 1);
				}
				m_license_mgr_data[index].license_state = E_LICENSE_VALID;
				XDEBUG_TRACE2_1("Validating entry, index = %d", index);
			}
			else
			{
				/* change from E_LICENSE_REQUESTED to E_LICENSE_INVALID */
				m_license_mgr_data[index].license_state = E_LICENSE_INVALID;
				XDEBUG_TRACE2_1("Invalidating entry, index = %d", index);
			}
		}

		XDEBUG_TRACE1_1("num_before_to_query = %d but not handling this in case of transfer.", num_before_to_query);

#if 0	/*remove after I am sure that there's no need to handle case of "num_before_to_query > 0" 	
		  /* go over all requested cells before */
		for(i=0; i < num_before_to_query; i++)
        {
			/* the +1 is to skip current range (current is included in query of ranges after current position */
			index = GetIndexInRange(m_data_curr_idx - (num_of_valid_cells_before_curr_pos + i + 1));
            if(i < prev_license_count)
            {
				/* set the license parameters */
                m_license_mgr_data[index].data_length = m_assignment_array_before[i].data_length;

				/* convert the position_by_packet to first_packet */
				xint64_t_to_XI64(&(m_assignment_array_before[i].position_by_packet),
								 &(m_license_mgr_data[index].first_packet));

                m_license_mgr_data[index].license_state = E_LICENSE_VALID;
				/* decrease the m_data_start_idx */
                m_data_start_idx = GetIndexInRange(m_data_start_idx - 1);
				XDEBUG_TRACE2_1("Validating entry, index = %d", index);
            }
            else
            {
				/* change from E_LICENSE_REQUESTED to E_LICENSE_INVALID */
                m_license_mgr_data[index].license_state = E_LICENSE_INVALID;
				XDEBUG_TRACE2_1("Invalidating entry, index = %d", index);
            }
        }
#endif 
		/* will go over the array (in the right direction) ad set the last packet field */
		SetLastPackets();
		
		/* if we recived less then we asked for (need to query on before also ??)*/
		if (next_assignments_count < num_after_to_query) 	   
		{
			m_already_read_all_sublicenses = true;
			XDEBUG_TRACE1_0("Already read all the transfer assignments.");
		}

		/* debug prints of all the array */
		if(next_assignments_count > 0)
		{
			printCurrentStatus();
		}
		else
		{
			XDEBUG_TRACE2_0("No change to the array.");
		}

		/* send event to License Query FSM */
		event.type = E_FSM_LQ_EVENT_QUERY_DONE;
		Fsm_LQ(&event);

    }
    else
    {
        MS_ASSERT_ZERO("Get transfer assignments from MDI failed");
		/* what to do ??*/
    }
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::AddToCurrPos(_in_ XULONG num_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("AddToCurrPos");
    XI64    tmp_xi64;
    int prev_index,new_index;

    XDEBUG_TRACE2_2("In. old position=%s num_bytes=%d",XI64ToChar(&m_curr_offset64),num_bytes);    

    /* calculate packet number in current position */
    getCurrOffsetInPackets(&tmp_xi64);

    /* find current position in array */
    prev_index = GetCellForPacket(&tmp_xi64);

    
    /* add to m_curr_offset64 */
    XI64SetLong(&tmp_xi64, 0, num_bytes);
    XI64Add(&m_curr_offset64, &m_curr_offset64, &tmp_xi64);


    /* calculate packet number in current position */
    getCurrOffsetInPackets(&tmp_xi64);

    /* find current position in array */
    new_index = GetCellForPacket(&tmp_xi64);    
    
    if(prev_index != new_index)
    {
	m_is_new_sublicense = true;
	XDEBUG_TRACE2_1("setting m_is_new_sublicense to true. m_data_curr_idx=%d",m_data_curr_idx);
    }

    XDEBUG_TRACE2_1("In. new position=%s",XI64ToChar(&m_curr_offset64));
}
/*===========================================================================*/
int DRM_LICENSE_MGR_FILTER::GetCellForPacket(_in_ XI64 *p_packet64)
{
    XDEBUG_DEFINE_FUNC_INFO("GetCellForPacket");
    int i = m_data_start_idx;
    int ret_idx = DRM_L_MGR_INVALID_INDEX;
    XDEBUG_TRACE2_1("In. p_packet64=%s",XI64ToChar(p_packet64));

    /* go over all valid array cells */
    while(m_license_mgr_data[i].license_state == E_LICENSE_VALID)
    {
	/* the requested packet is in this cell range */
        if(XI64GE(p_packet64, &m_license_mgr_data[i].first_packet) &&
           XI64GR(&m_license_mgr_data[i].last_packet, p_packet64))
        {
	    ret_idx = i;
	    break;
	}
	/* the array is a cyclic array */
        i = GetIndexInRange(i + 1);
        /* if we gone through all the array */
        if(i == m_data_start_idx)
        {
            break;
        }
    }
    XDEBUG_TRACE2_1("out. ret_idx=%d",ret_idx);
    return ret_idx;
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::getCurrOffsetInPackets(XI64 *out_packet)
{
    XI64    tmp_xi64;

    /* calculate packet number in current position */
    XI64Div(out_packet,
            &m_curr_offset64,&m_packet_size64);
    /* add 1 */
    XI64SetLong(&tmp_xi64, 0, 1);
    XI64Add(out_packet, out_packet, &tmp_xi64);
}


/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::MdiDRMLicenseListener(
    MSM_INDEXER_HANDLE             index_handle,
    MSM_INDEXER_ASSIGNMENT         assignment,
    MSM_INDEXER_USER_COOKIE        cookie)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiDRMLicenseListener");
    XDEBUG_TRACE1_1("In cookie=%p",cookie);
    EVENTMGR_CallNfyFunc(MdiDRMLicenseListener_EVENT_MGR,
			 XNULL,
			 (void*)(&cookie), /* (DRM_LICENSE_MGR_FILTER*) */
			 sizeof(cookie));

}

/*---------------------------------------------------------------------------*/
void DRM_LICENSE_MGR_FILTER::MdiDRMLicenseListener_EVENT_MGR(_in_ EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: runs on Event manager context
  \Parameters:
  \- nfy_data : the event manager notify data. (DRM_LICENSE_MGR_FILTER*)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiDRMLicenseListener_EVENT_MGR");
    DRM_LICENSE_MGR_FILTER  	*p_drm_license_mgr;
    FSM_LQ_EVENT            	 event;
    XDEBUG_TRACE2_0("In");

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);

    p_drm_license_mgr = *(DRM_LICENSE_MGR_FILTER**)nfy_data.data.nfy_requested_data.p_arg;


    XDEBUG_TRACE2_1("p_drm_license_mgr=%p",p_drm_license_mgr);
    event.type = E_FSM_LQ_EVENT_MDI_INDEXER_NEW_SUBLICENSE;
    p_drm_license_mgr->Fsm_LQ(&event);    
}





/*===========================================================================*/
/*================================ JOBS =====================================*/
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleOpenDrmLicenseIndexJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenDrmLicenseIndexJob");

    XDEBUG_TRACE1_0("In");

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)

	/*get the MDI context*/
	ITEM_VARIABLE  item_var;		
	memset(&item_var,0x00,sizeof(ITEM_VARIABLE));		
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT,&item_var);
	m_mdi_index_handle.context= item_var.u.metadata_context.context;
	MDI_SERVER_OpenDRMLicenseIndex(		
		MdiOpenDRMIndexCallback,		
		this,		
		m_mdi_index_handle ); 
#else
	    XDEBUG_TRACE1_1("open msm indexer with name = %s", s_index_name);
	    /* call MSM_INDEXER, Open sublicense index */
	    MDI_SERVER_OpenDRMLicenseIndex(
		MdiOpenDRMIndexCallback,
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
void DRM_LICENSE_MGR_FILTER::MdiOpenDRMIndexCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiOpenDRMIndexCallback");
    DRM_LICENSE_MGR_FILTER      	*p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)user_data;
    MS_STATUS                    ms_status  = MS_STATUS_OK;
    FSM_RRD_EVENT                 event;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
#ifndef MS_ENABLE_EVOLUTION_DRM_RECORD_PB
	p_drm_license_mgr->m_mdi_index_handle = p_info->u.drm_data.handle;
#endif	
	XDEBUG_TRACE1_1("Open DRM license succeeded. handle=%p",p_drm_license_mgr->m_mdi_index_handle);

	event.type = E_FSM_RRD_EVENT_MDI_HANDLER_OPENED;
	p_drm_license_mgr->Fsm_RRD(&event);

    }
    else
    {
    	ms_status = MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status);
		XDEBUG_ERR1_1("Open DRM license failed. error=%l",p_info->ms_meta_status);
    }

    p_drm_license_mgr->m_p_item->JobDone(MS_JOB_ID_OPEN_DRM_LICENSE_INDEX, ms_status);    
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::MdiCloseDRMIndexCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiCloseDRMIndexCallback");
    DRM_LICENSE_MGR_FILTER              *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)user_data;
    FSM_RRD_EVENT                 event;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_0("Close DRM license succeeded");
	event.type = E_FSM_RRD_EVENT_MDI_HANDLER_CLOSED;
	p_drm_license_mgr->Fsm_RRD(&event);
    }
    else
    {
	XDEBUG_WARN1_0("Close DRM license failed");
    }

    p_drm_license_mgr->m_p_item->JobUndone(MS_JOB_ID_OPEN_DRM_LICENSE_INDEX);    
}

/*---------------------------------------------------------------------------*/

void DRM_LICENSE_MGR_FILTER::HandleGetDRMLicensePacketSizeJob(
    _in_ uint32_t        job_id, 
    _in_ JOB_OPERATION   operation)    
/*!<
  \Description: Handles the  job MS_JOB_ID_DRM_LICENSE_GET_PACKET_SIZE
  \Parameters:
  \- job_id : ID of the job - MS_JOB_ID_DRM_LICENSE_GET_PACKET_SIZE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetDRMLicensePacketSizeJob");

    unsigned int   packet_size;
    ITEM_VARIABLE  item_variable;

    /* determine whether this is a data file */
    memset (&item_variable, 0, sizeof(item_variable));
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_DATA_FILE,
	&item_variable);
    
    MS_ASSERT(job_id == MS_JOB_ID_DRM_LICENSE_GET_PACKET_SIZE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
            /* set packet size */    	    	    
	    if(item_variable.u.is_data_file.result == XFALSE)
	    {
		packet_size = m_p_item->GetPacketSize();
	    }
	    else
	    {
		/* HACK: this case will happen only on a disk_copy chain.		   
		   YB TODO: proper handling should be done? */
		packet_size = 1;
	    }

	    m_packet_size = (XLONG)packet_size;	    
            XI64SetLong(&m_packet_size64, 0, (XULONG) m_packet_size);
                           
	    m_p_item->JobDone(
		MS_JOB_ID_DRM_LICENSE_GET_PACKET_SIZE, 
		MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not require undo");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleRegisterDRMLicenseListenerJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterDRMLicenseListenerJob");
    FSM_LQ_EVENT                 event;
    XDEBUG_TRACE1_0("In");

    switch(operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_1("Register for DRM license Listener with cookie(this)=%p",this);
#ifdef ENABLE_LP64_SUPPORT
            MDI_SERVER_RegisterDRMLicenseListener(
                MdiRegisterDRMLicenseListenerCallback,
                this,
                m_mdi_index_handle,
		MdiDRMLicenseListener,
                (uintptr_t)this);
#else
            MDI_SERVER_RegisterDRMLicenseListener(
                MdiRegisterDRMLicenseListenerCallback,
                this,
                m_mdi_index_handle,
		MdiDRMLicenseListener,
                (uint32_t)this);
#endif
            break;
        case E_JOB_OPERATION_UNDO:	    
	    XDEBUG_TRACE1_0("UnRegister for DRM license Listener");
	    event.type = E_FSM_LQ_EVENT_UNREGISTER;
	    Fsm_LQ(&event);	    
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::HandleConfigureForTransferJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation)
/*!<
  \Description: Handles the job MS_JOB_ID_CONFIGURE_DRM_LICENSE_MGR_FOR_TRANSFER
  \Parameters:
  \- job_id : ID of the job - MS_JOB_ID_CONFIGURE_DRM_LICENSE_MGR_FOR_TRANSFER
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureForTransferJob");
    ITEM_VARIABLE item_var;
    XDEBUG_TRACE1_0("In");

    MS_ASSERT(job_id == MS_JOB_ID_CONFIGURE_DRM_LICENSE_MGR_FOR_TRANSFER);
    switch(operation)
    {
        case E_JOB_OPERATION_DO:

	    m_is_transferring_transcoded_content = true;	
	    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);	  
	    m_mdi_index_handle.context = item_var.u.metadata_context.context;
	    XDEBUG_TRACE1_1("The metadata context that will be used for transfer is = %#x", 
			        m_mdi_index_handle.context);
	    /* change state */
	    SetFsmState_RRD(E_FSM_RRD_STATE_WAITING_READ);

	    /* TODO: Searchforthis: NOTE: The below comment should be removed after code_review and before check_in. */
	    /* set the speed direction and wait for Read. Other option would have been to call HandleSetSpeed(1000) which will perform LQ also  */
	    m_speed_direction = DRM_L_MGR_SPEED_DIRECTION_FORWARD;
	    m_p_item->JobDone(MS_JOB_ID_CONFIGURE_DRM_LICENSE_MGR_FOR_TRANSFER, MS_STATUS_OK);
            break;

        case E_JOB_OPERATION_UNDO:	    
	    m_is_transferring_transcoded_content = false;
	    m_speed_direction = DRM_L_MGR_SPEED_DIRECTION_PAUSE;
	    /* change state */
	    SetFsmState_RRD(E_FSM_RRD_STATE_UNCONFIGURED);
	    m_p_item->JobUndone(MS_JOB_ID_CONFIGURE_DRM_LICENSE_MGR_FOR_TRANSFER);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::DoUnregisterDRMListener()
{
    XDEBUG_DEFINE_FUNC_INFO("DoUnregisterDRMListener");
    XDEBUG_TRACE1_0("In");
    MDI_SERVER_UnRegisterDRMLicenseListener(
	MdiUnRegisterDRMLicenseListenerCallback,
	this,
	m_mdi_index_handle);

}
/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::MdiRegisterDRMLicenseListenerCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiRegisterDRMLicenseListenerCallback");
    DRM_LICENSE_MGR_FILTER              *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)user_data;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_0("Register DRM license Listener succeeded");
	p_drm_license_mgr->m_p_item->JobDone(
	    MS_JOB_ID_REGISTER_DRM_LICENSE_LISTENER, 
	    MS_STATUS_OK);
	
    }
    else
    {
	XDEBUG_WARN1_0("Register DRM license Listener failed");
    }    
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::MdiUnRegisterDRMLicenseListenerCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiUnRegisterDRMLicenseListenerCallback");
    FSM_LQ_EVENT                 event;
    DRM_LICENSE_MGR_FILTER              *p_drm_license_mgr = (DRM_LICENSE_MGR_FILTER*)user_data;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
        XDEBUG_TRACE1_0("UnRegister DRM license Listener succeeded");
	event.type = E_FSM_LQ_EVENT_UNREGISTER_DONE;	
	p_drm_license_mgr->Fsm_LQ(&event);
    }
    else
    {
        XDEBUG_WARN1_0("UnRegister DRM license Listener failed");
    }    
}

uint8_t DRM_LICENSE_MGR_FILTER::GetIndexInRange(uint8_t index)
{
    uint8_t    ret = index % LICENSE_MGR_DATA_ARRAY_SIZE;
    return ret;
}

/*===========================================================================*/
void DRM_LICENSE_MGR_FILTER::printCurrentStatus()
{
    XDEBUG_DEFINE_FUNC_INFO("printCurrentStatus");
    int i;
    XDEBUG_TRACE1_0("++++++++++++++++++++++++++++++");
    XDEBUG_TRACE1_1("m_RRD_state=%s",DrmRRDStateToString(m_RRD_state));
    XDEBUG_TRACE1_1("m_LQ_state=%s",DrmLQStateToString(m_LQ_state));
    XDEBUG_TRACE1_0("++++++++++++++++++++++++++++++");
    XDEBUG_TRACE1_1("m_data_start_idx=%d",m_data_start_idx);
    XDEBUG_TRACE1_1("m_data_curr_idx=%d",m_data_curr_idx);
    XDEBUG_TRACE1_1("m_data_end_idx=%d",m_data_end_idx);
    XDEBUG_TRACE1_0("++++++++++++++++++++++++++++++");
    XDEBUG_TRACE1_1("m_speed_direction=%d",m_speed_direction);
    XDEBUG_TRACE1_1("m_array_direction=%d",m_array_direction);
    XDEBUG_TRACE1_1("m_curr_offset64=%s",XI64ToChar(&m_curr_offset64));
    XDEBUG_TRACE1_0("++++++++++++++++++++++++++++++");
    XDEBUG_TRACE1_1("m_source_quantum_size=%d",m_source_quantum_size);
    
    XDEBUG_TRACE1_1("m_is_new_sublicense=%s",BOOL_TO_STRING(m_is_new_sublicense));
    XDEBUG_TRACE1_1("m_already_read_all_sublicenses=%s",BOOL_TO_STRING(m_already_read_all_sublicenses));
    XDEBUG_TRACE1_1("m_is_transferring_transcoded_content=%s",BOOL_TO_STRING(m_is_transferring_transcoded_content));
    
    XDEBUG_TRACE1_0("++++++++++++++++++++++++++++++");
    XDEBUG_TRACE1_0("|-----------------------------");
    for(i=0; i < LICENSE_MGR_DATA_ARRAY_SIZE; i++)
    {       	
	XDEBUG_TRACE1_1("| %d ",i);
	XDEBUG_TRACE1_1("|-- %s ",LicenseStateToString(m_license_mgr_data[i].license_state));
	if(m_license_mgr_data[i].license_state != E_LICENSE_INVALID)
	{
	    XDEBUG_TRACE1_1("|-- first_packet=%s ",XI64ToChar(&m_license_mgr_data[i].first_packet));
	    XDEBUG_TRACE1_1("|-- last_packet=%s ",XI64ToChar(&m_license_mgr_data[i].last_packet));
	    XDEBUG_TRACE1_1("|-- data_length=%d ",m_license_mgr_data[i].data_length);
		if (!m_is_transferring_transcoded_content)
		{
	    XDEBUG_TRACE1_1("|-- sublicense_buffer=%s ",SublicenseToString(m_license_mgr_data[i].sublicense_buffer,m_license_mgr_data[i].data_length));
		}
		else
		{
			XDEBUG_TRACE1_1("mask is = %#x", m_transfer_assignments[i].mask);
			if (m_transfer_assignments[i].mask & MDI_SERVER_ASSIGNMENT_MASK_IV)
			{  
				MSUTILS::PrintPacket("IV stored is:",  (char *)m_transfer_assignments[i].u.iv.iv_buffer, 
					 m_transfer_assignments[m_data_curr_idx].u.iv.iv_buf_size); 
			}
			if (m_transfer_assignments[i].mask & MDI_SERVER_ASSIGNMENT_MASK_APPEND_POINT)
			{
				XDEBUG_TRACE1_0("append point assignment is valid");
			}
		}
	}
	XDEBUG_TRACE1_0("|-----------------------------");
    }
    XDEBUG_TRACE1_0("++++++++++++++++++++++++++++++");
}


#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/

/* This function uses a static buffer for the reply. */
/* Therefor this function cannot be called more then 1 time in the same */
/* XDEBUG call. */
const char* DRM_LICENSE_MGR_FILTER::SublicenseToString(uint8_t *sublicense_buffer,uint32_t        data_length)
{
    XDEBUG_DEFINE_FUNC_INFO("SublicenseToString");
    /* we need (DRM_CLIENT_SUBLICENSE_INDEX_LEN*6) because: */
    /* 0 -->  "0x00, " */
    /* 1 -->  "0x01, " */
    /* ... */
    static char sublicense_buffer_for_to_string[(DRM_CLIENT_SUBLICENSE_INDEX_LEN * 6) + 1];
    uint32_t i;
    int num_bytes_writen = 0;

    if(data_length >= DRM_CLIENT_SUBLICENSE_INDEX_LEN)
    {
	/* sanity check */
	MS_ASSERT_ZERO("data_length value is invalid");	
	return "data_length value is invalid";
    }
    

    memset(sublicense_buffer_for_to_string,
	   0,
	   sizeof(sublicense_buffer_for_to_string));

    for(i=0; i < data_length; i++)
    {
	num_bytes_writen += sprintf(sublicense_buffer_for_to_string + num_bytes_writen ,"0x%x, ",sublicense_buffer[i]);
    }

    /* -2 is to remove the last ", " */
    sublicense_buffer_for_to_string[num_bytes_writen - 2] = 0;

    return sublicense_buffer_for_to_string;
}

/*===========================================================================*/
const char* DRM_LICENSE_MGR_FILTER::LicenseStateToString(_in_ E_LICENSE_STATE type)
{
    XDEBUG_DEFINE_FUNC_INFO("LicenseStateToString");
    switch (type)
    {
	
	case E_LICENSE_INVALID:
	    return "E_LICENSE_INVALID";
	case E_LICENSE_VALID:
	    return "E_LICENSE_VALID";
	case E_LICENSE_REQUESTED:
	    return "E_LICENSE_REQUESTED";
	case E_LICENSE_LAST:
	    return "E_LICENSE_LAST";
    }
    MS_ASSERT_ZERO("Invalid E_LICENSE_STATE to print");
    return "Illegal E_LICENSE_STATE";       
}

/*===========================================================================*/
const char* DRM_LICENSE_MGR_FILTER::DrmRRDEventToString(_in_ FSM_RRD_EVENT_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmRRDEventToString");
    switch (type)
    {
	case E_FSM_RRD_EVENT_INVALID:
	    return "E_FSM_RRD_EVENT_INVALID";
	case E_FSM_RRD_EVENT_MDI_HANDLER_OPENED:
	    return "E_FSM_RRD_EVENT_MDI_HANDLER_OPENED";
	case E_FSM_RRD_EVENT_MDI_HANDLER_CLOSED:
	    return "E_FSM_RRD_EVENT_MDI_HANDLER_CLOSED";
	case E_FSM_RRD_EVENT_READ:
	    return "E_FSM_RRD_EVENT_READ";
	case E_FSM_RRD_EVENT_READ_DONE:
	    return "E_FSM_RRD_EVENT_READ_DONE";
	case E_FSM_RRD_EVENT_CANCEL_READ:
	    return "E_FSM_RRD_EVENT_CANCEL_READ";
	case E_FSM_RRD_EVENT_QUERY_DONE:
	    return "E_FSM_RRD_EVENT_QUERY_DONE";
	case E_FSM_RRD_EVENT_SET_PASS_THROUGH_MODE:
	    return "E_FSM_RRD_EVENT_SET_PASS_THROUGH_MODE";
	case E_FSM_RRD_EVENT_LAST:
	    return "E_FSM_RRD_EVENT_LAST";

    }
    MS_ASSERT_ZERO("Invalid RRD_FSM_EVENT_TYPE to print");
    return "Illegal RRD_FSM_EVENT_TYPE";
}

/*===========================================================================*/
const char* DRM_LICENSE_MGR_FILTER::DrmRRDStateToString(_in_ FSM_RRD_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmRRDStateToString");
    switch (state)
    {
	case E_FSM_RRD_STATE_INVALID:
	    return "E_FSM_RRD_STATE_INVALID";       
	case E_FSM_RRD_STATE_UNCONFIGURED:
	    return "E_FSM_RRD_STATE_UNCONFIGURED";
	case E_FSM_RRD_STATE_WAITING_READ:
	    return "E_FSM_RRD_STATE_WAITING_READ";
	case E_FSM_RRD_STATE_WAITING_RANGE:
	    return "E_FSM_RRD_STATE_WAITING_RANGE";
	case E_FSM_RRD_STATE_WAITING_READ_DONE:
	    return "E_FSM_RRD_STATE_WAITING_READ_DONE";
	case E_FSM_RRD_STATE_PASS_THROUGH:
	    return "E_FSM_RRD_STATE_PASS_THROUGH";
        case E_FSM_RRD_STATE_LAST:
	    return "E_FSM_RRD_STATE_LAST";	
    }
    MS_ASSERT_ZERO("Invalid RRD_FSM_STATE to print");
    return "Illegal RRD_FSM_STATE";
}
/*===========================================================================*/
const char* DRM_LICENSE_MGR_FILTER::DrmLQEventToString(_in_ FSM_LQ_EVENT_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmLQEventToString");
    switch (type)
    {
	case E_FSM_LQ_EVENT_INVALID:
	    return "E_FSM_LQ_EVENT_INVALID";
	case E_FSM_LQ_EVENT_QUERY_DONE:
	    return "E_FSM_LQ_EVENT_QUERY_DONE";
	case E_FSM_LQ_EVENT_UPDATE_ARRAY:
	    return "E_FSM_LQ_EVENT_UPDATE_ARRAY";
	case E_FSM_LQ_EVENT_MDI_INDEXER_NEW_SUBLICENSE:
	    return "E_FSM_LQ_EVENT_MDI_INDEXER_NEW_SUBLICENSE";
	case E_FSM_LQ_EVENT_SET_POS_OR_INVERT_SPEED:
	    return "E_FSM_LQ_EVENT_SET_POS_OR_INVERT_SPEED";
	case E_FSM_LQ_EVENT_READ_DONE:
	    return "E_FSM_LQ_EVENT_READ_DONE";
	case E_FSM_LQ_EVENT_NEED_RANGE:
	    return "E_FSM_LQ_EVENT_NEED_RANGE";
	case E_FSM_LQ_EVENT_UNREGISTER:
	    return "E_FSM_LQ_EVENT_UNREGISTER";
	case E_FSM_LQ_EVENT_UNREGISTER_DONE:
            return "E_FSM_LQ_EVENT_UNREGISTER_DONE";
        case E_FSM_LQ_EVENT_LAST:
	    return "E_FSM_LQ_EVENT_LAST";
    }
    MS_ASSERT_ZERO("Invalid LQ_FSM_EVENT_TYPE to print");
    return "Illegal LQ_FSM_EVENT_TYPE";
}

/*===========================================================================*/
const char* DRM_LICENSE_MGR_FILTER::DrmLQStateToString(_in_ FSM_LQ_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmLQStateToString");
    switch (state)       
    {
	case E_FSM_LQ_STATE_INVALID:
            return "E_FSM_LQ_STATE_INVALID";
	case E_FSM_LQ_STATE_IDLE:
            return "E_FSM_LQ_STATE_IDLE";
	case E_FSM_LQ_STATE_WAITING_QUERY:
            return "E_FSM_LQ_STATE_WAITING_QUERY";
	case E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE:
            return "E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE";
	case E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY:
            return "E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY";
	case E_FSM_LQ_STATE_UNREGISTERING:
	    return "E_FSM_LQ_STATE_UNREGISTERING";
	case E_FSM_LQ_STATE_LAST:
            return "E_FSM_LQ_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid LQ_FSM_STATE to print");
    return "Illegal LQ_FSM_STATE";
}


#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


