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
#include "pvp_transfer.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "dbag.h"
#include "pvr_utils.h"

/* system include files */
#include "alarm.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_TRANSFER", PVR)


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
/*****************************************************************************\
  \Constants
\*****************************************************************************/


#define PANEL_TRANSFER_ALARM_FREQ_IN_MILLI 1000   /* Frequency of the play alarm */
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* To remove warnings for functions used only in */
/* DEBUG builds. See "pvr_utils.h"				 */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS PANEL_TransferSetPositionInternal(_in_  XUSHORT		con_entry,
											 			  _in_  XULONG	offset,
											  _in_  XBOOL   send_message);





/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_TransferConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,							
									 _in_  XULONG byte_offset,
									 _out_ XCONNECTION	*pTransfer_xcon)
{
	XDEBUG_DEFINE_FUNC("PANEL_TransferConfigure")
	XSTATUS			status = X_OK;
	unsigned short	con_entry;

#ifndef XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
#endif /* !XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC */

	PANEL_Lock();

	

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
		cons[con_entry].con_type				=   PANEL_XCON_TYPE_TRANSFER;
		cons[con_entry].stop_mode 				= XSTOP_MODE_DEFAULT;

		cons[con_entry].specific.transfer.byte_offset    = byte_offset;

		cons[con_entry].specific.transfer.position_requests_counter = 0;
	
		cons[con_entry].specific.transfer.current_offset_valid = XFALSE;
		cons[con_entry].specific.transfer.stop_reason = 0;
		
		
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
			*pTransfer_xcon = cons[con_entry].xcon;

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
		*pTransfer_xcon = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pTransfer_xcon, status);

	PANEL_Unlock();

	return status;
}


/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_TransferPreRunCon(_in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_TransferPreRunCon")
	XSTATUS status = X_OK;
		
	/* Set the position */

	/* Set the position */
	if(cons[con_entry].specific.transfer.byte_offset!=0)
	{
		status = PANEL_TransferSetPositionInternal(con_entry,
										   cons[con_entry].specific.transfer.byte_offset,
										   XFALSE);
	}
	
	
	XDEBUG_ASSERT(status == X_OK);

	return status;
}

/*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_TransferSetPositionInternal(_in_  XUSHORT		con_entry,
											 			  _in_  XULONG	offset,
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
	XDEBUG_DEFINE_FUNC("PANEL_TransferSetPositionInternal")
	XSTATUS status;

	XDEBUG_EXTBEFORE_3(0u, "XMW_CONN_SetPosition. xcon:%u,  offset:%d, request_tag:%u",
		cons[con_entry].xcon,offset, PANEL_OFFSET_SET_TAG);
/*To have new API*/
	status = XMW_CONN_SetPosition (cons[con_entry].xcon, XPOSITION_OFFSET_START,offset, PANEL_OFFSET_SET_TAG);
	if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
	{
		/* Now that I am changing position, it is valid to get a metadata notification for a later packet even if I
		 * am rewinding.
		 */
		

		/* Jot down the last requested offset */
		cons[con_entry].specific.transfer.byte_offset		= offset;
	

		if (status == XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
			cons[con_entry].specific.transfer.position_requests_counter++;


		}
		else
		{	/* The status is X_OK we reached this point -> look at the previous if's */
			/* Record current position */
			cons[con_entry].specific.transfer.current_offset = offset;
			cons[con_entry].specific.transfer.current_offset_valid = XTRUE;

			if (send_message)
			{
				/* Send the speed message as the requested was executed already */
				PANEL_NotifyPosition(con_entry, offset);
			}
		}
	}

	XDEBUG_EXTAFTER_1(0u,"XMW_CONN_SetPosition. status:%d", status);

	return status;
}



/*===========================================================================*/

PUBFUNC XSTATUS PANEL_TransferStop (_in_  XCONNECTION	xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG 	stop_reason)
{
	XDEBUG_DEFINE_FUNC("PANEL_TransferStop")
		
	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_2(0u,"API call xcon(%d) stop_mode(%d)", xcon, stop_mode);

	status = PANEL_GetEntryByXCon(xcon,&con_entry);

	if (status == X_OK)
	{
		/* Save the stop mode so down the road when the stop is actually requested from
		   48, we'll know which stop mode to use */
		cons[con_entry].stop_mode = stop_mode;
		cons[con_entry].specific.transfer.stop_reason = stop_reason;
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
/*===========================================================================*/

PUBFUNC void PANEL_HandleInternalTransferEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{

	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalTransferEofMsg")

	XDEBUG_HIGH_REPORT_1(0u,"Handling eof msg for xcon(%d)",PANEL_MSG_XCON(pMsg));

	switch (PANEL_MSG_EOF_POSITION(pMsg))
	{

		case XEOF_POSITION_END:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_TRANSFER_EOF_REACHED);
			break;
			
		case XEOF_POSITION_NETWORK_TIMEOUT:/*MR-DVR: Playback reached end of buffer due to network bandwidth issue at client side*/
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_NETWORK_TRANSFER_EOB_REACHED);
			break;		

		default:
			XDEBUG_ASSERT_ZERO("Unknown EOF msg");
	}
}




/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalTransferPositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalTransferPositionMsg")

	XDEBUG_HIGH_REPORT_2(0u,"Handling position msg for xcon(%d) pos(%d)",
		PANEL_MSG_XCON(pMsg),
		PANEL_MSG_OFFSET(pMsg));

		switch (PANEL_MSG_TYPE(pMsg))
		{
			/* This is the periodic timer's get position's answer... it's no longer pending */

			/* This is an answer to a set position.. dec counter, notify user .. etc.. */
			case PANEL_INTERNAL_MSG_48_SET_POS:

				if (XDEBUG_CHECK1(cons[con_entry].specific.transfer.position_requests_counter > 0))
				{
					cons[con_entry].specific.transfer.position_requests_counter--;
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
		cons[con_entry].specific.transfer.current_offset = PANEL_MSG_OFFSET(pMsg);
	}

PUBFUNC XSTATUS PANEL_TransferAllowRelease(_in_  XCONNECTION	xcon, _in_ XULONG 	stop_reason )
{
	XDEBUG_DEFINE_FUNC("PANEL_TransferAllowRelease")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

	status = PANEL_GetEntryByXCon(xcon,&con_entry);

	if (status == X_OK)
	{
		cons[con_entry].specific.transfer.stop_reason = stop_reason;
		PANEL_Fsm(con_entry, PANEL_EVENT_USER_ALLOW_RELEASE, 0);
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);

	PANEL_Unlock();

	return status;
}

