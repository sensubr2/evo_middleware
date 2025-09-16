/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

===========================================================================
  \Implementation details:

=========================================================================
  VSS file:    $Workfile: bridge.c $    $Revision: 56 $
  VSS last change:    $Author: Snovogro $    $Date: 9/26/04 3:56p $    $Modtime: 9/26/04 3:56p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "bridge_version.h"
#include "xotvch.h"
#include "bridge_common.h"
#include "bridgehookmacro.h"

#include "xmwinit.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "xtv1_037.h"
#include "alarm.h"
#include "deviceman.h"
#include "epg_bridge.h"
#include "bridge.h"
#include "xclient.h"
#include "xporting.h"
#include "x37_init.h"
#include <string.h>
#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1

#include "opentvx.h"
#include "ipc_api.h"

#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(BRDG)
XDEBUG_DEFINE_FILE("BRIDGE", BRDG)

#if defined XTVSER_CONFIG_OPENTV_CORE11 || defined XTVSER_CONFIG_OPENTV_CORE20

#define EPG_ACTIVE				EPG_running
#define POPUP					"EPGpopup"

#elif defined XTVSER_CONFIG_PROJECT_SKY_PLUS

#define EPG_ACTIVE				EPG_is_active
#define POPUP					"popup"

#else

#error "No XTVSER_CONFIG defined for that project"

#endif

/* Delay between catalog changes notifications. */
#define EPG_CATALOG_MSG_DELAY (1 * MILI_PER_SEC)

/* delay between notification and sending the start play message to the EPG */
#define START_PLAY_DELAY (0.300)

/*maximal number of MIs*/
#define MAX_MI_NUMBER 2

/*indexes for MI_data array*/
#define MASTER_INDEX 0
#define SLAVE_INDEX 1




/* Type definitions for all the data related to single MI*/
typedef struct {

    int			MI_id;						/* MI id */
    XCLIENT_ID  epg_client_ID;				/* Client handle for EPG program */
    XCLIENT_ID  intApp_client_ID;			/* Client handle for application */

    XBOOL		is_popup_up;				/* Whether popup is up */

    XBOOL		catalog_change_msg_waiting;	/* Whether a change message is waiting to arrive */
    ALARM_REL	epg_msg_alarm;				/* Timer for triggering sending msg to the EPG. */
    XBOOL		msg_timer_on;				/* Whether  epg_msg_alarm is on or not. */

    XCATHANDLE	locked_cat_handle;			/* Catalog handle used for lock */
    XULONG		num_catalog_locks;			/* Number of locks done for that catalog handle. */
    XULONG		num_client_locks;			/* Number of locks done for the client DB. */

} BRIDGE_MI_DATA;


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {if (&a) {};}
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/* version string for WHAT.COM */
const char *BRIG_VersionString = XTVSER_VERSION_STRING("OCodeBridge", BRIDGE_VERSION);


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*data for different MIs*/
static BRIDGE_MI_DATA MI_data[MAX_MI_NUMBER];

/* EPG client handle for device manager */
static DEVICEMAN_CLIENT_HANDLE BridgeEpgDeviceManClient = DEVICEMAN_CLIENT_HANDLE_INVALID;

#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1

static ipc_id_t master_process_id;
static ipc_id_t slave_process_id;

#endif
/*****************************************************************************\
  \Functions prototypes

\*****************************************************************************/

extern int sprintf(char *, const char *, ...);
extern int atoi(const char *);

extern bool EPG_is_active (void);			/* OpenTV function */
extern int EPG_running(void);


#ifndef XTVSER_CONFIG_MW_MI_SLAVE

PRVFUNC XSTATUS BRIDGE_ReleaseLock(_in_ secure_attb *app_attrib,_in_ int MI_id );

//Avram- never referenced function
//PRVFUNC XSTATUS BRIDGE_iAppNotifyFunction(XCLIENT_ID clientID, XCLIENT_notifyParams *params);

#endif

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
PRVFUNC XSTATUS BRIDGE_epgNotifyFunction(_in_ XCLIENT_ID clientID,
                                         _in_ XCLIENT_notifyParams *params );

#endif

/*NA@NDS added in order to support dual*/
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
PRVFUNC XSTATUS BRIDGE_epgDefaultNotifyFunction(_in_ XCLIENT_ID clientID,
										        _in_ XCLIENT_notifyParams *params);
#endif

PRVFUNC XSTATUS XINIT_Recovery_status_notify (XNOTIFY_TYPE recovery_finish_status, 
											  XULONG user_data);

PRVFUNC XSTATUS BRIDGE_EPGMsgOrPopup (_in_ XMSG *msg);

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
PRVFUNC XSTATUS BRIDGE_prepareCatalogChangedMsg(_in_ int MI_id,
												_in_out_ XMSG *msg,
												XBOOL *toSend);

PRVFUNC XSTATUS BRIDGE_handleEPGMsgTimer (ALARM_REL *alarm);
#endif

PRVFUNC XSTATUS BRIDGE_raisePopup (char **popup_args);

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
PRVFUNC void BridgeDeviceManCallback (void * clientData,
									  XLONG eventData1,
									  XLONG eventData2);
#endif

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
PRVFUNC XSTATUS BRIDGE_GetEPGsClients (	_out_ XCLIENT_ID *pMaster_client_id,
										_out_ XCLIENT_ID *pSlave_client_id);
#endif


PRVFUNC XSTATUS BRIDGE_GetMIid (_out_ int *pMI_id);

PRVFUNC XSTATUS BRIDGE_GetIndex (_out_ int *pIndex);

PRVFUNC XSTATUS BRIDGE_GetIndexByMI (_in_ int MI_id,
								 _out_ int *pIndex);

PRVFUNC XSTATUS BRIDGE_GetMIidByClient (_in_ XCLIENT_ID client_id,
										 _out_ int *pMI_id);

//Avram- never referenced function
//PRVFUNC XSTATUS BRIDGE_GetIndexByClient (_in_ XCLIENT_ID client_id,
//										 _out_ int *pIndex);

PRVFUNC XSTATUS BRIDGE_IsClientOnMaster (_in_ XCLIENT_ID client_id,
										 _out_ XBOOL *pIsClientOnMaster);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*****************************************************************************/
/* PACKAGE FUNCTIONS */

#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1

XSTATUS init_caller_mi_detection(void)
{

	ipc_process_get_handle(IPC_OTV_MASTER_MI, &master_process_id);
    ipc_process_get_handle(IPC_OTV_SLAVE_1_MI, &slave_process_id);

    return X_OK;

}

XBOOL is_master_mi_caller(void)
{
    ipc_id_t process_id;

    ipc_process_get_caller_handle(&process_id);
    if (process_id==master_process_id)
    {
        return XTRUE;
    }
    return XFALSE;
}

XBOOL is_slave_mi_caller(void)
{
    ipc_id_t process_id;

    ipc_process_get_caller_handle(&process_id);
    if (process_id==slave_process_id)
    {
        return XTRUE;
    }
    return XFALSE;
}

#endif

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_Init (void)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_Init")

	XSTATUS		stat = X_OK;
	int			i;
    
	stat = XDEBUG_REGISTER(BRDG, XTRUE, NORMAL_DEBUG, BRIG_VersionString, 0);
	if (stat != XSTATUS_OK) { /* in non-debug */
		stat = X_OK;
		XDEBUG_WARNING_1(0u, "XDEBUG_REGISTER failed (stat = %d)", stat);
	}

	XDEBUG_LOW_REPORT_1(0u, "=========BRIDGE INIT STARTED:%s\n", BRIG_VersionString);

	for (i = 0 ; i < MAX_MI_NUMBER ; i++) {

		MI_data[i].MI_id = -1;

		MI_data[i].epg_client_ID = XCLIENT_ILLEGAL_ID;

		MI_data[i].intApp_client_ID = XCLIENT_ILLEGAL_ID;

		MI_data[i].catalog_change_msg_waiting = XFALSE;

		MI_data[i].epg_msg_alarm.milli = EPG_CATALOG_MSG_DELAY;
		MI_data[i].epg_msg_alarm.repeat = XFALSE;
		MI_data[i].epg_msg_alarm.timer_proc = BRIDGE_handleEPGMsgTimer;
		MI_data[i].epg_msg_alarm.userdata = (void *)i;

		MI_data[i].msg_timer_on = XFALSE;

		MI_data[i].locked_cat_handle = XCATHANDLE_ILLEGAL;

		MI_data[i].num_catalog_locks = 0;

		MI_data[i].num_client_locks = 0;
	}

	/* setting default notify function for EPG */
	if (stat == X_OK)
		stat = XCLIENT_SetDefaultEventNotifyFunction (E_XCLIENT_NOTIFY_TYPE_EPG_APP, BRIDGE_epgNotifyFunction);

    /* benka:setting default notify function for iAPP test app - for MWolfhart */
	/*if (stat == X_OK)
        stat = XCLIENT_SetDefaultEventNotifyFunction (E_XCLIENT_NOTIFY_TYPE_INTERACTIVE_APP , BRIDGE_iAppNotifyFunction);
	*/
	/* register default device manager notifications */
	if (stat == X_OK) {
		stat = DEVICEMAN_SetDefaultNotifyCallback (BridgeDeviceManCallback);
	}

	/* set default callback function, to be used in case of PSC in fatal error */
	if (stat == X_OK) {
		XCLIENT_SetDefaultEventNotifyFunction (E_XCLIENT_NOTIFY_TYPE_NONE, BRIDGE_epgDefaultNotifyFunction);/*NA@NDS changed in order to support dual*/
	}

#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
	if (stat == X_OK) {
	stat = init_caller_mi_detection();
	}
#endif

	if (stat == X_OK) {
		stat=XINIT_RegisterRecoveryNotifyFunc( XINIT_Recovery_status_notify , 0);
	}
	return stat;
}
#endif



/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_Term (void)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_Term")

	XSTATUS stat = X_OK;

	if ((stat == X_OK) && (BridgeEpgDeviceManClient != DEVICEMAN_CLIENT_HANDLE_INVALID)) {
		stat =  DEVICEMAN_UnregisterClient (BridgeEpgDeviceManClient);
	}

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_ReceiveMessage (_in_ XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_ReceiveMessage")

	XSTATUS		stat = X_OK;
    
    XBOOL		isToSend = XFALSE; /* whether this message is of type that needs to be sent */
	/*	XBOOL		isMaster = XFALSE;*/ /* commented out to clear warning */

	/* !!! update whenever a new EPG notify type is added !!! */
	switch (msg -> XTYPE) {

		case E_XPVR_NOTIFY_CREATED_LIVE:
		case E_XPVR_NOTIFY_START_LIVE:
		case E_XPVR_NOTIFY_STOP_LIVE:
		case E_XPVR_NOTIFY_DESTROYED_LIVE:
		case E_XPVR_NOTIFY_LIVE_SNATCHED:
		case E_XPVR_NOTIFY_END_LIVE:
		case E_XPVR_NOTIFY_CREATED_RECORD:
		case E_XPVR_NOTIFY_START_RECORD:
		case E_XPVR_NOTIFY_STOP_RECORD:

		case E_XPVR_NOTIFY_DESTROYED_RECORD:
		case E_XPVR_NOTIFY_CREATED_PLAY:
		case E_XPVR_NOTIFY_START_PLAY:
		case E_XPVR_NOTIFY_STOP_PLAY:
		case E_XPVR_NOTIFY_DESTROYED_PLAY:
		case E_XPVR_NOTIFY_SPEED:
		case E_XPVR_NOTIFY_OFFSET:


		case E_XPVR_NOTIFY_REACHED_BEGIN:
		case E_XPVR_NOTIFY_REACHED_END:
		case E_XPVR_NOTIFY_REACHED_INTERRUPTION:
		case E_XPVR_NOTIFY_REACHED_NEW_EVENT:

        /*NA@NDS added in order to support SHC in DD*/
        case E_XUTIL_NOTIFY_DISK_CHECK_RESULT :
		/*-----------------09/11/2007 8:22AM----------------
		 * benka - bridge support for cgms-a notifications
		 * --------------------------------------------------*/
		case E_XPVR_NOTIFY_REACHED_CONTENT_INFO:
		case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
		case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
		case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
		case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT:
		case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
		case E_XPVR_NOTIFY_LAST:

		case E_XCONFLICT_NOTIFY_OCCURRED:
		case E_XCONFLICT_NOTIFY_RESOLVED:

		case E_XRCM_NOTIFY_CONFLICT_OPENED:
		case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
		case E_XRCM_NOTIFY_CONFLICT_UPDATED:

		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
		case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
		case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
		case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:

		case E_XSETUP_NOTIFY_VALUE_CHANGED:

		case E_XPUSH_NOTIFY_READY:

		case E_XDEVICE_MANAGER_NOTIFY:

		case E_XCLIENT_NOTIFY_CLIENT_ADDED:
		case E_XCLIENT_NOTIFY_CLIENT_DELETING:
		case E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED:
		case E_XCLIENT_NOTIFY_CLIENT_OPENED:
		case E_XCLIENT_NOTIFY_CLIENT_CLOSING:
		/* for system health check */
		case E_XPVR_NOTIFY_ENABLE :
		
			isToSend = XTRUE;
			break;
		default:
			break;
	}  /*  switch (msg -> XTYPE) */
	/* epg2epg notifications */
	if ((msg -> XTYPE >= E_XNOTIFY_TYPE_SKY_EPG_RANGE_START) && (msg -> XTYPE <= E_XNOTIFY_TYPE_SKY_EPG_RANGE_END)) {
		isToSend = XTRUE;
	}

	/* It's a message which comes from the second instance */
	/* send message to master or slave */
	if ((stat == X_OK) && (isToSend == XTRUE)) {
		stat = BRIDGE_EPGMsgOrPopup (/*(optv_message *)*/ msg);
	}

	return stat;
}



#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/* exported by MASTER imported by SLAVE */
/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_AppInit (_in_ secure_attb *app_attrib,
								_in_ XBOOL isPopup)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_AppInit")

	XSTATUS		stat = X_OK;
	int			MI_id = -1;
	int			index = -1;


	if (stat == X_OK) {
		stat = BRIDGE_GetMIid (&MI_id);
	}
	if ((stat == X_OK) && (MI_id != -1)) {
		stat = BRIDGE_GetIndexByMI (MI_id, &index);
	}
	/* at the first time, can't find index by MI */
	if ((stat == X_OK) && (index == -1)) {
		stat = BRIDGE_GetIndex (&index);
	}

	if ((stat == X_OK) && (index != -1) && (isPopup == XTRUE)) {
		if (MI_data[index].is_popup_up == XFALSE) {
			MI_data[index].is_popup_up = XTRUE;
		}
	}
	if (stat == X_OK) {
		stat = BRIDGE_ReleaseLock (app_attrib, MI_id);
	}

	return stat;
}
#endif


#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/* exported by MASTER imported by SLAVE */
/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_AppExit (_in_ secure_attb *app_attrib,
								_in_ XBOOL isPopup)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_AppExit")

	XSTATUS		stat = X_OK;
	int			MI_id = -1;
	int			index = -1;


	if (stat == X_OK) {
		stat = BRIDGE_GetMIid (&MI_id);
	}
	if ((stat == X_OK) && (MI_id != -1)) {
		stat = BRIDGE_GetIndexByMI (MI_id, &index);
	}
	/* at the first time, can't find index by MI */
	if ((stat == X_OK) && (index == -1)) {
		stat = BRIDGE_GetIndex (&index);
	}

	if ((stat == X_OK) && (index != -1) && (isPopup == XTRUE)) {		/*application to close is popup*/
		MI_data[index].is_popup_up = XFALSE;
	}

	if (stat == X_OK) {
		stat = BRIDGE_ReleaseLock (app_attrib, MI_id);
	}


	return stat;
}
#endif


#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_XclientOpen (_in_ XCLIENT_ID client_id,
									_in_ XCLIENT_NOTIFY_TYPE notify_type,
									_in_ XCLIENT_notifyFUNC func)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_XclientOpen")

	XSTATUS		stat = X_OK;
	int			MI_id = -1;
	int			index = -1;


	stat = BRIDGE_GetMIid (&MI_id);

	if ((stat == X_OK) && (MI_id != -1)) {
		stat = BRIDGE_GetIndexByMI (MI_id, &index);
	}
	/* at the first time opening a client on MI, can't find index by MI */
	if ((stat == X_OK) && (index == -1)) {
		stat = BRIDGE_GetIndex (&index);
	}


	if ((stat == X_OK) && (index != -1)) {
		MI_data[index].MI_id = MI_id;

		switch (notify_type) {
			case E_XCLIENT_NOTIFY_TYPE_EPG_APP:
				MI_data[index].epg_client_ID = client_id;
				break;

			case E_XCLIENT_NOTIFY_TYPE_INTERACTIVE_APP:
				MI_data[index].intApp_client_ID = client_id;
				break;

			case E_XCLIENT_NOTIFY_TYPE_NONE :
				break;

			default:
				XDEBUG_ASSERT_ZERO ("Unhandled client notify type");
				stat = X_ERROR;
				break;

		} /* switch */
	}

	if (stat == X_OK) {
		stat = XCLIENT_Open (client_id, notify_type, func);
	}

	return stat;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_DeviceManClientRegistered(_in_ DEVICEMAN_CLIENT_HANDLE device_man_client_handle)
{
	XSTATUS stat = X_OK;

	BridgeEpgDeviceManClient = device_man_client_handle;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_DeviceManClientUnregistered(_in_ DEVICEMAN_CLIENT_HANDLE device_man_client_handle)
{
	XSTATUS stat = X_OK;
	UNUSED_ARG(device_man_client_handle)

	BridgeEpgDeviceManClient = DEVICEMAN_CLIENT_HANDLE_INVALID;

	return stat;
}


/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_CatalogLocked(_in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_CatalogLocked")

	XSTATUS		stat = X_OK;
	int			index = -1;


	stat = BRIDGE_GetIndex (&index);

	if ((stat == X_OK) && (index != -1))
		XDEBUG_ASSERT ((MI_data[index].locked_cat_handle == XCATHANDLE_ILLEGAL) || (MI_data[index].locked_cat_handle == cat_handle));

	/* Store this handle */
	if ((stat == X_OK) && (index != -1)) {
		if (MI_data[index].locked_cat_handle == XCATHANDLE_ILLEGAL) {
			MI_data[index].locked_cat_handle = cat_handle;
		}
		(MI_data[index].num_catalog_locks)++;
	}


	return stat;
}



/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_CatalogUnLocked(_in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_CatalogUnLocked")

	XSTATUS		stat = X_OK;
	int			index = -1;

	UNUSED_ARG(cat_handle)

	stat = BRIDGE_GetIndex (&index);


	if ((stat == X_OK) && (index != -1)) {
		(MI_data[index].num_catalog_locks)--;
	}

	/* DB has been unlocked - clear catalog. */
	if ((stat == X_OK) && (index != -1)) {
		if (MI_data[index].num_catalog_locks == 0) {
			MI_data[index].locked_cat_handle = XCATHANDLE_ILLEGAL;
		}
	}

	return stat;
}



/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_ClientLocked(void)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_ClientLocked")

	XSTATUS		stat = X_OK;
	int			index = -1;


	stat = BRIDGE_GetIndex (&index);

	/* Since lock is increasing a counter do the same here*/
	if ((stat == X_OK) && (index != -1)) {
		(MI_data[index].num_client_locks)++;
	}

	return stat;
}



/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_ClientUnLocked(void)
{
	XDEBUG_DEFINE_FUNC("BRIDGE_ClientUnLocked")

	XSTATUS		stat = X_OK;
	int			index = -1;


	stat = BRIDGE_GetIndex (&index);

	/* reduce locks counter */
	if ((stat == X_OK) && (index != -1)) {
		(MI_data[index].num_client_locks)--;
	}

	return stat;
}



/*****************************************************************************/
/* PRIVATE FUNCTIONS */

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_ReleaseLock (_in_ secure_attb *app_attrib,
									_in_ int MI_id )
/*!<
  \Description: release EPG locks in case it exited without unlock
  \Parameters:
      \- app_attrib
      \- MI_id
  \Returns:
---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_ReleaseLock")

	XSTATUS			stat = X_OK;
	XBOOL			isToClose = XFALSE;
	int				index = -1;
	int	                i;

	UNUSED_ARG(app_attrib)

	stat = BRIDGE_GetIndexByMI (MI_id, &index);

	/* at the first time opening client on MI, can't find index by MI */
	if ((stat == X_OK) && (index == -1)) {
		stat = BRIDGE_GetIndex (&index);
	}

	if ((stat == X_OK) && (index != -1)) {
		if (MI_data[index].locked_cat_handle != XCATHANDLE_ILLEGAL) {
			XDEBUG_HIGH_REPORT_2(0u, "Releasing locked catalog handle: 0x%x, MI_data[index].num_catalog_locks = %d\n",MI_data[index].locked_cat_handle,MI_data[index].num_catalog_locks);

			for (i = 0 ; i < (int)(MI_data[index].num_catalog_locks) ; i++) {
				stat = XCATALOG_Unlock (MI_data[index].locked_cat_handle);
			}
			if (stat == X_OK) {
				MI_data[index].locked_cat_handle = XCATHANDLE_ILLEGAL;
				MI_data[index].num_catalog_locks = 0;
			}
		}


		/*if interactive application is active, then close it*/
		if ((stat == X_OK) && (MI_data[index].intApp_client_ID != XCLIENT_ILLEGAL_ID)) {
			isToClose = XTRUE;

			if (isToClose == XTRUE) {
				stat = XCLIENT_Close (MI_data[index].intApp_client_ID);
				MI_data[index].intApp_client_ID = XCLIENT_ILLEGAL_ID;
			}
		}

		/* release locks on client DB */
		for (i = 0; i < (int)(MI_data[index].num_client_locks) ; i++) {
			stat = XCLIENT_Unlock();
		}
	}

	return stat;
}
#endif



#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_epgNotifyFunction(_in_ XCLIENT_ID clientID,
										 _in_ XCLIENT_notifyParams *params)
/*!<
  \Description: Notify function used by EPG client to notify EPG since we
    can't use direct calls to O-code
  \Parameters:
      \- params :
  \Returns:
\---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_epgNotifyFunction")

	XSTATUS			stat = X_OK;
    XMSG			msg;
	XBOOL			isMaster = XFALSE;
	XBOOL			toSend = XTRUE;
	XBOOL			isClientOnMaster = XFALSE;
	XULONG			ticks_per_sec = 0;
	int				MI_id;

    /* Set the message params */
    msg.msg_class=X37_MSG_CLASS;
    msg.XTYPE = (XUSHORT) params -> reason;
    msg.MSG_ID = params -> identifier;
    msg.MSG_RESULT_LONG = params -> result.unsigned_val;


	stat = BRIDGE_GetMIidByClient (clientID, &MI_id);
	/* filtering the msg */
	if (stat == X_OK) {

		switch (msg.XTYPE)
		{
			case E_XPVR_NOTIFY_START_PLAY:
				/* a small delay here to overcome drivers sending the message too early */
				ticks_per_sec = X_NDS_OS_Time_Tick_Per_Sec ();
				X_NDS_OS_Time_Delay ((unsigned long)(START_PLAY_DELAY * ticks_per_sec));
				break;
			case  E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
				/* ignore messages with program id illegal because they mean general change */
				if ((stat == X_OK) && (msg.MSG_ID != XPROGRAM_ID_ILLEGAL)) {
					stat = BRIDGE_prepareCatalogChangedMsg (MI_id, &msg, &toSend);
				}
				break;
			default:
				break;
		} /*switch*/
	}


	if ((stat == X_OK) && (toSend == XTRUE)) {
		stat = BRIDGE_IsMaster (&isMaster);

		if (stat == X_OK) {
			stat = BRIDGE_IsClientOnMaster (clientID, &isClientOnMaster);
		}

		XDEBUG_LOW_REPORT_2(0u, "Context: %d, ClientOnMaster: %d", isMaster, isClientOnMaster);

		if (stat == X_OK) {
			if (isClientOnMaster == XFALSE) {
				stat = BRIDGE_SendMsgSlave (&msg);
			} else if (isMaster == XTRUE) {	/* Need to send from the Master to the Slave */
				stat = BRIDGE_EPGMsgOrPopup (&msg);
			} else if (isMaster == XFALSE) { /* Need to send from the Slave to the Master */
				stat = BRIDGE_SendMsg (&msg);
			}
		}
	}

	return stat;
}
#endif


/* on both RCUs */
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_EPGMsgOrPopup (_in_ XMSG *msg)
/*!<
  \Description: send msg to the EPG or raise popup.
  !!! NOTE- this function always called from the right context.

  \Parameters:
      \- params :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_EPGMsgOrPopup")

	XSTATUS			stat = X_OK;
	char			*argvee[5] = {NULL, NULL, NULL, NULL , NULL};
	E_APP_TYPE		app_type = E_APP_TYPE_UNKNOWN;
	char			arg_str [20];
	XBOOL			toSend;
	XBOOL			isEPG = XFALSE;
	XBOOL			isPopup = XFALSE;


	if (stat == X_OK) {
		stat = BRIDGE_GetCurrentAppType (&app_type);
	}
	if (stat == X_OK) {
		stat = BRIDGE_isEPGRunning (&isEPG);
	}

    if ((stat == X_OK) && (app_type == E_APP_TYPE_POPUP)) {
		isPopup = XTRUE;
	}

	toSend = XTRUE;

    /*in opentv you can't send messages to the EPG if it's not running, if needed you raise pop-ups*/
	if ((stat == X_OK) && (isEPG == XFALSE) && (isPopup == XFALSE)) {
	    switch (msg -> XTYPE)
	    {
			case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:		/*NEWREMIND*/
				argvee [1] = "psc_reminder_trigger";
				argvee [2] = "2";							/*Reminder */
			            sprintf(arg_str,"%d",msg ->MSG_ID);
				argvee [3] = (&(arg_str[0]));				/*argvee 3 gets the begin address of str*/
				break;

			case E_XRCM_NOTIFY_CONFLICT_OPENED:
        		argvee [0] = POPUP;
                argvee [1] = "res_clash";                           /* new conflict */
                sprintf(arg_str,"%d",msg -> MSG_ID);
                argvee [2]=&(arg_str[0]);                           /*argvee 2 gets the begin adress of str*/
				break;

			case E_XINIT_NOTIFY_RECOVERY_PASSED:
			case E_XINIT_NOTIFY_RECOVERY_FAILED:
				toSend = XTRUE;
				break;

			default:
				toSend = XFALSE;
				break;
		}	/*  switch (msg -> XTYPE) */
	}

	if ((stat == X_OK) && (toSend == XTRUE)) {
	    XDEBUG_LOW_REPORT_6(0u, "^^^^^^^^ApplicationMessage[type:%d, l[0] = 0x%08x, l[1] = 0x%08x] isEPG [%d] isPopup [%d] toSend[%d]\n",
						msg->type, msg->info.l[0], msg->info.l[1],isEPG,isPopup,toSend);
	}


	/*if message needs to be sent - send it */
	if ((stat == X_OK) && (toSend == XTRUE))
	{
		BRIDGE_HOOK_NOTIFICATION((msg));			/*macro. DON'T remove doubled brackets!!! */

	    if ((stat == X_OK) && ((isEPG) || (isPopup))) {
        	app_post_message ((optv_message*) msg);
		} else {
			stat = BRIDGE_raisePopup (argvee);
		}
	}

	return stat;
}


/* in DUAL DECODE BRIDGE_SendMsgSlave exported by SLAVE imported by MASTER*/
/*---------------------------------------------------------------------------*/
#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
#ifdef XTVSER_CONFIG_MW_MI_SLAVE
PKGFUNC XSTATUS BRIDGE_SendMsgSlave(_in_ XMSG *msg)
#else
PKGFUNC XSTATUS BRIDGE_SendMsg(_in_ XMSG *msg)
#endif

/*!<
  \Description: sends a message to the slave appearance of BRIDGE
  \Parameters:
		\- msg : EPG notification
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifdef XTVSER_CONFIG_MW_MI_SLAVE
	XDEBUG_DEFINE_FUNC("BRIDGE_SendMsgSlave")
#else
	XDEBUG_DEFINE_FUNC("BRIDGE_SendMsg")
#endif


	XSTATUS		stat = X_OK;


	XDEBUG_LOW_REPORT_0(0u, "Start");
	if (stat == X_OK) {
		stat = XTVServicesMWSendMsg (msg);
	}

	return stat;
}
#endif


/*stub for non DUAL DECODE code */
#ifndef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS BRIDGE_SendMsgSlave(_in_ XMSG *msg)

/*!<
  \Description:
  \Parameters:
		\- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_SendMsgSlave")

	XSTATUS		stat = X_OK;
	UNUSED_ARG(msg)

	return stat;
}
#endif

/*stub for non DUAL DECODE code */
#ifndef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS BRIDGE_SendMsg(_in_ XMSG *msg)

/*!<
  \Description:
  \Parameters:
		\- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_SendMsg")

	XSTATUS		stat = X_OK;
	UNUSED_ARG(msg)

	return stat;
}
#endif




#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_prepareCatalogChangedMsg(_in_ int MI_id,
												_in_out_ XMSG *msg,
												_out_ XBOOL *toSend)
/*!<
  \Description: Handle sending of catalog changed messages to the EPG,
  !!! NOTE - this function always called from the right context.
  \Parameters:
      \- msg : EPG notification
      \- *toSend : Whether to send msg to EPG
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_prepareCatalogChangedMsg")

	XSTATUS		stat = X_OK;
	int			index = -1;


	/* send change msg for add / delete and changes to strategy property */
	if ((stat == X_OK)
		&& (msg->XTYPE == E_XCATALOG_NOTIFY_PROGRAM_UPDATED)
		&& (msg->info.l[0] != XPROGRAM_ID_ILLEGAL)  /* ignore the general updated message */
/* Comments the below lines since it is not used today ctlg.h not included */
/*#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
		&& (msg->info.l[1] != E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY)
		&& (msg->info.l[1] != E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY)
#endif*/
		&& (msg->info.l[1] != E_XCATALOG_PROP_STRATEGY_RECORD)
		&& (msg->info.l[1] != E_XCATALOG_PROP_STRATEGY_REMIND)
#ifndef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
		&& (msg->info.l[1] != E_XCATALOG_PROP_STRATEGY_SERIES)
		&& (msg->info.l[1] != E_XCATALOG_PROP_STRATEGY_LINK)
		&& (msg->info.l[1] != E_XCATALOG_PROP_KEEP)
#endif
		&& (msg->info.l[1] != E_XCATALOG_PROP_STRATEGY_RESUME)
		&& (msg->info.l[1] != E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE)
                && (msg->info.l[1] != E_XCATALOG_PROP_PLANNER_FLAGS)
		&& (msg->info.l[1] != E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW )
		&& (msg->info.l[1]!=E_XCATALOG_PROP_EVENT_STATUS)
		&& (msg->info.l[1]!=E_XCATALOG_PROP_START_TIME)
		&& (msg->info.l[1]!=E_XCATALOG_PROP_DURATION)
		&& (msg->info.l[1]!=E_XCATALOG_PROP_VIEWED)
        #ifdef XTVSER_CONFIG_SUPPORT_GENESIS
		&& (msg->info.l[1]!=E_XCATALOG_PROP_EVENT_NAME)
        #endif
        && (msg->info.l[1]!=E_XCATALOG_PROP_CHANNEL_NAME)
		&& (msg->info.l[1]!=E_XCATALOG_PROP_RATING)
#ifdef XTVSER_FEATURE_PVOD_CONTROL
		&& (msg->info.l[1]!=E_XCATALOG_PROP_REMOVED_FROM_ANYTIME)
#endif
)
	{
		*toSend = XFALSE;
	}

	/* If there is no timer on - send change msg to EPG and set timer to 1 second. */
	/* get the current index for MI_data*/
	stat = BRIDGE_GetIndexByMI (MI_id, &index);

	/* in the first time, can't find index by MI */
	if ((stat == X_OK) && (index == -1)) {
		stat = BRIDGE_GetIndex (&index);
	}

	if ((stat == X_OK) && (index != -1) && ((*toSend) == XTRUE)) {
		if (MI_data[index].msg_timer_on == XFALSE){
			*toSend = XTRUE;
			MI_data[index].catalog_change_msg_waiting = XFALSE;
			stat = ALARM_SetREL(&(MI_data[index].epg_msg_alarm));
			if (stat == X_OK) {
				MI_data[index].msg_timer_on = XTRUE;
			}
		} else {
			/* Turn on msg waiting flag - but don't send msg - it will be sent when timer arrives. */
			*toSend = XFALSE;
			MI_data[index].catalog_change_msg_waiting = XTRUE;
		}
	}

	return stat;
}
#endif


#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_handleEPGMsgTimer (ALARM_REL *alarm)
/*!<
  \Description: Timer callback function - sends EPG catalog changed msg if such
  message was received in the last second. mechanism to thin out msgs streaming to EPG
  \Parameters:
      \- alarm :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_handleEPGMsgTimer")

	XSTATUS					stat = X_OK;
	XCLIENT_notifyParams	notifyParams;
	int						index = -1;

	index = (int)(alarm -> userdata);

	if ((stat == X_OK) && (index != -1)) {
		MI_data[index].msg_timer_on = XFALSE;
		/* If during the last second there was a message of catalog change to the EPG, then it was delayed
		and sent just now, in order to avoid  flooding of EPG msg queue. Use updated with program id illegal*/
		if (MI_data[index].catalog_change_msg_waiting == XTRUE) {
			notifyParams.reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
			notifyParams.identifier = XPROGRAM_ID_ILLEGAL;
			notifyParams.result.unsigned_val = E_XCATALOG_PROP_LAST;
			MI_data[index].catalog_change_msg_waiting = XFALSE;
			/* Using msg that doesn't raise pop-up, if we want to raise pop-up then need to check if we can do
			that from timer context. */

			if ((stat == X_OK) && (MI_data[index].epg_client_ID != XCLIENT_ILLEGAL_ID)) {
				stat = BRIDGE_epgNotifyFunction(MI_data[index].epg_client_ID, &notifyParams);
				XDEBUG_LOW_REPORT_1(0u, "sending EPG notification of catalog change. index: %d \n ", index);
			}
		}
	}

	return X_OK;
}
#endif



/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS BRIDGE_isEPGRunning (XBOOL *isEPG)
/*!<
  \Description: Check if EPG is running in the current context.
  \Parameters:
      \- isEPG : XTRUE if the EPG is currently running.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_isEPGRunning")

	XSTATUS		stat = X_OK;


    *isEPG = (XBOOL)(EPG_ACTIVE());

    return stat;
}


/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS BRIDGE_GetCurrentAppType (E_APP_TYPE *app_type)
/*!<
  \Description: Get type of currently running app.
   !!! NOTE- this function always called from the right context.
  \Parameters:
      \- app_type : Type of currently running application.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_GetCurrentAppType")

	XSTATUS		stat = X_OK;
	XBOOL		is_epg = XFALSE;
	XBOOL		is_popup = XFALSE;

	if (stat == X_OK) {
		stat = BRIDGE_isEPGRunning(&is_epg);
		is_popup = (XBOOL) o_app_is_pop_up();
	}

	XDEBUG_LOW_REPORT_3(0u, "EPG_running: %d o_app_is_pop_up: %d app_current: %d\n",
		is_epg, is_popup, app_current());
	if ((stat == X_OK) && (is_epg == XTRUE))
	{
		// Volume popup over EPG, both EPG_RUNNING and is_popup returns true
		if (is_popup)
		{
			*app_type = E_APP_TYPE_VOL_POPUP_EPG;
		}
		else
		{
		*app_type = E_APP_TYPE_EPG;
		}
	} 
	else
	{		
		if ((stat == X_OK) && (is_popup)) 
		{
			*app_type = E_APP_TYPE_POPUP;
		} 
		else 
		{
			*app_type = E_APP_TYPE_INT_APP;
		}
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_raisePopup (char **popup_args)
/*!<
  \Description: Raise popup on the RCU of the current context if no other popup is up
   !!! NOTE- this function always called from the right context.
  \Parameters:
      \- popup_args : Popup arguments.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_raisePopup")

	XSTATUS		stat = X_OK;
	int			index = -1;


	stat = BRIDGE_GetIndex (&index);

	if ((stat == X_OK) && (index != -1)) {
		if (MI_data[index].is_popup_up == XFALSE) {
			/* Raise popup only if popup is not already running because OpenTV have problems in handling too many queued pop-ups. */
			XDEBUG_LOW_REPORT_3(0u, "popup_args[0]=%s,popup_args[1]=%s,popup_args[2]=%s\n",popup_args[0],popup_args[1],popup_args[2]);

			o_app_pop_up(POPUP,0xFFFFFFFF, 4, popup_args);
		}
	}

    return stat;
}


#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
PRVFUNC void BridgeDeviceManCallback (void *clientData,
									  XLONG eventData1,
									  XLONG eventData2)
/*!<
  \Description: Device manager callback - calls the EPGs notify function for DeviceMan notifications.
  \Parameters:
      \- clientData :
      \- eventData1 :
      \- eventData2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BridgeDeviceManCallback")

	XSTATUS					stat = X_OK;
	XCLIENT_notifyParams	params;
	XCLIENT_ID				master_epg_client_id = XCLIENT_ILLEGAL_ID;
	XCLIENT_ID				slave_epg_client_id = XCLIENT_ILLEGAL_ID;
	//int						index = -1;

	UNUSED_ARG(clientData)

	params.reason = E_XDEVICE_MANAGER_NOTIFY;
	params.identifier = eventData1;
	params.result.signed_val = eventData2;


	if (stat == X_OK) {
		stat = BRIDGE_GetEPGsClients (&master_epg_client_id, &slave_epg_client_id);
	}

	if ((stat == X_OK) && (master_epg_client_id != XCLIENT_ILLEGAL_ID)) {
		stat = BRIDGE_epgNotifyFunction (master_epg_client_id, &params);
	}
	if ((stat == X_OK) && (slave_epg_client_id != XCLIENT_ILLEGAL_ID)) {
		stat = BRIDGE_epgNotifyFunction (slave_epg_client_id, &params);
	}

	return;
}
#endif


/*NA@NDS added in order to support dual*/
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_epgDefaultNotifyFunction(_in_ XCLIENT_ID clientID,
										        _in_ XCLIENT_notifyParams *params)
/*!<
  \Description: Default callback - calls the EPGs for defaults notifications in case of XCLIENT in fatal error (probably digibox mode).
  \Parameters:
      \- clientData :
      \- eventData1 :
      \- eventData2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_epgDefaultNotifyFunction")

#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
    XMSG	msg;

    /* Set the message params */
    msg.msg_class=X37_MSG_CLASS;
    msg.XTYPE = params -> reason;
    msg.MSG_ID = params -> identifier;
    msg.MSG_RESULT_LONG = params -> result.unsigned_val;

	BRIDGE_SendMsg (&msg);/*NA@NDS send message to current mi*/
    BRIDGE_SendMsgSlave (&msg);/*NA@NDS Will send message to the slave directly or through the proxy if called from master*/

	return X_OK;
#else
    return BRIDGE_epgNotifyFunction(clientID, params);
#endif /*XTVSER_CONFIG_PLATFORM_DUAL_DECODE1*/
}
#endif


#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_GetEPGsClients (_out_ XCLIENT_ID *pMaster_epg_client_id,
									   _out_ XCLIENT_ID *pSlave_epg_client_id)
/*!<
  \Description: Gets the two EPG client id's
  \Parameters:
      \- *pMaster_client_id :
      \- *pSlave_client_id :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_GetEPGsClients")

	XSTATUS		stat = X_OK;


	*pMaster_epg_client_id = MI_data[MASTER_INDEX].epg_client_ID;
	*pSlave_epg_client_id = MI_data[SLAVE_INDEX].epg_client_ID;


	return stat;
}
#endif


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_GetMIid (_out_ int *pMI_id)
/*!<
  \Description: Returns the MI_id of the current context.
  \Parameters:
      \- *pMI_id :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_GetMIid")

	XSTATUS		stat = X_OK;
	
#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1

	XBOOL		isMaster = XTRUE;

	stat = BRIDGE_IsMaster (&isMaster);

	if (isMaster == XTRUE) {
		*pMI_id = 1;
	} else {
		*pMI_id = 0;
	}

#else
	*pMI_id = 1;

#endif

	return stat;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_GetIndex (_out_ int *pIndex)
/*!<
  \Description: Finds the index for the current context.
  \Parameters:
      \- *pIndex :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_GetIndex")

	XSTATUS		stat = X_OK;
	XBOOL		isMaster = XFALSE;


	*pIndex = -1;

	stat = BRIDGE_IsMaster (&isMaster);

	if ((stat == X_OK) && (isMaster == XTRUE)) {
		*pIndex = MASTER_INDEX;
	} else if (stat == X_OK) {
	    *pIndex = SLAVE_INDEX;
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_GetIndexByMI (_in_ int MI_id, _out_ int *pIndex)
/*!<
  \Description: Finds the index of MI_data holding the MI_id.
  \Parameters:
      \- MI_id :
      \- *pIndex :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_GetIndexByMI")

	XSTATUS		stat = X_OK;
	int			i;


	*pIndex = -1;

	for (i = 0 ; i < MAX_MI_NUMBER ; i++) {
		if (MI_data[i].MI_id == MI_id) {
			*pIndex = i;
			break;
		}
	}

	return stat;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_GetMIidByClient (_in_ XCLIENT_ID client_id,
										 _out_ int *pMI_id)

/*!<
  \Description: Finds the index of MI_data holding the client.
  \Parameters:
      \- client_id :
      \- *pIndex :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_GetMIidByClient")

	XSTATUS		stat = X_OK;
	int			i;


	*pMI_id = -1;

	for (i = 0 ; i < MAX_MI_NUMBER ; i++) {
		if ((MI_data[i].epg_client_ID == client_id)
			|| (MI_data[i].intApp_client_ID == client_id)) {
			*pMI_id = MI_data[i].MI_id;
			break;
		}
	}

	return stat;
}


//Avram- never referenced
/*---------------------------------------------------------------------------*/
//PRVFUNC XSTATUS BRIDGE_GetIndexByClient (_in_ XCLIENT_ID client_id,
//										 _out_ int *pIndex)
/*!<
  \Description: Finds the index of MI_data holding the client.
  \Parameters:
      \- client_id :
      \- *pIndex :
  \Returns:
\*---------------------------------------------------------------------------*/
//{
//	XDEBUG_DEFINE_FUNC("BRIDGE_GetIndexByClient")
//
//	XSTATUS		stat = X_OK;
//	int			i;
//
//
//	*pIndex = -1;
//
//	for (i = 0 ; i < MAX_MI_NUMBER ; i++) {
//		if ((MI_data[i].epg_client_ID == client_id)
//			|| (MI_data[i].intApp_client_ID == client_id)) {
//			*pIndex = i;
//			break;
//		}
//	}
//
//	return stat;
//}



/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS BRIDGE_IsMaster (_out_ XBOOL *pIsMaster)
/*!<
  \Description: Finds a free index in the right array.
  \Parameters:
      \- *pIndex :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_IsMaster")

	XSTATUS		stat = X_OK;

#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1

	*pIsMaster = is_master_mi_caller();

#else

	*pIsMaster = XTRUE;

#endif

	return stat;
}



/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS BRIDGE_IsClientOnMaster (_in_ XCLIENT_ID client_id,
										 _out_ XBOOL *pIsClientOnMaster)
/*!<
  \Description: Check if client is on master.
  \Parameters:
		\- clientID
		\- isClientOnMaster
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("BRIDGE_IsClientOnMaster")

	XSTATUS		stat = X_OK;


	*pIsClientOnMaster = XFALSE;

	if ((MI_data[MASTER_INDEX].epg_client_ID == client_id)
		|| (MI_data[MASTER_INDEX].intApp_client_ID == client_id)) {

		*pIsClientOnMaster = XTRUE;
	}

	return stat;
}

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
PKGFUNC XSTATUS BRIDGE_GetConnIdFromMWTag ( _in_  XCONN_MW_TAG tag,
										    _out_ XCONNID *pConnId) {
	XDEBUG_DEFINE_FUNC("BRIDGE_GetConnIdFromMWTag")
	XSTATUS stat = X_OK;
	XCONNECTION	xconn = XCONNECTION_INVALID;

	*pConnId = E_XCONNID_UNDEF;

	stat = XMW_CONN_GetFromTag(tag, &xconn);

	if (stat == X_OK)
		stat = XMW_CONN_GetConnID(xconn, pConnId);

	return stat;
}
#endif
PRVFUNC XSTATUS XINIT_Recovery_status_notify (XNOTIFY_TYPE recovery_finish_status, XULONG user_data){
	/*!< 
	\Description: callback for XINIT recovery status.
	\Parameters:
	\- XINIT_RECOVERY_STATUS
	\- user_data for furure use
	\Returns:
	\*----------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC("XINIT_Recovery_status_notify")

	XMSG			msg;

	UNUSED_ARG(user_data)	
	
	/* Set the message params */
	msg.msg_class=X37_MSG_CLASS;
	msg.XTYPE = recovery_finish_status;
	msg.MSG_ID = (XLONG)NULL;
	msg.MSG_RESULT_LONG = (XLONG)NULL;

	return BRIDGE_EPGMsgOrPopup (&msg);
}

PKGFUNC XSTATUS BRIDGE_CheckEPGVersion(_in_ char *EPG_Bridge_Version){

	XDEBUG_DEFINE_FUNC("BRIDGE_CheckEPGVersion")

	int EPG_x,EPG_z, XTV_x, XTV_z;
	char* p_epg=EPG_Bridge_Version;
	char* p_xtv=BRIDGE_VERSION;
	/*set x and z. example version =20.0.69 => x=20,z=69 */
	EPG_x=atoi(p_epg);
	XTV_x=atoi(p_xtv);
	p_epg=strchr(p_epg, '.');
	p_xtv=strchr(p_xtv, '.');
	
	p_epg=strchr(p_epg+1, '.');
	p_xtv=strchr(p_xtv+1, '.');
	EPG_z=atoi(p_epg+1);
	XTV_z=atoi(p_xtv+1);
	
	if((EPG_x!=XTV_x)||(EPG_z>XTV_z))
		XDEBUG_ASSERT_ZERO("EPG bridge version is not compatible with native bridge version!!!");
	
	return X_OK; 
}

PUBFUNC XSTATUS BridgeSetEPGActive (XBOOL epg_active) {
	XDEBUG_DEFINE_FUNC("BridgeSetEPGActive")

	XSTATUS stat = X_OK;

	XDEBUG_LOW_REPORT_1(0u, "Entered. epg_active =%d\n", epg_active);

	XINIT_SetEPGActive(epg_active);

	return (stat);
}

