/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  \File       : xutils.c
  \Created    : March 20, 2005 11:16:25
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "xutils_common.h"
#include "pscser_common.h"
#include "xsetup.h"
#include "xmwinit.h"
#include "xinfo.h"
#include "meta_def.h"
#include "ctlg.h"
#include "xsched.h"
#include "xt_t048.h"
#include "xtv1_037.h"
#include "tdate.h"
#include "type2str.h"
#include "xca.h"
#include "caconvert.h"
#include "ppvman.h"
#include "xutils.h"
#include "xutil_disk.h"
#include "xporting.h"
#include "xutils.h"
#include "pvr.h"
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
#include "play.h"
#else
#include "pplay.h"
#endif
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "bgtask.h"
#ifdef OPENTV
#include "ocp.h"
#endif /*OPENTV*/
#include "pvr_type2str.h"
#include "xutils_high_version.h"
#ifdef XTVSER_CONFIG_PDM_ON
    #include "pdmapi.h"
#endif/*XTVSER_CONFIG_PDM_ON*/
#include "xinit_int.h"
#include "live.h"
#include "dtune.h"
#include "rb.h"
#include "vodplay.h"
#include "xdevman_xtv.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(UTLH)
XDEBUG_DEFINE_FILE(__FILE__, UTLH)

#define XUTILS_HIGH_DISPLAY_TIMER (30 * MILI_PER_SEC) /* milli seconds*/

#ifndef UNUSED_ARG

#define UNUSED_ARG(a) {(void)(a);}

#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* local ( NON static ) */
const char *XUTL_HIGH_VersionString = XTVSER_VERSION_STRING("XUTILS_HIGH", XUTILS_HIGH_VERSION);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* local ( static ) */
XDEVMAN_USER_HANDLE XutilsHighDeviceUser;
static XBOOL IsXutilHighActive  = XFALSE;

static ALARM_REL xutils_high_display_alarm;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#ifdef PSC_DEBUG_ON
PRVFUNC XSTATUS XutilsHighDisplayTimerSet(void);
PRVFUNC XSTATUS XutilsHighDebugDisplay(ALARM_REL *timer);
#endif
/* local ( static ) */
PRVFUNC XSTATUS XUTIL_HIGH_Prepare(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/



/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_HIGH_Init(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_HIGH_Init)
    XSTATUS	status= X_OK;
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    status = XDEBUG_REGISTER(UTLH, XFALSE, NORMAL_DEBUG, XUTL_HIGH_VersionString, 0);
#else
	status = XDEBUG_REGISTER(UTLH, XTRUE, NORMAL_DEBUG, XUTL_HIGH_VersionString, 0);
#endif
	if (status != XSTATUS_OK) {
		if(status == XSTATUS_ERROR) {
			/* non-debug version */
			status = X_OK;
		}
		else {
			XDEBUG_WARNING_1(0u, "XDEBUG_REGISTER failed (status = %d)", status);
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Finished with stat=%d \n", status);

	return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_HIGH_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
									_in_ XSYSTEM_MODE_ACTION action, 
									_in_ XINIT_CHANGE_MODE_CALLBACK cb, 
									_in_ XULONG tag)
{

	XDEBUG_DEFINE_FUNC(XUTIL_HIGH_EnterMode)

	XSTATUS stat = X_OK;
	switch(mode)
	{
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_RUN) 
			{
				if (IsXutilHighActive ) {
					stat = XUTIL_HIGH_Term();
					IsXutilHighActive  = XFALSE;
				}
			}	
			break;

		case SYSTEM_MODE_FULL_PVR:
		
			if (action == E_XMODE_ACTION_PREPARE)
			{
				XUTIL_HIGH_Prepare ();
				XUTIL_DISK_Init();
				IsXutilHighActive  = XTRUE;
		   }

#ifdef PSC_DEBUG_ON
		   if (action == E_XMODE_ACTION_RUN)
		   {

			XutilsHighDisplayTimerSet();

																		
			}	
#endif
			break;
		
	}
	return stat ;

}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_HIGH_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag)
{
	XDEBUG_DEFINE_FUNC(XUTIL_HIGH_StopDeviceActivity)
	XSTATUS stat = X_OK;

    if (IsXutilHighActive ) {
         stat = XUTIL_HIGH_Term();
        IsXutilHighActive  = XFALSE;
    }

	XDEBUG_LOW_REPORT_1(0u,"XUTIL_HIGH_StopDeviceActivity finished stat=%d\n",(XLONG)stat);
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS XUTIL_HIGH_Prepare(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_HIGH_Prepare)
	XSTATUS status= X_OK;

	XDEVMAN_AddDevicesUser((XCHAR *)"XUTILS_HIGH", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &XutilsHighDeviceUser);

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_HIGH_Term(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_HIGH_Term)
	XSTATUS status= X_OK;

	
#ifdef PSC_DEBUG_ON
	  ALARM_ClearREL(&xutils_high_display_alarm);
#endif
    if(XutilsHighDeviceUser != XDEVMAN_ILLEGAL_HANDLE){
	    status = XDEVMAN_RemoveDevicesUser(XutilsHighDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
        if(status == XSTATUS_OK){
            XutilsHighDeviceUser = XDEVMAN_ILLEGAL_HANDLE;
        }
    }

	status = XUTIL_DISK_Term ();

	return status;
}

/*===========================================================================*/
XSTATUS XUTIL_GetVersionString (_in_ _out_ XSTRING version_string )
{

	XDEBUG_DEFINE_FUNC(XUTIL_GetVersionString)

	XSTATUS stat = X_OK;

	/* we assume that the caller of the function alocates the version_string buffer
	   of at least XUTIL_MAX_VERSION_STR_LEN long */

#if defined (XTVSER_CONFIG_PROJECT_MOR) || defined (XTVSER_CONFIG_PROJECT_SKYIT) || defined (XTVSER_CONFIG_PROJECT_FOXTEL)

	extern char * XTV_VER_VersionName(void);

	XDEBUG_EAPIENTER_1(0u, "version staring:%s", (char*)version_string);

	version_string[0] = '\0'; /* clear output string */
    if (stat == X_OK) {
		strncpy((char *)version_string, (const char *) XTV_VER_VersionName(), XUTIL_MAX_VERSION_STR_LEN);
	}

#else
	extern char * NDS_XTVSER_VersionName(void);

	XDEBUG_EAPIENTER_1(0u, "version staring:%s", (char*)version_string);

	version_string[0] = '\0'; /* clear output string */
    if (stat == X_OK) {
		strncpy((char *)version_string, (const char *) NDS_XTVSER_VersionName(), XUTIL_MAX_VERSION_STR_LEN);
	}

#endif

	XDEBUG_EAPIEXIT_2(0u, "status:%d, version string:%s", stat, (char*)version_string);

    return stat;
}



/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_WarmBoot(void){
	

	XDEBUG_DEFINE_FUNC(XUTIL_WarmBoot)

    XSTATUS stat = X_OK;
    XBOOL isXTVTerminated = XFALSE;

	XDEBUG_EAPIENTER_0(0u, "");

    XINIT_IsXTVTerminated(&isXTVTerminated);
    if (isXTVTerminated == XFALSE) {
		stat = X_ERROR;
		XDEBUG_ASSERT_ZERO("XTV was not terminated yet. Cannot boot\n");		
    }
	
    /* Reboot */
	if (stat == X_OK) {
		XDEBUG_EXTBEFORE_0(0u, "XMW_WarmBoot");

		XMW_WarmBoot();

		XDEBUG_EXTAFTER_0(0u, "XMW_WarmBoot");
    }

	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
	
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetAnimationLed(XBOOL value)
{

	XDEBUG_DEFINE_FUNC(XUTIL_SetAnimationLed)

    XSTATUS      stat = X_OK;
    XLED_REQUEST led_request;
    XLED_MODE    led_mode = E_XLED_MODE_NORMAL;

    /* convert the request */
    if (value == XTRUE) {
        led_request.mode = E_XLED_OP_MODE_ON;
    } else {
        led_request.mode = E_XLED_OP_MODE_OFF;
    }

    /* Led Play ON */
    led_request.led_id = XLED_ID_PLAY;
	if (stat == X_OK) {
		XDEBUG_EXTBEFORE_2(0u, "XMW_LED_Request. led_id:%d, mode:%d", led_request.led_id, led_request.mode);

        stat = XMW_LED_Request(led_request);

		XDEBUG_EXTAFTER_1(0u, "XMW_LED_Request. status:%d", stat);
	}

    /* Led Record ON */
    led_request.led_id = XLED_ID_RECORD;
	if (stat == X_OK) {
		XDEBUG_EXTBEFORE_2(0u, "XMW_LED_Request. led_id:%d, mode:%d", led_request.led_id, led_request.mode);

        stat = XMW_LED_Request(led_request);

		XDEBUG_EXTAFTER_1(0u, "XMW_LED_Request. status:%d", stat);
	}

    /* Led Spin FLASH SPEED_NORMAL */
    /* If the LedMode is OFF, the SPIN Led has not to be switch on */
    stat = XSETUP_GetLedMode(&led_mode);

    /* If stat not OK it can be due to a Fatal Error */
    /* And because this function is used in Disk_Format */
    /* Force the status to TRUE and the mode to ON */

    if (stat != X_OK) {
        led_mode = E_XLED_MODE_NORMAL;
        stat = X_OK;
    }

    led_request.led_id = XLED_ID_SPIN;
    if (value == XTRUE) {
        led_request.mode = E_XLED_OP_MODE_ANIMATE;
    }
    led_request.request_data.speed = XLED_SPEED_REVERSE_DEFAULT;

	if ((stat == X_OK) && (led_mode != E_XLED_MODE_OFF)) {
		XDEBUG_EXTBEFORE_3(0u, "XMW_LED_Request. led_id:%d, mode:%d, speed:%d", 
			led_request.led_id, led_request.mode, led_request.request_data.speed);

        stat = XMW_LED_Request(led_request);

		XDEBUG_EXTAFTER_1(0u, "XMW_LED_Request. status:%d", stat);
	}

    return stat;
}

/*===========================================================================*/
XSTATUS XUTIL_GetCaHandleByCaServiceId (_in_ XDATA caServiceId,
										_out_ XDATA *pCaHandle)
{

	XDEBUG_DEFINE_FUNC(XUTIL_GetCaHandleByCaServiceId)

	XSTATUS stat = X_OK;
    XSTATUS ppvManStat = X_ERROR;  /* status of ppv manager handle */
	PPVMAN_HANDLE ppvManHandle; /* handle to the ppv manager */
	XPPVMAN_LIST_HANDLE ppvman_list_handle;

	stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);

	XDEBUG_EAPIENTER_1(0u, "caServiceId length:%u", caServiceId.length);
	XDEBUG_EAPIENTER_10(0u, "caServiceId (first 10) --->" "%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x...", 
			caServiceId.data[0],caServiceId.data[1],caServiceId.data[2],caServiceId.data[3],caServiceId.data[4],
			caServiceId.data[5],caServiceId.data[6],caServiceId.data[7],caServiceId.data[8],caServiceId.data[9]); 

	/* search for ca service id in ppv manager DB */
	if (stat == X_OK) {
        ppvManStat = PPVMAN_FindByCaServiceId (ppvman_list_handle, caServiceId.data, &ppvManHandle);
		stat =  ppvManStat;
	}
	/* obtain ca handle from the ppv manager db */
    if (stat == X_OK) {
        stat = PPVMAN_GetPropData (ppvman_list_handle, ppvManHandle, E_PPVMAN_PROP_CA_SERV_DATA, pCaHandle);
	}
    /* release handle */
    if (ppvManStat == X_OK) {
        ppvManStat = PPVMAN_FreeHandle (ppvManHandle);
    }


	XDEBUG_EAPIEXIT_2(0u, "status:%d, CaHandle length:%u", stat, pCaHandle->length);
	XDEBUG_EAPIEXIT_10(0u, "CaHandle (first 10) --->" "%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x...", 
			pCaHandle->data[0],pCaHandle->data[1],pCaHandle->data[2],pCaHandle->data[3],pCaHandle->data[4],
			pCaHandle->data[5],pCaHandle->data[6],pCaHandle->data[7],pCaHandle->data[8],pCaHandle->data[9]); 

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_ReceiveMessage (XMSG *pMsg, XBOOL *pB_used)
{

	XDEBUG_DEFINE_FUNC(XUTIL_ReceiveMessage)

    XSTATUS stat = X_OK;
    XUCHAR time_str [70];
    XTIME current_time = XTIME_NULL;
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1 >= XDEBUG_LEVEL_TRACE2+1)
    char *str = "";
#endif/* (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)*/

	*pB_used = XFALSE;

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1 >= XDEBUG_LEVEL_TRACE2+1)
    str = TYPE2STR_Xmsg( pMsg );
#endif/* (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)*/

	TDATE_GetCurrent(&current_time);
    TYPE2STR_XtimeTime(current_time, time_str);

	XDEBUG_HIGH_REPORT_2(0u,"%s ,time:%s \n", str, time_str);


	if ((pMsg->XTYPE >= E_XUTILS_NOTIFY_INTERNAL_XUTILS_MODULE_START) &&
										(pMsg->XTYPE <= E_XUTILS_NOTIFY_INTERNAL_XUTILS_MODULE_END)) {
		switch(pMsg->XTYPE){
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
		}
		
	}

	else if ((pMsg->XTYPE >= E_XUTILS_NOTIFY_INTERNAL_XUTIL_DISK_MODULE_START) && 
									(pMsg->XTYPE <= E_XUTILS_NOTIFY_INTERNAL_XUTIL_DISK_MODULE_END)) {
		stat = XUTIL_DISK_ReceiveMessage(pMsg);
		*pB_used = XTRUE;
	}
		
	else if ((pMsg->XTYPE >= E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_START) && 
									(pMsg->XTYPE <= E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_END)) {
		stat = ALARM_ReceiveMessage(pMsg);
		*pB_used = XTRUE;
	}

	else {
		XDEBUG_ASSERT_ZERO ("Unknown message type");
	}

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SendMessage (XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC(XUTIL_SendMessage)

    XSTATUS stat;
    stat = X_OK;

    XTVServicesMWSendMsg (pMsg);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Display (XCATHANDLE cat_handle,
										 XBOOL is_full)
{
	XDEBUG_DEFINE_FUNC(XUTIL_Display)

	XSTATUS stat=X_OK;

#ifdef PSC_DEBUG_ON
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
	XPPVMAN_LIST_HANDLE ppvman_list_handle;

#endif

	UNUSED_ARG(cat_handle)
	UNUSED_ARG(is_full)

#ifdef PSC_DEBUG_ON

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	CATALOG_DisplayInternal (cat_handle, is_full);

	/* Display content of ppv manager db */
        PPVMAN_GetInternalHandle(&ppvman_list_handle);
	PPVMAN_Display (ppvman_list_handle);

	XUTIL_DISK_DisplayDiskSizes ();

	/* XPVR Debug Display */
	PANEL_DebugDisplay();

	Record_DebugDisplay ();
    
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
	Play_DebugDisplay ();
#else
	PPlay_DebugDisplay ();
#endif
	
#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
	Transcode_DebugDisplay();
#endif

	VODPlay_DebugDisplay ();

	RB_DebugDisplay ();

	DTUNE_DebugDisplay();

	LIVE_DebugDisplay ();

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

#endif /*debug*/

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_XTV_Term(void) {

	XDEBUG_DEFINE_FUNC(XUTIL_XTV_Term)

	XSTATUS stat = XSTATUS_OK;

	XDEBUG_EAPIENTER_0(0u, "");
	if(XutilsHighDeviceUser != XDEVMAN_ILLEGAL_HANDLE){
	    stat = XDEVMAN_RemoveDevicesUser(XutilsHighDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
        if(stat == XSTATUS_OK){
            XutilsHighDeviceUser = XDEVMAN_ILLEGAL_HANDLE;
        }
    }
	
	ALARM_ClearREL(&xutils_high_display_alarm);

	stat = XINIT_XTV_Term();

	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_XTV_PartTerm(void) {

	XDEBUG_DEFINE_FUNC(XUTIL_XTV_PartTerm)
    XSTATUS stat = XSTATUS_OK;
	XDEBUG_LOW_REPORT_0(0u,"Start.");

    if(XutilsHighDeviceUser != XDEVMAN_ILLEGAL_HANDLE){
	    stat = XDEVMAN_RemoveDevicesUser(XutilsHighDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
        if(stat == XSTATUS_OK){
            XutilsHighDeviceUser = XDEVMAN_ILLEGAL_HANDLE;
        }
        
    }
	
	return XINIT_XTV_PartTerm();
}

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_HIGH_DevicePowerON(void)
{
	XSTATUS stat = X_OK;
	XUSHORT existingDiskCount;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	
	XDEBUG_DEFINE_FUNC("XutilHigh_PowerDeviceON")
		
	/* turn on the disk */
	if(stat == X_OK)
	{
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,&(existingDisks[0]),&existingDiskCount);
	}
	
	if(stat == X_OK)
	{
		stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, existingDisks[0], XDEVMAN_DEVICE_NEED_SHARE);
	}
	if(stat == X_OK)
	{
		stat = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, existingDisks[0], 60000);
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Finished with stat=%d \n", stat);
	
	return stat;
	
}

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_HIGH_DevicePowerOFF(void)
{
	XSTATUS stat = X_OK;
	XUSHORT existingDiskCount;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];

	XDEBUG_DEFINE_FUNC("XutilHigh_PowerDeviceOFF")
		
		
	/* TBD - for future - to add counters in order not to turn off disk if it is in use */
	if(stat == X_OK)
	{
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,&(existingDisks[0]),&existingDiskCount);
	}
	if(stat == X_OK)
	{
		stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, existingDisks[0], XDEVMAN_DEVICE_NEED_NONE);
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Finished with stat=%d \n", stat);
	
	return stat;
}

#ifdef PSC_DEBUG_ON
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XutilsHighDisplayTimerSet(void)
/*!<
  \Description: Set the timer for another time
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XSTATUS stat = X_OK;

    XDEBUG_DEFINE_FUNC("XutilsHighDisplayTimerSet");

    if (stat == X_OK) {
        xutils_high_display_alarm.milli = XUTILS_HIGH_DISPLAY_TIMER;
        xutils_high_display_alarm.timer_proc = XutilsHighDebugDisplay;
        xutils_high_display_alarm.userdata = XNULL;
        xutils_high_display_alarm.repeat = XFALSE;
        stat = ALARM_SetREL(&xutils_high_display_alarm);
    }
    return stat;
}
#endif

#ifdef PSC_DEBUG_ON
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XutilsHighDebugDisplay(ALARM_REL *timer)
/*!<
  \Description: Print debug display if in debug mode.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XSTATUS stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    static int	debugCounter = 0;

    XDEBUG_DEFINE_FUNC("XutilsHighDebugDisplay");

    UNUSED_ARG(timer)

    if (stat == X_OK) {
        stat = CATALOG_GetHandle(&cat_handle);
    }

    debugCounter++;

    if (debugCounter == 10) {
        debugCounter = 0;
        XUTIL_Display(cat_handle, XTRUE); /* Show full debug every XUTILS_HIGH_DISPLAY_TIMER*10 minutes */
    }
    else {
        XUTIL_Display(cat_handle, XFALSE); /* Show only short debug every XUTILS_HIGH_DISPLAY_TIMER */
    }

    ALARM_ClearREL(&xutils_high_display_alarm);
	
    XutilsHighDisplayTimerSet();

    return stat;
}
#endif

/* EOF */
