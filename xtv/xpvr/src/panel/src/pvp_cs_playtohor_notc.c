/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Handles content streaming related tasks


  ===========================================================================
  VSS file:    $Workfile: Pvp_cstreaming.c $    $Revision: 16 $
  VSS last change:    $Author: Mathus $    $Date: 20/06/13 5:48p $    

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_cs_playtohor_notc.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "dbag.h"
#include "pvr_utils.h"

/* system include files */
#include "alarm.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_Play2HNoTransc", PVR)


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


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* To remove warnings for functions used only in */
/* DEBUG builds. See "pvr_utils.h"				 */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

/*****************************************************************************\
  \Functions prototypes

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_CS_Play2Hor_NoTranscoding_Configure (
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,							
									 _out_ XCONNECTION	*pCsPlayToHorizontal_xcon)
{
	XDEBUG_DEFINE_FUNC("PANEL_CS_Play2Hor_NoTranscoding_Configure")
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
		cons[con_entry].con_type				=   PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING;
		cons[con_entry].stop_mode 				= XSTOP_MODE_DEFAULT;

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
			*pCsPlayToHorizontal_xcon = cons[con_entry].xcon;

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

	if ((status != X_OK) && (status!=XSTATUS_ASYNCHRONOUS) )
	{
		*pCsPlayToHorizontal_xcon = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pCsPlayToHorizontal_xcon, status);

	PANEL_Unlock();

	return status;
}


/*===========================================================================*/

PUBFUNC XSTATUS PANEL_CS_Play2Hor_NoTranscoding_StopStreaming (_in_  XCONNECTION	xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG 	stop_reason)
{
	XDEBUG_DEFINE_FUNC("PANEL_CS_Play2Hor_NoTranscoding_StopStreaming")
		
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
		cons[con_entry].specific.playtohorizontal.stop_reason = stop_reason;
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
PUBFUNC XSTATUS PANEL_CS_Play2Hor_NoTranscoding_AllowRelease(_in_  XCONNECTION	xcon, _in_ XULONG 	stop_reason )
{
	XDEBUG_DEFINE_FUNC("PANEL_CS_Play2Hor_NoTranscoding_AllowRelease")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

	status = PANEL_GetEntryByXCon(xcon,&con_entry);

	if (status == X_OK)
	{
		cons[con_entry].specific.playtohorizontal.stop_reason = stop_reason;	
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


