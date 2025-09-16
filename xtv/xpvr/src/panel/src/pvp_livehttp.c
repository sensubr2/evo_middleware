/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

  ===========================================================================
  VSS file:    $Workfile: PvP_livehttp.c $    $Revision: 0 $
  VSS last change:    $Author: Sabitha$    $Date: 2013-10-29

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_livehttp.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "alarm.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_LIVEHTTP", PVR)


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif


#define PANEL_LIVEHTTP_ALARM_FREQ_IN_MILLI 1000   /* Frequency of the  alarm */



/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_LiveHttpConfigure (
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_ XULONG tuner_id,
									 _out_ XCONNECTION	*pliveHttp_xcon)
{
	XDEBUG_DEFINE_FUNC("PANEL_LiveHttpConfigure")
	XSTATUS			status = X_OK;
	unsigned short	con_entry;
	XUSHORT         sharing_con_entry;
	XCONNECTION     sharing_xcon;

#ifndef XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
#endif /* !XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC */

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call con_id(%d)", con_id);
    sharing_con_entry = PANEL_GetSharingXConIndex(con_id, tuner_id, src);
    if (sharing_con_entry != CON_ENTRY_INVALID)
    {
        XDEBUG_HIGH_REPORT_1(0u,"Sharing xcon is : %d", cons[sharing_con_entry].xcon);
    }
    else
    {
        XDEBUG_HIGH_REPORT_0(0u,"No sharing xcon");
    }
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
		cons[con_entry].con_type				=	PANEL_XCON_TYPE_LIVEHTTP;
	
		cons[con_entry].Tuner_num				=	tuner_id;

        if (XSTATUS_OK != XMW_LOCATOR_Copy(&(cons[con_entry].src_locator), src))
        {
            XDEBUG_FATAL_0(0u, "XMW_LOCATOR_Copy() failed");
        }

    	TYPE2STR_EAPI_XLOCATOR (src, src_str);
		TYPE2STR_EAPI_XLOCATOR (dest, dest_str);
		if (sharing_con_entry != CON_ENTRY_INVALID)
		{
			sharing_xcon = cons[sharing_con_entry].xcon;
		}
		else
		{
			sharing_xcon = XCONNECTION_INVALID;
		}
		XDEBUG_EXTBEFORE_5(0u, "XMW_CONN_Configure. con_id:%d, src:%s, dest:%s, sharing xcon:%u, recourse type:%u",
				con_id, src_str, dest_str, XCONNECTION_INVALID, XRESOURCE_TYPE_UNSPECIFIED);
	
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
			*pliveHttp_xcon = cons[con_entry].xcon;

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
		*pliveHttp_xcon = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pliveHttp_xcon, status);

	PANEL_Unlock();

	return status;

}




PUBFUNC XSTATUS PANEL_LiveHttpStop (_in_  XCONNECTION	xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG 	stop_reason)
{

 	XDEBUG_DEFINE_FUNC("PANEL_LiveHttpStop")
		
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






























