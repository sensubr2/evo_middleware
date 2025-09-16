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

/*****************************************************************************\
\Include files
\*****************************************************************************/

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "mdi_server.h"
#include "ms_types.h"
}

#include "filter.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#include "soft_rasp.hpp"
#include "item.hpp"
#include "ms_common.hpp"
#include "ms_utils.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************\
\Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SOFT_RASP_FILE_ID, "SOFT_RASP");

/*****************************************************************************\
\Variables
\*****************************************************************************/


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/


/*===========================================================================*/
MS_STATUS SOFT_RASP_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SOFT_RASP_Init");

    XDEBUG_TRACE1_0("");

    /* job handler to open metadata session for transcode to disk */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_METADATA_FOR_TRANSCODE_TO_DISK,
				   E_MS_FILTER_TYPE_SOFT_RASP,
				   HandleOpenMetadata4TranscodeToDiskJob);

    return LoadConfiguration();
}

/*===========================================================================*/
void SOFT_RASP_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS SOFT_RASP_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
SOFT_RASP_FILTER::SOFT_RASP_FILTER(_in_ ITEM              	*p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SOFT_RASP_Construct");

    XDEBUG_TRACE1_1("IN this= %p\n", this);

    m_type = E_MS_FILTER_TYPE_SOFT_RASP;
             
    /* save pointer to item */
    m_p_item = p_item;
     
    m_fsm_state =  E_SOFT_RASP_FSM_STATE_IDLE; 

    XI64Set(&m_packets_counter, &ms_zero64);
    XI64Set(&m_anchor_pts, &ms_invalid_pts);
    memset(&m_read_needed_info, 0, sizeof(m_read_needed_info));
    memset(m_recording_dir, 0, sizeof(m_recording_dir));

}

  /*===========================================================================*/
SOFT_RASP_FILTER::~SOFT_RASP_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("SOFT_RASP_Destruct");

    XDEBUG_TRACE3_1("this= %p\n", this);

    return;
}


/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::AttachFilter(_in_ ITEM        *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void                *p_other)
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
void SOFT_RASP_FILTER::DetachFilter(_in_ ITEM                *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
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


/*---------------------------------------------------------------------------*/
MS_FILTER *SOFT_RASP_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *SOFT_RASP_FILTER::GetDest   (ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); 

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item); 
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::Command(_in_ CMD       *p_cmd)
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
void SOFT_RASP_FILTER::AttachDest(_in_ ITEM         *p_item,
				   _in_ MS_DEST_PUSH *p_attached_dest)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushAttachDest");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x, "
		    "p_attached_dest= 0x%x\n", this, p_item,
		    p_attached_dest);

    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::DetachDest(_in_ ITEM          *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_2("IN m_p_attached_dest = 0x%x, p_item = 0x%x\n", m_p_attached_dest,
		    p_item);

    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *SOFT_RASP_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
				_in_ const SRC_CMD  *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);


    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) && 
	      (p_command->tag <= E_SRC_CMD_LAST_TAG));
    
    /* all commands are passed on to source */
    m_p_attached_src->Command(this, p_command);


    return;
}


/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
				  _in_ SRC_PUSH_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
            /* passing on to source */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;


	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
        /* Invalid query */
	    MS_ASSERT_ZERO("Invalid query in soft rasp");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				     _in_ XULONG       num_bytes)
{
    /* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;
}

/*---------------------------------------------------------------------------*/

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::AttachSource(_in_ ITEM           *p_item,
				     _in_ MS_SRC_PUSH    *p_attached_src)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x,"
		    " p_attached_src= 0x%x\n", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::DetachSource(_in_ ITEM            *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *SOFT_RASP_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::Command(_in_  MS_SRC_PUSH      *p_caller,
                                         _in_  const DEST_CMD   *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");
        
    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    /* forward command */
    m_p_attached_dest->Command(this, p_command);
}


/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::QueryProp(_in_ MS_SRC_PUSH    *p_caller,
			       _in_ DEST_QUERY     *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("QueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

     /* pass on to destination */
    m_p_attached_dest->QueryProp(this, p_query);
    return;
}

void SOFT_RASP_FILTER::HandleOpenMetadata4TranscodeToDiskJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_METADATA_FOR_TRANSCODE_TO_DISK job.
  \Parameters:
  \- operation: the type of the operation (do/undo).
  \- p_user_data : Pointer to the item
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenMetadata4TranscodeToDiskJob");
    SOFT_RASP_FILTER *p_soft_rasp = (SOFT_RASP_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_METADATA_FOR_TRANSCODE_TO_DISK);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_soft_rasp->DoOpenMetadata4TranscodeToDiskJob();
	    break;
	case E_JOB_OPERATION_UNDO:
	    p_soft_rasp->UndoOpenMetadata4TranscodeToDiskJob();
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
}
/*---------------------------------------------------------------------------*/
/** 
 * @brief ReadNeeded method should check if the chunk includes pts or not.
 *        if yes, it will call to MDI to save the entry, and wait to the callback before issue read needed.
 *        otherwise, it will issue read needed to the dest filter
 * @param p_caller  src filter . 
 * @param p_info    read needed information. 
 * 
 * @temporal synchronous, immediate 
 */

void SOFT_RASP_FILTER::ReadNeeded(
    _in_ MS_SRC_PUSH                      *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadNeeded");

    SOFT_RASP_FSM_EVENT event;
    MS_STATUS ms_status;

    XDEBUG_TRACE2_3("IN this = %p, p_item = %p,p_info->header = %s",
		    this,
		    m_p_item,
		    MSUTILS::HeaderToString(&p_info->header));

    event.type = E_SOFT_RASP_FSM_EVENT_TYPE_READ_NEEDED;
    event.data.p_read_needed_info = p_info;
    ms_status = Fsm(event);
    if (ms_status != MS_STATUS_OK)
    {
	m_p_attached_src->DataWasRead(this,   
				      ms_status,   
				      (SRC_PUSH_DATA_WAS_READ_INFO*)XNULL); 
    }

}

/** 
 * @brief set the new state for this object 
 * 
 * @param new_state 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
void SOFT_RASP_FILTER::FsmSetState(_in_ SOFT_RASP_FSM_STATE new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmSetState");

    XDEBUG_TRACE1_2("Changing state in FSM from %s to %s",
                    FsmStateToString(m_fsm_state),
                    FsmStateToString(new_state));
    m_fsm_state = new_state;

}

/** 
 * @brief Fsm for the soft rasp filter. 
 * 
 * @param event input for the fsm. 
 * 
 * @return status 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
MS_STATUS SOFT_RASP_FILTER::Fsm(_in_ SOFT_RASP_FSM_EVENT event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_2("IN this= %#x received event %s", this,
                    FsmEventToString(event.type));

    switch (event.type)
    {
        case E_SOFT_RASP_FSM_EVENT_TYPE_READ_NEEDED: 
            ms_status = HandleReadNeededEvent(event.data.p_read_needed_info); 
            break;
 
	case E_SOFT_RASP_FSM_EVENT_TYPE_MDI_CALLBACK:
            ms_status = HandleMDIEntrySavedTranscodeToDisk(event.data.p_mdi_server_info); 
	    break;

	case E_SOFT_RASP_FSM_EVENT_TYPE_DATA_WAS_READ:  
            ms_status = HandleDataWasReadEvent(event.ms_status,
					       event.data.p_data_was_read_info); 
	    break;

        case E_SOFT_RASP_FSM_EVENT_TYPE_INVALID: 
        case E_SOFT_RASP_FSM_EVENT_TYPE_LAST: 
            MS_ASSERT_ZERO("Unknown event in FSM");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
    }; 
            

XDEBUG_EXIT_POINT:
    return ms_status;
}

/** -------------------------------------------------------------------
 * @brief  Hanlde the read needed event 
 * 
 * @param p_read_needed_info read needed structure. 
 * 
 * @return status of operation . 
 * 
 * @temporal synchronous, immediate
 ---------------------------------------------------------------------*/

MS_STATUS SOFT_RASP_FILTER::HandleReadNeededEvent(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");

    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_VARIABLE item_var;
    /* this variable used to calculate  the time diff between the current chunk to the first chunk
       time diff = (current pts - first pts) / 90000 */
    XI64          time_diff;
    /* used to store the pts resolution (90000) in a variable of type XI64, for the calculation of the time diff */
    XI64          pts_resolution;
    /* the number of the packets in the chunk. used for the packets counting */
    XULONG        packets_num_in_chunk;
    /* convert packets_num_in_chunk to XI64 variable */
    XI64          packets_num;

    switch (m_fsm_state)
    {
	case E_SOFT_RASP_FSM_STATE_WAIT_RN:
	    packets_num_in_chunk = DESTINATION_HEADER_GET_TOTAL_BYTES(p_read_needed_info->header)/MPEG_PACKET_SIZE;
	    XDEBUG_TRACE1_3("packets_in_chunk = %lu, with encoded PTS = [%ld, %lu]", 
						packets_num_in_chunk, 		    
						MSUTILS::XI64Hi(&p_read_needed_info->header.encoded_PTS),
						MSUTILS::XI64Low(&p_read_needed_info->header.encoded_PTS));

	    /* RN with PTS */
	    if (XI64Equal(&p_read_needed_info->header.encoded_PTS,&ms_invalid_pts)==XFALSE)
	    {
		/* check whether the first pts is already set as an anchor, or should be set */
		if (XI64Equal(&m_anchor_pts, &ms_invalid_pts)==XTRUE)
		{
		    XI64Set(&m_anchor_pts, &p_read_needed_info->header.encoded_PTS);
		    XDEBUG_TRACE1_2("setting the anchor PTS to = [%ld, %lu]", 
							MSUTILS::XI64Hi(&p_read_needed_info->header.encoded_PTS),
							MSUTILS::XI64Low(&p_read_needed_info->header.encoded_PTS));

		}
		/* calculate the time diff by using the pts in the current chunk and the pts in the first chunk 
		   time diff = (current pts - first pts) / 90000 */
		XI64Sub(&time_diff, &p_read_needed_info->header.encoded_PTS, &m_anchor_pts);
		XI64SetLong(&pts_resolution, 0, MPEG_PTS_RESOLUTION);
		XI64Div(&time_diff, &time_diff, &pts_resolution);

		/* get MDI context from item*/
		m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT_FOR_SIDELOADING, &item_var);

		/* save the chunk data */
		m_read_needed_info = *p_read_needed_info;

	    XDEBUG_TRACE1_4("About to create an index entry with MDI,  with packet offset = [%ld, %lu], encoded PTS based time = [%ld, %lu]", 
						MSUTILS::XI64Hi(&m_packets_counter),
						MSUTILS::XI64Low(&m_packets_counter),
						MSUTILS::XI64Hi(&time_diff),
						MSUTILS::XI64Low(&time_diff));

		FsmSetState(E_SOFT_RASP_FSM_STATE_WAIT_MDI);
		MDI_SERVER_SaveEntryForTranscodeToDisk(MDISaveEntryTranscodeToDiskCB,
						       this,
						       item_var.u.metadata_context_4sideloading.context,
						       time_diff,             /*timeOffset*/
						       m_packets_counter,     /*packetNumber*/
						       META_ENTRY_TYPE_TIME,   /*type*/
						       0,                     /*frameLength*/
						       XFALSE);               /*isLast*/
	    }
	    else /*RN without PTS */
	    {

		/* calculate the packets in the chunk and add it to the packets counter */
		XI64SetLong(&packets_num, 0, packets_num_in_chunk);
		XI64Add(&m_packets_counter, &m_packets_counter, &packets_num);

	    XDEBUG_TRACE1_4("Got an RN without valid PTS, now the packet offset is [%ld, %lu]", 
						MSUTILS::XI64Hi(&m_packets_counter),
						MSUTILS::XI64Low(&m_packets_counter),
						MSUTILS::XI64Hi(&p_read_needed_info->header.encoded_PTS),
						MSUTILS::XI64Low(&p_read_needed_info->header.encoded_PTS));


		FsmSetState(E_SOFT_RASP_FSM_STATE_WAIT_DWR);
		m_p_attached_dest->ReadNeeded(this, p_read_needed_info);
	    }
            break; 

	case E_SOFT_RASP_FSM_STATE_IDLE:
	case E_SOFT_RASP_FSM_STATE_WAIT_MDI:
	case E_SOFT_RASP_FSM_STATE_WAIT_DWR:
        case E_SOFT_RASP_FSM_STATE_INVALID: 
        case E_SOFT_RASP_FSM_STATE_LAST: 
            XDEBUG_ASSERT_ZERO("Recieved Read Needed event at invalid state"); 
            break; 
    }
    return ms_status; 
}

/** -------------------------------------------------------------------
 *
 * @brief  callback from MDI, save entry 
 * 
 ---------------------------------------------------------------------*/
void SOFT_RASP_FILTER::MDISaveEntryTranscodeToDiskCB(_in_ void                     *user_data,
					 _in_ const MDI_SERVER_INFO    *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("MDISaveEntryTranscodeToDiskCB");

    SOFT_RASP_FSM_EVENT event;
    MS_STATUS         ms_status = MS_STATUS_OK;
    SOFT_RASP_FILTER *p_soft_rasp    = (SOFT_RASP_FILTER*)user_data;

    event.type = E_SOFT_RASP_FSM_EVENT_TYPE_MDI_CALLBACK;
    event.data.p_mdi_server_info = p_info;
    ms_status = p_soft_rasp->Fsm(event);
}


/** -------------------------------------------------------------------
 *
 * @brief  handle the callback from MDI, save entry 
 * 
 ---------------------------------------------------------------------*/

MS_STATUS SOFT_RASP_FILTER::HandleMDIEntrySavedTranscodeToDisk(
    _in_ const MDI_SERVER_INFO  *p_info)
{
    
    XDEBUG_DEFINE_FUNC_INFO("HandleMDISaveEntryTranscodeToDisk");
    XI64                            packets_num;
    SRC_PUSH_DATA_WAS_READ_INFO     data_was_read_info;
    XULONG                          packets_num_in_chunk;
    MS_STATUS                       ms_status = MS_STATUS_OK;

    switch (m_fsm_state)
    {
	case E_SOFT_RASP_FSM_STATE_WAIT_MDI:
	    if(p_info->ms_meta_status == MS_META_SUCCESS)
	    {
		/* calculate the packets in the chunk and add it to the packets counter */
		packets_num_in_chunk = DESTINATION_HEADER_GET_TOTAL_BYTES(m_read_needed_info.header)/MPEG_PACKET_SIZE;
		XI64SetLong(&packets_num, 0, packets_num_in_chunk);
		XI64Add(&m_packets_counter, &m_packets_counter, &packets_num);

		FsmSetState(E_SOFT_RASP_FSM_STATE_WAIT_DWR);
		m_p_attached_dest->ReadNeeded(this, &m_read_needed_info);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("MDI returned with error, issue DWR back to src with error");
		FsmSetState(E_SOFT_RASP_FSM_STATE_WAIT_RN);
		memset(&data_was_read_info, 0, sizeof(data_was_read_info));
		ms_status = MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status);
		m_p_attached_src->DataWasRead(this,
					      ms_status,
					      &data_was_read_info);
	    }
	    break;
	case E_SOFT_RASP_FSM_STATE_IDLE:
	case E_SOFT_RASP_FSM_STATE_WAIT_RN:
	case E_SOFT_RASP_FSM_STATE_WAIT_DWR:
        case E_SOFT_RASP_FSM_STATE_INVALID: 
        case E_SOFT_RASP_FSM_STATE_LAST: 
            XDEBUG_ASSERT_ZERO("Recieved callback from MDI at invalid state"); 
            break; 
    }
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("CancelReadNeeded");

/*
 * It may be problematic to cancel the RN when we already called to MDI, in case MDI already saved the entry but the content wasn't saved to disk yet. 
 * This can cause problems later, when we try to append from the last saved position at MDI, but the content in this position doesn't exist on the disk. 
*/
    XDEBUG_TRACE1_0("Cancel was called, no action is needed"); 
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}

/*---------------------------------------------------------------------------
 *
 * handle data was read, forward it to the src 
 *
 *---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH                      *p_caller,
    _in_ MS_STATUS                          ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DataWasRead");
    SOFT_RASP_FSM_EVENT event;

    event.type = E_SOFT_RASP_FSM_EVENT_TYPE_DATA_WAS_READ;
    event.ms_status = ms_status;
    event.data.p_data_was_read_info = p_info;
    ms_status = Fsm(event);
}

MS_STATUS SOFT_RASP_FILTER::HandleDataWasReadEvent(
    _in_ MS_STATUS          			 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_data_was_read_info)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDataWasRead");
    XDEBUG_TRACE3_0("");
    switch (m_fsm_state)
    {
	case E_SOFT_RASP_FSM_STATE_WAIT_DWR:

	    FsmSetState(E_SOFT_RASP_FSM_STATE_WAIT_RN);
	    if (ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("DWR returned with error. This error may indicate on a problem when writing to the disk, and can cause problems with the sync with MDI ");
	    }
	    m_p_attached_src->DataWasRead(this,
					  ms_status,
					  p_data_was_read_info);
	    break;
	case E_SOFT_RASP_FSM_STATE_IDLE:
	case E_SOFT_RASP_FSM_STATE_WAIT_RN:
	case E_SOFT_RASP_FSM_STATE_WAIT_MDI:
        case E_SOFT_RASP_FSM_STATE_INVALID: 
        case E_SOFT_RASP_FSM_STATE_LAST: 
            XDEBUG_ASSERT_ZERO("Recieved DWR event invalid state"); 
            break; 
    }
    return ms_status;
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<< other functions >>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::DoOpenMetadata4TranscodeToDiskJob()
/*!<
  \Description: Open Metadata for transcode to disk job implementation
  This function should be a run job.
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpenMetadata4TranscodeToDiskJob");

    DEST_QUERY              query;
    XI64                    file_size64;
    XI64                    packet_size64;
    XI64                    append_packet_offset64 = ms_zero64;
    ITEM_VARIABLE           item_variable;

    /* get the file name */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_DEST_FILE_NAME,
		&item_variable);

    MS_ASSERT(item_variable.u.dest_file.p_name != NULL);

    /* extract directory from file name */
    /* Note: in fusion dir is ignored */
    MSUTILS::GetDirName(item_variable.u.dest_file.p_name, m_recording_dir);

    /* determine whether this file is append or new */
    memset (&item_variable, 0, sizeof(item_variable));
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_IS_APPEND_FILE,
		&item_variable);

	XDEBUG_TRACE1_1("about to open transcode to disk session with MDI with output dir = %s", m_recording_dir);

    /* if appended recording => calculate the offset for MDI */
    if (item_variable.u.is_append_file.result)
    {
	XDEBUG_TRACE1_0("append case");

        query.tag = E_DEST_QUERY_TAG_FILE_SIZE;
	m_p_attached_dest->QueryProp(/* p_dest_push, */
	    NULL,
	    &query);

        /* The following calculations stands for:
	   append_offset = file_size(bytes) / packet_size
         */

        XI64Set(&file_size64,
                &(query.data.file_size_data.num_bytes));

        XI64SetLong(&packet_size64,
                0,
                MPEG_PACKET_SIZE);

        XI64Div(&append_packet_offset64,
                &file_size64,
                &packet_size64);

		XDEBUG_TRACE1_2("Based on existing file size, the append offset calculated is = %ld, %lu packets", 
						MSUTILS::XI64Hi(&append_packet_offset64),
						MSUTILS::XI64Low(&append_packet_offset64));
    }

    MDI_SERVER_OpenTranscodeToDiskSession(OpenMDITranscodeToDiskSessionCB,
				 this,
				 (META_FILE_DIR)m_recording_dir,
				 m_p_item->GetXconnection(),
				 append_packet_offset64);
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::OpenMDITranscodeToDiskSessionCB(_in_ void                     *user_data,
				  _in_ const MDI_SERVER_INFO    *p_info)
/*!<
  \Description: MDI server start transcode to disk callback function
  \Parameters:
  \- user_data: Pointer to user data
  \- p_info: Pointer to MDI server info struct
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("OpenMDITranscodeToDiskSessionCB");

    MS_STATUS        	 ms_status;
    SOFT_RASP_FILTER    *p_soft_rasp    = (SOFT_RASP_FILTER*)user_data;
    ITEM_VARIABLE    	 item_var;

    ms_status = MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status);
    XERR_GO(ms_status == MS_STATUS_OK);
    
    /* set metadata context in item */
    item_var.type = E_ITEM_VAR_TYPE_MD_CONTEXT_FOR_SIDELOADING;
    item_var.u.metadata_context_4sideloading.context = p_info->meta_context;
    p_soft_rasp->m_p_item->SetVariable(&item_var);

    /* set the state to wait for read needed and initialize the members */
    p_soft_rasp->FsmSetState(E_SOFT_RASP_FSM_STATE_WAIT_RN);
    XI64Set(&(p_soft_rasp->m_packets_counter), &ms_zero64);
    XI64Set(&(p_soft_rasp->m_anchor_pts), &ms_invalid_pts);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* MDI_SERVER_OpenTranscodeToDiskSession failed */    
        XDEBUG_ERR1_1("Failed to open metadata for transcode to disk. ms_meta_status=%s",
                MsMetaStatusToString(p_info->ms_meta_status));
        MS_ASSERT_ZERO("Error from MDI server: "
                "Failed to open metadata for transcode to disk");
    }

    p_soft_rasp->m_p_item->JobDone(MS_JOB_ID_OPEN_METADATA_FOR_TRANSCODE_TO_DISK, ms_status);
}

/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::UndoOpenMetadata4TranscodeToDiskJob()
/*!<
  \Description: Close Metadata (after transcode to disk) job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UndoOpenMetadata4TranscodeToDiskJob");

    ITEM_VARIABLE item_var;

    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT_FOR_SIDELOADING, &item_var);
    MDI_SERVER_CloseTranscodeToDiskSession(StopMDITranscodeToDiskSessionCB,
					   this,
					   item_var.u.metadata_context_4sideloading.context);
}


/*---------------------------------------------------------------------------*/
void SOFT_RASP_FILTER::StopMDITranscodeToDiskSessionCB(_in_ void                     *user_data,
				  _in_ const MDI_SERVER_INFO    *p_info)
/*!<
  \Description: MDI server stop transcode to disk callback function
  \Parameters:
  \- user_data: Pointer to user data
  \- p_info: Pointer to MDI server info struct
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StopMDITranscodeToDiskSessionCB");

    SOFT_RASP_FILTER *p_soft_rasp = (SOFT_RASP_FILTER*)user_data;


    if(p_info->ms_meta_status != MS_META_SUCCESS)
    {
	/* MDI_SERVER_OpenTranscodeToDiskSession failed */
        XDEBUG_ERR2_0("Error from MDI server: "
                "Failed to close metadata after transcode to disk");
        MS_ASSERT_ZERO("Error from MDI server: "
                "Failed to close metadata after transcode to disk");
    }

    p_soft_rasp->FsmSetState(E_SOFT_RASP_FSM_STATE_IDLE);
    p_soft_rasp->m_p_item->JobUndone(MS_JOB_ID_OPEN_METADATA_FOR_TRANSCODE_TO_DISK);
}

MS_STATUS SOFT_RASP_FILTER::LoadConfiguration(void)
{
    XDEBUG_DEFINE_FUNC_INFO("LoadConfiguration");

    XDEBUG_TRACE1_0("no need to load config informaiton yet. "); 

    return MS_STATUS_OK;
}

/*===========================================================================*/


/*---------------------------------------------------------------------------*/
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/*---------------------------------------------------------------------------*/
/** 
 * @brief returns a string representation of SOFT_RASP_FSM_EVENT_TYPE
 * 
 * @param fsm_event a SOFT_RASP_EVENT_TYPE
 * 
 * @return a string matching the soft_rasp event
 * 
 * @temporal synchronous, immediate

 */
const char *SOFT_RASP_FILTER::FsmEventToString(_in_ SOFT_RASP_FSM_EVENT_TYPE fsm_event)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmEventToString");

    switch(fsm_event)
    {

        case E_SOFT_RASP_FSM_EVENT_TYPE_INVALID : 
            return "E_SOFT_RASP_FSM_EVENT_TYPE_INVALID"; 
        case E_SOFT_RASP_FSM_EVENT_TYPE_READ_NEEDED:
            return "E_SOFT_RASP_FSM_EVENT_TYPE_READ_NEEDED"; 
	case E_SOFT_RASP_FSM_EVENT_TYPE_MDI_CALLBACK:
	    return "E_SOFT_RASP_FSM_EVENT_TYPE_MDI_CALLBACK";
	case E_SOFT_RASP_FSM_EVENT_TYPE_DATA_WAS_READ:
	    return "E_SOFT_RASP_FSM_EVENT_TYPE_DATA_WAS_READ";
        case E_SOFT_RASP_FSM_EVENT_TYPE_LAST: 
            return "E_SOFT_RASP_FSM_EVENT_TYPE_LAST"; 
    }

    MS_ASSERT_ZERO("Invalid SOFT_RASP_FSM_EVENT_TYPE to print");
    return "Illegal SOFT_RASP_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief returns a string representation of a SOFT_RASP_FSM_STATE
 * 
 * @param fsm_state 
 * 
 * @return a string matching the soft_rasp fsm state. 
 * 
 * @temporal synchronous, immediate
 */

const char *SOFT_RASP_FILTER::FsmStateToString(_in_ SOFT_RASP_FSM_STATE fsm_state)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmStateToString");

    switch(fsm_state)
    {
        case E_SOFT_RASP_FSM_STATE_INVALID:
            return "E_SOFT_RASP_FSM_STATE_INVALID"; 
	case E_SOFT_RASP_FSM_STATE_IDLE:
	    return "E_SOFT_RASP_FSM_STATE_IDLE";
	case E_SOFT_RASP_FSM_STATE_WAIT_RN:
	    return "E_SOFT_RASP_FSM_STATE_WAIT_RN";
	case E_SOFT_RASP_FSM_STATE_WAIT_MDI:
	    return "E_SOFT_RASP_FSM_STATE_WAIT_MDI";
	case E_SOFT_RASP_FSM_STATE_WAIT_DWR:
	    return "E_SOFT_RASP_FSM_STATE_WAIT_DWR";
        case E_SOFT_RASP_FSM_STATE_LAST: 
            return "E_SOFT_RASP_FSM_STATE_LAST";
     }
    
    MS_ASSERT_ZERO("Invalid SOFT_RASP_FSM_STATE to print");
    return "Illegal SOFT_RASP_FSM_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

