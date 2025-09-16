/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Handles VOD Play related tasks


  ASynchronous Get Position and Get Speed mechanism :

  There are some MiddleWares that provide an asynchronous get position & get speed (Core 4 ex.)
  The PSC can't handle asynchronous get position & speed, therefore, the panel provides a
  synchronous get position and speed.

  Get Position details :

  Whenever a VOD play xconnection reaches the active state, the panel will try to issue a get
  position. If the reply is synchronous, then no special behavior is done for get position.
  If the reply was asynchronous, the panel activates a timer (only once!, the timer is for
  all the VOD Play xconnections). The timer callback sends the panel a timer message, and the panel
  upon receiving this message issues a get position. The answer to this get position is saved
  and to be reported to the PSC whenever the PSC tries to get position.

  When the middleware answers, asynchronously, get position requests, it uses the same callback
  as for set position requests. This may confuse the reference counter we have on the set
  position requests (we don't know whether to decrease the counter or not).
  The solution : To distinguish between get position & set position requests the panel attaches
  a request tag to each request. The request tag is either a 'set' tag or a 'get' tag.
  Another tag that may be sent to the panel is the 'default' tag for unsolicited position
  reports. (The reason that we only use 3 tags, is to simplify the internal message sending,
  we can internaly send only a message type & 2 longs. The 2 longs are needed for xconnection
  & offset, so the tags are imbedded in the message type. If one wants to extend the use of
  different tags, he will need to create some mechanism to handle this problem).

  Until the first position notification the panel will return an error for get position

  Get Speed details :

  Get speed is more simple, because it doesn't change over time. The last reported speed value
  will be saved in the panel for get speed requests for ALL SYSTEMS (synchronous and async).
  However, when a xconnection becomes active, a single get speed will be issued, to obtain an
  initial speed value.

  The same problem with speed notifications (a single notification for set speed & get speed)
  exists, and the same tag solution is implemented (see get position tags).


  Author: Moshe Pfeffer based on the work of Yair Mirsky.
  Date:   September, 2006

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_vodplay.h"
#include "pvr_type2str.h"

/* system include files */
#include "alarm.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_VODPLAY", PVR)

#define VOD_PLAY_MAX_SPEED 1000000				/* Max allowed speed in the system */
#define VOD_PLAY_MIN_SPEED -1000000				/* Min allowed speed in the system */


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define PANEL_VOD_PLAY_ALARM_FREQ_IN_MILLI 1000   /* Frequency of the VOD play alarm */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifdef XTVSER_FEATURE_PULLVOD

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS PANEL_VODPlayAlarmCallback (struct _ALARM_REL *pTimer);

PRVFUNC XSTATUS PANEL_VODPlayPositionTimerSetup(void);

PRVFUNC XSTATUS PANEL_VODPlayGetPositionInternal(_in_ XUSHORT con_entry,
												 _out_ XDURATION *pOffset);

PRVFUNC XSTATUS PANEL_VODPlaySetPositionInternal(_in_  XUSHORT				con_entry,
												 _in_  XPOSITION_OFFSET		offset_type,
												 _in_  XDURATION			offset,
												 _in_  XBOOL				send_message);

PRVFUNC XSTATUS PANEL_VODPlaySetSpeedInternal(_in_  XUSHORT		con_entry,
											  _in_  XLONG		speed,
											  _in_  XBOOL       send_message);




/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_  XLONG	speed,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION offset,
									 _out_ XCONNECTION	*pVODPlay_xcon)
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlayConfigure")

	XSTATUS			status = X_OK;
	unsigned short	con_entry;
	XUSHORT         sharing_con_entry;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_4(0u,"API call con_id(%d) speed(%d) offset(%d) ofs_type(%d)",
		con_id, speed, offset, offset_type);

	/*
	 Allocating an XCon entry in the cons array..
	 Note that handling and freeing of the
	 entry in the cons array is done through the state machine
	*/
	status = PANEL_AllocXConEntry(&con_entry);

	if (status == X_OK)
	{
		PANEL_InitEntry(con_entry);

		cons[con_entry].con_id					=	con_id;
		cons[con_entry].con_type				=   PANEL_XCON_TYPE_VOD_PLAY;

		cons[con_entry].specific.VODPlay.requested_speed       = speed;
		cons[con_entry].specific.VODPlay.requested_offset	   = offset;
		cons[con_entry].specific.VODPlay.requested_offset_type = offset_type;

		cons[con_entry].specific.VODPlay.position_requests_counter = 0;
		cons[con_entry].specific.VODPlay.speed_requests_counter	   = 0;

		cons[con_entry].specific.VODPlay.current_offset_valid = XFALSE;
		cons[con_entry].specific.VODPlay.current_speed_valid  = XFALSE;

		cons[con_entry].specific.VODPlay.pending_get_position = XFALSE;

		TYPE2STR_EAPI_XLOCATOR (src, src_str);
		TYPE2STR_EAPI_XLOCATOR (dest, dest_str);

		XDEBUG_EXTBEFORE_5(0u, "XMW_CONN_Configure. con_id:%d, src:%s, dest:%s, sharing xcon:%u, recourse type:%u",
			con_id, src_str, dest_str, XCONNECTION_INVALID, XRESOURCE_TYPE_UNSPECIFIED);

		status = XMW_CONN_Configure (
			con_id,
			src,
			dest,
			&cons[con_entry].xcon,
			XCONNECTION_INVALID,
			XRESOURCE_TYPE_UNSPECIFIED
			);

		XDEBUG_EXTAFTER_2(0u, "XMW_CONN_Configure. status:%d, xcon:%u", status, cons[con_entry].xcon);

		if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
		{
			*pVODPlay_xcon = cons[con_entry].xcon;

			/* Debug print out for Log analyzer (relates the XCON and the TUNER) -
			   In VOD play this printout is done for completeness */
			XDEBUG_HIGH_REPORT_2(0u,"con_id(%s) got xcon(%d)", TYPE2STR_XConnID(con_id), cons[con_entry].xcon);

			PANEL_Fsm(con_entry, PANEL_EVENT_USER_CONFIGURE, 0);

			/* If the configure succeeded immediately, we need to
			   inform the state machine of this, simulating a configure
			   success
			*/
			if (status == X_OK)
			{
				PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_OK, 0);
			}

			/* Set status to X_OK, in case it was XSTATUS_ASYNCHRONOUS. */
			status = X_OK;
		}
		else  /* Failed configure */
		{
			/* Configure failed. No xconnection has been created:
			   free the xcon entry */
			PANEL_FreeXConEntry(con_entry);
		}

	}
	else /* Xconn allocation failed */
	{
		XDEBUG_ASSERT_ZERO("cons full");
		status = XSTATUS_ERROR;
	}

	if (status != X_OK)
	{
		*pVODPlay_xcon = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pVODPlay_xcon, status);

	PANEL_Unlock();

	return status;
}


/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayPreRunCon(_in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayPreRunCon")
	XSTATUS status;

	/* Set the speed */
	status = PANEL_VODPlaySetSpeedInternal(con_entry,
										cons[con_entry].specific.VODPlay.requested_speed,
										XFALSE);

	XDEBUG_ASSERT(status == X_OK);

	/* Set the position */
	status = PANEL_VODPlaySetPositionInternal(con_entry,
										cons[con_entry].specific.VODPlay.requested_offset_type,
										cons[con_entry].specific.VODPlay.requested_offset,
										XFALSE);

	XDEBUG_ASSERT(status == X_OK);

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_VODPlayGetPositionInternal(_in_  XUSHORT   con_entry,
												 _out_ XDURATION *pOffset)
/*!<
  \Description:
  \Parameters:
      \- con_entry : The xcon to test
      \- pOffset :   returned offset
  \Returns:
	X_OK - all is well (in async systems, if there is no stored position, X_ERROR is returned)
	Otherwise - an error happend
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlayGetPositionInternal")
	XSTATUS status = X_OK;

	static PANEL_GET_POSITION_TYPE get_position_type = PANEL_GET_POSITION_SYNC;
									/* whether or not XMW_CONN_GetPosition
									   may return an async answer, assume a
									   synchronous system at init time */


	/* DO NOT CHANGE THIS TO A SWITCH-CASE OR AN IF-ELSE
	   Because: get_position_type may change during the code
	   (The code must stay If-If */

	if (get_position_type == PANEL_GET_POSITION_SYNC)
	{
		XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);

		status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, pOffset);

		XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, *pOffset);

		if (status == X_OK)
		{
			cons[con_entry].specific.VODPlay.current_offset = *pOffset;
			cons[con_entry].specific.VODPlay.current_offset_valid = XTRUE;
		}
		else if (status == XSTATUS_ASYNCHRONOUS)
		{
			/* Since the system is asynchronous set the polling */
			/* flag to indicate that the panel is waiting for   */
			/* an offset notification with a get tag.		    */
			cons[con_entry].specific.VODPlay.pending_get_position = XTRUE;

			get_position_type = PANEL_GET_POSITION_ASYNC;

			XDEBUG_HIGH_REPORT_0(0u,"Found that XMW_CONN_GetPosition is returned : ASYNC\n");

		} else {
			/* Return an offset, if available. This is necessary in the case of VOD system shutdown,
			   where the position is needed even though the middle ware cannot provide it.
			 */
			if (cons[con_entry].specific.VODPlay.current_offset_valid)
			{
				*pOffset = cons[con_entry].specific.VODPlay.current_offset;
				status = X_OK;
			}
		}

		/* Always set up the VOD Play timer to cache the position so that in case of system
		 * shut down of the VOD Play, the last play position can still be obtained from the Panel.
		 */
		PANEL_VODPlayPositionTimerSetup(); /* Set up the get position timer. */
	}

	/* If we are in an async system return the stored position, if available. */
	if (get_position_type == PANEL_GET_POSITION_ASYNC)
	{
		/* Return an offset, if available. */
		if (cons[con_entry].specific.VODPlay.current_offset_valid)
		{
			*pOffset = cons[con_entry].specific.VODPlay.current_offset;
			status = X_OK;
		}
		else
		{
			XDEBUG_WARNING_1(0u,"offset not available for xcon(%d)\n", cons[con_entry].xcon);
			status = XSTATUS_ERROR;
		}
	}
	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayOnActive(_in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlayOnActive")
	XDURATION dummy_offset;


	/* Request an initial offset value and set up position polling if needed. */
	PANEL_VODPlayGetPositionInternal(con_entry, &dummy_offset);

	/* A valid (cached) speed & offset values are required when entering the active
	   state. Please note: We assume that async middlewares will finish processing the
	   set speed and set position before we become active. If this is in fact the case,
	   the asserts should not occur.  If the middleware doesn't guarantee this behavior,
	   Yair thinks we need to add another state to the panel to make sure that the panel
	   will enter the active state only when the position & speed are valid */

	XDEBUG_ASSERT(cons[con_entry].specific.VODPlay.current_speed_valid == XTRUE);
	XDEBUG_ASSERT(cons[con_entry].specific.VODPlay.current_offset_valid == XTRUE);

	return X_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_VODPlayPositionTimerSetup(void)
/*!<
  \Description: Sets up the alarm system, should be called only once
  \Parameters:
      \- void : None
  \Returns: X_OK if all is well, otherwise X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlayPositionTimerSetup")

	XSTATUS status = X_OK;
	static XBOOL	 first_time = XTRUE;
	static ALARM_REL position_alarm;		/* the alarm struct for the position alarm */

	if (first_time == XTRUE)
	{
		position_alarm.milli = PANEL_VOD_PLAY_ALARM_FREQ_IN_MILLI;
		position_alarm.repeat = XTRUE;
		position_alarm.timer_proc = PANEL_VODPlayAlarmCallback;
		position_alarm.userdata = 0;

		status = ALARM_SetREL(&position_alarm);

		XDEBUG_ASSERT(status == X_OK);

		XDEBUG_HIGH_REPORT_0(0u,"Vod play timer was set up");


		first_time = XFALSE;
	}

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlaySetSpeed(_in_  XCONNECTION	VODPlay_xcon,
									_in_  XLONG			speed)

{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlaySetSpeed")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_2(0u,"API Call xcon(%d) speed(%d)", VODPlay_xcon, speed);

	status = PANEL_GetEntryByXCon(VODPlay_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_VODPlaySetSpeedInternal(con_entry, speed, XTRUE);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", VODPlay_xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

	XDEBUG_CHECK_ABORT(PANEL_Unlock()== X_OK);
	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayGetSpeed(_in_	XCONNECTION	VODPlay_xcon,
								   _out_ XLONG			*pSpeed)
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlayGetSpeed")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", VODPlay_xcon);

	status = PANEL_GetEntryByXCon(VODPlay_xcon, &con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.VODPlay.current_speed_valid)
		{
			*pSpeed = cons[con_entry].specific.VODPlay.current_speed;
		}
		else
		{
			XDEBUG_WARNING_1(0u,"Speed not yet valid for xcon(%d)\n", VODPlay_xcon);
			status = XSTATUS_ERROR;
		}

	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", VODPlay_xcon);
	}


	if (status != X_OK)
	{
		*pSpeed = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET speed(%d) status(%d)", *pSpeed, status);

	XDEBUG_CHECK_ABORT(PANEL_Unlock()== X_OK);

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayIsWaitingSpeedRequest(_in_  XCONNECTION	VODPlay_xcon,
												 _out_ XBOOL	*pIs_speed_request)
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlayIsWaitingSpeedRequest")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", VODPlay_xcon);

	status = PANEL_GetEntryByXCon(VODPlay_xcon, &con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.VODPlay.speed_requests_counter > 0)
		{
		    *pIs_speed_request = XTRUE;
		}
		else
		{
		    *pIs_speed_request = XFALSE;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", VODPlay_xcon);
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET IsWaiting(%d) status(%d)",
		*pIs_speed_request, status);

	XDEBUG_CHECK_ABORT(PANEL_Unlock()== X_OK);

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlaySetOffset(_in_  XCONNECTION	VODPlay_xcon,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION offset)
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlaySetOffset")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_3(0u,"API Call xcon(%d) offset(%d) ofs_type(%d)", VODPlay_xcon, offset, offset_type);

	status = PANEL_GetEntryByXCon(VODPlay_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_VODPlaySetPositionInternal(con_entry, offset_type, offset, XTRUE);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", VODPlay_xcon);
	}

	XDEBUG_CHECK_ABORT(PANEL_Unlock()== X_OK);

	XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayGetOffset(_in_  XCONNECTION	VODPlay_xcon,
									 _out_ XDURATION	*pOffset)
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlayGetOffset")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", VODPlay_xcon);

	status = PANEL_GetEntryByXCon(VODPlay_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_VODPlayGetPositionInternal(con_entry, pOffset);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", VODPlay_xcon);
	}

	if (status != X_OK)
	{
		*pOffset = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET offset(%d) status(%d)", *pOffset, status);

	XDEBUG_CHECK_ABORT(PANEL_Unlock()== X_OK);

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayIsWaitingOffsetRequest(_in_  XCONNECTION	VODPlay_xcon,
												  _out_ XBOOL	*pIs_offset_request)
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlayIsWaitingOffsetRequest")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", VODPlay_xcon);

	status = PANEL_GetEntryByXCon(VODPlay_xcon, &con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.VODPlay.position_requests_counter > 0)
		{
		    *pIs_offset_request = XTRUE;
		}
		else
		{
		    *pIs_offset_request = XFALSE;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", VODPlay_xcon);
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET IsWaiting(%d) status(%d)",
		*pIs_offset_request, status);

	XDEBUG_CHECK_ABORT(PANEL_Unlock()== X_OK);

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_VODPlaySetPositionInternal(_in_  XUSHORT		con_entry,
											  _in_  XPOSITION_OFFSET	offset_type,
											  _in_  XDURATION	offset,
											  _in_  XBOOL   send_message)
/*!<
  \Description: Sets the position for a connection. Will handle the request counter and messages
                to the clients
  \Parameters:
      \- con_entry : The connection for the setting
      \- offset_type : The offset type (beginning, current or end)
	  \- offset		 : The offset (Dough!)
 	  \- send_message : Whether or not to send the clients a message of speed changed, in case
	                    XMW_CONN_SetPosition returned OK. (ASYNC messages are always sent)
  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlaySetPositionInternal")
	XSTATUS status;

	XDEBUG_EXTBEFORE_4(0u, "XMW_CONN_SetPosition. xcon:%u, offset_type:%d, offset:%d, request_tag:%u",
		cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

	status = XMW_CONN_SetPosition (cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

	XDEBUG_EXTAFTER_1(0u,"XMW_CONN_SetPosition. status:%d", status);

	if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
	{
		/* Jot down the last requested offset */
		cons[con_entry].specific.play.requested_offset		= offset;
		cons[con_entry].specific.play.requested_offset_type  = offset_type;

		if (status == XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
			cons[con_entry].specific.VODPlay.position_requests_counter++;
		}
		else
		{	/* The status is X_OK we reached this point -> look at the previous if's */
			/* Record current position */
			cons[con_entry].specific.VODPlay.current_offset = offset;
			cons[con_entry].specific.VODPlay.current_offset_valid = XTRUE;

			if (send_message)
			{
				/* Send the speed message as the requested was executed already */
				PANEL_NotifyPosition(con_entry, offset);
			}
		}
	}
	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_VODPlaySetSpeedInternal(_in_  XUSHORT		con_entry,
										   _in_  XLONG			speed,
										   _in_  XBOOL          send_message)
/*!<
  \Description: Sets the speed for a connection. Will handle the request counter and messages
                to the clients
  \Parameters:
      \- con_entry : The connection for the setting
      \- speed :    The speed to set
	  \- send_message : Whether or not to send the clients a message of speed changed, in case
	                    XMW_CONN_SetSpeed returned OK. (ASYNC messages are always sent)
  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_VODPlaySetSpeedInternal")
	XSTATUS status;

	XDEBUG_EXTBEFORE_3(0u,"XMW_CONN_SetSpeed. xcon:%u ,speed:%d, request_tag:%d",
		cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);

	status = XMW_CONN_SetSpeed (cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);

	XDEBUG_EXTAFTER_1(0u, "XMW_CONN_SetSpeed. status:%d", status);

	if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
	{
		/* Jot down the last requested speed */
		cons[con_entry].specific.VODPlay.requested_speed = speed;

		if (status == XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
			cons[con_entry].specific.VODPlay.speed_requests_counter++;
		}
		else
		{   /* The status is X_OK we reached this point -> look at the previous if's */
			/* Record current speed */
			cons[con_entry].specific.VODPlay.current_speed = speed;
			cons[con_entry].specific.VODPlay.current_speed_valid = XTRUE;

			if (send_message)
			{
				/* Send the speed message as the requested was executed already */
				PANEL_NotifySpeed(con_entry, speed);
			}
		}
	}
	return status;
}


/*===========================================================================*/

PUBFUNC void PANEL_HandleInternalVODPlayEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{

	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalVODPlayEofMsg")

	XDEBUG_HIGH_REPORT_1(0u,"Handling VODPlay eof msg for xcon(%d)", PANEL_MSG_XCON(pMsg));

		switch (PANEL_MSG_EOF_POSITION(pMsg))
		{

			case XEOF_POSITION_BEGIN:
				PANEL_NotifyConAndType(con_entry, PANEL_MSG_VOD_PLAY_BOF_REACHED);
				break;

			case XEOF_POSITION_END:
				PANEL_NotifyConAndType(con_entry, PANEL_MSG_VOD_PLAY_EOF_REACHED);
				break;

			default:
				XDEBUG_ASSERT_ZERO("Unknown EOF msg");
		}
}


/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalVODPlaySpeedMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalVODPlaySpeedMsg")

	XLONG	speed = PANEL_MSG_SPEED(pMsg);

	XDEBUG_HIGH_REPORT_2(0u,"Handling VODPlay speed msg for xcon(%d) speed(%d)",
		PANEL_MSG_XCON(pMsg), speed);

	/* Discard any abnormal speeds.. This corrects bugs in OpenTV */
	if ((speed <= VOD_PLAY_MAX_SPEED) && (speed >= VOD_PLAY_MIN_SPEED))
	{

		switch (PANEL_MSG_TYPE(pMsg))
		{
			/* This is an answer to a set position.. dec counter, notify user .. etc.. */
			case PANEL_INTERNAL_MSG_48_SET_SPEED:
				/* Reduce counter only in case this is an answer to a set speed request */
				if (XDEBUG_CHECK1(cons[con_entry].specific.VODPlay.speed_requests_counter > 0))
				{
					cons[con_entry].specific.VODPlay.speed_requests_counter--;
				}
				PANEL_NotifySpeed(con_entry, speed);
				break;

			/* No special behavior for the first get speed request */
			case PANEL_INTERNAL_MSG_48_GET_SPEED:
				break;

			/* External (unsolicited) position reports */
			case PANEL_INTERNAL_MSG_48_UNSO_SPEED:
				PANEL_NotifySpeed(con_entry, speed);
				break;


			default:
				XDEBUG_ASSERT_ZERO("Unkown message type");
		}

		/* In any case, remember the current offset */
		cons[con_entry].specific.VODPlay.current_speed = speed;
		cons[con_entry].specific.VODPlay.current_speed_valid = XTRUE;
	}
	else
	{
		XDEBUG_ERROR_1(0u,"xcon(%d) Discarding abnormal speed", PANEL_MSG_XCON(pMsg));
	}
}

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalVODPlayPositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalVODPlayPositionMsg")

	XDEBUG_HIGH_REPORT_2(0u,"Handling position msg for xcon(%d) pos(%d)",
		PANEL_MSG_XCON(pMsg),
		PANEL_MSG_OFFSET(pMsg));

	switch (PANEL_MSG_TYPE(pMsg))
	{
		/* This is the periodic timer's get position's answer... it's no longer pending */
		case PANEL_INTERNAL_MSG_48_GET_POS:

			cons[con_entry].specific.VODPlay.pending_get_position = XFALSE;
			break;

		/* This is an answer to a set position.. dec counter, notify user .. etc.. */
		case PANEL_INTERNAL_MSG_48_SET_POS:

			if (XDEBUG_CHECK1(cons[con_entry].specific.VODPlay.position_requests_counter > 0))
			{
				cons[con_entry].specific.VODPlay.position_requests_counter--;
			}

			PANEL_NotifyPosition(con_entry, PANEL_MSG_OFFSET(pMsg));
			break;

		/* External (unsolicited) position reports */
		case PANEL_INTERNAL_MSG_48_UNSO_POS:

			PANEL_NotifyPosition(con_entry, PANEL_MSG_OFFSET(pMsg));
			break;

		default:
			XDEBUG_ASSERT_ZERO("Unknown message type");
	}

	/* In any case, remember the current offset */
	cons[con_entry].specific.VODPlay.current_offset = PANEL_MSG_OFFSET(pMsg);
	cons[con_entry].specific.VODPlay.current_offset_valid = XTRUE;
}

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalVODPlayAlarm(_in_ XMSG * pMsg)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalVODPlayAlarm")

	XDURATION duration;
	XSTATUS status;
	XUSHORT con_entry;

	/* Go through all the VODPlay xconnections and request the       */
	/* position for each (unless such a request is already pending.) */

	for (con_entry=0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++)
	{
		/* Is this a VODPlay xcon? */
		if (PANEL_IsInUse(con_entry)
			&& (cons[con_entry].con_type == PANEL_XCON_TYPE_VOD_PLAY))
		{
			/* filter out xcon's that have unsuitable states for getposition */
			switch (cons[con_entry].state)
			{
				case PANEL_STATE_CONNECTED:
				case PANEL_STATE_ACTIVATING:

				case PANEL_STATE_ACTIVE:
				case PANEL_STATE_SUSPENDED_CONFIGURE:
				case PANEL_STATE_SUSPENDED_RUN:

					/* If no position message is pending for this entry... */
					if (cons[con_entry].specific.VODPlay.pending_get_position == XFALSE)
					{

						/* Request the position. */
						XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);

						status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, &duration);

						XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, duration);

						if (status == X_OK)
						{
							cons[con_entry].specific.VODPlay.current_offset = duration;
							cons[con_entry].specific.VODPlay.current_offset_valid = XTRUE;
						}
						else if (status == XSTATUS_ASYNCHRONOUS)
						{
							cons[con_entry].specific.VODPlay.pending_get_position = XTRUE;
						}
						else
						{
							XDEBUG_ERROR_2(0u,"Periodic VODPlay get position for xcon(%d) failed with status(%d)",cons[con_entry].xcon, status);
						}
					}
					break;

				default:
					;
			}
		}
	}

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_VODPlayAlarmCallback (struct _ALARM_REL *pTimer)
/*!<
  \Description: Alarm's callback, done from the alarm's context
  \Parameters:
      \- pTimer : the alarm descriptor (see alarm.h)
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
    PANEL_MESSAGE msg;

	/* Let's handle this message from the panel's task .. */
	PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
	PANEL_MSG_TYPE		(&msg) = PANEL_INTERNAL_MSG_VOD_PLAY_ALARM;
	PANEL_MSG_REASON	(&msg) = (XULONG) pTimer->userdata;

	PANEL_SendMsgInternal   (&msg);

	return X_OK;
}

#else /* XTVSER_FEATURE_PULLVOD not defined. */
/*
 * Functions which require module data as input return X_ERROR or ASSERT.
 * Functions which do not, returns the most-minimal "successful" data possible
 */

#if defined (XDEBUG_LAB_COMPILE_LEVEL) || defined (XDEBUG_FLD_COMPILE_LEVEL) || defined (XDEBUG_REL_DBG_COMPILE_LEVEL)
static char * NOT_IMPLEMENTED = "request not implemented";
#endif

PUBFUNC XSTATUS PANEL_VODPlayConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_  XLONG	speed,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION offset,
									 _out_ XCONNECTION	*pVODPlay_xcon) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlayConfigure")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(con_id)
	UNUSED_ARG(*src)
	UNUSED_ARG(*dest)
	UNUSED_ARG(speed)
	UNUSED_ARG(offset_type)
	UNUSED_ARG(offset)
	UNUSED_ARG(*pVODPlay_xcon)
	return X_ERROR;
}

PUBFUNC XSTATUS PANEL_VODPlaySetSpeed(_in_  XCONNECTION	VODPlay_xcon,
									  _in_  XLONG		speed) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlaySetSpeed")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_xcon)
	UNUSED_ARG(speed)
	return X_ERROR;
}

PUBFUNC XSTATUS PANEL_VODPlayGetSpeed(_in_	XCONNECTION	VODPlay_xcon,
									  _out_ XLONG		*pSpeed) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlayGetSpeed")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_xcon)
	UNUSED_ARG(*pSpeed)
	return X_ERROR;
}

PUBFUNC XSTATUS PANEL_VODPlayIsWaitingSpeedRequest(_in_  XCONNECTION	VODPlay_xcon,
												   _out_ XBOOL			*pIs_speed_request) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlayIsWaitingSpeedRequest")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_xcon)
	UNUSED_ARG(*pIs_speed_request)
	return X_ERROR;
}

PUBFUNC XSTATUS PANEL_VODPlaySetOffset(_in_  XCONNECTION		VODPlay_xcon,
									   _in_  XPOSITION_OFFSET	offset_type,
									   _in_  XDURATION			offset) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlaySetOffset")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_xcon)
	UNUSED_ARG(offset_type)
	UNUSED_ARG(offset)
	return X_ERROR;
}

PUBFUNC XSTATUS PANEL_VODPlayGetOffset(_in_  XCONNECTION	VODPlay_xcon,
									   _out_ XDURATION		*pOffset) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlayGetOffset")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_xcon)
	UNUSED_ARG(*pOffset)
	return X_ERROR;
}

PUBFUNC XSTATUS PANEL_VODPlayIsWaitingOffsetRequest(_in_  XCONNECTION	VODPlay_xcon,
													_out_ XBOOL			*pIs_offset_request) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlayIsWaitingOffsetRequest")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_xcon)
	UNUSED_ARG(*pIs_offset_request)
	return X_ERROR;
}

PUBFUNC XSTATUS PANEL_VODPlayPreRunCon(_in_ XUSHORT con_entry) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlayPreRunCon")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(con_entry)
	return X_ERROR;
}

PUBFUNC void PANEL_HandleInternalVODPlayPositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry) {
	XDEBUG_DEFINE_FUNC ("PANEL_HandleInternalVODPlayPositionMsg")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(con_entry)
	UNUSED_ARG(*pMsg)
	return;
}
PUBFUNC void PANEL_HandleInternalVODPlaySpeedMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry) {
	XDEBUG_DEFINE_FUNC ("PANEL_HandleInternalVODPlaySpeedMsg")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(con_entry)
	UNUSED_ARG(*pMsg)
	return;
}
PUBFUNC void PANEL_HandleInternalVODPlayEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry) {
	XDEBUG_DEFINE_FUNC ("PANEL_HandleInternalVODPlayEofMsg")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(con_entry)
	UNUSED_ARG(*pMsg)
	return;
}
PUBFUNC void PANEL_HandleInternalVODPlayAlarm(_in_ XMSG * pMsg) {
	XDEBUG_DEFINE_FUNC ("PANEL_HandleInternalVODPlayAlarm")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(*pMsg)
	return;
}
PUBFUNC XSTATUS PANEL_VODPlayOnActive(_in_ XUSHORT con_entry) {
	XDEBUG_DEFINE_FUNC ("PANEL_VODPlayOnActive")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(con_entry)
	return X_ERROR;
}
#endif /* XTVSER_FEATURE_PULLVOD */


