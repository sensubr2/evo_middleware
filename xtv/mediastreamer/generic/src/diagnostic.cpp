/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This filter implements Src_Push and Dest_Push
interfaces. It functions as a diagnostic filter

===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stddef.h>

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "ms_utils.hpp" /* for MSUTILS_HeaderToString and xi64 constants */
#include "ms_types.h"
}
#include "item.hpp"
#include "graphs.h"
extern "C" {
#include "config_mgr.h"
} // extern "C"

#include "diagnostic.hpp"

using namespace MSCPP;
/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define NUM_BITS_IN_BYTE 8

/*****************************************************************************\
\Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DIAGNOSTIC_FILE_ID, "DIAGNOSTIC");

/*****************************************************************************\
\Variables
\*****************************************************************************/

XLONG 	DIAGNOSTIC_FILTER::EdgeNotificationDelay; /* after EdgeNotificationDelay timeout,
					  print error that we didn't recive Edge */
XLONG 	DIAGNOSTIC_FILTER::InjectionBitrateRefreshTimeout; /* check the injection bitrate every timeout */
XLONG 	DIAGNOSTIC_FILTER::InjectionBitrateWarnValue; /* if injection bitrate > InjectionBitrateWarnValue print error */
XLONG 	DIAGNOSTIC_FILTER::StreamingMonitorTimeout ; /* timeout (in ms) to indicate streaming is stuck */
XLONG 	DIAGNOSTIC_FILTER::StreamingMonitorBuffThresholdPercentage ; /* buffer threshold (percentage) to indicate streaming is stuck */

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/



/*===========================================================================*/
MS_STATUS DIAGNOSTIC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DIAGNOSTIC_Init");

    XDEBUG_TRACE1_0("");

   /* register job handlers */
    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_DIAGNOSTIC_START_TIMEOUT,
				  E_MS_FILTER_TYPE_DIAGNOSTIC,
				  HandleStartDiagnosticTimeoutJob);

    return LoadConfiguration();
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DIAGNOSTIC_Term");
    XDEBUG_TRACE1_0("DIAGNOSTIC terminates ");
}

/*===========================================================================*/
MS_STATUS DIAGNOSTIC_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
DIAGNOSTIC_FILTER::DIAGNOSTIC_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DIAGNOSTIC_Construct");

    XDEBUG_TRACE3_1("IN this= %p\n", this);

    m_type = E_MS_FILTER_TYPE_DIAGNOSTIC;

    /* save pointer to item */
    m_p_item = p_item;

    /* construct the needed timer */
    m_wait_edge_notification_timer.Construct(
	WaitEdgeNotificationTimerTick,
	this);

    m_injection_bitrate_timer.Construct(
	InjectionBitrateTimerTick,
	this);

    m_should_set_injection_timer = XTRUE;

    m_num_injected_bytes = 0;

    /* init streaming monitor parameters */
    memset(&m_streaming_monitor, 0, sizeof(m_streaming_monitor));

    m_streaming_monitor.timer.Construct(
	StreamingMonitorTimerTick,
	this);
}

  /*===========================================================================*/
DIAGNOSTIC_FILTER::~DIAGNOSTIC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("DIAGNOSTIC_Destruct");

    XDEBUG_TRACE3_1("this= %p\n", this);

    /* destruct the timers (if needed, cancel them first) */
    if (m_wait_edge_notification_timer.IsSet())
    {
	m_wait_edge_notification_timer.Cancel();
    }
    m_wait_edge_notification_timer.~TIMER();

    if (m_injection_bitrate_timer.IsSet())
    {
	m_injection_bitrate_timer.Cancel();
    }
    m_injection_bitrate_timer.~TIMER();

    if (m_streaming_monitor.timer.IsSet())
    {
	m_streaming_monitor.timer.Cancel();
    }
    m_streaming_monitor.timer.~TIMER();

    return;
}


/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
void DIAGNOSTIC_FILTER::AttachFilter(_in_ ITEM        *p_item,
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
void DIAGNOSTIC_FILTER::DetachFilter(_in_ ITEM                *p_item,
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
MS_FILTER *DIAGNOSTIC_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DIAGNOSTIC_FILTER::GetDest   (ITEM         *p_item)
{
    /* XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); */

     /* XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item); */
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void DIAGNOSTIC_FILTER::Command(_in_ CMD       *p_cmd)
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
void DIAGNOSTIC_FILTER::AttachDest(_in_ ITEM         *p_item,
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
void DIAGNOSTIC_FILTER::DetachDest(_in_ ITEM          *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_1("IN p_item = 0x%x\n", p_item);

    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DIAGNOSTIC_FILTER::SrcPushCast2Filter()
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
void DIAGNOSTIC_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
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

    /* all commands are passed on to source */
    m_p_attached_src->Command(this, p_command);

    switch(p_command->tag)
    {
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    /* got the edge notification, cancel the timer, if needed */
	    if (m_wait_edge_notification_timer.IsSet())
	    {
		m_wait_edge_notification_timer.Cancel();
		XDEBUG_TRACE3_0("got finished_consuming_data in the expected time");
	    }

	    break;
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	    /* nothing to be done besides passing them on */
	    break;

	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_FRAME_DECODED:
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


/*---------------------------------------------------------------------------*/
void DIAGNOSTIC_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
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
	    MS_ASSERT_ZERO("Invalid query in DIAGNOSTIC");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void DIAGNOSTIC_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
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
void DIAGNOSTIC_FILTER::DataWasRead(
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
    XDEBUG_TRACE3_0("");
 
   /* streaming monitor updates */
    if (m_streaming_monitor.is_on)  
    {
	/* 1. update monitor parameters */
	m_streaming_monitor.last_opr = E_DIAG_STREAMING_OP_DWR;
	if (p_info->processing_done)
	{ 
	    XDEBUG_TRACE2_0("-MS_DIAGNOSTIC- streaming monitor : receive DataWasRead with processing_done");
	    m_streaming_monitor.left_bytes_to_complete = 0;
	}
	else
	{
	    if (p_info->bytes_read > m_streaming_monitor.left_bytes_to_complete)
	    {
		XDEBUG_ERR1_3("-MS_DIAGNOSTIC- xcon=%d: streaming monitor bug? p_info->bytes_read = %d , left_bytes_to_complete = %d",
			      m_p_item->GetXconnection(), p_info->bytes_read, m_streaming_monitor.left_bytes_to_complete);
		MS_ASSERT(p_info->bytes_read <= m_streaming_monitor.left_bytes_to_complete);
	    }
	    m_streaming_monitor.left_bytes_to_complete -= p_info->bytes_read;
	}

	/* 2. update timer */
	if (m_speed != 0)
	{
	    if (m_streaming_monitor.timer.IsSet())
	    {	
		/* reach EOF (both BP and CDI) - end timer */
		if ((m_streaming_monitor.is_eof) 
		    && (!m_streaming_monitor.left_bytes_to_complete)) 
		{
		    XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: end timer (EOF)");
		    m_streaming_monitor.timer.Cancel();
		}
		else /* streaming is still expected - reset timer */ 
		{
		    XDEBUG_TRACE3_0("-MS_DIAGNOSTIC- streaming monitor: reset timer");
		    m_streaming_monitor.timer.Cancel();
		    m_streaming_monitor.timer.Set(StreamingMonitorTimeout);
		}
	    }
	    else /* timer wasn't set */
	    { 
		MS_ASSERT_ZERO("-MS_DIAGNOSTIC- streaming monitor bug? receive DataWasRead but timer wasn't set");
	    }
	}
    }
    m_p_attached_src->DataWasRead(this,
				  ms_status,
				  p_info);
}

/*---------------------------------------------------------------------------*/
void DIAGNOSTIC_FILTER::EmptyBuffersDone(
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
void DIAGNOSTIC_FILTER::AttachSource(_in_ ITEM           *p_item,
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
void DIAGNOSTIC_FILTER::DetachSource(_in_ ITEM            *p_item)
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
MS_FILTER *DIAGNOSTIC_FILTER::DestPushCast2Filter()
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
void DIAGNOSTIC_FILTER::Command(_in_  MS_SRC_PUSH      *p_caller,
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
	    XDEBUG_TRACE3_1("new speed command reached diagnostic filter to speed %d",
			   p_command->data.set_speed_data.speed );
	    /* if needed can save the new strategy */
	    /* reset all saved info */
	    ClearInfo();
	    UpdateStreamingMonitorTimer(m_speed, p_command->data.set_speed_data.speed);
	    m_speed = p_command->data.set_speed_data.speed;
	    break;
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:    
	    if (m_streaming_monitor.is_on)
	    {
		XDEBUG_TRACE2_0("-MS_DIAGNOSTIC- streaming monitor : receive SRC_REACHED_EDGE_OF_FILE command");
		m_streaming_monitor.is_eof = true;
		if (m_streaming_monitor.timer.IsSet())
		{
		    /* CDI also reached EOF - end timer */
		    if (m_streaming_monitor.left_bytes_to_complete == 0)
		    {
			XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: end timer (EOF)");
			m_streaming_monitor.timer.Cancel();
		    }
		}
	    }
	    break;
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG: 
	case E_DEST_CMD_STREAMING_MODE:
	    /* ignore */
	    break;

	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_STEP_IFRAME:
	    MS_ASSERT_ZERO("Not supported");
	    break;

	case E_DEST_CMD_SEND_PMT_DATA:
	    /* ignore */
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void DIAGNOSTIC_FILTER::QueryProp(_in_ MS_SRC_PUSH    *p_caller,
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
void DIAGNOSTIC_FILTER::ReadNeeded(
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
    bool is_read_after_eof = false;
    XDEBUG_DEFINE_FUNC_INFO("DestPushReadNeeded");

    XDEBUG_TRACE3_2("header pointer = %p  header=%s",
		    &p_info->header, MSUTILS::HeaderToString(&p_info->header));

    /* if reached edge of file and playback speed isn't 0(PAUSE) */
    if (DESTINATION_HEADER_IS_FILE_DONE(p_info->header) && (m_speed != 0))
    {
#ifdef ENABLE_DYNAMIC
	/* Check if this is a substitution connection or not (by checking ITEM params)
	 * as for substitution connections (on top of playback connections) we may not get cleared
	 * up for a long time (until the next substitution is triggered) so the edge timer can
	 * fire spuriously and confuse the logging. */
	if (m_p_item->GetParams()->is_substitution == XFALSE)
#endif
	{
	    /* set timer to edge notifiation - we expect the edge notification to arrive before the timer tick.
	       the timer will be cancel when we get the FINISHED_CONSUMING_DATA command
	       or when speed / position change or when there is a new injection*/
	    XDEBUG_TRACE3_0("TIMER_Set to wait_edge_notification_timer");
	    if (m_wait_edge_notification_timer.IsSet())
	    {
		XDEBUG_TRACE3_0("RE-SET timer on edge");

		m_wait_edge_notification_timer.Cancel();
	    }
	    m_wait_edge_notification_timer.Set(EdgeNotificationDelay);
	}
    }

    /* if wait_edge_notification_timer is set, and there is new injection, cancel the timer.
       (we got out from the edge scenario by set_position, therefore we can cancel the timer) */
    if (m_wait_edge_notification_timer.IsSet() &&
	!DESTINATION_HEADER_IS_FILE_DONE(p_info->header))
    {
	XDEBUG_TRACE3_0("clear info because there is new injection after waiting for edge notification");
	ClearInfo();
    }

    /* inital check bitrate - if this is the first injection */
    if (m_should_set_injection_timer == XTRUE )
    {
	XDEBUG_TRACE3_0("TIMER_Set to injection_bitrate_timer");
	m_should_set_injection_timer = XFALSE;

	m_injection_bitrate_timer.Set(InjectionBitrateRefreshTimeout);
    }

    XDEBUG_TRACE3_2("adding %d to num_injected_bytes %d",
		    DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header),
		    m_num_injected_bytes);

    m_num_injected_bytes += DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header);

    /* streaming monitor updates */
    if (m_streaming_monitor.is_on)  
    {
	/* 1. update monitor parameters */
	m_streaming_monitor.last_opr = E_DIAG_STREAMING_OP_RN;
	m_streaming_monitor.left_bytes_to_complete += DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header);

	if (m_streaming_monitor.is_eof) /* read after EOF */
	{
            XDEBUG_TRACE2_0("-MS_DIAGNOSTIC- streaming monitor : receive ReadNeeded after EOF");
            is_read_after_eof = true;
	} 
	if (DESTINATION_HEADER_IS_FILE_DONE(p_info->header)) /* EOF */
	{
	    XDEBUG_TRACE2_0("-MS_DIAGNOSTIC- streaming monitor : receive ReadNeeded with EOF flag");
	    m_streaming_monitor.is_eof = true;
	}
	else
	{ 
	    m_streaming_monitor.is_eof = false;
	}

	/* 2. update timer */
	if (m_speed != 0)
	{
	    if (m_streaming_monitor.timer.IsSet())
	    {
		XDEBUG_TRACE3_0("-MS_DIAGNOSTIC- streaming monitor: reset timer");
		m_streaming_monitor.timer.Cancel();
		m_streaming_monitor.timer.Set(StreamingMonitorTimeout);
	    }
	    /* start timer after it was stopped by EOF (in DataWasRead) */
	    else if (is_read_after_eof 
		     && (m_streaming_monitor.left_bytes_to_complete 
			 == DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header)))
	    {
		XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: start timer after EOF");
		m_streaming_monitor.timer.Set(StreamingMonitorTimeout);
	    }
	    else
	    {
		MS_ASSERT_ZERO("-MS_DIAGNOSTIC- streaming monitor bug? receive ReadNeeded (not after EOF) but timer wasn't set");
	    }
	}
    }
    
    XDEBUG_TRACE3_4("pumped header is: first_packet_number=(%ld,%lu), first_packet_time_stamp=%lu, packet_bytes_data=%d",
		    MSUTILS::XI64Hi(&p_info->header.first_packet_number),
		    MSUTILS::XI64Low(&p_info->header.first_packet_number),
		    MSUTILS::XI64Low(&p_info->header.first_packet_time_stamp),
		    p_info->header.packet_bytes_data);
    
    /* pass on the read needed */
    /* passing on must be after handling the data,
       otherwise the header order in the handling is changed */
    m_p_attached_dest->ReadNeeded(this, p_info);

    return;
}

/*---------------------------------------------------------------------------*/
void DIAGNOSTIC_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    m_p_attached_dest->CancelReadNeeded(this);
}

/*---------------------------------------------------------------------------*/
void DIAGNOSTIC_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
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


/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<< other functions >>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS DIAGNOSTIC_FILTER::LoadConfiguration(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS status;

    status = CONFIG_MGR_GetValueSignedInt32("EdgeNotificationDelay",
					    &EdgeNotificationDelay);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EdgeNotificationDelay=%d",
		    EdgeNotificationDelay);

    status = CONFIG_MGR_GetValueSignedInt32("InjectionBitrateRefreshTimeout",
					    &InjectionBitrateRefreshTimeout);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("InjectionBitrateRefreshTimeout=%d",
		    InjectionBitrateRefreshTimeout);

    status = CONFIG_MGR_GetValueSignedInt32("InjectionBitrateWarnValue",
					    &InjectionBitrateWarnValue);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("InjectionBitrateWarnValue=%d",
		    InjectionBitrateWarnValue);

    status = CONFIG_MGR_GetValueSignedInt32("StreamingMonitorTimeout",
					      &StreamingMonitorTimeout);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("StreamingMonitorTimeout=%d",
		    StreamingMonitorTimeout);

    status = CONFIG_MGR_GetValueSignedInt32("StreamingMonitorBuffThresholdPercentage",
					    &StreamingMonitorBuffThresholdPercentage);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("StreamingMonitorBuffThresholdPercentage=%d",
		    StreamingMonitorBuffThresholdPercentage);

XDEBUG_EXIT_POINT:
    return status;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::WaitEdgeNotificationTimerTick(
    _in_ TIMER_EVENT event,
    _in_ void *p_timer_owner)
{
    DIAGNOSTIC_FILTER        *p_diagnostic = (DIAGNOSTIC_FILTER*)p_timer_owner;

    if (event == E_TIMER_EVENT_TICKED)
    {
	p_diagnostic->HandleWaitEdgeNotificationTimerTick();
    }

    return;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::HandleWaitEdgeNotificationTimerTick()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleWaitEdgeNotificationTimerTick"); 

    XDEBUG_ERR1_2("-MS_DIAGNOSTIC- xcon=%d: MS is waiting for edge notification from the driver for %d ms ! "
		  "is there a problem with the drivers ??", m_p_item->GetXconnection(), EdgeNotificationDelay );
    
    /* set the timer again, so we can identify if we got it just a bit late */
    m_wait_edge_notification_timer.Set(EdgeNotificationDelay);
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::InjectionBitrateTimerTick(
    _in_ TIMER_EVENT event,
    _in_ void *p_timer_owner)
{
/*     XDEBUG_DEFINE_FUNC_INFO_STATIC("InjectionBitrateTimerTick"); */

    DIAGNOSTIC_FILTER        *p_diagnostic = (DIAGNOSTIC_FILTER*)p_timer_owner;


    if (event == E_TIMER_EVENT_TICKED)
    {
	p_diagnostic->CheckInjectionBitrate();
	/* prepare for the next time - reset timer & counter*/
	p_diagnostic->m_num_injected_bytes = 0;

	p_diagnostic->m_injection_bitrate_timer.Set(InjectionBitrateRefreshTimeout);
    }

    return;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::StreamingMonitorTimerTick(
    _in_ TIMER_EVENT event,
    _in_ void *p_timer_owner)
{
    DIAGNOSTIC_FILTER   *p_diagnostic = (DIAGNOSTIC_FILTER*)p_timer_owner;

    if (event == E_TIMER_EVENT_TICKED)
    {	
	p_diagnostic->HandleStreamingMonitorTimerTick();
    }
    return;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::HandleStreamingMonitorTimerTick()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStreamingMonitorTimerTick"); 
    ITEM_VARIABLE item_var;
    XLONG         left_by_percent;
   
    XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: timer tick");
	
    /* get buffer size from item (only once) */
    if (m_streaming_monitor.buffer_capacity == 0){
	memset(&item_var, 0, sizeof(item_var));
	XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: get buffer capacity from item ");
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_BUFFER, &item_var);
	MS_ASSERT((item_var.u.buffer.address != XNULL)&&(item_var.u.buffer.size != 0));
	m_streaming_monitor.buffer_capacity = item_var.u.buffer.size;
    }
    /* print monitor info - I split the prints as there was a compilation error with XDEBUG_ERR1_9 */
    left_by_percent = (m_streaming_monitor.left_bytes_to_complete * 100) / m_streaming_monitor.buffer_capacity;
    XDEBUG_WARN1_5("-MS_DIAGNOSTIC- xcon=%d: no streaming for %d ms! last operation was %s, speed is %d, is eof seen = %d. ",
		  m_p_item->GetXconnection(), StreamingMonitorTimeout, DiagStreamingOpToString(m_streaming_monitor.last_opr), 
		  m_speed, m_streaming_monitor.is_eof);
    XDEBUG_WARN1_4("-MS_DIAGNOSTIC- buffer status: buffer capacity = %d, left pumped bytes to complete = %d (by percentage = %d),"
		  " buffer threshold = %d." , m_streaming_monitor.buffer_capacity, m_streaming_monitor.left_bytes_to_complete, 
		  left_by_percent, StreamingMonitorBuffThresholdPercentage); 
    /* give clue about the root cause according to buffer status */
    if ((!m_streaming_monitor.is_eof)
	&& (left_by_percent < StreamingMonitorBuffThresholdPercentage))
    {	
	XDEBUG_WARN1_0("-MS_DIAGNOSTIC- buffer is below threshold - buffering (BP) might be stuck");
    }
    else
    {
	XDEBUG_WARN1_0("-MS_DIAGNOSTIC- buffer is above threshold - pumping (CDI) might be stuck");
    }

    if (m_streaming_monitor.is_on && (m_speed != 0)) /* streaming is still expected */
    {
	m_streaming_monitor.timer.Set(StreamingMonitorTimeout); /* set timeout again */
    }
    else
    {
	MS_ASSERT_ZERO("-MS_DIAGNOSTIC- streaming monitor bug? timer ticked but but streaming is not expected");
    }
    return;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::ClearInfo( )
{
    XDEBUG_DEFINE_FUNC_INFO("ClearInfo");

    /* cancel the timer, if needed */
    if (m_wait_edge_notification_timer.IsSet())
    {
	m_wait_edge_notification_timer.Cancel();
	XDEBUG_TRACE3_0("TIMER_Cancel to wait_edge_notification_timer because clearing info");
    }
    /* check if the bitrate is allready above the warn value.
       when calculate - use the timeout from the config - even if it might be bigger then
       the time that have passed (because the timer hasn't ticket yet*/
    CheckInjectionBitrate();

    /* reset all the params regarding the injection_bitrate_timer
       so after set position/speed we will have fresh counting */
    m_num_injected_bytes = 0;

    /* in next injection we will start counting again. */
    m_should_set_injection_timer = XTRUE;

    /* if timer is set, cancel it */
    if (m_injection_bitrate_timer.IsSet())
    {
	m_injection_bitrate_timer.Cancel();
    }

    return;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::ClearStreamingMonitorInfo( )
{
    m_streaming_monitor.left_bytes_to_complete = 0;
    m_streaming_monitor.is_eof = false;
    m_streaming_monitor.last_opr = E_DIAG_STREAMING_OP_INVALID;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::UpdateStreamingMonitorTimer(XLONG old_speed, XLONG new_speed)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateStreamingMonitorTimer");

   /* streaming monitor updates */
    if (m_streaming_monitor.is_on) 
    {
	XDEBUG_TRACE2_2("-MS_DIAGNOSTIC- streaming monitor: old_speed = %d , new_speed = %d", old_speed, new_speed);
	if ((old_speed != 0)&&(new_speed == 0)) /* pause */
	{
	    if (m_streaming_monitor.timer.IsSet())
	    {
		XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: pause timer");
		m_streaming_monitor.timer.Cancel();
	    }
	    /* already stopped by EOF (in DataWasRead) */
	    else if (m_streaming_monitor.is_eof 
		     && !m_streaming_monitor.left_bytes_to_complete) 
	    {
		XDEBUG_TRACE2_0("-MS_DIAGNOSTIC- streaming monitor: receive pause but timer already stopped by EOF");
	    }
	    else
	    {
		MS_ASSERT_ZERO("-MS_DIAGNOSTIC- streaming monitor bug? receive pause but timer was already stopped");
	    }
	}
	else if ((old_speed == 0)&&(new_speed != 0)) /* resume */
	{
	    if (!m_streaming_monitor.timer.IsSet())
	    {
	       	XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: resume timer");
		m_streaming_monitor.timer.Set(StreamingMonitorTimeout);
	    }
	    else
	    {
		MS_ASSERT_ZERO("-MS_DIAGNOSTIC- streaming monitor bug? receive resume but timer is already set");
	    }
	} /* else (not pause/resume) - streaming continue as before, no change in timer */
    }
    return;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::CheckInjectionBitrate()
{
    XDEBUG_DEFINE_FUNC_INFO("CheckInjectionBitrate");
    XLONG bitrate;

    /* calculate bitrate - switch from bytes to bits*/
    bitrate = (m_num_injected_bytes * NUM_BITS_IN_BYTE )/ InjectionBitrateRefreshTimeout;
    XDEBUG_TRACE3_1("injection_bitrate = %d kbit per sec" ,
		    bitrate);

    /* if the Injection bitrate is bigger then the warn value in the config, print it*/
    if (bitrate > InjectionBitrateWarnValue )
    {
	XDEBUG_ERR1_3("-MS_DIAGNOSTIC- xcon=%d: injection bitrate is %d kbps, which is higher than warn value %d",
		      m_p_item->GetXconnection(), bitrate,
		      InjectionBitrateWarnValue);
    }

    return;
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::HandleStartDiagnosticTimeoutJob(
    uint32_t        job_id, 
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DIAGNOSTIC_START_TIMEOUT job
  \Parameters:
  \- job_id : must be MS_JOB_ID_DIAGNOSTIC_START_TIMEOUT
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartDiagnosticTimeoutJob");
    
    DIAGNOSTIC_FILTER *p_diagnostic = (DIAGNOSTIC_FILTER*)p_user_data;

    MS_ASSERT(job_id == 
		  (uint32_t) MS_JOB_ID_DIAGNOSTIC_START_TIMEOUT);

    switch (operation)
    {
	case E_JOB_OPERATION_DO: /* run command */
	    p_diagnostic->DoStartDiagnosticTimeoutJob();
	    break;

	case E_JOB_OPERATION_UNDO: /* stop command */
	    p_diagnostic->UndoStartDiagnosticTimeoutJob();
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::DoStartDiagnosticTimeoutJob()
{
    XDEBUG_DEFINE_FUNC_INFO("DoStartDiagnosticTimeoutJob");

    /* start streaming monitor */
    m_streaming_monitor.is_on = true;

    /* 1. update monitor parameters */
    ClearStreamingMonitorInfo();

    if (m_streaming_monitor.timer.IsSet())
    {	
	MS_ASSERT_ZERO("-MS_DIAGNOSTIC- streaming monitor bug? receive run command but timer is already set");
    }
    /* 2. update timer */
    if (m_speed != 0)
    {
	XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: start timer");
	m_streaming_monitor.timer.Set(StreamingMonitorTimeout);
    }
    else
    {
	XDEBUG_TRACE2_0("-MS_DIAGNOSTIC- streaming monitor: speed is 0. not starting timer");
    }
    m_p_item->JobDone((uint32_t)MS_JOB_ID_DIAGNOSTIC_START_TIMEOUT, MS_STATUS_OK);
}

/*===========================================================================*/
void DIAGNOSTIC_FILTER::UndoStartDiagnosticTimeoutJob()
{
    XDEBUG_DEFINE_FUNC_INFO("UndoStartDiagnosticTimeoutJob");

    /* stop streaming monitor */
    m_streaming_monitor.is_on = false;
    if (m_streaming_monitor.timer.IsSet()) /* it can be stopped by EOF/pause */
    {	
	XDEBUG_TRACE1_0("-MS_DIAGNOSTIC- streaming monitor: stop timer");
	m_streaming_monitor.timer.Cancel();
    }
    else
    {
	XDEBUG_TRACE2_0("-MS_DIAGNOSTIC- streaming monitor: timer was already stopped");
    }
    m_p_item->JobUndone((uint32_t)MS_JOB_ID_DIAGNOSTIC_START_TIMEOUT);
}

/*===========================================================================*/
const char *DIAGNOSTIC_FILTER::DiagStreamingOpToString(_in_ DIAG_STREAMING_OP diag_stream_opr)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DiagStreamingOpToString");

    switch(diag_stream_opr)
    {
	case E_DIAG_STREAMING_OP_INVALID:
	    return "E_DIAG_STREAMING_OP_INVALID";
 	case E_DIAG_STREAMING_OP_RN:
	    return "E_DIAG_STREAMING_OP_RN";
	case E_DIAG_STREAMING_OP_DWR:
	    return "E_DIAG_STREAMING_OP_DWR";
        case E_DIAG_STREAMING_OP_LAST:
            return "E_DIAG_STREAMING_OP_LAST";
    }

    MS_ASSERT_ZERO("E_DIAG_STREAMING_OP to print");
    return "Illegal E_DIAG_STREAMING_OP";
}

