/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  States control Module                               *
*  File Name           :  States.h                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Application States           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.5  $$Author:   ramarajb  $$Date:   25 Sep 2006 22:09:34  $ *
*                                                                             *
******************************************************************************/
#ifndef _STATES_H_
#define _STATES_H_


#define MAX_ERROR_MESSAGE_LENGTH        (256)
#define MAX_ERROR_SEVERITY_LENGTH       (128)
#define MAX_X_COORDS            (720)
#define MAX_625_Y_COORDS        (576)
#define MAX_525_Y_COORDS        (480)
/*#define LOCAL_INTERACTIVE_START_PAGE  "file:/TestApp.fdr"*/


/* Format Hard Drive Timer Handler */
#define FORMAT_KEYSTROKE_TIMEOUT_MS         100  /* how long to wait for RECORD keystroke (ms)*/
#define FORMAT_DRIVE_TIMEOUT_MS             100 /* how long it takes to format a hard drive (ms)*/

/* The type of bootjava "E_"ngine that has a main event handler registered via the APPMGR */
typedef enum
{
    E_NONE      = 0,
    E_MCHAI     = 1,
    E_HTML      = 2
} ENGINE_TYPE;

/* The type of bootjava "A_"pplication currently running */
typedef enum
{
    A_NONE  = 0,
    A_EPG   = 1,
    A_ITV   = 2
} APPLICATION_TYPE;

typedef struct osd_state
{
    const EVENTHDL *handler_list;
    void (*Display)(struct osd_state *state);
    void (*Exit)(struct osd_state *state);
    TAG area_tag;
    USHORT num_objs;
    const void **object_list;
    TAG *obj_tag;
} OSDSTATE;

typedef enum _ITV_EXIT_REASON_CODE
{
    ITV_EXIT_REASON_KEY_PRESS                           = 0,
    ITV_EXIT_REASON_THERMAL_STATE_CHANGE                = 1,
    ITV_EXIT_REASON_FORCE_TUNE                          = 2,
    ITV_EXIT_REASON_AUTO_STANDBY_WARNING                = 3,
    ITV_EXIT_REASON_CONFLICT                            = 4,
    ITV_EXIT_REASON_REMINDER                            = 5,
    ITV_EXIT_REASON_BOOK_FROM_ITV                       = 6,
    ITV_EXIT_REASON_HDD_POWER_STATE_CHANGE              = 7,
    ITV_EXIT_REASON_REMINDER_AUTO_TUNE                  = 8,
    ITV_EXIT_REASON_RECORDED_EOF                        = 9,
    ITV_EXIT_REASON_USER_MONITORING_TIMER_EXPIRED       = 10,
    ITV_EXIT_REASON_USER_MONITORING_EMM_RECEIVED        = 11,
    ITV_EXIT_REASON_SI_MONITORING_TIMER_EXPIRED         = 12,
    ITV_EXIT_REASON_DEVICE_ATTACHED                     = 13,
    ITV_EXIT_REASON_DEVICE_DETACHED                     = 14,
    ITV_EXIT_REASON_STOP_PLAYBACK                       = 15,
    ITV_EXIT_REASON_UNKNOWN                             = 16,
    ITV_EXIT_REASON_STANDBY                             = 17,
    ITV_EXIT_REASON_SIGNAL_LOSS                         = 18,
    ITV_EXIT_REASON_OVER_AIR_MSG                        = 19,
    ITV_EXIT_REASON_CARD_STATUS                         = 20,
    ITV_EXIT_REASON_VIEWING_PROBLEM                     = 21,
    ITV_EXIT_REASON_PROFILE_VIEWING_BLOCKED             = 22,
    ITV_EXIT_REASON_REMOTE_ACTION                       = 23,
    ITV_EXIT_REASON_PPC                                 = 24,
    ITV_EXIT_REASON_TIME_BASED_BLOCKED                  = 25,
    ITV_EXIT_REASON_DEVICE_UNORDERLY_DEACTIVATED        = 26,
    ITV_EXIT_REASON_NO_WIFI_ACCESS_POINT_DATA           = 27,
    ITV_EXIT_REASON_TIMER_EXPIRED                       = 28,
    ITV_EXIT_REASON_WATERMARK_EVENT_RECEIVED            = 29,
    ITV_EXIT_REASON_RTN_NEW                             = 30, /* New RTN received */
    ITV_EXIT_REASON_RTN_CHANGED                         = 31,  /* RTN value modified */
    ITV_EXIT_REASON_SOFTWARE_DOWNLOAD                   = 32,  /* Software download received due to plugin mismatch */
    ITV_EXIT_REASON_EPG_REQUEST                         = 33,   /* exit itv app based on EPG request */
    ITV_EXIT_REASON_PERIODIC_REBOOT                     = 34,
    ITV_EXIT_REASON_SEG_SERVICE_TUNE_BACK_TIMER_EXPIRED = 35,
    ITV_EXIT_REASON_THRESHOLD_PERIODIC_REBOOT           = 36,
    ITV_EXIT_REASON_FP_SANCTION_OSD                     = 37
}ITV_EXIT_REASON_CODE;

/* This holds the information regarding the status of device */
typedef struct _DEVICE_STATUS_INFO
{
    UBYTE device_type;
    UBYTE device_id;
    UBYTE status_mode;
    ULONG current_status;
}DEVICE_STATUS_INFO;

typedef struct _STREAM_PPC_INFO
{
    ULONG   program_id;
    ULONG   ppc_state;
} STREAM_PPC_INFO;

typedef struct _PL_CONTROL_GFX_CLIENTS
{
    BOOLEAN enable;
} PL_CONTROL_GFX_CLIENTS;

#ifdef FEATURE_ANALYTICS_LOGGER
typedef void (*MWProcessInitCallback)();

typedef void (*ComponentStatusCallback)(void *payload);
#endif /* FEATURE_ANALYTICS_LOGGER */

extern OSDSTATE ErrorMessage_state;
extern OSDSTATE native_state;
extern OSDSTATE engine_state;

extern USHORT CurrentVerticalResolution;


#ifdef RETURN_PATH_SUPPORTED

extern UBYTE g_ubServerIPAddress_a;
extern UBYTE g_ubServerIPAddress_b;
extern UBYTE g_ubServerIPAddress_c;
extern UBYTE g_ubServerIPAddress_d;
extern USHORT g_usServerPortNum;

extern STATUS ConfigureProxyServer(void);

#endif /* RETURN_PATH_SUPPORTED */

extern UBYTE g_szInteractiveStartPage[];


extern USHORT       gBrSimCurrentServiceIndex;
extern SERVICE_REF  gBrSimServices[];
extern USHORT       gBrSimNumServices;

/*********************External Functions exposed*****************************/
typedef struct
    _PL_ITV_BRODCASTER_NETWORK_TUNE_EVENT
    {
        ULONG dummy;
    } PL_ITV_BRODCASTER_NETWORK_TUNE_EVENT;

ULONG
    ENGAPIAppStateGetLastITVExitEvent(void);

void
	ENGAPIAppStateSetLastITVExitEvent(ULONG event);

ITV_EXIT_REASON_CODE
	ENGAPIAppStateGetITVExitReasonCode(void);

ULONG
    ENGAPIAppStateGetITVExitEvent(ITV_EXIT_REASON_CODE reason);

/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateSetLastITVExitDeviceStatus
 *  Description   : Sets the details of the device, that LAST caused ITV exit.
 *                  Note: This function will be called only when the ITV exit
 *                        reason is thermal state change.
 *  Parameters    : PL_TEMPERATURE_WARNING *temp_pl
 *                         UBYTE statusMode,
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void
	ENGAPIAppStateSetLastITVExitDeviceStatus(
	                                       PL_TEMPERATURE_WARNING *temp_pl,
										   UBYTE status_mode);

/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateGetDeviceCacheForITVExit
 *  Description   : Puts the details of the device, that LAST caused ITV to exit into
 *                       device_info structure.
 *  Parameters    : DEVICE_INFO *device_info
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS
	ENGAPIAppStateGetDeviceCacheForITVExit(DEVICE_STATUS_INFO *device_info);

STATUS
	ENGAPIAppStateGetITVExitKeyCode(ULONG *key_code);

ULONG
    ENGAPIAppStateGetMultiKeyCombination(void);

BOOLEAN
    ENGAPIIsITVExitByError(void);

BOOLEAN
    ENGAPIAppStateHasTransitionOccured(void);

extern void
    ENGAPIStatesSetApplicationType(APPLICATION_TYPE new_app_type);

extern APPLICATION_TYPE
    ENGAPIStatesGetApplicationType(void);

STATUS
    ENGAPIAppStateGetOSDTag(TAG *osd_tarea);

STATUS
	ENGAPIAppStateStoreAudioMuteStatus(void);

STATUS
	ENGAPIAppState_ReStoreAudioMuteStatus(void);

STATUS
	ENGAPIAppStateEnableITVReminderNotification(_in_ BOOLEAN enable);

BOOLEAN
	ENGAPIAppStateIsITVReminderNotificationEnabled(void);

STATUS
	ENGAPIAppStateSetReminderLocator(_in_ LOCATOR *event_loc);

STATUS
	ENGAPIAppStateGetReminderLocator(_out_ LOCATOR *event_loc);
#ifdef FEATURE_SECURE_NVRAM_CLEAR
extern void
    ENGAPIAppStateSetAlarmforNVMClear();
extern void
    ENGAPIAppStateCancelAlarmforNVMClear();
#endif

/*******************************************************************************
 *
 *  Function Name	:  ENGAPIAppStateGetPPCInfo
 *  Description		: Gets the PPC state of the download event which caused
 *                    the interactive exit.
 *  Parameters		:_out_ STREAM_PPC_INFO *ppc_info
 *  Changes			:
 *  Returns 		: OK if successful , ERROR otherwise
 *
 ******************************************************************************/
STATUS
        ENGAPIAppStateGetPPCInfo(_out_ STREAM_PPC_INFO *ppc_info);

/*******************************************************************************
 *
 *  Function Name	:  ENGAPIAppStateSetPPCInfo
 *  Description		: Sets the PPC state of the download event which caused
 *                    the interactive exit.
 *  Parameters		: _in_ STREAM_PPC_INFO *ppc_info
 *  Changes			:
 *  Returns 		: OK if successful , ERROR otherwise
 *
 ******************************************************************************/
STATUS
        ENGAPIAppStateSetPPCInfo(_in_ STREAM_PPC_INFO *ppc_info);

#ifdef FEATURE_OVERLAY_APP
STATUS APPSTATE_NotifyMessageHandler(_in_ ULONG event,
											_in_ void *payload);
#endif/*FEATURE_OVERLAY_APP*/
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
typedef struct app_hide_params
{
    UBYTE *payload;
    UBYTE *status;
}APP_HIDE_PARAMS;

void ENGAPIAppStateExecuteAppFDR(UBYTE *urlPath);
STATUS ENGAPIAppStateHideAppFDR(UBYTE *payload, UBYTE *status);
void ENGAPIAppStateNotifySignalToCmaf(ITV_EXIT_REASON_CODE event);
STATUS ENGAPIAppStateExecuteInteractiveApp(UBYTE *url);
void ENGAPIUpdateItvAppTuneUrl(UBYTE *url);

#endif
/****************Functions Internal To AppEngine ****************************/

/* Event Handler get/set functions */
extern STATUS GetDefaultHandlerList(EVENTHDL **event_hdl);

extern STATUS SetDefaultHandlerList(EVENTHDL *event_hdl);

extern void App_HideBrowser(void);

extern STATUS GotoPreviousState(void);

extern void ChangeState(OSDSTATE *new_state);

extern void SetupOSD(void);

extern STATUS ConfigureServer(void);

/* Determines whether we can start the Browser in the current state */
extern BOOLEAN CanShowBrowser(void);

extern ENGINE_TYPE GetEngineType(void);

extern void SetEngineType(ENGINE_TYPE new_eng_type);

void APPENGINE_DebugMessage(const char *msg, ...);

STATUS ApplicationExitInteractive(void);

/*
 * GIRGITMANAGER_Init() and ChangeState() have been moved from ApplicationStart() to APPSTATE_EPGInit().
 * In case of loading of assets from a non-IP source, this function is called directly from ApplicationStart().
 * In case of an IP source, we wait for EV_OFS_COMM_LINK_STATUS event and the IP_Handler calls APPSTATE_EPGInit().
 * These changes are done as part of EPG RELOAD feature.
 */
void APPSTATE_EPGInit(void);

#ifdef RETURN_PATH_SUPPORTED
/* Sets the return path configuration based on client coniguration
   NOTE: RETURN_PATH_SUPPORTED is an Engine internal macro which will be
   enabled with project features FEATURE_PSTN_CALLBACK OR FEATURE_IP_SUPPORT.
*/
USHORT APPSTATE_SetupReturnPath(void);

#endif /* RETURN_PATH_SUPPORTED */

/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
STATUS APPSTATE_SetInteractiveFonts(void);
#endif

/* Gets the client specific application name of fdr in the format "/filename.fdr" */
STATUS APPSTATE_GetAppFDRName(UBYTE *fdr);

#ifdef ITV_EXCLUSIVE_FONT
STATUS ENGAPIRegisterEPGFonts(void);
STATUS ENGAPIRegisterITVFonts(void);
STATUS ENGAPIUnRegisterEPGFonts(void);
STATUS ENGAPIUnRegisterITVFonts(void);
#endif /* ITV_EXCLUSIVE_FONT */

void ENGAPIAppStateSetLastITVExitStatusCode(ULONG status_code);
ULONG ENGAPIAppStateGetLastITVExitStatusCode(void);

#ifdef FEATURE_ANALYTICS_LOGGER
/******************************************************************************
 *
 *   Function  :   ENGAPIAppStateRegisterMWInitHandler
 *
 *   Description :   Register the MW Process Init Event callback for IVP logger.
 *
 *   Returns     :   STATUS - returns OK with success else returns ERROR
 *
 *   ******************************************************************************/
STATUS
    ENGAPIAppStateRegisterMWInitHandler(MWProcessInitCallback handler);

/******************************************************************************
 *
 *   Function    :   ENGAPIAppStateRegisterComponentStatusHandler
 *
 *   Description :   Register the component status callback for IVP logger.
 *
 *   Returns     :   STATUS - returns OK with success else returns ERROR
 *
 *   ******************************************************************************/
STATUS
    ENGAPIAppStateRegisterComponentStatusHandler(ComponentStatusCallback handler);
#endif /* FEATURE_ANALYTICS_LOGGER */

/******************************************************************************
 *
 *   Function    : APPSTATE_EnableGFXClients
 *
 *   Description : Enables/Disables the graphics operations
 *
 *   Returns     : STATUS - returns OK with success else returns ERROR
 *
 *   ******************************************************************************/
STATUS APPSTATE_EnableGFXClients(BOOLEAN gfx_enable);

#endif /* _STATES_H */
