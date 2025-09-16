/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
	An array of structs indexed by the xconn number - 1 
	holds for each xconnection - the scenario from which it was called
	and all xclient notifications regarding this scenario.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "xpvr_test_xconn_db.h"
#include "x37_priorities.h"
#include "x37_pvr.h"
#include "x37_client.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* A log keeping track of the scenario and notifications for every xconnection.
	Updated with xclient msgs in the XCLIENT_SendNotification stub  through
	the PVR_TESTS_UpdateXconnDb API
	Used at the end to verify all tests passed ok */ 
static XCONN_TEST_LOG xconn_db[MAX_NUM_XCONN];

 /*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC void PVR_TESTS_InitXconnDb(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_InitXconnDb)
	XUSHORT i;
	memset(&xconn_db, 0, sizeof(xconn_db));
	for (i=0;i<40;i++)
	{
		xconn_db[i].active=XFALSE;
		xconn_db[i].num_msgs=0;
		xconn_db[i].scenario=E_SCENARIO_CODE_NULL;
	}
	return;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_InitXconnDbEntry(XCONNECTION xconnection){
	XDEBUG_DEFINE_FUNC(PVR_TESTS_InitXconnDbEntry)
	XSTATUS stat; 
	if (xconnection < MAX_NUM_XCONN )
	{
		xconn_db[xconnection-1].scenario=PVR_TESTS_GetCurrentScenario();
		xconn_db[xconnection-1].active=XTRUE;
		stat = XSTATUS_OK;
	}
	else
	{
		stat = XSTATUS_ERROR;
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_UpdateXconnDb(_in_ XCONNECTION xconn_db_index,_in_ XULONG xclient_notification,
										_in_ XUSHORT filter_type, _in_ XLOCATOR *special_destination)
{
	XDEBUG_DEFINE_FUNC("PVR_TESTS_UpdateXconnDb")

	// TBD xconnection validity test

	/* Update xconn db with xclient notification (xclient_notification) */
	/* The switch is for printing out a debug msg */ 
	switch(xclient_notification)
	{	 /*code source CtlgToolServices*/
	/* live notifications */
	case E_XPVR_NOTIFY_CREATED_LIVE: /* live connection was created */
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_CREATED_LIVE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;

	case E_XPVR_NOTIFY_START_LIVE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_START_LIVE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;

	case E_XPVR_NOTIFY_STOP_LIVE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_STOP_LIVE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;

	case E_XPVR_NOTIFY_DESTROYED_LIVE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_DESTROYED_LIVE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		xconn_db[xconn_db_index].active=XFALSE;
		break;

	case E_XPVR_NOTIFY_LIVE_SNATCHED:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_LIVE_SNATCHED, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;

	/* this notification is sent by RCM->PSC->EPG to demand from the EPG to stop the current live */
	/* proabably not relevant xpvr tests*/
	case E_XPVR_NOTIFY_END_LIVE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_END_LIVE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	/* play notifications */
	case E_XPVR_NOTIFY_CREATED_PLAY:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_CREATED_PLAY, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_START_PLAY:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_START_PLAY, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_STOP_PLAY:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_STOP_PLAY, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_DESTROYED_PLAY:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_DESTROYED_PLAY, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	/* record notifications */
	case E_XPVR_NOTIFY_CREATED_RECORD:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_CREATED_RECORD, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_START_RECORD:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_START_RECORD, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_STOP_RECORD:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_STOP_RECORD, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_DESTROYED_RECORD:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_DESTROYED_RECORD, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	/* Dtune notifications */
	case E_XPVR_NOTIFY_CREATED_DTUNE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_CREATED_DTUNE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_START_DTUNE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_START_DTUNE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_STOP_DTUNE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_STOP_DTUNE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_DESTROYED_DTUNE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_DESTROYED_DTUNE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_DTUNE_SNATCHED:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_DTUNE_SNATCHED, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_WARN_DTUNE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_WARN_DTUNE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_ERR_DTUNE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_ERR_DTUNE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	/* RB notifications */
	case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_END_REVIEW_BUFFER, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_CURRENT:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_CURRENT, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD_CURRENT:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD_CURRENT, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	/* general notifications */ 
	case E_XPVR_NOTIFY_ENABLE:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_ENABLE, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_SPEED:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_SPEED, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_OFFSET:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_OFFSET, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_REACHED_BEGIN:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_REACHED_BEGIN, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_REACHED_END:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_REACHED_END, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_REACHED_INTERRUPTION:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_REACHED_INTERRUPTION, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_REACHED_NEW_EVENT, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_REACHED_CONTENT_INFO:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_REACHED_CONTENT_INFO, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
		XDEBUG_LOW_REPORT_1( 0u, "E_XPVR_NOTIFY_TUNING_STATE_CHANGED, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	case E_XPVR_NOTIFY_WARN_PLAY:
		printf("E_XPVR_NOTIFY_WARN_PLAY, xcon:%d \n", xconn_db_index+1);
		xconn_db[xconn_db_index].xclient_msgs[xconn_db[xconn_db_index].num_msgs]=xclient_notification;
		xconn_db[xconn_db_index].num_msgs++;
		break;
	default : 
		XDEBUG_ERROR_1(0u, "Unknown notification reason %%s",xclient_notification);
		XDEBUG_ASSERT(0);
		break;  

	}

	if (filter_type == XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION)
	{
		printf("msg relevant to specific destination xlocator - pointer at %d",special_destination);
	}
	return X_OK;
}

/*===========================================================================*/
PUBFUNC void PVR_TESTS_XconnDbResultVerifier(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_XconnDbResultVerifier)
	XUSHORT index=0;
	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*10);
	XDEBUG_LOW_REPORT_0( 0u, "\nXconn DB result printout\n");
	XDEBUG_LOW_REPORT_0( 0u, "------------------------\n\n");

	while ( xconn_db[index].scenario != E_SCENARIO_CODE_NULL)
	{
		switch ( xconn_db[index].scenario )
		{
		case E_LIVE_CONN_SYNC_RUN_SYNC:
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_LIVE_CONN_SYNC_RUN_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_LIVE_CONN_SYNC_RUN_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_CREATED_LIVE && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_START_LIVE );
			break;
		case E_LIVE_CONN_ASYNC_RUN_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_LIVE_CONN_ASYNC_RUN_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_LIVE_CONN_ASYNC_RUN_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);

			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_CREATED_LIVE && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_START_LIVE );
			break;
		case E_LIVE_CONN_SYNC_RUN_SYNC_STOP_WAIT_PANEL_CONFIG_SYNC_FREE_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_WAIT_PANEL_CONFIG_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_WAIT_PANEL_CONFIG_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_CREATED_LIVE && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_STOP_LIVE &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_DESTROYED_LIVE);
			break;

#if 0
		case E_LIVE_CONN_SYNC_RUN_SYNC_STOP_XCONN_CREATED_SYNC_FREE_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_XCONN_CREATED_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_XCONN_CREATED_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_CREATED_LIVE && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_STOP_LIVE &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_DESTROYED_LIVE);
			break;
		case E_LIVE_CONN_SYNC_RUN_SYNC_STOP_WAIT_RUN_SYNC_FREE_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_WAIT_RUN_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_WAIT_RUN_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_CREATED_LIVE && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_STOP_LIVE &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_DESTROYED_LIVE);
			break;
		case E_LIVE_CONN_SYNC_RUN_SYNC_STOP_RUNNING_SYNC_FREE_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_RUNNING_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_RUNNING_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_CREATED_LIVE && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_START_LIVE &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_STOP_LIVE &&
						xconn_db[index].xclient_msgs[3] == E_XPVR_NOTIFY_DESTROYED_LIVE);
			break;
		case E_LIVE_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_LIVE_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_STOP_LIVE && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_DESTROYED_LIVE);
			break;
#endif
			
		case E_PLAY_CONN_SYNC_RUN_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_PLAY_CONN_SYNC_RUN_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_PLAY_CONN_SYNC_RUN_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_START_PLAY && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_CREATED_PLAY);
			break;
		case E_PLAY_CONN_ASYNC_RUN_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_PLAY_CONN_ASYNC_RUN_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_PLAY_CONN_ASYNC_RUN_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_CREATED_PLAY && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_START_PLAY);
			break;
		case E_PLAY_CONN_SYNC_RUN_ASYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_PLAY_CONN_SYNC_RUN_ASYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_PLAY_CONN_SYNC_RUN_ASYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_CREATED_PLAY && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_START_PLAY);
			break;
		case E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(	xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_START_PLAY && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_CREATED_PLAY &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_STOP_PLAY &&
						xconn_db[index].xclient_msgs[3] == E_XPVR_NOTIFY_DESTROYED_PLAY );
			break;
		case E_PLAY_CONN_SYNC_RUN_SYNC_STOP_ASYNC_FREE_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_PLAY_CONN_SYNC_RUN_SYNC_STOP_ASYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_PLAY_CONN_SYNC_RUN_SYNC_STOP_ASYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(	xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_START_PLAY && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_CREATED_PLAY &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_STOP_PLAY &&
						xconn_db[index].xclient_msgs[3] == E_XPVR_NOTIFY_DESTROYED_PLAY );
			break;
		case E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_ASYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_ASYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_ASYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(	xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_START_PLAY && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_CREATED_PLAY &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_STOP_PLAY &&
						xconn_db[index].xclient_msgs[3] == E_XPVR_NOTIFY_DESTROYED_PLAY );
			break;
		case E_PLAY_CONN_SYNC_RUN_SYNC_EOF_STOP :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_PLAY_CONN_SYNC_RUN_SYNC_EOF_STOP,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_PLAY_CONN_SYNC_RUN_SYNC_EOF_STOP,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			CU_ASSERT(	xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_START_PLAY && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_CREATED_PLAY &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_REACHED_END );
			break;	
		case E_LIVE_CONN_ASYNC_IP_ERROR_STOP_SYNC_FREE_SYNC :
			XDEBUG_LOW_REPORT_7( 0u, "scenario E_LIVE_CONN_ASYNC_IP_ERROR_STOP_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			printf("scenario E_LIVE_CONN_ASYNC_IP_ERROR_STOP_SYNC_FREE_SYNC,"
				"xconn : %d, msg 1 :%d, msg 2 :%d, msg 3 :%d, msg 4 :%d, msg 5 :%d, msg 6 :%d \n",
				index+1,	xconn_db[index].xclient_msgs[0],	xconn_db[index].xclient_msgs[1],
							xconn_db[index].xclient_msgs[2],	xconn_db[index].xclient_msgs[3],
							xconn_db[index].xclient_msgs[4],	xconn_db[index].xclient_msgs[5]);
			/*CU_ASSERT(	xconn_db[index].xclient_msgs[0] == E_XPVR_NOTIFY_START_PLAY && 
						xconn_db[index].xclient_msgs[1] == E_XPVR_NOTIFY_CREATED_PLAY &&
						xconn_db[index].xclient_msgs[2] == E_XPVR_NOTIFY_REACHED_END );*/
			break;	
			
		default : 
			XDEBUG_ERROR_1(0u, "Unknown scenario code %%d", xconn_db[index].scenario);
			CU_ASSERT(0);
		}
		index ++;
	}
}

/*===========================================================================*/
PUBFUNC SCENARIO_CODE PVR_TESTS_GetScenarioCodeFromXconnDb(XCONNECTION xconn){
	XDEBUG_DEFINE_FUNC(PVR_TESTS_GetScenarioCodeFromXconnDb)
	SCENARIO_CODE ret;

	XDEBUG_LOW_REPORT_1(0u," PVR_TESTS_GetScenarioCodeFromXconnDb %d  \n ",xconn);
	
	if ( xconn_db[xconn-1].scenario >= E_SCENARIO_CODE_NULL )
	{
		XDEBUG_ERROR_1(0u, "Scenario code above maximum val - %d ",xconn_db[xconn].scenario);
		XDEBUG_ASSERT(0);
	}
	else 
	{
		ret = xconn_db[xconn-1].scenario;
		XDEBUG_LOW_REPORT_2(0u," PVR_TESTS_GetScenarioCodeFromXconnDb %d  scenario %d \n ",xconn,ret);
	}
	return ret;
}

