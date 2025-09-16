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
#include "pvp_cstreaming.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "dbag.h"
#include "pvr_utils.h"

/* system include files */
#include "alarm.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_CSTREAMING", PVR)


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
PUBFUNC XSTATUS PANEL_CstreamingConfigure (
                                     _in_  XCONNID  con_id,
                                     _in_  XLOCATOR *src,
                                     _in_  XLOCATOR *dest,
                                     _out_ XCONNECTION  *pCstreaming_xcon,
                                     _in_   XBOOL       is_partial_streaming,
                                     _in_   XDURATION   start_offset_in_ms,
                                     _in_   XDURATION   end_offset_in_ms,
                                     _in_   XBOOL   is_growing)
{
    XDEBUG_DEFINE_FUNC("PANEL_CstreamingConfigure")
    XSTATUS         status = X_OK;
    unsigned short  con_entry;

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

        cons[con_entry].con_id                  =   con_id;
        cons[con_entry].con_type                =   PANEL_XCON_TYPE_CSTREAMING;
        cons[con_entry].stop_mode               = XSTOP_MODE_DEFAULT;
        cons[con_entry].specific.cstreaming.is_partial_streaming = is_partial_streaming;
        cons[con_entry].specific.cstreaming.start_offset_in_ms = start_offset_in_ms;
        cons[con_entry].specific.cstreaming.end_offset_in_ms = end_offset_in_ms;
        cons[con_entry].specific.cstreaming.is_growing = is_growing;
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
            *pCstreaming_xcon = cons[con_entry].xcon;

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
        *pCstreaming_xcon = 0;
    }

    XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pCstreaming_xcon, status);

    PANEL_Unlock();

    return status;
}


/*===========================================================================*/

PUBFUNC XSTATUS PANEL_StopCstreaming (_in_  XCONNECTION	xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG 	stop_reason)
{
	XDEBUG_DEFINE_FUNC("PANEL_StopCstreaming")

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
		cons[con_entry].specific.cstreaming.stop_reason = stop_reason;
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
PUBFUNC XSTATUS PANEL_CstreamingAllowRelease(_in_  XCONNECTION	xcon, _in_ XULONG 	stop_reason )
{
	XDEBUG_DEFINE_FUNC("PANEL_CstreamingAllowRelease")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

	status = PANEL_GetEntryByXCon(xcon,&con_entry);

	if (status == X_OK)
	{
		cons[con_entry].specific.cstreaming.stop_reason = stop_reason;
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

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_CstreamingSetPosition(
							_in_  XCONNECTION	play_xcon,
							_in_  XDURATION offset)

{
	XDEBUG_DEFINE_FUNC("PANEL_CstreamingSetPosition")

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

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_CstreamingGetPosition(
							_in_  XCONNECTION	play_xcon,
							_in_  XDURATION *offset)

{
	XDEBUG_DEFINE_FUNC("PANEL_CstreamingGetPosition")

	unsigned short 		con_entry;
	XSTATUS 			status;

	PANEL_Lock();



	status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

	XDEBUG_LOW_REPORT_2(0u,"status:%d con_entry:%d", status, con_entry);
	XDEBUG_LOW_REPORT_2(0u,"API CALL xcon(%d) offset(%d)", play_xcon, offset);

	if (status == X_OK)
	{
		status = XMW_CONN_GetPosition (cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, offset);

		XDEBUG_LOW_REPORT_1 (0u, "XMW_CONN_GetPosition returns %d", status );

		if(status==XSTATUS_ASYNCHRONOUS)
		{
			status = X_OK;
		}
	}

	PANEL_Unlock();

	return status;
}

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalCstreamingEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{

	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalCstreamingEofMsg")

	XDEBUG_HIGH_REPORT_1(0u,"Handling eof msg for xcon(%d)",PANEL_MSG_XCON(pMsg));

	switch (PANEL_MSG_EOF_POSITION(pMsg))
	{

		case XEOF_POSITION_END:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_CSTREAMING_EOF_REACHED);
			break;

		case XEOF_POSITION_BEGIN:
			PANEL_NotifyConAndType(con_entry, PANEL_MSG_CSTREAMING_BOF_REACHED);
			break;

		default:
			XDEBUG_ASSERT_ZERO("Unknown EOF msg");
	}
}


