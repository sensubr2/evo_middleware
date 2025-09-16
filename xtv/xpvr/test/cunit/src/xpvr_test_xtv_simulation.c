/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#include "xdebug_ng.h"
#include "rcm.h"
#include "xinit_int.h"
#include "pscser_common.h"
#include "const.h"
#include "expiry.h"
#include "x37_init.h"
#include "xpvr_test_xtv_simulation.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_XTV_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData){
	
	XDEBUG_DEFINE_FUNC(PVR_TESTS_XTV_Notify)
    XSTATUS stat = X_OK;
    stat = PSC_GetFatalError ();
	/* don't pass notifications until PSC starts running */
    if ((stat == X_OK) && ( PVR_TESTS_IsTerminating() == XFALSE ))
	{

		/* call the notify functions of the other modules */
		/* WARNING: the order of notifications between the different modules might be important. */
		if (stat == X_OK)
		{
		    stat = PSC_RCM_Notify (event, pEventData);
		}
	/*	if (stat == X_OK) {
			stat = CACONVERT_Notify(event, pEventData);
		}
		if (stat == X_OK) {
			stat = EXPIRY_Notify(event, pEventData);
		}*/
		if (stat == X_OK)
		{
			stat = PVR_Notify(event, pEventData);
		}
	}
	else
	{
		/* if PSC is in fatal error still need to pass notifications to the live and psc_rcm modules  */
		if (stat != X_OK)
		{
            stat = PSC_RCM_Notify (event, pEventData);
			if (stat == X_OK)
			{
	            stat = PVR_Notify (event, pEventData);
			}
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "End stat %d",stat);

	 
	return 0;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_XTV_ReceiveMessage (XMSG *msg, XBOOL *b_used)
{

    XDEBUG_DEFINE_FUNC(PVR_TESTS_XTV_ReceiveMessage)

    XSTATUS stat = X_OK;
/*#ifdef XDEBUG_FLD_COMPILE_LEVEL*/
    char *str = TYPE2STR_Xmsg( msg );
/*#endif*/

    *b_used = XFALSE;
	
	/* panel messages should be passed down, regardless of the fatal error status */
	if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_INTERNAL_RANGE_START) &&
		msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_INTERNAL_RANGE_END) {
		PANEL_ReceiveMessage (msg);
	}
	else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_EXTERNAL_RANGE_START) &&
		(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_EXTERNAL_RANGE_END)) {
        PVR_ReceiveMsg (msg);
	}
	/* also PSC_RCM notifications need to be passed because they may relate to live viewing  */
	else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_PSC_RCM_MODULE_RANGE_START) &&
		(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_PSC_RCM_MODULE_RANGE_END)) {
        PSC_RCM_ReceiveMsg (msg);
	}
	/* L.R. */
	else if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_LIVE_MODULE_RANGE_START ) &&
		( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_LIVE_MODULE_RANGE_END ) )
	{
		/* update the cunit tracker of internal input - for test purposes */
		PVR_TESTS_SetInternalLiveInput(msg->info.c[0]);
		LIVE_ReceiveMessage( msg );
	}
	/* L.R. */
	else if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_START ) &&
		( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_END ) )
	{
		DTUNE_ReceiveMessage( msg );
	}
	else {
    	stat = PSC_GetFatalError ();
    	if ( stat == X_OK) {
			if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_START) &&
				msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_END) {
            	Record_ReceiveMsg (msg);
			}
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_START) &&
				msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_END) {
            	Play_ReceiveMsg (msg);
			}
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT			
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_TRANSCODE_MODULE_RANGE_START) &&
				msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_TRANSCODE_MODULE_RANGE_END) {
            	Transcode_ReceiveMsg (msg);
			}
#endif			
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_VOD_PLAY_MODULE_RANGE_START) &&
				msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_VOD_PLAY_MODULE_RANGE_END) {
				VODPlay_ReceiveMsg (msg);
			}
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_RB_MODULE_RANGE_START) &&
				msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_RB_MODULE_RANGE_END) {
            	RB_ReceiveMsg (msg);
			}
//#ifdef XTVSER_FEATURE_PDL
//			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_IMPORT_LISTENER_MODULE_RANGE_START) &&
//				(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_IMPORT_LISTENER_MODULE_RANGE_END)){
//				ImportListener_ReceiveMsg(msg);
//			}
//#endif
		/*	else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_CACONVERT_MODULE_RANGE_START) &&
				(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_CACONVERT_MODULE_RANGE_END)){
				CACONVERT_ReceiveMessage(msg);
			} 
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_XQUOTA_MODULE_RANGE_START) &&
				(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_XQUOTA_MODULE_RANGE_END)){
				XQUOTA_ReceiveMessage(msg);
			} */
			else {
        		switch (msg->XTYPE) {
            		case E_PSC_NOTIFY_INTERNAL_CA:
        		//		XCA_MessageHandler(msg);
        				break;
            		case E_PSC_NOTIFY_INTERNAL_CATALOG_TO_REMOVE:
            		case E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_MANUAL_REC_LINK:
                case E_PSC_NOTIFY_INTERNAL_CATALOG_DEBUG_TIMER:
                //		CATALOG_ReceiveMessage(msg, b_used);
                		break;
            		case E_PSC_NOTIFY_INTERNAL_SCHEDULER:
			case E_PSC_NOTIFY_INTERNAL_SCHEDULER_CHECK_NEXT:
						XDEBUG_LOW_REPORT_3(0u, "%s,id:%d,used:%d\n", str, msg->SCHEDULER_MSG_PROGRAM_ID, msg->SCHEDULER_MSG_PROGRAM_USED);
            //    		stat = SCHEDULER_ReceiveMessage (msg, b_used);
                		break;
            		case E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_OUT_OF_SPACE:
					case E_PSC_NOTIFY_INTERNAL_DISK_QUOTA_OUT_OF_SPACE:
                		stat = PSC_RCM_ReceiveMsg (msg);
                		break;
            		case E_PSC_NOTIFY_INTERNAL_XSEMS_CHANGE:
#ifdef XTVSER_FEATURE_GPM
            		case E_PSC_NOTIFY_INTERNAL_XDB_POWER_CHANGE:
#endif
						XDEBUG_LOW_REPORT_1(0u, "%s\n", str);
            //    		stat = XSEMS_ReceiveMessage (msg);
                		break;
            		case E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_TIMER:
						XDEBUG_LOW_REPORT_1(0u, "%s, disk monitoring\n", str);
						break;
            		case E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_DISK_POWER_CHANGE:
						//XDEBUG_LOW_REPORT_2(0u, "%s, disk power: %d\n", str, msg->DISK_POWER_ON);
                		break;
            		case E_PSC_NOTIFY_INTERNAL_XCA_PPV_UPDATE:
            		case E_PSC_NOTIFY_INTERNAL_PPVMAN_CHECK_NEXT:
            		case E_PSC_NOTIFY_INTERNAL_PPVMAN_EVENT_CHANGE:
            //    		stat = PSCCA_ReceiveMessage(msg);
                		break;
            		case E_PSC_NOTIFY_INTERNAL_EVENT_EXPIRED:
            		case E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_ALL:
					case E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_NEXT:
					case E_PSC_NOTIFY_INTERNAL_EXPIRY_DISK_POWER_CHANGE:
           //     		stat = EXPIRY_ReceiveMessage(msg);
                		break;
			case E_PSC_NOTIFY_INTERNAL_XDB_DEVICE_STATE_CHANGE:
			//	stat = XDB_ReceiveMessage(msg);
				break;
            		default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
                		break;
        		} /*switch type*/
			}
    	} /* if stat == X_OK */
	}

    return stat;
}
