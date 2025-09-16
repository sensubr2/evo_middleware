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
  VSS last change:    $Author: $    $Date: $    $Modtime: $

  prepare stages:

\*****************************************************************************/

/* #undef  XDEBUG_CONFIG_COMPILE_LEVEL  */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h>

/* project include files */
#include "item.hpp"
#include "ms_common.hpp" /* for MS_StatusToString */
#include "monitor.hpp"
#include "timer.hpp"
extern "C"
{
#include "ms_xdebug.h"
#ifdef ENABLE_PVR /* MDI Server only if PVR enabled */
#include "mdi_server.h"
#endif
}

using namespace MSCPP;
/*****************************************************************************\
  \Definitions
\*****************************************************************************/



/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MONITOR_FILE_ID, "MONITOR");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

MONITOR::MONITOR_CLIENT_DATA        MONITOR::Clients[MAX_MONITOR_CLIENTS];
TIMER                               MONITOR::MonitorsTimer;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


 /*===========================================================================*/
MS_STATUS MONITOR::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MONITOR_Init");

    MS_ASSERT(MS_MAX_NOTIFICATION_TIME_MILLI <= MS_MAX_TIMEOUT);

    memset (Clients, 0, sizeof(Clients));
    MonitorsTimer.Construct(
	MonitorsTimerCallback,
	NULL);
    return (MS_STATUS_OK);
}


/*===========================================================================*/
MS_STATUS MONITOR::StartMonitor(
    _in_ ITEM                           *p_item,
    _in_ XULONG                          monitor_id,
    _in_ const ITEM_MONITOR_REQUEST     *p_monitor_request,
    _in_ MONITOR_UPDATE_TYPE             update_type,
    _in_ XULONG                          chain_poll_msec)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MONITOR_StartMonitor");

    int             i;
    XULONG          current_time = MS_PORT_GetTimeInMilli();
    MS_STATUS       ms_status = MS_STATUS_OK;

    /* @note this debug line used to cause a crash on Hermes platform.
       not sure why... */
    XDEBUG_TRACE1_8("type=%s, min=%d min_defined=%d, max=%d max_defined=%d, data=%u, update_type=%s, poll_msec=%d",
		    ItemMonitorNfyTypeToStr(p_monitor_request->type),
		    p_monitor_request->min_time_between_notifications,
		    p_monitor_request->is_min_time_defined,
		    p_monitor_request->max_time_between_notifications,
		    p_monitor_request->is_max_time_defined,
		    p_monitor_request->u.notify_msec_position_change,
		    (update_type 	     == E_MONITOR_I_WILL_UPDATE_YOU ?
		     "FILTER_UPDATE" : "POLL_CHAIN"),
		    chain_poll_msec);

    /*
      NOTE:
      Type E_MONITOR_POLL_CHAIN_EVERY_X_MSEC is not tested
      Please check code before removing assert
    */
    MS_ASSERT(update_type != E_MONITOR_POLL_CHAIN_EVERY_X_MSEC);

    /* find a free client */
    for (i=0; i<MAX_MONITOR_CLIENTS; ++i)
    {
	if (Clients[i].monitor_id == 0)
	{
	    /* save in params */
	    Clients[i].monitor_id = monitor_id;
	    Clients[i].p_item = p_item;
	    memcpy (&Clients[i].monitor_request,
		    p_monitor_request,
		    sizeof(ITEM_MONITOR_REQUEST));
	    Clients[i].update_type = update_type;
	    Clients[i].chain_poll_msec = chain_poll_msec;
	    Clients[i].last_notification_time_msec = current_time;
	    Clients[i].last_poll_time_msec = current_time;

	    XDEBUG_TRACE1_2("keeping new monitor at %d, monitor_id=%d",
			    i, Clients[i].monitor_id);
	    break;
	}
    }

    /* make sure we found a free place for new client */
    if (i >= MAX_MONITOR_CLIENTS)
    {
	MS_ASSERT_ZERO("TOO MANY MONITOR CLIENTS!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* generate notifications and re-run the timeout */
    HandleMonitorEvents();

XDEBUG_EXIT_POINT:

    /* if start failed (no need to stop), the high-level will generate
       the error notification (MONITOR_STOPPED) is generated be our caller */
    XDEBUG_TRACE1_1("returning status %s", MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}


/*===========================================================================*/
void MONITOR::UpdateStatus(
    _in_ ITEM   *p_item,
    _in_ XBOOL  is_in_packets,
    _in_ XI64   *p_position_packet_number64,
    _in_ XI64   *p_position_bytes64)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MONITOR_UpdateStatus");

    int             i;
    XI64            packet_size64;
    ITEM_VARIABLE   item_variable;
    XBOOL           client_updated = XFALSE;

    /*
      @todo: This function is not really updating a monitor.
      It is checking if it ineed to update any monitor
      associated with an item. Therefore this really needed
      to be a function of item

      @todo: Position should be given in time and not in packets.
      In any case someone in MS is going to make the conversion
      so let's use that conversion. This would also simply
      the monitor code since it would be able to work
      synchronously
    */


    MS_ASSERT(p_item != XNULL);
    /* determine whether this is a data file */
    memset (&item_variable, 0, sizeof(item_variable));
    p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_DATA_FILE,
	&item_variable);

    /* update all monitors of this item with new progress */
    for (i=0; i<MAX_MONITOR_CLIENTS; i++)
    {
	if ((Clients[i].monitor_id != 0) &&
	    (Clients[i].p_item == p_item))
	{
	    if(is_in_packets == XTRUE)
	    {
		/* no packets in data file */
		MS_ASSERT(item_variable.u.is_data_file.result == XFALSE);

		XDEBUG_TRACE3_3("p_item=%p, new position=[%d,%d]",
				p_item,
				MSUTILS::XI64Hi(p_position_packet_number64),
				MSUTILS::XI64Low(p_position_packet_number64));

		if (item_variable.u.is_data_file.result == XFALSE)
		{
		    XI64Set(&Clients[i].latest_progress_in_packets64,
			    p_position_packet_number64);

		    /* Get packet size */
		    XI64SetLong(&packet_size64, 0, 188 /*ITEM_GetPacketSize(p_item)*/);

		    /* calculate latest progress in bytes (instead of packets) */
		    XI64Mul(&Clients[i].latest_progress_in_bytes64,
			    &packet_size64,
			    &Clients[i].latest_progress_in_packets64);
		}
		else
		{
		    XDEBUG_ERR1_0("cannot update monitor by packets for data file");
		}
	    }
	    else /* position update is in bytes */
	    {
		XI64Set(&Clients[i].latest_progress_in_bytes64,
			p_position_bytes64);
		/* if data files - no packet size -
		   don't convert to packets */
		if (item_variable.u.is_data_file.result == XFALSE)
		{
		    /* Get packet size */
		    XI64SetLong(&packet_size64, 0,188 /* ITEM_GetPacketSize(p_item)*/);

		    /* calculate latest progress in packets */
		    XI64Div(&Clients[i].latest_progress_in_packets64,
			    &Clients[i].latest_progress_in_bytes64,
			    &packet_size64);
		}
		else
		{
		    /* sanity: if no packet size, notification can't
		       be in packets, only in bytes */
		    MS_ASSERT(Clients[i].monitor_request.type ==
			      E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES);
		}
	    }

	    /* We updated at least one client */
	    client_updated = XTRUE;
	}
    }

    /*
      if we updated at least one monitor - we need to check
      if there are events to fire
    */
    if (client_updated == XTRUE)
    {
	/* generate notifications if necessary and re-run the timeout */
	HandleMonitorEvents();
    }
}


/*===========================================================================*/
MS_STATUS MONITOR::StopMonitor(
    _in_ XULONG                    monitor_id)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MONITOR_StopMonitor");

    int          i;
    MS_STATUS    ms_status = MS_STATUS_OK;


    /* Billy TBD: with the current design,
       we do not wait till metadata calls are back.
       if we change to item-based monitor memory,
       we'd have to keep a state for MDI calls and wait for them
       to return before we return here.
       This will also complicate the item closure. */
    for (i=0; i<MAX_MONITOR_CLIENTS; ++i)
    {
	if (Clients[i].monitor_id == monitor_id)
	{
	    XDEBUG_TRACE1_1("stopping monitor of id %d", monitor_id);

	    memset (&Clients[i], 0, sizeof(MONITOR_CLIENT_DATA));
	    break;
	}
    }

    if (i >= MAX_MONITOR_CLIENTS)
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    XDEBUG_TRACE1_1("returning status %s", MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}


/**
 * @brief Checks the status of the monitors in handle any events
 * that need to be raised. This is called when:
 * (a) MONITOR_StartMonitor
 * (b) MONITOR_UpdateStatus
 * (c) MonitorsTimerCallback - The callback when the timer expires
 *     for either max time or for polling chains
 *
 * @temporal synchronous, immediate
 */
void MONITOR::HandleMonitorEvents(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleMonitorEvents");

    XULONG   next_event_time = 0xFFFFFFFF;

    /* first cancel the timer, if it is running now */
    if (MonitorsTimer.IsSet())
    {
	MonitorsTimer.Cancel();
    }

    /* process the monitor event that arrived,
       and get the minimum time of the next event.
       Continue as long as next event should be handled
       immediately */

    /* process the event, get the time for next event */
    ProcessMonitorEvents(&next_event_time);

    /* Finally, Next event is not an immediate event -
       Set a timer to the next shortest event */
    XDEBUG_TRACE3_1("setting timer to %lu msec", next_event_time);

    /* check if we need to set a timer at all */
    if (next_event_time < 0xFFFFFFFF)
    {
	/* if timer required, validate that the time
	   doesn't exceed the max timer allowed. If time is
	   gt than the max, we can still set a timer in release-mode, but
	   while debugging this can indicate a garbaged time. */
	MS_ASSERT(next_event_time <= MS_MAX_NOTIFICATION_TIME_MILLI);
	MonitorsTimer.Set(next_event_time);
    }

    return;
}

/**
 * @brief
 * @pre
 *
 * @param next_event_time
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void MONITOR::ProcessMonitorEvents(_out_ XULONG *next_event_time)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ProcessMonitorEvents");

    int             i;
    XBOOL           is_generate_notification = XFALSE;
    XULONG          current_time = MS_PORT_GetTimeInMilli();
    XULONG          client_next_timer ;


    /* loop through clients to see whose timeout has elapsed, or who
       had enough progress to report*/
    for (i=0; i<MAX_MONITOR_CLIENTS; i++)
    {
	/* skip unused entries */
	if (Clients[i].monitor_id == 0)
	{
	    continue;
	}

	MS_ASSERT(Clients[i].p_item != XNULL);

	XDEBUG_TRACE2_5("id=%d, p_item=%p, monitor_type=%s, "
			"latest_progress=[%d,%d]",
			Clients[i].monitor_id,
			Clients[i].p_item,
			ItemMonitorNfyTypeToStr(Clients[i].monitor_request.type),
			MSUTILS::XI64Hi(&Clients[i].latest_progress_in_packets64),
			MSUTILS::XI64Low(&Clients[i].latest_progress_in_packets64));
	XDEBUG_TRACE2_4("last_notification: "
			"time=%d, bytes=[%d,%d], pos=%d",
			Clients[i].last_notification_time_msec,
			MSUTILS::XI64Hi(&Clients[i].last_notification_bytes64),
			MSUTILS::XI64Low(&Clients[i].last_notification_bytes64),
			MSUTILS::XI64Low(&Clients[i].last_notification_position_milli64));

	/* if max has not arrived, check if we progressed enough in order to
	   notify the client */
	if (CheckPollTimeArrived(&Clients[i], current_time) == XTRUE)
	{
	    /* need to update progress/position */
	    PollClient(&Clients[i], current_time);
	}

 	/* check if max time between notification arrived */
 	CheckMaxTimeArrived(&Clients[i], current_time, &is_generate_notification);

	/* if max has not arrived, check if we progressed enough in order to
	   notify the client */
	if (is_generate_notification == XFALSE)
	{
	    CheckProgress(&Clients[i], &is_generate_notification);
	}

	/* if we need to notify the client, according to max time
	   or progress, check if the message should be suppressed
	   according to min time between notifications */
 	if (is_generate_notification == XTRUE)
	{
	    CheckMinTimeArrived(&Clients[i], current_time, &is_generate_notification);
	}

	/* finally, if we got till here and we need to notify - generate
	   the notification to the client */
	if (is_generate_notification == XTRUE)
	{
	    /* generate and send notification for a client, and
	       also update the client's timers. */
	    GenerateNotificationForClient(&Clients[i], current_time, NULL);
	}
	client_next_timer = GetClientNextTimer(&Clients[i], current_time) ;
	/* calculate the new timer for this client */
	*next_event_time = MIN(client_next_timer ,(*next_event_time) );

	/* No reason to have zero time. If timer */
	MS_ASSERT(*next_event_time != 0);

	XDEBUG_TRACE2_2("monitor_id=%lu, next_event_time=%lu", Clients[i].monitor_id, *next_event_time);

    } /* for (i=0; i<MAX_MONITOR_CLIENTS... */

    return;
}

/**
 * @brief Checks if the time to poll the client has arrived.
 * In order to update the current progress/position.
 *
 * @param p_client Pointer to the client
 * @param current_time Now
 *
 * @return True if it is time to poll the client
 *
 * @temporal synchronous, immediate
 * @sa PollClient
 */
XBOOL MONITOR::CheckPollTimeArrived(
    _in_  MONITOR_CLIENT_DATA *p_client,
    _in_  XULONG              current_time)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckPollTimeArrived");

    /* Only relevant for clients that require poll every x msec */
    if (p_client->update_type == E_MONITOR_POLL_CHAIN_EVERY_X_MSEC)
    {
	/* if last poll time is later than current - there
	   is some garbage data in the times... */
	if (current_time < p_client->last_poll_time_msec)
	{
	    MS_ASSERT_ZERO("current time < last_notification_time_msec");
	}
	else
	{
	    if ((current_time - p_client->last_poll_time_msec) >=
		 p_client->chain_poll_msec)
	    {
		XDEBUG_TRACE2_1("poll time arrived for monitor id %d", p_client->monitor_id);
		return XTRUE;
	    }
	}
    }

    return XFALSE;
}

/**
 * @brief Check if max time from last notification has passed for client.
 * @pre
 *
 * @param p_client
 * @param p_is_generate_notification
 *
 * @temporal synchronous, immediate
 * @sa
 */
void MONITOR::CheckMaxTimeArrived(
    _in_  MONITOR_CLIENT_DATA *p_client,
    _in_  XULONG              current_time,
    _out_ XBOOL               *p_is_generate_notification)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckMaxTimeArrived");

    *p_is_generate_notification = XFALSE;

    /* first check that max time is defined. If not, no need to
       generate notification for max time */
    if (p_client->monitor_request.is_max_time_defined == XTRUE)
    {
	/* if last notification time is later than current - there
	   is some garbage data in the times... */
	if (current_time < p_client->last_notification_time_msec)
	{
	    MS_ASSERT_ZERO("current time < last_notification_time_msec");
	}
	else
	{
	    if ((current_time - p_client->last_notification_time_msec) >=
		 p_client->monitor_request.max_time_between_notifications)
	    {
		XDEBUG_TRACE2_1("max time elapsed for monitor id %d", p_client->monitor_id);
		*p_is_generate_notification = XTRUE;
	    }
	}
    }

    return;
}

/**
 * @brief
 * @pre
 *
 * @param p_client
 * @param p_is_generate_notification
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void MONITOR::CheckProgress(
    _in_  MONITOR_CLIENT_DATA *p_client,
    _out_ XBOOL               *p_is_generate_notification)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckProgress");

    *p_is_generate_notification = XFALSE;

    switch (p_client->monitor_request.type)
    {
	case E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES:
	    if (IsBytesProgressedEnough(p_client) == XTRUE)
	    {
		XDEBUG_TRACE2_1("monitor(%lu): progress in bytes crossed threshold", p_client->monitor_id);
		*p_is_generate_notification = XTRUE;
	    }
	    break;

	case E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION:
	    /*
	      @todo: Hopefully the monitor will be updated
	      with the position in time and not in packets.
	      This would make it possible to check
	      if the threshold was crossed without issuing an
	      aysnchronous call
	    */
	    /* if the progress is by position, need to call
	       the MDI asynchronously to convert to time and
	       check the progress */
	    ConvertBytesProgressToTimeProgress(p_client);
	    break;

	case E_ITEM_MONITOR_TYPE_INVALID:
	case E_ITEM_MONITOR_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid monitor type");
	    break;
    }
    return;
}

/**
 * @brief
 * @pre
 *
 * @param p_client
 * @param p_is_generate_notification
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void MONITOR::CheckMinTimeArrived(
    _in_  MONITOR_CLIENT_DATA *p_client,
    _in_  XULONG              current_time,
    _out_ XBOOL               *p_is_generate_notification)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckMinTimeArrived");

    *p_is_generate_notification = XFALSE;

    if (p_client->monitor_request.is_min_time_defined == XTRUE)
    {
	/* if last notification time is later than current - there
	   is some garbage data in the times... */
	if (current_time < p_client->last_notification_time_msec)
	{
	    MS_ASSERT_ZERO("check min: current time < last_notification_time_msec");
	}
	else
	{
	    /* check if minimum time between notifications elapsed */
	    if ((current_time - p_client->last_notification_time_msec) >=
		p_client->monitor_request.min_time_between_notifications)
	    {
		XDEBUG_TRACE2_2("min time between events not elapsed, monitor %d time %d",
				p_client->monitor_id,
				(current_time - p_client->last_notification_time_msec));
		*p_is_generate_notification = XTRUE;
	    }
	}
    }
    else
    {
	/* if min time is not defined, we can allow
	   notification regardless of min time */
	*p_is_generate_notification = XTRUE;
    }
    return;
}



/*---------------------------------------------------------------------------*/
XBOOL MONITOR::IsBytesProgressedEnough(
    _in_  MONITOR_CLIENT_DATA *p_client)
/*!<
  \Description:
  \Parameters:
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsBytesProgressedEnough");

    XI64            bytes_diff64;
    XI64            client_progress_requirement64;
    XBOOL64 result;
    /* calculate the diff between current and last reported amount */
    XI64Sub(&bytes_diff64,
	    &p_client->latest_progress_in_bytes64,
	    &p_client->last_notification_bytes64);

    MS_ASSERT(XI64GE(&bytes_diff64, &ms_zero64));

    XI64SetLong(&client_progress_requirement64,
		0,
		p_client->monitor_request.u.notify_bytes_progressed);
    result = XI64GE(&bytes_diff64,  &client_progress_requirement64);
    XDEBUG_TRACE2_1("bytes progressed enough=%s",
		    XBOOL_TO_STRING(result));

    return result;
}

/*---------------------------------------------------------------------------*/
void MONITOR::ConvertBytesProgressToTimeProgress(
    _in_ MONITOR_CLIENT_DATA *p_client)
/*!<
  \Description:
  \Parameters:
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertBytesProgressToTimeProgress");

#ifdef ENABLE_PVR /* MDI Server only if PVR enabled */

    ITEM_VARIABLE   item_var;

    MS_ASSERT(p_client != XNULL);

    /* Get MD context */
    p_client->p_item->GetVariable(
	E_ITEM_VAR_TYPE_MD_CONTEXT,
	&item_var);

    MS_ASSERT(item_var.u.metadata_context.context != 0);

    XDEBUG_TRACE3_2("last reported packet num [%d,%d]",
		    MSUTILS::XI64Hi(&p_client->latest_progress_in_packets64),
		    MSUTILS::XI64Low(&p_client->latest_progress_in_packets64));

    MDI_SERVER_MetaConvertPacketToTime_MsPacketCount(
	ConvertPacketToTimeCallback,
	(void *)p_client->monitor_id,
	item_var.u.metadata_context.context,
	p_client->latest_progress_in_packets64);
#else
    MS_ASSERT_ZERO("cannot convert packet to time, "
		       "no MDI in this compilation (ENABLE_PVR off)");
#endif
}

/*---------------------------------------------------------------------------*/
void MONITOR::GenerateNotificationForClient(
    _in_ MONITOR_CLIENT_DATA *p_client,
    _in_ XULONG              current_time,
    _in_ XI64                *p_latest_position64)
/*!<
  \Description: Build and send notification for a given client. Update
                The client's timestamps
  \Parameters:
  _in_out_ p_client                 a pointer to client struct.
  _in_     p_latest_position64
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GenerateNotificationForClient");

    ITEM_EVENT   item_event;
    MS_STATUS    ms_status = MS_STATUS_OK;

    /* well, check again, even though we checked before.. */
    MS_ASSERT((p_client != XNULL) && (p_client->p_item != XNULL));

    /* prepare event */
    switch (p_client->monitor_request.type)
    {
	case E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES:
	    item_event.type = E_ITEM_EVENT_TYPE_BYTES_PROGRESSED;
	    item_event.u.bytes_progressed.monitor_id = p_client->monitor_id;
	    item_event.u.bytes_progressed.ms_status = ms_status;
	    XI64Set(&item_event.u.bytes_progressed.bytes_from_start,
		    &p_client->latest_progress_in_bytes64);
	    item_event.u.bytes_progressed.time_stamp = current_time;
	    break;

	case E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION:
	    item_event.type = E_ITEM_EVENT_TYPE_POSITION_PROGRESSED;
	    item_event.u.position_progressed.monitor_id = p_client->monitor_id;
	    item_event.u.bytes_progressed.ms_status = ms_status;

	    if (p_latest_position64 == XNULL)
	    {
		MS_ASSERT_ZERO("why are we trying to generate notification"
				   " when there is no position info?");
		item_event.u.position_progressed.ms_status = MS_STATUS_ERROR;
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }

	    XI64Set(&item_event.u.position_progressed.position_milli64,
		    p_latest_position64);
	    XI64Set(&item_event.u.position_progressed.bytes64,
		    &p_client->latest_progress_in_bytes64);
	    item_event.u.position_progressed.time_stamp = current_time;
	    break;

	case E_ITEM_MONITOR_TYPE_INVALID:
	case E_ITEM_MONITOR_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid monitor type");
	    break;
    }

    /* update client's last-reported data */
    XI64Set(&p_client->last_notification_bytes64,
	    &p_client->latest_progress_in_bytes64);
    if (p_latest_position64)
    {
	XI64Set(&p_client->last_notification_position_milli64,
		p_latest_position64);
    }


XDEBUG_EXIT_POINT:

    /* finally, raise the event */
    XDEBUG_TRACE1_1("status %s", MS_COMMON::StatusToString(ms_status));

    p_client->last_notification_time_msec = current_time;

    p_client->p_item->RaiseEvent(&item_event);

}

/*---------------------------------------------------------------------------*/
void MONITOR::PollClient(
    _in_ MONITOR_CLIENT_DATA *p_client,
    _in_ XULONG              current_time)
/*!<
  \Description:
  \Parameters:
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PollClient");

    MS_ASSERT(p_client->update_type == E_MONITOR_POLL_CHAIN_EVERY_X_MSEC);

    /* @todo: Poll chain */

    /* Set last poll time to now */
    p_client->last_poll_time_msec = current_time;

    return;

}


/**
 * @brief
 * @pre
 *
 * @param p_client
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
XULONG MONITOR::GetClientNextTimer(
    _in_ MONITOR_CLIENT_DATA *p_client,
    _in_  XULONG              current_time)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetClientNextTimer");

    XULONG   min_time = 0xFFFFFFFF;
    XULONG   time_from_last_notification;
    XULONG   time_from_last_poll;

    /* if max notification is required, check that the time from last notify has not passed */
    if (p_client->monitor_request.is_max_time_defined == XTRUE)
    {
	if (current_time >= p_client->last_notification_time_msec)
	{
	    time_from_last_notification = (current_time - p_client->last_notification_time_msec);
	}
	else
	{
	    /* if current_time is smaller than the time from last notification, then
	       something us garbaged */
	    MS_ASSERT_ZERO("current time is older than last notification time");
	    time_from_last_notification = 0;
	}

	XDEBUG_TRACE1_3("current_time = %lu, client last_notification = %lu, time_from_last_notification = %lu.",
			current_time,
			p_client->last_notification_time_msec,
			time_from_last_notification);

	/* Validate that we didn't pass the max time between notifications, from the last notification time */
	MS_ASSERT(IsMaxTimeWithDeltaPassed(
			  p_client->monitor_request.max_time_between_notifications,
			  time_from_last_notification) == XFALSE);

	/* calculate the minimum time to set the timer, according to the client
	   that needs to be notified first */
	if (p_client->monitor_request.max_time_between_notifications > time_from_last_notification)
	{
	    min_time = MIN(min_time, (p_client->monitor_request.max_time_between_notifications - time_from_last_notification));
	}
	else
	{
	    min_time = MIN(min_time, 0);
	}
    }

    /* consider chain_poll_msec */
    if (p_client->update_type == E_MONITOR_POLL_CHAIN_EVERY_X_MSEC)
    {
	/* calculate the time from last poll */
	if (current_time > p_client->last_poll_time_msec)
	{
	    time_from_last_poll = (current_time -
				   p_client->last_poll_time_msec);

	}
	else
	{
	    MS_ASSERT_ZERO(
		"current time should also be larger than time from last poll");
	    time_from_last_poll = 0;
	}

	if (p_client->chain_poll_msec > time_from_last_poll)
	{
	    min_time = MIN(min_time,
			   (p_client->chain_poll_msec -
			    time_from_last_poll));
	}
	else
	{
	    /* OK time to poll - set time to zero */
	    MS_ASSERT(p_client->chain_poll_msec > time_from_last_poll);
	    min_time = MIN(min_time, 0);
	}
    }

    /* return the min time for notification for this client */
    return min_time;
}


/*---------------------------------------------------------------------------*/
void MONITOR::MonitorsTimerCallback(
    _in_ TIMER_EVENT event,
    _in_ void *p_timer_owner)
/*!<
  \Description:
  \Parameters:
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    if (event == E_TIMER_EVENT_TICKED)
    {
	/* generate notifications if necessary and re-run the timeout */
	HandleMonitorEvents();
    }
}


#ifdef ENABLE_PVR /* MDI Server only if PVR enabled */
/*---------------------------------------------------------------------------*/
void MONITOR::ConvertPacketToTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
/*!<
  \Description: Callback function for the MetaConvertPacket
  \Parameters:
  \- user_data : monitor ID
  \- p_info : results of the conversion.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertPacketToTimeCallback");

    int             i;
    XI64            position_diff64;
    XI64            position_diff_negative64;
    XI64            client_progress_requirement64;
    XBOOL           is_generate_notification = XFALSE;
    XULONG          current_time = MS_PORT_GetTimeInMilli();

    XDEBUG_TRACE3_5("packet 2 time conversion complete - status is %d"
		    "result is newTime=(%d, %d), packet=(%d, %d)",
		    p_info->ms_meta_status,
		    MSUTILS::XI64Hi(&p_info->u.convert_data.new_time),
		    MSUTILS::XI64Low(&p_info->u.convert_data.new_time),
		    MSUTILS::XI64Hi(&p_info->u.convert_data.new_packet_num),
		    MSUTILS::XI64Low(&p_info->u.convert_data.new_packet_num));

    MS_ASSERT((p_info->ms_meta_status == MS_META_SUCCESS) ||
	      (p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
	      (p_info->ms_meta_status == MS_META_WARN_AFTER_END));

    /* search for this monitor ID (it might have been deleted already!!) */
    for (i=0; i<MAX_MONITOR_CLIENTS; ++i)
    {
#ifdef ENABLE_LP64_SUPPORT	
	if (Clients[i].monitor_id == (uintptr_t)user_data)
#else
	if (Clients[i].monitor_id == (XULONG)user_data)
#endif	
	{
	    /* calculate difference from last reported position -
	       may be negative on backward play! */
	    XI64Sub(&position_diff64,
		    &Clients[i].last_notification_position_milli64,
		    &p_info->u.convert_data.new_time);

	    XI64SetLong(&client_progress_requirement64,
			0,
			Clients[i].monitor_request.u.notify_msec_position_change);

	    /* multiple by -1, for backward play comparison */
	    XI64Mul(&position_diff_negative64,
		    &ms_minus_one64,
		    &position_diff64);

	    /* if enough position progress - generate notification */
	    if (XI64GE(&position_diff64, &client_progress_requirement64) ||
		XI64GE(&position_diff_negative64, &client_progress_requirement64))
	    {
		/* verify that the minimum time between notifications has passed */
		CheckMinTimeArrived(&Clients[i], current_time, &is_generate_notification);

		/* generate the notification */
		if (is_generate_notification == XTRUE)
		{
		    GenerateNotificationForClient(&Clients[i],
						  current_time,
						  (META_TIME *)&p_info->u.convert_data.new_time);
		}
	    }
	    break;
	}
    }

    if (i >= MAX_MONITOR_CLIENTS)
    {
	XDEBUG_WARN1_1("monitor id %d not found, maybe deleted", user_data);
    }
}
#endif /* ENABLE_PVR */


/* Validation for asserts function (not compiled in non_debug version) */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/**
 * @brief check if the max time has passed
 * @pre
 *
 * @param max_time     the maximum time allowed
 * @param time_passed  the time that passed from previous action
 *
 * @return   XTRUE - if the time has passed
 *           XFALSE - if the time has not passed
 * @temporal synchronous, immediate
 * @sa
 */
XBOOL MONITOR::IsMaxTimeWithDeltaPassed(_in_ XULONG max_time, _in_ XULONG time_passed)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsMaxTimeWithDeltaPassed");

    XULONG time_to_compare = 0xFFFFFFFF;
    XBOOL  is_passed;

    if (max_time < (0xFFFFFFFF - MS_MONITOR_DELTA_IN_MILLI))
    {
	time_to_compare = (max_time + MS_MONITOR_DELTA_IN_MILLI);
    }

    XDEBUG_TRACE1_4("max_time=%lu, edge=%lu, time_from_last_notification=%lu, time_to_compare=%lu",
		   max_time,
		   (0xFFFFFFFF - MS_MONITOR_DELTA_IN_MILLI),
		   time_passed,
		   time_to_compare);

    if (time_to_compare > time_passed)
    {
	is_passed = XFALSE;
    }
    else
    {
	is_passed = XTRUE;
    }

    return (is_passed);
}

const char* MONITOR::ItemMonitorNfyTypeToStr(_in_ ITEM_MONITOR_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemMonitorNfyTypeToStr");

    switch(type)
    {
	case E_ITEM_MONITOR_TYPE_INVALID:
	    return "E_ITEM_MONITOR_TYPE_INVALID";
	case E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION:
	    return "E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION";
	case E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES:
	    return "E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES";
	case E_ITEM_MONITOR_TYPE_LAST:
	    return "E_ITEM_MONITOR_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid ITEM_MONITOR_TYPE to print");
    return "Invalid item monitor type";
}

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

