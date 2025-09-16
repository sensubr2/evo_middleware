/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

  ===========================================================================
  VSS file:    $Workfile: PvP_transcode.c $    $Revision: 0 $
  VSS last change:    $Author: sivakrishnal $    $Date: 04/05/13

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_transcode.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "alarm.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_TRANSCODE", PVR)


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/

#if 0
static PANEL_GET_POSITION_TYPE get_position_type = PANEL_GET_POSITION_SYNC;
										/* whether or not XMW_CONN_GetPosition
											   may return an async answer, assume a 
											   synchronous system at init time */

static ALARM_REL position_alarm;		/* the alarm struct for the position alarm */
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/


#define PANEL_TRANSCODE_ALARM_FREQ_IN_MILLI 1000   /* Frequency of the  alarm */
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#if 0

PRVFUNC XSTATUS PANEL_TranscodeSetPositionInternal(_in_  XUSHORT	con_entry);

PRVFUNC XSTATUS PANEL_TranscodeGetPositionInternal(_in_ XUSHORT con_entry,
												_out_ XDURATION *pOffset);
PRVFUNC XSTATUS PANEL_TranscodeAlarmCallback (struct _ALARM_REL *pTimer);

PRVFUNC XSTATUS PANEL_TranscodePositionTimerSetup(void);

PRVFUNC XSTATUS PANEL_TranscodePositionTimerStop(void);

#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*=====================================================================================*/


PUBFUNC XSTATUS PANEL_TranscodeConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _out_ XCONNECTION	*xcon,
									 _in_  XBOOL		is_partial_transcoding,
									 _in_  XDURATION	start_offset_in_ms,
									 _in_  XDURATION	end_offset_in_ms )
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodeConfigure")
	XSTATUS			status = X_OK;
	XUSHORT	con_entry = 0;
	
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";	
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";	 
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call con_id(%d)",con_id);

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
		cons[con_entry].con_type				=   PANEL_XCON_TYPE_TRANSCODE;
		cons[con_entry].specific.transcode.is_partial_transcoding = is_partial_transcoding;
		cons[con_entry].specific.transcode.start_offset_in_ms = start_offset_in_ms;
		cons[con_entry].specific.transcode.end_offset_in_ms = end_offset_in_ms;
#if 0
		cons[con_entry].specific.transcode.current_offset_valid = XFALSE;

		cons[con_entry].specific.transcode.pending_get_position = XFALSE;
#endif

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
			*xcon = cons[con_entry].xcon;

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
			*xcon = 0;
		}

	}
	else
	{
		XDEBUG_ASSERT_ZERO("cons full");
		status = XSTATUS_ERROR;
	}


	XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *xcon, status);

	PANEL_Unlock();

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_TranscodeStop(_in_ XCONNECTION xcon, XSTOP_MODE stop_mode)
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodeStop")
		
	XSTATUS status = X_OK;
	XUSHORT con_entry = 0;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

	status = PANEL_GetEntryByXCon(xcon,&con_entry);

	if (status == X_OK)
	{
		cons[con_entry].stop_mode = stop_mode;

		PANEL_Fsm(con_entry, PANEL_EVENT_USER_STOP, 0);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);

	PANEL_Unlock();

	return status;

}
/*================================================================================================*/

PUBFUNC XSTATUS PANEL_TranscodeSetPosition(
							_in_  XCONNECTION	play_xcon,
							_in_  XDURATION offset)

{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodeSetPosition")
		
	unsigned short 		con_entry;
	XSTATUS 			status;

	PANEL_Lock();

	XDEBUG_LOW_REPORT_2(0u,"API CALL xcon(%d) offset(%d)", play_xcon, offset);

	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	XDEBUG_LOW_REPORT_2(0u,"status:%d con_entry:%d", status, con_entry);

	if (status == X_OK)
	{
		status = XMW_CONN_SetPosition (cons[con_entry].xcon, XPOSITION_OFFSET_START, offset, PANEL_OFFSET_SET_TAG);

		XDEBUG_LOW_REPORT_1 (0u, "XMW_CONN_SetPosition returns %d", status );

		if(status==XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
		}
	}

	PANEL_Unlock();
	
	return status;
}


/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_TranscodePreRunCon(_in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodePreRunCon")
		
	XSTATUS status = X_OK;

	return status;
}

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_TranscodeGetOffset(_in_  XCONNECTION 	tc_xcon,
									 _out_ XDURATION	*pOffset)
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodeGetOffset")
#if 0
	XUSHORT con_entry = 0;
	XSTATUS status = X_OK;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", tc_xcon);

	status = PANEL_GetEntryByXCon(tc_xcon, &con_entry);

	if (status == X_OK)
	{
		status = PANEL_TranscodeGetPositionInternal(con_entry, pOffset);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", tc_xcon);
	}

	if (status != X_OK)
	{
		*pOffset = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API RET offset(%d) status(%d)", *pOffset, status);

	PANEL_Unlock();

	return status;
#endif
	return X_OK;
}


/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_TranscodeOnActive(_in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodeOnActive")
#if 0
	XDURATION dummy_offset = 0;


	/* Request an initial offset value, to set up the polling if needed,
	don't care if succeeds or failes */
	PANEL_TranscodeGetPositionInternal(con_entry, &dummy_offset);

	/* Make sure that we have valid cached speed & offset values when we enter the active
	   state.
	   Please note: We assume that async middlewares will finish processing the set speed
	   and set position before we become active. If this is infact the case, the asserts
	   should not occure.
	   If the middleware doesn't gaurentee this behavior, i think, we need to add another
	   state to the panel, and make sure that the panel will enter the active state only
	   when the position & speed are valid */
	XDEBUG_ASSERT(cons[con_entry].specific.transcode.current_offset_valid == XTRUE);
#endif
	return X_OK;
}

/*=====================================================================================*/

PUBFUNC void PANEL_HandleInternalTranscodeEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{

	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalTranscodeEofMsg")

	XDEBUG_HIGH_REPORT_1(0u,"Handling eof msg for xcon(%d)",PANEL_MSG_XCON(pMsg));

	switch (PANEL_MSG_EOF_POSITION(pMsg))
	{

		case XEOF_POSITION_END:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_TRANSCODE_EOF_REACHED);
			break;
			
		default:
			XDEBUG_ASSERT_ZERO("Unknown EOF msg");
	}
}


/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalTranscodePositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalTranscodePositionMsg")

#if 0
	XDEBUG_HIGH_REPORT_2(0u,"Handling position msg for xcon(%d) pos(%d)",
		PANEL_MSG_XCON(pMsg),
		PANEL_MSG_OFFSET(pMsg));

		switch (PANEL_MSG_TYPE(pMsg))
		{
			/* This is the periodic timer's get position's answer... it's no longer pending */
			case PANEL_INTERNAL_MSG_48_GET_POS:

				cons[con_entry].specific.transcode.pending_get_position = XFALSE;
				break;

			/* This is an answer to a set position. */
			case PANEL_INTERNAL_MSG_48_SET_POS:
			/* External (unsolicited) position reports */
			case PANEL_INTERNAL_MSG_48_UNSO_POS:
				break;

			default:
				XDEBUG_ASSERT_ZERO("Unknown position message type");
		}

		PANEL_NotifyPosition(con_entry, PANEL_MSG_OFFSET(pMsg));

		/* In any case, remember the current offset */
		cons[con_entry].specific.transcode.current_offset = PANEL_MSG_OFFSET(pMsg);
		cons[con_entry].specific.transcode.current_offset_valid = XTRUE;
#endif
}

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalTranscodeAlarm(_in_ XMSG * pMsg)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalTranscodeAlarm")

#if 0
	XDURATION duration = 0;
	XSTATUS status = X_OK;
	XUSHORT con_entry = 0;
	XBOOL found_tc_xconn = XFALSE;

	UNUSED_ARG(*pMsg)

	/* Go through all the xconnections and execute get position for each */

	for (con_entry=0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++)
	{
		if (PANEL_IsInUse(con_entry)
			&& (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE))
		{
		    found_tc_xconn = XTRUE;
			/* filter out xcon's that have unsuitable states for getposition */
			switch (cons[con_entry].state)
			{
				case PANEL_STATE_CONNECTED:
				case PANEL_STATE_ACTIVATING:
				case PANEL_STATE_ACTIVE:
				case PANEL_STATE_SUSPENDED_CONFIGURE:
				case PANEL_STATE_SUSPENDED_RUN:

					/* Make sure this xcon is not already waiting for a get position message */
					if (cons[con_entry].specific.transcode.pending_get_position == XFALSE)
					{

						/* Start the asynchronous get position */
                        XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);

						status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, &duration);

						XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, duration);

						if (status == X_OK)
						{
							cons[con_entry].specific.transcode.current_offset = duration;
							cons[con_entry].specific.transcode.current_offset_valid = XTRUE;
						}
						else if (status == XSTATUS_ASYNCHRONOUS)
						{
							cons[con_entry].specific.transcode.pending_get_position = XTRUE;
						}
						else
						{
							XDEBUG_ERROR_2(0u,"Periodic get position for xcon(%d) failed with status(%d)",cons[con_entry].xcon, status);
						}
					}
					break;

				default:
					break;
			}
		}
	}
    if (found_tc_xconn == XFALSE)
	{
		XDEBUG_HIGH_REPORT_0(0u,"No transcode xconnection anymore so stopping  position timer!\n");
		PANEL_TranscodePositionTimerStop();

    }
	
#endif
}

#if 0

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_TranscodeSetPositionInternal(_in_  XUSHORT	con_entry)
/*!<
  \Description: Sets the position for a connection.
  \Parameters:
      \- con_entry : The connection for the setting
  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodeSetPositionInternal")
	XSTATUS status = X_OK;

	XDEBUG_EXTBEFORE_4(0u, "XMW_CONN_SetPosition. xcon:%u, offset_type:%d, offset:%d, request_tag:%u",
		cons[con_entry].xcon, cons[con_entry].specific.transcode.requested_offset_type, cons[con_entry].specific.transcode.requested_offset, PANEL_OFFSET_SET_TAG);

	status = XMW_CONN_SetPosition (cons[con_entry].xcon, cons[con_entry].specific.transcode.requested_offset_type, cons[con_entry].specific.transcode.requested_offset, PANEL_OFFSET_SET_TAG);

	XDEBUG_EXTAFTER_1(0u,"XMW_CONN_SetPosition. status:%d", status);

	if (status == XSTATUS_OK)
	{
			/* Record current position */
			cons[con_entry].specific.transcode.current_offset = cons[con_entry].specific.transcode.requested_offset;
			cons[con_entry].specific.transcode.current_offset_valid = XTRUE;
	}
	else if(status == XSTATUS_ASYNCHRONOUS)
	{
		status = XSTATUS_OK;	
	}

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_TranscodeGetPositionInternal(_in_ XUSHORT con_entry,
												_out_ XDURATION *pOffset)
/*!<
  \Description: Get the current transcoding position
  \Parameters:
      \- con_entry : The xcon to test
      \- pOffset :   returned offset
  \Returns:
	X_OK - all is well (in async systems, if there is no stored position, X_ERROR is returned)
	Otherwise - an error happend
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodeGetPositionInternal")
		
	XSTATUS status = X_OK;

	if (get_position_type == PANEL_GET_POSITION_SYNC)
	{
			XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);

			status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, pOffset);

			XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, *pOffset);

			if (status == X_OK)
			{
				cons[con_entry].specific.transcode.current_offset = *pOffset;
				cons[con_entry].specific.transcode.current_offset_valid = XTRUE;
			}
			else if (status == XSTATUS_ASYNCHRONOUS)
			{
				/* hmm.. this means that the system is asynchronous.. let's start the polling */
						/* flag that we are waiting for offset notification with a get tag */
				cons[con_entry].specific.transcode.pending_get_position = XTRUE;

				get_position_type = PANEL_GET_POSITION_ASYNC;

				XDEBUG_HIGH_REPORT_0(0u,"Found that XMW_CONN_GetPosition is retruned : ASYNC\n");

				PANEL_TranscodePositionTimerSetup();			/* Setup the get position timer */
			}
	}

	/* If we are in a async system - try to return the stored position */
	if (get_position_type == PANEL_GET_POSITION_ASYNC)
	{
		/* Now we do our best to return an offset */
		if (cons[con_entry].specific.transcode.current_offset_valid)
		{
			*pOffset = cons[con_entry].specific.transcode.current_offset;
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

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_TranscodePositionTimerSetup(void)
/*!<
  \Description: Sets up the alarm system
  \Parameters:
      \- void : None
  \Returns: X_OK if all is well, otherwise X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodePositionTimerSetup")

	XSTATUS status = X_OK;


	position_alarm.milli = PANEL_TRANSCODE_ALARM_FREQ_IN_MILLI;
	position_alarm.repeat = XTRUE;
	position_alarm.timer_proc = PANEL_TranscodeAlarmCallback;
	position_alarm.userdata = 0;

	status = ALARM_SetREL(&position_alarm);

	XDEBUG_ASSERT(status == X_OK);

	XDEBUG_HIGH_REPORT_0(0u,"transcode timer was set up");


	return status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_TranscodeAlarmCallback (struct _ALARM_REL *pTimer)
/*!<
  \Description: Alarm's callback, done from the alarm's context
  \Parameters:
      \- pTimer : the alarm descriptor (see alarm.h)
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodeAlarmCallback")

    PANEL_MESSAGE msg;

	/* Let's handle this message from the panel's task .. */
	PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
	PANEL_MSG_TYPE		(&msg) = PANEL_INTERNAL_MSG_TRANSCODE_ALARM;
	PANEL_MSG_REASON	(&msg) = (XULONG) pTimer->userdata;

	PANEL_SendMsgInternal   (&msg);

	return X_OK;
}

/*=====================================================================================*/
PRVFUNC XSTATUS PANEL_TranscodePositionTimerStop(void)
/*!<
  \Description: Stops the position alarm system
  \Parameters: 
      \- void : None
  \Returns: X_OK if all is well, otherwise X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PANEL_TranscodePositionTimerStop")

	XSTATUS status = X_OK;

	status = ALARM_ClearREL(&position_alarm);

    if (status == X_OK) {
		get_position_type = PANEL_GET_POSITION_SYNC;
		XDEBUG_HIGH_REPORT_0(0u,"Stopped transcode position timer!\n");
	}

	return status;
}
/*=====================================================================================*/
#endif

