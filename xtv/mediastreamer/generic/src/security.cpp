/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This filter implements Src_Push and Dest_Push
interfaces. It functions as a 'security tap' to stall read_needed requests
if the appropriate CW is not prepared & applied yet.

The filter runs in two modes:
1. Clear - Until the filter is notified that stream is scrambled (received a
range notification that is not [0-infinity]) is a simple pass-through filter
that does not interfere with the streaming.
2. Scrambled - Upon every ReadNeeded MetaRequestPlaybackRange will be called,
for a range starting from the beginning of the last packet for whom a
DataWasRead wasn't received yet, up to the last needed packet.


===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7   */

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stddef.h>

extern "C" {
/* external include files */
#include "meta_def.h"
#include "ms_utils.hpp" /* for MSUTILS_SplitHeader and xi64 constants */

/* project include files */
#include "ms_xdebug.h"
}
#include "ms_common.hpp"
extern "C" {
#include "ms_types.h"
#include "graphs.h"
#include "mdi_server.h"

#if defined(FUSION_MDI)
#include "meta_prp.h"
#include "meta_rpl.h"
#else
#include "meta_srv.h"
#endif
} // extern "C"

#include "srcpush.hpp"
#include "destpush.hpp"
#include "security.hpp"
#include "item_mgr.hpp"
#include "item.hpp"

using namespace MSCPP;

/***************************************************************************** \
\Definitions
\*****************************************************************************/

/*
   Fusion:
   disabled due to the following near live scenario -
   New polarity events take long time to reach MS (MDI problem).
   Therefore it is possible that we will get a new range notification that trims
   the currently played range (x->inf) to (x->y), while we already streamed content after y

   MOR:
   disabled as it is new to MOR and should be tested by us before added into code
   (knwon MDI bug when switching from speed 0 to positive, but might occure on other scenarios)
*/
#define IGNORE_PLAYING_OUT_OF_RANGE

#define IS_CONTAINED(p_contained, p_container) \
(XI64GE(&(p_contained)->low, &(p_container)->low)&& \
(!XI64GR(&(p_contained)->high, &(p_container)->high)))

/*****************************************************************************\
\Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SECURITY_FILE_ID, "SECURITY");

/* constant which the security uses are defined by MS Utils */
extern XI64 ms_zero64;
extern unsigned long ms_max_ulong;

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS SECURITY_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SECURITY_Init");

    XDEBUG_TRACE2_0("");

	MDI_SERVER_MetaRegPlayRangeNotify (MetaRangeNotify);
    MDI_SERVER_MetaRegPlayPmtNotify (MetaPmtNotify);
    MDI_SERVER_MetaRegPlayErrorNotify (MetaPlayErrorNotify);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_PACKET_SIZE,
				  E_MS_FILTER_TYPE_SECURITY,
				  HandleSetPacketSizeJob);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_MSM_RANGE_FUSION,
				  E_MS_FILTER_TYPE_SECURITY,
				  HandleOpenMsmRangeFusionJob);

    return MS_STATUS_OK;
}

/*===========================================================================*/
void SECURITY_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SECURITY_Term");
    XDEBUG_TRACE1_0("SECURITY terminates ");
}

/*===========================================================================*/
MS_STATUS SECURITY_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
SECURITY_FILTER::SECURITY_FILTER(_in_ ITEM              	*p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SECURITY_Construct");

    XDEBUG_TRACE3_1("IN this= %p\n", this);

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_SECURITY;

    /* save pointer to item */
    m_p_item = p_item;

    /* set initial state in state machine */
    m_security_state = E_SECURITY_STATE_READING_IN_RANGE;

    /* initialize security range to [infinity:infinity], i.e. - no active range */
    m_active_range.low  = ms_max64;
    m_active_range.high = ms_max64;

    /* default playing forward. Will be set by first SetSpeed command */
    m_is_forward = XTRUE;
    m_is_smooth_rewind = XFALSE;

    /* beginning is behaving like after flush buffers was done -
     next new packet offset will result in notification to mdi,
     as new range/CW should be used */
    /* YB: TODO: done twice: [consider removing one of them]
       here and in TRANSCONT:HandlePrepareInitialStrategy */
    m_prepare_new_packet_offset = XTRUE;

    m_new_packet_offset_range.low = ms_max64;
    m_new_packet_offset_range.high = ms_max64;

    /* no position reported to metadata */
    m_last_packet_reported_time = ms_zero64;
    m_last_packet_reported = ms_zero64;
    m_has_packet_reported_advanced = XFALSE;

    /* still no unreported data was read */
    m_unreported_read_bytes = 0;

    /* no stalled read */
    m_has_stalled_read = XFALSE;

    m_stalled_read.should_consume_all_data = XFALSE;
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;

#if defined(FUSION_MDI)
    /*set reset callback function to null. */
    m_current_operation_callback = NULL ;
    m_range_mgr_server.connection_hndl = 0;
    m_range_mgr_server.num_of_activated_range = 0;
    m_range_mgr_server.last_requested_ranges_sync_num = 0;
    m_range_mgr_server.session_hndl = MSM_RANGE_ILLEGAL_SESSION_HANDLE;
    m_range_mgr_server.current_played_range_index = 0;
    m_range_mgr_server.main_component_pid = 0;
    m_range_mgr_server.is_forward = XTRUE;
    m_range_mgr_server.oldest_range_index = 0;  
    m_range_mgr_server.is_msm_range_open = XFALSE;
#endif

    /* pushed_headers are constructed in a job, only after
       packet size is known */
}

/*===========================================================================*/
SECURITY_FILTER::~SECURITY_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("SECURITY_Destruct");
    XDEBUG_TRACE3_1("this= %p\n", this);
}

/*===========================================================================*/
void SECURITY_FILTER::Reset(_in_ SECURITY_OPERATION_DONE_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SECURITY_Reset");

    XDEBUG_TRACE1_1("Reseting Security Filter= %p\n", this);
    /* set flag to request new range when first NewPacketOffset will arrive */
    m_prepare_new_packet_offset = XTRUE;
    m_new_packet_offset_range.low = ms_max64;
    m_new_packet_offset_range.high = ms_max64;

    /* empty the pushed headers fifo - previous content irrelevant anymore */
    m_pushed_headers.Empty();

    /* previous stalled read needed can be discarded */
    m_has_stalled_read = XFALSE;
    memset(&m_stalled_read, 0, sizeof(DEST_PUSH_READ_NEEDED_INFO));

#if defined(FUSION_MDI)
    if(m_current_operation_callback != NULL)
    {
	XDEBUG_ASSERT_ZERO("Security is already handling an operation."
			   " Only one at a time allowed");
	callback(m_p_item, MS_STATUS_ERROR);
    }
    else
    {
        /* remember the callback to call when we are done */
	m_current_operation_callback = callback;
    }
    RANGE_MGR_SERVER_RangesNoLongerNeeded(&m_range_mgr_server);


#else /*#if defined(FUSION_MDI)*/

    /*call the callback in a sync way. only in Fusion async call is needed*/
    callback(m_p_item, MS_STATUS_OK);
#endif
    return;
}


/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::AttachFilter(_in_ ITEM        *p_item,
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
void SECURITY_FILTER::DetachFilter(_in_ ITEM                *p_item,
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
MS_FILTER *SECURITY_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *SECURITY_FILTER::GetDest   (ITEM         *p_item)
{
    /* XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); */

     /* XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item); */
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::Command(_in_ CMD       *p_cmd)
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
void SECURITY_FILTER::GetPosition(_in_ GET_POSITION_METHOD      		method,
					 _in_ FILTER_GET_POSITION_CALLBACK  	callback,
					 _in_ void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPosition");
    FILTER_GET_POSITION_DATA pos_data;
    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(method == E_GET_POS_METHOD_INJECTED_PACKET);
    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER;
    pos_data.u.packet_number = m_last_packet_reported;

    /* return to the caller with has_advanced=false  */
    callback(p_user_data,
	     XFALSE,
	     pos_data,
	     MS_STATUS_OK);

    return;
}


/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::AttachDest(_in_ ITEM         *p_item,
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
void SECURITY_FILTER::DetachDest(_in_ ITEM          *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_1("IN p_item = 0x%x",
		    p_item);
    
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *SECURITY_FILTER::SrcPushCast2Filter()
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
MS_SRC_PUSH *MSCPP::SECURITY_FILTER::SrcPushCast2SrcPush()
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return (MSCPP::MS_SRC_PUSH *)this;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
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
	    /* nothing to be done besides passing them on */
	    break;

	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_FRAME_DECODED:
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

    /* all commands are passed on to source */
    m_p_attached_src->Command(this, p_command);

    return;
}


/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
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
	    MS_ASSERT_ZERO("Invalid query in SECURITY");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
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
void SECURITY_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH                      *p_caller,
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
    SECURITY_EVENT event;
    SECURITY_EVENT_DATA_WAS_READ data_was_read_event;

    XDEBUG_TRACE3_0("");
    /* setup event */
    /* NOTE: copying the data was read info as it is not const */
    data_was_read_event.info = *p_info;
    data_was_read_event.ms_status = ms_status;

    event.tag = E_SECURITY_EVENT_TAG_DATA_WAS_READ;
    event.u.p_data_was_read = &data_was_read_event;
    /* send event to fsm */
    SecurityFsm(&event);
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::EmptyBuffersDone(
    _in_ MS_DEST_PUSH 				*p_caller,
    _in_ MS_STATUS      			 ms_status)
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
void SECURITY_FILTER::AttachSource(_in_ ITEM           *p_item,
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
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x,"
		    " p_attached_src= 0x%x\n", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::DetachSource(_in_ ITEM            *p_item)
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
MS_FILTER *SECURITY_FILTER::DestPushCast2Filter()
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
void SECURITY_FILTER::Command(_in_  MS_SRC_PUSH      *p_caller,
			     _in_  const DEST_CMD   *p_command)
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
    XBOOL            perform_notify_new_packet = XTRUE; 
    SECURITY_EVENT   security_event;

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    /* TBD: do we want to pass the command on? */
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
	    /* keep record of updated speed */
	    m_is_forward =
		IS_FORWARD(p_command->data.set_speed_data);
	    m_is_smooth_rewind =
		p_command->data.set_speed_data.is_reverse_blocks;

#if defined(FUSION_MDI)
	    RANGE_MGR_SERVER_DirectionChange(&m_range_mgr_server ,
					     m_is_forward);
#else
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
	    perform_notify_new_packet = XTRUE; 
#if defined(FUSION_MDI)
	    if (XFALSE == m_range_mgr_server.is_msm_range_open)
	    {
		XDEBUG_WARN1_0("new packet offset not set as range is closed"); 
		perform_notify_new_packet = XFALSE; 
	    }
#endif
	    if (XTRUE == perform_notify_new_packet)
	    {
		/* send event to fsm */
		security_event.tag = E_SECURITY_EVENT_TAG_NEW_PACKET_OFFSET;
		security_event.u.p_new_packet_offset = &p_command->data.new_packet_offset_data;
		SecurityFsm(&security_event);
	    }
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
	    XDEBUG_TRACE2_5("this = %p, size = %d, p_data = %p, "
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
void SECURITY_FILTER::QueryProp(_in_ MS_SRC_PUSH    *p_caller,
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
void SECURITY_FILTER::ReadNeeded(
    _in_ MS_SRC_PUSH                      *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    SECURITY_EVENT event;

    /* setup event */
    event.tag = E_SECURITY_EVENT_TAG_READ_NEEDED;
    event.u.p_read_needed = p_info;
    /* send event to fsm */
    SecurityFsm(&event);
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    SECURITY_EVENT event;

    /* setup event */
    event.tag = E_SECURITY_EVENT_TAG_CANCEL_READ_NEEDED;
    /* send event to fsm */
    SecurityFsm(&event);
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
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

    /* TBD: since the buffer is being flushed all preparing and prepared
       ranges are probably not relevant any more, how should this be handled? */

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::SendReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: notify mdi of the current packet number, and send ReadNeeded to
  dest.
  \Parameters:
  \- p_info: pointer to dest_push_read_needed_info for this read needed
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendReadNeeded");

    XDEBUG_TRACE3_2("pushing ReadNeeded",
		    MSUTILS::XI64Hi(&p_info->header.first_packet_number),
                    MSUTILS::XI64Low(&p_info->header.first_packet_number));

    /* these values are needed so security will report its progress, when
       no range would be requested (because pushed headers is empty and no
       read needed (will happen in DataWasRead)
    */
    m_last_read_needed_packet = p_info->header.first_packet_number;
    m_last_read_needed_start_time = p_info->header.first_packet_time_stamp;
    m_last_read_needed_end_time = p_info->header.last_packet_time_stamp;

    /* pass on the read needed */
    m_p_attached_dest->ReadNeeded(this, p_info);
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::CreateAndSendDataWasRead(_in_ MS_STATUS        ms_status)
/*!<
  \Description: If a read needed was cancelled at this filter, send the source
  an empty data was read struct.
  \Parameters:
  \- ms_status:  MS_STATUS_OK if all is well, MS_STATUS_ERROR if error occured
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CreateAndSendDataWasRead");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    XDEBUG_TRACE2_2("this = %p. unreported_bytes_read=%lu",
		    this, m_unreported_read_bytes);

    /* create the data was read info */
    data_was_read_info.processing_done = XTRUE;
    data_was_read_info.bytes_read = m_unreported_read_bytes;

    /* zero unreported read bytes */
    m_unreported_read_bytes = 0;

    /* send DataWasRead */
    m_p_attached_src->DataWasRead(this,
			ms_status,
			&data_was_read_info);
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::SendDataWasRead(_in_ SECURITY_EVENT_DATA_WAS_READ *p_data_was_read)
/*!<
  \Description: If a read needed was cancelled at this filter, send the source
  an empty data was read struct.
  \Parameters:
  \- ms_status:  MS_STATUS_OK if all is well, MS_STATUS_ERROR if error occured
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendDataWasRead");

    /* send data was read this data was read, and potentially for all
       data that had already been read, but for which we didn't report the
       source */

    /* The reason for blocking data was read: when we're stalling a read needed,
       we don't want to report data was read on prior data, so we won't get
       another read needed */
    p_data_was_read->info.bytes_read += m_unreported_read_bytes;

    XDEBUG_TRACE2_2("bytes_read=%lu from which %lu were unreported",
		    p_data_was_read->info.bytes_read,
		    m_unreported_read_bytes);

    /* zero unreported read bytes */
    m_unreported_read_bytes = 0;

    m_p_attached_src->DataWasRead(this,
			p_data_was_read->ms_status,
			&p_data_was_read->info);
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::RemoveFromPushedHeaders(_in_ XULONG                 num_bytes,
                                     _in_ XBOOL             processing_done)

/*!<
  \Description: Remove bytes from pushed_headers (after data was read)
  \Parameters:
  \- num_bytes: number of bytes to remove from pushed_headers
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveFromPushedHeaders");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* number of read bytes can be 0, which means the it is only a request for
       more data. Should change when different read mechanism implemented between
       the filters */
    if (processing_done)
    {
        XDEBUG_TRACE1_0("recieved processing done , empty fifo");
        m_pushed_headers.Empty();
    }
    else
    {
	if(num_bytes > 0)
	{
	    /* remove read bytes from pushed headers */
	    ms_status = m_pushed_headers.RemoveData(num_bytes, 0,
                                   IS_SECURE(m_p_item));/* from */

	    XDEBUG_TRACE2_2("after removal, pushed_headers contain: %lu bytes, in %d headers",
		    m_pushed_headers.GetTotalNumOfBytes(),
		    m_pushed_headers.GetNumHeaders());

	    /* sanity check: data removal was ok */
	    if(ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Inconsistency in pushed header's hfifo");
		m_p_item->FatalError(ms_status);
	    }
	}
    }
    return;
}


/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::ApplyNewPacketOffset(_in_ const XI64     	*p_packet_offset,
				  _in_ XULONG            num_packets,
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

    ITEM_VARIABLE item_var;
    XI64 num_packets_64; /* number of packets needed */

#if defined(FUSION_MDI)
    XI64 last_packet_time ;
    XI64 end_packet ;
#endif

    /* at this point shouldn't be any pushed data.
       Otherwise, we might request a range that doesn't include the pushed
       data */
    MS_ASSERT(m_pushed_headers.GetNumHeaders() == 0);

    /* get MD context */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    /*  notify MDI of packet played. */
    NotifyMdiOfCurrentPacketPosition(
	p_packet_offset,
	p_packet_time);

    /* set number of packets to request */
    if(num_packets != ms_max_ulong)
    {
	XI64SetLong(&num_packets_64, 0, num_packets);
    }
    else
    {
	/* if num_packets=ms_max_ulong, it means smooth, max range needed */

	/* according to MDI API, to request maximum range, num packets should be 0.
	   Exception: according to MDI API, If packet offset=0 and num_packets=0,
	   it means to the MDI that we are stopping to work with
	   MetaRequestPlaybackRange and passing to MetaSetPlaybackPacketNumber
	   instead. So in this case, we are passing num_packets=1, as anyway MDI
	   will try to give longest range possible */
	if(XI64Equal0(p_packet_offset))
	{
	    num_packets_64 = ms_one64;
	}
	else
	{
	    num_packets_64 = ms_zero64;
	}
    }

    XDEBUG_TRACE1_4("-MS_SCR_REQ_RANGE- MetaRequestPlaybackRange (from new packet offset): "
		    "range_start=(%ld:%lu), length=(%ld:%lu)",
		    MSUTILS::XI64Hi(p_packet_offset),
		    MSUTILS::XI64Low(p_packet_offset),
		    MSUTILS::XI64Hi(&num_packets_64),
		    MSUTILS::XI64Low(&num_packets_64));
#if defined(FUSION_MDI)
    XI64Add(&end_packet , p_packet_offset , &num_packets_64);
    XI64SetLong(&last_packet_time , 0 , 0 );
    RANGE_MGR_SERVER_RangeNeededNow(&m_range_mgr_server,
				    RetrieveMainComponentPid(m_p_item),
				    *p_packet_offset,
				    end_packet,
				    *p_packet_time,
				    last_packet_time); /*in this case , this is don't care */
#else
    /* request the calculated range from mdi */
    MDI_SERVER_MetaRequestPlaybackRange(
	MdiRequestRangeComplete,
	this,           /* user data */
	item_var.u.metadata_context.context,
	*p_packet_offset, /* range start */
	num_packets_64);  /* range length - see above explanation */
#endif
    /* next NewPacketOffset commands should be ignored */
    m_prepare_new_packet_offset = XFALSE;
    /* update the range that was requested upon new packet offset */
    m_new_packet_offset_range.low = *p_packet_offset;

    XI64Add(&m_new_packet_offset_range.high, p_packet_offset, &num_packets_64);

    return;
}


/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::NotifyMdiOfCurrentPacketPosition(
    _in_ const XI64 		*p_packet_number,
    _in_ const XI64             *p_packet_time)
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
       it should be returned when calling FilterGetPosition to security filter. */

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
void SECURITY_FILTER::SecurityFsmChangeState(_in_ SECURITY_STATE  new_state)
/*!<
  \Description: Change the Security fsm state
  \Parameters:
  \- new_state : state to change to
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SecurityFsmChangeState");

    /* check if state has indeed changed */
    if (new_state != m_security_state)
    {
	/* leave in TRACE1, since this doesn't happen too often */
	XDEBUG_TRACE2_2("from %s, to %s",
			SecurityStateToString(m_security_state),
			SecurityStateToString(new_state));

	m_security_state = new_state;
    }
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::SecurityFsm(_in_ SECURITY_EVENT 	*p_event)
/*!<
  \Description: Finite State Machine of the Security filter
  \Parameters:
  \- p_event: event that occurred
  \Returns: void
  \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO("SecurityFsm");

    /* sanity check */
    MS_ASSERT((m_security_state > E_SECURITY_STATE_INVALID) &&
	      (m_security_state < E_SECURITY_STATE_LAST));
    MS_ASSERT((p_event->tag > E_SECURITY_EVENT_TAG_INVALID) &&
	      (p_event->tag < E_SECURITY_EVENT_TAG_LAST));

    XDEBUG_TRACE2_7("IN this= %#x received event %s at state %s.\nactive range is: "
		    "[(%ld, %lu)->(%ld, %lu)]", this,
                    SecurityEventToString(p_event->tag),
		    SecurityStateToString(m_security_state),
		    MSUTILS::XI64Hi(&m_active_range.low),
		    MSUTILS::XI64Low(&m_active_range.low),
		    MSUTILS::XI64Hi(&m_active_range.high),
		    MSUTILS::XI64Low(&m_active_range.high));

    /* dispatch to the correct handler */
    switch (p_event->tag)
    {
	case E_SECURITY_EVENT_TAG_DATA_WAS_READ:
	    HandleDataWasReadEvent(p_event->u.p_data_was_read);
	    break;
        case E_SECURITY_EVENT_TAG_READ_NEEDED:
	    HandleReadNeededEvent(p_event->u.p_read_needed);
            break;
        case E_SECURITY_EVENT_TAG_CANCEL_READ_NEEDED:
            HandleCancelReadNeededEvent();
            break;
	case E_SECURITY_EVENT_TAG_NEW_PACKET_OFFSET:
	    HandleNewPacketOffsetEvent(p_event->u.p_new_packet_offset);
	    break;

	case E_SECURITY_EVENT_TAG_RANGE_NOTIFY:
	    HandleRangeNotifyEvent();
	    break;
	case E_SECURITY_EVENT_TAG_INVALID:
	case E_SECURITY_EVENT_TAG_LAST:
            MS_ASSERT_ZERO("Invalid event");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Handle a ReadNeeded event
  \Parameters:
  \- p_info : pointer to the information describing the ReadNeeded.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");

    ITEM_VARIABLE item_var;
    SECURITY_RANGE read_needed_range;

    /* sanity check: should never happen that we get a read needed when
       a previously stalled read needed is still stalled */
    if(m_has_stalled_read == XTRUE)
    {
	MS_ASSERT_ZERO("-MS_SCR_STALLED- got a read needed although"
		       " a previously"
		       " stalled read needed is still stalled");
	m_p_item->FatalError(MS_STATUS_ERROR);
    }

    switch (m_security_state)
    {
	case E_SECURITY_STATE_READING_IN_RANGE:
	    /* notify the MDI of the current packet number -  for mdi
	       performance reasons, should be done before requesting range */
	    m_p_item->GetVariable(
			     E_ITEM_VAR_TYPE_MD_CONTEXT,
			     &item_var);
	    /* if we're in a middle of a sloc, don't update MDI for the position
	       as we don't want to trigger PMT change notification in transitions
	       from C to S */
	    if((m_is_smooth_rewind == XFALSE)||
	       (p_info->header.is_begin_of_reverse_block == XTRUE))
	    {
		/* notify mdi of current packet number */

		NotifyMdiOfCurrentPacketPosition(
		    &p_info->header.first_packet_number,
		    &p_info->header.first_packet_time_stamp);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("don't notify MDI of the our progress as we're in"
				"smooth rewind and not the first block")		    ;
	    }
	    /*
	      get range of current read_needed header in order to calculate
	       if the read needed is in current range or not
	    */
	    GetRangeFromHeader(&p_info->header, &read_needed_range);

	    /* only request range if not already in active range */
	    if(IsInActiveRange(&read_needed_range) == XFALSE)
	    {
		XDEBUG_TRACE1_7("read needed: first_packet = [(%ld, %lu) num_bytes = %lu]"
				" out of active: [(%ld, %lu)->(%ld, %lu)]",
				MSUTILS::XI64Hi(&p_info->header.first_packet_number),
				MSUTILS::XI64Low(&p_info->header.first_packet_number),
				p_info->header.packet_bytes_data,
				MSUTILS::XI64Hi(&m_active_range.low),
				MSUTILS::XI64Low(&m_active_range.low),
				MSUTILS::XI64Hi(&m_active_range.high),
				MSUTILS::XI64Low(&m_active_range.high));

		RequestRange(p_info);
	    }

	    /*
	      Push as much data as the active range allows.
	      This may result in pushing all the header, splitting and
	      pushing the first part or stalling all of the header
	      until new range arrives. change FSM state accordingly.
	     */
	    PushMaximumAllowed(p_info);
	    break;

	case E_SECURITY_STATE_WAIT_RANGE:
	case E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ:
	case E_SECURITY_STATE_WAIT_DATA_READ:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at unexpected state: %s",
			  SecurityStateToString(m_security_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");
	    break;

	case E_SECURITY_STATE_INVALID:
	case E_SECURITY_STATE_LAST:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at invalid state: %s",
			  SecurityStateToString(m_security_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::HandleDataWasReadEvent(_in_ SECURITY_EVENT_DATA_WAS_READ *p_data_was_read)
/*!<
  \Description: Handle a ReadNeeded event
  \Parameters:
  \-p_data_was_read: pointer to data was read information
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");

    MS_ASSERT((m_security_state > E_SECURITY_STATE_INVALID) &&
	      (m_security_state < E_SECURITY_STATE_LAST));

    if(p_data_was_read->info.processing_done == XTRUE)
    {
	XDEBUG_TRACE1_0("DataWasRead received with processing done.");
    }
    /* remove read bytes from pushed headers */
    RemoveFromPushedHeaders(p_data_was_read->info.bytes_read  ,
                            p_data_was_read->info.processing_done );

#if defined(FUSION_MDI)
    RANGE_MGR_SERVER_RangeConsumed (&m_range_mgr_server,
				    p_data_was_read->info.bytes_read);
#endif
    /* Update Requested Range. will include all the data that was pushed
       but not yet consumed (DataWasRead not received for them yet).
       If all data was consumed, will not make any new range request */

    /* if bytess were read  update needed range */
    if(p_data_was_read->info.bytes_read != 0)
    {
	if (m_has_stalled_read)
	{
	    XDEBUG_TRACE1_0("have stalled read , notify last read packet/time");

	    /* KTAL: Notify MDI only if there are no pushed headers.
	       In S->C, the stalled read might be on the Clear range and we
	       should not notify Clear position to MDI when we're still pushing
	       scrambled data */
	    if (m_pushed_headers.GetNumHeaders() == 0)
	    {
		/* when stalled read is made , notify mdi that we've reached end
		   of injection. this might trigger a pmt change notification and as
		   a result , new range to play.   */
		NotifyMdiOfCurrentPacketPosition(
		    &m_stalled_read.header.first_packet_number,
		    &m_stalled_read.header.first_packet_time_stamp);
	    }


#if defined(FUSION_MDI)
	    /*
	      if we have stalled read needed - we should also ask
	      range for that as well
	    */
	    XDEBUG_TRACE1_0("data was read received, have stalled read..., request range");

 	    RequestRange(&m_stalled_read);
#else
	    /* if there are no bytes that are waiting to DataWasRead then issue the next request range*/
	    if(m_pushed_headers.GetNumHeaders() == 0)
	    {
		/* if there are stalled headers and there are not push headers (headers that wait to DataWasRead), then
		   invalidate the new_packet_offset_range, in order to avoid case that we're waiting
		   to range from MDI, not requesting it because it's already included in the new_packet_offset_range
		   but it's never arriving*/
		m_new_packet_offset_range.low = ms_max64;
		m_new_packet_offset_range.high = ms_max64;

		/*
		  if we have stalled read needed - we should also ask
		  range for that as well
		*/
		XDEBUG_TRACE1_0("data was read received, have stalled read..., request range.");

		RequestRange(&m_stalled_read);
	    }

#endif
	}
	else
	{
	    /* request only the range needed by the pushed headers that were
	       not yet consumed */
	    RequestRange(NULL);
	}
    }

    switch (m_security_state)
    {
	case E_SECURITY_STATE_READING_IN_RANGE:
	    /* forward data was read */
	    SendDataWasRead(p_data_was_read);
	    break;

	case E_SECURITY_STATE_WAIT_RANGE:
	    /* when read needed is stalled, we don't pass the data was read,
	       in order NOT to get more read neededs. So we just store the number
	       of bytes read and still not reported */
	    m_unreported_read_bytes += p_data_was_read->info.bytes_read;

	    XDEBUG_TRACE1_1("blocking data was read, until ready to get new "
			    "read needed. unreported_read_bytes=%lu",
			    m_unreported_read_bytes);
	    break;

	case E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ:
	    /* DataWasRead received after we had to split a header.
	       Which mean that when range for the second part of the read needed
	       will arrive, we can directly send it. No need to wait for a
	       DataWasRead anymore */
	    m_unreported_read_bytes += p_data_was_read->info.bytes_read;

	    XDEBUG_TRACE1_1("blocking data was read, until ready to get new "
			    "read needed. unreported_read_bytes=%lu",
			    m_unreported_read_bytes);

	    SecurityFsmChangeState(E_SECURITY_STATE_WAIT_RANGE);
	    break;

	case E_SECURITY_STATE_WAIT_DATA_READ:
	    /* DataWasRead received after:
	       1. we had to split a header, and
	       2. A range was received for its second part
	       So now we can try to see if second part could be passed on,
	       or at least part of it
	    */
	    m_unreported_read_bytes += p_data_was_read->info.bytes_read;

	    XDEBUG_TRACE1_1("blocking data was read, until ready to get new "
			    "read needed. unreported_read_bytes=%lu",
			    m_unreported_read_bytes);

	    /* go back to the reading in range state, and then try to see
	       if the second part of the previous ReadNeeded can be pushed */
	    SecurityFsmChangeState(E_SECURITY_STATE_READING_IN_RANGE);

	    /* invalidate m_stalled_read. */
	    m_has_stalled_read = XFALSE;

	    /* push as mush as possible from the stalled read needed */
	    PushMaximumAllowed(&m_stalled_read);
	    break;


	case E_SECURITY_STATE_INVALID:
	case E_SECURITY_STATE_LAST:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at invalid state: %s",
			  SecurityStateToString(m_security_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::HandleCancelReadNeededEvent()
/*!<
  \Description: Handle an event of canceling the current read needed
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadNeededEvent");
    XBOOL send_cancel_read_needed = XTRUE;

    switch (m_security_state)
    {
	case E_SECURITY_STATE_READING_IN_RANGE:
	    /* no special treatment - just forward request */
	    break;

	case E_SECURITY_STATE_WAIT_RANGE:
	case E_SECURITY_STATE_WAIT_DATA_READ:
	case E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ:

	    /* Not stalling read needed anymore.
	       Has to be done before sending DataWasRead, so if on the
	       the same callstack a further call to security is done,
	       the state is already updated */
	    SecurityFsmChangeState(E_SECURITY_STATE_READING_IN_RANGE);

	    /* invalidates the stalled read */
	    m_has_stalled_read = XFALSE;

	    /* if no data was pushed (read needed stalled by security filter),
	       then create and send DataWasRead to source, and don't forward
	       anything to destination.
	       Else - just pass the cancel onwards.

	       @note we expect to receive a DataWasRead with processing_done=true,
	       because it will notify buffer_pump also for a the stalled
	       read we had.
	    */
	    if(m_pushed_headers.GetNumHeaders() == 0)
	    {
		/* read needed is being stalled by me, immediately cancels it */
		XDEBUG_TRACE1_1("read is stalled by security filter. ",
				"create & send data was read");

		CreateAndSendDataWasRead(MS_STATUS_OK);
		/* not passing CancelReadNeeded onwards */
		send_cancel_read_needed = XFALSE;
	    }
	    break;

	case E_SECURITY_STATE_INVALID:
	case E_SECURITY_STATE_LAST:
	    XDEBUG_ERR1_1("Event CancelReadNeeded occurred at invalid state: %s",
			  SecurityStateToString(m_security_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

    if(send_cancel_read_needed)
    {
	/* pass on CancelReadNeeded */
	m_p_attached_dest->CancelReadNeeded(this);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::HandleNewPacketOffsetEvent(_in_ const DEST_CMD_NEW_PACKET_OFFSET_DATA *p_new_packet_offset)
/*!<
  \Description: Handle an event of a new packet offset command
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNewPacketOffsetEvent");

    XDEBUG_TRACE2_1("Event NewPacketOffset occurred at state: %s",
		    SecurityStateToString(m_security_state));

#if defined(FUSION_MDI)
    RANGE_MGR_SERVER_RangeWillBeNeeded(&m_range_mgr_server,
				       RetrieveMainComponentPid(m_p_item),
				       p_new_packet_offset->packet_offset,
				       p_new_packet_offset->num_packets ,
				       p_new_packet_offset->packet_time);
#endif

    switch (m_security_state)
    {
	/* YB TODO: check fireup sequence: can we RequestRange right after first
	   set packet number? */
	case E_SECURITY_STATE_READING_IN_RANGE:
	    /* ignore, unless it is the first new packet offset
	       or after buffer emptying - then call MetaSetPlaybackNumber
	       (for mdi performance, needed before asking range) and
	       MetaRequestPlaybackRange from mdi */
	    if(m_prepare_new_packet_offset)
	    {
		ApplyNewPacketOffset(&p_new_packet_offset->packet_offset,
				     p_new_packet_offset->num_packets,
				     &p_new_packet_offset->packet_time);
	    }
	    break;

	case E_SECURITY_STATE_WAIT_RANGE:
	case E_SECURITY_STATE_WAIT_DATA_READ:
	case E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ:
	    /*
	       should not be the first new packet offset -
	       we can therefore ignore
	    */
	    MS_ASSERT(!m_prepare_new_packet_offset);
	    break;

	case E_SECURITY_STATE_INVALID:
	case E_SECURITY_STATE_LAST:
	    XDEBUG_ERR1_1("Event NewPacketOffset occurred at invalid state: %s",
			  SecurityStateToString(m_security_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::HandleRangeNotifyEvent()
/*!<
  \Description: Handle an event of range notification from the mdi
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRangeNotifyEvent");

    MS_STATUS ms_status = MS_STATUS_OK;
    SECURITY_RANGE pushed_header_range;
    XI64           first_packet_time ;
    XI64           end_packet_time ;
    SECURITY_RANGE stalled_range;


    XDEBUG_TRACE2_1("Event RangeNotify occurred at state: %s",
		    SecurityStateToString(m_security_state));

    /* Sanity check: verify the currently played data, if any, is still in the
       active range, as boundaries might have been shortened!!
       (this function sums data in the pushed_headers FIFO) */
    if (CalcNewRangeToRequest(NULL, &pushed_header_range , &first_packet_time , &end_packet_time))
    {
	if (IsInActiveRange(&pushed_header_range) != XTRUE)
	{
	    XDEBUG_WARN1_8("PLAYING OUT OF RANGE, "
			   "pushed range=[(%ld:%lu)->(%ld:%lu)] "
			   "active range=[(%ld, %lu)->(%ld, %lu)].",
			   MSUTILS::XI64Hi(&pushed_header_range.low),
			   MSUTILS::XI64Low(&pushed_header_range.low),
			   MSUTILS::XI64Hi(&pushed_header_range.high),
			   MSUTILS::XI64Low(&pushed_header_range.high),
			   MSUTILS::XI64Hi(&m_active_range.low),
			   MSUTILS::XI64Low(&m_active_range.low),
			   MSUTILS::XI64Hi(&m_active_range.high),
			   MSUTILS::XI64Low(&m_active_range.high));

	    /* in fusion, there is a MDI problem that new polarity events take long time to
	       reach MS. Therefore it is possible that we will get a new range notification
	       that trims the currently played range (x->inf) to (x->y), while we already
	       streamed content after y
	    */
#ifndef IGNORE_PLAYING_OUT_OF_RANGE
	    MS_ASSERT_ZERO("ERROR! PLAYING OUT OF RANGE (maybe as a result of"
			   "a range update). This shouldn't have happened!!");
#endif
	}
    }

    switch (m_security_state)
    {
	case E_SECURITY_STATE_READING_IN_RANGE:
	case E_SECURITY_STATE_WAIT_DATA_READ:
	    /* nothing special to do. */
	    break;

	case E_SECURITY_STATE_WAIT_RANGE:
	    /* sanity check - stalled header was saved */
	    if(m_has_stalled_read == XFALSE)
	    {
		MS_ASSERT_ZERO("stalled header to be sent missing");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }

	    /* get range of current read_needed header in order to calculate 
	       if the read needed can be passed or not */
	    GetRangeFromHeader(&m_stalled_read.header, &stalled_range);
	    
	    /* check if the new range notify include the stalled range. if not trigger a RNN */
	    if(XI64GR(&m_active_range.low, &stalled_range.low) || 
	       XI64GR(&stalled_range.low, &m_active_range.high) )
	    {
		XDEBUG_WARN1_8("-MS_SCR_STALLED- the new active range doesn't free the stall - request for range again! , "
			       "stalled range=[(%ld:%lu)->(%ld:%lu)] "
			       "active range=[(%ld, %lu)->(%ld, %lu)].",
			       MSUTILS::XI64Hi(&stalled_range.low),
			       MSUTILS::XI64Low(&stalled_range.low),
			       MSUTILS::XI64Hi(&stalled_range.high),
			       MSUTILS::XI64Low(&stalled_range.high),
			       MSUTILS::XI64Hi(&m_active_range.low), 
			       MSUTILS::XI64Low(&m_active_range.low),
			       MSUTILS::XI64Hi(&m_active_range.high), 
			       MSUTILS::XI64Low(&m_active_range.high));
		
		RequestRange(&m_stalled_read);
	    }
	    
	    /* invalidate m_stalled_read.
	       NOTE: not doing memset of zeroes to stalled_read after sending
	       read needed, as on the context of the readneeded we might receive
	       a new read needed which is not in range, resulting in memset overriding
	       the new stalled read. invalidate has_stalled_read instead */
	    m_has_stalled_read = XFALSE;
	    
	    /* push as mush as possible from the stalled read needed */
	    PushMaximumAllowed(&m_stalled_read);
	    break;
	    
	case E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ:
	    /* range received - now waiting for data was read */
	    /* NOTE: It is possible that this range does not contain the
	       range needed by the second part of the stalled ReadNeeded,
	       or will contain only part of it. In this case, we will
	       do another cycle in the fsm */
	    SecurityFsmChangeState(E_SECURITY_STATE_WAIT_DATA_READ);
	    break;

	case E_SECURITY_STATE_INVALID:
	case E_SECURITY_STATE_LAST:
	    XDEBUG_ERR1_1("Event RangeNotify occurred at invalid state: %s",
			  SecurityStateToString(m_security_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	m_p_item->FatalError(ms_status);
	/* YB TODO: should we return error? */
    }
    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::RequestRange(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed)
/*!<
  \Description: Request all needed range in the current situation.
  if there a read needed that arrived (may be a new one, or a previously stalled
  one), take it into consideration
  \Parameters:
  \- p_read_needed : pointer to the information describing the ReadNeeded, if
  there is one, or NULL if none.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestRange");
    SECURITY_RANGE range_to_request; /* range to request from MDI */
    XI64 num_packets_to_request=ms_zero64; /* requested range length in packets */
    XI64 first_packet_time;
    XI64 last_packet_time;
#if !defined(FUSION_MDI)
    ITEM_VARIABLE  item_var;
    /* get MD context from item */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);
#endif
    /* calculate the new range to request, and whether a range
       should be requested. (always requesting range, except if no read needed
       and no pushed headers at all) */
    if (CalcNewRangeToRequest(p_read_needed,
			      &range_to_request ,
			      &first_packet_time ,
			      &last_packet_time))
    {
	/* calculating number of packets to request */
	if(XI64GE(&range_to_request.high, &range_to_request.low))
	{
	    XI64Sub(&num_packets_to_request,
		    &range_to_request.high,
		    &range_to_request.low);
	    /* number of packets includes first and last packets */
	    XI64Add(&num_packets_to_request,
		    &num_packets_to_request,
		    &ms_one64);
	}
	else
	{
	    /* sanity check of calculation high >= low */
	    if(! XI64Equal(&range_to_request.high, &range_to_request.low))
	    {
		MS_ASSERT_ZERO("inconsistency: wrong range to request. "
			       "Was security filter reset properly?");
		m_p_item->FatalError(MS_STATUS_ERROR);
	    }
	}

#if defined(FUSION_MDI)

	XDEBUG_TRACE1_4("-MS_SCR_REQ_RANGE-"
			" MetaRequestPlaybackRange: range_start=(%ld:%lu),"
			" length=(%ld:%lu)",
			MSUTILS::XI64Hi(&range_to_request.low),
			MSUTILS::XI64Low(&range_to_request.low),
			MSUTILS::XI64Hi(&num_packets_to_request),
			MSUTILS::XI64Low(&num_packets_to_request));

	RANGE_MGR_SERVER_RangeNeededNow(&m_range_mgr_server,
					RetrieveMainComponentPid(m_p_item),
					range_to_request.low,
					range_to_request.high,
					first_packet_time,
					last_packet_time);
#else /* FUSION_MDI */

	/* @hack - YB: do not request range, while the range is included in the
	   range requested as a result of NewPacketOffset.
	   It is an ugly temp workaround for macroblocks seen in smooth rewind
	   when starting from smooth forward at EOF */
	if(XBOOLIFY(IS_CONTAINED(&range_to_request, &m_new_packet_offset_range)))
	{
	    XDEBUG_TRACE1_4("Do not RequestRange yet, as included in "
			    "new_packet_offset_range (%ld:%lu)->(%ld:%lu)",
			    MSUTILS::XI64Hi(&m_new_packet_offset_range.low),
			    MSUTILS::XI64Low(&m_new_packet_offset_range.low),
			    MSUTILS::XI64Hi(&m_new_packet_offset_range.high),
			    MSUTILS::XI64Low(&m_new_packet_offset_range.high));
	}
	else /* not in new packet offset */
	{
	    XDEBUG_TRACE1_4("-MS_SCR_REQ_RANGE-"
			    " MetaRequestPlaybackRange: range_start=(%ld:%lu),"
			    " length=(%ld:%lu)",
			    MSUTILS::XI64Hi(&range_to_request.low),
			    MSUTILS::XI64Low(&range_to_request.low),
			    MSUTILS::XI64Hi(&num_packets_to_request),
			    MSUTILS::XI64Low(&num_packets_to_request));

	    /*  first time we need more than new packet offst range,
		request range, and invalidate the new_packet_offset_range */
	    m_new_packet_offset_range.low = ms_max64;
	    m_new_packet_offset_range.high = ms_max64;

	    /* request the calculated range from mdi */
	    MDI_SERVER_MetaRequestPlaybackRange(
		MdiRequestRangeComplete,
		this, /* user data */
		item_var.u.metadata_context.context,
		range_to_request.low, /* range start */
		num_packets_to_request); /* length of range */

	} /* check new packet offset */

#endif /* FUSION_MDI */

    } /* CalcNewRangeToRequest */
#if defined(FUSION_MDI)
    else
    {
	XDEBUG_TRACE1_2("-MS_SCR_REQ_RANGE- calling RangeNeededNow "
			"(for notifying progress): range_start=(%ld:%lu).",
			MSUTILS::XI64Hi(&m_last_read_needed_packet),
			MSUTILS::XI64Low(&m_last_read_needed_packet));

	/* Note: passing range in which low and high are the same packet and time
	   start and end is the same. Should be ok.
	*/
	RANGE_MGR_SERVER_RangeNeededNow(&m_range_mgr_server,
					RetrieveMainComponentPid(m_p_item),
					m_last_read_needed_packet,
					m_last_read_needed_packet,
					m_last_read_needed_end_time,
					m_last_read_needed_end_time);
    }
#endif
    return;
}

/*------------------*/
/* Helper Functions */
/*------------------*/

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::PushMaximumAllowed(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Push as much as possible for the current header.
  If all the data in the header is in the active range - will push all of it
  If only some of the data is in the active range - push the first part
  If none of the data is in the active range - don't push and wait for range

  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PushMaximumAllowed");

    MS_STATUS ms_status = MS_STATUS_OK;
    XI64 split_point_64; /* split point of a ReadNeeded partially in range */
    XULONG split_point = 0;
    SECURITY_RANGE read_needed_range;
    SECURITY_RANGE overlapping_range;
    DEST_PUSH_READ_NEEDED_INFO read_needed_part_to_be_sent;
    const DEST_PUSH_READ_NEEDED_INFO *p_to_be_sent=NULL;
    /* TBD: this variable is needed only because MSUTILS_SplitHeader is not
       splitting the read pointers too. Therefore after splitting the original
       header when we call SplitBufferInfoInHeader, original header was already
       changed, and can't be used */
    DEST_PUSH_READ_NEEDED_INFO read_needed_original;


    /* get range of current read_needed header in order to calculate
       if the read needed can be passed or not */
    GetRangeFromHeader(&p_info->header, &read_needed_range);

    /* A. If ReadNeeded is in range - pass it on as is
       B. if completely not in range - should be stalled until it is
       C. If partially not in range (only first part is) -
       split ReadNeeded, send first part and stall 2nd part */
    if(IsInActiveRange(&read_needed_range))
    {
	/* ReadNeeded can be passed as is */
	p_to_be_sent = p_info;

	/*
	  we are back again in the active range.
	*/
	SecurityFsmChangeState(E_SECURITY_STATE_READING_IN_RANGE);
    }
    else
    {
	/* ReadNeeded can NOT be passed as is */

	XDEBUG_WARN2_4("Read needed has to be"
		       " stalled because not in range."
		       " active range=[(%ld, %lu)->(%ld, %lu)].",
		       MSUTILS::XI64Hi(&m_active_range.low),
		       MSUTILS::XI64Low(&m_active_range.low),
		       MSUTILS::XI64Hi(&m_active_range.high),
		       MSUTILS::XI64Low(&m_active_range.high));

	XDEBUG_WARN2_1("header=%s",
		       MSUTILS::HeaderToString(&p_info->header));


	/* check that the overlapping part is the first part.
	   If it is NOT, then consider the whole read needed as not
	   in range (so we won't stream data in the wrong order) */
	if( CheckIfFirstPartInRange(&read_needed_range,
				    &overlapping_range) == XTRUE)
	{
	    /* calculate the split point in packet number and
	       where to store each part of the split ReadNeeded */
	    split_point_64 = overlapping_range.high;
	    /* split point is one packet after end of overlapping range */
	    XI64Add(&split_point_64, &split_point_64, &ms_one64);
	    XDEBUG_TRACE2_2("split point in abs packets is: (%ld, %lu)",
			    MSUTILS::XI64Hi(&split_point_64),
			    MSUTILS::XI64Low(&split_point_64));

	    /* substracting the first packet number of the header,
	       for getting split point relative to header beginning */
	    XI64Sub(&split_point_64,
		    &split_point_64,
		    &p_info->header.first_packet_number);

	    /* calculate split point in bytes from header's beginning */
	    split_point = MSUTILS::XI64Low(&split_point_64);
	    MS_ASSERT(MSUTILS::XI64Hi(&split_point_64) == 0);

	    split_point *= m_p_item->GetPacketSize();
	    /* adding garbage bytes */
	    split_point += p_info->header.garbage_bytes_before;

	    /* store original header info, because when header comes
	       from the stalled_read, MSUTILS_SplitHeader is changing
	       it (and still needed for SplitBufferInfoInHeader) */
	    read_needed_original = *p_info;

	    /* split the header to 2 headers, first one to be passed;
	       second one to be stored until range is received and
	       data was read received on first part */
	    MSUTILS::SplitHeader(
		&p_info->header,
		m_p_item->GetPacketSize(),
		split_point,
		&read_needed_part_to_be_sent.header, /* 1st part, to be sent */
		&m_stalled_read.header); /* 2nd part, to be stored */

	    XDEBUG_TRACE1_1("-MS_SCR_SPLIT- split headers are: first part=%s",
			    MSUTILS::HeaderToString(
				&read_needed_part_to_be_sent.header));
	    XDEBUG_TRACE1_1("-MS_SCR_SPLIT- split headers are: second part=%s",
			    MSUTILS::HeaderToString(
				&m_stalled_read.header));

	    /* update all the buffer info (num bytes, auxiliary data) of the
	       two parts of the header */
	    SplitBufferInfoInHeader(
		&read_needed_original.header,
		split_point,
		&read_needed_part_to_be_sent.header, /* 1st part, to be sent */
		&m_stalled_read.header); /* 2nd part, to be stored */

	    /* update the correct part of the ReadNeeded to be sent */
	    p_to_be_sent = &read_needed_part_to_be_sent;

	    /* NOTE: ignore should_consume_all_data (currently not used) */

	    /* switching to state in which we will be waiting both for
	       a range and for a DataWasRead on the first part */
	    SecurityFsmChangeState(E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ);
	}
	else
	{
	    /* copy stalled read so it can be sent when new range comes */
	    m_stalled_read = *p_info;

	    /* switching to wait for range state */
	    SecurityFsmChangeState(E_SECURITY_STATE_WAIT_RANGE);
	}

	/* mark that we have a pending read needed  */
	m_has_stalled_read = XTRUE;
    }


    /* send read needed (or part of it) if possible */
    if(p_to_be_sent != NULL)
    {
	XDEBUG_TRACE2_1("adding header to pushed_headers hfifo: %s",
			MSUTILS::HeaderToString(&p_to_be_sent->header));

	/* add header to pushed headers */
	ms_status = m_pushed_headers.AddHeader(&p_to_be_sent->header);
	/* sanity check: header addition was ok */
	if (ms_status != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("add header to pushed_headers failed");
	    m_p_item->FatalError(ms_status);
	}

	/* get total number of bytes already pushed */
	XDEBUG_TRACE2_2("after addition, pushed_headers contain: "
			"%lu bytes, in %d headers",
			m_pushed_headers.GetTotalNumOfBytes(),
			m_pushed_headers.GetNumHeaders());

	/* Send onward the read needed */
	SendReadNeeded(p_to_be_sent);
    }
}
/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::SplitBufferInfoInHeader(_in_ const DEST_CONTENT_HEADER  *p_header,
				     _in_ XULONG                     split_point,
				     _out_ DEST_CONTENT_HEADER       *p_begin,
				     _out_ DEST_CONTENT_HEADER       *p_end)
/*!<
  \Description: complements the work of MSUTILS_SplitHeaders. This functions
  updates the buffer info (read pointers, auxiliary data, etc), according to
  the split point, given 2 parts of the already spliced header.

  NOTE: Temporary function. Should be removed when MSUTILS_SplitHeaders
  will split also the read pointers (currently ignored)

  \Parameters:
  \- p_header: pointer to original dest content header
  \- split_point: the offset, in bytes, from the beginning of original header
  (including garbage bytes before), where the split should be
  \- p_begin: pointer to the first part of the original header, after beining
  split by MSUTILS_SplitHeaders
  \- p_end: pointer to the second part of the original header, after beining
  split by MSUTILS_SplitHeaders
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplitBufferInfoInHeader");
    XULONG diff=0;

    /* argument checks assert that pointers aren't null */
    MS_ASSERT((p_header!=XNULL) &&
	      ((p_begin != XNULL) || (p_end != XNULL)));

    XDEBUG_TRACE3_2("IN split_point = %d, header = %s", split_point,
		    MSUTILS::HeaderToString(p_header));

    /* make sure split point is inside the header */
    MS_ASSERT(split_point < DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header));

    /* if all the data is contained in the first chunk */
    if (split_point <= p_header->num_bytes)
    {
	/* update p_begin to contain only part of the first chunk, no aux */
	p_begin->p_src = p_header->p_src;
	p_begin->num_bytes = split_point;
	p_begin->p_src_aux = NULL;
	p_begin->num_bytes_aux = 0u;

	if(split_point != p_header->num_bytes)
	{
	    /* update p_end to contain part of first chunk, and original aux */
	    p_end->p_src = p_header->p_src + split_point;
	    p_end->num_bytes = p_header->num_bytes - split_point;
	    p_end->p_src_aux = p_header->p_src_aux;
	    p_end->num_bytes_aux = p_header->num_bytes_aux;
	}
	else /* split exactly at end of buffer: p_end will be exactly aux */
	{
	    /* update p_end to contain original aux as first chunk, and no aux*/
	    p_end->p_src = p_header->p_src_aux;
	    p_end->num_bytes = p_header->num_bytes_aux;
	    p_end->p_src_aux = NULL;
	    p_end->num_bytes_aux = 0u;
	}
    }
    else /* data is partly in the first chunk and partly in aux */
    {
	diff = split_point - p_header->num_bytes;

	/* update p_begin to contain all the first chunk, and part of aux */
	p_begin->p_src = p_header->p_src;
	p_begin->num_bytes = p_header->num_bytes;
	p_begin->p_src_aux = p_header->p_src_aux;
	p_begin->num_bytes_aux = diff;

	/* update p_end to contain the remaining part of original aux */
	p_end->p_src = p_header->p_src_aux + diff;
	p_end->num_bytes = p_header->num_bytes_aux - diff;
	p_end->p_src_aux = NULL;
	p_end->num_bytes_aux = 0u;
    }

    MS_ASSERT((p_begin->num_bytes + p_begin->num_bytes_aux) ==
	      (p_begin->packet_bytes_data +
	       p_begin->garbage_bytes_before +
	       p_begin->garbage_bytes_after));

    MS_ASSERT((p_end->num_bytes + p_end->num_bytes_aux) ==
	      (p_end->packet_bytes_data +
	       p_end->garbage_bytes_before +
	       p_end->garbage_bytes_after));


    XDEBUG_TRACE1_4("Original header pointers: p_src=%lu num_bytes=%lu "
		    "p_src_aux=%lu, num_bytes_aux=%lu",
		    p_header->p_src, p_header->num_bytes,
		    p_header->p_src_aux, p_header->num_bytes_aux);

    XDEBUG_TRACE1_4("first part of spliced header's pointers: p_src=%lu num_bytes=%lu "
		    "p_src_aux=%lu, num_bytes_aux=%lu",
		    p_begin->p_src, p_begin->num_bytes,
		    p_begin->p_src_aux, p_begin->num_bytes_aux);

    XDEBUG_TRACE1_4("second part of spliced header's pointers: p_src=%lu num_bytes=%lu "
		    "p_src_aux=%lu, num_bytes_aux=%lu",
		    p_end->p_src, p_end->num_bytes,
		    p_end->p_src_aux, p_end->num_bytes_aux);
    return;
}
/*---------------------------------------------------------------------------*/
XBOOL SECURITY_FILTER::CheckIfFirstPartInRange(_in_  SECURITY_RANGE   *p_read_needed_range,
				      _out_ SECURITY_RANGE   *p_first_part)
/*!<
  \Description: if the first part of the read needed is in range, returns true
  and the corresponding first part
  \Parameters:
  \- p_read_needed_range: pointer to the range of the current read_needed
  \- p_overlapping range: if returns XTRUE, will hold the first part of the
  read needed which is in range
  \Returns: XTRUE if if the first part of the read needed is in range
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CheckIfFirstPartInRange");
    SECURITY_RANGE overlapping_range;
    XBOOL is_first_part_in_range = XFALSE;

    /* sanity check */
    MS_ASSERT(p_first_part != NULL);

    XDEBUG_TRACE1_4("Range from header: [(%ld, %lu)->(%ld, %lu)].",
		    MSUTILS::XI64Hi(&p_read_needed_range->low),
		    MSUTILS::XI64Low(&p_read_needed_range->low),
		    MSUTILS::XI64Hi(&p_read_needed_range->high),
		    MSUTILS::XI64Low(&p_read_needed_range->high));

    if(GetConvergenceWithActiveRange(p_read_needed_range,
				     &overlapping_range))
    {
	/* if beginning of the read needed is in range -
	   we can pass this part onward, */
	if(XI64Equal(&p_read_needed_range->low, &overlapping_range.low))
	{
	    is_first_part_in_range = XTRUE;
	    *p_first_part = overlapping_range;
	}
	else
	{
	    /* in this case, part of the read needed is in range, but it is
	       not the beginning. We consider it as if all the read needed is not
	       in range, as we can not split it a pass a part of it onwards.
	       It can happen in normal scenario if we do set position, to a place
	       a bit behind the current playing position. Otherwise, if this happen
	       it should be checked why */
	    XDEBUG_WARN2_0("ReadNeeded partially in range, but in the wrong "
			   "order. Can happen after SetPosition. Or when "
			   "IFrames overlap. Otherwise, should be checked why");
	}
    }

    return is_first_part_in_range;
}

/*---------------------------------------------------------------------------*/
XBOOL SECURITY_FILTER::GetConvergenceWithActiveRange(_in_  const SECURITY_RANGE   *p_read_needed_range,
					    _out_ SECURITY_RANGE   *p_overlapping_range)
/*!<
  \Description: if there is an overlap (convergence) between the active range
  and the read_needed, returns XTRUE and the corresponding overlapping range.
  \Parameters:
  \- p_read_needed_range: pointer to the range of the current read_needed
  \- p_overlapping range: if returning XTRUE, will hold the corresponding
  overlapping range between the active range and the read needed
  \Returns: XTRUE if there is an overlap (convergence) between the active range
  and the read_needed, XFALSE otherwise
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetConvergenceWithActiveRange");
    XBOOL convergence_found = XFALSE;

    /* sanity check */
    MS_ASSERT(p_overlapping_range != NULL);

    XDEBUG_TRACE1_4("Range from header: [(%ld, %lu)->(%ld, %lu)].",
		    MSUTILS::XI64Hi(&p_read_needed_range->low),
		    MSUTILS::XI64Low(&p_read_needed_range->low),
		    MSUTILS::XI64Hi(&p_read_needed_range->high),
		    MSUTILS::XI64Low(&p_read_needed_range->high));

    /* if there's no convergence between active range and read needed -
       return false */
    if((XI64GR(&p_read_needed_range->low, &m_active_range.high)) ||
       (XI64GR(&m_active_range.low, &p_read_needed_range->high)))
    {
	XDEBUG_TRACE3_0("no convergence between active range and read needed");
    }
    else
    {
	/* read needed and active range are converging */
	convergence_found = XTRUE;
	/* get the convergence start point:
	   MAX(read_needed.low, active_range.low) */
	if(XI64GR(&m_active_range.low, &p_read_needed_range->low))
	{
	    p_overlapping_range->low = m_active_range.low;
	}
	else
	{
	    p_overlapping_range->low = p_read_needed_range->low;
	}
	/* get the convergence end point:
	   MIN(read_needed.high, active_range.high) */
	if(XI64GR(&p_read_needed_range->high, &m_active_range.high))
	{
	    p_overlapping_range->high = m_active_range.high;
	}
	else
	{
	    p_overlapping_range->high = p_read_needed_range->high;
	}

	XDEBUG_TRACE1_4("Overlapping range is: [(%ld, %lu)->(%ld, %lu)].",
			MSUTILS::XI64Hi(&p_overlapping_range->low),
			MSUTILS::XI64Low(&p_overlapping_range->low),
			MSUTILS::XI64Hi(&p_overlapping_range->high),
			MSUTILS::XI64Low(&p_overlapping_range->high));
    }

    return convergence_found;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::GetRangeFromHeader(_in_  const DEST_CONTENT_HEADER *p_header,
				_out_ SECURITY_RANGE            *p_range)
/*!<
  \Description: Extract the requested range from a read_needed header.
  \Parameters:
  \- p_header: pointer to the read_needed header
  \- p_range: will hold the range, ignored if is XNULL
  \Returns: MS_STATUS_OK if all went well, MS_STATUS_ERROR otherwise
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetRangeFromHeader");
    XULONG num_packets;
    XI64 num_packets64;

    unsigned int packet_size = m_p_item->GetPacketSize();
    memset(p_range, 0, sizeof(*p_range));

    MS_ASSERT(packet_size != 0);

    if(packet_size!=0)
    {
	num_packets = p_header->packet_bytes_data / packet_size;
    }
    else
    {
	XDEBUG_TRACE1_0("packet size equals to zero !!! return ");
	return;
    }

    /* check if packet byte data divide by packet size */
    if((p_header->packet_bytes_data % packet_size) != 0)
    {
	/* if does not divide, add one to compensate for rounding down */
	num_packets++;
    }

    XI64SetLong(&num_packets64, 0, num_packets);

    if (p_range)
    {
	p_range->low = p_header->first_packet_number;
	XI64Add(&p_range->high, &p_range->low, &num_packets64);
	/* substract one, as packets start with p_range->low */
	/* e.g. if p_range->low is 0 and there are 10 packets of data
	   p_range->high is 9 [and not 10] */
	XI64Sub(&p_range->high, &p_range->high, &ms_one64);
    }

    return;
}


/*---------------------------------------------------------------------------*/
XBOOL SECURITY_FILTER::CalcNewRangeToRequest(
    _in_  const DEST_PUSH_READ_NEEDED_INFO *p_read_needed,
    _out_ SECURITY_RANGE   *p_range,
    _out_ XI64             *p_first_packet_time ,
    _out_ XI64             *p_end_packet_time)
/*!<
  \Description: Calculate the new range to request from the MDI.

  The range will be from the lowest packet in the pushed headers (data that was
  pushed but not yet consumed by demux) and current ReadNeeded, if there are any.

  \Parameters:
  \- p_read_needed: pointer to the current read_needed, or NULL if no read_needed
  \- p_range: will hold the new range to request
  \Returns: XTRUE - if there is need to request range, XFALSE otherwise
  (only if there is no data pushed and no read needed)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalcNewRangeToRequest");
    MS_STATUS ms_status = MS_STATUS_OK;
    DEST_CONTENT_HEADER header; /*iterates over pushed_headers,to find min/max */
    SECURITY_RANGE header_range; /* range of the current header */
    int i = 0;
    int num_headers = 0; /* total number  of headers in hfifo */
    SECURITY_RANGE read_needed_range; /* if read_needed exists, holds its range*/
    XBOOL range_should_be_requested = XTRUE;

    /* sanity check */
    MS_ASSERT(p_range != NULL);


    /* if there is a read needed, get the range it needs */
    if (p_read_needed)
    {
	/* get range of current read_needed header */
	GetRangeFromHeader(&p_read_needed->header, &read_needed_range);

	XDEBUG_TRACE1_4("Range from header: [(%ld, %lu)->(%ld, %lu)].",
			MSUTILS::XI64Hi(&read_needed_range.low),
			MSUTILS::XI64Low(&read_needed_range.low),
			MSUTILS::XI64Hi(&read_needed_range.high),
			MSUTILS::XI64Low(&read_needed_range.high));
    }

    /* if hfifo is empty, range to request is the range in this read needed */
    num_headers = m_pushed_headers.GetNumHeaders();
    if(num_headers == 0)
    {
	if(p_read_needed != NULL)
	{
	    p_range->low = read_needed_range.low;
	    p_range->high = read_needed_range.high;
	    *p_first_packet_time = p_read_needed->header.first_packet_time_stamp;
	    *p_end_packet_time = p_read_needed->header.last_packet_time_stamp;
	}
	else
	{
	    /* if there's no read needed and no pushed headers, no range
	       to request. Can happen when we want to request a range after
	       DataWasRead, and we found ourselves with no read needed and
	       no pushed headers */
	    range_should_be_requested = XFALSE;
	}
    }
    else
    {
	/* hfifo is not empty, calculate the range according to read needed
	   and hfifo (min and max packet numbers needed) */

	/* returning range to be requested */

	if(p_read_needed != NULL)
	{
	    /* first, starting with the values of the read needed */
	    p_range->low  = read_needed_range.low;
	    p_range->high = read_needed_range.high;
	    *p_first_packet_time = p_read_needed->header.first_packet_time_stamp;
	    *p_end_packet_time = p_read_needed->header.last_packet_time_stamp;
	}
	else
	{
	    /* if no read needed, will take min and max of pushed
	       headers */
	    p_range->low  = ms_max64;
	    p_range->high = ms_zero64;
	}

	/* now iterating over all previous headers, to find min and
	   max needed range */
	for(i = 0; i < num_headers; ++i)
	{
	    ms_status = m_pushed_headers.GetHeader(i, &header);

	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* get first and last packet of current header */
	    GetRangeFromHeader(&header, &header_range);

	    XDEBUG_TRACE2_5("header: [(%ld, %lu)->(%ld, %lu)]. "
			    "debug info: packet_bytes_data=%lu",
			    MSUTILS::XI64Hi(&header.first_packet_number),
			    MSUTILS::XI64Low(&header.first_packet_number),
			    MSUTILS::XI64Hi(&header_range.high),
			    MSUTILS::XI64Low(&header_range.high),
			    header.packet_bytes_data);

	    /* saving the minimum and maximum of all headers */
	    if(XI64GR(&p_range->low, &header.first_packet_number))
	    {
		p_range->low = header.first_packet_number;
		*p_first_packet_time = header.first_packet_time_stamp;
	    }
	    if(XI64GR(&header_range.high, &p_range->high))
	    {
		p_range->high = header_range.high;
		*p_end_packet_time = header.last_packet_time_stamp;
	    }
	}
    }

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("Error getting header from security's pushed_headers hfifo");
	m_p_item->FatalError(MS_STATUS_ERROR);
    }
    else
    {
	if(range_should_be_requested)
	{
	    XDEBUG_TRACE2_4("Range to Request: [(%ld, %lu)->(%ld, %lu)]",
			    MSUTILS::XI64Hi(&p_range->low), MSUTILS::XI64Low(&p_range->low),
			    MSUTILS::XI64Hi(&p_range->high), MSUTILS::XI64Low(&p_range->high));
	}
	else
	{
	    XDEBUG_TRACE2_0("No need to request range (no data).");
	}
    }
    return range_should_be_requested;
}

/*---------------------------------------------------------------------------*/
XBOOL SECURITY_FILTER::IsInActiveRange(_in_ const SECURITY_RANGE  *p_range)
/*!<
  \Description: Returns true if this range is included in the active range, i.e.
  the given range is contained in the applied key periods
  \Parameters:
  \- p_range: pointer to the range
  \Returns: XTRUE if is in the active range, XFALSE otherwise
  \*---------------------------------------------------------------------------*/
{
    return XBOOLIFY(IS_CONTAINED(p_range, &m_active_range));
}

/*---------------------------------------------------------------------------*/
XBOOL SECURITY_FILTER::IsInfinite(_in_ const SECURITY_RANGE   *p_range)
/*!<
  \Description: Returns true if this range in infinitely long, meaning that the
  stream is not scrambled at all.
  \Parameters:
  \- p_range: pointer to the range
  \Returns: XTRUE if is infinite, XFALSE otherwise
  \*---------------------------------------------------------------------------*/
{
    XI64 difference;
    XI64Sub(&difference, &p_range->high, &p_range->low);
    return XI64Equal(&difference, &ms_max64);
}




/* registered notification functions to mdi events */
/*---------------------------------------------------------------------------*/



#if defined(FUSION_MDI)
/**
 * @brief noitficatio of a ranges boundaries to play
 *
 * @param user_data
 * @param start_packet
 * @param end_packet
 *
 * @temporal synchronous, immediate
 */
void SECURITY_FILTER::RangeSrvRangeNotify(_in_  void               *p_user_data,
				 _in_  MS_PACKET_NUMBER    start_packet,
				 _in_  MS_PACKET_NUMBER    end_packet)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RangeSrvRangeNotify");
    MS_STATUS            ms_status = MS_STATUS_OK ;
    ITEM * 		 p_item ;
    SECURITY_FILTER     *p_security ;

    RANGE_MGR_SERVER    *range_mgr_server =
	(RANGE_MGR_SERVER*)p_user_data;

    p_item = ITEM_MGR::GetItemByXcon(range_mgr_server->connection_hndl);

    if (p_item == NULL)
    {
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }

    /* get security filter of item */
    p_security = (SECURITY_FILTER*)p_item->GetFilter(E_MS_FILTER_TYPE_SECURITY);

    MS_ASSERT(p_security != NULL);

    /* print that range arrived.
       If we were previously stalled - print it as warn */
    if( (p_security->m_security_state == E_SECURITY_STATE_WAIT_RANGE) ||
	(p_security->m_security_state == E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ))
    {
	XDEBUG_WARN1_4("-MS_SCR_ACTIVE_RANGE- start_packet = (%ld, %lu)"
			" end_packet = (%ld, %lu).",
			MSUTILS::XI64Hi(&start_packet), MSUTILS::XI64Low(&start_packet),
			MSUTILS::XI64Hi(&end_packet),   MSUTILS::XI64Low(&end_packet));
    }
    else
    {
	XDEBUG_TRACE1_4("-MS_SCR_ACTIVE_RANGE- start_packet = (%ld, %lu)"
			" end_packet = (%ld, %lu).",
			MSUTILS::XI64Hi(&start_packet), MSUTILS::XI64Low(&start_packet),
			MSUTILS::XI64Hi(&end_packet),   MSUTILS::XI64Low(&end_packet));
    }

    p_security->RangeUpdate(start_packet, end_packet);

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("failed to notify new range.");
    }
    return;
}


/**
 * @brief reset notification from range manager server that the
 *        ranges has been reseted.
 *
 * @param p_item -  pointer to item
 *
 * @temporal synchronous, immediate
 */
void SECURITY_FILTER::RangeSrvResetNofity(_in_  void   *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RangeSrvResetNofity");
    MS_STATUS            		 ms_status = MS_STATUS_OK ;
    SECURITY_FILTER     		*p_security ;
    ITEM * 		 		 p_item;
    SECURITY_OPERATION_DONE_CALLBACK 	 callback ;

    RANGE_MGR_SERVER    *range_mgr_server =
	(RANGE_MGR_SERVER*)p_user_data;

    p_item = ITEM_MGR::GetItemByXcon(range_mgr_server->connection_hndl);

    if (p_item == NULL)
    {
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }

    /* get security filter of item */
    p_security = (SECURITY_FILTER*)p_item->GetFilter(E_MS_FILTER_TYPE_SECURITY);

    MS_ASSERT(p_security != NULL);

    if(p_security->m_current_operation_callback == NULL)
    {
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    XDEBUG_TRACE1_0("activate Reset notification callback");

    callback = p_security->m_current_operation_callback;
    /*Make sure you set the pointer to NULL before calling the callback.*/
    p_security->m_current_operation_callback = NULL;

    /*
       The security need to discard its active range after calling to
       range manager reset.
       Otherwise, it will attempt to play a range that was reset in the range
       manager, and assert.
       As the security is now waiting for async response from range_mgr_server
       before continue (actually the 'halt' is made in transition controller).
       , we know security can't play anything until the reset callback arrives.

       Note:
       initialize security range to [infinity:infinity], i.e. - no active range.
    */
    if(!IsInfinite(&p_security->m_active_range))
    {
	p_security->m_active_range.low  = ms_max64;
	p_security->m_active_range.high = ms_max64;
    }

    callback(p_item,ms_status) ;

XDEBUG_EXIT_POINT:

    if(ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to notify reset completed.");
    }
    return;
}
/*---------------------------------------------------------------------------*/
uint16_t SECURITY_FILTER::RetrieveMainComponentPid(ITEM       *p_item)
/*!<
  \Description: retrieves video pid from item. if unavailable, tries audio.
                if both unavailable, returns ITEM_INVALID_PID
  \Parameters:
  \- p_item : pointer to item
  \Returns: pid
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RetrieveMainComponentPid");

    uint16_t         main_component_pid = ITEM_INVALID_PID;
    ITEM_VARIABLE    item_var;


    p_item->GetVariable(
		     E_ITEM_VAR_TYPE_VIDEO_PID,
		     &item_var);
    if (item_var.u.video_pid.pid != ITEM_INVALID_PID)
    {
	main_component_pid = item_var.u.video_pid.pid;
    }
    else
    {
	p_item->GetVariable(
			 E_ITEM_VAR_TYPE_AUDIO_PID,
			 &item_var);
	if (item_var.u.audio_pid.pid != ITEM_INVALID_PID)
	{
	    main_component_pid = item_var.u.audio_pid.pid;
	}
    }

    XDEBUG_TRACE3_1("using PID %04X", main_component_pid);
    if (main_component_pid == ITEM_INVALID_PID)
    {
	XDEBUG_WARN1_0("no video or audio PIDs availble");
    }
    return main_component_pid;
}
/* jobs */
/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::HandleOpenMsmRangeFusionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_MSM_RANGE_FUSION job
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenMsmRangeFusionJob");

    SECURITY_FILTER *p_security = (SECURITY_FILTER*)p_user_data;


    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_OPEN_MSM_RANGE_FUSION);


    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE1_0(" send message to range_mgr_server , session OPENED ");
	    /* assuming the stream is clear until mdi will say differently */
	    p_security->SecurityFsmChangeState(E_SECURITY_STATE_READING_IN_RANGE);

	    RANGE_MGR_SERVER_OpenPlayback(&p_security->m_range_mgr_server ,
					  p_security->m_p_item->GetXconnection(),
					  (void*)p_security,
					  OpenPlaybackSessionComplete);
	    break;

	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE1_0(" send message to range_mgr_server , session CLOSED ");
	    RANGE_MGR_SERVER_ClosePlayback(&p_security->m_range_mgr_server ,
					   (void*) p_security,
					   ClosePlaybackSessionComplete);

	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
void SECURITY_FILTER::OpenPlaybackSessionComplete(
    void *                 user_data,
    MS_STATUS              ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OpenPlaybackSessionComplete");

    SECURITY_FILTER *p_security = (SECURITY_FILTER*)user_data;

    MS_ASSERT(ms_status == MS_STATUS_OK);

    p_security->m_p_item->JobDone(
		 (uint32_t)MS_JOB_ID_OPEN_MSM_RANGE_FUSION,
		 ms_status);
}

void SECURITY_FILTER::ClosePlaybackSessionComplete(
    void *                 user_data,
    MS_STATUS              ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClosePlaybackSessionComplete");

    SECURITY_FILTER *p_security = (SECURITY_FILTER*)user_data;

    MS_ASSERT(ms_status == MS_STATUS_OK);

    p_security->m_p_item->JobUndone((uint32_t)MS_JOB_ID_OPEN_MSM_RANGE_FUSION) ;
}


#else    /* LEGACY MDI */

void SECURITY_FILTER::MetaRangeNotify (_in_ META_CONTEXT     context_handle,
			      _in_ META_PACKET_NUM  start_packet,
			      _in_ META_PACKET_NUM  end_packet,
			      _in_ META_PACKET_NUM  current_packet,
			      _in_ META_TIME	    current_time)
/*!<
  \Description: Callback function called by MDI to notify that a range is ready.
  \Parameters:
  \- see meta_rpl.h
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MetaRangeNotify");
    ITEM            *p_item;
    SECURITY_FILTER *p_security = NULL;
    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_9("-MS_SCR_ACTIVE_RANGE- context = %lu,"
		    " start_packet = (%ld, %lu)"
		    " end_packet = (%ld, %lu), current_packet = (%ld, %lu)"
		    " current_time = (%ld, %lu)", context_handle,
		    MSUTILS::XI64Hi(&start_packet),   MSUTILS::XI64Low(&start_packet),
		    MSUTILS::XI64Hi(&end_packet),     MSUTILS::XI64Low(&end_packet),
		    MSUTILS::XI64Hi(&current_packet), MSUTILS::XI64Low(&current_packet),
		    MSUTILS::XI64Hi(&current_time),   MSUTILS::XI64Low(&current_time));

    p_item = ITEM_MGR::GetItemByMDContext(context_handle);
    if(p_item == NULL)
    {
	XDEBUG_ERR2_0("received mdi range for non-existing item");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    /* get security filter of item */
    p_security = (SECURITY_FILTER*)p_item->GetFilter(E_MS_FILTER_TYPE_SECURITY);
    
    /* Fix copied manually from "HN on Evolution/ MOR " development stream into transcoding stream. 
       When "HN for evoution" is delivered to main and we rebase transcoding stream to that version,
       we can remove this comment after doing the merge. */

/*     MS_ASSERT(p_security != NULL); */
    
    /* It is now possible (since migrating the HN feature to Evolution) that security filter is initiated (MDI-callbacks were registered) - e.g. for the sake of 
       local-playback in Evolution, but in the current chain - the security filter is not included (NULL), e.g. in playback_to_net chain.
       Hence, it is legal that _security is NULL (position_tracker is used instead) and we just ignores the notification from MDI. */
    if (p_security != NULL)
      {
	p_security->RangeUpdate(start_packet, end_packet);
      }
    else
      {
	XDEBUG_TRACE1_0("No security filter in this chain. ignoring MDI notification");
      }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("error when handling notifyRange event");
    }
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::MetaPmtNotify   (_in_ META_CONTEXT    context_handle,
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
    SECURITY_FILTER *p_security;
    DEST_CMD        command;
    ITEM_EVENT      item_event;

    XDEBUG_TRACE2_3("context = %lu, start_packet64 = (%ld, %lu)", context_handle,
		    MSUTILS::XI64Hi(&start_packet64),   MSUTILS::XI64Low(&start_packet64));

    if (p_item != XNULL)     /* such an item does exist */
    {
	p_security = (SECURITY_FILTER*)p_item->GetFilter(E_MS_FILTER_TYPE_SECURITY);

    /* Fix copied manually from "HN on Evolution/ MOR " development stream into transcoding stream. 
       When "HN for evoution" is delivered to main and we rebase transcoding stream to that version,
       we can remove this comment after doing the merge. */

	/* MS_ASSERT(p_security != NULL); */

	/* It is now possible (since migrating the HN feature to Evolution) that security filter is initiated (MDI-callbacks were registered) - e.g. for the sake of 
	      local-playback in Evolution, but in the current chain - the security filter is not included (NULL), e.g. in playback_to_net chain.
	      Hence, it is legal that _security is NULL (position_tracker is used instead) and we just ignores the notification from MDI. */
	if (p_security == NULL)
	  {
	    XDEBUG_TRACE1_0("No security filter in this chain. ignoring MDI notification");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	  }


	XDEBUG_TRACE2_5("p_security = %p, size = %d, p_data = %p, "
			"packet_num = (%ld, %lu)",
			p_security, data_length, p_pmt_data,
			MSUTILS::XI64Hi(&start_packet64), MSUTILS::XI64Low(&start_packet64));

	/* send notification to the user via item */
	item_event.type = E_ITEM_EVENT_TYPE_PMT;
	item_event.u.pmt.size = data_length;
	item_event.u.pmt.data = p_pmt_data;
	item_event.u.pmt.p_start_packet_num = &start_packet64;
	p_security->m_p_item->RaiseEvent(&item_event);

	/* send command downstream to network client */
	command.tag = E_DEST_CMD_SEND_PMT_DATA;
	command.data.send_pmt_data.p_data = p_pmt_data;
	command.data.send_pmt_data.length = data_length;
	command.data.send_pmt_data.start_packet64 = start_packet64;

	p_security->m_p_attached_dest->Command(p_security, &command);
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
void SECURITY_FILTER::MetaPlayErrorNotify (_in_ META_CONTEXT	context_handle,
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
void SECURITY_FILTER::MdiRequestRangeComplete(_in_   void *user_data,
				     _in_   const MDI_SERVER_INFO *p_info)
/*!<
  \Description: Notifies that range has been requested from the MDI
  \Parameters:
  \- user_data :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiRequestRangeComplete");
    SECURITY_FILTER *p_security = (SECURITY_FILTER*)user_data;

    XDEBUG_TRACE3_2("p_item = %p, ms_meta_status = %d", p_security->m_p_item,
		    p_info->ms_meta_status);

    if (p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_2("failed to request range from metadata: p_item = %p, "
		      "ms_meta_status = %s", p_security->m_p_item,
		      MsMetaStatusToString(p_info->ms_meta_status));
	p_security->m_p_item->FatalError(MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }
    return;
}
/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::MdiReportSpeedComplete(_in_   void *user_data,
				    _in_   const MDI_SERVER_INFO *p_info)
/*!<
  \Description: callback functions after new speed was reported to mdi.
  used only to report fatal error upon error coming from mdi
  \Parameters:
  \- user_data: pointer to security filter
  \- p_info: returned MDI server info
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiReportSpeedComplete");
    SECURITY_FILTER *p_security = (SECURITY_FILTER*)user_data;

    XDEBUG_TRACE3_2("p_item = %p, ms_meta_status = %d", p_security->m_p_item,
		    p_info->ms_meta_status);

    if (p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_2("failed to report speed to metadata: p_item = %p, "
		      "ms_meta_status = %s", p_security->m_p_item,
		      MsMetaStatusToString(p_info->ms_meta_status));
	p_security->m_p_item->FatalError(MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }
    return;
}

#endif /* LEGACY MDI */

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::MdiSetPacketNumberComplete(_in_ void  *user_data,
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
    SECURITY_FILTER *p_security = (SECURITY_FILTER*)user_data;

    XDEBUG_TRACE3_2("p_item = %p, ms_meta_status = %s", p_security->m_p_item,
		    MsMetaStatusToString(p_info->ms_meta_status));

    if (p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_2("failed to set playback packet number to metadata. "
		      "p_item = %p, ms_meta_status = %s",
		      p_security->m_p_item, MsMetaStatusToString(p_info->ms_meta_status));
	MS_ASSERT_ZERO("MdiSetPacketNumberComplete - mdi returned error status");
	p_security->m_p_item->FatalError(MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }
    return;
}


/**
 * @brief Update the range boundires.
 *        only make few prints and send event to FSM.
 * @param start_packet  start packet to update
 * @param end_packet    end packet to update
 *
 * @temporal synchronous, immediate
 */
void SECURITY_FILTER::RangeUpdate(MS_PACKET_NUMBER    start_packet ,
		    MS_PACKET_NUMBER    end_packet )
{
    XDEBUG_DEFINE_FUNC_INFO("RangeUpdate");

    SECURITY_RANGE  new_range;
    SECURITY_EVENT  event;

    /* checking whether passing from clear to scrambled */
    if(IsInfinite(&m_active_range))
    {
	new_range.low = start_packet;
	new_range.high = end_packet;

	if(! IsInfinite(&new_range))
	{
	    XDEBUG_WARN1_0("********************");
	    XDEBUG_WARN1_0("* SCRAMBLED STREAM *");
	    XDEBUG_WARN1_0("********************");
	    XDEBUG_WARN1_0("(or near live close to recording start)");
	}
	else
	{
	    /* normally, mdi does not notify again a range it has already
	       notified. Warn on such behavior though not affecting MS */
	    XDEBUG_WARN1_0("received infinite range once more. "
			   "should it happen?");
	}
    }


    /* update the currently applied range in discrambler */
    m_active_range.low  = start_packet;
    m_active_range.high = end_packet;

    /* setup event */
    event.tag = E_SECURITY_EVENT_TAG_RANGE_NOTIFY;
    /* send event to fsm */
    SecurityFsm(&event);

    return;
}

/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::HandlePrepareSecurityQueuesJob(uint32_t        job_id,
					    JOB_OPERATION   operation,
					    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SECURITY_PREPARE_QUEUE job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_SECURITY_PREPARE_QUEUE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareSecurityQueuesJob");

    SECURITY_FILTER *p_security = (SECURITY_FILTER*)p_user_data;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(job_id == MS_JOB_ID_SECURITY_PREPARE_QUEUE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* initialize pushed_headers hfifo */
	    ms_status = p_security->m_pushed_headers.InitPacketSize(p_security->m_p_item->GetPacketSize());
	    /* notify job was done */
	    p_security->m_p_item->JobDone(
			 (uint32_t)MS_JOB_ID_SECURITY_PREPARE_QUEUE,
			 ms_status);
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* disable pushed_headers hfifo */
	    p_security->m_pushed_headers.TermPacketSize();
	    /* notify job was undone */
	    p_security->m_p_item->JobUndone((uint32_t)MS_JOB_ID_SECURITY_PREPARE_QUEUE);

	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    return;
}


#if !defined(FUSION_MDI)

void SECURITY_FILTER::HandleSetPacketSizeJob(
    uint32_t        job_id,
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

    SECURITY_FILTER *p_security = (SECURITY_FILTER*)p_user_data;
    const char* p_file_name;
    ITEM_VARIABLE item_variable;

    MS_ASSERT(job_id == MS_JOB_ID_SET_PACKET_SIZE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* get src file name */
	    p_security->m_p_item->GetVariable(
			     E_ITEM_VAR_TYPE_SOURCE_FILE_NAME,
			     &item_variable);
            p_file_name = item_variable.u.source_file.p_name;

	    MDI_SERVER_GetStreamInfo(
		GetStreamInfoCallback,
		p_security,
		(META_FILE_DIR)p_file_name);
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

#define RESORT_TO_TC_CFG_ON_FAILURE
/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::GetStreamInfoCallback (
    _in_   void *		   user_data,
    _in_   const MDI_SERVER_INFO   *p_info)
/*!<
  \Description: Callback to the MDI_SERVER_GetStreamInfo request.
  \Parameters:
  \- user_data: the meta manager filter that issued the request.
  \- p_info: information from MDI server that contains the results.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetStreamInfoCallback");

    SECURITY_FILTER *p_security = (SECURITY_FILTER*)user_data;
    MS_STATUS        status = MS_STATUS_OK;

    if ((p_info->ms_meta_status == MS_META_SUCCESS) &&
	(p_info->u.get_stream_info_data.ms_status == MS_STATUS_OK))
    {
	/*
	   set the packet size if it was not set yet - or if it was already set
	   check that it is the same
	*/
	if (!p_security->m_p_item->HasPacketSize())
	{
	    p_security->m_p_item->SetPacketSize(p_info->u.get_stream_info_data.packet_size);
	}
	else
	{
	    MS_ASSERT(p_security->m_p_item->GetPacketSize() ==
		      p_info->u.get_stream_info_data.packet_size);
	}
    }
    else /* error from metadata */
    {
	/* if packet size was also not set by client - we have a problem */
	if (!p_security->m_p_item->HasPacketSize())
	{
	    XDEBUG_ERR1_2("failed to retrieve packet size. "
			  "p_item = %p, ms_meta_status = %s",
			  p_security->m_p_item,
			  MsMetaStatusToString(p_info->ms_meta_status));

	    MS_ASSERT_ZERO("Could not retrieve packet size from metadata "
			   "Also packet size not supplied by client. "
			   "Cannot continue");
	    XERR_RAISE(status,
		       MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
	}
    }

XDEBUG_EXIT_POINT:
    /* notify item that we finished */
    p_security->m_p_item->JobDone(
		 (uint32_t)MS_JOB_ID_SET_PACKET_SIZE,
		 status);
}
/*---------------------------------------------------------------------------*/
void SECURITY_FILTER::HandleOpenMsmRangeFusionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_MSM_RANGE_FUSION job
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenMsmRangeFusionJob");

    SECURITY_FILTER *p_security = (SECURITY_FILTER*)p_user_data;

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_OPEN_MSM_RANGE_FUSION);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE1_0("Doing nothing on MS_JOB_ID_OPEN_MSM_RANGE_FUSION");
	    p_security->m_p_item->JobDone(
			 (uint32_t)MS_JOB_ID_OPEN_MSM_RANGE_FUSION,
			 MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE1_0("UNDoing nothing on MS_JOB_ID_OPEN_MSM_RANGE_FUSION");
	    p_security->m_p_item->JobUndone((uint32_t)MS_JOB_ID_OPEN_MSM_RANGE_FUSION);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

#endif  /* !defined(FUSION_MDI) */

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *SECURITY_FILTER::SecurityStateToString(_in_ SECURITY_STATE security_state)
/*!<
  \Description: returns a string representation of the SECURITY_STATE
  \Parameters:
  \- security_state: a SECURITY_STATE
  \Returns: a string matching the security_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SecurityStateToString");
    switch(security_state)
    {
	case E_SECURITY_STATE_INVALID:
	    return "E_SECURITY_STATE_INVALID";
	case E_SECURITY_STATE_READING_IN_RANGE:
	    return "E_SECURITY_STATE_READING_IN_RANGE";
	case E_SECURITY_STATE_WAIT_RANGE:
	    return "E_SECURITY_STATE_WAIT_RANGE";
	case E_SECURITY_STATE_WAIT_DATA_READ:
	    return "E_SECURITY_STATE_WAIT_DATA_READ";
	case E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ:
	    return "E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ";
	case E_SECURITY_STATE_LAST:
	    return "E_SECURITY_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid SECURITY_STATE to print");
    return "Illegal SECURITY_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
const char *SECURITY_FILTER::SecurityEventToString(_in_ SECURITY_EVENT_TAG security_event_tag)
/*!<
  \Description: returns a string representation of the SECURITY_EVENT_TAG
  \Parameters:
  \- security_event_tag: a SECURITY_EVENT_TAG
  \Returns: a string matching the security_event_tag
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SecurityEventToString");

    switch(security_event_tag)
    {
	case E_SECURITY_EVENT_TAG_INVALID:
	    return "E_SECURITY_EVENT_TAG_INVALID";
	case E_SECURITY_EVENT_TAG_DATA_WAS_READ:
	    return "E_SECURITY_EVENT_TAG_DATA_WAS_READ";
	case E_SECURITY_EVENT_TAG_READ_NEEDED:
	    return "E_SECURITY_EVENT_TAG_READ_NEEDED";
	case E_SECURITY_EVENT_TAG_CANCEL_READ_NEEDED:
	    return "E_SECURITY_EVENT_TAG_CANCEL_READ_NEEDED";
	case E_SECURITY_EVENT_TAG_NEW_PACKET_OFFSET:
	    return "E_SECURITY_EVENT_TAG_NEW_PACKET_OFFSET";
	case E_SECURITY_EVENT_TAG_RANGE_NOTIFY:
	    return "E_SECURITY_EVENT_TAG_RANGE_NOTIFY";
	case E_SECURITY_EVENT_TAG_LAST:
	    return "E_SECURITY_EVENT_TAG_LAST";
    }
    MS_ASSERT_ZERO("Invalid SECURITY_EVENT_TAG to print");
    return "Illegal SECURITY_EVENT_TAG";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1) */


