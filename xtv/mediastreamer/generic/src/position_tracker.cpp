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

/** @addtogroup position_tracker position_tracker
 * @{
 */
/**
 * 
 * @file   position_tracker.cpp
 * @author Amiel Fisher
 * @date   Sun Jul 18 09:39:58 2010
 * 
 * @brief  
 This filter implements Src_Push and Dest_Push
	   interfaces. It functions as a tracker of the position before the injectoin
	   (reporting to MDI about curent tracker, raising PMT event 
	   and implementing the FilterGetPosition API before the injection is acctually done).
 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/position_tracker.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* external include files */
#include <string.h>
#include <stddef.h>
/* project include files */
extern "C" {
#include "ms_xdebug.h"
}
#include "ms_common.hpp"
extern "C" {
#include "ms_types.h"
#include "graphs.h"
#include "mdi_server.h"
#include "ms_utils.hpp" /* for MSUTILS_SplitHeader and xi64 constants */
}

#include "item_mgr.hpp"
#include "item.hpp"
#include "position_tracker.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"

using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_POSITION_TRACKER_FILE_ID, "POSITION_TRACKER");

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS POSITION_TRACKER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("POSITION_TRACKER_Init");

    XDEBUG_TRACE2_0("IN");
    
    /* 	Now for Evolution we have enhance mdi_server to handle multiple client that why should register for \
        notification both in the security filter (for local playback) and the position-tracker (for playback to network)...
	*/

    MDI_SERVER_MetaRegPlayPmtNotify (MetaPmtNotify);
    MDI_SERVER_MetaRegPlayErrorNotify (MetaPlayErrorNotify);
    
    /* @note when there is security filter this is done by security, 
       so we have to solve this colusion if want to work with this filter and security filter together */
    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_PACKET_SIZE,
				  E_MS_FILTER_TYPE_POSITION_TRACKER,
				  HandleSetPacketSizeJob); 
	
    return MS_STATUS_OK;
}

/*===========================================================================*/
void POSITION_TRACKER_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("POSITION_TRACKER_Term");
    XDEBUG_TRACE1_0("POSITION_TRACKER terminates ");
}

/*===========================================================================*/
MS_STATUS POSITION_TRACKER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
POSITION_TRACKER_FILTER::POSITION_TRACKER_FILTER(_in_ ITEM              	*p_item):
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITION_TRACKER_Construct");

    XDEBUG_TRACE3_1("IN this= %p\n", this);

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_POSITION_TRACKER;
    
    /* save pointer to item */
    m_p_item = p_item;
    
    /* no position reported to metadata yet */
    m_last_packet_reported_time = ms_zero64;
    m_last_packet_reported = ms_zero64;
    m_has_packet_reported_advanced = XFALSE;
    
    /* indicates if this is the first new packet offset command,
       only then we'll report MDI on our position*/
    m_is_first_new_packet_offset = XTRUE;
    /* In smooth rewind there we should not notify played position while 
       playing within the sloc*/
    m_is_smooth_rewind = XFALSE;
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;        

}

/*===========================================================================*/
POSITION_TRACKER_FILTER::~POSITION_TRACKER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("POSITION_TRACKER_Destruct");
    XDEBUG_TRACE3_1("this= %p\n", this);
}

/*===========================================================================*/
void POSITION_TRACKER_FILTER::Reset(_in_ POSITION_TRACKER_OPERATION_DONE_CALLBACK callback)
{

    XDEBUG_DEFINE_FUNC_INFO("POSITION_TRACKER_Reset");
    
    XDEBUG_TRACE1_1("Reseting position_tracker Filter= %p",this);
    /* reseting the new packet offset flag, the next will be the first for this new strategy */
    m_is_first_new_packet_offset = XTRUE;
    
    /*call the callback in a sync way. only in Fusion async call is needed*/
    callback(m_p_item, MS_STATUS_OK);

    return;
}


/**************************   PRIVATE FUNCS       ****************************/

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::AttachFilter(_in_ ITEM        *p_item,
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
void POSITION_TRACKER_FILTER::DetachFilter(_in_ ITEM                *p_item,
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
MS_FILTER *POSITION_TRACKER_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");
    
    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *POSITION_TRACKER_FILTER::GetDest   (ITEM         *p_item)
{
    /* XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); */

     /* XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item); */
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::Command(_in_ CMD       *p_cmd)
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

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::GetPosition(_in_ GET_POSITION_METHOD      		method,
						 _in_ FILTER_GET_POSITION_CALLBACK  	callback,
						 _in_ void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetPosition");
    FILTER_GET_POSITION_DATA pos_data;
    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(method == E_GET_POS_METHOD_INJECTED_PACKET);
    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER;
    pos_data.u.packet_number = m_last_packet_reported;

    /* return to the caller with has_advanced=false  */

    callback(p_user_data,
	     m_has_packet_reported_advanced,
             pos_data,
             MS_STATUS_OK);

    return;
}


/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::AttachDest(_in_ ITEM         *p_item,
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
    XDEBUG_DEFINE_FUNC_INFO("SrcPushAttachDest");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x, "
		    "p_attached_dest= 0x%x\n", this, p_item,
		    p_attached_dest);

    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::DetachDest(_in_ ITEM          *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_2("IN p_src_push = 0x%x, p_item = 0x%x\n", p_src_push,
		    p_item);

    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
    
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *POSITION_TRACKER_FILTER::SrcPushCast2Filter()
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
MS_SRC_PUSH *POSITION_TRACKER_FILTER::SrcPushCast2SrcPush()
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return (MS_SRC_PUSH *)this;
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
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
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    /* nothing to be done besides passing them on */
	    break;

	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	    /* all the rest should not occur */
	    MS_ASSERT_ZERO("unexpected command");
	    break;
        default:
                XDEBUG_TRACE1_1("passing command (%d) to src" , p_command->tag);
            break;
    }

    /* all commands are passed on to source */
    m_p_attached_src->Command(this, p_command);

    return;
}


/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
					       _in_ SRC_PUSH_QUERY  *p_query)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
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
	    MS_ASSERT_ZERO("Invalid query in SECURITY");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
						  _in_ XULONG       num_bytes)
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
void POSITION_TRACKER_FILTER::DataWasRead(_in_ MS_DEST_PUSH               *p_caller,
						 _in_ MS_STATUS                          ms_status,
						 _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDataWasRead");
    
    XDEBUG_TRACE3_0("IN");

    /* passing on to source */
    m_p_attached_src->DataWasRead(this,
				  ms_status,
				  p_info);       
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::EmptyBuffersDone( _in_ MS_DEST_PUSH *p_caller,
						       _in_ MS_STATUS      	 ms_status)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushEmptyBuffersDone");
    XDEBUG_TRACE3_0("");

/* send event up stream */
    m_p_attached_src->EmptyBuffersDone(this, ms_status);
}

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::AttachSource(_in_ ITEM           		*p_item,
						  _in_ MS_SRC_PUSH    	*p_attached_src)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \- p_attached_src
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x,"
		    " p_attached_src= 0x%x\n", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::DetachSource(_in_ ITEM            *p_item)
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
MS_FILTER *POSITION_TRACKER_FILTER::DestPushCast2Filter()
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
void POSITION_TRACKER_FILTER::Command(_in_  MS_SRC_PUSH   *p_caller,
					     _in_  const DEST_CMD   	*p_command)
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
    
#if !defined(FUSION_MDI)
    ITEM_VARIABLE    item_var;
    ITEM_EVENT       item_event;
#endif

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
	    m_is_smooth_rewind = 
		p_command->data.set_speed_data.is_reverse_blocks; 
	    
#if !defined(FUSION_MDI)
	    /* notify metadata of new speed */
	    p_command->data.set_speed_data.p_item->GetVariable(
		E_ITEM_VAR_TYPE_MD_CONTEXT, 
		&item_var);
	    MDI_SERVER_MetaReportPlaybackSpeed(
		MdiReportSpeedComplete,
		this,  /* user data */
		item_var.u.metadata_context.context,
		p_command->data.set_speed_data.speed);
#endif
	    break;

	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:          
	    ApplyNewPacketOffset(&p_command->data.new_packet_offset_data.packet_offset,				
				 &p_command->data.new_packet_offset_data.packet_time);
	    break;
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	    XDEBUG_TRACE1_0("Do nothing");
	    break;
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_STEP_IFRAME:
	case E_DEST_CMD_STREAMING_MODE:
	    MS_ASSERT_ZERO("Not supported");
	    break;

	case E_DEST_CMD_SEND_PMT_DATA:
	    /* send notification to the user via item */		
#if defined(FUSION_MDI)
	    MS_ASSERT_ZERO("don't handle PMT");
#else
	    XDEBUG_TRACE1_5("this = %p, size = %d, p_data = %p, "
			    "packet_num = (%ld, %lu)",
			    this,
			    p_command->data.send_pmt_data.length,
			    p_command->data.send_pmt_data.p_data,
			    MSUTILS::XI64Hi(&p_command->data.send_pmt_data.start_packet64),
			    MSUTILS::XI64Low(&p_command->data.send_pmt_data.start_packet64));
	    item_event.type = E_ITEM_EVENT_TYPE_PMT;
	    item_event.u.pmt.size = p_command->data.send_pmt_data.length;
	    item_event.u.pmt.data = p_command->data.send_pmt_data.p_data;
	    item_event.u.pmt.p_start_packet_num = &p_command->data.send_pmt_data.start_packet64;
	    m_p_item->RaiseEvent(&item_event);
#endif
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::QueryProp(_in_ MS_SRC_PUSH    *p_caller,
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
void POSITION_TRACKER_FILTER::ReadNeeded(_in_ MS_SRC_PUSH                 *p_caller,
						_in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_info)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushReadNeeded");
   
    if((m_is_smooth_rewind == XFALSE)|| 
       (p_info->header.is_begin_of_reverse_block == XTRUE))
    {
	/* notify mdi of current packet number */
	
	NotifyMdiOfCurrentPacketPosition(&p_info->header.first_packet_number,
					 &p_info->header.first_packet_time_stamp);
    }
    else 
    {
	XDEBUG_TRACE1_0("don't notify MDI of the our progress as we're in"
			"smooth rewind and not the first block")		    ;
    }
    
    /* pass on the read needed */
    m_p_attached_dest->ReadNeeded(this, p_info);
    
    return;
}


/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCancelReadNeeded");   
    
    XDEBUG_TRACE3_0("IN");
    
    /* pass on CancelReadNeeded */
    m_p_attached_dest->CancelReadNeeded(this);
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}

void POSITION_TRACKER_FILTER::ApplyNewPacketOffset(_in_ const XI64      	*p_packet_offset,				 
							  _in_ const XI64 	*p_packet_time)
/*!<
  \Description: Use new packet information to notify mdi of current position
  or request range from mdi.
  \Parameters: 
  \- p_packet_offset: the packet number received in the new packet offset command
  \- num_packets: number of packets in request.
  \- p_packet_time: time of first packet in new offset.
  
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ApplyNewPacketOffset");
 
    if(m_is_first_new_packet_offset == XTRUE)
    {
	XDEBUG_TRACE1_0("This is the first new packet offset command, going to report position to MDI");
	/*  notify MDI of packet played. */
	NotifyMdiOfCurrentPacketPosition(p_packet_offset,
					 p_packet_time);
      
    }
    
    /* next NewPacketOffset commands should be ignored */
     m_is_first_new_packet_offset = XFALSE;
   
    return;
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::NotifyMdiOfCurrentPacketPosition(_in_ const XI64 	*p_packet_number,
								      _in_ const XI64   *p_packet_time)
/*!<
  \Description: Notify mdi of current packet position, and keep record of
  current packet time.
  \Parameters:
  \- p_packet_number: number of current packet
  \- p_packet_time: timestamp of current packet
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyMdiOfCurrentPacketPosition");

    ITEM_VARIABLE 	item_var;

    /* get MD context */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_MD_CONTEXT,
	&item_var);

    /* every now and then (MDI interface xtt035, defines at least once
       in every 5 frames) we should report the packet number to mdi.
       
       The position that we notify to the MDI is the injection position, and
       it should be returned when calling FilterGetPosition to POSITION_TRACKER filter. */

    /* first, check if the position advanced compared to previous reported 
       position */
    if (!XI64Equal(p_packet_number, &(m_last_packet_reported)))
    {
	m_has_packet_reported_advanced = XTRUE;
    }
    else
    {
	m_has_packet_reported_advanced = XFALSE;
    }
    
    XDEBUG_TRACE1_7("last reported=[%ld, %lu, t:%lu], "
		    "new packet to report=[%ld, %lu, t:%lu], has_advanced=%s.",
		    MSUTILS::XI64Hi(&m_last_packet_reported),
		    MSUTILS::XI64Low(&m_last_packet_reported),
		    MSUTILS::XI64Low(&m_last_packet_reported_time),
		    MSUTILS::XI64Hi(p_packet_number),
		    MSUTILS::XI64Low(p_packet_number),
		    MSUTILS::XI64Low(p_packet_time),
		    XBOOL_TO_STRING(m_has_packet_reported_advanced));

    /* keep record of last time we reported position to mdi */
    m_last_packet_reported_time =
	*p_packet_time;
    m_last_packet_reported = 
	*p_packet_number;
    
    MDI_SERVER_MetaSetPlaybackPacketNumber(
	MdiSetPacketNumberComplete,
	this, /* user data */
	item_var.u.metadata_context.context,
	*p_packet_number);	

    return;

}


/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::MdiSetPacketNumberComplete(_in_ void  *user_data,
								_in_ const MDI_SERVER_INFO *p_info)
/*!<
  \Description: callback upon packet number has been set
  \Parameters:
  \- user_data : 
  \- p_info : 
  \Returns: 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiSetPacketNumberComplete");
    POSITION_TRACKER_FILTER *p_pos_track = (POSITION_TRACKER_FILTER*)user_data;
    
    XDEBUG_TRACE3_2("p_item = %p, ms_meta_status = %s", m_p_item, 
		    MsMetaStatusToString(p_info->ms_meta_status));
    
    if (p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_2("failed to set playback packet number to metadata. "
		      "p_item = %p, ms_meta_status = %s",
		      p_pos_track-> m_p_item, MsMetaStatusToString(p_info->ms_meta_status));
	MS_ASSERT_ZERO("MdiSetPacketNumberComplete - mdi returned error status");
	p_pos_track->m_p_item->FatalError(MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }
    return;
}


#if !defined(FUSION_MDI)
/*---------------------------------------------------------------------------*/
 void POSITION_TRACKER_FILTER::MetaPmtNotify(_in_ META_CONTEXT    context_handle,
						  _in_ const void	   *p_pmt_data,
						  _in_ int	  	   data_length,
						  _in_ META_PACKET_NUM start_packet64)
/*!<
  \Description: Callback function called by MDI to notify that new pmt data
  is available from the given packet number.
  \Parameters:
  \- see meta_rpl.h 
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MetaPmtNotify");
    MS_STATUS       ms_status = MS_STATUS_OK;
    ITEM            *p_item = ITEM_MGR::GetItemByMDContext(context_handle);
    POSITION_TRACKER_FILTER *p_pos_track;
    DEST_CMD        command;
    ITEM_EVENT      item_event;

    XDEBUG_TRACE2_3("context = %lu, start_packet64 = (%ld, %lu)", context_handle,
		    MSUTILS::XI64Hi(&start_packet64),   MSUTILS::XI64Low(&start_packet64));
    
    if (p_item != XNULL)     /* such an item does exist */
    {
	p_pos_track = (POSITION_TRACKER_FILTER*)(p_item->GetFilter(E_MS_FILTER_TYPE_POSITION_TRACKER));
       /* It is now possible (since migrating the HN feature to Evolution) that positioner_tracker filter is initiated (MDI-callbacks were registered) -,
	e.g. in CA playback chain it is legal that positioner tracker is NULL (security is used instead) and we just ignores the notification from MDI. */
	if (p_pos_track == NULL)
	{
	    XDEBUG_TRACE1_0("No position tracker filter in this chain. ignoring MDI notification");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	XDEBUG_TRACE2_5("p_pos_track = %p, size = %d, p_data = %p, "
			"packet_num = (%ld, %lu)",
			p_pos_track, data_length, p_pmt_data, 
			MSUTILS::XI64Hi(&start_packet64), MSUTILS::XI64Low(&start_packet64));	

	/* send notification to the user via item */
	item_event.type = E_ITEM_EVENT_TYPE_PMT;
	item_event.u.pmt.size = data_length;
	item_event.u.pmt.data = p_pmt_data;
	item_event.u.pmt.p_start_packet_num = &start_packet64;
	p_item->RaiseEvent(&item_event);
	
	/* send command downstream to network client */
	command.tag = E_DEST_CMD_SEND_PMT_DATA;
	command.data.send_pmt_data.p_data = p_pmt_data;
	command.data.send_pmt_data.length = data_length;
	command.data.send_pmt_data.start_packet64 = start_packet64;
	
	p_pos_track->m_p_attached_dest->Command(p_pos_track, &command);
    }
    else
    {
	XDEBUG_TRACE1_0("received mdi pmt data for non-existing item.Ignoring....."); 		
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("error when handling notify_pmt");
    }
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::MetaPlayErrorNotify (_in_ META_CONTEXT	context_handle,
							  _in_ META_ERROR_TYPE  error_type,
							  _in_ MS_META_STATUS	error_status,
							  _in_ META_PACKET_NUM  packet_number,
							  _in_ META_TIME	meta_time)
/*!<
  \Description: Callback function called by MDI to notify that error occured
  \Parameters:
  \- see meta_rpl.h 
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MetaPlayErrorNotify");
    ITEM *p_item = ITEM_MGR::GetItemByMDContext(context_handle);
        
    if (p_item != XNULL)     /* such an item does exist */
    {
	XDEBUG_ERR1_6("xcon = %u, context = %lu, error_type = %d, "
		      "error_status = %d, start_packet = (%ld, %lu)",
		      p_item->GetXconnection(), 
		      context_handle, error_type, error_status, 
		      MSUTILS::XI64Hi(&packet_number), MSUTILS::XI64Low(&packet_number));
	p_item->FatalError(MS_COMMON::ConvertMdiStatus(error_status));
    }
    else
    {
	MS_ASSERT_ZERO("received mdi error for non-existing item");
    }
}

/* mdi callback functions */

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::MdiReportSpeedComplete(_in_   void *user_data,
							    _in_   const MDI_SERVER_INFO *p_info)
/*!<
  \Description: callback functions after new speed was reported to mdi.
  used only to report fatal error upon error coming from mdi
  \Parameters:
  \- user_data: pointer to POSITION_TRACKER filter
  \- p_info: returned MDI server info
  \Returns: void 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiReportSpeedComplete");
    POSITION_TRACKER_FILTER *p_pos_track = (POSITION_TRACKER_FILTER*)user_data;
    
    XDEBUG_TRACE3_2("p_item = %p, ms_meta_status = %d", p_this->p_item,
		    p_info->ms_meta_status);
    
    if (p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_2("failed to report speed to metadata: p_item = %p, "
		      "ms_meta_status = %s", p_pos_track->m_p_item, 
		      MsMetaStatusToString(p_info->ms_meta_status));
	p_pos_track->m_p_item->FatalError(MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }
    return;
}

/*---------------------------------------------------------------------------*/
void POSITION_TRACKER_FILTER::HandleSetPacketSizeJob(uint32_t        job_id, 
							    JOB_OPERATION   operation,
							    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SET_PACKET_SIZE job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_SET_PACKET_SIZE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetPacketSizeJob");

    POSITION_TRACKER_FILTER *p_pos_track = (POSITION_TRACKER_FILTER*)p_user_data;
    MS_STATUS        status = MS_STATUS_OK;

    MS_ASSERT(job_id == MS_JOB_ID_SET_PACKET_SIZE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /*
	       set the packet size if it was not set yet - or if it was already set
	       check that it is the same; hardcoded to 188 for now.
	    */
	    if (!p_pos_track->m_p_item->HasPacketSize())
	    {
		p_pos_track->m_p_item->SetPacketSize(188);
	    }
	    else
	    {
		MS_ASSERT(p_pos_track->m_p_item->GetPacketSize() == 188);
	    }
	    /* notify item that we finished */
	    p_pos_track->m_p_item->JobDone((uint32_t)MS_JOB_ID_SET_PACKET_SIZE,
					   status);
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
#endif  /* !defined(FUSION_MDI) */
