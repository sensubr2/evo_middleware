/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Handles live related tasks

  ===========================================================================
  VSS file:    $Workfile: PvP_live.c $    $Revision: 9 $
  VSS last change:    $Author: Ymirsky $    $Date: 6/08/04 6:55p $    $Modtime: 6/08/04 6:04p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_panel.h"

/* system include files */
#include "alarm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_LIVE", PVR)

#define PANEL_LIVE_ALARM_FREQ_IN_MILLI 	1000 /* Frequency of the live alarm for position polling*/
#define LIVE_IP_MAX_SPEED 				1000000	/* Max allowed speed in the system */
#define LIVE_IP_MIN_SPEED 				(-1000000)/* Min allowed speed in the system */


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static PANEL_GET_POSITION_TYPE get_position_type = PANEL_GET_POSITION_SYNC;
										/* whether or not XMW_CONN_GetPosition
											   may return an async answer, assume a
											   synchronous system at init time */

static ALARM_REL position_alarm;		/* the alarm struct for the position alarm */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS PANEL_LivePositionTimerSetup(void);

PRVFUNC XSTATUS PANEL_LiveSetSpeedInternal(_in_  XUSHORT		con_entry,
										   _in_  XLONG			speed,
										   _in_  XBOOL          send_message);

PRVFUNC XSTATUS PANEL_LiveSetPositionInternal(_in_  XUSHORT		con_entry,
											  _in_  XPOSITION_OFFSET	offset_type,
											  _in_  XDURATION	offset,
											  _in_  XBOOL   send_message);

PRVFUNC XSTATUS PANEL_LiveGetPositionInternal(_in_ XUSHORT con_entry,
										  _out_ XDURATION *pOffset);

PRVFUNC XSTATUS PANEL_LiveGetOffsetBasedPositionInternal(_in_ XUSHORT con_entry,
									  _in_ XPOSITION_OFFSET from_where, _out_ XDURATION *pOffset);


PRVFUNC XSTATUS PANEL_LivePositionTimerStop(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/



/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveConfigure(
						 _in_  XCONNID	con_id,
						 _in_  XLOCATOR	*src,
						 _in_  XLOCATOR	*dest,
						 _in_  XLONG	speed,
						 _in_  XPOSITION_OFFSET	offset_type,
						 _in_  XDURATION offset,
						 _in_  XBOOL is_ulive,
						 _in_  XULONG Tuner_num,
						 _out_ XCONNECTION	*pLive_xcon)
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveConfigure")

	XSTATUS			status = X_OK;
	XUSHORT			con_entry;
	XUSHORT         sharing_con_entry;
	XCONNECTION     sharing_xcon;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call con_id(%d)", con_id);

	/* Get the sharing resource before the allocation so
	   we don't confuse the new connection with the shared one */
	sharing_con_entry = PANEL_GetSharingXConIndex(con_id, Tuner_num, src);


#ifdef PANEL_CONFIG_DEBUG_ON
	if (sharing_con_entry != CON_ENTRY_INVALID)
	{
		XDEBUG_HIGH_REPORT_1(0u,"Sharing xcon is : %d", cons[sharing_con_entry].xcon);
	}
	else
	{
		XDEBUG_HIGH_REPORT_0(0u,"No sharing xcon");
	}
#endif

	/*
	 Allocating an XCon entry in the cons array..
	 Note that handling and freeing of the
	 entry in the cons array is done through the state machine
	*/
	status = PANEL_AllocXConEntry(&con_entry);

	if (status == X_OK)
	{
		PANEL_InitEntry(con_entry);

		cons[con_entry].con_id					= con_id;
		cons[con_entry].con_type				= PANEL_XCON_TYPE_LIVE;
		cons[con_entry].Tuner_num				= Tuner_num;

#ifdef FEATURE_USB_CAM
                if(con_id == E_XCONNID_USB_CAM) {
                    cons[con_entry].con_type				= PANEL_XCON_TYPE_USB_CAM_LIVE;
                }
#endif                
                if (XSTATUS_OK != XMW_LOCATOR_Copy(&(cons[con_entry].src_locator), src))
                {
                    XDEBUG_FATAL_0(0u, "XMW_LOCATOR_Copy() failed");
                }

		cons[con_entry].specific.live.requested_speed    = speed;
		cons[con_entry].specific.live.requested_offset   = offset;
		cons[con_entry].specific.live.requested_offset_type = offset_type;

		cons[con_entry].specific.live.position_requests_counter = 0;
		cons[con_entry].specific.live.speed_requests_counter = 0;
		cons[con_entry].specific.live.current_offset = 0;
		cons[con_entry].specific.live.current_speed = 0;
		cons[con_entry].specific.live.current_offset_valid = XFALSE;
		cons[con_entry].specific.live.current_speed_valid  = XFALSE;
		cons[con_entry].specific.live.pending_get_position = XFALSE;
		cons[con_entry].specific.live.is_ip_live		= XFALSE;
		cons[con_entry].specific.live.set_speed_offset_valid = XTRUE;
		cons[con_entry].specific.live.is_uplive = is_ulive;
		/* Find out if there is another XConnection sharing our
		   source */
		if (sharing_con_entry != CON_ENTRY_INVALID)
		{
			sharing_xcon = cons[sharing_con_entry].xcon;
		}
		else
		{
			sharing_xcon = XCONNECTION_INVALID;
		}

		TYPE2STR_EAPI_XLOCATOR (src, src_str);
		TYPE2STR_EAPI_XLOCATOR (dest, dest_str);
		XDEBUG_EXTBEFORE_5(0u, "XMW_CONN_Configure. con_id:%d, src:%s, dest:%s, sharing xcon:%u, recourse type:%u",
			con_id, src_str, dest_str, sharing_xcon, XRESOURCE_TYPE_TUNER);

		status = XMW_CONN_Configure (
			con_id,
			src,
			dest,
			&cons[con_entry].xcon,
			sharing_xcon,
			XRESOURCE_TYPE_TUNER
			);

		XDEBUG_EXTAFTER_2(0u, "XMW_CONN_Configure. status:%d, xcon:%u", status, cons[con_entry].xcon);

		if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
		{
			*pLive_xcon = cons[con_entry].xcon;

			/* Debug print out for Log analyzer (relates the XCON and the TUNER) */
			XDEBUG_HIGH_REPORT_2(0u,"con_id(%s) got xcon(%d)", TYPE2STR_XConnID(con_id), cons[con_entry].xcon);


			PANEL_Fsm(con_entry,PANEL_EVENT_USER_CONFIGURE, 0);

			/* If the configure succeeded immediatly, we need to
			   inform the state machine of this, simulating a configure
			   success
			*/
			if (status == X_OK)
			{
				PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_OK, 0);
			}
		}
		else
		{
			/* configure failed -> no xconnection has been created,
			free the xcon entry */
			PANEL_FreeXConEntry(con_entry);
		}
	}
	else
	{
		XDEBUG_ASSERT_ZERO("cons full");
		status = XSTATUS_ERROR;
	}

	if (status == XSTATUS_ASYNCHRONOUS)
	{
		status = X_OK;
	}

	if (status != X_OK)
	{
		*pLive_xcon = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pLive_xcon, status);

	PANEL_Unlock();

	return status;
}

/*===========================================================================*/

PUBFUNC XSTATUS PANEL_LiveSetIpLive(_in_  XCONNECTION	live_xcon,
									_in_  XULONG	is_ip_live)
/*!<
  \Description: Sets the type of the IP Live connection
  \Parameters:
      \- live_xcon : Live xconnection
      \- is_ip_live: Is IP live or not
  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveSetIpLive")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_2(0u,"API Call xcon(%d) is_ip_live(%d)", live_xcon, is_ip_live);

	status = PANEL_GetEntryByXCon(live_xcon, &con_entry);

	if (status == X_OK)
	{
		cons[con_entry].specific.live.is_ip_live = is_ip_live;
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", live_xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

	PANEL_Unlock();
	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_LiveAlarmCallback (_in_ struct _ALARM_REL *pTimer)
/*!<
  \Description: Alarm's callback, done from the alarm's context
  \Parameters:
      \- pTimer : the alarm descriptor (see alarm.h)
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveAlarmCallback")

    PANEL_MESSAGE msg;

	/* Let's handle this message from the panel's task .. */
	PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
	PANEL_MSG_TYPE		(&msg) = PANEL_INTERNAL_MSG_LIVE_ALARM;
	PANEL_MSG_REASON	(&msg) = (XULONG) pTimer->userdata;

	PANEL_SendMsgInternal   (&msg);

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_LivePositionTimerSetup(void)
/*!<
  \Description: Sets up the alarm system, should be called only once
  \Parameters:
      \- void : None
  \Returns: X_OK if all is well, otherwise X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LivePositionTimerSetup")

	XSTATUS status = X_OK;

	position_alarm.milli = PANEL_LIVE_ALARM_FREQ_IN_MILLI;
	position_alarm.repeat = XTRUE;
	position_alarm.timer_proc = PANEL_LiveAlarmCallback;
	position_alarm.userdata = 0;

	status = ALARM_SetREL(&position_alarm);

	XDEBUG_ASSERT(status == X_OK);

	XDEBUG_HIGH_REPORT_0(0u,"Live timer was set up");

	return status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_LiveSetSpeedInternal(_in_  XUSHORT		con_entry,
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
	XDEBUG_DEFINE_FUNC("PANEL_LiveSetSpeedInternal")
	XSTATUS status;

	XDEBUG_EXTBEFORE_3(0u,"XMW_CONN_SetSpeed. xcon:%u ,speed:%d, request_tag:%d",
		cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);

	status = XMW_CONN_SetSpeed (cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);

	XDEBUG_EXTAFTER_1(0u, "XMW_CONN_SetSpeed. status:%d", status);

	if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
	{
		/* Jot down the last requested speed */
		cons[con_entry].specific.live.requested_speed = speed;

		if (status == XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
			cons[con_entry].specific.live.speed_requests_counter++;
		}
		else
		{   /* The status is X_OK we reached this point -> look at the previous if's */
			/* Record current speed */
			cons[con_entry].specific.live.current_speed = speed;
			cons[con_entry].specific.live.current_speed_valid = XTRUE;

			if (send_message)
			{
				/* Send the speed message as the requested was executed already */
				PANEL_NotifySpeed(con_entry, speed);
			}
		}
	}
	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_LiveSetPositionInternal(_in_  XUSHORT		con_entry,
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
	XDEBUG_DEFINE_FUNC("PANEL_LiveSetPositionInternal")
	XSTATUS status;

	XDEBUG_EXTBEFORE_4(0u, "XMW_CONN_SetPosition. xcon:%u, offset_type:%d, offset:%d, request_tag:%u",
		cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

	status = XMW_CONN_SetPosition (cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

	XDEBUG_EXTAFTER_1(0u,"XMW_CONN_SetPosition. status:%d", status);

	if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
	{
		/* Jot down the last requested offset */
		cons[con_entry].specific.live.requested_offset		= offset;
		cons[con_entry].specific.live.requested_offset_type = offset_type;

		if (status == XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
			cons[con_entry].specific.live.position_requests_counter++;
		}
		else
		{	/* The status is X_OK we reached this point -> look at the previous if's */
			/* Record current position */
			cons[con_entry].specific.live.current_offset = offset;
			cons[con_entry].specific.live.current_offset_valid = XTRUE;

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
/*!<
  \Description: This function is called to set the speed and position for Xconnection before calling
    the run.
  \Parameters:
      \- con_entry : The xcon to test
    \Returns:
	X_OK - all is well
	Otherwise - an error happend
\*---------------------------------------------------------------------------*/

PUBFUNC XSTATUS PANEL_LivePreRunCon(_in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_LivePreRunCon")
	XSTATUS status = X_OK;


	/*MSCQ1302083 [LIVE]Box is showing No signal OSD and BOF OSD during newtwork jump (intermittent 2/5)*/
	/*FOR OTT play back chunk loss should not be treated as signal loss*/

	if((cons[con_entry].specific.live.is_ip_live)&&(cons[con_entry].specific.live.set_speed_offset_valid) )
	{
		/* Set the speed */
		cons[con_entry].specific.live.set_speed_offset_valid = XFALSE;
		if(cons[con_entry].specific.live.requested_speed != XPVR_IP_LIVE_SPEED_ILLEGAL)
		{
			status = PANEL_LiveSetSpeedInternal(
						con_entry, cons[con_entry].specific.live.requested_speed,	XFALSE);

			XDEBUG_ASSERT(status == X_OK);
		}

		/* Set the position */
		if((cons[con_entry].specific.live.requested_offset_type != XPVR_IP_LIVE_ORIGIN_ILLEGAL)
			&& (cons[con_entry].specific.live.requested_offset != XPVR_IP_LIVE_OFFSET_ILLEGAL))
		{
			status = PANEL_LiveSetPositionInternal(con_entry,
												   cons[con_entry].specific.live.requested_offset_type,
												   cons[con_entry].specific.live.requested_offset,
												   XFALSE);

			XDEBUG_ASSERT(status == X_OK);
		}
	}
	else
	{
		XDEBUG_HIGH_REPORT_0(0u,"Not an IP live so not calling set speed and set position");
	}

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_LiveGetOffsetBasedPositionInternal(_in_ XUSHORT con_entry,
									  _in_ XPOSITION_OFFSET from_where, _out_ XDURATION *pPosition)
/*!<
  \Description:
  \Parameters:
      \- con_entry : The xcon to test
      \- from_where:  the offset from which pos is returned.
      \- pPosition :   returned positioned
  \Returns:
	X_OK - all is well (in async systems, if there is no stored position, X_ERROR is returned)
	Otherwise - an error happend
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveGetOffsetBasedPositionInternal")
	XSTATUS status = X_OK;

	/* DO NOT CHANGE THIS TO A SWITCH-CASE OR AN IF-ELSE
	   Because: get_position_type may change during the code
	   (The code must stay If-If */
	if (get_position_type == PANEL_GET_POSITION_SYNC)
	{
		XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPositionEX. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);
		status = XMW_CONN_GetPositionEx(cons[con_entry].xcon,from_where,PANEL_OFFSET_GET_TAG, pPosition);
		XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPositionEX. status:%d, offset:%d", status, *pPosition);

		if (status == X_OK)
		{
			cons[con_entry].specific.live.current_offset = *pPosition;
			cons[con_entry].specific.live.current_offset_valid = XTRUE;
		}

	}
	else
	{
		/* Not implemented now */
		status = XSTATUS_ERROR;
	}

	return status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_LiveGetPositionInternal(_in_ XUSHORT con_entry,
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
	XDEBUG_DEFINE_FUNC("PANEL_LiveGetPositionInternal")
	XSTATUS status = X_OK;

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
			cons[con_entry].specific.live.current_offset = *pOffset;
			cons[con_entry].specific.live.current_offset_valid = XTRUE;
		}
		else if (status == XSTATUS_ASYNCHRONOUS)
		{
			/* hmm.. this means that the system is asynchronous.. let's start the polling */
			/* flag that we are waiting for offset notification with a get tag */
			cons[con_entry].specific.live.pending_get_position = XTRUE;
			get_position_type = PANEL_GET_POSITION_ASYNC;
			XDEBUG_HIGH_REPORT_0(0u,"Found that XMW_CONN_GetPosition is retruned : ASYNC\n");
			PANEL_LivePositionTimerSetup();			/* Setup the get position timer */
		}
	}

	/* If we are in a async system - try to return the stored position */
	if (get_position_type == PANEL_GET_POSITION_ASYNC)
	{
		/* Now we do our best to return an offset */
		if (cons[con_entry].specific.live.current_offset_valid)
		{
			*pOffset = cons[con_entry].specific.live.current_offset;
			status = X_OK;
		}
		else
		{
			XDEBUG_WARNING_1(0u,"offset not yet valid for xcon(%d)\n", cons[con_entry].xcon);
			status = XSTATUS_ERROR;
		}
	}
	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_LiveOnActive(_in_ XUSHORT con_entry)
/*!<
  \Description: Start the Live postion polling
  \Parameters:
      \- live_xcon : Live xconnection
   \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveOnActive")
	XDURATION dummy_offset;

	/* Request an initial offset value, to set up the polling if needed,
	don't care if succeeds or failes */
	if(cons[con_entry].specific.live.is_ip_live)
	{
		XDEBUG_HIGH_REPORT_0(0u,"is ip live so start polling");
		PANEL_LiveGetPositionInternal(con_entry, &dummy_offset);

		/* Make sure that we have valid cached speed & offset values when we enter the active
		   state.
		   Please note: We assume that async middlewares will finish processing the set speed
		   and set position before we become active. If this is infact the case, the asserts
		   should not occure.
		   If the middleware doesn't gaurentee this behavior, i think, we need to add another
		   state to the panel, and make sure that the panel will enter the active state only
		   when the position & speed are valid */

		if(cons[con_entry].specific.live.requested_speed != XPVR_IP_LIVE_SPEED_ILLEGAL)
		{
			XDEBUG_ASSERT(cons[con_entry].specific.live.current_speed_valid == XTRUE);
		}

		if((cons[con_entry].specific.live.requested_offset_type != XPVR_IP_LIVE_ORIGIN_ILLEGAL)
			&& (cons[con_entry].specific.live.requested_offset != XPVR_IP_LIVE_OFFSET_ILLEGAL))
		{
			XDEBUG_ASSERT(cons[con_entry].specific.live.current_offset_valid == XTRUE);
		}

	}

	return X_OK;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_LiveSetOffset(_in_  XCONNECTION	live_xcon,
											  _in_  XPOSITION_OFFSET	offset_type,
											  _in_  XDURATION	offset)
/*!<
  \Description: Sets the position for a connection. Will handle the request counter and messages
                to the clients
  \Parameters:
      \- live_xcon : The live xconnection
      \- offset_type : The offset type (beginning, current or end)
     \- offset		 : The offset (Dough!)

  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_liveSetOffset")
	XSTATUS status;
	unsigned short con_entry;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_3(0u,"API Call xcon(%d) offset(%d) ofs_type(%d)", live_xcon, offset, offset_type);

	status = PANEL_GetEntryByXCon(live_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_LiveSetPositionInternal(con_entry, offset_type, offset, XTRUE);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", live_xcon);
	}

	PANEL_Unlock();

	XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

	return status;

}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS PANEL_LiveSetSpeed(_in_  XCONNECTION	 live_xcon,
										   _in_  XLONG			speed)
/*!<
  \Description: Sets the speed for a connection. Will handle the request counter and messages
                to the clients
  \Parameters:
      \- live_xcon : The live xconnection
      \- speed :    The speed to set
 \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveSetSpeed")
	XSTATUS status;
	unsigned short con_entry;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_2(0u,"API Call xcon(%d) speed(%d)", live_xcon, speed);

	status = PANEL_GetEntryByXCon(live_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_LiveSetSpeedInternal(con_entry, speed, XTRUE);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", live_xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

	PANEL_Unlock();
	return status;

}


/*---------------------------------------------------------------------------*/
PUBFUNC void PANEL_HandleInternalLiveSpeedMsg(_in_ XMSG * pMsg,
														 _in_ XUSHORT con_entry)
/*!<
  \Description: Handles the live speed notification. Will handle the request counter and messages
				to the clients
  \Parameters:
	  \- pMsg : The XMSG
	  \- con_entry :	INdex in the Pannel connection array
 \Returns: void
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalLiveSpeedMsg")

	XLONG	speed = PANEL_MSG_SPEED(pMsg);

	XDEBUG_HIGH_REPORT_2(0u,"Handling speed msg for xcon(%d) speed(%d)",
		PANEL_MSG_XCON(pMsg), speed);

	/* Discard any abnormal speeds..  */
	if ((speed <= LIVE_IP_MAX_SPEED) && (speed >= LIVE_IP_MIN_SPEED))
	{
		switch (PANEL_MSG_TYPE(pMsg))
		{
			/* This is an answer to a set position.. dec counter, notify user .. etc.. */
			case PANEL_INTERNAL_MSG_48_SET_SPEED:
				/* Reduce counter only in case this is an answer to a set speed request */
				if (XDEBUG_CHECK1(cons[con_entry].specific.live.speed_requests_counter > 0))
				{
					cons[con_entry].specific.live.speed_requests_counter--;
				}
				PANEL_NotifySpeed(con_entry, speed);
				break;

			/* No special behavior for the first get speed request */
			case PANEL_INTERNAL_MSG_48_GET_SPEED:
				/* No special behavior for the first get speed request */
				break;

			/* External (unsolicited) position reports */
			case PANEL_INTERNAL_MSG_48_UNSO_SPEED:
				XDEBUG_WARNING_0(0u,"Why PANEL_INTERNAL_MSG_48_UNSO_SPEED for Live xcon?? ");
				break;

			default:
					XDEBUG_ASSERT_ZERO("Unknown speed message type");
		}

		/* In any case, remember the current offset */
		cons[con_entry].specific.live.current_speed = speed;
		cons[con_entry].specific.live.current_speed_valid = XTRUE;

	}
	else
	{
		XDEBUG_ERROR_1(0u,"xcon(%d) Discarding abnormal speed", PANEL_MSG_XCON(pMsg));
	}
}

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalLivePositionMsg(_in_ XMSG * pMsg,
															_in_ XUSHORT con_entry)
/*!<
  \Description: Handle the live position message. Will handle the request counter and messages
				to the clients
  \Parameters:
	  \- pMsg : The XMSG
	  \- con_entry :	INdex in the Pannel connection array
  \Returns: void
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalLivePositionMsg")

	XDEBUG_HIGH_REPORT_2(0u,"Handling position msg for xcon(%d) pos(%d)",
		PANEL_MSG_XCON(pMsg),
		PANEL_MSG_OFFSET(pMsg));

		switch (PANEL_MSG_TYPE(pMsg))
		{
			/* This is the periodic timer's get position's answer... it's no longer pending */
			case PANEL_INTERNAL_MSG_48_GET_POS:
				cons[con_entry].specific.live.pending_get_position = XFALSE;
				break;

			/* This is an answer to a set position.. . */
			case PANEL_INTERNAL_MSG_48_SET_POS:
				if (XDEBUG_CHECK1(cons[con_entry].specific.live.position_requests_counter > 0))
					cons[con_entry].specific.live.position_requests_counter--;
				PANEL_NotifyPosition(con_entry, PANEL_MSG_OFFSET(pMsg));
				break;

			/* External (unsolicited) position reports */
			case PANEL_INTERNAL_MSG_48_UNSO_POS:
				XDEBUG_WARNING_0(0u,"Why PANEL_INTERNAL_MSG_48_UNSO_POS for Live xcon?? ");
				break;

			default:
				XDEBUG_ASSERT_ZERO("Unknown live position message type");
		}

		/* In any case, remember the current offset */
		cons[con_entry].specific.live.current_offset = PANEL_MSG_OFFSET(pMsg);
		cons[con_entry].specific.live.current_offset_valid = XTRUE;

}

/*=====================================================================================*/
PUBFUNC void PANEL_HandleInternalLiveEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{

	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalLiveEofMsg")

	XDEBUG_HIGH_REPORT_1(0u,"Handling EOF msg for live xcon(%d)",PANEL_MSG_XCON(pMsg));

	switch (PANEL_MSG_EOF_POSITION(pMsg))
	{

		/*This case occurs when there is pause expiry in OTT */
		case XEOF_POSITION_SERVER_BUFFER_DEPTH_EXPIRED :
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_LIVE_SERVER_BUFFER_DEPTH_EXPIRED);
			break;

		/*Below 2 cases may not occur for LIVE .But added for future support */
		case XEOF_POSITION_BEGIN:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_LIVE_BOF_REACHED);
			break;

		case XEOF_POSITION_END:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_LIVE_EOF_REACHED);
			break;

		default:
			XDEBUG_ASSERT_ZERO("Unknown EOF msg");
	}
}


/*===========================================================================*/


/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_LiveGetSpeed(_in_	XCONNECTION	live_xcon,
								   _out_ XLONG			*pSpeed)
/*!<
  \Description: Gets the speed for a connection.
  \Parameters:
	  \- live_xcon : The live xconnection
	  \- pspeed :	The speed of the xconnection
  \Returns: X_OK for success, All others indicate error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveGetSpeed")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", live_xcon);

	status = PANEL_GetEntryByXCon(live_xcon, &con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.live.current_speed_valid)
		{
			*pSpeed = cons[con_entry].specific.live.current_speed;
		}
		else
		{
			XDEBUG_WARNING_1(0u,"Speed not yet valid for xcon(%d)\n", live_xcon);
			status = XSTATUS_ERROR;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", live_xcon);
	}

	if (status != X_OK)
	{
		*pSpeed = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET speed(%d) status(%d)", *pSpeed, status);

	PANEL_Unlock();

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_LiveGetOffset(_in_  XCONNECTION	live_xcon,
									 _out_ XDURATION	*pOffset)
/*!<
  \Description: Gets the speed for a connection.
  \Parameters:
	  \- live_xcon : The live xconnection
	  \- pOffset :	The offset of the xconnection
  \Returns: X_OK for success, All others indicate error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveGetOffset")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", live_xcon);

	status = PANEL_GetEntryByXCon(live_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_LiveGetPositionInternal(con_entry, pOffset);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", live_xcon);
	}

	if (status != X_OK)
	{
		*pOffset = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET offset(%d) status(%d)", *pOffset, status);

	PANEL_Unlock();

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_LiveGetOffsetBasedPosition(_in_  XCONNECTION	live_xcon,
									 _in_ XPOSITION_OFFSET from_where, _out_ XDURATION	*pPosition)
/*!<
  \Description: Gets the position for a connection.
  \Parameters:
	  \- live_xcon : The live xconnection
	  \- from_where :	The offset of the xconnection
	  \- pPosition : the actual position.
  \Returns: X_OK for success, All others indicate error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveGetOffsetBasedPosition")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", live_xcon);

	status = PANEL_GetEntryByXCon(live_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_LiveGetOffsetBasedPositionInternal(con_entry,from_where,pPosition);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", live_xcon);
	}

	if (status != X_OK)
	{
		*pPosition = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET offset(%d) status(%d)", *pPosition, status);

	PANEL_Unlock();

	return status;
}

/*=====================================================================================*/
PRVFUNC XSTATUS PANEL_LivePositionTimerStop(void)
/*!<
  \Description: Stops the position alarm system, should be called at the stop of IP live
  \Parameters:
      \- void : None
  \Returns: X_OK if all is well, otherwise X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_LivePositionTimerStop")

	XSTATUS status = X_OK;

	status = ALARM_ClearREL(&position_alarm);

    if (status == X_OK) {
		get_position_type = PANEL_GET_POSITION_SYNC;
		XDEBUG_HIGH_REPORT_0(0u,"Stopped live position timer!\n");
	}

	return status;
}
/*=====================================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalLiveAlarm(_in_ XMSG * pMsg)
/*!<
  \Description: Handles the Live position polling Alarm.
  \Parameters:
	  \- pMsg : Pointer to XMSG containing the Alarm message
  \Returns: Void
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalLiveAlarm")

	XDURATION duration;
	XSTATUS status;
	XUSHORT con_entry;
	XBOOL found_live_ip_xconn = XFALSE;

	/* Go through all the live xconnections and execute get position for each */

	for (con_entry=0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++)
	{
		/* Is this a Ip live xcon? */
		if (PANEL_IsInUse(con_entry)
			&& (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)
			&& (cons[con_entry].specific.live.is_ip_live == XTRUE)
			)
		{
		    found_live_ip_xconn = XTRUE;
			/* filter out xcon's that have unsuitable states for getposition */
			switch (cons[con_entry].state)
			{
				case PANEL_STATE_CONNECTED:
				case PANEL_STATE_ACTIVATING:
				case PANEL_STATE_ACTIVE:
				case PANEL_STATE_SUSPENDED_CONFIGURE:
				case PANEL_STATE_SUSPENDED_RUN:
					/* Make sure this xcon is not already waiting for a get position message */
					if (cons[con_entry].specific.live.pending_get_position == XFALSE)
					{
						/* Start the asynchronous get position */
						XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);
						status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, &duration);
						XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, duration);

						if (status == X_OK)
						{
							cons[con_entry].specific.live.current_offset = duration;
							cons[con_entry].specific.live.current_offset_valid = XTRUE;
						}
						else if (status == XSTATUS_ASYNCHRONOUS)
						{
							cons[con_entry].specific.live.pending_get_position = XTRUE;
						}
						else
						{
							XDEBUG_ERROR_2(0u,"Periodic get position for xcon(%d) failed with status(%d)",cons[con_entry].xcon, status);
						}
					}
					break;

                case PANEL_STATE_STOPPING:
				case PANEL_STATE_WAIT_USER_RELEASE:
				case PANEL_STATE_DISCONNECTING:
					PANEL_LivePositionTimerStop();

				default:
					break;
			}
		}
	}
    if (found_live_ip_xconn == XFALSE)
	{
		XDEBUG_HIGH_REPORT_0(0u,"No ip live xconnection anymore so stopping live position timer!\n");
		PANEL_LivePositionTimerStop();
    }
}

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP

PUBFUNC XSTATUS PANEL_LiveSelectAVService(
						 _in_  XCONNECTION	Live_xcon,
						 _in_  XLOCATOR	*src,
						 _in_  XLONG	speed,
						 _in_  XPOSITION_OFFSET	offset_type,
						 _in_  XDURATION offset)
{
	XDEBUG_DEFINE_FUNC("PANEL_SelectAVService")

	XSTATUS			status = X_OK;
	XUSHORT			con_entry;
	PANEL_MESSAGE 	msg;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
		XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	PANEL_Lock();

	PANEL_GetEntryByXCon(Live_xcon, &con_entry);

	if (status == X_OK)
	{
		PANEL_GetEntryByXCon(Live_xcon,&con_entry);

		/* Reset all the variables */
		cons[con_entry].actual_start_time						= invalid_time;
    	cons[con_entry].actual_end_time	    					= invalid_time;
		cons[con_entry].allow_run								= XFALSE;
		cons[con_entry].allow_release							= XFALSE;
		cons[con_entry].has_been_active							= XFALSE;
		cons[con_entry].has_been_connected						= XFALSE;
		cons[con_entry].meta_context_handle_valid				= XFALSE;

		cons[con_entry].specific.live.requested_speed    		= speed;
		cons[con_entry].specific.live.requested_offset   		= offset;
		cons[con_entry].specific.live.requested_offset_type 	= offset_type;

		cons[con_entry].specific.live.position_requests_counter = 0;
		cons[con_entry].specific.live.speed_requests_counter 	= 0;
		cons[con_entry].specific.live.current_offset 			= 0;
		cons[con_entry].specific.live.current_speed 			= 0;
		cons[con_entry].specific.live.current_offset_valid 		= XFALSE;
		cons[con_entry].specific.live.current_speed_valid  		= XFALSE;
		cons[con_entry].specific.live.pending_get_position 		= XFALSE;


		TYPE2STR_EAPI_XLOCATOR (src, src_str);

		XDEBUG_EXTBEFORE_2(0u, "XMW_SelectAVService. xcon:%u  src:%s",Live_xcon,src_str);

		status = XMW_SelectAVService(Live_xcon, src);

		XDEBUG_EXTAFTER_1(0u, "XMW_SelectAVService. status:%d", status);

		PANEL_Fsm(con_entry,PANEL_EVENT_USER_CONFIGURE, 0);

		switch(status)
		{
			case XSTATUS_ASYNCHRONOUS:
				break;

			case XSTATUS_ERROR :
			{
				/* we should move our pannel state machine to PANEL_EVENT_CONNECTED_WARN state
				So we send XCONN_CONNECT_RESULT_WARNING to the PANEL. After receiving it panel
				will  move to suspend_configure state and a warning will be send to the live module*/
				PANEL_MSG_CLASS   (&msg) = PSC_MSG_CLASS;
				PANEL_MSG_TYPE		(&msg) = PANEL_INTERNAL_MSG_48_CONNECT;
				PANEL_MSG_XCON		(&msg) = Live_xcon;
				PANEL_MSG_REASON	(&msg) = XCONN_CONNECT_RESULT_WARNING;
				PANEL_SendMsgInternal   (&msg);
				/*  But since we have the xconnection so tell live module that the configuring
				      of xcon is successfull*/
				status = XSTATUS_OK;
			}break;

			case XSTATUS_PARAM_ERROR :
				status = XSTATUS_ERROR;
				break;

			default :
				XDEBUG_WARNING_1(0u,"Unexpected status (%d)", status);

		}

	}

	if (status == XSTATUS_ASYNCHRONOUS)
	{
		status = XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u,"API ret xcon(%d) status(%d)", Live_xcon, status);

	PANEL_Unlock();

	return status;
}

#endif
/*===========================================================================*/

