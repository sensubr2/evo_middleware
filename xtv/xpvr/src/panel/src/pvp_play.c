/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Handles Play related tasks


  ASynchronous Get Position and Get Speed mechanism :

  There are some MiddleWares that provide an asynchronous get position & get speed (Core 4 ex.)
  The PSC can't handle asynchronous get position & speed, therefore, the panel provides a
  synchronous get position and speed.

  Get Position details :

  Whenever a play xconnection reaches the active state, the panel will try to issue a get
  position. If the reply is syhnchronous, then no special behavior is done for get position.
  If the reply was asynchronous, the panel activates a timer (only once!, the timer is for
  all the xconnections). The timer callback sends the panel a timer message, and the panel
  upon receiving this message issues a get position. The answer to this get position is saved
  and to be reported to the PSC whenever the PSC tries to get position.

  When the middleware answers, asynchornously, get position requests, it uses the same callback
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


  ===========================================================================
  VSS file:    $Workfile: PvP_play.c $    $Revision: 16 $
  VSS last change:    $Author: Ymirsky $    $Date: 6/29/04 5:48p $    $Modtime: 6/29/04 5:21p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_play.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "dbag.h"
#include "pvr_utils.h"

/* system include files */
#include "alarm.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_PLAY", PVR)

#define PLAY_MAX_SPEED 1000000				/* Max allowed speed in the system */
#define PLAY_MIN_SPEED -1000000				/* Min allowed speed in the system */

/* This is for simulating async behavior on a non async system */
#ifdef SIMULATE_ASYNC
#define XMW_CONN_GetPosition XMW_CONN_GetPosition_Async
#define XMW_CONN_GetSpeed XMW_CONN_GetSpeed_Async
#endif

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/


static PANEL_GET_POSITION_TYPE get_position_type = PANEL_GET_POSITION_SYNC;
										/* whether or not XMW_CONN_GetPosition
											   may return an async answer, assume a 
											   synchronous system at init time */

static ALARM_REL position_alarm;		/* the alarm struct for the position alarm */


/*****************************************************************************\
  \Constants
\*****************************************************************************/


#define PANEL_PLAY_ALARM_FREQ_IN_MILLI 1000   /* Frequency of the play alarm */
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* To remove warnings for functions used only in */
/* DEBUG builds. See "pvr_utils.h"				 */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS PANEL_PlayAlarmCallback (struct _ALARM_REL *pTimer);

PRVFUNC XSTATUS PANEL_PlayPositionTimerSetup(void);

PRVFUNC XSTATUS PANEL_PlaySetPositionInternal(_in_  XUSHORT				con_entry,
											  _in_  XPOSITION_OFFSET	offset_type,
											  _in_  XDURATION			offset,
											  _in_  XBOOL				send_message);

PRVFUNC XSTATUS PANEL_PlaySetSpeedInternal(_in_  XUSHORT		con_entry,
										   _in_  XLONG			speed,
										   _in_  XBOOL          send_message);

PRVFUNC XSTATUS PANEL_PlayGetPositionInternal(_in_ XUSHORT con_entry,
												_out_ XDURATION *pOffset);

#ifdef XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
PRVFUNC XSTATUS PANEL_PlayConfigureConn(  _in_  XCONNID	con_id,
										 _in_  XLOCATOR	*src,
										 _in_  XLOCATOR	*dest,
										 _in_  XLONG	speed,
										 _in_  XPOSITION_OFFSET	offset_type,
										 _in_  XDURATION offset,
										 _out_ XCONNECTION	*pPlay_xcon);
#endif

PRVFUNC XBOOL TestInvalidUI64 (XI64 *varToTest);
PRVFUNC XSTATUS SetInvalidUI64 (XI64 *varToSet);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_PlayConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_  XLONG	speed,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION offset,
									 _in_  XBOOL is_uplayer,
                                                                         _in_  XCONNECTION subt_reuse_xcon,
									 _out_ XCONNECTION	*pPlay_xcon)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayConfigure")
	XSTATUS			status = X_OK;
	unsigned short	con_entry;

#ifndef XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
#endif /* !XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC */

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
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
		cons[con_entry].con_type				=   PANEL_XCON_TYPE_PLAY;
#else		
			cons[con_entry].con_type				=   PANEL_XCON_TYPE_UPLAY;
#endif		
		cons[con_entry].Tuner_num				=	TUNER_ID_INVALID;
		cons[con_entry].specific.play.requested_speed    = speed;
		cons[con_entry].specific.play.requested_offset   = offset;
		cons[con_entry].specific.play.requested_offset_type = offset_type;

		cons[con_entry].specific.play.position_requests_counter = 0;
		cons[con_entry].specific.play.speed_requests_counter = 0;

		cons[con_entry].specific.play.current_offset_valid = XFALSE;
		cons[con_entry].specific.play.current_speed_valid = XFALSE;

		cons[con_entry].specific.play.pending_get_position = XFALSE;
		SetInvalidUI64(&cons[con_entry].specific.play.new_ev_meta_packet);
		SetInvalidUI64(&cons[con_entry].specific.play.new_ev_meta_offset);

#ifdef XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
		/* if there is support for multiple audio/subtitles stream */
		status = PANEL_PlayConfigureConn(   
										 con_id,
										 src,
										 dest,
										 speed,
										 offset_type,
										 offset,
										 &cons[con_entry].xcon);

#else /* !XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC*/
		TYPE2STR_EAPI_XLOCATOR (src, src_str);
		TYPE2STR_EAPI_XLOCATOR (dest, dest_str);

		XDEBUG_EXTBEFORE_5(0u, "XMW_CONN_Configure. con_id:%d, src:%s, dest:%s, sharing xcon:%u, recourse type:%u",
			con_id, src_str, dest_str, XCONNECTION_INVALID, XRESOURCE_TYPE_UNSPECIFIED);

                status = XMW_CONN_Configure (
                        con_id,
                        src,
                        dest,
                        pPlay_xcon,
                        subt_reuse_xcon,
                        XRESOURCE_TYPE_UNSPECIFIED
                        );

                        XDEBUG_EXTAFTER_2(0u, "XMW_CONN_Configure. status:%d, xcon:%u", status, cons[con_entry].xcon);
#endif  /* XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC */

		if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
		{

			cons[con_entry].xcon = *pPlay_xcon;
			
			/* Debug print out for Log analyzer (relates the XCON and the TUNER) -
			   In playback this printout is done for completeness */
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
		*pPlay_xcon = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pPlay_xcon, status);

	PANEL_Unlock();

	return status;
}


/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_PlayPreRunCon(_in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayPreRunCon")
	XSTATUS status = X_OK;

	/* Set the speed */
	status = PANEL_PlaySetSpeedInternal(
				con_entry, cons[con_entry].specific.play.requested_speed,	XFALSE);

	XDEBUG_ASSERT(status == X_OK);

    /*For ENABLE_MEDIA_GATEWAY and ENABLE_PVR_WITH_DRM set position is  handled in core SetStartPosition() function*/
#if !(defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM))
	/* Set the position */
	status = PANEL_PlaySetPositionInternal(con_entry,
										   cons[con_entry].specific.play.requested_offset_type,
										   cons[con_entry].specific.play.requested_offset,
										   XFALSE);

	XDEBUG_ASSERT(status == X_OK);
#endif

	return status;
}
/* 22032013: Change done for MRDVR CD:Bill On View Start */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_PlayGetPositionInternal(_in_ XUSHORT con_entry,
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
	XDEBUG_DEFINE_FUNC("PANEL_PlayGetPositionInternal")
	XSTATUS status = X_OK;
/*CQ453143 get_position_type is already declared globally no need to declare it locally again, 
			this will create problems, so commented the same*/
	/*static PANEL_GET_POSITION_TYPE get_position_type = PANEL_GET_POSITION_SYNC;*/

	/* DO NOT CHANGE THIS TO A SWITCH-CASE OR AN IF-ELSE
	   Becasue: get_position_type may change during the code
	   (The code must stay If-If */
	if (get_position_type == PANEL_GET_POSITION_SYNC)
	{
			XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);

			status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, pOffset);

			XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, *pOffset);

			if (status == X_OK)
			{
				cons[con_entry].specific.play.current_offset = *pOffset;
				cons[con_entry].specific.play.current_offset_valid = XTRUE;

				if(	(cons[con_entry].specific.play.timer_started == XFALSE )
					&& (cons[con_entry].specific.play.monitoring_enabled == XTRUE ))
				{
					status = PANEL_PlayPositionTimerSetup();
					
					XDEBUG_LOW_REPORT_1 ( 0u, "TimerStart status:%d", status );

					if(status==X_OK)						
						cons[con_entry].specific.play.timer_started = XTRUE;
					
				}
				
			}
			else if (status == XSTATUS_ASYNCHRONOUS)
			{
				/* hmm.. this means that the system is asynchronous.. let's start the polling */
						/* flag that we are waiting for offset notification with a get tag */
				cons[con_entry].specific.play.pending_get_position = XTRUE;

				get_position_type = PANEL_GET_POSITION_ASYNC;

				XDEBUG_HIGH_REPORT_0(0u,"Found that XMW_CONN_GetPosition is retruned : ASYNC\n");

				PANEL_PlayPositionTimerSetup();			/* Setup the get position timer */
				cons[con_entry].specific.play.timer_started = XTRUE;

			}
			
	}

	/* If we are in a async system - try to return the stored position */
	if (get_position_type == PANEL_GET_POSITION_ASYNC)
	{
		/* Now we do our best to return an offset */
		if (cons[con_entry].specific.play.current_offset_valid)
		{
			*pOffset = cons[con_entry].specific.play.current_offset;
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
/* 22032013: Change done for MRDVR CD:Bill On View End */

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_PlayOnActive(_in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayOnActive")
	XDURATION dummy_offset;


	/* Request an initial offset value, to set up the polling if needed,
	don't care if succeeds or failes */
	PANEL_PlayGetPositionInternal(con_entry, &dummy_offset);

	/* Make sure that we have valid cached speed & offset values when we enter the active
	   state.
	   Please note: We assume that async middlewares will finish processing the set speed
	   and set position before we become active. If this is infact the case, the asserts
	   should not occure.
	   If the middleware doesn't gaurentee this behavior, i think, we need to add another
	   state to the panel, and make sure that the panel will enter the active state only
	   when the position & speed are valid */
	XDEBUG_ASSERT(cons[con_entry].specific.play.current_speed_valid == XTRUE);
	XDEBUG_ASSERT(cons[con_entry].specific.play.current_offset_valid == XTRUE);

	return X_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_PlayPositionTimerSetup(void)
/*!<
  \Description: Sets up the alarm system, should be called only once
  \Parameters:
      \- void : None
  \Returns: X_OK if all is well, otherwise X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayPositionTimerSetup")

	XSTATUS status = X_OK;
	 XBOOL   first_time = XTRUE;
	 
	/*CQ453143 the position alarm is already globally declared, No need to define it locally again
	   similarly the var first_time should not be static*/
	/*static ALARM_REL position_alarm;*/		/* the alarm struct for the position alarm */

	if (XDEBUG_CHECK_ABORT(first_time == XTRUE))
	{
		position_alarm.milli = PANEL_PLAY_ALARM_FREQ_IN_MILLI;
		position_alarm.repeat = XTRUE;
		position_alarm.timer_proc = PANEL_PlayAlarmCallback;
		position_alarm.userdata = 0;

		status = ALARM_SetREL(&position_alarm);

		XDEBUG_ASSERT(status == X_OK);

		XDEBUG_HIGH_REPORT_0(0u,"Play timer was set up");


		first_time = XFALSE;
	}

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_PlaySetSpeed(_in_  XCONNECTION	play_xcon,
									_in_  XLONG			speed)

{
	XDEBUG_DEFINE_FUNC("PANEL_SetSpeed")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_2(0u,"API Call xcon(%d) speed(%d)", play_xcon, speed);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_PlaySetSpeedInternal(con_entry, speed, XTRUE);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

	PANEL_Unlock();
	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_PlayGetSpeed(_in_	XCONNECTION	play_xcon,
								   _out_ XLONG			*pSpeed)
{
	XDEBUG_DEFINE_FUNC("PANEL_GetSpeed")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", play_xcon);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.play.current_speed_valid)
		{
			*pSpeed = cons[con_entry].specific.play.current_speed;
		}
		else
		{
			XDEBUG_WARNING_1(0u,"Speed not yet valid for xcon(%d)\n", play_xcon);
			status = XSTATUS_ERROR;
		}

	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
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
PUBFUNC XSTATUS PANEL_PlayIsWaitingSpeedRequest(_in_  XCONNECTION	play_xcon,
												 _out_ XBOOL	*pIs_speed_request)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayIsWaitingSpeedRequest")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", play_xcon);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.play.speed_requests_counter > 0)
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
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET IsWaiting(%d) status(%d)",
		*pIs_speed_request, status);

	PANEL_Unlock();

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_PlaySetOffset(_in_  XCONNECTION	play_xcon,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION offset)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlaySetOffset")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_3(0u,"API Call xcon(%d) offset(%d) ofs_type(%d)", play_xcon, offset, offset_type);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_PlaySetPositionInternal(con_entry, offset_type, offset, XTRUE);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
	}

	PANEL_Unlock();

	XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

	return status;
}
/* 22032013: Change done for MRDVR CD:Bill On View Start */


/*=====================================================================================*/

PUBFUNC XSTATUS PANEL_PositionMonitoring ( _in_ XCONNECTION 	play_xcon, XBOOL enable )
{
	XDEBUG_DEFINE_FUNC("PANEL_PositionMonitoring")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_LOW_REPORT_1(0u,"API CALL xcon(%d)", play_xcon);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	if (status == X_OK)
	{
		cons[con_entry].specific.play.monitoring_enabled = enable;
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
	}

	XDEBUG_LOW_REPORT_3 (0u, "ConEntry:%d enable:%d stat:%d", con_entry, enable, status );

	PANEL_Unlock();

	return status;

}


/* 22032013: Change done for MRDVR CD:Bill On View End */


/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_PlayGetOffset(_in_  XCONNECTION	play_xcon,
									 _out_ XDURATION	*pOffset)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayGetOffset")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", play_xcon);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_PlayGetPositionInternal(con_entry, pOffset);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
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
PUBFUNC XSTATUS PANEL_PlayIsWaitingOffsetRequest(_in_  XCONNECTION	play_xcon,
												  _out_ XBOOL	*pIs_offset_request)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayIsWaitingOffsetRequest")
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", play_xcon);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.play.position_requests_counter > 0)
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
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET IsWaiting(%d) status(%d)",
		*pIs_offset_request, status);

	PANEL_Unlock();

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_PlaySetPositionInternal(_in_  XUSHORT		con_entry,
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
	XDEBUG_DEFINE_FUNC("PANEL_PlaySetPositionInternal")
	XSTATUS status;

	XDEBUG_EXTBEFORE_4(0u, "XMW_CONN_SetPosition. xcon:%u, offset_type:%d, offset:%d, request_tag:%u",
		cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

	status = XMW_CONN_SetPosition (cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

	XDEBUG_EXTAFTER_1(0u,"XMW_CONN_SetPosition. status:%d", status);

	if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
	{
		/* Now that I am changing position, it is valid to get a metadata notification for a later packet even if I
		 * am rewinding.
		 */
		SetInvalidUI64(&cons[con_entry].specific.play.new_ev_meta_packet);
		SetInvalidUI64(&cons[con_entry].specific.play.new_ev_meta_offset);

		/* Jot down the last requested offset */
		cons[con_entry].specific.play.requested_offset		= offset;
		cons[con_entry].specific.play.requested_offset_type  = offset_type;

		if (status == XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
			cons[con_entry].specific.play.position_requests_counter++;
#ifdef XTVSER_CONFIG_AMS_PVR_SUPPORT
			/* send the message anyway, needed for AMS */
			PANEL_NotifyPosition(con_entry, offset);
#endif

		}
		else
		{	/* The status is X_OK we reached this point -> look at the previous if's */
			/* Record current position */
			cons[con_entry].specific.play.current_offset = offset;
			cons[con_entry].specific.play.current_offset_valid = XTRUE;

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
PRVFUNC XSTATUS PANEL_PlaySetSpeedInternal(_in_  XUSHORT		con_entry,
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
	XDEBUG_DEFINE_FUNC("PANEL_PlaySetSpeedInternal")
	XSTATUS status;

	XDEBUG_EXTBEFORE_3(0u,"XMW_CONN_SetSpeed. xcon:%u ,speed:%d, request_tag:%d",
		cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);

	status = XMW_CONN_SetSpeed (cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);

	XDEBUG_EXTAFTER_1(0u, "XMW_CONN_SetSpeed. status:%d", status);

	if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
	{
		/* if speed direction changed, clear last metadata packet received */
		if ((speed < 0 && cons[con_entry].specific.play.requested_speed >= 0) ||
				(speed > 0 && cons[con_entry].specific.play.requested_speed <= 0))
		{
			SetInvalidUI64(&cons[con_entry].specific.play.new_ev_meta_packet);
			SetInvalidUI64(&cons[con_entry].specific.play.new_ev_meta_offset);
		}

		/* Jot down the last requested speed */
		cons[con_entry].specific.play.requested_speed = speed;

		if (status == XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
			cons[con_entry].specific.play.speed_requests_counter++;
		}
		else
		{   /* The status is X_OK we reached this point -> look at the previous if's */
			/* Record current speed */
			cons[con_entry].specific.play.current_speed = speed;
			cons[con_entry].specific.play.current_speed_valid = XTRUE;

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
PUBFUNC XSTATUS PANEL_PlayGetOffsetAndRecordTime(_in_  XCONNECTION	play_xcon,
									 _out_ XDURATION /*XLONG*/	*pOffset,
									 _out_ XTIME	*pRecord_time)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayGetOffsetAndRecordTime")


	XUSHORT con_entry;
	XSTATUS status;
	META_STATUS	 meta_status = META_NOT_READY; // initialize to an error
	META_TIME timeOffsetMsec; // of kind XI64
	XULONG recordTimeAnsiSec;
	XLONG high=0;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", play_xcon);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	if (status == X_OK)
	{
		/* Make sure we have a valid meta_context_handle */
		if (cons[con_entry].meta_context_handle_valid)
		{
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
			meta_status = MetaGetPlaybackRecordTime	(cons[con_entry].meta_context_handle,
										 &timeOffsetMsec, &recordTimeAnsiSec);

			if (meta_status == META_SUCCESS)
			{
				XI64GetLong(&timeOffsetMsec, &high, (XULONG *) pOffset);
				pRecord_time -> time = recordTimeAnsiSec;
				pRecord_time -> milli = 0; /* no support for milli therefore 0 */
				status = X_OK;
			}
			else // meta_status NOT SUCCESS
			{
				status = XSTATUS_ERROR;
				XDEBUG_ERROR_2(0u,"xcon(%d), MetaGetPlaybackRecordTime failed with meta_status(%d)", play_xcon,meta_status);
			}
#endif
		}
        else // no valid meta_context_handle
		{
			status = XSTATUS_ERROR;
			XDEBUG_ERROR_1(0u,"xcon(%d), Invalid meta_context_handle", play_xcon);
			XDEBUG_ASSERT_ZERO("Invalid meta_context_handle");

		}
	}
	else // no entry of xcon
	{
		XDEBUG_ERROR_1(0u,"Bad parameter xcon(%d)", play_xcon);
	}

	if (status != X_OK)
	{
		*pOffset = 0;
		pRecord_time -> time = 0;
		pRecord_time -> milli = 0;
	}

	XDEBUG_HIGH_REPORT_3(0u,"API RET offset(%d) record_time->time (%d) status(%d)", *pOffset, pRecord_time -> time, status);

	PANEL_Unlock();

	return status;
}

/*===========================================================================*/

PUBFUNC void PANEL_HandleInternalPlayEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{

	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalPlayEofMsg")

	XDEBUG_HIGH_REPORT_1(0u,"Handling eof msg for xcon(%d)",PANEL_MSG_XCON(pMsg));

	switch (PANEL_MSG_EOF_POSITION(pMsg))
	{

		case XEOF_POSITION_BEGIN:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_PLAY_BOF_REACHED); // PLAY OR VOD_PLAY
			break;

		case XEOF_POSITION_END:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_PLAY_EOF_REACHED);
			break;
			
		case XEOF_POSITION_NETWORK_TIMEOUT:/*MR-DVR: Playback reached end of buffer due to network bandwidth issue at client side*/
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_NETWORK_PLAY_EOB_REACHED);
			break;		

		case XEOF_POSITION_BUFFER_UNDERFLOW:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_ABR_VOD_BUFFER_UNDERFLOW);
			break;		
		case XEOF_POSITION_UNDERFLOW_RECOVERED:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_ABR_VOD_UNDERFLOW_RECOVERED);
			break;	

		default:
			XDEBUG_ASSERT_ZERO("Unknown EOF msg");
	}
}


/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlaySpeedMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalPlaySpeedMsg")

	XLONG	speed = PANEL_MSG_SPEED(pMsg);

	XDEBUG_HIGH_REPORT_2(0u,"Handling speed msg for xcon(%d) speed(%d)",
		PANEL_MSG_XCON(pMsg), speed);

	/* Discard any abnormal speeds.. This corrects bugs in OpenTV */
	if ((speed <= PLAY_MAX_SPEED) && (speed >= PLAY_MIN_SPEED))
	{
		switch (PANEL_MSG_TYPE(pMsg))
		{
			/* This is an answer to a set position.. dec counter, notify user .. etc.. */
			case PANEL_INTERNAL_MSG_48_SET_SPEED:
				/* Reduce counter only in case this is an answer to a set speed request */
				if (XDEBUG_CHECK1(cons[con_entry].specific.play.speed_requests_counter > 0))
				{
					cons[con_entry].specific.play.speed_requests_counter--;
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
					XDEBUG_ASSERT_ZERO("Unknown speed message type");
		}

		/* In any case, remember the current offset */
		cons[con_entry].specific.play.current_speed = speed;
		cons[con_entry].specific.play.current_speed_valid = XTRUE;
	}
	else
	{
		XDEBUG_ERROR_1(0u,"xcon(%d) Discarding abnormal speed", PANEL_MSG_XCON(pMsg));
	}
}
/* 22032013: Change done for MRDVR CD:Bill On View Start */

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlayPositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalPlayPositionMsg")

	XDEBUG_HIGH_REPORT_2(0u,"Handling position msg for xcon(%d) pos(%d)",
		PANEL_MSG_XCON(pMsg),
		PANEL_MSG_OFFSET(pMsg));

		switch (PANEL_MSG_TYPE(pMsg))
		{
			/* This is the periodic timer's get position's answer... it's no longer pending */
			case PANEL_INTERNAL_MSG_48_GET_POS:

				cons[con_entry].specific.play.pending_get_position = XFALSE;

				break;

			/* This is an answer to a set position.. dec counter, notify user .. etc.. */
			case PANEL_INTERNAL_MSG_48_SET_POS:

				if (XDEBUG_CHECK1(cons[con_entry].specific.play.position_requests_counter > 0))
				{
					cons[con_entry].specific.play.position_requests_counter--;
				}

				PANEL_NotifyPosition(con_entry, PANEL_MSG_OFFSET(pMsg));
				break;

			/* External (unsolicited) position reports */
			case PANEL_INTERNAL_MSG_48_UNSO_POS:

				PANEL_NotifyPosition(con_entry, PANEL_MSG_OFFSET(pMsg));
				break;

			default:
				XDEBUG_ASSERT_ZERO("Unknown play position message type");
		}

		/* In any case, remember the current offset */
		cons[con_entry].specific.play.current_offset = PANEL_MSG_OFFSET(pMsg);
		cons[con_entry].specific.play.current_offset_valid = XTRUE;
		if(cons[con_entry].specific.play.monitoring_enabled == XTRUE)
		{
			/* Notify to upper layer */
			PANEL_NotifyOffset(con_entry, cons[con_entry].specific.play.current_offset );
		}
}
			
PUBFUNC void PANEL_GetPositionOffset(XUSHORT con_entry, XULONG *positions)
{
	XDEBUG_DEFINE_FUNC("PANEL_GetPositionOffset")
	*positions = 0;
			
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
	if (PANEL_IsInUse(con_entry) && (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAY))		
#else
	if (PANEL_IsInUse(con_entry) && (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY))	
#endif		
	{
		*positions = cons[con_entry].specific.play.current_offset;
	}
	}


/* 22032013: Change done for MRDVR CD:Bill On View End */

/*=====================================================================================*/
/* added this function for fixing CQ 267093*/
PRVFUNC XSTATUS PANEL_PositionTimerStop(void)
/*!<
  \Description: Stops the position alarm system, should be called at the stop of playback
  \Parameters: 
      \- void : None
  \Returns: X_OK if all is well, otherwise X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_PositionTimerStop")

	XSTATUS status = X_OK;

	status = ALARM_ClearREL(&position_alarm);

    if (status == X_OK) {
		get_position_type = PANEL_GET_POSITION_SYNC;
		XDEBUG_HIGH_REPORT_0(0u,"Stopped play position timer!\n");
	}

	return status;
}
/*=====================================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlayAlarm(_in_ XMSG * pMsg)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalPlayAlarm")

	XDURATION duration;
	XSTATUS status;
	XUSHORT con_entry;
	XBOOL found_play_xconn = XFALSE;


	UNUSED_ARG(*pMsg)

	/* Go through all the play xconnections and execute get position for each */

	for (con_entry=0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++)
	{
		/* Is this a play xcon? */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
		if (PANEL_IsInUse(con_entry) && (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAY))
#else
		if (PANEL_IsInUse(con_entry) && (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY))
#endif
		{
		    found_play_xconn = XTRUE;
			/* filter out xcon's that have unsuitable states for getposition */
			switch (cons[con_entry].state)
			{
				case PANEL_STATE_CONNECTED:
				case PANEL_STATE_ACTIVATING:
				case PANEL_STATE_ACTIVE:
				case PANEL_STATE_SUSPENDED_CONFIGURE:
				case PANEL_STATE_SUSPENDED_RUN:

					/* This is done to avoid repeated get position request when another get position request is already in progress */
					/* Make sure this xcon is not already waiting for a get position message */
					if (cons[con_entry].specific.play.pending_get_position == XFALSE)
					{
						/* Start the asynchronous get position */
                        XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);

						status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, &duration);

						XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, duration);

						if (status == X_OK)
						{
							cons[con_entry].specific.play.current_offset = duration;
							cons[con_entry].specific.play.current_offset_valid = XTRUE;

							if(cons[con_entry].specific.play.monitoring_enabled==XTRUE)
							{
							
								/* Notify to upper layer */
								PANEL_NotifyOffset(con_entry, duration );
								
							}
						}
						else if (status == XSTATUS_ASYNCHRONOUS)
						{
							cons[con_entry].specific.play.pending_get_position = XTRUE;
						}
						else
						{
							XDEBUG_ERROR_2(0u,"Periodic get position for xcon(%d) failed with status(%d)",cons[con_entry].xcon, status);
						}
					}
					break;

				/*added fix CQ 267093 */
                case PANEL_STATE_STOPPING:
				case PANEL_STATE_WAIT_USER_RELEASE:
				case PANEL_STATE_DISCONNECTING:
					PANEL_PositionTimerStop();

				default:
					break;
			}
		}
	}
	/*added fix CQ 267093 */
    if (found_play_xconn == XFALSE)
	{
		XDEBUG_HIGH_REPORT_0(0u,"No play xconnection anymore so stopping play position timer!\n");
		PANEL_PositionTimerStop();

        }
}



/*=========================================================================*/
PUBFUNC void PANEL_PlayReachedMetadataPosition    (
										_in_ META_CONTEXT		contextHandle,
										_in_ XCONNECTION		metadata_xcon,
										_in_ const char			*dataBuffer,
										_in_ unsigned int		dataLength,
                                        _in_ META_TIME			dataOffset,
                                        _in_ META_PACKET_NUM	dataPacketNumber)
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayReachedMetadataPosition")
    XSTATUS			status = X_OK;
	XUSHORT			con_entry;
	XULONG			reason;
    PSC_BOOKMARK	type = E_PSC_BOOKMARK_NULL;
	XLONG			h_dataOffset;
	XULONG			l_dataOffset;
    XLONG           p_time;
        XCONN_EXT_INFO  xconn_ext_info = {0};
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	XLONG			h_packet1;
	XLONG			h_packet2;
	XULONG			l_packet1;
	XULONG			l_packet2;
#endif

	UNUSED_ARG(dataPacketNumber)

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_2(0u,"metaCtx(%d) metaXcon(%d)",	contextHandle, metadata_xcon);

	status = PANEL_GetEntryByMetadataXCon(metadata_xcon, &con_entry);

	if (status == X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u,"found -> xcon(%d)", cons[con_entry].xcon);

   		cons[con_entry].meta_context_handle = contextHandle;
		cons[con_entry].meta_context_handle_valid = XTRUE;

        XI64GetLong(&dataOffset, &h_dataOffset, &l_dataOffset);//NEW_META_64
		/* For forwards compatability, adding new fields to the data stored in the metadata
		   files, should be done at the end of the existing data.
		*/

		if (dataLength==sizeof(reason)) { //support old files
			type=E_PSC_BOOKMARK_REACHED_INTERRUPTION;
			memcpy(&reason,dataBuffer,sizeof(reason));
		}
		else
		{
			memcpy(&type,dataBuffer,sizeof(type));
			XDEBUG_LOW_REPORT_1 (0u, " PANEL_PlayReachedMetadataPosition type [%d]", type);

			if (type == E_PSC_BOOKMARK_REACHED_CONTENT_INFO) 
			{
				status = PVR_DBAG_GetUintItem((XUCHAR *) dataBuffer+sizeof(type), CONTENT_INFO_DBAG_CGMS_A_TAG, &reason);
				XDEBUG_ASSERT(status == X_OK);
			}
			else if(type==E_PSC_BOOKMARK_REACHED_PARENTAL_RATING)
            {
                XCHAR parental_rating;

                memcpy(&parental_rating, dataBuffer+sizeof(type),sizeof(XCHAR));
                status = XMW_CONN_GetPosition(metadata_xcon,PANEL_OFFSET_GET_TAG,&p_time);
                xconn_ext_info.INFO.parental_rating_info.parental_rating = parental_rating;
                xconn_ext_info.INFO.parental_rating_info.p_rating_time = p_time/1000; /* sending time in seconds*/
                status = XMW_SetXconnExtendedInfo(
                    metadata_xcon, 
                    PARENTAL_RATING_INFO, 
                    &xconn_ext_info );

                XDEBUG_LOW_REPORT_1 (0u, "E_PSC_BOOKMARK_REACHED_PARENTAL_RATING> XMW_SetXconnExtendedInfo returns %d", status );
                status = XSTATUS_OK;
            }
            else if(type==E_PSC_BOOKMARK_REACHED_NEW_FINGERPRINT)
            {
        		FINGERPRINT_INFO	finger_print_info;

                memcpy(&finger_print_info, dataBuffer+sizeof(type),sizeof(finger_print_info));


                XDEBUG_LOW_REPORT_10(\
                            0u,
                            "MY_DEBUG_FINGERPRINT> VGCOFP: region_data %d %d %d %d %d %d %d %d %d %d\n",
                            finger_print_info.region_data[0],
                            finger_print_info.region_data[1],
                            finger_print_info.region_data[2],
                            finger_print_info.region_data[3],
                            finger_print_info.region_data[4],
                            finger_print_info.region_data[5],
                            finger_print_info.region_data[6],
                            finger_print_info.region_data[7],
                            finger_print_info.region_data[8],
                            finger_print_info.region_data[9]);

                XDEBUG_LOW_REPORT_1 (\
                        0u, \
                        "MY_DEBUG_FINGERPRINT> region data last byte:%d", \
                        finger_print_info.region_data[10] );
                xconn_ext_info.INFO.fingerprint_info = finger_print_info;
                status = XMW_SetXconnExtendedInfo(
                                metadata_xcon, 
                                FINGER_PRINT_INFO, 
                                &xconn_ext_info );

                XDEBUG_LOW_REPORT_1 (0u, "MY_DEBUG_FINGERPRINT> XMW_SetXconnExtendedInfo returns %d", status );
                
                status = XSTATUS_OK;

            }
			else
			{
				memcpy(&reason,dataBuffer+sizeof(type),sizeof(reason));
			}
		}

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
		if (type == E_PSC_BOOKMARK_REACHED_NEW_EVENT)
		{
		/* If we are rewinding and we get packet number >= to the last packet we received, then ignore this
		* notification. That is because the play driver implements rewind by jumping backwards and playing forwards.
		* Thus, we cross the bookmark three times.
		*/
			if ((cons[con_entry].specific.play.current_speed_valid == XTRUE) &&
			((cons[con_entry].specific.play.requested_speed < 0)
				|| (cons[con_entry].specific.play.current_speed < 0)) &&
			(TestInvalidUI64(&cons[con_entry].specific.play.new_ev_meta_packet) == XFALSE) &&
			XI64GE(&dataPacketNumber, &cons[con_entry].specific.play.new_ev_meta_packet)
			)
			{
				/* just log this information, but do nothing with it. */
				XI64GetLong(&dataPacketNumber, &h_packet1, &l_packet1);
				XI64GetLong(&cons[con_entry].specific.play.new_ev_meta_packet, &h_packet2, &l_packet2);
				XDEBUG_HIGH_REPORT_4(0u,"rewind: IGNORING packet %x:%x since it is after previous packet %x:%x",
					h_packet1, l_packet1, h_packet2, l_packet2);
			}
			else
			{
				XI64GetLong(&dataPacketNumber, &h_packet1, &l_packet1);
				XDEBUG_HIGH_REPORT_2(0u,"NOTIFYING packet %x:%x", h_packet1, l_packet1);

				cons[con_entry].specific.play.new_ev_meta_packet = dataPacketNumber;  /* set current packet number */
				/* jot down reported offset. We don't do anthing with this (for now) */
				cons[con_entry].specific.play.new_ev_meta_offset = dataOffset;
			
				PANEL_NotifyMetadataMsgs(con_entry, type, reason, l_dataOffset);
			}
		}
		else 
		{
			/* not an E_PSC_NOTIFY_INTERNAL_REACHED_NEW_EVENT message. Just notify */
			PANEL_NotifyMetadataMsgs(con_entry, type, reason, l_dataOffset);
		}
#else
		PANEL_NotifyMetadataMsgs(con_entry, (XUSHORT)type, reason, l_dataOffset);
#endif

    }
	else
	{
		XDEBUG_WARNING_1(0u,"Didn't find an xcon entry for meta_context(%d)", metadata_xcon);
	}

	PANEL_Unlock();

    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_PlayAlarmCallback (struct _ALARM_REL *pTimer)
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
	PANEL_MSG_TYPE		(&msg) = PANEL_INTERNAL_MSG_PLAY_ALARM;
	PANEL_MSG_REASON	(&msg) = (XULONG) pTimer->userdata;

	PANEL_SendMsgInternal   (&msg);

	return X_OK;
}

/* TODO : as soon as OCP will support XMW_CONN_ConfigConn, the ifdef below will be removed */
#ifdef XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_PlayConfigureConn( _in_  XCONNID	con_id,
										 _in_  XLOCATOR	*src,
										 _in_  XLOCATOR	*dest,
										 _in_  XLONG	speed,
										 _in_  XPOSITION_OFFSET	offset_type,
										 _in_  XDURATION offset,
										 _out_ XCONNECTION	*pPlay_xcon)
/*!<
  \Description: Since EPG is doing the stream_on also for playback pipe. 
		To support EPG stream on, the OCP calls to PROGRAM_ON in the connecting state, 
		So the play parameters (speed, offset) is needed while calling to configure.
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_PlayConfigureConn")
	XSTATUS			status = X_OK;
	XCONN_CONFIG_INFO	config_info;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = ""; 
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	config_info.config_type			= E_XCONN_CONFIG_TYPE_PLAY;
	config_info.conn_id				= con_id;
	config_info.resource_to_share	= XRESOURCE_TYPE_UNSPECIFIED;
	config_info.existing_connection	= XCONNECTION_INVALID;

	config_info.config_param.config_play_param.position_offset	= offset_type;
	config_info.config_param.config_play_param.speed			= speed;
	config_info.config_param.config_play_param.position_milli	= offset;

	TYPE2STR_EAPI_XLOCATOR (src, src_str);
	TYPE2STR_EAPI_XLOCATOR (dest, dest_str);

	XDEBUG_EXTBEFORE_9(0u, "XMW_CONN_ConfigConn. src:%s, dest:%s, config_type:%d, conn_id:%d,"
		"resource_to_share:%d, existing_connections:%u, position_offset:%d, speed:%d, position:%d",
		src_str, dest_str, config_info.config_type,
		config_info.conn_id,
		config_info.resource_to_share,
		config_info.existing_connection,
		config_info.config_param.config_play_param.position_offset,
		config_info.config_param.config_play_param.speed, 
		config_info.config_param.config_play_param.position_milli);

	status =  XMW_CONN_ConfigConn (	
			src,
			dest,
			&config_info,
			pPlay_xcon);
	
	XDEBUG_EXTAFTER_2(0u, "XMW_CONN_ConfigConn. status:%d, xcon:%u", status, *pPlay_xcon);

	return status;
}
#endif

/* these two functions are copies from similar versions in Meta_utl.c
Unfortunately, those functions are not exported. */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetInvalidUI64 (XI64 *varToSet)
/*!<
  \Description: Set an XI64 type variable to the largest 64byte signed long value.
		This is used by metadata to signify an invalid packet number
  \Parameters:
      \- varToSet : the XI64 variable to set
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	XI64SetLong(varToSet, 0x7fffffff, 0xffffffff);
	return(X_OK);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL TestInvalidUI64	(XI64 *varToTest)
/*!<
  \Description: Test an XI64 type variable to see if it is equal to the largest
		64byte signed long value. This is used by metadata to signify an invalid packet number
  \Parameters:
      \- varToTest : the XI64 variable to set
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	XI64 metaInvalidVal;
	REMOVE_UNUSED_FUNCTION_WARNING(TestInvalidUI64);

	SetInvalidUI64(&metaInvalidVal);

	if (XI64Equal(varToTest, &metaInvalidVal))
		return(XTRUE);
	else
		return(XFALSE);
}

/*=========================================================================*/
/* Simulation of 48 API ASynchronous GetPosition & GetSpeed on synchronous systems*/
#ifdef SIMULATE_ASYNC

#undef XMW_CONN_GetSpeed
#undef XMW_CONN_GetPosition

XSTATUS XMW_CONN_GetSpeed_Async(_in_ XCONNECTION connection,
					      _in_ XULONG		request_tag,
                          _out_ XLONG       *pSpeed)
{
	XSTATUS status;
	static XUSHORT counter = 0;

	if ( (status = XMW_CONN_GetSpeed(connection, request_tag, pSpeed) ) ==X_OK)
	{
		/* Simulate async only if ... */
		if ((++counter) % 3 == 0)
		{
			X48_CONN_Notify_Speed (connection, *pSpeed, request_tag);
			status = XSTATUS_ASYNCHRONOUS;
		}
	}
	return status;
}

XSTATUS XMW_CONN_GetPosition_Async(_in_ XCONNECTION       connection,
							 _in_ XULONG			request_tag,
                             _out_ XDURATION        *pPosition_milli)
{
	XSTATUS status;
	static XUSHORT counter = 0;

	if ( (status = XMW_CONN_GetPosition(connection, request_tag, pPosition_milli) ) ==X_OK)
	{
		/* Simulate async only if ... */
		if ((++counter) % 3 == 0)
		{
			X48_CONN_Notify_Position (connection, *pPosition_milli, request_tag);
			status = XSTATUS_ASYNCHRONOUS;
		}
	}
	return status;
}

#endif
