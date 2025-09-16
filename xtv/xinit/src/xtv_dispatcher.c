	/*****************************************************************************/
	/*
	Copyright (c) NDS Limited 2005

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.

  ===========================================================================
  \Implementation details: Middleware intilizations callbacks - called by middleware on various events

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "xdebug_ng.h"
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xporting.h"
#include "xdebug.h"
#include "xinit.h"
#include "xinit_version.h"
#include "x37_init.h"

#include "xinit_common.h"
#include "xtvser_common.h"
#include "fsm.h"
#include "xtvfsapi.h"
#ifdef  XTVSER_CONFIG_MW_OPENTV
#include "otvwapi.h"
#endif /* XTVSER_CONFIG_MW_OPENTV */

#include "xutils.h"
#include "xdb.h"
#include "alarm.h"
#include "deviceman.h"
#ifdef  XTVSER_CONFIG_MW_OPENTV
#include "ocp.h"
#include "bridge.h"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#include "rcm.h"
#include "xclient.h"
#include "xsetup.h"
#ifdef XTVSER_CONFIG_MW_OPENTV
#include "mlc2api.h"
#include "bdomapi.h"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#include "bgtask.h"
#ifdef XTVSER_CONFIG_XDAT_ON
#include "xdat.h"
#endif /* XTVSER_CONFIG_XDAT_ON */
#include "pscser_common.h"
#include "xca.h"
#include "caconvert.h"
#include "ppvman.h"
#include "meta_def.h"
#include "pvr_type2str.h"
#include "xinit_int.h"
#include "xmwinit.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pscca.h"
#ifdef XTVSER_FEATURE_PDL
#include "import_listener.h"
#endif
#ifdef XTVSER_FEATURE_SUPPORT_INIT_MODES
#include "x37_xdevman.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/* file name for debug prints */
#define _FILE_NAME_ "XTV_DISPATCHER"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtv_dispatcher.c", XINIT)

const char *PSC_VersionString = "PSC_obsolete";

extern XSTATUS SCHEDULER_UpdateSort (void);
extern XSTATUS PVR_ReceiveMsg (_in_  XMSG *msg);
extern XSTATUS PSC_RCM_ReceiveMsg (_in_  XMSG *pMsg);
extern XSTATUS LIVE_ReceiveMessage( _in_ XMSG *pMsg );
extern XSTATUS DTUNE_ReceiveMessage( _in_ XMSG *pMsg );
extern XSTATUS Record_ReceiveMsg (_in_  XMSG *msg);
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
extern XSTATUS Play_ReceiveMsg (_in_  XMSG *msg);
#else
extern XSTATUS PPlay_ReceiveMsg (_in_  XMSG *msg);
#endif
#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
extern XSTATUS Transcode_ReceiveMsg (_in_  XMSG *msg);
#endif

extern XSTATUS VODPlay_ReceiveMsg (_in_  XMSG *msg);
extern XSTATUS RB_ReceiveMsg (_in_ XMSG *msg);
extern XSTATUS SCHEDULER_ReceiveMessage (XMSG *msg,XBOOL *b_used);
extern XSTATUS XSEMS_ReceiveMessage (_in_  XMSG  *msg);
extern XSTATUS PSC_RCM_Notify(_in_  E_PSC_EVENT event,
							_in_  PSC_EVENT_DATA * pEventData);
extern XSTATUS EXPIRY_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData);
extern XSTATUS RENTAL_EXPIRY_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData);

extern XSTATUS PVR_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData);
extern XSTATUS EXPIRY_ReceiveMessage(XMSG *msg);
extern XSTATUS RENTAL_EXPIRY_ReceiveMessage(XMSG *msg);
extern XSTATUS XQUOTA_ReceiveMessage(XMSG *msg);
extern XSTATUS XDB_ReceiveMessage (_in_ XMSG *msg);
extern XSTATUS SCHEDULER_XCLIENT_Notify(_in_ XCLIENT_notifyParams *params);
extern XSTATUS EXPIRY_XCLIENT_Notify(_in_ XCLIENT_notifyParams *params);
extern XSTATUS PvrCleanup_ReceiveMessage (_in_  XMSG *msg);
#ifdef  XTVSER_FEATURE_HTTP_NONTS_PLAYBACK
extern XSTATUS HTTPNonTSPlay_ReceiveMsg (_in_ XMSG* msg);
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
extern XSTATUS PlayHttp_ReceiveMsg(_in_ XMSG * msg);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XTV_ClientNotify(XCLIENT_ID clientID,
									 XCLIENT_notifyParams *params)
/*!<
  \Description:
  \Parameters:
      \- clientID :
      \- params :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XTV_ClientNotify)

	XSTATUS stat = X_OK;
	PSC_EVENT_DATA event_data; /* used for notifying pscmain about changes to guard time */

	if(stat == X_OK){
		stat = SCHEDULER_XCLIENT_Notify(params);
	}
	if (stat == X_OK) {
		stat = EXPIRY_XCLIENT_Notify(params);
	}
	switch (params->reason)
	{
#ifdef XTVSER_FEATURE_SUPPORT_INIT_MODES
	case E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY:
		stat = XINIT_XDevManNotificationHandler(params);
		XDEBUG_HIGH_REPORT_1(0u,"Handled XDevMan notification on device activity. stat = %d",stat);
		break;
#endif
	case E_XCLIENT_NOTIFY_STORAGE_MODE:
		stat = XINIT_XClientModeChanged((XBOOL)params->result.unsigned_char_val[0]);
		XDEBUG_HIGH_REPORT_2(0u, "XClient changed mode. stat = %d, is disk available = %d",stat, params->result.unsigned_char_val[0]);
		break;
	case E_XCLIENT_NOTIFY_CLIENT_CLOSING:
        stat = CATALOG_CloseClientCatalogs((XCLIENT_ID)(params->identifier));
		XDEBUG_HIGH_REPORT_1(0u, "XClient is being closed, client id is %d",params->identifier);
		break;
	case E_XSETUP_NOTIFY_VALUE_CHANGED:
		{
			switch (params->identifier)
			{
			case E_XSETUP_PROP_END_RECORD_GUARD_TIME:
				/* notify other psc modules about the change */
				if (stat == X_OK) {
					/* no special data - sending empty structure */
					stat = XTV_Notify(E_PSC_EVENT_SETUP_EGT_CHANGED, &event_data);
				}
				break;
			case E_XSETUP_PROP_START_RECORD_GUARD_TIME:
				/* notify other psc modules about the change */
				if (stat == X_OK) {
					/* no special data - sending empty structure */
					stat = XTV_Notify(E_PSC_EVENT_SETUP_SGT_CHANGED, &event_data);
				}
				break;
		
			case E_XSETUP_PROP_GRACE_PERIOD:
				/* notify other psc modules about the change */
				if (stat == X_OK) {
					/* no special data - sending empty structure */
					stat = XTV_Notify(E_PSC_EVENT_SETUP_GRACE_PERIOD_CHANGED, &event_data);
				}
				break;
			default:
				break;
			}
		}
	default:
		break;
	}

	return stat;
}


PUBFUNC XSTATUS XTV_ReceiveMessage (XMSG *msg, XBOOL *b_used)
{

    XDEBUG_DEFINE_FUNC(XTV_ReceiveMessage)

    XSTATUS stat = X_OK;
/*#ifdef XDEBUG_FLD_COMPILE_LEVEL*/
    char *str;
/*#endif*/

	  str = TYPE2STR_Xmsg( msg );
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
		LIVE_ReceiveMessage( msg );
	}
	/* L.R. */
	else if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_START ) &&
		( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_END ) )
	{
		DTUNE_ReceiveMessage( msg );
	}
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT			
	else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_TRANSCODE_MODULE_RANGE_START) &&
		msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_TRANSCODE_MODULE_RANGE_END) {
		Transcode_ReceiveMsg (msg);
	}
#endif			
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
	else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_TRANSFER_MODULE_RANGE_START) &&
		msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_TRANSFER_MODULE_RANGE_END) {
		Transfer_ReceiveMsg (msg);
	}
#endif			
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT	
	else if((msg->XTYPE >= E_PSC_NOTIFIY_INTERNAL_CSTREAMING_MODULE_RANGE_START)&&
		( msg->XTYPE <= E_PSC_NOTIFIY_INTERNAL_CSTREAMING_MODULE_RANGE_END ) )
	{
		Cstreaming_ReceiveMsg (msg);
	}
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT 
	else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_HTTPPLAY_MODULE_RANGE_START) &&
		(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_HTTPPLAY_MODULE_RANGE_END)){
		HttpPlay_ReceiveMsg(msg);
	}
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
	else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_LIVEHTTP_MODULE_RANGE_START) &&
		(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_LIVEHTTP_MODULE_RANGE_START)){
		LiveHttp_ReceiveMsg(msg);
	}
	else if((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_PLAYHTTP_MODULE_RANGE_START) &&
		(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_PLAYHTTP_MODULE_RANGE_START)){
		PlayHttp_ReceiveMsg(msg);
	}
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT 
	else if ((msg -> XTYPE >= E_PSC_NOTIFIY_INTERNAL_LIVETOHORIZONTAL_MODULE_RANGE_START) &&
	        (msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_LIVETOHORIZONTAL_MODULE_RANGE_END)){
	        LiveToHorizontal_ReceiveMsg(msg);
	}
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING	
	else if ((msg -> XTYPE >= E_PSC_NOTIFIY_INTERNAL_PLAYTOHORIZONTAL_MODULE_RANGE_START) &&
	        (msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_PLAYTOHORIZONTAL_MODULE_RANGE_END)){
	        CS_Play2Hor_NoTranscoding_ReceiveMsg(msg);
	}	
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
	else if ((msg -> XTYPE >= E_PSC_NOTIFIY_INTERNAL_LTOHRB_NOTC_MODULE_RANGE_START) &&
	        (msg -> XTYPE <= E_PSC_NOTIFIY_INTERNAL_LTOHRB_NOTC_MODULE_RANGE_END)){
	        Ltohrb_Notc_ReceiveMsg(msg);
	}
#endif

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
	else if((msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_RBSTREAMING_MODULE_RANGE_START)&&
		( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_RBSTREAMING_MODULE_RANGE_END ) )
	{
		RBstreaming_ReceiveMsg (msg);
	}
#endif
#ifdef  XTVSER_FEATURE_HTTP_NONTS_PLAYBACK
  else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_HTTP_NON_TS_PLAY_MODULE_RANGE_START) &&
    msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_HTTP_NON_TS_PLAY_MODULE_RANGE_END) 
  {
    HTTPNonTSPlay_ReceiveMsg(msg);
  }
#endif
#ifdef  XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
  else if ((msg -> XTYPE >= E_PSC_NOTIFIY_INTERNAL_RB_RETAINER_MODULE_RANGE_START) &&
            msg -> XTYPE <= E_PSC_NOTIFIY_INTERNAL_RB_RETAINER_MODULE_RANGE_END)
  {
    RBRetainerReceiveMsg (msg);
  }
#endif

	else {
    	stat = PSC_GetFatalError ();
    	if ( stat == X_OK) {
			if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_START) &&
				msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_END) {
            	Record_ReceiveMsg (msg);
			}
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_START) &&
				msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_END) {
            	Play_ReceiveMsg (msg);
			}
#else
			else if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_PPLAY_MODULE_RANGE_START ) &&
				( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_PPLAY_MODULE_RANGE_END ) )
			{
				PPlay_ReceiveMsg(msg);
			}
#endif
#ifdef  XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
			else if( ( msg->XTYPE >= E_PSC_NOTIFIY_INTERNAL_ABRCONTPLAY_MODULE_RANGE_START ) &&
				( msg->XTYPE <= E_PSC_NOTIFIY_INTERNAL_ABRCONTPLAY_MODULE_RANGE_END ) )
			{
				AbrcontPlayReceiveMsg(msg);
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
#ifdef XTVSER_FEATURE_PDL
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_IMPORT_LISTENER_MODULE_RANGE_START) &&
				(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_IMPORT_LISTENER_MODULE_RANGE_END)){
				ImportListener_ReceiveMsg(msg);
			}
#endif
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_CACONVERT_MODULE_RANGE_START) &&
				(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_CACONVERT_MODULE_RANGE_END)){
				CACONVERT_ReceiveMessage(msg);
			}
			else if ((msg -> XTYPE >= E_PSC_NOTIFY_INTERNAL_XQUOTA_MODULE_RANGE_START) &&
				(msg -> XTYPE <= E_PSC_NOTIFY_INTERNAL_XQUOTA_MODULE_RANGE_END)){
				XQUOTA_ReceiveMessage(msg);
			}
			else {
        		switch (msg->XTYPE) {
            		case E_PSC_NOTIFY_INTERNAL_CA:
        				XCA_MessageHandler(msg);
        				break;
            		case E_PSC_NOTIFY_INTERNAL_CATALOG_TO_REMOVE:
            		case E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_MANUAL_REC_LINK:
	                case E_PSC_NOTIFY_INTERNAL_CATALOG_DEBUG_TIMER:
#ifdef XTVSER_FEATURE_FIT_SUPPORT
					case E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_FAKE_EVENT:
#endif /*XTVSER_FEATURE_FIT_SUPPORT*/
                		CATALOG_ReceiveMessage(msg, b_used);
                		break;
            		case E_PSC_NOTIFY_INTERNAL_SCHEDULER:
			case E_PSC_NOTIFY_INTERNAL_SCHEDULER_CHECK_NEXT:
						XDEBUG_LOW_REPORT_3(0u, "%s,id:%d,used:%d\n", str, msg->SCHEDULER_MSG_PROGRAM_ID, msg->SCHEDULER_MSG_PROGRAM_USED);
                		stat = SCHEDULER_ReceiveMessage (msg, b_used);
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
                		stat = XSEMS_ReceiveMessage (msg);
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
                		stat = PSCCA_ReceiveMessage(msg);
                		break;
            		case E_PSC_NOTIFY_INTERNAL_EVENT_EXPIRED:
            		case E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_ALL:
					case E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_NEXT:
					case E_PSC_NOTIFY_INTERNAL_EXPIRY_DISK_POWER_CHANGE:
                		stat = EXPIRY_ReceiveMessage(msg);
                		break;
			case E_PSC_NOTIFY_INTERNAL_EVENT_RENTAL_EXPIRED:
			case E_PSC_NOTIFY_INTERNAL_RENTAL_EXPIRY_UPDATE_NEXT:
				stat = RENTAL_EXPIRY_ReceiveMessage(msg);
				break;

			case E_PSC_NOTIFY_INTERNAL_XDB_DEVICE_STATE_CHANGE:
				stat = XDB_ReceiveMessage(msg);
				break;
			case E_PSC_NOTIFY_INTERNAL_PVR_CLEANUP_TIMER_EXRIRY: /*PVR_cleanup timer message*/
				stat = PvrCleanup_ReceiveMessage(msg);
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

/*===========================================================================*/
PUBFUNC XSTATUS XTV_SendMessage (XMSG *msg)
{

    XDEBUG_DEFINE_FUNC(XTV_SendMessage)

    XSTATUS stat;
    stat = X_OK;

    stat = XTVServicesMWSendMsg (msg);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XTV_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC(XTV_Notify)

    XSTATUS stat = X_OK;

    stat = PSC_GetFatalError ();
	/* don't pass notifications until PSC starts running */
    if ((stat == X_OK) && ( XINIT_IsPSCRunning() == XTRUE)) {

		/* call the notify functions of the other modules */
		/* WARNING: the order of notifications between the different modules might be important. */
		if (stat == X_OK) {
		    stat = PSC_RCM_Notify (event, pEventData);
		}
		if (stat == X_OK) {
			stat = CACONVERT_Notify(event, pEventData);
		}
		if (stat == X_OK) {
			stat = EXPIRY_Notify(event, pEventData);
		}
		if (stat == X_OK) {
			stat = RENTAL_EXPIRY_Notify(event, pEventData);
		}
		if (stat == X_OK) {
			stat = PVR_Notify(event, pEventData);
		}
#ifdef XTVSER_FEATURE_HDD_EXTENDER
		if (stat == X_OK)
		{
			stat = eHDDMGR_Notify(event, pEventData);
		}
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
	}
	else
	{
		stat = PSC_RCM_Notify (event, pEventData);
		if (stat == X_OK) {
            stat = PVR_Notify (event, pEventData);
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "End stat %d",stat);

	return stat;
}

