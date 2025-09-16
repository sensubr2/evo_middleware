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

/** @addtogroup bdl_filter bdl_filter 
 * @{
 */
/**
 *
 * @file   bdl.cpp
 * @author 
 * @date   
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/bdl.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */
#include <string.h> /* for memset */
#include <stddef.h> /* for offsetof */


extern "C" 
{
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "graphs.h"
#include "config_mgr.h"
#include "mdi_server.h"
} // extern "C"

#include "event_mgr.hpp"
#include "memory_mgr.hpp"
#include "item.hpp"
#include "item_mgr.hpp"
#include "bdl.hpp"
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_BDL_FILE_ID, "BDL");

#define INVALID_CONTENT_ID 0

XLONG BDL_FILTER::MaxCEsPerTE=0;


#ifdef ENABLE_DIAG_PMON
#define MS_NAME "_MS_" /* component string for pmon prints */
DIAG_LOG_uiSegmentId_t MS_diag_segment_id  = DIAG_LOG_INVALID_SEGMENTID;
#endif

/* all BDL_FILTER methods implementation....*/
/*===========================================================================*/
MS_STATUS BDL_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BDL_FILTER_Init");
    MS_STATUS ms_status = MS_STATUS_OK;

#ifdef ENABLE_DIAG_PMON
    SYSTEM_STATUS diag_log_status;
#endif

    XDEBUG_TRACE3_0("IN BDL_FILTER_Init");

	MDI_SERVER_MetaRegBDLRecordStartNotify (CNPMonStartNfy);
	MDI_SERVER_MetaRegCNPArrived(CNPMonArrivedNfy);

	ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_CNP_MONITOR,
					   E_MS_FILTER_TYPE_BDL,
					   HandleOpenCNPMonitorJob);

	ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_FOR_CE_INFORMATION,
				      E_MS_FILTER_TYPE_BDL,
				      HandleRegisterForCeInformation);
	
	ITEM::RegisterFilterJobHandler(
	    MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING,
	    E_MS_FILTER_TYPE_BDL,
	    HandleOpenBdlFilesIfResumingJob);

    
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxCEsPerTE",
					       &MaxCEsPerTE);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxCEsPerTE  > 0);
    XDEBUG_TRACE1_1("MaxCEsPerTE = %d",MaxCEsPerTE);


#ifdef ENABLE_DIAG_PMON

	if (SYSTEM_STATUS_IS_OK (DIAG_LOG_Init()))
    {
        diag_log_status = DIAG_LOG_RegisterTraceSegment( (const char*)MS_NAME, (uint32_t)strlen((const char*)MS_NAME), NULL, &MS_diag_segment_id);
        if (diag_log_status != DIAG_LOG_STATUS_SUCCESS)
        {
            XDEBUG_TRACE1_0("DIAG_LOG_RegisterTraceSegment  failed ");
        }
    }
#endif

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void BDL_FILTER::Term(void)
{

}

/*===========================================================================*/
MS_STATUS BDL_FILTER::DeclareMemory(int num_instances)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DeclareMemory");
    MS_STATUS ms_status = MS_STATUS_OK;
    
    /* declare needed memory */
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	sizeof(BDL_DESTINATION)*MaxCEsPerTE,
	num_instances);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
XDEBUG_EXIT_POINT:
    return ms_status;
}


/* Ctor implementation.... */
BDL_FILTER::BDL_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("BDL_FILTER::Ctor");
    int i;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* init super classes */
    m_type = E_MS_FILTER_TYPE_BDL;

    m_num_items = 0;

    m_p_item = p_item;

    XI64SetLong(&m_cur_cnp_packet_num,0,0u);
    XI64SetLong(&m_last_packet_arrived,0,0u);
    
    SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);

    memset(&m_prev_cnp, 0, sizeof(CNP));
    memset(&m_cur_cnp, 0, sizeof(CNP));
    
    m_cur_content_id = INVALID_CONTENT_ID; /* no active recording */
    m_was_destinations_updated = XFALSE;
    m_cur_dest_index = MaxCEsPerTE;
    m_bytes_written_for_cur_chunk = 0;
    m_prev_cnp.content_id = INVALID_CONTENT_ID;
    m_cur_cnp.content_id = INVALID_CONTENT_ID;
    m_chunk_stat_handle = CHUNKSTAT_NULL_HANDLE;
    m_ms_port_ce_info_handle = MS_PORT_CE_INFO_HANDLE_INVALID;
    m_close_recording_files = XFALSE;
    m_is_closing_bdl_files_job= XFALSE;
    m_is_doing_resume_job = XFALSE;
    m_is_closing_ms_port_bdl_con = XFALSE;
    m_is_remux_reset_called = XFALSE;
    m_hit_me_reg_handle = 0;
    m_is_stream_file_open = XFALSE;
    m_p_attached_src  = NULL;
    m_p_attached_dest = NULL;
    m_cnp_handle = 0;

    m_p_destinations = (BDL_DESTINATION *)MEMORY_MGR::malloc(MaxCEsPerTE * sizeof(BDL_DESTINATION));
    MS_XERR_AB(m_p_destinations != XNULL);
    
    /* init all destinations values to zero */
    memset(m_p_destinations, 0, sizeof(MaxCEsPerTE * sizeof(BDL_DESTINATION)));
    
    for (i=0; i<MaxCEsPerTE; i++)
    {
	m_p_destinations[i].content_id = INVALID_CONTENT_ID;
    }


XDEBUG_EXIT_POINT:
    return ;

}

/*===========================================================================*/
BDL_FILTER::~BDL_FILTER()
{
    if (m_p_destinations != XNULL)
    {
	MEMORY_MGR::free(m_p_destinations);
	m_p_destinations = (BDL_DESTINATION*)XNULL;
    }
}


/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
void BDL_FILTER::AttachFilter(_in_ ITEM        		*p_item,
				     _in_ ATTACH_FILTER_TYPE  	 type,
				     _in_ void                	*p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;

    switch (type) 
    {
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
void BDL_FILTER::DetachFilter(_in_ ITEM                *p_item,
				     _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type) 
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
	    MS_ASSERT_ZERO("invalid detach filter type");
	    break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
MS_FILTER *BDL_FILTER::GetSource(_in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("GetSource");

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *BDL_FILTER::GetDest(ITEM *p_item)
{
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::Command(_in_ CMD       *p_cmd)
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
	    MS_ASSERT_ZERO("unknown command type");
	    break;
    }
    return;
}

/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void BDL_FILTER::AttachDest(_in_ ITEM         *p_item,
				   _in_ MS_DEST_PUSH *p_attached_dest)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \- p_attached_dest :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AttachDest");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x, "
		    "p_attached_dest= 0x%x\n", this, p_item,
		    p_attached_dest);

    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::DetachDest(_in_ ITEM *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DetachDest");

    XDEBUG_TRACE3_2("IN p_src_push = 0x%x, p_item = 0x%x\n", p_src_push,
		    p_item);

    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *BDL_FILTER::SrcPushCast2Filter()
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return this;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
				_in_ const SRC_CMD  *p_command)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- command :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Command");
    FSM_EVENT event;

    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    /* in BDL no one is intersted in this event */
	    break;
 
	case E_SRC_CMD_FILE_READY:
	    XDEBUG_TRACE1_0("File ready received");
	    event.tag = E_FSM_EVENT_FILE_READY;
		event.ms_status = p_command->data.file_ready_data.ms_status;
	    event.data.p_read_needed_info = NULL;
	    Fsm(&event);
	    break;

	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    /* bdl isn't intersted in this command but should let it pass*/
	    m_p_attached_src->Command(this, p_command);
	    break;

	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	    XDEBUG_ERR1_1("Invalid command in BDL %d", p_command->tag);
	    XDEBUG_ASSERT_ZERO("Invalid command in BDL");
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
void BDL_FILTER::QueryProp(_in_ MS_DEST_PUSH 	*p_caller,
				  _in_ SRC_PUSH_QUERY  		*p_query)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("QueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
/* passing on to source */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;
	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
        /*
	 * Invalid query
	 */
	    MS_ASSERT_ZERO("Invalid query in BDL");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::SetThreshold(_in_ MS_DEST_PUSH 	*p_caller,
				     _in_ XULONG       		 num_bytes)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_num_packets :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
/* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH                    *p_caller,
    _in_ MS_STATUS                          	 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DataWasRead");
    FSM_EVENT event;
    XDEBUG_TRACE3_0("");
    
    m_bytes_written_for_cur_chunk += p_info->bytes_read;
    
    event.data.p_data_was_read_info = p_info;
    event.ms_status = ms_status;
    event.tag = E_FSM_EVENT_DATA_WAS_READ;
    Fsm(&event);
}

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void BDL_FILTER::AttachSource(_in_ ITEM           	*p_item,
				     _in_ MS_SRC_PUSH    *p_attached_src)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \- p_attached_src
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AttachSource");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x,"
		    " p_attached_src= 0x%x\n", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::DetachSource(_in_ ITEM *p_item)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *BDL_FILTER::DestPushCast2Filter()
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return this;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::Command(_in_  MS_SRC_PUSH      	*p_caller,
				_in_  const DEST_CMD   		*p_command)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_caller :
  \- command :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case  E_DEST_CMD_STREAMING_MODE:
	    m_p_attached_dest->Command(this, p_command);
	    /* ignore it */
	    break;
	case E_DEST_CMD_SET_SPEED_TAG:
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_STEP_IFRAME:
	    XDEBUG_ERR1_1("Invalid command in BDL %d", p_command->tag);
	    XDEBUG_ASSERT_ZERO("Illegal Command in BDL");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void BDL_FILTER::QueryProp(_in_ MS_SRC_PUSH    *p_caller,
				  _in_ DEST_QUERY     *p_query)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

/* pass on to destination */
    m_p_attached_dest->QueryProp(this, p_query);
    return;
}


/*---------------------------------------------------------------------------*/
void BDL_FILTER::ReadNeeded(
    _in_ MS_SRC_PUSH                     *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_info)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadNeeded");

    FSM_EVENT event;

    event.tag = E_FSM_EVENT_READ_NEEDED;
    event.data.p_read_needed_info = p_info;

    /* storing last packet arrived (only if bufeer is not empty) */
    if (p_info->header.packet_bytes_data != 0)
    {
		StoreLastPacket(p_info); 
	  
	    XDEBUG_TRACE2_7("cur CNP packet (rasp) = (%ld, %lu) , First Packet = (%ld, %lu)"
			    "Last packet = (%ld, %lu) bytes arrived = %u",
			    MSUTILS::XI64Hi(&m_cur_cnp_packet_num),
			    MSUTILS::XI64Low(&m_cur_cnp_packet_num),
			    MSUTILS::XI64Hi(&p_info->header.first_packet_number),
			    MSUTILS::XI64Low(&p_info->header.first_packet_number),
			    MSUTILS::XI64Hi(&m_last_packet_arrived),
			    MSUTILS::XI64Low(&m_last_packet_arrived),
			    p_info->header.packet_bytes_data);
	}
    else
    {
	XDEBUG_TRACE2_0("Empty read needed received");
    }

    Fsm(&event);
   
    return;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    /* pass the command on */
    m_p_attached_dest->CancelReadNeeded(this);
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffers");
    XDEBUG_TRACE3_0("");
    
    /* this filter is not holding any data in buffers - 
       so nothing to be done  */
    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}

/*<<<<<<<<<<<<<<<<<<<<<<<<< Bdl FSM implementation >>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void BDL_FILTER::SetFsmState(_in_ BDL_FSM_STATE    new_state)
/*!<
  \Description: Changes state of Bdl FSM
  \Parameters: 
  \- new_state: the state to switch to 
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");

    XDEBUG_TRACE1_2(
	"Changing Bdl FSM state: from=%s to=%s",
	BdlFsmStateToString(m_fsm_state),
	BdlFsmStateToString(new_state));

    m_fsm_state = new_state;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::Fsm(_in_ FSM_EVENT   *p_event)
/*!<
  \Description: Finite state machine of Bdl filter
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE1_3("Bdl %#x in FSM state = %s, event = %s",
		    this,
		    BdlFsmStateToString(m_fsm_state),
		    BdlFsmEventToString(p_event->tag));

    /* sanity checks */
    MS_ASSERT((m_fsm_state > E_BDL_FSM_STATE_INVALID) &&
	      (m_fsm_state < E_BDL_FSM_STATE_LAST));
    
    MS_ASSERT((p_event->tag > E_FSM_EVENT_INVALID) &&
	      (p_event->tag < E_FSM_EVENT_LAST));

    switch (m_fsm_state)
    {
	case E_BDL_FSM_STATE_NOT_RECORDING:
	    FsmNotRecordingState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP:
	    FsmWaitReadNeededForCnpState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_CHUNK_STAT_OPEN:
	    FsmWaitChunkStatOpenState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_FILE_READY:
	    FsmWaitFileReadyState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_READ_NEEDED:
	    FsmWaitReadNeededState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE:
	    FsmWaitDiskDestWriteState(p_event);    
	    break;

	case E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE_PENDING_CNP:
	    FsmWaitDiskDestWritePendingCnpState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_REMUX_RESET:
	    FsmWaitRemuxResetState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_EOC_DISK_DEST_WRITE:
	    FsmWaitEocDiskDestWriteState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_FILE_CLOSED:
	    FsmWaitFileClosedState(p_event);
	    break;

	case E_BDL_FSM_STATE_WAITING_CHUNK_STAT_CLOSED:
	    FsmWaitChunkStatClosedState(p_event);
	    break;
		
	case E_BDL_FSM_STATE_ERROR:
	    FsmErrorState(p_event);
	    break;

	case E_BDL_FSM_STATE_INVALID:
	case E_BDL_FSM_STATE_LAST:
	    break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmNotRecordingState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for not recording state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmNotRecordingState");   
    SRC_CMD cmd;

    switch(p_event->tag)
    {
	
	case E_FSM_EVENT_CNP_ARRIVED:
	    /*  B>C - BDL filter no longer contains the CNP packet */
	    if (XI64GR(&m_last_packet_arrived,&m_cur_cnp_packet_num))
	    {
		XDEBUG_WARN1_4("Remux no longer contains the CNP packet "
			       "last packet = (%ld,%lu), CNP packet = (%ld,%lu)",
			       MSUTILS::XI64Hi(&m_last_packet_arrived),
			       MSUTILS::XI64Low(&m_last_packet_arrived),
			       MSUTILS::XI64Hi(&m_cur_cnp_packet_num),
			       MSUTILS::XI64Low(&m_cur_cnp_packet_num));
		/* remain in the state */
	    }
	    /* B=C */
	    else if (XI64Equal(&m_last_packet_arrived,&m_cur_cnp_packet_num))
		{
		SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP);
		XDEBUG_TRACE1_0("CNP already arrived and written to the disk.about to processing it");  
		lookForCnp(NULL);
		}
		/*B<C - BDL filter does not (yet) contain the CNP packet, asking for HitMe */
		else
		{
		SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP);
		cmd.tag = E_SRC_CMD_HIT_ME;
		m_p_attached_src->Command(this,&cmd);
	    }
	    break;

	case E_FSM_EVENT_READ_NEEDED:
	    /* DWR - no need to save on disk. wait till cnp arrived */
	    SendDummyDataWasRead(p_event->data.p_read_needed_info,XTRUE);
	    break;
	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    /* files are open */
	    if(m_is_stream_file_open == XTRUE)
	    {
		/* Even if we're in the job, we'll handle it in the FSM */
		CloseRecordingFiles();
	    }
	    /* only chunk stat file is open */
	    else if (m_chunk_stat_handle != CHUNKSTAT_NULL_HANDLE)
	    {
		SetFsmState(E_BDL_FSM_STATE_WAITING_CHUNK_STAT_CLOSED);
		/* closing chunk stat */
		MDI_SERVER_CloseChunkStat(ChunkStatCloseCbFunction,(void*)this,m_chunk_stat_handle);
	    }
	    /* files already closed */
	    else if (m_is_closing_bdl_files_job == XTRUE)
	    {
		m_p_item->JobUndone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING);
		m_is_closing_bdl_files_job = XFALSE;
		m_close_recording_files = XFALSE;
	    }
	    else
	    {
		/* do nothing, for MISRA */
	    }

	    break;

	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Invalid event in FsmNotRecordingState");
	    break;
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitReadNeededForCnpState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for not recording state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitReadNeededForCnpState");
#ifdef ENABLE_DIAG_PMON
    DIAG_DECLARE_FUNCTION("FsmWaitReadNeededForCnpState");
#endif
    switch(p_event->tag)
    {
	case E_FSM_EVENT_READ_NEEDED:
		lookForCnp(p_event->data.p_read_needed_info);
#ifdef ENABLE_DIAG_PMON
        DIAG_PMON_BDL_CNP_ARRIVAL(MS_diag_segment_id,m_p_item->GetXconnection(),
                                    m_cur_cnp.chunk_id,
                                    m_cur_cnp.total_num_chunks,
                                    m_cur_cnp.content_id,
                                    m_cur_cnp.chunk_size,
                                    MSUTILS::XI64Hi(&m_cur_cnp.chunk_offset),
                                    MSUTILS::XI64Low(&m_cur_cnp.chunk_offset));
#endif
        break;

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    CloseRecordingFiles();
	    break;

	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_CNP_ARRIVED:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitReadNeededForCnpState");
	    break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitFileReadyState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for waiting file ready state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitFileReadyState");

    SRC_CMD src_cmd;

    switch(p_event->tag)
    {

	case E_FSM_EVENT_FILE_READY:

		if(p_event->ms_status != MS_STATUS_OK)
		{
			ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
			break;
		}
	    m_is_stream_file_open = XTRUE;
	    /* CloseBdlFilesJob/remove contentId has been called while waiting to file ready */
	    if (m_close_recording_files == XTRUE) 
	    {
		CloseRecordingFiles();
	    }
	    /* want next chunk */
	    else if(IsNextChunkWanted() == XTRUE)
	    {
		SendSeekCommand(GetChunkOffset(m_cur_cnp.chunk_offset));

		/* after remux reset, the buffer is empty so no need to send DWR*/
		if (!m_is_doing_resume_job)
		{
		    SRC_PUSH_DATA_WAS_READ_INFO   data_was_read_info;

			data_was_read_info.bytes_read = 0;
			data_was_read_info.processing_done = XTRUE;
		
    /* DWR sending */
			m_p_attached_src->DataWasRead(this,
				  MS_STATUS_OK,
				  &data_was_read_info);		
		}
		/* if its the recording start, or the system is after remux reset(fusion), 
		   waiting to get chunk data, otherwise, there were packets lost, and need to 
		   call remux reset */
		if(m_cur_cnp.chunk_id==0 || m_is_doing_resume_job)
		{
		    SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED);
		}
		else
		{
		    SetFsmState(E_BDL_FSM_STATE_WAITING_REMUX_RESET);
		    m_is_remux_reset_called = XTRUE;

		    src_cmd.tag = E_SRC_CMD_REMUX_RESET;
		    XDEBUG_TRACE1_0("About to send REMUX_RESET since the first cnp we got is not with id=0");
		    m_p_attached_src->Command(this,&src_cmd);
		}
	    }
	    /* chunk is already recorded.skip that chunk */
	    else
	    {
		XDEBUG_TRACE1_1("Chunk No %d was already completed. "
						"there is no need to record",
						m_cur_cnp.chunk_id);
		/* DWR - but not processed (send again) */
		SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);
		SendDummyDataWasRead(p_event->data.p_read_needed_info,XFALSE);
	    }

	    /* after the files are open,the resume job is over */
	    if (m_is_doing_resume_job == XTRUE)
	    {
			m_p_item->JobDone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING,MS_STATUS_OK);
			m_is_doing_resume_job = XFALSE;
	    }
	    break;

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    break; /* ignore till the file will be open */

	case E_FSM_EVENT_READ_NEEDED:
	    MS_ASSERT_ZERO("Unexpected read needed event in FsmWaitFileReadyState," 
			   " Gap is too short?");
	    break;
	case E_FSM_EVENT_CNP_ARRIVED:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE	:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitFileReadyState");
	    break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitChunkStatOpenState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for chunk stat open state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitChunkStatOpenState");
    DEST_CMD dest_cmd;

    switch(p_event->tag)
    {

	case E_FSM_EVENT_CHUNK_STAT_OPEN:

	    /* no need to notify after remux reset, the notification
	       for that content was already sent */
	    if (!m_is_doing_resume_job)
	    {
		/* notify that the current CID starts to record */
		if (MS_PORT_CE_INFO_NotifyCeStatus(
			m_ms_port_ce_info_handle,
			m_cur_content_id,
			MS_PORT_CE_INFO_CONTENT_STATUS_STARTED) != MS_PORT_CE_INFO_STATUS_OK) 
		{
		    MS_ASSERT_ZERO("MS_PORT_CE_INFO_NotifyCeStatus Failed");
		    ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
		}
	    }
		
	    /* CloseBdlFilesJob/removeContentID has been called while waiting to chunk stat to open */
	    if (m_close_recording_files == XTRUE)
	    {
		SetFsmState(E_BDL_FSM_STATE_WAITING_CHUNK_STAT_CLOSED);
		/* closing chunk stat */
		MS_ASSERT(m_chunk_stat_handle != CHUNKSTAT_NULL_HANDLE);
		MDI_SERVER_CloseChunkStat(ChunkStatCloseCbFunction,(void*)this,m_chunk_stat_handle);
	    }
	    else
	    {
		SetFsmState(E_BDL_FSM_STATE_WAITING_FILE_READY);

		/* open recording file */
		dest_cmd.tag = E_DEST_CMD_UPDATE_FILE_TAG;
		dest_cmd.data.update_file_data.open_file = XTRUE;
		dest_cmd.data.update_file_data.p_file_name = 
		    m_p_destinations[m_cur_dest_index].file_name;
		dest_cmd.data.update_file_data.append_to_file = XTRUE; /* always open in append mode */
		m_p_attached_dest->Command(this,&dest_cmd);
	    }

	    break;

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    break; /* ignore till the chunk stat will be open */

	case E_FSM_EVENT_READ_NEEDED:
	    MS_ASSERT_ZERO("Unexpected read needed event in FsmWaitChunkStatOpenState," 
			   " Gap is too short?");
	    break;
	case E_FSM_EVENT_CNP_ARRIVED:
	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitChunkStatOpenState");
	    break;

    }/* switch */
}


/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitReadNeededState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for waiting read needed state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitReadNeededState");

    SRC_CMD src_cmd;
    XULONG bytes_read;

    switch(p_event->tag)
    {

	case E_FSM_EVENT_READ_NEEDED:

	    bytes_read = p_event->data.p_read_needed_info->header.packet_bytes_data;

	    /* Too many packets.(missed CNP) */
	    if ((bytes_read + m_bytes_written_for_cur_chunk) > m_cur_cnp.chunk_size)
	    {
		XDEBUG_TRACE1_2("Too many packets arrived. missed CNP. "
				"bytes_read = %u, chunk size = %u",
				bytes_read + m_bytes_written_for_cur_chunk,
				m_cur_cnp.chunk_size);

		SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);

		/* notify remux that data can be discarded */
		SendDummyDataWasRead(p_event->data.p_read_needed_info,XTRUE);
		m_bytes_written_for_cur_chunk = 0;
	    }
	    else
	    {
		SetFsmState(E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE);
		/* Disk Dest (ReadNeeded) */
		SendReadNeeded(p_event->data.p_read_needed_info);		
	    }
	    break;

	case E_FSM_EVENT_CNP_ARRIVED:
	    /*  B>C - BDL filter no longer contains the CNP packet (missed CNP) */
	    if (XI64GR(&m_last_packet_arrived,&m_cur_cnp_packet_num))
	    {
		SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);
		m_bytes_written_for_cur_chunk = 0;
	    }
	    /* B=C - CNP packet is already on the disk (it arrived before the CNP notification,
		   and thus not handle as CNP)*/
	    else if (XI64Equal(&m_last_packet_arrived,&m_cur_cnp_packet_num))
		{
			SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP);
			XDEBUG_TRACE1_0("CNP already arrived and written to the disk.about to processing it");
			lookForCnp(NULL);
		}
		/* B<C - BDL filter does not (yet) contain the CNP packet, asking for HitMe */
	    else
		{
		SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP);
		src_cmd.tag = E_SRC_CMD_HIT_ME;
		m_p_attached_src->Command(this,&src_cmd);
	    }
	    break;

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    CloseRecordingFiles();
	    break;

	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitReadNeededState");
	    break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitDiskDestWriteState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for waiting read needed state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitDiskDestWriteState");
  

    switch(p_event->tag)
    {

	case E_FSM_EVENT_DATA_WAS_READ:
	    m_p_attached_src->DataWasRead(this,
					  p_event->ms_status,
					  p_event->data.p_data_was_read_info);

	    if (m_close_recording_files != XTRUE) 
	    {
		SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED);
	    }
	    else /* CloseBdlFilesJob/remove contentId has been called while waiting disk dest write */
	    {
		CloseRecordingFiles();
	    }

	    break;

	case E_FSM_EVENT_CNP_ARRIVED:
	    SetFsmState(E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE_PENDING_CNP);
	    break;

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    break; /* ignore till we get data was read */

	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_READ_NEEDED:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitDiskDestWriteState");
	    break;

    }/* switch */
}


/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitDiskDestWritePendingCnpState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for waiting read needed state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitDiskDestWritePendingCnpState");

    SRC_CMD src_cmd;
	    

    switch(p_event->tag)
    {

	case E_FSM_EVENT_DATA_WAS_READ:
			m_p_attached_src->DataWasRead(this,
						p_event->ms_status,
						p_event->data.p_data_was_read_info);

	    if (m_close_recording_files != XTRUE) 
	    {
			SetFsmState( E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP);
			/* B=C - CNP packet is already on the disk (it arrived before the CNP notification,
			   and thus not handle as CNP)*/
			if (XI64Equal(&m_last_packet_arrived,&m_cur_cnp_packet_num))
			{
				XDEBUG_TRACE1_0("CNP already arrived and written to the disk.about to processing it");  
				lookForCnp(NULL);
			}
			
			/* B<C - BDL filter does not (yet) contain the CNP packet, asking for HitMe */
			if (!XI64GR(&m_last_packet_arrived,&m_cur_cnp_packet_num))	
			{
				src_cmd.tag = E_SRC_CMD_HIT_ME;
				m_p_attached_src->Command(this,&src_cmd);
			}
		}
	    else /* CloseBdlFilesJob/remove contentId has been called while waiting to disk dest write */
	    {
			CloseRecordingFiles();
	    }
	    break;

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    break; /* ignore till we get data was read */

	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_READ_NEEDED:
	case E_FSM_EVENT_CNP_ARRIVED:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitDiskDestWritePendingCnpState");
	    break;


    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitRemuxResetState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for waiting remux reset state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitRemuxResetState");

    switch(p_event->tag)
    {
	case E_FSM_EVENT_REMUX_RESET:
	    XDEBUG_TRACE1_0("Remux Reset was called. missed packets");  
	    m_is_remux_reset_called = XFALSE;
	    SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED);
	
	    break;
	case E_FSM_EVENT_READ_NEEDED:
	    XDEBUG_WARN1_0("Unexpected read needed event in FsmWaitRemuxResetState," 
			   " Gap is too short?");
	    /* ignoring the data (not passing the data to diskdest) */
	    SendDummyDataWasRead(p_event->data.p_read_needed_info,XTRUE);
	    break;

	case E_FSM_EVENT_CNP_ARRIVED:
	    XDEBUG_ERR1_0("Unexpected CNP arrived event in FsmWaitRemuxResetState," 
			  " Gap is too short?");
	    break; /* ignoring */

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    CloseRecordingFiles();
	    break;

	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitRemuxResetState");
	    break;
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitEocDiskDestWriteState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for waiting End of CE Disk Dest Write state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitEocDiskDestWriteState");

    XULONG 			chunk_size;
    XULONG 			bytes_not_written;
    XULONG 			lcm;
    CHUNKSTAT_CHUNK_STATE 	cur_chunk_stat;
    CHUNKSTAT_CHUNK_STATE 	eventStatus;
    MS_PORT_CE_INFO_STATUS 	ce_info_status;
    XBOOL 			want_next_chunk;
    SRC_CMD 		src_cmd;
    DEST_QUERY 		dest_query; 
    CHUNKSTAT_STATUS 	chunkstat_status = CHUNKSTAT_STATUS_OK;

    /* query for LCM size */
    dest_query.tag = E_DEST_QUERY_TAG_READ_REQUIREMENTS;
    m_p_attached_dest->QueryProp(this, &dest_query);
    lcm	= dest_query.data.read_requirements_data.quantum_size_bytes;

    switch(p_event->tag)
    {
	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_CNP_ARRIVED:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitEocDiskDestWriteState");
	    break;

	case E_FSM_EVENT_READ_NEEDED:   
	    if (p_event->data.p_read_needed_info->header.packet_bytes_data < lcm)
	    {
			SendReadNeeded(p_event->data.p_read_needed_info);
	    }
	    else
	    {
			MS_ASSERT_ZERO("Invalid read needed in FsmWaitEocDiskDestWriteState");
	    }
	    break;


	case E_FSM_EVENT_DATA_WAS_READ:

	    /* Remux (DWR) */
		if (p_event->data.p_data_was_read_info != NULL)
		{
			m_p_attached_src->DataWasRead(this,
						p_event->ms_status,
						p_event->data.p_data_was_read_info);
		}

	    /* getting the expected chunk size */
	    chunk_size = m_prev_cnp.chunk_size;
	    bytes_not_written = chunk_size - m_bytes_written_for_cur_chunk;

	    /* if last chunk is not aligned to LCM, write the last bytes
	       which are less then lcm. */
	    if((m_cur_cnp.chunk_size == 0) && (bytes_not_written >0) && (bytes_not_written < lcm))
	    {
			XDEBUG_TRACE1_2("About to write the last LCM of last chunk. bytes to write= %u, chunk_size=%u",
					bytes_not_written,
					chunk_size);

			src_cmd.tag = E_SRC_CMD_HIT_ME;
			m_p_attached_src->Command(this,&src_cmd);
			break;
	    }

	    /* TBD: change this assert - what if disk dest write only part of the data? should we sent it again? */
	    MS_ASSERT(bytes_not_written == 0);

	    cur_chunk_stat = (m_bytes_written_for_cur_chunk == chunk_size)? /* full chunk */ 
		E_CHUNKSTAT_STATE_RECORDED_COMPLETE: 
	    E_CHUNKSTAT_STATE_NOT_RECORDED;
					   
	    m_bytes_written_for_cur_chunk = 0;

	    /* update chunk status */
	    chunkstat_status = CHUNKSTAT_SetChunkStatus(m_chunk_stat_handle,
							m_prev_cnp.chunk_id,
							cur_chunk_stat); 

	    MS_XERR_AB (chunkstat_status == CHUNKSTAT_STATUS_OK);

	    chunkstat_status = CHUNKSTAT_GetEventStatus(m_chunk_stat_handle,
							&eventStatus);

	    MS_XERR_AB (chunkstat_status == CHUNKSTAT_STATUS_OK);

	    /* End of CE - either the last chunk arrived, or the event is 
	       complete and no need to record any more chunks */ 
	    if (m_cur_cnp.chunk_size == 0 || eventStatus == E_CHUNKSTAT_STATE_RECORDED_COMPLETE)
	    {
			if (m_cur_cnp.chunk_size == 0)
			{
				MS_MIL_DBG_1("End of CE - got the last chunk (cid = %u)",m_cur_content_id);
			}
			if (eventStatus == E_CHUNKSTAT_STATE_RECORDED_COMPLETE)
			{
				MS_MIL_DBG_1("CE is fully recorded. no need to record any more chunks (cid = %u)"
					    ,m_cur_content_id);
			}
			/* notify client that ce is over */
			ce_info_status = MS_PORT_CE_INFO_NotifyCeStatus(
				m_ms_port_ce_info_handle, 
				m_cur_content_id,
				MS_PORT_CE_INFO_CONTENT_STATUS_COMPLETED);

			MS_ASSERT(ce_info_status == MS_PORT_CE_INFO_STATUS_OK);
			CloseRecordingFiles();
			break;
	    }

	    /* CloseBdlFilesJob/remove contentId has been called while waiting to disk dest write */
	    if (m_close_recording_files == XTRUE)
	    {
			CloseRecordingFiles();
			break;
	    }

	    /* do we want the next chunk */
	    want_next_chunk = IsNextChunkWanted();

		/* want next chunk */
		if(want_next_chunk == XTRUE)
		{
			/* full chunk */
			if(cur_chunk_stat == E_CHUNKSTAT_STATE_RECORDED_COMPLETE )
			{
				SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED);
			}
			/* ERROR case - disk dest not write all the data, sending remux reset */
			else
			{
				SetFsmState(E_BDL_FSM_STATE_WAITING_REMUX_RESET);
				m_is_remux_reset_called = XTRUE;
				SendSeekCommand(GetChunkOffset(m_cur_cnp.chunk_offset));
				src_cmd.tag = E_SRC_CMD_REMUX_RESET;
				XDEBUG_ERR1_1("Not all bytes that arrived for chunk no %d were written to the disk. "
						"About to send REMUX_RESET",
						 m_prev_cnp.chunk_id);
				m_p_attached_src->Command(this,&src_cmd);
			}
		
	    }
		/* !want next chunk */
		else
		{
			XDEBUG_TRACE1_1("Chunk No %d was already completed. "
						"there is no need to record",
						m_cur_cnp.chunk_id);
		    SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);
		}
			
	    break;

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    break; /* ignore till we get data was read */

    }/* switch */

XDEBUG_EXIT_POINT:
    if (chunkstat_status != CHUNKSTAT_STATUS_OK)
    {
	ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitFileClosedState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for waiting file closed state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitFileClosedState");

    switch(p_event->tag)
    {
	case E_FSM_EVENT_FILE_READY:
		/* we must continue closing, though we got error */
		MS_ASSERT(p_event->ms_status == MS_STATUS_OK);
	    m_is_stream_file_open = XFALSE;
	    SetFsmState(E_BDL_FSM_STATE_WAITING_CHUNK_STAT_CLOSED);
	    /* closing chunk stat */
	    MS_ASSERT(m_chunk_stat_handle != CHUNKSTAT_NULL_HANDLE);
	    MDI_SERVER_CloseChunkStat(ChunkStatCloseCbFunction,(void*)this,m_chunk_stat_handle);
	    break;

	    /* can get this event, since the files can start close when waiting read nedded */
	case E_FSM_EVENT_READ_NEEDED:
	    /* ignoring the data (not passing the data to diskdest) */
	    SendDummyDataWasRead(p_event->data.p_read_needed_info,XTRUE);
	    break;

	    /* can get this event, since the files can start closing in the middle of recording */
	case E_FSM_EVENT_CNP_ARRIVED:
	    break; /* ignoring */

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    break; /* ignore. we already closing files */

	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitFileClosedState");
	    break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmWaitChunkStatClosedState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for waiting chunk stat close state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitChunkStatClosedState");

    XULONG cur_cid;
    MS_PORT_CE_INFO_STATUS ce_info_status = MS_PORT_CE_INFO_STATUS_OK;

    switch(p_event->tag)
    {
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:

	    SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);
		
	    /* in case that we are closing files due due to remux reset, no need to inform the client, \
	       since the recording is still on going */
	    if(m_ms_port_ce_info_handle!= MS_PORT_CE_INFO_HANDLE_INVALID && m_is_remux_reset_called == XFALSE)
	    {
		/* How can we determine whether this was b/c the MCM is closing the MSM
		   without coordinating with the VRM, or whether it's a normal chunk stat closing?
		   If it's normal, MS_PORT_BDL_MS_NotifyCeStatus() has already been called with 
		   MS_PORT_BDL_CE_AV_CONTENT_STATUS_COMPLETED. Will the call using MS_PORT_BDL_CE_AV_CONTENT_STATUS_STOPPED
		   override that? TBD: check with VRM! */
		if (m_is_closing_bdl_files_job == XTRUE)
		{
		    ce_info_status = MS_PORT_CE_INFO_NotifyCeStatus(
			m_ms_port_ce_info_handle, 
			m_cur_content_id,
			MS_PORT_CE_INFO_CONTENT_STATUS_STOPPED);
		    
		    MS_ASSERT(ce_info_status == MS_PORT_CE_INFO_STATUS_OK);
		}
		
		/* sending notificcation that recording files are closed */
		ce_info_status = MS_PORT_CE_INFO_NotifyCeStatus(
		    m_ms_port_ce_info_handle, 
		    m_cur_content_id,
		    MS_PORT_CE_INFO_CONTENT_STATUS_FILES_CLOSED);
		
		MS_ASSERT(ce_info_status == MS_PORT_CE_INFO_STATUS_OK);
	    }

	    cur_cid = m_cur_content_id;
		
	    /* CE recording is done */
	    m_cur_content_id = INVALID_CONTENT_ID;
	    m_close_recording_files = XFALSE;

	    if (m_is_closing_bdl_files_job== XTRUE)
	    {
		m_p_item->JobUndone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING);
		m_is_closing_bdl_files_job= XFALSE;
	    }

	    /* can happen if removeCid was called during resume job */
	    if (m_is_doing_resume_job)
	    {
		m_p_item->JobDone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING,MS_STATUS_OK);
		m_is_doing_resume_job = XFALSE;
	    }

	    break;

	    /* can get this event, since the files can start close when waiting read nedded */
	case E_FSM_EVENT_READ_NEEDED:
	    /* ignoring the data (not passing the data to diskdest) */
	    SendDummyDataWasRead(p_event->data.p_read_needed_info,XTRUE);
	    break;

	    /* can get this event, since the files can start closing in the middle of recording */
	case E_FSM_EVENT_CNP_ARRIVED:
	    break; /* ignoring */

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    break; /* ignore. we already closing files */

	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_DATA_WAS_READ:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitChunkStatClosedState");
	    break;

    }/* switch */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::FsmErrorState(_in_ FSM_EVENT       *p_event)
/*!<
  \Description: Finite state machine for error state
  \Parameters: 
  \- p_event: Event occured
  \Temporal Properties: Synchronous, Immediate                      
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmErrorState");

    switch(p_event->tag)
    {
	case E_FSM_EVENT_READ_NEEDED:
	    /* ignoring the data (not passing the data to diskdest) */
	    SendDummyDataWasRead(p_event->data.p_read_needed_info,XTRUE);
	    break;

	case E_FSM_EVENT_DATA_WAS_READ:
	    /* reporting to remux */
	    m_p_attached_src->DataWasRead(this,
					  p_event->ms_status,
					  p_event->data.p_data_was_read_info);
	    break;
	
	case E_FSM_EVENT_CNP_ARRIVED:
	    /* ignoring */
	    break;

	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    /* files are open */
	    if(m_is_stream_file_open == XTRUE)
	    {
		CloseRecordingFiles();
	    }
	    /* only chunk stat file is open */
	    else if (m_chunk_stat_handle != CHUNKSTAT_NULL_HANDLE)
	    {
		SetFsmState(E_BDL_FSM_STATE_WAITING_CHUNK_STAT_CLOSED);
		/* closing chunk stat */
		MDI_SERVER_CloseChunkStat(ChunkStatCloseCbFunction,(void*)this,m_chunk_stat_handle);
	    }
	    /* files already closed */
	    else if (m_is_closing_bdl_files_job== XTRUE)
	    {
		m_p_item->JobUndone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING);
		m_is_closing_bdl_files_job= XFALSE;
		m_close_recording_files = XFALSE;
	    }
	    else
	    {
		/* do nothing, for MISRA.IF.NO_ELSE */
	    }

	    break;

	case E_FSM_EVENT_REMUX_RESET:
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	case E_FSM_EVENT_FILE_READY:
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmErrorState");
	    break;

    }/* switch */
}



/*<<<<<<<<<<<<<<<<<<<< callback functions implementation >>>>>>>>>>>>>>>>>>>>>*/

void BDL_FILTER::sendHitMe(_in_ EVENTMGR_NFY_DATA data)
/*!<
  \Description: This function is a CB function called by Event Manager, as a result 
  of register to EVENTMGR_RegisterEventNfyFunc, with a timout.
  The function is sending hit me command to the remux filter.
				
  \Parameters:
  \- data: user data (this filter)
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("sendHitMe");

    BDL_FILTER      *p_bdl;
    SRC_CMD cmd;

    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
	p_bdl = (BDL_FILTER*)data.data.event_occured_data.p_user_data;
	
	XDEBUG_TRACE1_0("Sending Hit Me.");
	/* sending hit me command */
	cmd.tag = E_SRC_CMD_HIT_ME;
	p_bdl->m_p_attached_src->Command(p_bdl,&cmd);
	EVENTMGR::UnregisterEventNfyFunc(p_bdl->m_hit_me_reg_handle);
	/* mark we are unregistered */
	p_bdl->m_hit_me_reg_handle = 0;
    }
    else  /* data.type != E_EVENTMGR_NFY_TYPE_EVENT_OCCURED */
    {
        MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
    }

}
/*---------------------------------------------------------------------------*/

void BDL_FILTER::CNPMonStartNfy(_in_ CNPMON_HANDLE context_handle, _in_ XCONNECTION xcon )
/*!<
  \Description: This function is called by MDI Server when CNPMonitor
  start running.
  \Parameters:
  \- contextHandle: cnpmon handle
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CNPMonStartNfy");

    ITEM        	*p_item = ITEM_MGR::GetItemByXcon(xcon);
    
    XDEBUG_TRACE1_2("context = %lu, xcon = %lu", context_handle,xcon);

    if (p_item != XNULL)     /* such an item does exist */
    {
	p_item->JobDone(MS_JOB_ID_OPEN_CNP_MONITOR,
			MS_STATUS_OK);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
    }
}
/*---------------------------------------------------------------------------*/
void BDL_FILTER::CNPMonArrivedNfy(_in_ XCONNECTION xcon, XI64 packet_num)
/*!<
  \Description: This function is called by MDI Server each time that CNP
  notification received from CNPMonitor.
  \Parameters:
  \- xcon: The xconnection for the CNP
  \- packet_num: The packet number
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CNPMonArrivedNfy");

    ITEM        	*p_item = ITEM_MGR::GetItemByXcon(xcon);
    BDL_FILTER 	*p_bdl 	= NULL;
    FSM_EVENT    	 event;
    
    XDEBUG_TRACE1_1("CNP Arrived on XCon = %lu", xcon);

    if (p_item != XNULL)     /* such an item does exist */
    {
	p_bdl = (BDL_FILTER*)p_item->GetFilter(E_MS_FILTER_TYPE_BDL);

	XI64Set(&(p_bdl->m_cur_cnp_packet_num), &packet_num);
	/* there is a diffrent of 1 packet betweem MDI and mediastreamer in packet counting */
	XI64Add(&(p_bdl->m_cur_cnp_packet_num),
		&(p_bdl->m_cur_cnp_packet_num),
		&ms_one64);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that XConnection");
	return; /* MHM: otherwise, p_bdl isn't initialized */
    }
    
    event.tag = E_FSM_EVENT_CNP_ARRIVED;
    p_bdl->Fsm(&event);

}
/*---------------------------------------------------------------------------*/
void BDL_FILTER::HandleOpenCNPMonitorJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_CNP_MONITOR job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (do/undo).
  \- p_user_data : Pointer to the bdl filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenCNPMonitorJob");

    BDL_FILTER *p_bdl = (BDL_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_CNP_MONITOR);
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_bdl->DoOpenCNPMonitorJob();
	    break;
	case E_JOB_OPERATION_UNDO:
	    p_bdl->UndoOpenCNPMonitorJob();
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::DoOpenCNPMonitorJob()
/*!<
  \Description: Open CNPMonitor for record job implementation
  This function should be a run job.
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpenCNPMonitorJob");

    XDEBUG_TRACE3_0("");

    MDI_SERVER_OpenCNPMonitor(OpenCNPMonitorCB,
			      this,
			      m_p_item->GetXconnection());
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::UndoOpenCNPMonitorJob()
/*!<
  \Description: Close CNPMonitor (after record) job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    MDI_SERVER_CloseCNPMonitor(StopCNPMonitorCB,
			       this,
			       m_cnp_handle);
}


/*---------------------------------------------------------------------------*/
void BDL_FILTER::StopCNPMonitorCB(_in_ void                     *p_user_data,
					 _in_ const MDI_SERVER_INFO    *p_info)
/*!<
  \Description: MDI server stop record callback function
  \Parameters:
  \- user_data: Pointer to user data
  \- p_info: Pointer to MDI server info struct
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopCNPMonitorCB");

    BDL_FILTER *p_bdl = (BDL_FILTER *)p_user_data;

    XDEBUG_TRACE1_1("xcon = %lu", p_bdl->m_p_item->GetXconnection());

    if(p_info->u.get_cnpmon_data.cnp_status != CNPMON_STATUS_OK)
    {
		MS_ASSERT_ZERO("Error from MDI server:\n\t"
		       "Failed to close CNP Monitor after record");
    }

    p_bdl->m_p_item->JobUndone(MS_JOB_ID_OPEN_CNP_MONITOR);
}
/*---------------------------------------------------------------------------*/
void BDL_FILTER::OpenCNPMonitorCB(_in_ void                     *p_user_data,
					 _in_ const MDI_SERVER_INFO    *p_info)
/*!<
  \Description: MDI server start record callback function
  \Parameters:
  \- user_data: Pointer to user data
  \- p_info: Pointer to MDI server info struct
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OpenCNPMonitorCB");

    MS_STATUS        ms_status = MS_STATUS_OK;
    BDL_FILTER       *p_bdl = (BDL_FILTER *)p_user_data;

    if(p_info->u.get_cnpmon_data.cnp_status == CNPMON_STATUS_OK)
    {
	p_bdl->m_cnp_handle = p_info->u.get_cnpmon_data.cnp_context;
    }
    else  /* MDI_SERVER_OpenCNPMonitor failed */
    {
	MS_ASSERT_ZERO("Error from MDI server:\n\t"
		       "Failed to open CNPMon for record");
	XERR_RAISE(ms_status, MS_STATUS_ERROR); 	
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	p_bdl->m_p_item->JobDone(MS_JOB_ID_OPEN_CNP_MONITOR, ms_status);
    }
    /* else wait for rasp notify and only then notify that the job is done */
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::UndoOpenBdlFilesIfResumingJob()

/*!<
  \Description:  Close bdl files job implementation
  \Temporal Properties: Asynchronous, Long
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("UndoOpenBdlFilesIfResumingJob");

	FSM_EVENT event;

	if (m_hit_me_reg_handle != 0)
	{
	    EVENTMGR::UnregisterEventNfyFunc(m_hit_me_reg_handle);
		/* mark we are unregistered */
		m_hit_me_reg_handle = 0;
	}
	/* recording is on, files still open */
	if(	m_cur_content_id != INVALID_CONTENT_ID)
	{
		XDEBUG_TRACE1_0("start closing BDL files");
		m_is_closing_bdl_files_job= XTRUE;
		m_close_recording_files = XTRUE;
		event.tag = E_FSM_EVENT_CLOSE_RECORDING_FILES;
		Fsm(&event);
	}
	else
	{
		XDEBUG_TRACE1_0("BDL files already closed, nothing to be done");
		m_p_item->JobUndone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING);
	}
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::HandleRegisterForCeInformation(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_REGISTER_FOR_CE_INFORMATION job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (do/undo).
  \- p_user_data : Pointer to the bdl filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlerRegisterForCeInformation");

    BDL_FILTER *p_bdl = (BDL_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_REGISTER_FOR_CE_INFORMATION);
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_bdl->DoRegisterForCeInformationJob();
	    break;
	case E_JOB_OPERATION_UNDO:
	    p_bdl->UndoRegisterForCeInformationJob();
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::DoRegisterForCeInformationJob()
/*!<
  \Description: Open the session with MS_PORT_CE_INFO, for record job implementation
  This function should be a run job.
  \Temporal Properties: synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoRegisterForCeInformationJob");

	XCONNECTION		 xcon = m_p_item->GetXconnection();  
    MS_PORT_CE_INFO_STATUS      open_status;

    XDEBUG_TRACE1_1("Opening MS_PORT_CE_INFO Session, xcon = %lu",xcon);
	/* report Item that job done, only after the CB from MS_PORT_CE_INFO is called */
    open_status = MS_PORT_CE_INFO_OpenSession(xcon,
					MsPortBdlSessionNfyFunc,
					CeUpdateFunc,
					      (void*)this,
					      m_is_remux_reset_called);
	
    if(open_status == MS_PORT_CE_INFO_STATUS_NOT_NEEDED)
    {
	XDEBUG_TRACE1_0("no need to open ce session in remux reset scenario in evolution (since it was not closed) - notifying job done");
	m_p_item->JobDone(MS_JOB_ID_REGISTER_FOR_CE_INFORMATION,MS_STATUS_OK);
    }
    else
    {
	if(open_status != MS_PORT_CE_INFO_STATUS_OK) 
	{
	    MS_ASSERT_ZERO("Failed to open MS_PORT_CE_INFO Session");
	    m_p_item->JobDone(MS_JOB_ID_REGISTER_FOR_CE_INFORMATION,MS_STATUS_ERROR);
	}
    }
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::UndoRegisterForCeInformationJob()
/*!<
  \Description: Close the session with MS_PORT_CE_INFO (after record) job implementation
  \Parameters:
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("UndoRegisterForCeInformationJob");

	MS_PORT_CE_INFO_STATUS close_status;

	MS_ASSERT(m_ms_port_ce_info_handle != MS_PORT_CE_INFO_HANDLE_INVALID);

    XDEBUG_TRACE1_1("Closing MS_PORT_CE_INFO Session.handle=%u",m_ms_port_ce_info_handle);
	m_is_closing_ms_port_bdl_con = XTRUE;
	close_status = MS_PORT_CE_INFO_CloseSession(m_ms_port_ce_info_handle,
						     m_is_remux_reset_called);
	if(close_status == MS_PORT_CE_INFO_STATUS_NOT_NEEDED)
	{
	    XDEBUG_TRACE1_0("no need to close ce session in remux reset scenario in evolution - notifying job undone");
	    m_is_closing_ms_port_bdl_con = XFALSE;
	    m_p_item->JobUndone(MS_JOB_ID_REGISTER_FOR_CE_INFORMATION);
	}
	else
	{
	    if (close_status != MS_PORT_CE_INFO_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Failed to close MS_PORT_CE_INFO Session");
		m_p_item->JobUndone(MS_JOB_ID_REGISTER_FOR_CE_INFORMATION);
	    }
	}
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::HandleOpenBdlFilesIfResumingJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (do/undo).
  \- p_user_data : Pointer to the bdl filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenBdlFilesIfResumingJob");

    BDL_FILTER *p_bdl = (BDL_FILTER*)p_user_data;
	
    MS_ASSERT(job_id == MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING);
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_bdl->DoOpenBdlFilesIfResumingJob();
	    break;
	case E_JOB_OPERATION_UNDO:
		p_bdl->UndoOpenBdlFilesIfResumingJob();
		break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }

}


/*---------------------------------------------------------------------------*/
void BDL_FILTER::DoOpenBdlFilesIfResumingJob()
/*!<
  \Description: Open the session with MS_PORT_CE_INFO, for record job implementation
  This function should be a run job.
  \Temporal Properties: synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpenBdlFilesIfResumingJob");

    /* The recording is after remux reset, and waiting to resume.
       needs to open the files and resume writing */
    if (m_is_remux_reset_called)
    {
	m_is_remux_reset_called = XFALSE;
	
	if(m_p_destinations[m_cur_dest_index].content_id != INVALID_CONTENT_ID)
	{
	    XDEBUG_TRACE1_0("After remux reset.resuming BDL recording. about to open files...");
	    m_is_doing_resume_job = XTRUE;
	    OpenChunkStat();
	}
	else
	{
	    XDEBUG_TRACE1_0("Content acquisition was stopped during remux reset. no need to resume");
	    m_p_item->JobDone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING,MS_STATUS_OK); /* nothing to be done */
	}
    }
    else
    {
	XDEBUG_TRACE1_0("This is a new recording. no need to resume");
	m_p_item->JobDone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING,MS_STATUS_OK); /* nothing to be done */
    }
    
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::MsPortBdlSessionNfyFunc (MS_PORT_CE_INFO_HANDLE    handle,
						 XBOOL              is_opened,
						 void*              p_user_data,
						 MS_PORT_CE_INFO_STATUS          status)
/*!<
  \Description: 
  \Parameters:
  \Temporal Properties: ASynchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsPortBdlSessionNfyFunc");
    
    MS_PORT_CE_INFO_SESSION_NFY_INFO   nfy_info;
    nfy_info.is_opened = is_opened;
    nfy_info.handle = handle;
    nfy_info.status = status;
    
    if (p_user_data == NULL)
    {
	MS_ASSERT_ZERO("p_user_data == NULL!");
    }
    else
    {
	/* in order to report job done/undone for the OPEN_MS_PORT_CE_INFO_SESSION job,
	   need to move to event mgr context */
	EVENTMGR::CallNfyFunc(HandleMsPortBdlSessionNtfy,
			      p_user_data,
			      &nfy_info,
			      sizeof(nfy_info));
    }
}
/*---------------------------------------------------------------------------*/
void BDL_FILTER::CeUpdateFunc(MS_PORT_CE_INFO_HANDLE     handle,
				     XULONG              cid,
				     void*               p_user_data,
				     MS_PORT_CE_INFO_UPDATE_CE  update_operation,
				     XI64                *p_file_size,
				     XUCHAR              *p_file_name)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CeUpdateFunc");
    
    CE_UPDATE_INFO   	ce_update_info;
    BDL_FILTER	*p_bdl;

    if ((update_operation == MS_PORT_CE_INFO_UPDATE_CE_REMOVE) && 
	((p_file_size != NULL) || (p_file_name != NULL)))
    {
	MS_ASSERT_ZERO("Invalid Parameters for MS_PORT_CE_INFO_UPDATE_CE_REMOVE");
    }

    if ((update_operation == MS_PORT_CE_INFO_UPDATE_CE_ADD) &&
	((p_file_size == NULL) || (p_file_name == NULL) || 
	 (strlen((char *)p_file_name)>=MS_MAX_FILE_NAME)))
    {
	MS_ASSERT_ZERO("Invalid Parameters for MS_PORT_CE_INFO_UPDATE_CE_ADD"); /* can we call to notify client with error
																			from this context? */
    }
    else
    {
	MS_XERR_AB(p_user_data != NULL);
	ce_update_info.update_operation = update_operation;
	ce_update_info.cid = cid;
	if (update_operation == MS_PORT_CE_INFO_UPDATE_CE_ADD)
	{
	    p_bdl = (BDL_FILTER*)p_user_data;
	    
	    MS_XERR_AB(MS_COMMON::GetDestAllocatedBuf(
			   p_bdl->m_p_item->GetXconnection(),
			   &ce_update_info.p_file_name) == MS_STATUS_OK);
	    
	    XI64Set(&ce_update_info.file_size,p_file_size);
	    strcpy(ce_update_info.p_file_name,(char *)p_file_name);
	}
	
	EVENTMGR::CallNfyFunc(HandleCeUpdate,
			     p_user_data,
			     &ce_update_info,
			     sizeof(ce_update_info));
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::HandleMsPortBdlSessionNtfy(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleMsPortBdlSessionNtfy");

    BDL_FILTER			*p_bdl;
    MS_PORT_CE_INFO_SESSION_NFY_INFO   	*p_nfy_info;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(MS_PORT_CE_INFO_SESSION_NFY_INFO));

    /* extract pointer to this filter */
    p_bdl = (BDL_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    
    /* extract args */
    p_nfy_info  = (MS_PORT_CE_INFO_SESSION_NFY_INFO*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT(p_nfy_info->status == MS_PORT_CE_INFO_STATUS_OK);

    /* Open session is done */
    if (p_nfy_info->is_opened == XTRUE)
    {
	XDEBUG_TRACE1_1("MS_PORT_CE_INFO Session is open, handle = %u",p_nfy_info->handle);
	p_bdl->m_ms_port_ce_info_handle = p_nfy_info->handle;
	p_bdl->m_p_item->JobDone(MS_JOB_ID_REGISTER_FOR_CE_INFORMATION,MS_STATUS_OK);
    }
    /* Close session is done */
    else
    {
	MS_ASSERT(p_bdl->m_ms_port_ce_info_handle == p_nfy_info->handle);
	XDEBUG_TRACE1_1("MS_PORT_CE_INFO Session is close. handle = %u",
			p_bdl->m_ms_port_ce_info_handle);
	p_bdl->m_ms_port_ce_info_handle = MS_PORT_CE_INFO_HANDLE_INVALID; 
	p_bdl->m_p_item->JobUndone(MS_JOB_ID_REGISTER_FOR_CE_INFORMATION);
	p_bdl->m_is_closing_ms_port_bdl_con = XFALSE;
    }

}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::HandleCeUpdate(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCeUpdate");

    BDL_FILTER	*p_bdl;
    CE_UPDATE_INFO		*ce_update_info;
    MS_STATUS		 ms_status = MS_STATUS_OK;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(CE_UPDATE_INFO));

    /* extract pointer to this filter */
    p_bdl = (BDL_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    
    if (p_bdl->m_is_closing_ms_port_bdl_con == XTRUE)
    {
	XDEBUG_TRACE1_0("MS_PORT_CE_INFO- The connection is now closing. ignore the update");
	return;
    }
    
    /* extract args */
    ce_update_info  = (CE_UPDATE_INFO*)nfy_data.data.nfy_requested_data.p_arg;

    switch (ce_update_info->update_operation)
    {
	case MS_PORT_CE_INFO_UPDATE_CE_ADD:
	    ms_status = p_bdl->AddContentId(ce_update_info->cid,
					    ce_update_info->p_file_name);

	    if (ms_status == MS_STATUS_OK)
	    {
		if (MS_PORT_CE_INFO_NotifyCeStatus(
			p_bdl->m_ms_port_ce_info_handle,
			ce_update_info->cid, 
			MS_PORT_CE_INFO_CONTENT_STATUS_STARTING) != MS_PORT_CE_INFO_STATUS_OK) 
		{
		    MS_ASSERT_ZERO("MS_PORT_CE_INFO_NotifyCeStatus Failed");
		    p_bdl->ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
		}
	    }
	    break;
		
	case MS_PORT_CE_INFO_UPDATE_CE_REMOVE:
	    ms_status = p_bdl->RemoveContentId(ce_update_info->cid);
	    break;

	case MS_PORT_CE_INFO_UPDATE_CE_INVALID:
	case MS_PORT_CE_INFO_UPDATE_CE_LAST:
	    MS_ASSERT_ZERO("Invalid update operation");
	    ms_status = MS_STATUS_ERROR;
	    break;
    }

    if (ms_status != MS_STATUS_OK)
    {
	MS_PORT_CE_INFO_NotifyCeStatus(
	    p_bdl->m_ms_port_ce_info_handle, 
	    ce_update_info->cid,
	    MS_PORT_CE_INFO_CONTENT_STATUS_ERROR);

    }

    return;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BDL_FILTER::ParseCNP(_in_ XUCHAR *p_packet, _out_ CNP *p_cnp)
/*!<
  \Description: Parses a TS packet and extracts the CNP data from within
  \Parameters:
  \- p_packet: pointer to 188 bytes containing the packet
  \- p_cnp   : cnp struct
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseCNP");
#ifdef ENABLE_DIAG_PMON
    DIAG_DECLARE_FUNCTION("ParseCNP");
#endif

    MS_STATUS ms_status = MS_STATUS_ERROR;
    XUCHAR *p;
    XULONG offset_low;
    XULONG offset_high;

    p = p_packet;

    /* Skip TS header */
    p += 4;
    MS_XERR_AB(*p == 0x00u);  /* Pointer */
	++p;
    MS_XERR_AB(*p == 0x9Fu);  /* Table ID */
	++p;
    MS_XERR_AB(*p == 0xF0u);  /* No high byte for length */
	++p;
    MS_XERR_AB(*p == 33u);    /* Fixed Length TBD */
	++p;
    p_cnp->chunk_id = ((XUSHORT)*p << 8u) + *(p+1); /* Chunk ID */
    p += 2;

    p_cnp->version_number = (XUCHAR)((*p++) & 0x3E) > 1u; /* Version Number (we're ignoring reserved + CNI) */

    MS_XERR_AB(*p == 0x00u);  /* Section Number */
	++p;
    MS_XERR_AB(*p == 0x00u);  /* Last Section Number */
	++p;
    MS_XERR_AB(*p == 0x01u);  /* Chunk type #1 (only one defined */
	++p;

    p_cnp->session_id = ((XULONG)*p << 16u) + ((XULONG)*(p+1) << 8u) + *(p+2); /* Section ID */
    p += 3;

    MS_XERR_AB(*p == 0x00u);  /* Section Number Ext (part 1) */
	++p;
    MS_XERR_AB(*p == 0x00u);  /* Section Number Ext (part 2) */
	++p;

    /* Content ID */
    p_cnp->content_id = ((XULONG)*p << 24u) + ((XULONG)*(p+1) << 16u) + ((XULONG)*(p+2) << 8u) + *(p+3);
    p += 4;

    /* Chunk Size */
    p_cnp->chunk_size = ((XULONG)*p << 24u) + ((XULONG)*(p+1) << 16u) + ((XULONG)*(p+2) << 8u) + *(p+3);
    p += 4;

    /* Chunk Offset High */
    offset_high =((XULONG)*p << 24u) + ((XULONG)*(p+1) << 16u) + ((XULONG)*(p+2) << 8u) + *(p+3);
    p += 4;

    /* Chunk Offset Low */
    offset_low = ((XULONG)*p << 24u) + ((XULONG)*(p+1) << 16u) + ((XULONG)*(p+2) << 8u) + *(p+3);
    p += 4;

    XI64SetLong(&(p_cnp->chunk_offset), offset_high, offset_low);

    p_cnp->total_num_chunks = ((XUSHORT)*p << 8u) + *(p+1); /* Number of chunks */
    p += 2;

    p_cnp->crc32 = ((XULONG)*p << 24u) + ((XULONG)*(p+1) << 16u) + ((XULONG)*(p+2) << 8u) + *(p+3);
    p += 4;

    /* No errors in CNP */
    ms_status = MS_STATUS_OK; 
    XDEBUG_TRACE1_6("CNP arrived and parsed."
		    "(cid = %u, chunk id = %u, chunk offset =(%ld,%lu), "
			"chunk size = %u, total num chunk = %u)",
		    p_cnp->content_id,
		    p_cnp->chunk_id,
		    MSUTILS::XI64Hi(&p_cnp->chunk_offset),
		    MSUTILS::XI64Low(&p_cnp->chunk_offset),
			p_cnp->chunk_size,
		    p_cnp->total_num_chunks);

#ifdef ENABLE_DIAG_PMON
     DIAG_PMON_BDL_CNP_PROCESSED(MS_diag_segment_id, p_cnp->chunk_id,p_cnp->total_num_chunks,p_cnp->content_id,
                                    p_cnp->chunk_size,
                                    MSUTILS::XI64Hi(&p_cnp->chunk_offset),
                                    MSUTILS::XI64Low(&p_cnp->chunk_offset));
#endif
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
XBOOL BDL_FILTER::IsInterestedCID(_in_ XULONG content_id,
					 _out_ XUSHORT *p_dest_index)
/*!<
  \Description: checking if we intersted to save chunk with the received content ID 
  \Parameters:
  \- cid: chunk content ID
  \- p_dest_index - if return value is XTRUE, this variable is set to destinations list
  index with the received content_id.
  \Temporal Properties: Synchronous, Immediate
  \Returns: XTRUE if we want that CID, XFALSE otherwise
  \*---------------------------------------------------------------------------*/
{
    int i = 0;

    /* Optimization: no updates since last time searching */
    if (m_was_destinations_updated == XFALSE)
    {
	/* CID is curently recording */
	if (m_cur_content_id == content_id)
	{
	    return XTRUE;
	}
    }

    /* in next call to this function, there will be no need to search again*/
    m_was_destinations_updated = XFALSE;

    /* search for content id in the destinations list */
    for (i=0; i<MaxCEsPerTE; i++)
    {
		
	if (m_p_destinations[i].content_id == content_id)
	{
	    *p_dest_index = i;
	    return XTRUE;
	}
    }
	
    return XFALSE;

}

/*---------------------------------------------------------------------------*/
MS_STATUS BDL_FILTER::setExpectedChunkSize()
/*!<
  \Description: this function will calculate and set the expected size of the chunk, 
  it will set it in the filter instance, acording
  to the given data in the CNP that was recived .
  have to add cnp packet size, unless it is 0, since 
  chunk size as it shown in the CNP does not include CNP packet.
  \Parameters:
  
  \Temporal Properties: Synchronous, Immediate
  \Returns: status
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("setExpectedChunkSize");

    XULONG chunk_size;
    unsigned int packet_size;
    DEST_QUERY dest_query; 

    if (m_cur_cnp.chunk_size == 0)
    {
	/* Nothing to do we leave the chunk size zero */
	return MS_STATUS_OK;
    }

    packet_size = m_p_item->GetPacketSize();

    /* chunk size + CNP packet */
    chunk_size = m_cur_cnp.chunk_size + packet_size;

    dest_query.tag = E_DEST_QUERY_TAG_READ_REQUIREMENTS;
    m_p_attached_dest->QueryProp(this, &dest_query);

    /* the first chunk shall contain 1 packet less 
       than the configured chunk size. */
    if (m_cur_cnp.chunk_id ==0)
    {
	chunk_size+= packet_size;  /* first chunk has 2 cnp packets */
    }
			  
    /* all chunks should be LCM aligned, except for the last chunk */
    MS_ASSERT((chunk_size % dest_query.data.read_requirements_data.quantum_size_bytes == 0) ||
	      (m_cur_cnp.total_num_chunks == m_cur_cnp.chunk_id+1 ));

    /* we save the chunk size */
    m_cur_cnp.chunk_size = chunk_size;

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
XI64 BDL_FILTER::GetChunkOffset(_in_ XI64 cnp_offset)
/*!<
  \Description: returns chunk offset acording to cnp_offset.
  in the CNP packet,the chunk_offset field hold the cnp offset
  from the start of the recording. new chunk as starts after the 
  CNP. chunk_offset = cnp_offset + 1 packet
  \Parameters:
  \- cnp_offset: offset in bytes of the cnp packet
  \Temporal Properties: Synchronous, Immediate
  \Returns: chunk offset in bytes.
  \*---------------------------------------------------------------------------*/
{

    XI64 packet_size64;
    XI64 chunk_offset;

    if (XI64Equal(&cnp_offset,&ms_zero64))
    {
	return cnp_offset;
    }

    XI64SetLong(&packet_size64,0,m_p_item->GetPacketSize());
    /* chunk_offset = cnp_offset + 1 packet */
    XI64Add(&chunk_offset,&cnp_offset,&packet_size64);

    return chunk_offset;
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::SendDummyDataWasRead(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info,
    _in_ XBOOL processing_done)
/*!<
  \Description: Send data was read to the remux, acording to read needed request.
  When using this function, no actual data was written.
  \Parameters:
  \- p_read_needed_info:  Pointer to read needed info. 
  Valid only if processing_done = true.
  \- processing_done: if false - sending to the remux that no data has been read(0 bytes).
  this packets must be included in the next read needed.
  if true - sending to the remux that all bytes read (LCM aligned)
  \Temporal Properties: Synchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendDummyDataWasRead");

    XULONG bytes_written;
    SRC_PUSH_DATA_WAS_READ_INFO   data_was_read_info;


    if (processing_done == XFALSE)
    {
	bytes_written = 0;
    }
    else
    {
	if (p_read_needed_info == NULL)
	{
	    XDEBUG_TRACE1_1("this 0x%x, p_read_needed_info == NULL, doing nothing",
			    this);
	    
	    return;
	}

	bytes_written = p_read_needed_info->header.packet_bytes_data;
    }

    XDEBUG_TRACE2_1("Sending DummyDataWasRead: bytes_written = %u",
		    bytes_written);

    data_was_read_info.bytes_read = bytes_written;
    data_was_read_info.processing_done = XTRUE;
		
    /* DWR sending */
    m_p_attached_src->DataWasRead(this,
				  MS_STATUS_OK,
				  &data_was_read_info);
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::SendReadNeeded(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
/*!<				*!<
  \Description: send read needed to disk dest, acording to the received params.
  \Parameters:
  \- p_read_needed_info:  Pointer to read needed info
  \Temporal Properties: Synchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    SRC_PUSH_DATA_WAS_READ_INFO	 info;
    FSM_EVENT event;

    DEST_PUSH_READ_NEEDED_INFO read_needed_info_last_chunk;


    if (p_read_needed_info != NULL && p_read_needed_info->header.packet_bytes_data > 0)
    {
	/* last chunk. this chunk size can be not aligned to LCM,
	   so need to indicate disk dest that this is the last write
	   and it should be padded to be LCM aligned */
	if (m_cur_cnp.chunk_size == 0)
	{
	    memcpy(&read_needed_info_last_chunk,p_read_needed_info,sizeof(*p_read_needed_info));
	    read_needed_info_last_chunk.header.is_end_of_file = XTRUE;
		
	    /* pass data forward to Disk Dest */
	    m_p_attached_dest->ReadNeeded(this,
					  &read_needed_info_last_chunk);
	    
	}
	else
	{
	    /* pass data forward to Disk Dest */
	    m_p_attached_dest->ReadNeeded(this,
					  p_read_needed_info);
	}
    }

    /*No bytes to read. 
      In that case we don't pass it to disk dest, but we simulate data was read
      event, in order to progress in Fsm */
    else
    {
	event.tag = E_FSM_EVENT_DATA_WAS_READ;
	event.ms_status = MS_STATUS_OK;
	info.bytes_read = 0; 
	info.processing_done = XTRUE;
	if (p_read_needed_info != NULL)
	{
	    event.data.p_data_was_read_info = &info;
	}
	else
	{
	    event.data.p_data_was_read_info = NULL;
	}
	Fsm(&event); 
    }
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::StoreLastPacket(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: store last packet of the read needed. it is a potential CNP.
  \Parameters:
  \- p_info:  Pointer to read needed info
  \Temporal Properties: Synchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{

    XI64 packet_size64;
    XI64 bytes_arrived64;
    XULONG last_packet_offset;
    XULONG	packet_size = m_p_item->GetPacketSize();
    /* storing last packet number 
       last packet = first packet + (bytes arrived/packet size) -1 */

    XI64SetLong(&packet_size64,0,packet_size);
    XI64SetLong(&bytes_arrived64,0,p_info->header.packet_bytes_data);
	
    XI64Div(&(m_last_packet_arrived),&bytes_arrived64,&packet_size64);

    XI64Add(&(m_last_packet_arrived),
	    &(m_last_packet_arrived),
	    &p_info->header.first_packet_number);

    XI64Sub(&(m_last_packet_arrived),
	    &(m_last_packet_arrived),
	    &ms_one64);

    /* store last packet payload */
    last_packet_offset = (p_info->header.garbage_bytes_before) + 
	(p_info->header.packet_bytes_data);

    if (last_packet_offset > p_info->header.num_bytes)
    {
	/* take from aux */
	last_packet_offset = last_packet_offset - p_info->header.num_bytes;
	memcpy(m_last_packet_payload,
	       p_info->header.p_src_aux + (last_packet_offset - packet_size), 
	       CNP_SIZE);
    }
    else
    {
	memcpy(m_last_packet_payload,
	       p_info->header.p_src + (last_packet_offset - packet_size),
	       CNP_SIZE);
    }
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::HandleCNP(_in_ const DEST_PUSH_READ_NEEDED_INFO  *p_read_needed_info)
/*!<
  \Description: Handle cnp packet.
  \Parameters:
  \Temporal Properties: Synchronous, Immediate
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCNP");

    XULONG chunk_size;
    XULONG cur_chunk_bytes;
    CHUNKSTAT_CHUNK_STATE chunk_stat;
    SRC_CMD src_cmd;
    XI64 tempOffset;
    XI64 packetSize;

    /* new CID - DiskDest open new file */
    if (m_cur_content_id != m_cur_cnp.content_id)
    {	
		if (m_cur_content_id == INVALID_CONTENT_ID)
		{
			if (m_cur_cnp.chunk_size != 0)
			{
				XDEBUG_TRACE1_1("New CE, open files (cid = %u )", m_cur_cnp.content_id);
				OpenChunkStat();
			}
			else /* first CNP arrived is the last CNP, no need to open files */
			{
				SendDummyDataWasRead(p_read_needed_info,XTRUE);
				SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);
			}
		}
		else
		{
			/* previous recording file is still open,
			it can happen if we missed the last CNP of the previous CID.
			closing the file, and ignoring CNP */
			XDEBUG_TRACE1_2("New CE, previous recording file is still open (oldCid=%u, newCid=%u)",
				    m_cur_content_id,
					m_cur_cnp.content_id);
			/* notify remux that data can be discarded */
			SendDummyDataWasRead(p_read_needed_info,XTRUE);	
			CloseRecordingFiles();
		}
    }
    else /* same CID */
    {
		chunk_size = m_prev_cnp.chunk_size;
		if(p_read_needed_info!= NULL)
		{
			cur_chunk_bytes = m_bytes_written_for_cur_chunk +
			p_read_needed_info->header.packet_bytes_data;
		}
		else
		{
			cur_chunk_bytes = m_bytes_written_for_cur_chunk;
		}

		CHUNKSTAT_GetChunkStatus(m_chunk_stat_handle,
						 m_prev_cnp.chunk_id,
						 &chunk_stat);

		/*updating the actual chunk size only if we didnt record it yet,and if the chunk id is continues. 
		  if it is not case it means that we missed a CNP and there for we don't know the actual chunk size */
		if (m_cur_cnp.chunk_id == (m_prev_cnp.chunk_id + 1) && chunk_stat== E_CHUNKSTAT_STATE_NOT_RECORDED)
		{
			/* Sets the actual chunk size in bytes*/
			if ((CHUNKSTAT_SetActualChunkSize(m_chunk_stat_handle,m_prev_cnp.chunk_id, cur_chunk_bytes)) != CHUNKSTAT_STATUS_OK)
			{
				XDEBUG_ERR1_0("Failed setting the Actual chunk size in the chunk stat");
			}			
		}

		/* Updating the expected chunk size to all the chunks except the last chunk
		   where the chunk size is zero*/
		if (m_cur_cnp.chunk_size != 0)
		{
			/* Setst he expected chunk size in bytes*/
			if ((CHUNKSTAT_SetExpectedChunkSize(m_chunk_stat_handle, m_cur_cnp.chunk_id, m_cur_cnp.chunk_size)) != CHUNKSTAT_STATUS_OK)
			{
				XDEBUG_ERR1_0("Failed setting the Expected chunk size in the chunk stat");
			}


			/* Calculates the offset of the Chunk in packets*/
			XI64SetLong(&packetSize, (XULONG)0, (XULONG)m_p_item->GetPacketSize());
			XI64Div(&tempOffset, &(m_cur_cnp.chunk_offset), &packetSize);

			/*Sets the ofset in chunk stat*/
			if ((CHUNKSTAT_SetExpectedOffset(m_chunk_stat_handle, m_cur_cnp.chunk_id, MSUTILS::XI64Low(&tempOffset))) != CHUNKSTAT_STATUS_OK)
			{
				XDEBUG_ERR1_0("Failed setting the Expected chunk size in the chunk stat");
			}
				
		}

		/* a. full chunk - make sure that the total bytes writen are enough for the wanted chunk
		   b. chunk contigious  - make sure that we didn't skip any CNP packets and think we are in the same chunk*/
		if ((cur_chunk_bytes == chunk_size ) &&
			(m_cur_cnp.chunk_id == (m_prev_cnp.chunk_id + 1)))
		{
			XDEBUG_TRACE1_1("Chunk No %d is complete",m_prev_cnp.chunk_id);

			SetFsmState(E_BDL_FSM_STATE_WAITING_EOC_DISK_DEST_WRITE);
				
			SendReadNeeded(p_read_needed_info);
		}		
		else /* not full chunk OR not contigious */
		{
			/* for debug purposes - print chunk status */
			if (chunk_stat == E_CHUNKSTAT_STATE_NOT_RECORDED)
			{
				if (m_cur_cnp.chunk_id != (m_prev_cnp.chunk_id + 1))
				{
					XDEBUG_WARN1_2("Chunks Lost: Chunk No %d is not contiguous to the previous chunk %d",
						   m_cur_cnp.chunk_id,
						   m_prev_cnp.chunk_id);
				}
				MS_MIL_DBG_3("Chunk No %d is not full!!! (cur_chunk_bytes = %d, chunk_size =%d)",
						   m_prev_cnp.chunk_id,
						   cur_chunk_bytes,
						   chunk_size);
			}

							
			m_bytes_written_for_cur_chunk = 0;
			/* notify remux that data can be discarded */
			SendDummyDataWasRead(p_read_needed_info,XTRUE);	

			/* EOC - just close file */
			if ((m_cur_cnp.chunk_size) == 0)
			{
				XDEBUG_TRACE1_1("End of CE (cid=%u)",m_cur_content_id);
				CloseRecordingFiles();
			}					
			/* want next chunk */
			else if (IsNextChunkWanted() == XTRUE)
			{
				SendSeekCommand(GetChunkOffset(m_cur_cnp.chunk_offset));

				/* current chunk is not fully recorded or not contiguos, but 
				   next chunk should be recorded, therefore need to check 
				   recording alignment */
				if(IsCnpPacketAligned())
				{
					SetFsmState(E_BDL_FSM_STATE_WAITING_READ_NEEDED);
				}
				else
				{
					/* not aligned, remux reset is needed */
					SetFsmState(E_BDL_FSM_STATE_WAITING_REMUX_RESET);
					m_is_remux_reset_called = XTRUE;
					src_cmd.tag = E_SRC_CMD_REMUX_RESET;
					XDEBUG_TRACE1_0("Buffer is not aligned. About to send REMUX_RESET");
					m_p_attached_src->Command(this,
								  &src_cmd);
				}
			}
			/* !want next chunk */
			else
			{
				XDEBUG_TRACE1_1("Chunk No %d was already completed. "
						"there is no need to record",
						m_cur_cnp.chunk_id);
				SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);
			}
		}
    }
				
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::SendSeekCommand(_in_ XI64 write_offset)
    /*!<
      \Description: sending disk dest seek command, acording to the given offset.
      \Parameters:
      \- write_offset: seek offset 
      \Temporal Properties: Synchronous, Immediate
      \Returns: None
      \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendSeekCommand");
	
    DEST_CMD  command;
    DEST_CMD_SEEK_WRITE_DATA seekData;

    seekData.origin = MS_SEEK_MODE_SET;
    seekData.write_offset = write_offset;

    command.tag = E_DEST_CMD_SEEK_WRITE_TAG;
    command.data.seek_write_data = seekData;

    XDEBUG_TRACE1_2("Seek to offset: (%ld, %lu)",
		    MSUTILS::XI64Hi(&seekData.write_offset),
		    MSUTILS::XI64Low(&seekData.write_offset));
	          
    m_p_attached_dest->Command(this,
			       &command);
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::ReportErrorAndGoToErrorState(
    _in_ MS_STATUS        error_stat)
/*!<
  \Description: Call ITEM_FatalError and goto error state (unless in end state)
  \Parameters: 
  \- error_stat: error status to report to item.
  \Temporal Properties: Synchronous, Short                     
  \Returns: None
  \*---------------------------------------------------------------------------*/ 
{
    XDEBUG_DEFINE_FUNC_INFO("ReportErrorAndGoToErrorState");

    MS_PORT_CE_INFO_STATUS ce_info_status;

    SetFsmState(E_BDL_FSM_STATE_ERROR);
    
    if(m_ms_port_ce_info_handle!= MS_PORT_CE_INFO_HANDLE_INVALID)
    {
	/* sending notificcation that an error accured */
	ce_info_status = MS_PORT_CE_INFO_NotifyCeStatus(
	    m_ms_port_ce_info_handle, 
	    m_cur_content_id,
	    MS_PORT_CE_INFO_CONTENT_STATUS_ERROR);

	MS_ASSERT(ce_info_status == MS_PORT_CE_INFO_STATUS_OK);
    }

    if (m_is_doing_resume_job == XTRUE)
    {
	m_p_item->JobDone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING,MS_STATUS_ERROR);
	m_is_doing_resume_job = XFALSE;
    }
    if (m_is_closing_bdl_files_job== XTRUE)
    {
	m_p_item->JobUndone(MS_JOB_ID_OPEN_BDL_FILES_IF_RESUMING);
	m_is_closing_bdl_files_job= XFALSE;
    }
    
    m_p_item->FatalError(error_stat); 
}

/*---------------------------------------------------------------------------*/
XBOOL BDL_FILTER::IsNextChunkWanted()
/*!<
  \Description: checking whether the next chunk need to be recorded.
  \Parameters: 
  \Temporal Properties: Synchronous, Short                     
  \Returns: XTRUE - if next chunk needs to be recorded
  XFALSE - otherwise
  \*---------------------------------------------------------------------------*/ 
{
    XDEBUG_DEFINE_FUNC_INFO("IsNextChunkWanted");

    CHUNKSTAT_STATUS chunkstat_status;
    CHUNKSTAT_CHUNK_STATE chunk_stat;
    uint32_t time_start;

    time_start = MS_PORT_GetTimeInMilli();
    chunkstat_status = CHUNKSTAT_GetChunkStatus(m_chunk_stat_handle,m_cur_cnp.chunk_id,&chunk_stat);

    /* verify that Efficiency of current implementation of
       CHUNKSTAT_GetChunkStatus remains the same */
    MS_ASSERT(MSUTILS::CalcualateTimeDiff(time_start,MS_PORT_GetTimeInMilli())<40);

    if ((chunkstat_status != CHUNKSTAT_STATUS_OK) ||
	(chunk_stat <= E_CHUNKSTAT_STATE_UNDEFINED) ||
	(chunk_stat >= E_CHUNKSTAT_STATE_LAST))
    {
	MS_ASSERT_ZERO("chunk state is not defined");
	ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
    }

    /* want next chunk */
    if(chunk_stat == E_CHUNKSTAT_STATE_NOT_RECORDED)
    {
	return XTRUE;
    }
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
XBOOL BDL_FILTER::IsCnpPacketAligned()
/*!<
  \Description: checking whether the CNP packet is aligned to LCM.
  \Parameters: 
  \Temporal Properties: Synchronous, Short                     
  \Returns: XTRUE - if aligned
  XFALSE - otherwise
  \*---------------------------------------------------------------------------*/ 
{
	 DEST_QUERY	dest_query;
	 XI64 cnp_bytes;
	 XI64 lcm_64;
	 XI64 cnp_size_64;
	 XI64 temp1_64;
	 XI64 temp2_64;

	/* query for LCM size */
    dest_query.tag = E_DEST_QUERY_TAG_READ_REQUIREMENTS;
    m_p_attached_dest->QueryProp(this, &dest_query);
    XI64SetLong(&lcm_64,0,dest_query.data.read_requirements_data.quantum_size_bytes);

	
    XI64SetLong(&cnp_size_64, (XULONG)0,CNP_SIZE);
    XI64Mul(&cnp_bytes,&m_cur_cnp.packet_number,&cnp_size_64);
    XI64Div(&temp1_64,&cnp_bytes,&lcm_64);
    XI64Mul(&temp2_64,&temp1_64,&lcm_64);
    
    if (XI64Equal(&temp2_64,&cnp_bytes))
    {
	return XTRUE;
    }
    return XFALSE;

}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::lookForCnp(_in_ const DEST_PUSH_READ_NEEDED_INFO     *p_read_needed_info)
/*!<
  \Description:
  \Parameters: 
  \Temporal Properties: Synchronous, Short                     
  \*---------------------------------------------------------------------------*/ 
{
    XDEBUG_DEFINE_FUNC_INFO("lookForCnp");
    
    XBOOL interested = XFALSE;
    
    /* B=C - BDL filter contains CNP packet number reported by the RASP */
    if (XI64Equal(&(m_last_packet_arrived),&(m_cur_cnp_packet_num)))
	{
	    if (m_hit_me_reg_handle != 0)
	    {
		EVENTMGR::UnregisterEventNfyFunc(m_hit_me_reg_handle);
		/* mark we are unregistered */
		m_hit_me_reg_handle = 0;
	    }
	    
	    /* moving cur cnp to be prev */
	    memcpy(&m_prev_cnp,&m_cur_cnp,sizeof(m_cur_cnp));
	    
	    XDEBUG_TRACE1_3("Cnp arrived. packet number = (%ld,%lu), xcon = %d",
			    MSUTILS::XI64Hi(&m_last_packet_arrived),
			    MSUTILS::XI64Low(&m_last_packet_arrived),
			    m_p_item->GetXconnection());
	    
	    XI64Set(&m_cur_cnp.packet_number,&m_last_packet_arrived);
	    
	    if (ParseCNP(m_last_packet_payload,&m_cur_cnp) != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Cnp parsing failed"); 
		ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
		return;
	    }
	    
	    /* 	Sets the experted size of the chunk 
	       this will only do the calculations of the chunk size
	       we notify ChunkStat later only if we want the chunk.
	    */
	    setExpectedChunkSize();
	    
	    interested = IsInterestedCID(m_cur_cnp.content_id,
					 &m_cur_dest_index);
	    
	    /* want this content */
	    if (interested == XTRUE)
	    {
		/* fsm state changes are handled in this function */
		HandleCNP(p_read_needed_info);
	    }
	    else
	    {
		/* B=C but no need to record that content ID,
		   ignore (DWR) and move to not recording state */
		XDEBUG_TRACE1_1("No need to record CID %u",
				m_cur_cnp.content_id);
		
		SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);
		/* DWR - no need to save on disk. wait till cnp arrived */
		SendDummyDataWasRead(p_read_needed_info,XTRUE);	
		/* If me missed CNP, need to reset the counter */
		m_bytes_written_for_cur_chunk = 0; 
	    }
	    
	}
    
    /*  B>C - BDL filter no longer contains the CNP packet (missed CNP) */
    else if (XI64GR(&m_last_packet_arrived,&m_cur_cnp_packet_num))
    {
	XDEBUG_WARN1_6("Remux no longer contains CNP."
		       "cur CNP packet (rasp) = (%ld, %lu), Last packet = (%ld, %lu) "
		       "bytes written for chunk %d = %u",
		       MSUTILS::XI64Hi(&m_cur_cnp_packet_num),
		       MSUTILS::XI64Low(&m_cur_cnp_packet_num),
		       MSUTILS::XI64Hi(&m_last_packet_arrived),
		       MSUTILS::XI64Low(&m_last_packet_arrived),
		       m_cur_cnp.chunk_id,
		       m_bytes_written_for_cur_chunk);
	
	SetFsmState(E_BDL_FSM_STATE_NOT_RECORDING);
	/* DWR - no need to save on disk. wait till cnp arrived */
	SendDummyDataWasRead(p_read_needed_info,XTRUE);	
	/* If me missed CNP, need to reset the counter */
	m_bytes_written_for_cur_chunk = 0; 
    }
    
    /* B<C - BDL filter does not (yet) contain the CNP packet, asking for HitMe */
    else
    {
	MS_ASSERT(XI64GR(&m_cur_cnp_packet_num,&m_last_packet_arrived));
	XDEBUG_TRACE2_0("Registering the hit me function");
	
	/* DWR - but not processed (send again) */
	SendDummyDataWasRead(p_read_needed_info,XFALSE); 
	/* register in order to send hit me command only if we are not already registered  */
	if (m_hit_me_reg_handle == 0)
	{
	    /* hit me will be send with some delay, in order to prevent busy waiting */
	    EVENTMGR::RegisterEventNfyFunc(
		sendHitMe,/* cb function */
		-1, /*no fd*/
		0,/*no events*/
		10, /* timeout in msec */
		(void *)this, /* user data */
		&m_hit_me_reg_handle);
	}
    }
}
/*---------------------------------------------------------------------------*/
void BDL_FILTER::CloseRecordingFiles()
/*!<
  \Description: closing current recording file.
  \Parameters: 
  \Temporal Properties: Synchronous, Short                     
  \Returns: None
  \*---------------------------------------------------------------------------*/ 
{
    XDEBUG_DEFINE_FUNC_INFO("CloseRecordingFiles");

    DEST_CMD dest_cmd;

    SetFsmState(E_BDL_FSM_STATE_WAITING_FILE_CLOSED);
    XDEBUG_TRACE1_0("About to close recording file");

    /* close file */
    dest_cmd.tag = E_DEST_CMD_UPDATE_FILE_TAG;
    dest_cmd.data.update_file_data.p_file_name = NULL;
	dest_cmd.data.update_file_data.open_file = XFALSE;

    m_p_attached_dest->Command(this,
			       &dest_cmd);
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::OpenChunkStat()
/*!<
  \Description: Open chunk state.
  \Parameters: 
  \Temporal Properties: Synchronous, Short                     
  \Returns: None
  \*---------------------------------------------------------------------------*/ 
{
    XDEBUG_DEFINE_FUNC_INFO("OpenChunkStat");

    MS_STATUS ms_status;

    SetFsmState(E_BDL_FSM_STATE_WAITING_CHUNK_STAT_OPEN);

    m_bytes_written_for_cur_chunk = 0;

    if ((m_cur_dest_index >= MaxCEsPerTE) ||
	(m_p_destinations[m_cur_dest_index].content_id == INVALID_CONTENT_ID))
    {
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
	
    /* getting recording directory name */
    ms_status = MSUTILS::GetDirName(
	m_p_destinations[m_cur_dest_index].file_name,
	m_record_directory);

    MS_XERR_AB(ms_status == MS_STATUS_OK);
			
    /* opening chunk stat */
    MDI_SERVER_OpenChunkStat(ChunkStatOpenCbFunction,
			     (void*)this,
			     m_record_directory);

    m_cur_content_id = m_cur_cnp.content_id;

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
    }
					
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::ChunkStatOpenCbFunction(
    _in_   void 		   *p_user_data,
    _in_   const MDI_SERVER_INFO   *p_info)
    /*!<
      \Description: this function is called by MDI SERVER, when chunk stat is open
      \Parameters:
      \- p_user_data: Pointer to this filter
      \- p_info:  Pointer to the attached data sent with the event
      \Temporal Properties: Synchronous, Immediate
      \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ChunkStatOpenCbFunction");

    BDL_FILTER *p_bdl = (BDL_FILTER *)p_user_data;
    FSM_EVENT event;
    unsigned int packet_size;
    CHUNKSTAT_STATUS chunkstat_status = CHUNKSTAT_STATUS_OK;
    XI64 tempOffset;
    XI64 packetSize;

    
    MS_XERR_AB(p_info->u.get_chunkstat_data.chunkstat_status == CHUNKSTAT_STATUS_OK);
    
    p_bdl->m_chunk_stat_handle = p_info->u.get_chunkstat_data.chunkstat_handle;

    chunkstat_status = CHUNKSTAT_SetNumChunks(p_bdl->m_chunk_stat_handle,
					      p_bdl->m_cur_cnp.total_num_chunks);
    MS_XERR_AB (chunkstat_status == CHUNKSTAT_STATUS_OK);
		
    packet_size = p_bdl->m_p_item->GetPacketSize();

    /* TBD: for phase 1 - the first chunk is 1 packet less
       than other chunks (contains 2 CNP's) */
    chunkstat_status = CHUNKSTAT_SetExpectedChunkSize(p_bdl->m_chunk_stat_handle, 
						      p_bdl->m_cur_cnp.chunk_id,
						      p_bdl->m_cur_cnp.chunk_size);
														
    MS_XERR_AB (chunkstat_status == CHUNKSTAT_STATUS_OK);

    /* Calculates the offset of the Chunk in packets*/
    XI64SetLong(&packetSize, (XULONG)0, (XULONG)p_bdl->m_p_item->GetPacketSize());
    XI64Div(&tempOffset, &(p_bdl->m_cur_cnp.chunk_offset), &packetSize);

    /*Sets the ofset in chunk stat*/
    chunkstat_status = CHUNKSTAT_SetExpectedOffset(p_bdl->m_chunk_stat_handle, 
						   p_bdl->m_cur_cnp.chunk_id, 
						   MSUTILS::XI64Low(&tempOffset));

    MS_XERR_AB (chunkstat_status == CHUNKSTAT_STATUS_OK);

    event.tag = E_FSM_EVENT_CHUNK_STAT_OPEN;
    p_bdl->Fsm(&event); 
	
XDEBUG_EXIT_POINT:
    if (chunkstat_status != CHUNKSTAT_STATUS_OK)
    {
	p_bdl->ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void BDL_FILTER::ChunkStatCloseCbFunction(
    _in_   void 		   *p_user_data,
    _in_   const MDI_SERVER_INFO   *p_info)
    /*!<
      \Description: this function is called by MDI SERVER, when chunk stat is closed
      \Parameters:
      \- p_user_data: Pointer to this filter
      \- p_info: info about close chunk status
      \Temporal Properties: Synchronous, Immediate
      \*---------------------------------------------------------------------------*/
{

    BDL_FILTER *p_bdl = (BDL_FILTER *)p_user_data;
    FSM_EVENT event;

    p_bdl->m_chunk_stat_handle = CHUNKSTAT_NULL_HANDLE;

    if (p_info->u.get_chunkstat_data.chunkstat_status == CHUNKSTAT_STATUS_OK)
    {
	event.tag = E_FSM_EVENT_CHUNK_STAT_CLOSE;
	p_bdl->Fsm(&event); 
    }
    else
    {
	p_bdl->ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
    } 
}

/*---------------------------------------------------------------------------*/
MS_STATUS BDL_FILTER::RemoveContentId(_in_ XULONG content_id)
/*!<
  \Description: Remove the recieven CID from CID recording list, such that
  this CID will not be recorded for current TE.
  If the CID is currently recording, the recording will be stoped
  only at the end of currrent chunk.

  \Parameters: 
  \-content_id : Content ID
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 

  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveContentId");
    int i = 0;
    FSM_EVENT event;
    MS_PORT_CE_INFO_STATUS ce_info_status;
    MS_STATUS status = MS_STATUS_OK;
    XBOOL cidFound = XFALSE;
    
    m_was_destinations_updated = XTRUE;
    XDEBUG_TRACE1_1("removing content ID %lu",content_id);
    
    for (i=0; i<MaxCEsPerTE; i++)
    {
	if (m_p_destinations[i].content_id == content_id)
	{
	    XDEBUG_TRACE2_2("ContentID %lu found at position %d",content_id,i);
			
	    m_p_destinations[i].file_name[0] = '\0';
	    m_p_destinations[i].content_id = INVALID_CONTENT_ID;
	    XDEBUG_TRACE1_1("content ID %lu removed and stopped. notify to client",content_id);
	    /* notify MS_PORT_CE_INFO that content has been removed */
	    ce_info_status = MS_PORT_CE_INFO_NotifyCeStatus(
		m_ms_port_ce_info_handle, 
		content_id,
		MS_PORT_CE_INFO_CONTENT_STATUS_STOPPED);

	    if (ce_info_status != MS_PORT_CE_INFO_STATUS_OK)
	    {
		MS_ASSERT_ZERO("MS_PORT_CE_INFO_NotifyCeStatus Failed");
		status = MS_STATUS_ERROR;
		ReportErrorAndGoToErrorState(MS_STATUS_ERROR);
	    }

	    /* recording of this cid is on, close recording files */
	    else
	    {
		if (m_cur_content_id == content_id)
		{
		    XDEBUG_TRACE1_0("ContentID is currently recording.closing recording files");
		    m_close_recording_files = XTRUE;
		    event.tag = E_FSM_EVENT_CLOSE_RECORDING_FILES;
		    Fsm(&event);
		}
	    }
	    cidFound = XTRUE;
	}
    }

    if(cidFound == XFALSE)
    {
	status = MS_STATUS_ERROR;
	XDEBUG_WARN1_1("Content ID %lu Not found!", content_id);
    }

    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BDL_FILTER::AddContentId(
    _in_ XULONG content_id,
    _in_ char * p_file_name)
/*!<
  \Description: 

  \Parameters: Add the recieven CID to CID recording list, such that
  this CID will  be recorded for current TE.

  \-content_id : content ID
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 

  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddContentId");
    int i = 0;

    m_was_destinations_updated = XTRUE;
    MS_MIL_DBG_2("adding content ID %lu, file name = %s",content_id,p_file_name);

    for (i=0; i<MaxCEsPerTE; i++)
    {
	/* updtae content ID is not allowed */
	if (m_p_destinations[i].content_id == content_id)
	{
	    XDEBUG_ASSERT_ZERO("Content ID already exists");
	    return MS_STATUS_ERROR;
	}
    }
    if (i>=MaxCEsPerTE) /* Wasn't found */
    {
	for (i=0;i<MaxCEsPerTE;i++)
	{
	    if (m_p_destinations[i].content_id == INVALID_CONTENT_ID)
	    {
		XDEBUG_TRACE2_1("Free space for a content ID found at position %d",
				i);
		break;
	    }
	}
    }
    if (i>=MaxCEsPerTE)
    {
	/* No place found */
	XDEBUG_ASSERT_ZERO("No content ID mapping available!");
	return MS_STATUS_ERROR;
    }
    m_p_destinations[i].content_id = content_id;
    snprintf(m_p_destinations[i].file_name, 
	     sizeof(m_p_destinations[i].file_name),
	     "%s",
	     p_file_name);

    return MS_STATUS_OK;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *BDL_FILTER::BdlFsmEventToString(
    _in_ FSM_EVENT_TAG fsm_event_tag)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BdlFsmEventToString");

    switch (fsm_event_tag)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
	case E_FSM_EVENT_CNP_ARRIVED:
	    return "E_FSM_EVENT_CNP_ARRIVED";
	case E_FSM_EVENT_READ_NEEDED:
	    return "E_FSM_EVENT_READ_NEEDED";
	case E_FSM_EVENT_FILE_READY:
	    return "E_FSM_EVENT_FILE_READY";
	case E_FSM_EVENT_CHUNK_STAT_OPEN:
	    return "E_FSM_EVENT_CHUNK_STAT_OPEN";
	case E_FSM_EVENT_CHUNK_STAT_CLOSE:
	    return "E_FSM_EVENT_CHUNK_STAT_CLOSE";
	case E_FSM_EVENT_DATA_WAS_READ:
	    return "E_FSM_EVENT_DATA_WAS_READ";
	case E_FSM_EVENT_REMUX_RESET:
	    return "E_FSM_EVENT_REMUX_RESET";
	case E_FSM_EVENT_CLOSE_RECORDING_FILES:
	    return "E_FSM_EVENT_CLOSE_RECORDING_FILES";
	case E_FSM_EVENT_LAST:
	    return "E_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid FSM_EVENT to print");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *BDL_FILTER::BdlFsmStateToString(
    _in_ BDL_FSM_STATE bdl_fsm_state)
/*!<
  \Description: translate state enum value to its name string
  \Parameters:
  \- fsm_state
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("bDLFsmStateToString");

    switch (bdl_fsm_state)
    {
	case E_BDL_FSM_STATE_INVALID:
	    return "E_BDL_FSM_STATE_INVALID";
	case E_BDL_FSM_STATE_NOT_RECORDING:
	    return "E_BDL_FSM_STATE_NOT_RECORDING";
	case E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP:
	    return "E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP";
	case E_BDL_FSM_STATE_WAITING_FILE_READY:
	    return "E_FSM_STATE_WAITING_FILE_READY";
	case E_BDL_FSM_STATE_WAITING_CHUNK_STAT_OPEN:
	    return "E_BDL_FSM_STATE_WAITING_CHUNK_STAT_OPEN";
	case E_BDL_FSM_STATE_WAITING_REMUX_RESET:
	    return "E_BDL_FSM_STATE_WAITING_REMUX_RESET";
	case E_BDL_FSM_STATE_WAITING_READ_NEEDED:
	    return "E_BDL_FSM_STATE_WAITING_READ_NEEDED";
	case E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE:
	    return "E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE";
	case E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE_PENDING_CNP:
	    return "E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE_PENDING_CNP";
	case E_BDL_FSM_STATE_WAITING_EOC_DISK_DEST_WRITE:
	    return "E_BDL_FSM_STATE_WAITING_EOC_DISK_DEST_WRITE";
	case E_BDL_FSM_STATE_WAITING_FILE_CLOSED:
	    return "E_BDL_FSM_STATE_WAITING_FILE_CLOSED";
	case E_BDL_FSM_STATE_WAITING_CHUNK_STAT_CLOSED:
	    return "E_BDL_FSM_STATE_WAITING_CHUNK_STAT_CLOSED";
	case E_BDL_FSM_STATE_ERROR:
	    return "E_BDL_FSM_STATE_ERROR";
	case E_BDL_FSM_STATE_LAST:
	    return "E_BDL_FSM_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid BDL_FSM_STATE to print");
    return "Illegal BDL_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

