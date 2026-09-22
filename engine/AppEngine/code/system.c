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
*  Task/Module Name    :  System utilities                                    *
*  File Name           :  System.c                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with System                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.12  $$Author:   adityaa  $$Date:   Jun 05 2007 16:12:46  $ *
*                                                                             *
******************************************************************************/
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <nds/xstd.h>

#include "type.h"
#include "device.h"

/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"

#ifdef FEATURE_EPG_ADS
#include "dltypes.h"
#include "dynamiclite.h"
#endif

#include "xtv1_037.h"
#include "x37_init.h"

#if ((defined FEATURE_LIVE_DB_SUPPORT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
#include "pcdbif.h"
#endif

#ifdef FEATURE_CONTENT_STREAMING
#include "uplayer.h"
#endif

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "apigfx.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apihdtv.h"
#include "apidld.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiusrio.h"
#include "apirtc.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "apimodem.h"
#include "apinvram.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "content_util.h"
#include "ucos.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif

#ifdef ALIGN_WITH_OVP
#include "vg_dsam.h"
#include "vgc_dsam.h"
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*msp header*/
#include "msptypes.h"
#include "mspif.h"
#include "api_upnp.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* Girgit */
#include "gimtypes.h"

/*appmgr header files*/
#include "appmgr.h"
#include "appmgrevent.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "parental.h"
#include "transportstream.h"
#include "istorage.h"
#include "data2ird.h"
#include "dvbsim.h"
#include "blocked.h"
#include "videoguard.h"
#include "context.h"
#include "system.h"
#include "stream.h"
#include "usermonitoring.h"
#include "favourites.h"
#include "onsim.h"
#include "hidef.h"
#include "purchase.h"
#include "xtvsim.h"
#include "autofav.h"
#include "swdownload.h"
#include "remotercsaction.h"
#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE) || defined(FEATURE_AUTO_FAVOURITES)
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottapp.h"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
#include "timebasedblock.h"
#include "appip.h"
#include "appevent.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "xtvmanrec.h"
#include "pmm.h"
#include "housekeeping.h"
#include "ip.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "switchback.h"
#include "clientdef.h"

#include "apidev.h"
#include "pluggabledevice.h"
#include "apihash.h"
#ifdef FEATURE_DYNAMIC_RETURNPATH
#include "wifi.h"
#endif /* FEATURE_DYNAMIC_RETURNPATH */

#ifdef FEATURE_UPNP_MEDIASERVER
#include "remoteaction.h"
#include "remotecdsaction.h"
#endif /*FEATURE_UPNP_MEDIASERVER*/

#ifdef FEATURE_LUMINOSITY_CONTROL
#include "luminosity.h"
#endif
#ifdef ENABLE_UPNP_CLIENT
#include "upnpclient.h"
#endif

#include "ppm.h"
#if (defined FEATURE_SYNC_AND_GO && defined FEATURE_UNIFIED_PLANNER_SUPPORT)
#include "ppm_requestor.h"
#endif
#include "session.h"
/*LPS*/
#include "lpsapi_util.h"
/* For Logger */
#include "applog.h"

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "vwss_sp_ccs_notification.h"
#ifdef ENABLE_REF_API_SUPPORT
#include "vwss_sp.h"
#include "vwss_sp_common.h"
#include "systemutil_json.h"
#include "vwss_sp_ref_devices.h"
#include "appeng_tms.h"
#endif /* ENABLE_REF_API_SUPPORT */
#endif

#if defined(FEATURE_METADATA_IMAGE_CACHING) || defined(FEATURE_ENC)
/* CMCF Inc */
#include "systemtime.h"
#include "systemlocator.h"

/* MDM Specific includes. */
#include "apimdm.h"
#endif

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#include "mgwclient.h"
#endif

#ifdef ALIGN_WITH_OVP
#include "cloud_sync.h"
#endif


#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#include "caservicemapping.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_sanity_check_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifdef ENABLE_FP_MONITORING
#include "fpmonitor.h"
#endif /* ENABLE_FP_MONITORING */

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

#include "systemui_native.h"
#include "systemui_if.h"

#ifdef FEATURE_CMAF_2_0
#include "apigfx.h"
#include "apigfxkeyevent.h"
#endif /* FEATURE_CMAF_2_0 */
#ifdef ENABLED_WATER_MARKING_SUPPORT
#include "wm_api.h"
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef FEATURE_ANALYTICS_LOGGER
#include "apiplay.h"
#include "nwm.h"
#include "mediaplayer.h"
#include "event_logger.h"
#include "mw_crash_helper.h"
#endif /* FEATURE_ANALYTICS_LOGGER */

#if defined(FEATURE_BLINK_BROWSER)
#include "browser_utils.h"
#endif

#ifdef ENABLE_AVS_SUPPORT
#include "vcapi.h"
#include "vctask.h"
#endif

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_SYSTEM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifndef WEBKIT_STORAGRE_PATH
#define WEBKIT_STORAGRE_PATH "ffs://qtwebkit/"
#endif
#ifndef NETFLIX_STORAGRE_PATH
#define NETFLIX_STORAGRE_PATH "ffs://var/"
#endif
#define HEXA_BASE                   (16)
#define MINUTES_TO_SECS        (60)
#define TICK_TO_MILLISECS    (10)   /* 1 tick is 10 milli seconds */
#define PERMANENT_UNBLOCK (0)
#define BLOCK (1)

#ifdef GRAPHICS_VIDEO_OSD_ALIGNMENT
#define VIDEO_YCOORD_SHIFT (4)
#else
#define VIDEO_YCOORD_SHIFT (0)
#endif

#ifdef FEATURE_STEREOSCOPIC_3D_SUPPORT
#define OSD_DISPARITY_VALUE         (3) /* Disparity value for OSD plane in 3D mode */
#define SUBTITLE_DISPARITY_VALUE    (3) /* Disparity value for Subltitle plane in 3D mode */
#define  DAVINCI_PLANE_TYPE_COUNT   (2) /* Number of planes which use DISPARITY_VALUE */
#endif /* FEATURE_STEREOSCOPIC_3D_SUPPORT */

#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
#define INVALID_TEMPERATURE                            (0)
BOOLEAN cpu_thermal_shutdown_standby_flag = FALSE;
#endif

#ifndef NVRAM_CLEAR_WAIT_TIME
#define NVRAM_CLEAR_WAIT_TIME (1000)   /*In ticks*/
#endif

#ifdef ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT
#define CA_TRIGGER_SAC_CONNECTION_DELAY (5400 * NUMBER_OF_MILLISECONDS_PER_SEC) /* 90 mins */
#endif /* ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#define INVALID_TIME (0)
#define BYPASS_CARD_AUTH_EMM_BYTES_TO_SKIP (3)
#define BYPASS_CARD_AUTH_EMM_PAYLOAD_LENGTH (4)

typedef struct _video_window_type
 {
    USHORT x;
    USHORT y;
    USHORT width;
    USHORT height;

 }VIDEO_WINDOW_TYPE;

typedef struct _mute_state
 {
    BOOLEAN previous_mute_state;
    BOOLEAN reset_on_itv_ext;

}MUTE_STATE;

typedef struct _APP_MENU_BLOCK_PAYLOAD_CONFIG
{
    UBYTE _inuse_and_checksum;
    UBYTE block_state;  /*1 = blocked, 0 = unblocked */
    ULONG unblock_expiry_time; /* Unix time */
    UBYTE block_menu_item_count;
    ULONG block_menu_item_id [SAFE_ARRAY_SIZE(EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT)];
} APP_MENU_BLOCK_PAYLOAD_CONFIG;

#define IS_KEY_IR_PRIVATE(key)  ((key >= HDI_EV_IR_KEY_PRIVATE_000) && (key <= HDI_EV_IR_KEY_PRIVATE_255))

/*!< \brief number of ticks per second */
#define TICKS_PER_SECOND        (100)

static SystemUINativeMuteCallback f_notifyMuteSystemUIHandler = NULL;
static TIMEUTIL_TIMER f_timer = {0, NULL, NULL};
static MUTE_STATE f_mute_state;
static DISPLAY_RESOLUTION f_current_HD_resolution = -1;
static VIDEO_WINDOW_TYPE f_output_window;
static BOOLEAN f_output_window_enabled = FALSE;
static BOOLEAN f_input_window_enabled = FALSE;
/*If unchecked Exception , Engine need to stop PVR fuctionality
then need to rebbot the box . This variable is added to prevent
from recursive unchecked exception*/
static BOOLEAN f_unhandled_exception = FALSE;
static SHORT f_current_audio_mute_status = -1;
static UBYTE f_app_menu_block_state = PERMANENT_UNBLOCK;
#ifdef FEATURE_AMS
static BOOLEAN ams_hdmi_status_connected = FALSE;
/*To avoid multiple AMS logging during STB boot*/
static BOOLEAN ams_hdmi_log_on_bootup = TRUE;
#endif

#ifdef FEATURE_STEREOSCOPIC_3D_SUPPORT
/* Holds the current rendering mode */
static OUTPUT_RENDERING_MODE f_output_rendering_mode = OUTPUT_RENDERING_MODE_NORMAL_2D_TV;
static USHORT GetStream3DimensionStructure(void);
#endif /* FEATURE_STEREOSCOPIC_3D_SUPPORT */

/* Infrastructure callback function declaration for native layer */
static ItvLoadStartHandler NotifyITVLoadStatusHandler;
static StandbyNotifyHandler NotifyStandbyHandler;
static MultiKeyPressHandler NotifyMultiKeyPressedHandler;
static EnhancedStandbyHandler NotifyEnhancedStandbyHandler;

/* callback to notify Dynamic commercial icon info update */
static CommercialIconInfoHandler NotifyCommercialIconHandler = NULL;

#ifdef FEATURE_XTV_TWO_STEP_INIT
/* Callback function to notify System states */
static StateChangeHandler NotifyStateChangeHandler ;
static StateChangeHandler NotifyTMSStateChangeHandler ;
#endif

#ifdef FEATURE_HDSUPPORT
static HDMIEventHandler NotifyHDMIEvent;

static TMSHdcpStatusHandler TMSHdcphandler = NULL;

static STATUS HDMI_EventHandler(_in_ ULONG event, _in_ void *payload, _in_ BOOLEAN post_to_epg);
static STATUS SendHDMIEventToEPG(ULONG listener_type, ULONG event);
static void HDMIHDCP_TrigerLastStatus(ULONG  listener_type);

/* ULive01491100:-Now Engine will store last event recieved for each listener type
* It is index based event status handling i.e
* Index 0 = LISTENR_TYPE_HDMI
* Index 1 = LISTENR_TYPE_HDCP
* Index 2 = LISTENR_TYPE_OUTPUT_RESOLUTION
* We will cache the last event recieved for each listener type.
* eg.   f_HdmiEventStauts[Index 0] = HDMI_DVI_HOTPLUG_CONNECTED or HDMI_DVI_HOTPLUG_DISCONNECTED
*/
static ULONG f_HdmiEventStauts[MAX_LISTENERS] = {0,0xFF,0};

#if (defined ENABLE_VWS_SUPPORT && defined ENABLE_REF_API_SUPPORT)
static STATUS SendHdcpNotificationToApplication(HDCP_STATUS hdcp_status);
#endif /* ENABLE_VWS_SUPPORT && ENABLE_REF_API_SUPPORT */

#endif /* FEATURE_HDSUPPORT */

static DeviceStatusHandler NotifyDeviceStatusHandler;
#ifdef FEATURE_RCU_LOW_BATTERY
static RCUBatteryStatusHandler NotifyBatteryStatusHandler ;
#endif

/* To notify SE status through TMS to applications */
static SubscriptionExpirationHandler NotifyTMSSubscriptionExpirationHandler = NULL;

/* To notify Battery status through TMS to applications */
static RCUBatteryStatusHandler NotifyTMSBatteryStatusHandler;

#ifdef FEATURE_RCU_LOW_BATTERY
static STATUS RestartLowRCUKeyTimeout(ULONG delay);
static STATUS LowRCUKeyTimeoutProc(TIMEUTIL_TIMER *Timer);
#endif /* FEATURE_RCU_LOW_BATTERY */

static STATUS StartHDDFailureNotificationTimer(UBYTE time_duration);
static void StopHDDFailureNotificationTimer(void);
static STATUS HDDFailureTimeoutProc (TIMEUTIL_TIMER *Timer);

#ifdef FEATURE_CALLER_ID_SUPPORT
static CallerIDDetailsNotificationHandler NotifyCallerIDHandler ;

static ModemLineStatusNotificationHandler NotifyModemStatusChangeHandler ;

static void convertPackNumberToAscii(UBYTE *data,UBYTE *ascii_string, UBYTE length);

static SYSTEM_CALLER_ID_DETAILS f_caller_id_details;

static SYSTEM_MODEM_LINE_STATUS_CHANGE f_modem_line_status_info;
#endif /* FEATURE_CALLER_ID_SUPPORT */

static SoftwareDownloadHandler NotifySoftwareDownloadHandler;

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
static TeletextNotificationHandler NotifyTeletextStatusHandler;
#endif /* FEATURE_TELETEXT_MAGAZINE_DECODER */

/*To notify time update*/
static TimeUpdateHandler NotifyTimeUpdateHandler;

#ifdef FEATURE_RCU_LOW_BATTERY
static BOOLEAN f_is_low_battery = FALSE;
static RCU_BATTERY_STATE    f_RCU_low_battery_status   = RCU_BATTERY_STATE_FULL;
static TIMEUTIL_TIMER   f_low_RCU_key_timer= {0,NULL,NULL};
static STATUS ResetLowBatteryStatus(RCU_BATTERY_STATE battery_status);
static BOOLEAN isBluetoothLowBattery(void);
#endif /* FEATURE_RCU_LOW_BATTERY */

static SERVICE_REF f_itv_serv_ref = {0};
static USHORT f_itv_event_id = 0;
static BOOLEAN f_trigger_pending = FALSE;
static TIMEUTIL_TIMER f_HDD_failure_timer = {0,NULL,NULL};
static BOOLEAN f_reset_emm_received_flag = FALSE;
static BOOLEAN f_is_subtitle_disply_enabled = FALSE;
static NotifyJava_LaunchConfirmationClbk f_launch_confirmation_handler = NULL;
static AppMenuConfigStateHandler NotifyAppMenuConfigState = NULL;
static BOOLEAN f_is_launch_allowed = FALSE;
static ULONG f_lnb_overcurrent_state = 0xFF;
static BOOLEAN f_IsMediaDevInSharedMode = FALSE;
static ULONG f_card_auth_bypass_emm_expiration_date = 0;
static BOOLEAN f_software_download_notified = FALSE;

/* Native Application is active and focused */
static BOOLEAN f_native_app_is_active = FALSE;

#ifdef ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT
/* Timer used for SAC connection */
static ULONG f_ca_sac_trigger_timer_id = INVALID_TIMER_ID;
#endif /* ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

static SystemSettingsChangeTMSCallback f_notifyTMSSystemSettingsChange = NULL;
static HouseholdIDChangeTMSCallback f_notifyTMSHouseholdIdChange = NULL;

#ifdef FEATURE_CMAF_2_0
static ULONG f_gfx_key_client_handle = 0;
static SYSTEM_KEY_HANDLER_LIST f_system_key_action_handler[] = {
                                    {SYSTEM_ACTION_UNKNOWN,         NULL},
                                    {SYSTEM_ACTION_REBOOT,          SYSTEM_HandleSystemKeyActionReboot},
                                    {SYSTEM_ACTION_FACTORY_RESET,   ENGAPISystemProcessFactoryReset}
                               };
static SYSTEM_KEY_ACTION_INFO f_current_key_action_info = {0};
#endif /* FEATURE_CMAF_2_0 */

#ifdef FEATURE_THERMAL_SHUTDOWN

typedef struct _THERMAL_STATE_TIMER_INFO
{
    /* holds the current thermal state*/
    TEMP_WARNING_STATES thermal_state;

    /* holds the delay before reseting the STB in second */
    ULONG stb_reset_delay;

    /* timer for introducing the delay before reset */
    TIMEUTIL_TIMER thermal_shutdown_timer;
}THERMAL_STATE_TIMER_INFO;

static THERMAL_STATE_TIMER_INFO f_thermal_state_timer_info = {TEMP_WARNING_OFF,
                                                     0,
                                                     {0}};

static STATUS ThermalShutdownTimer(ULONG time_duration);
static STATUS ThermalShutdown_Timer_Callback(TIMEUTIL_TIMER *timer);
static void ResetSTBOnThermalShutdown(void);
#endif /* FEATURE_THERMAL_SHUTDOWN */

#ifdef FEATURE_XTV_TWO_STEP_INIT
/* It holds the current engine state (LIVE /PVR)*/
static ENGINE_SYSTEM_STATE f_engine_system_state = ENGINE_SYSTEM_STATE_NONE;

/*function to process engine for Live state*/
static XSTATUS
    ProcessEngineForLiveState(void);

/*function to process engine for PVR state*/
static XSTATUS
     ProcessEngineForPVRState(void);

/*function to set the engine state(LIVE / PVR)*/
 static void
    SetEngineState(_in_ ENGINE_SYSTEM_STATE state);

static void InitializeTwoStepBootup(void);

#endif

static STATUS ValidateFrontEndConfiguration( _in_ FRONTEND_CONFIGURATION *frontend_config,
                                                    _out_ FRONTEND_CONFIG_STATUS *error_status ) ;

static STATUS SetFrontEndConfiguration( _in_ FRONTEND_CONFIGURATION *frontend_config,
                                                    _out_ FRONTEND_CONFIG_STATUS *error_status ) ;

static void MapNvramToEPGFrontEndConfig( _out_ FRONTEND_CONFIGURATION *epg_config,
                                            _in_ NVRAM_FRONTEND_CONFIGURATION *nv_frontend_config) ;

static void GetLiveTunerReservedFrontEndConfig(_out_ FRONTEND_CONFIGURATION *epg_config);

static void MapEPGToNvramFrontEndConfig( _in_ FRONTEND_CONFIGURATION *epg_config,
                                            _out_ NVRAM_FRONTEND_CONFIGURATION *nv_frontend_config) ;

static STATUS GetClientFrontEndConfig(_in_ FRONTEND_TYPE frontend_type,
                                                        _out_ FRONTEND_CONFIGURATION *frontend_config) ;

static void InitializeFrontEndConfiguration( void ) ;

static void SetPVRModeBasedTunerInfo(ENGINE_DISK_PVRMODE system_state);

static STATUS GetFrontEndConfig(_in_out_ FRONTEND_CONFIGURATION *frontend_config) ;

static STATUS StandbyHandler(_in_ ULONG event, _in_ void* payload);

static ENGINE_HDD_STATE GetAppHDDPowerState (ULONG current_status);


static STATUS CalculateActualVideoOutputWindow(_in_ VIDEO_OUTPUT_TYPE  type,_in_ VIDEO_WINDOW_TYPE win,
                        _out_ VIDEO_WINDOW_TYPE * actual_win);

static void ClearNvramOnLongKeyPress (_in_ SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO *info);

static STATUS ResetEPGEngineNvramArea (void);

extern Data2IRDHandler NotifyData2IRDHandler;
extern STATUS GetCPUandHDDTemperature(ULONG *p_cpu_temp, ULONG *p_hdd_temp);
extern STATUS APPSTATE_GetBufferedKeyList(ULONG** key_list, USHORT* size);
extern void APPSTATE_ClearITVExitKeyBuffer(void);
extern STATUS APPSTATE_GetITVKeyBufferSize(USHORT* size);
extern void ENGAPISYSTEMClearITVExitKeyBuffer(void);
extern STATUS ENGAPISYSTEMGetITVExitKeyBufferSize(USHORT* size);

static STATUS SetNumberOfTuners( _in_ FRONTEND_TYPE frontend_type, _in_ UBYTE num_active_tuners ) ;

static void InitAppMenuBlockState(void);

static STATUS HandleUpdatedAppMenuBlockConfig(_in_ APP_MENU_BLOCK_PAYLOAD_CONFIG *payload_block_config,
    _in_out_ NVRAM_APP_MENU_BLOCK_CONFIG *nv_block_config);

static STATUS HandleMenuAccessControlBlockEMM(_in_ APP_MENU_BLOCK_PAYLOAD_CONFIG *payload_block_config,
    _in_out_ NVRAM_APP_MENU_BLOCK_CONFIG *nv_block_config);

static STATUS HandleMenuAccessControlUnblockEMM(_in_ APP_MENU_BLOCK_PAYLOAD_CONFIG *payload_block_config,
   _in_ ULONG *current_utc,  _in_out_ NVRAM_APP_MENU_BLOCK_CONFIG *nv_block_config);

static void ProcessMenuAccessControlEMM(_in_ UBYTE *payload,
    _out_ APP_MENU_BLOCK_PAYLOAD_CONFIG *block_config);

static void SetUnblockExpiryTimer(_in_ ULONG timeout);

static void ClearUnblockExpiryTimer(void);

static STATUS TimerProc(_in_ TIMEUTIL_TIMER *threshold_timer);

static void ControlLiveStreamingBasedOnTunerNumbers(_in_ UBYTE num_of_tuners);

static STATUS ParseHandleByPassAuthCheckForOttAppLaunchEMMPayload(_in_ UBYTE *payload);

#if (defined FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO)
static STATUS TranscodingCallback(_in_ ULONG event, _in_ void *payload);
#endif /* FEATURE_CONTENT_STREAMING || FEATURE_SYNC_AND_GO */

#ifdef FEATURE_WEBKIT_BROWSER
static STATUS deleteWebkitPersistedData(void);
#endif

#ifdef FEATURE_NETFLIX_APP
static STATUS deleteNetflixPersistedData(void);
#endif

#ifdef FEATURE_UPNP_MEDIASERVER
static STATUS getDiskPVRModeStatus(_in_ XINIT_STATE state,
    _in_out_ ENGINE_DISK_PVRMODE *pvr_mode);
static void MapEnginePVRModeToUMSPVRMode(_in_ ENGINE_DISK_PVRMODE pvr_mode,
    _out_ UMS_PVR_MODE *ums_pvr_mode);
#endif /*FEATURE_UPNP_MEDIASERVER*/

#ifdef ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT
static STATUS TriggerSACConnectionTimer (void);
static STATUS SACConnectionTimeoutProc (TAG user_data);
#endif /* ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#ifdef FEATURE_AMS
static void LogAMSHDMIConnectionStatus(_in_ AMS_ACTION_ID ams_action_ID, _in_ BOOLEAN hdmi_connection_status);
#endif
static void SetSrandSeed(void);

#ifdef FEATURE_CMAF_2_0
static void RegisterGfxKeyEvents(void);

static STATUS GfxKeyEventCallback(GfxKeyEventInfo *event_info);

static BOOLEAN IsFactoryResetViaSystemKeyActionDefined(void);

static STATUS SearchInSystemKeyActionConfigList(_in_ ULONG                     key_event,
                                                _out_ SYSTEM_KEY_ACTION_CONFIG *key_action);

static STATUS ProcessSystemKeyAction(_in_ PL_KEY_HCI  *pl_key);
#endif /* FEATURE_CMAF_2_0 */

/*********************External Functions exposed*****************************/
/*******************************************************************************
 *
 *  Function Name : ENGAPISystemSetInteractiveBookinginfo
 *  Description   : Get the event related details and set those in static values
 *
 *  Parameters    : SERVICE_REF* size - Service ref from iApp
 *              USHORT event_id - event which has to be booked
 *  Changes       :
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/


STATUS ENGAPISystemSetInteractiveBookinginfo(SERVICE_REF *service_ref, USHORT event_id)
{
    EPGE_ENTRY_DBG(("ENGAPISystemSetInteractiveBookinginfo"));
    f_itv_serv_ref = *service_ref;
    f_itv_event_id = event_id;
    EPGE_EXIT_DBG(("ENGAPISystemSetInteractiveBookinginfo"));

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : ENGAPISystemCreateBookingLocator
 *  Description   : Create a locator
 *
 *  Parameters    : LOCATOR* size - the selected locator from iApp
 *  Changes       :
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/

STATUS ENGAPISystemCreateBookingLocator(LOCATOR *event_loc)
{
    STATUS  ret_status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemCreateBookingLocator"));
    EPGE_DBG(("ENGAPISystemCreateBookingLocator: event loc: %p", event_loc));

    if(event_loc != NULL)
    {
        event_loc->loc_type = LOCATOR_TYPE_DVB_EVENT;
        event_loc->loc.evt_ref.event_id = f_itv_event_id;
        event_loc->loc.evt_ref.service_id = f_itv_serv_ref.service_id;
        event_loc->loc.evt_ref.original_network_id = f_itv_serv_ref.original_network_id;
        event_loc->loc.evt_ref.transport_stream_id = f_itv_serv_ref.transport_stream_id;
        ret_status = OK;
    }
    EPGE_EXIT_DBG(("ENGAPISystemCreateBookingLocator: Return Status = %u",ret_status));
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemClearLocator
 *  Description   : Clear the cache of the iApp selected event
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : STATUS: OK after clear the details.
 *
 ******************************************************************************/

STATUS ENGAPISystemClearLocator()
{
    EPGE_ENTRY_DBG(("ENGAPISystemClearLocator"));
    f_itv_event_id = 0;
    memset(&f_itv_serv_ref,0,sizeof(SERVICE_REF ));
    EPGE_EXIT_DBG(("ENGAPISystemClearLocator"));
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : ENGAPISystemGetInteractiveBookingLocator
 *  Description   : Get the event related details, which was selected in iApp
 *
 *  Parameters    : LOCATOR* size - the selected locator from iApp
 *  Changes       :
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/
STATUS ENGAPISystemGetInteractiveBookingLocator(LOCATOR *event_loc)
{
    STATUS ret_status = ERROR;
    LOCATOR ev_loc = {0};
    BOOLEAN is_equal = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISystemGetInteractiveBookingLocator"));
    EPGE_DBG(("ENGAPISystemGetInteractiveBookingLocator: loc: %p", event_loc));

    ret_status = ENGAPISystemCreateBookingLocator(event_loc);
    EPGE_DBG(("ENGAPISystemCreateBookingLocator() returned: status: %u", ret_status));

    if(ret_status == OK)
    {
        ENGAPIAppBaseEqualLocator(event_loc,&ev_loc,&is_equal);
        if(is_equal == TRUE)
        {
            ret_status = ERROR;
        }
    }

    EPGE_DBG(("ENGAPISystemGetInteractiveBookingLocator: Return status: %u", ret_status));
    EPGE_EXIT_DBG(("ENGAPISystemGetInteractiveBookingLocator"));

    return ret_status;
}

STATUS ENGAPISystemSetSTBOperatingMode(OPERATING_MODES operating_mode)
{
    STATUS ret_status = ERROR;
    PL_PARENTAL_EVENT   parental_payload = {PARENTAL_EVENT_NONE,{0}};
    PL_BLOCKED_EVENT    blocked_event_payload = {{0},{0}};
    OPERATING_MODES     current_mode = NORMAL_MODE;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT used_no_contexts = 0;
    USHORT list_index =  0;

    EPGE_ENTRY_DBG(("ENGAPISystemSetSTBOperatingMode"));

    if ((OK == ENGAPISystemGetSTBOpertingMode(&current_mode)) && (current_mode != operating_mode))
    {
        if(operating_mode == STANDBY_MODE ||
           operating_mode == SHUTDOWN_MODE)
        {
            /*
            Post an event for the parental module to notify it that we are coming out of stand by
            */
            parental_payload.event = PARENTAL_EVENT_FROM_STANDBY;
            VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);

            ret_status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);

            if (OK == ret_status)
            {
                for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
                {
                    blocked_event_payload.private_data = (TAG)(ULONG)context_id_list[list_index];
                    blocked_event_payload.before_tune = TRUE;
                    /* send event to blocked channel module as well */
                    BLOCKED_Handler(BLOCKED_EVENT_FROM_STANDBY, &blocked_event_payload); /* No Payload   */
                }
            }
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
            SWITCHBACK_HandleSystemEvent();
#endif
#ifdef FEATURE_TIME_BASED_BLOCK
            if (operating_mode == STANDBY_MODE)
            {
                TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_STANDBY_EXIT);
            }
#endif

#ifdef FEATURE_BLUETOOTH
            ENGAPIBluetoothHandleSTBOperatingMode(operating_mode);
#endif
        }

#ifdef FEATURE_BLUETOOTH
        EPGE_DBG(("ENGAPISystemSetSTBOperatingMode:operating_mode[%d]",operating_mode));
        BLUETOOTH_CheckRCUOtaRequired((UBYTE)operating_mode);
#endif
        ret_status = PMM_SetSTBOperatingMode(operating_mode);
        SYSTEM_NotifySTBOperatingModeToOtherModules(operating_mode);

#ifdef FEATURE_RCU_LOW_BATTERY
        if (f_RCU_low_battery_status == RCU_BATTERY_STATE_LOW_SNOOZED && CLIENT_IsRcuLowBatteryNotificationNeededOnStandbyOut())
        {
            // We will reset the timer when in Standby. Once out of Standby, since f_RCU_low_battery_status is set to RCU_BATTERY_STATE_LOW, we will notify to UI, and again RCU_BATTERY_STATE_LOW_SNOOZED state will be set in the notify callback.
            if (operating_mode == STANDBY_MODE)
            {
                TIMEUTIL_ClearTimer(&f_low_RCU_key_timer);
            }
            else if (operating_mode == NORMAL_MODE)
            {
                f_RCU_low_battery_status = RCU_BATTERY_STATE_LOW;
                ResetLowBatteryStatus(f_RCU_low_battery_status);
                if (NotifyBatteryStatusHandler)
                {
                    EPGE_DBG(("ENGAPISystemSetSTBOperatingMode: notifying the battery low status to EPG"));
                    NotifyBatteryStatusHandler(TRUE);
                }
                else
                {
                    EPGE_DBG(("ENGAPISystemSetSTBOperatingMode: no callback registered"));
                }

            }
        }
#endif
    }
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
    else if((OK == ENGAPISystemGetSTBOpertingMode(&current_mode)) && (current_mode == operating_mode)
            && (current_mode == STANDBY_MODE) && (cpu_thermal_shutdown_standby_flag == TRUE))
    {
        /* If the CPU temperature goes beyond high threshold while STB in Active Stand by state
        transit back to Normal mode so that existing passive standby and active stand by procedure
        and timers needs to be cleaned up. Initiate the standby procedure again to move to stand by
        with active to passive stand by timer to zero */

        if(operating_mode == STANDBY_MODE ||
           operating_mode == SHUTDOWN_MODE)
        {
            /*
            Post an event for the parental module to notify it that we are coming out of stand by
            */
            parental_payload.event = PARENTAL_EVENT_FROM_STANDBY;
            VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);

            ret_status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);

            if (OK == ret_status)
            {
                for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
                {
                    blocked_event_payload.private_data = (TAG)(ULONG)context_id_list[list_index];
                    blocked_event_payload.before_tune = TRUE;
                    /* send event to blocked channel module as well */
                    BLOCKED_Handler(BLOCKED_EVENT_FROM_STANDBY, &blocked_event_payload); /* No Payload   */
                }
            }
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
            SWITCHBACK_HandleSystemEvent();
#endif
#ifdef FEATURE_TIME_BASED_BLOCK
            if (operating_mode == STANDBY_MODE)
            {
                TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_STANDBY_EXIT);
            }
#endif
        }

        ret_status = PMM_SetSTBOperatingMode(NORMAL_MODE);
        ret_status = PMM_SetSTBOperatingMode(operating_mode);
        SYSTEM_NotifySTBOperatingModeToOtherModules(operating_mode);
    }
#endif
    else
    {
        EPGE_DBG(("ENGAPISystemSetSTBOperatingMode:operating mode set is same as the current mode, current_mode [%d]",current_mode));
        ret_status = OK;
    }

    EPGE_DBG(("ENGAPISystemSetSTBOperatingMode:operating_mode[%d]",operating_mode));
    EPGE_EXIT_DBG(("ENGAPISystemSetSTBOperatingMode: Return Status = %u",ret_status));

    return ret_status;
}

void ENGAPISystemSetWaitingRoomIsDisplayedToUser(BOOLEAN is_displayed_to_user)
{
#ifdef FEATURE_ANALYTICS_LOGGER
    SetWaitingRoomIsDisplayedToUser(is_displayed_to_user);
#endif /* FEATURE_ANALYTICS_LOGGER */
    return;
}

STATUS
    ENGAPISystemGetSTBOpertingMode(OPERATING_MODES *stbMode)
    {

        STATUS status   =   ERROR;
        EPGE_ENTRY_DBG(("ENGAPISystemGetSTBOpertingMode"));
        EPGE_DBG(("ENGAPISystemGetSTBOpertingMode: input: %p", stbMode));

        status = APIGetSTBOperatingMode(stbMode);

        EPGE_DBG(("ENGAPISystemGetSTBOpertingMode: Return status: %u", status));
        EPGE_EXIT_DBG(("ENGAPISystemGetSTBOpertingMode"));

        return status;
    }

void ENGAPISystemExitItvApp(void)
{
    ULONG payload = 0;
    STATUS status   =   ERROR;

    EPGE_DBG(("ENGAPISystemExitItvApp sending event to EXIT ITV APP"));

    status = APISendSelfEvent(AP_EV_MISC_EXIT_ITV_APP,(void *)&payload, sizeof(payload));

    EPGE_DBG(("ENGAPISystemExitItvApp: Return status: %u", status));
}

#ifdef FEATURE_PASSIVE_STANDBY

STATUS ENGAPISystemGetSTBStartupCause(_out_ WAKEUP_CAUSES *cause)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetSTBStartupCause"));

    status = APIGetSTBWakeupCause(cause);

    EPGE_DBG(("ENGAPISystemGetSTBStartupCause:cause= %d status = %d", *cause, status));
    EPGE_EXIT_DBG(("ENGAPISystemGetSTBStartupCause: Return Status = %u", status));

    return status;
}
#endif

/* This will Reset the STB */
void ENGAPISystemResetSTB()
{
    APIResetSTB();
}


STATUS ENGAPISystemAPIGetVideoOutputGroups(AVAILABLE_VIDEO_OUTPUT_GROUPS * pvideo_output_groups)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemAPIGetVideoOutputGroups"));
    EPGE_DBG(("ENGAPISystemGetInteractiveBookingLocator: loc: %p", pvideo_output_groups));

    if(pvideo_output_groups != NULL)
    {
        status = APIGetVideoOutputGroups(pvideo_output_groups);
    }

    EPGE_EXIT_DBG(("ENGAPISystemAPIGetVideoOutputGroups: Return Status = %u",status));
    return  status;
}

STATUS ENGAPISystemSetAspectRatioDisplayFormat(_in_ UBYTE video_out_group_id,_in_ UBYTE aspect_ratio,
        _in_ DisplayFormatType display_format)
{
    STATUS status = ERROR;
    DISPLAY_FORMAT core_type;

    EPGE_ENTRY_DBG(("ENGAPISystemSetAspectRatioDisplayFormat"));

    EPGE_DBG(("ENGAPISystemSetAspectRatioDisplayFormat: grp id: %d , aspect ratio: %d, display format: %d", video_out_group_id
                    ,aspect_ratio,display_format));

    status = SYSTEM_MapDisplayFormatTypeToCoreType(display_format,&core_type);

    if(status == OK)
    {
        EPGE_DBG(("ENGAPISystemSetAspectRatioDisplayFormat: display format: %d , core_type: %d ",display_format,core_type));

        status =  APISetAspectRatioAndDisplayFormat(video_out_group_id,DF_TYPE_PREFERRED,
                    (TV_ASPECT_RATIOS)aspect_ratio,core_type,-1);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemSetAspectRatioDisplayFormat: Mapping Display format type to core type failed "));
    }

    EPGE_EXIT_DBG((" ENGAPISystemSetAspectRatioDisplayFormat: Return status %u ",status));

    return status;

}


STATUS ENGAPISystemSetTransientAspectRatioDisplayFormat(_in_ UBYTE video_out_group_id, _in_ UBYTE aspect_ratio,
        _in_ DisplayFormatType display_format,_in_ int setting_type)
{

    STATUS status = ERROR;
    DISPLAY_FORMAT core_type;

    EPGE_ENTRY_DBG((" ENGAPISystemSetTransientAspectRatioDisplayFormat "));

    EPGE_DBG(("ENGAPISystemSetTransientAspectRatioDisplayFormat: grp id: %d , aspect ratio: %d, display format: %d", video_out_group_id
                    ,aspect_ratio,display_format));

    status = SYSTEM_MapDisplayFormatTypeToCoreType(display_format,&core_type);

    if(status == OK)
    {
        EPGE_DBG(("ENGAPISystemSetTransientAspectRatioDisplayFormat: display format: %d , core_type: %d ",display_format,core_type));

        status =  APISetAspectRatioAndDisplayFormat(video_out_group_id,DF_TYPE_OVERRIDE,
                    (TV_ASPECT_RATIOS)aspect_ratio,core_type,setting_type);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemSetTransientAspectRatioDisplayFormat: Mapping Display format type to core type failed "));
    }


    EPGE_EXIT_DBG((" ENGAPISystemSetTransientAspectRatioDisplayFormat: Return status %u ",status));
    return status ;
}


STATUS ENGAPISystemGetCurrentAspectRatioDisplayFormat(_in_ UBYTE video_out_group_id, _out_ UBYTE *p_aspect_ratio,
        _out_ DisplayFormatType *p_display_format)
{
    STATUS status = ERROR;
    DISPLAY_FORMAT core_type;
    TV_ASPECT_RATIOS aspectRatio;

    EPGE_ENTRY_DBG((" ENGAPISystemGetCurrentAspectRatioDisplayFormat "));

    EPGE_DBG(("ENGAPISystemGetCurrentAspectRatioDisplayFormat: grp id: %d ", video_out_group_id));

    if(p_aspect_ratio != NULL || p_display_format != NULL)
    {
        status =  APIGetCurrentDisplayFormat(video_out_group_id,&aspectRatio,&core_type);

        if(status == OK)
        {
            EPGE_DBG(("ENGAPISystemGetCurrentAspectRatioDisplayFormat: aspectRatio: %d , core_type:%d", aspectRatio,core_type));

            if(p_aspect_ratio != NULL)
            {
                *p_aspect_ratio = (UBYTE)aspectRatio;
            }

            if(p_display_format != NULL)
            {
                status =    SYSTEM_MapCoreTypeToDisplayFormatType(core_type,p_display_format);
                EPGE_DBG(("ENGAPISystemGetCurrentAspectRatioDisplayFormat: display format:%d", *p_display_format));
            }
        }
    }


        EPGE_EXIT_DBG((" ENGAPISystemGetCurrentAspectRatioDisplayFormat: Return status %u ",status));
    return status ;
}

/*
    This API enables the video plane, and updates the current video plane satus with Core and Graphics
*/
STATUS ENGAPISystemEnableVideoPlane(BOOLEAN state)
    {
         STATUS status = ERROR;
    STATUS gfx_status;


        EPGE_ENTRY_DBG(("ENGAPISystemEnableVideoPlane"));
    EPGE_DBG(("ENGAPISystemEnableVideoPlane: state: %u", state));

    status = APIEnableVideoPlane(state);

    if(status == OK)
    {
         gfx_status  = APIDavinci_NotifyVideoPlaneStatus(state);

        if(gfx_status != ERR_DAVINCI_OK)
        {
            EPGE_ERROR_DBG(("ENGAPISystemEnableVideoPlane: APIDavinci_NotifyVideoPlaneStatus() failed status = %u",gfx_status));
            status = ERROR;
        }

    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemEnableVideoPlane: APIEnableVideoPlaneXt() failed status = %u",status));
    }

    EPGE_EXIT_DBG((" ENGAPISystemEnableVideoPlane: Return status %u ",status));

        return status;
    }
/*
    This API has been derived from ENGAPISystemEnableVideoPlane
    This API enables the video plane, and updates the current video plane satus with Core, but it will not notify Graphics.about video status.
    In Multiprocess, in core context, Graphics code should not be excecuted, that leads to system hang.
    A new IPC has been added to notify Graphics about Video enable status.
*/
STATUS ENGAPISystemEnableVideoPlaneWithCore(BOOLEAN state)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemEnableVideoPlaneAndUpdateCore"));
    EPGE_DBG(("ENGAPISystemEnableVideoPlaneAndUpdateCore: state: %u", state));
    status = APIEnableVideoPlane(state);
    if(status != OK)
    {
            EPGE_ERROR_DBG(("ENGAPISystemEnableVideoPlaneAndUpdateCore: APIEnableVideoPlaneXt() failed status = %u",status));
    }
    EPGE_EXIT_DBG((" ENGAPISystemEnableVideoPlaneAndUpdateCore: Return status %u ",status));
    return status;
}

STATUS ENGAPISystemGetVideoPlaneEnableStatus(BOOLEAN * pvideo_plane_enabled)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetVideoPlaneEnableStatus"));

    if(pvideo_plane_enabled != NULL)
    {
        status = APIGetVideoPlaneEnableStatus(pvideo_plane_enabled);
    }

    EPGE_EXIT_DBG((" ENGAPISystemGetVideoPlaneEnableStatus: Return status %u ",status));

    return status;
}

STATUS ENGAPISystemMoveOutputVideoWindow(USHORT x, USHORT y, USHORT w, USHORT h, USHORT steps)
    {
        STATUS status = ERROR;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    VIDEO_WINDOW_TYPE output_window,actual_output_window;
    int i=0;

        EPGE_ENTRY_DBG(("ENGAPISystemMoveOutputVideoWindow"));
        EPGE_DBG(("ENGAPISystemMoveOutputVideoWindow: x: %u, y: %u, width: %u, height: %u, steps: %u", x, y, w, h, steps));

    output_window.x =x;
    output_window.y= y;
    output_window.width= w;
    output_window.height = h;

    f_output_window = output_window;

    status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

    if(status == OK)
    {
        for(i=0;i<video_output_groups.num_video_out_groups;i++)
        {
            if(video_output_groups.video_out_group[i].video_out_group_type == HIGH_DEFINITION
                && f_current_HD_resolution == -1)
            {
                /* Output resolution not yet set, hence we cannot calculate the actual output window settings for HD*/
                continue;
            }

            status = CalculateActualVideoOutputWindow(video_output_groups.video_out_group[i].video_out_group_type,
                                                    output_window,&actual_output_window);
            if(status == OK)
            {
            status = APIMoveOutputVideoWindowXt(video_output_groups.video_out_group[i].video_out_group_id,
                                            actual_output_window.x,actual_output_window.y,
                                            actual_output_window.width,actual_output_window.height,steps);
            if(status != OK)
            {
                EPGE_ERROR_DBG(("ENGAPISystemMoveOutputVideoWindow: APIMoveOutputVideoWindowXt failed status = %u", status));
                break;
            }
        }
            else
            {
                EPGE_ERROR_DBG(("ENGAPISystemMoveOutputVideoWindow: CalculateActualVideoOutputWindow failed status = %u", status));
                break;
            }

        }

    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemMoveOutputVideoWindow: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
    }

    EPGE_EXIT_DBG((" ENGAPISystemMoveOutputVideoWindow: Return status %u ",status));

        return status;
    }

void ENGAPISystemGetIOVideoWindowsEnableStatus(BOOLEAN *input_window_enabled, BOOLEAN *output_window_enabled)
{
    *input_window_enabled = f_input_window_enabled;
    *output_window_enabled = f_output_window_enabled;
}
/*
    This API updates input and output(IO) video window parameters, and output video window params areshared to Graphics.
*/
STATUS ENGAPISystemEnableIOVideoWindows(BOOLEAN haveInputWindow, BOOLEAN haveOutputWindow)
    {
       STATUS status = ERROR;
    STATUS gfx_status;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    int i=0;

        EPGE_ENTRY_DBG(("ENGAPISystemEnableIOVideoWindows"));
    EPGE_DBG(("ENGAPISystemEnableIOVideoWindows: haveInputWindow: %u, haveOutputWindow: %u",
        haveInputWindow, haveOutputWindow));


    f_output_window_enabled = haveOutputWindow;
    f_input_window_enabled = haveInputWindow;

    status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

    if(status == OK)
    {
            if(haveOutputWindow)
            {
                gfx_status =APIDavinci_NotifyOutputVideoWindowParams(f_output_window.x,f_output_window.y,
                                                                f_output_window.width,f_output_window.height);
            }
            else
            {
                gfx_status = APIDavinci_NotifyOutputVideoWindowParams(0,0,0,0);  /* width = 0, height=0 indicates full screen  */
            }

            if(gfx_status == ERR_DAVINCI_OK)
            {

            for(i=0;i<video_output_groups.num_video_out_groups;i++)
            {
                if(video_output_groups.video_out_group[i].video_out_group_type == HIGH_DEFINITION
                    && f_current_HD_resolution == -1)
                {
                    /* Output resolution not yet set, hence do not enable output window for HD*/
                        status = APIEnableIOVideoWindowsXt(video_output_groups.video_out_group[i].video_out_group_id,
                                                         haveInputWindow, FALSE);
                }
                else
                {
                    status = APIEnableIOVideoWindowsXt(video_output_groups.video_out_group[i].video_out_group_id,
                                                     haveInputWindow, haveOutputWindow);

                }

                if(status != OK)
                {
                    EPGE_ERROR_DBG(("ENGAPISystemEnableIOVideoWindows: APIEnableIOVideoWindowsXt failed status = %u", status));
                    break;
                }
            }
        }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("ENGAPISystemEnableIOVideoWindows: APIDavinci_NotifyOutputVideoWindowStatus failed status = %u", gfx_status));

            }


    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemEnableIOVideoWindows: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
    }


        EPGE_EXIT_DBG(("ENGAPISystemEnableIOVideoWindows: Return Status = %u",status));
        return status;
    }
/*
    This API has been derived from ENGAPISystemEnableIOVideoWindows, .
    ENGAPISystemEnableIOVideoWindows has been divided into 2 part, 1. Core Job, 2. Graphics Job
    The following API does Core Job.
    This API changes/updates input and output(IO) video plane, and updates the current IO video plane satus with Core, but it will not notify Graphics.about video parameters.
    In Multiprocess, in core context, Graphics code should not be excecuted, that leads to system hang.
    A new IPC has been added to notify Graphics about Video enable status.
*/
STATUS ENGAPISystemEnableIOVideoWindowsWithCore(BOOLEAN haveInputWindow, BOOLEAN haveOutputWindow)
{
    STATUS status = ERROR;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    USHORT i=0;

    EPGE_ENTRY_DBG(("ENGAPISystemEnableIOVideoWindowsWithEngine"));
    EPGE_DBG(("ENGAPISystemEnableIOVideoWindowsWithEngine: haveInputWindow: %u, haveOutputWindow: %u",
    haveInputWindow, haveOutputWindow));

    f_output_window_enabled = haveOutputWindow;
    f_input_window_enabled = haveInputWindow;

    status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);
    if(status == OK)
    {
        for(i=0;i<video_output_groups.num_video_out_groups;i++)
        {
            if(video_output_groups.video_out_group[i].video_out_group_type == HIGH_DEFINITION
            && f_current_HD_resolution == -1)
            {
                /* Output resolution not yet set, hence do not enable output window for HD*/
                status = APIEnableIOVideoWindowsXt(video_output_groups.video_out_group[i].video_out_group_id,
                haveInputWindow, FALSE);
            }
            else
            {
                status = APIEnableIOVideoWindowsXt(video_output_groups.video_out_group[i].video_out_group_id,
                haveInputWindow, haveOutputWindow);
            }
            if(status != OK)
            {
                EPGE_ERROR_DBG(("ENGAPISystemEnableIOVideoWindowsWithEngine: APIEnableIOVideoWindowsXt failed status = %u", status));
                break;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemEnableIOVideoWindowsWithEngine: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
    }
    EPGE_EXIT_DBG(("ENGAPISystemEnableIOVideoWindowsWithEngine: Return Status = %u",status));
    return status;
}

STATUS ENGAPISystemSetInputVideoWindow( USHORT x, USHORT y, USHORT w, USHORT h )
    {
        STATUS status = ERROR;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    int i=0;

        EPGE_ENTRY_DBG(("ENGAPISystemSetInputVideoWindow"));
        EPGE_DBG(("ENGAPISystemSetInputVideoWindow: x: %u, y: %u, width: %u, height: %u", x, y, w, h));

    status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

    if(status == OK)
    {
        for(i=0;i<video_output_groups.num_video_out_groups;i++)
        {
            status = APISetInputVideoWindowXt(video_output_groups.video_out_group[i].video_out_group_id,
                                            x,y,w,h);
            if(status != OK)
            {
                EPGE_ERROR_DBG(("ENGAPISystemSetInputVideoWindow: APISetInputVideoWindowXt failed status = %u", status));
                break;
            }
        }

    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemSetInputVideoWindow: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
    }


        EPGE_EXIT_DBG(("ENGAPISystemSetInputVideoWindow: Return Status = %u",status));
        return status;
    }

STATUS ENGAPISystemSetOutputVideoWindow(USHORT x, USHORT y, USHORT w, USHORT h)
    {
        STATUS status = ERROR;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    VIDEO_WINDOW_TYPE output_window,actual_output_window;
    int i=0;

        EPGE_ENTRY_DBG(("ENGAPISystemSetOutputVideoWindow"));
        EPGE_DBG(("ENGAPISystemSetOutputVideoWindow: x: %u, y: %u, width: %u, height: %u", x, y, w, h));

    output_window.x =x;
    output_window.y= y;
    output_window.width = w;
    output_window.height = h;

    f_output_window = output_window;

    status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

    if(status == OK)
    {
        for(i=0;i<video_output_groups.num_video_out_groups;i++)
        {
            if(video_output_groups.video_out_group[i].video_out_group_type == HIGH_DEFINITION
                && f_current_HD_resolution == -1)
            {
                /* Output resolution not yet set, hence we cannot calculate the actual output window settings for HD*/
                continue;
            }

            status = CalculateActualVideoOutputWindow(video_output_groups.video_out_group[i].video_out_group_type,
                                                    output_window,&actual_output_window);
            if(status == OK)
            {
                status = APISetOutputVideoWindowXt(video_output_groups.video_out_group[i].video_out_group_id,
                                            actual_output_window.x,actual_output_window.y,
                                            actual_output_window.width,actual_output_window.height);
                if(status != OK)
                {
                    EPGE_ERROR_DBG(("ENGAPISystemSetOutputVideoWindow: APISetOutputVideoWindowXt failed status = %u", status));
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPISystemSetOutputVideoWindow: CalculateActualVideoOutputWindow failed status = %u", status));
                break;
            }
        }

    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemSetOutputVideoWindow: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
    }

        EPGE_EXIT_DBG(("ENGAPISystemSetOutputVideoWindow: Return Status = %u",status));
        return status;
    }


STATUS
    ENGAPISystemSendSelfEvent(ULONG event, void *pay_load, USHORT payload_size)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPISystemSendSelfEvent"));
        EPGE_DBG(("ENGAPISystemSendSelfEvent: event: %u, pay_load: %p, payload_size: %u",
                                                event, pay_load, payload_size));

        status = APISendSelfEvent(event, pay_load, payload_size);

        EPGE_DBG(("ENGAPISystemSendSelfEvent: Return Status = %u",status));
        EPGE_EXIT_DBG(("ENGAPISystemSendSelfEvent"));

        return status;
    }

BOOLEAN
    ENGAPISystemIsITVUrlTriggerPending()
    {
        BOOLEAN trigger_pending = FALSE;

        EPGE_ENTRY_DBG(("ENGAPISystemIsITVUrlTriggerPending"));

        if (f_trigger_pending == TRUE)
        {
            trigger_pending = APPSTATE_IsURLPendingForCurrentService();
            SYSTEM_ResetITVUrlTiggerPendingFlag();
        }

        EPGE_DBG(("ENGAPISystemIsITVUrlTriggerPending Istrigger_pending = %d\n",trigger_pending));
        EPGE_EXIT_DBG(("ENGAPISystemIsITVUrlTriggerPending"));

        return trigger_pending;
    }

void SYSTEM_SetITVUrlTiggerPendingFlag(void)
{
    f_trigger_pending = TRUE;
}

void SYSTEM_ResetITVUrlTiggerPendingFlag(void)
{
    f_trigger_pending = FALSE;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemIsResetEMMReceived
 *  Description   : Checks if reset EMM was recieved and if reset request is pending
 *
 *  Returns       : TRUE if reset request is pending, otherwise returns FALSE.
 *
 ******************************************************************************/
BOOLEAN
    ENGAPISystemIsResetEMMReceived()
    {
    BOOLEAN emm_recieved = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISystemIsResetEMMReceived"));

    emm_recieved = f_reset_emm_received_flag;
    f_reset_emm_received_flag = FALSE;

    EPGE_DBG(("ENGAPISystemIsResetEMMReceived emm_recieved = %d\n",emm_recieved));
    EPGE_EXIT_DBG(("ENGAPISystemIsResetEMMReceived"));

    return emm_recieved;
    }

void
    ENGAPISystemRegisterItvLoadStartHandler(ItvLoadStartHandler handler)
    {
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterItvLoadStartHandler"));
    EPGE_DBG(("ENGAPISystemRegisterItvLoadStartHandler: handler = %p", handler));

    NotifyITVLoadStatusHandler = handler;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterItvLoadStartHandler"));
    }

void
    ENGAPISystemRegisterStandbyHandler(StandbyNotifyHandler handler)
    {
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterStandbyHandler"));
    EPGE_DBG(("ENGAPISystemRegisterStandbyHandler: handler = %p", handler));

    NotifyStandbyHandler = handler;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterStandbyHandler"));
    }

void
    ENGAPISystemRegisterEnhancedStandbyHandler(_in_ EnhancedStandbyHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPISystemRegisterEnhancedStandbyHandler"));
        NotifyEnhancedStandbyHandler = handler;
        EPGE_EXIT_DBG(("ENGAPISystemRegisterEnhancedStandbyHandler"));
    }
void
    ENGAPISystemRegisterMultiKeyHandler(_in_ MultiKeyPressHandler handler)
    {
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterMultiKeyHandler"));
    EPGE_DBG(("ENGAPISystemRegisterMultiKeyHandler: handler = %p", handler));

    NotifyMultiKeyPressedHandler = handler;
    EPGE_EXIT_DBG(("ENGAPISystemRegisterMultiKeyHandler"));
    }

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*Function to registerthe state change handler. if Application register then only notify about the state change.*/
void
    ENGAPISystemRegisterStateChangeHandler(_in_ StateChangeHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPISystemRegisterStateChangeHandler"));
        NotifyStateChangeHandler = handler;
        EPGE_EXIT_DBG(("ENGAPISystemRegisterStateChangeHandler"));
    }

void
    ENGAPISystemRegisterTMSStateChangeHandler(_in_ StateChangeHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPISystemRegisterTMSStateChangeHandler"));
        NotifyTMSStateChangeHandler = handler;
        EPGE_EXIT_DBG(("ENGAPISystemRegisterTMSStateChangeHandler"));
    }

/*Function to get current system state.its gives the XTV states, not Engine state */
void
    ENGAPISystemGetState(_out_  LONG *state)
    {
        XSTATUS              xstatus                        = XSTATUS_ERROR ;

        EPGE_ENTRY_DBG(("ENGAPISystemGetState"));
        if(state != NULL)
        {
            EPGE_DBG(("Calling XTVAPPINIT_GetXTVSystemState"));
            xstatus = XTVAPPINIT_GetXTVSystemState((XINIT_STATE*)state);
            EPGE_DBG(("XTVAPPINIT_GetXTVSystemState : returned : state [%u], status [%d]", *state, xstatus));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISystemGetState : state is NULL"));
        }
        EPGE_EXIT_DBG(("ENGAPISystemGetState"));
    }


STATUS ENGAPISystemEnableMode(_in_ BOOLEAN box_mode)
{
    XSTATUS xstatus = XSTATUS_ERROR ;

    EPGE_ENTRY_DBG(("ENGAPISystemEnableMode"));

    xstatus = XTVAPPINIT_EnableMode(XINIT_MODE_FULL_PVR, box_mode);

    EPGE_DBG(("ENGAPISystemEnableMode : returned : status [%d]", xstatus));
    EPGE_EXIT_DBG(("ENGAPISystemEnableMode"));

    return (xstatus == XSTATUS_OK) ? OK : ERROR;
}
#endif

void
    ENGAPISystemRequestSystemStatus( _in_ ULONG status_mask)
    {
        PL_SYSTEM_STATUS_NOTIFICATION  payload = {0};

        payload.notification_mask = status_mask;

        EPGE_DBG(("ENGAPISystemRequestSystemStatus:status_mask[%d] ", status_mask));

        APISendSelfEvent(AP_EV_MISC_SYSTEM_STATUS_NOTIFICATION, &payload, sizeof(PL_SYSTEM_STATUS_NOTIFICATION));

    }

#ifdef FEATURE_HDSUPPORT
void
    ENGAPISystemRegisterHDMIEventHandler(HDMIEventHandler handler)
    {
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterHDMIEventHandler"));
    EPGE_DBG(("ENGAPISystemRegisterHDMIEventHandler: handler = %p", handler));

    if(NotifyHDMIEvent == NULL || handler == NULL)
    {
        NotifyHDMIEvent = handler;
    }
    EPGE_EXIT_DBG(("ENGAPISystemRegisterHDMIEventHandler"));
    }

void ENGAPIHdtvRegisterTMSHdcpStatusHandler(_in_ TMSHdcpStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIHdtvRegisterTMSHdcpStatusHandler"));
    EPGE_DBG(("ENGAPIHdtvRegisterTMSHdcpStatusHandler:Input: Handler Address = 0x%x", handler));

    TMSHdcphandler = handler;

    EPGE_EXIT_DBG(("ENGAPIHdtvRegisterTMSHdcpStatusHandler"));
}

#endif /* EFATURE_HDSUPPORT */

/*  Sets param frontPanelIndicator as the Front Panel Indicator value */
STATUS
    ENGAPISystemSetFrontPanelIndicator(UBYTE frontPanelIndicatorType,
                                       BOOLEAN onOff)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPISystemSetFrontPanelIndicator"));
        EPGE_DBG(("ENGAPISystemSetFrontPanelIndicator: frontPanelIndicatorType = %u, onOff = %u", frontPanelIndicatorType, onOff));

        status = APISetFrontPanelIndicator(frontPanelIndicatorType, onOff);

        EPGE_DBG(("ENGAPISystemSetFrontPanelIndicator: Return status = %u", status));
        EPGE_EXIT_DBG(("ENGAPISystemSetFrontPanelIndicator"));
        return status;
    }

STATUS ENGAPISystemGetFrontEndConfiguration( _in_out_ FRONTEND_CONFIGURATION *frontend_config )
{
    STATUS status = ERROR ;

    EPGE_ENTRY_DBG((" ENGAPISystemGetFrontEndConfiguration " )) ;

    if ( NULL== frontend_config )
    {
        EPGE_ERROR_DBG(("ENGAPISystemGetFrontEndConfiguration NULL input!!"));
        return status;
    }
   EPGE_DBG((" ENGAPISystemGetFrontEndConfiguration : frontend_type = %u",frontend_config->tuner_info.frontend_type));

   status = GetFrontEndConfig( frontend_config ) ;

    EPGE_DBG((" ENGAPISystemGetFrontEndConfiguration : status = %u",status));
    EPGE_EXIT_DBG((" ENGAPISystemGetFrontEndConfiguration " )) ;

    return status;
}

STATUS ENGAPISystemSetFrontEndConfiguration( _in_ FRONTEND_CONFIGURATION *frontend_config,
                                                                _out_ FRONTEND_CONFIG_STATUS *error_status )
{
    STATUS status = ERROR ;

    NVRAM_FRONTEND_CONFIGURATION nv_config = { 0 } ;

    EPGE_ENTRY_DBG((" ENGAPISystemSetFrontEndConfiguration " )) ;

    if (( NULL == frontend_config ) || ( NULL == error_status ))
    {
        EPGE_ERROR_DBG(("ENGAPISystemSetFrontEndConfiguration NULL input!!"));
        return status;
    }

    if ( OK == SetFrontEndConfiguration( frontend_config, error_status ))
    {
        MapEPGToNvramFrontEndConfig( frontend_config, &nv_config) ;
        status = STORAGE_SetFrontEndConfiguration( &nv_config ) ;
    }

    EPGE_DBG((" ENGAPISystemSetFrontEndConfiguration :  status = %u",status));
    EPGE_EXIT_DBG((" ENGAPISystemSetFrontEndConfiguration " )) ;
    return status;
}

LNB_CONFIG_EX* ENGAPISystemGetDefaultLNBListinfo(USHORT *LnbListSize)
{
    LNB_CONFIG_EX *lnb_config = NULL;
    lnb_config = CLIENT_GetLnbListinfo(LnbListSize);
    return lnb_config;
}

STATUS ENGAPISystemGetSupportedSATCRDevices(_out_ ULONG *satcr_device_buffer)
{
    STATUS status = ERROR;

    status = CLIENT_GetSupportedSATCRDeviceIds(satcr_device_buffer);
    return status;
}

#ifdef FEATURE_RCU_LOW_BATTERY
/*************************************************************************/
/* Function:     ENGAPISystemRegisterBatteryStatusHandler                */
/*                                                                       */
/* Description:  Registers the callback methods                          */
/*                                                                       */
/* Returns:      void                                                    */
/*                                                                       */
/* Parameters:   handler function for battery status change.             */
/*                                                                       */
/*************************************************************************/
void ENGAPISystemRegisterRCUBatteryStatusHandler(RCUBatteryStatusHandler Handler)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterRCUBatteryStatusHandler"));
    EPGE_DBG(("ENGAPISystemRegisterRCUBatteryStatusHandler: Handler = %p", Handler));

    NotifyBatteryStatusHandler = Handler;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterRCUBatteryStatusHandler"));
}

/*************************************************************************/
/* Function:     ENGAPISYSTEMDebounceLowBatteryKey                       */
/*                                                                       */
/* Description:  Does the lowbattery functionality                       */
/*                                                                       */
/* Returns:      OK     on success                                       */
/*                                                                       */
/* Parameters:   UBYTE *event_payload                                    */
/*                                                                       */
/*************************************************************************/
STATUS ENGAPISystemDebounceLowBatteryKey(ULONG * event_payload)
{
    static UBYTE    key_pressed_counter     = 0;
    static UBYTE    rcu_low_battery_key_counter = 0;
    STATUS status                           = ERROR;
    ULONG event                             = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemDebounceLowBatteryKey"));
    EPGE_DBG(("ENGAPISystemDebounceLowBatteryKey: event_payload: %p ", event_payload));

    if (event_payload != NULL )
    {
        event = *event_payload;
        /* Control comes inside this function means either low battery event is
            received or battery has become low and RCU keys are received after
            that. */
        EPGE_DBG(("ENGAPISystemDebounceLowBatteryKey: event: 0x%X low_battery_key_counter: %d "
            "full_battery_key_counter:%d f_RCU_low_battery_status: %d", event,
            rcu_low_battery_key_counter, key_pressed_counter, f_RCU_low_battery_status));

        if ((EV_IR_RCU_LOW_POWER != event) && !isBluetoothLowBattery())
        {
            key_pressed_counter++;
            if (key_pressed_counter == CLIENT_GetMinRCUFullBatteryIRKeyCount())
            {
                /*batteries have been replaced or are already full. Notify Java*/
                rcu_low_battery_key_counter = 0;
                TIMEUTIL_ClearTimer(&f_low_RCU_key_timer);
                f_RCU_low_battery_status = RCU_BATTERY_STATE_FULL;
                ResetLowBatteryStatus(f_RCU_low_battery_status);
                if (NotifyBatteryStatusHandler)
                {
                    EPGE_DBG(("ENGAPISystemDebounceLowBatteryKey: notify EPG, battery full"));
                    NotifyBatteryStatusHandler(FALSE);
                }
                else
                {
                    EPGE_DBG(("ENGAPISystemDebounceLowBatteryKey: no callback registered"));
                }
            }
        }
        /* Handle low battery event */
        else
        {
            /* Low Battery Key is consecutive */
            key_pressed_counter = 0;
            rcu_low_battery_key_counter++;
            if (rcu_low_battery_key_counter == CLIENT_GetMinRCULowBatteryEventCount())
            {
                /*  Notify EPG if EPG hasnot gone for snooze mode. In case of snooze,
                    EPG willnot be notified for a default duration of 4 days. */
                if (RCU_BATTERY_STATE_LOW_SNOOZED != f_RCU_low_battery_status )
                {
                    f_RCU_low_battery_status = RCU_BATTERY_STATE_LOW;
                    ResetLowBatteryStatus(f_RCU_low_battery_status);
                    if (NotifyBatteryStatusHandler)
                    {
                        EPGE_DBG(("ENGAPISystemDebounceLowBatteryKey: notifying the battery low status to EPG"));
                        NotifyBatteryStatusHandler(TRUE);
                    }
                    else
                    {
                        EPGE_DBG(("ENGAPISystemDebounceLowBatteryKey: no callback registered"));
                    }
                }
                rcu_low_battery_key_counter = 0;
            }
        }
        status = OK;
    }

    EPGE_DBG(("ENGAPISystemDebounceLowBatteryKey: Return Status = %u",status));
    EPGE_EXIT_DBG(("ENGAPISystemDebounceLowBatteryKey"));

    return status;
}

/* Returns the current battery status */
STATUS ENGAPISystemGetLowBatteryStatus(BOOLEAN *is_low_battery)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPISystemGetLowBatteryStatus"));

    if(is_low_battery != NULL)
    {
        *is_low_battery = f_is_low_battery;
        status = OK;
    }

    EPGE_DBG(("ENGAPISystemGetLowBatteryStatus => is_low_battery = %d\n", *is_low_battery));
    EPGE_EXIT_DBG(("ENGAPISystemGetLowBatteryStatus"));
    return status;
}

static BOOLEAN isBluetoothLowBattery(void)
{
    BOOLEAN ble_rcu_low_battery = FALSE;
#ifdef FEATURE_BLUETOOTH
    STATUS status = ERROR;
    UBYTE battery_percentage = 0;
    UBYTE config_battery_value = 0;

    status = BLUETOOTH_GetRCUBatterylevelInfo(&battery_percentage);
    if (status == OK)
    {
        config_battery_value = CLIENT_GetMinRCUBatteryPercentage();
        EPGE_DBG(("isBluetoothLowBattery : battery_percentage {%d} config_battery_value: {%d}", battery_percentage,config_battery_value));
        if (battery_percentage < config_battery_value)
        {
            ble_rcu_low_battery = TRUE;
            EPGE_DBG(("Bluetooth rcu  is : LowBattery "));
        }
    }
#endif
    EPGE_DBG(("isBluetoothLowBattery ble_rcu_low_battery = %d ",ble_rcu_low_battery));
    return ble_rcu_low_battery;
}
#endif /* FEATURE_RCU_LOW_BATTERY */

/*************************************************************************/
/* Function:     ENGAPISystemSnoozeLowBatteryStatusReminder              */
/*                                                                       */
/* Description:  Defers i.e.Sets the timer to notify user after 4-days   */
/*                                                                       */
/* Returns:      OK     on succes   else ERROR                           */
/*                                                                       */
/* Parameters:   None                                                    */
/*                                                                       */
/*************************************************************************/
STATUS ENGAPISystemSnoozeLowBatteryStatusReminder(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemSnoozeLowBatteryStatusReminder "));

#ifdef FEATURE_RCU_LOW_BATTERY
    status = RestartLowRCUKeyTimeout(CLIENT_GetRCULowBatteryBannerRepeatTimeInSec());
    if(status == OK)
    {
        f_RCU_low_battery_status = RCU_BATTERY_STATE_LOW_SNOOZED;
        ResetLowBatteryStatus(f_RCU_low_battery_status);
        EPGE_DBG(("ENGAPISystemSnoozeLowBatteryStatusReminder: snoozed: %u ",
                f_RCU_low_battery_status));
    }
#endif /* FEATURE_RCU_LOW_BATTERY */

    EPGE_DBG(("ENGAPISystemSnoozeLowBatteryStatusReminder: Return status: %u ", status));
    EPGE_EXIT_DBG(("ENGAPISystemSnoozeLowBatteryStatusReminder"));

    return status;
}

/*************************************************************************/
/* Function:     ENGAPISystemGetCurrentRCUBatteryStatus                  */
/*                                                                       */
/* Description:  Gets the current status of RCU batteries                */
/*               Once the battery status change, 10 IR keys will be taken*/
/*               in before changing the status                           */
/*                                                                       */
/* Returns:      OK     on succes   else ERROR                           */
/*                                                                       */
/* Parameters:   UBYTE *current_rcu_battery_status                       */
/*                                                                       */
/*************************************************************************/
STATUS ENGAPISystemGetCurrentRCUBatteryStatus(_out_ UBYTE *current_rcu_battery_status)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetCurrentRCUBatteryStatus"));
    EPGE_DBG(("ENGAPISystemGetCurrentRCUBatteryStatus: current_rcu_battery_status = %p", current_rcu_battery_status));

    if (NULL == current_rcu_battery_status)
    {
        EPGE_ERROR_DBG(("ENGAPISystemGetCurrentRCUBatteryStatus: INVALID argument"));
        return status;
    }

#ifdef FEATURE_RCU_LOW_BATTERY
    *current_rcu_battery_status = f_RCU_low_battery_status;
#else /* FEATURE_RCU_LOW_BATTERY */
    *current_rcu_battery_status = RCU_BATTERY_STATE_FULL;
#endif /* FEATURE_RCU_LOW_BATTERY */

    status = OK;

    EPGE_DBG(("ENGAPISystemGetCurrentRCUBatteryStatus: status[%d] *current_rcu_battery_status[%d]",
            status, *current_rcu_battery_status));
    EPGE_EXIT_DBG(("ENGAPISystemGetCurrentRCUBatteryStatus"));
    return status;
}

/* Function to get the client specific data */
STATUS ENGAPISystemGetClientProfileData(_out_ CLIENT_PROFILE *client_profile)
{
    STATUS  status  = ERROR;
    NEAREST_DCA_SEARCH_INFO nearest_dca_search = {0};
    UBYTE timeleft = 0;
    UBYTE num_elements = 0;
    PROFILE_PROPERTY_INFO *property_list = NULL;
    USHORT property_index = 0;
    USHORT user_id = 0;
    SATCR_DEVICE_INFO *satcr_info = NULL;
    USHORT  num_devices = 0;
    FRONTEND_CONFIGURATION *frontend_config = NULL ;
    USHORT total_frontends = 0 ;
#ifdef FEATURE_SKIPPED_SERVICE
    USER_NVRAM_MAX_SERVICE_BOUNDARY* max_service_boundary = NULL;
#endif /* FEATURE_SKIPPED_SERVICE */

    EPGE_ENTRY_DBG(("ENGAPISystemGetClientProfileData"));

    EPGE_DBG(("ENGAPISystemGetClientProfileData: client_profile: %p", client_profile));

    if ( client_profile != NULL )
    {
        client_profile->invalid_channel_no = CLIENT_GetInvalidPseudoChannelNumber();
        client_profile->max_blocked_services = EPGE_NV_MAX_BLOCKED_SERVICES;
        client_profile->max_fav_services = EPGE_NV_MAX_FAV_SERVICES;
        client_profile->max_other_nw_stored_service = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
        client_profile->max_other_nw_scanned_service = EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED;
        client_profile->is_increase_subgenre_range = CLIENT_IncreaseSubGenreRange();
        client_profile->min_device_capacity = CLIENT_GetMinStorageDeviceCapacity();
        client_profile->max_num_user_tuners = EPGE_MAX_NUM_USER_TUNERS ;
        client_profile->is_hdd_degraded_mode_supported = CLIENT_HddDegradedModeSupported();
        client_profile->max_parental_rating = CLIENT_GetMaxParentalRatingValue();
        client_profile->white_list_update_enabled = CLIENT_IsWhiteListUpdateEnabled();
        CLIENT_GetNearestDCASearchInfo (&nearest_dca_search);
        client_profile->nearest_dca_search_enabled = nearest_dca_search.enable_nearest_search;
        client_profile->non_certified_device_allowed_for_pvr = CLIENT_IsNonCertifiedDeviceAllowedForPVR();
        client_profile->max_num_users = EPGE_NV_MAX_NUM_USERS;
        client_profile->epg_srv_list_count = EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT;
        client_profile->max_suppressed_services = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES;
        client_profile->lnb_mode = CLIENT_GetDefaultLNBMode();
        client_profile->max_num_password_retries = 0;
        CLIENT_GetDefaultPinControl(&client_profile->max_num_password_retries, &timeleft);
        client_profile->front_panel_type = CLIENT_GetFrontPanelDisplayType();
        client_profile->ter_network_preference = CLIENT_GetTerrestrialScanPreference();
        client_profile->max_wishlist_size = EPGE_NV_MAX_WISH_LIST_SIZE;
        client_profile->appstore_time_out = CLIENT_GetAppStoreActivityTimeOut();
        client_profile->max_biss_word_length = EPGE_NV_MAX_BISS_WORD_LENGTH;
        client_profile->max_user_editable_biss_entries = EPGE_NV_MAX_BISS_WORDS - EPGE_NV_BISS_START_USER_INDEX;
        client_profile->restart_latency = CLIENT_GetRestartPlayLatency();

        if (OK == CLIENT_GetFrontEndsConfiguration( &frontend_config, &total_frontends))
        {
            total_frontends = (total_frontends > MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED)?
            MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED : total_frontends;

            for ( property_index = 0; property_index < total_frontends ; property_index++ )
            {
                client_profile->frontend_types[property_index] = frontend_config[property_index].tuner_info.frontend_type ;
            }
            client_profile->num_frontend_types = total_frontends ;
        }
        /* Updating max profile services based on client settings */
        status = CLIENT_GetUserPropertyList(&num_elements,(void**)&property_list);
        if(status == OK)
        {
            status = ERROR;
            if(num_elements <= PROPERTY_ID_LAST)
            {
                for (property_index = 0; property_index < num_elements; property_index++)
                {
                    if(property_list[property_index].property_id == PROPERTY_ID_PROFILE_SERVICES)
                    {
                        status = OK;
                        break;
                    }
                }
            }
        }

        if(status == OK)
        {
            for(user_id = 0; user_id < EPGE_NV_MAX_NUM_USERS; user_id++)
            {
                client_profile->max_profile_services[user_id] = property_list[property_index].default_value[user_id];
            }
        }

        CLIENT_GetSATCRDevicesInfo(&satcr_info, &num_devices);
        client_profile->max_satcr_devices_supported = num_devices;

#ifdef FEATURE_SKIPPED_SERVICE
        /* Updating max skipped service boundary based on client settings */
        status = CLIENT_GetUserMaxServiceBoundary(&num_elements,&max_service_boundary);

        if (OK == status)
        {
            for (property_index = 0; property_index < num_elements; property_index++)
            {
                switch (max_service_boundary[property_index].user_list_source)
                {
                    case USER_LIST_SOURCE_SKIPPED:
                        for(user_id = 0; user_id < EPGE_NV_MAX_NUM_USERS; user_id++)
                        {
                            client_profile->max_skipped_services[user_id] = max_service_boundary[property_index].max_limit[user_id];
                        }
                        break;

                    default:
                        EPGE_DBG(("ENGAPISystemGetClientProfileData: Invalid user source"));
                        break;
                }

            }
        }
#endif /* FEATURE_SKIPPED_SERVICE */
        client_profile->super_lnb_enabled = CLIENT_EnableChannelStackingLNBFSupport();

        /* Status should be made OK as the presence or absence of client info
           PROPERTY_ID_PROFILE_SERVICES should not impact this API status */
        status = OK;
    }

    EPGE_DBG(("ENGAPISystemGetClientProfileData: Return Status = %u",status));
    EPGE_EXIT_DBG(("ENGAPISystemGetClientProfileData"));

return status;
}

STATUS ENGAPISystemGetStorageDeviceCapacityForPVR(_in_ USHORT bus_type,
    _in_ STORAGE_DEVICE_CAPACITY device_capacity, _in_ PVR_FUNCTIONALITY_TYPE functionality, _out_ USHORT *capacity)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetStorageDeviceCapacityForPVR"));

    EPGE_DBG(("ENGAPISystemGetStorageDeviceCapacityForPVR: bus_type = %d,"
        "device_capacity = %d, functionality = %d",bus_type,device_capacity,functionality));

    if (capacity != NULL)
    {
        status = CLIENT_GetStorageDevCapacityForPVR(bus_type, device_capacity, functionality, capacity);
        EPGE_DBG(("ENGAPISystemGetStorageDeviceCapacityForPVR:CLIENT_GetStorageDevCapacityForPVR: status = %d, capacity = %d",status, *capacity));
    }

    EPGE_EXIT_DBG(("ENGAPISystemGetStorageDeviceCapacityForPVR"));

    return status;
}


/************************************************************************/
/* Function:     ENGAPISystemGetThirdPartySWInfo                                        */
/*                                                                                                      */
/* Description:  Gets the Third Party Software Information                                  */
/*                                                                                                      */
/* Returns:      OK     on success                                                              */
/*                                                                                                      */
/* Parameters:      _in_ ULONG tps_id,                                          */
/*              _out_ THIRD_PARTY_SW_INFO *tp_sw_info                                       */
/*                                                                                                      */
/************************************************************************/
STATUS  ENGAPISystemGetThirdPartySWInfo(_in_ ULONG tps_id,_out_ THIRD_PARTY_SW_INFO *tp_sw_info)
{
        STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetThirdPartySWInfo"));
    EPGE_DBG(("ENGAPISystemGetThirdPartySWInfo : tps_id = %u, tp_sw_info = %p", tps_id, tp_sw_info));

    status = APIGetThirdPartySWInfo(tps_id, tp_sw_info);
    EPGE_DBG(("ENGAPISystemGetThirdPartySWInfo: APIGetThirdPartySWInfo : Return Status = %u",status));
    EPGE_DBG(("ENGAPISystemGetThirdPartySWInfo : APIGetThirdPartySWInfo SW Version = %ul, SW Release Date = %ul",tp_sw_info->software_version, tp_sw_info->software_release_date));

    if(status ==OK)  /* Convert software_release_date from BCD to mjd format */
    {
        status = APPBASE_ConvertBCDDatetoMJDFormat(&(tp_sw_info->software_release_date));
    }

        EPGE_DBG(("ENGAPISystemGetThirdPartySWInfo: Return Status = %u", status));
    EPGE_EXIT_DBG(("ENGAPISystemGetThirdPartySWInfo"));

    return status;
}


/************************************************************************/
/* Function:     ENGAPISystemInitiateThirdPartySWDownload                               */
/*                                                                                                      */
/* Description:  Initiates Third Party Software Download                                    */
/*                                                                                                      */
/* Returns:      OK     on success                                                              */
/*                                                                                                      */
/* Parameters:      _in_ ULONG tps_id,                                          */
/*              _in_ ULONG device_id                                                    */
/*                                                                                                      */
/************************************************************************/
STATUS ENGAPISystemInitiateThirdPartySWDownload(_in_ ULONG tps_id,_in_ ULONG device_id)
{
        STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemInitiateThirdPartySWDownload"));
    EPGE_DBG(("ENGAPISystemInitiateThirdPartySWDownload:tps_id = %ul, Device ID = %ul",tps_id,device_id));

    status = APIInitiateThirdPartySWDld(tps_id, device_id);

    EPGE_DBG(("ENGAPISystemInitiateThirdPartySWDownload: Return Status = %u", status));
    EPGE_EXIT_DBG(("ENGAPISystemInitiateThirdPartySWDownload"));

        return status;
}


/************************************************************************/
/* Function:     ENGAPISystemIsThirdPartySWDownloadRequired                             */
/*                                                                                                      */
/* Description:  Checks if Third Party Software Download is required                    */
/*                                                                                                      */
/* Returns:      TRUE     if Download is required                                                   */
/*                                                                                                      */
/* Parameters:      _in_ ULONG tps_id,                                          */
/*              _in_ ULONG current_version                                                  */
/*                                                                                                      */
/************************************************************************/
BOOLEAN ENGAPISystemIsThirdPartySWDownloadRequired(_in_ ULONG tps_id, _in_ ULONG current_version)
{
    STATUS  status  = ERROR;
    BOOLEAN isDownloadRequired = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISystemIsThirdPartySWDownloadRequired"));
    EPGE_DBG(("ENGAPISystemIsThirdPartySWDownloadRequired: tps_id = %ul, current version = %ul",tps_id,current_version));

    status = APIIsThirdPartySWDldRequired(tps_id, current_version);
    EPGE_DBG(("ENGAPISystemIsThirdPartySWDownloadRequired: APIIsThirdPartySWDldRequired : Return Status = %u",status));

    if(status == OK)
    {
        isDownloadRequired = TRUE;
    }

    EPGE_DBG(("ENGAPISystemIsThirdPartySWDownloadRequired: Return isDownloadRequired = %d", isDownloadRequired));

    EPGE_EXIT_DBG(("ENGAPISystemIsThirdPartySWDownloadRequired"));

    return isDownloadRequired;
}

BOOLEAN ENGAPISystemVerifySecondaryPassword(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id,_in_ UBYTE *password,
    _in_ UBYTE password_len)
{
    STATUS status = ERROR;
    BOOLEAN match = FALSE;
    USHORT nv_index = 0;
    PINCODEOVERLAY pincode = {0};
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0,0,{0},{0}};

    EPGE_ENTRY_DBG(("ENGAPISystemVerifySecondaryPassword"));

    if (NULL == password || password_len != NVRAM_MAX_PIN_LENGTH)
        return FALSE;

    status = STORAGE_GetSecondaryPinControlNvIndex(pin_item_id, &nv_index);

    EPGE_DBG(("ENGAPISystemVerifySecondaryPassword Index[%d] ID[%d] status[%d]",
        nv_index,
        pin_item_id,
        status));

    if (status == OK)
    {
        status = STORAGE_GetSecondaryPinControl(&nv_pin_config, nv_index);
        if (status == OK)
        {
            EPGE_DBG(("ENGAPISystemVerifySecondaryPassword [Nv_Get] Pin[%d:%d:%d:%d] state[%d] status[%d]",
                nv_pin_config.password[0],
                nv_pin_config.password[1],
                nv_pin_config.password[2],
                nv_pin_config.password[3],
                nv_pin_config.pin_control_state,
                status));

            pincode.pincode_as_ulong =
                (ULONG)atol((const char *)password);
            pincode.pincode_as_ulong =
                (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

            EPGE_DBG(("ENGAPISystemVerifySecondaryPassword [User_data] Pin[%d:%d:%d:%d]",
                pincode.pincode_as_byte_array[0],
                pincode.pincode_as_byte_array[1],
                pincode.pincode_as_byte_array[2],
                pincode.pincode_as_byte_array[3]));

            if (memcmp((void*)pincode.pincode_as_byte_array,
                       (void*)nv_pin_config.password, NVRAM_MAX_PIN_LENGTH)==0)
            {
                match = TRUE;
            }
            EPGE_DBG(("ENGAPISystemVerifySecondaryPassword Match[%d]", match));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISystemVerifySecondaryPassword: STORAGE_GetSecondaryPinControl: status[%d]", status));
        }
    }

    EPGE_EXIT_DBG(("ENGAPISystemVerifySecondaryPassword"));
    return match;
}

BOOLEAN ENGAPISystemIsDefaultSecondaryPassword(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id)
{
    STATUS status = ERROR;
    BOOLEAN match = FALSE;
    USHORT nv_index = 0;
    PINCODEOVERLAY pincode = {0};
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0,0,{0},{0}};
    CLIENT_SECONDARY_PIN_CONTROL_INFO client_pin_info = {{0},0};

    EPGE_ENTRY_DBG(("ENGAPISystemVerifyIsDefaultSecondaryPassword"));

    status = STORAGE_GetSecondaryPinControlNvIndex(pin_item_id, &nv_index);

    EPGE_DBG(("ENGAPISystemVerifyIsDefaultSecondaryPassword Index[%d] ID[%d] status[%d]",
                nv_index,
                pin_item_id,
                status));

    if (status == OK)
    {
        status = STORAGE_GetSecondaryPinControl(&nv_pin_config, nv_index);

        EPGE_DBG(("ENGAPISystemVerifyIsDefaultSecondaryPassword [Nv_Get] Pin[%d:%d:%d:%d] state[%d]",
            nv_pin_config.password[0],
            nv_pin_config.password[1],
            nv_pin_config.password[2],
            nv_pin_config.password[3],
            nv_pin_config.pin_control_state ));

        status |= CLIENT_GetSecondaryPinControl(nv_index, (void*)&client_pin_info);
        if (status == OK) {
            pincode.pincode_as_ulong =
                (ULONG)atol((const char *)client_pin_info.password);
            pincode.pincode_as_ulong =
                (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

            EPGE_DBG(("ENGAPISystemVerifyIsDefaultSecondaryPassword [default_data] Pin[%d:%d:%d:%d]",
                pincode.pincode_as_byte_array[0],
                pincode.pincode_as_byte_array[1],
                pincode.pincode_as_byte_array[2],
                pincode.pincode_as_byte_array[3]));

            if (memcmp((void*)pincode.pincode_as_byte_array,
                (void*)nv_pin_config.password, NVRAM_MAX_PIN_LENGTH) == 0)
            {
                match = TRUE;
            }
            EPGE_DBG(("ENGAPISystemVerifyIsDefaultSecondaryPassword Match[%d]",
                match));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISystemIsDefaultSecondaryPassword: status[%d]", status));
        }
    }
    EPGE_EXIT_DBG(("ENGAPISystemVerifyIsDefaultSecondaryPassword"));

    return match;
}

void
    ENGAPISystemRegisterLaunchConfirmationHandler(NotifyJava_LaunchConfirmationClbk handler)
    {
        EPGE_ENTRY_DBG(("ENGAPISystemRegisterLaunchConfirmationHandler"));
        EPGE_DBG(("ENGAPISystemRegisterLaunchConfirmationHandler: Registered handler = [%p] ", handler));
        f_launch_confirmation_handler = handler;
        EPGE_EXIT_DBG(("ENGAPISystemRegisterLaunchConfirmationHandler"));
    }

void
    ENGAPISystemSetAppLaunchConfirmationStatus(BOOLEAN is_confirmed)
    {
        EPGE_ENTRY_DBG(("ENGAPISystemSetAppLaunchConfirmationStatus"));
        EPGE_DBG(("ENGAPISystemSetAppLaunchConfirmationStatus: Launch confirmation status [%d]", is_confirmed));
        f_is_launch_allowed = is_confirmed;
        EPGE_EXIT_DBG(("ENGAPISystemSetAppLaunchConfirmationStatus"));
    }

/*stores the current mute status*/
STATUS ENGAPISystemStoreAudioMuteStatus(void)
{
    STATUS status = ERROR;
    BOOLEAN mute_status = 0;

    status = ENGAPISystemGetMuteState(&mute_status);
    if (status == OK)
    {
        f_current_audio_mute_status = (SHORT)mute_status;
    }
    EPGE_DBG(("ENGAPISystemStoreAudioMuteStatus: current mute status = [%d] Return status = [%d]",
        mute_status, status));
    return status;
}

/*Restores the current mute status*/
STATUS ENGAPISystemReStoreAudioMuteStatus(void)
{
    STATUS status = ERROR;

    if (f_current_audio_mute_status != -1)
    {
        status = APISetMuteStatus((BOOLEAN)f_current_audio_mute_status);
    }
    EPGE_DBG(("ENGAPISystemReStoreAudioMuteStatus: f_current_audio_mute_status = [%d] Return status = [%d]",
        f_current_audio_mute_status, status));
    return status;
}

/* Retrieves the bouquet offset for hybrid mode */
USHORT ENGAPISystemGetBouquetOffsetForHybrid(void)
{
    USHORT bouquet_offset = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemGetBouquetOffsetForHybrid"));

    bouquet_offset = VIDEOGUARD_GetBouquetOffsetForHybrid();

    EPGE_DBG(("ENGAPISystemGetBouquetOffsetForHybrid: bouquet_offset = [%d]",
        bouquet_offset));

    EPGE_EXIT_DBG(("ENGAPISystemGetBouquetOffsetForHybrid"));

    return bouquet_offset;
}

void ENGAPISystemRegisterTMSSettingsChangeHandler(_in_ SystemSettingsChangeTMSCallback callback)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterTMSSettingsChangeHandler "));

    f_notifyTMSSystemSettingsChange = callback;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterTMSSettingsChangeHandler "));
}

void ENGAPISystemRegisterTMSHouseholdIdChangeHandler(_in_ HouseholdIDChangeTMSCallback callback)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterTMSHouseholdIdChangeHandler "));

    f_notifyTMSHouseholdIdChange = callback;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterTMSHouseholdIdChangeHandler "));
}

#ifdef FEATURE_STEREOSCOPIC_3D_SUPPORT

/*******************************************************************************
 *
 *  Function Name   : GetStream3DimensionStructure
 *  Description     : The function will returns the format of transmission of 3D signal in the stream.
 *
 *  Returns         : USHORT value which indicate the format of transmission of 3D signal.
 ******************************************************************************/
static USHORT GetStream3DimensionStructure(void)
{
    USHORT str_3d_structure = HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF;
    /* TO DO */
    /* Engine has to query the 3D structure of the stream from CORE. For more info see "HDMI_3D_STRUCTURE_INFO" in apisvm.h
       For the time being there is no API exposed to get the 3D structure of stream! Current support is only for SIDE_BY_SIDE_HALF*/
    return str_3d_structure;
}

/****************************************************************************/
/* Function:     ENGAPISystemGetOutputRenderingMode                         */
/*                                                                          */
/* Description:  Gets the output rendering mode                             */
/*                  OUTPUT_RENDERING_MODE_NORMAL_2D_TV or                   */
/*              OUTPUT_RENDERING_MODE_3D_TV                                 */
/*                                                                          */
/* Returns:     OK on success                                               */
/*                                                                          */
/* Parameters:  _out_ OUTPUT_RENDERING_MODE output_rendering_mode           */
/*                                                                          */
/****************************************************************************/
STATUS ENGAPISystemGetOutputRenderingMode(_out_ OUTPUT_RENDERING_MODE *output_rendering_mode)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetOutputrenderingMode"));

    if (output_rendering_mode != NULL)
    {
            *output_rendering_mode = f_output_rendering_mode;
            status = OK;
            EPGE_DBG(("ENGAPISystemGetOutputRenderingMode output_rendering_mode = [%d]", *output_rendering_mode));
    }
    else
    {
            EPGE_ERROR_DBG(("ENGAPISystemGetOutputRenderingMode output_rendering_mode = NULL"));
    }

    EPGE_DBG(("ENGAPISystemGetOutputRenderingMode return status = [%u]", status));

    EPGE_EXIT_DBG(("ENGAPISystemGetOutputrenderingMode"));

    return status;
}

/****************************************************************************/
/* Function:     ENGAPISystemSetOutputRenderingMode                         */
/*                                                                          */
/* Description:  Sets the output rendering mode                             */
/*                  OUTPUT_RENDERING_MODE_NORMAL_2D_TV or                   */
/*              OUTPUT_RENDERING_MODE_3D_TV                                 */
/*                                                                          */
/* Returns:     OK on success                                               */
/*                                                                          */
/* Parameters:  _in_ OUTPUT_RENDERING_MODE output_rendering_mode            */
/*                                                                          */
/****************************************************************************/
STATUS ENGAPISystemSetOutputRenderingMode(_in_ OUTPUT_RENDERING_MODE output_rendering_mode)
{
    STATUS status = ERROR;
    STATUS core_status = NOT_OK;
    int32_t gfx_status = ERR_DAVINCI_FAILED;
    DavinciDisparityInfo davinci_disparity_info[DAVINCI_PLANE_TYPE_COUNT] = {{0}};
    DavinciDisparityConfig davinci_disparity_config = {0};
    DEVICE_NO device_nb = 0;
    HDMI_3D_VSI_CAPS  hdmi_3d_vsi_caps;
    HDMI_EXTENDED_CONFIG hdmi_config = {0};
    USHORT stream_3d_structure = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemSetOutputRenderingMode"));

    if (output_rendering_mode == f_output_rendering_mode)
    {
        EPGE_DBG(("ENGAPISystemSetOutputRenderingMode : Rendering mode already set to [%d]", f_output_rendering_mode));
        status = OK;
    }
    else
    {
        if (output_rendering_mode == OUTPUT_RENDERING_MODE_NORMAL_2D_TV)
        {
            hdmi_config.hdmi_video_format = HDMI_BASIC_VIDEO_FORMAT;
            gfx_status = daVinci3_SetRenderingMode(DEFAULT_WINDOW_MANAGER_CLIENT_ID, DAVINCI_OSD_RENDERING_MODE_NORMAL, NULL);
            /* Core call for 2D signaling. This is for signaling to the TV through SHIM layer if
            the event(Xpush)/service is 2D. */
            core_status = APIConfigure3DSignalling(device_nb, &hdmi_config);    /* Unique Identifier for HDMI device connected.
                                                                                   device_nb is hard coded to 0. Its for future use.*/
        }
        else if (output_rendering_mode == OUTPUT_RENDERING_MODE_3D_TV)
        {
            davinci_disparity_info[0].type = DAVINCI_PLANE_TYPE_OSD;
            davinci_disparity_info[0].disparity = OSD_DISPARITY_VALUE;
            davinci_disparity_info[1].type = DAVINCI_PLANE_TYPE_SUBTITLE;
            davinci_disparity_info[1].disparity = SUBTITLE_DISPARITY_VALUE;
            davinci_disparity_config.infoCount = DAVINCI_PLANE_TYPE_COUNT;
            davinci_disparity_config.disparityInfo = davinci_disparity_info;
            gfx_status = daVinci3_SetRenderingMode(DEFAULT_WINDOW_MANAGER_CLIENT_ID, DAVINCI_OSD_RENDERING_MODE_STEREOSCOPIC_SIDE_BY_SIDE, &davinci_disparity_config);
            EPGE_DBG(("ENGAPISystemSetOutputRenderingMode: APIDavinci_SetRenderingMode status = [%u]", status));
            core_status = APIGet3DCapabilities(device_nb,&hdmi_3d_vsi_caps);
            if ((HDMI_3D_STRUCTURE_NONE != hdmi_3d_vsi_caps.hdmi_3D_structure) && (OK == core_status))
            {
                stream_3d_structure = GetStream3DimensionStructure();
                if (0 != (stream_3d_structure & hdmi_3d_vsi_caps.hdmi_3D_structure))
                {   /* Only HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF is supported for the time being */
                    hdmi_config.hdmi_3D_structure= stream_3d_structure;   /* HDMI should be configured with the 3D format which is supported by the Stream */
                    hdmi_config.hdmi_3D_ext_data = HDMI_3D_EXT_HORIZ_SUB_SAMPLE_00;
                    hdmi_config.hdmi_video_format = HDMI_3D_VIDEO_FORMAT;
                    hdmi_config.hdmi_vic = hdmi_3d_vsi_caps.hdmi_vic;
                    /* Core call for 3D signaling. This is for signaling to the TV through SHIM layer if
                    the event(Xpush)/service is 3D. */
                    core_status = APIConfigure3DSignalling(device_nb, &hdmi_config);
                }
                else
                {
                    EPGE_DBG(("ENGAPISystemSetOutputRenderingMode: Only HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF is supported."));
                }
            }
            else
            {
                EPGE_DBG(("ENGAPISystemSetOutputRenderingMode: Driver is not 3D Capable"));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPISystemSetOutputRenderingMode: Invalid output_rendering_mode."));
        }

        EPGE_DBG(("ENGAPISystemSetOutputRenderingMode: APIConfigure3DSignalling status = [%u]", core_status));
        EPGE_DBG(("ENGAPISystemSetOutputRenderingMode: daVinci3_SetRenderingMode status = [%u]", gfx_status));

        if ( (gfx_status == ERR_DAVINCI_OK) && (core_status == OK) )
        {
            f_output_rendering_mode = output_rendering_mode;
            status = OK;
        }
    }

    EPGE_DBG(("ENGAPISystemSetOutputRenderingMode return status = [%u]", status));

    EPGE_EXIT_DBG(("ENGAPISystemSetOutputRenderingMode"));

    return status;
}
#endif /* FEATURE_STEREOSCOPIC_3D_SUPPORT */

STATUS ENGAPISystemSetSystemConfiguration(UBYTE config_type, void *config_value)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemSetSystemConfiguration"));
    EPGE_DBG(("ENGAPISystemSetSystemConfiguration: config_type[%d]", config_type));

    if (config_value != NULL)
    {
        switch (config_type)
        {
            case SYSTEM_CONFIG_TYPE_CDN_URL_SUFFIX:
#ifdef FEATURE_IP_PDL
                EPGE_DBG(("ENGAPISystemSetSystemConfiguration:SYSTEM_CONFIG_TYPE_CDN_URL_SUFFIX \
                                suffix_string[%s]", (char *)config_value));
                status = MSP_SetProperty(E_MSP_PROP_URLSUFFIX_FOR_CDN, (UBYTE *)config_value);
#endif /* FEATURE_IP_PDL */
#ifdef FEATURE_METADATA_IMAGE_CACHING
               status = APIMDMSetProperty(API_MDM_PROPERTY_TYPE_URLSUFFIX_FOR_CDN, (UBYTE *)config_value);
#endif
                break;

            default:
                break;
        }
    }
    EPGE_DBG(("ENGAPISystemSetSystemConfiguration: status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPISystemSetSystemConfiguration"));

    return status;
}


STATUS ENGAPISystemSetSubtitleDisplayState(_in_ BOOLEAN state)
{
    EPGE_ENTRY_DBG(("ENGAPISystemSetSubtitleDisplayState"));
    EPGE_DBG(("ENGAPISystemSetSubtitleDisplayState: state[%s]", state?"TRUE":"FALSE"));
    f_is_subtitle_disply_enabled = state;
    EPGE_EXIT_DBG(("ENGAPISystemSetSubtitleDisplayState"));
   return OK;
}

void ENGAPISystemGetSubtitleDisplayState(_out_ BOOLEAN* state)
{
    EPGE_ENTRY_DBG(("ENGAPISystemGetSubtitleDisplayState"));
    if (state != NULL)
    {
        *state = f_is_subtitle_disply_enabled;
        EPGE_DBG(("ENGAPISystemGetSubtitleDisplayState: *state[%s]", *state?"TRUE":"FALSE"));
    }
    EPGE_EXIT_DBG(("ENGAPISystemGetSubtitleDisplayState"));
}


void ENGAPISystemRegisterTimeUpdateHandler(_in_ TimeUpdateHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterTimeUpdateHandler"));

    NotifyTimeUpdateHandler = handler;

    EPGE_EXIT_DBG((" ENGAPISystemRegisterTimeUpdateHandler"));
}

BOOLEAN ENGAPISystemIsTimeAvailable(_in_ USHORT time_type)
{
    BOOLEAN temp = FALSE;
    BOOLEAN is_time_available = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISystemIsTimeAvailable"));

    if (time_type == (GMT_TIME | LOCAL_TIME))
    {
        ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &temp);
        ENGAPIDvbSimGetSITableLoadStatus(TOT_TABLE_ID, &is_time_available);
        is_time_available = is_time_available & temp;
    }
    else if ((time_type & GMT_TIME) == GMT_TIME)
    {
        ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &is_time_available);
    }
    else if ((time_type & LOCAL_TIME) == LOCAL_TIME)
    {
        ENGAPIDvbSimGetSITableLoadStatus(TOT_TABLE_ID, &is_time_available);
    }

    EPGE_DBG(("ENGAPISystemIsTimeAvailable return is_time_available = [%d]", is_time_available));
    EPGE_EXIT_DBG((" ENGAPISystemIsTimeAvailable"));

    return is_time_available;
}

STATUS ENGAPISystemGetPersonalBitInfoForFeature (_in_out_ FEATURE_PERSONAL_BIT_INFO *bit_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetPersonalBitInfoForFeature"));

    if (NULL != bit_info)
    {
        EPGE_DBG(("ENGAPISystemGetPersonalBitInfoForFeature feature id is %d",
            bit_info->feature_id));

        status = CLIENT_GetPersonalBitInfoForFeature(bit_info);

        EPGE_DBG(("ENGAPISystemGetPersonalBitInfoForFeature region id is %d "
                "start bit pos %d end bit position %d feature %d", bit_info->region_id,
                bit_info->start_bit_position, bit_info->end_bit_position, bit_info->feature_id));
    }

    EPGE_DBG(("ENGAPISystemGetPersonalBitInfoForFeature status is 0x%x", status));
    EPGE_EXIT_DBG((" ENGAPISystemGetPersonalBitInfoForFeature"));

    return status;
}

STATUS ENGAPISystemGetClientCnrInfo (_out_ CNR_INFO *cnr_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetClientCnrInfo"));

    if (NULL != cnr_info)
    {
        status = CLIENT_GetCnrInfo(cnr_info);

        EPGE_DBG(("ENGAPISystemGetClientCnrInfo CNR: threshold value %d "
                "cnr monitor timeout value %d cnr max value %d cnr min value %d", cnr_info->cnr_threshold_value,
                cnr_info->cnr_monitor_timeout_value, cnr_info->cnr_max_value, cnr_info->cnr_min_value));
    }

    EPGE_DBG(("ENGAPISystemGetClientCnrInfo status is 0x%x", status));
    EPGE_EXIT_DBG((" ENGAPISystemGetClientCnrInfo"));

    return status;
}

USHORT ENGAPISystemGetClientMaxNumStoredONS(
    _in_ ULONG delivery_type)
{
    USHORT max_stored_ons = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemGetClientMaxNumStoredONS"));
    max_stored_ons = ONSIM_GetMaxStoredONSByDeliveryType(delivery_type);
    EPGE_EXIT_DBG((" ENGAPISystemGetClientMaxNumStoredONS"));

    return max_stored_ons;
}

void ENGAPISystemRegisterAppMenuConfigStateHandler(_in_ AppMenuConfigStateHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterAppMenuConfigStateHandler"));
    NotifyAppMenuConfigState = handler;
    EPGE_EXIT_DBG(("ENGAPISystemRegisterAppMenuConfigStateHandler"));
}

STATUS
    ENGAPISystemCalculateActualVideoOutputWindow(_in_ VIDEO_OUTPUT_TYPE type,
                        _in_ WINDOW *win, _out_ WINDOW *actual_win)
    {
        VIDEO_WINDOW_TYPE input_window = {0};
        VIDEO_WINDOW_TYPE actual_window = {0};
        STATUS status = ERROR;

        if ((NULL != win) && (NULL != actual_win))
        {
            input_window.x = win->left;
            input_window.y = win->top;
            input_window.height = win->height;
            input_window.width = win->width;
            status = CalculateActualVideoOutputWindow(type, input_window, &actual_window);
            if (OK == status)
            {
                actual_win->left = actual_window.x;
                actual_win->top = actual_window.y;
                actual_win->height = actual_window.height;
                actual_win->width = actual_window.width;
            }
        }
        return status;
    }

USHORT ENGAPISystemGetDisplayTimeFormat(void)
{
    return CLIENT_GetFrontPanelTimeDisplayFormat();
}

/* Callback to notify Commercial Icon Info through TMS to Application(QML) */
void ENGAPISystemRegisterCommercialIconInfoHandler(_in_ CommercialIconInfoHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterCommercialIconInfoHandler"));
    EPGE_DBG(("ENGAPISystemRegisterCommercialIconInfoHandler: Handler[%p]", handler));

    NotifyCommercialIconHandler = handler;
    EPGE_EXIT_DBG(("ENGAPISystemRegisterCommercialIconInfoHandler"));
}

STATUS ENGAPISystemNotifyCommercialIconInfo(void)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPISystemNotifyCommercialIconInfo"));
    if(NotifyCommercialIconHandler != NULL)
    {
        status = NotifyCommercialIconHandler();
        EPGE_DBG(("Notifying commercial icon info update with status:%x", status));
    }
    EPGE_EXIT_DBG(("ENGAPISystemNotifyCommercialIconInfo status : %d",status));
    return status;

}

/****************Functions Internal To AppEngine ******************************/
#ifdef FEATURE_HDSUPPORT
STATUS SYSTEM_HDMIEventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status           = OK;


    EPGE_ENTRY_DBG(("SYSTEM_HDMIEventHandler"));
    EPGE_DBG(("SYSTEM_HDMIEventHandler:Handle event = %p, payload: %p", event, payload));

    status = HDMI_EventHandler(event , payload, TRUE);

    EPGE_DBG(("SYSTEM_HDMIEventHandler: Return status = %u", status));
    EPGE_EXIT_DBG(("SYSTEM_HDMIEventHandler"));

    return status;
}

STATUS SYSTEM_HDMIPropagateEvent(_in_ ULONG event, _in_ void *payload)
{
   STATUS status            = OK;

   EPGE_ENTRY_DBG(("SYSTEM_HDMI_PropagateEvent"));
   EPGE_DBG(("SYSTEM_HDMI_PropagateEvent:Handle event = %p, payload: %p", event, payload));

   status =  HDMI_EventHandler(event , payload, FALSE);

   EPGE_DBG(("SYSTEM_HDMI_PropagateEvent: Return status = %u", status));
   EPGE_EXIT_DBG(("SYSTEM_HDMI_PropagateEvent"));

   return status;

}

static void HDMIHDCP_TrigerLastStatus(ULONG  listener_type)
{
        if ((listener_type >= LISTENR_TYPE_HDMI) && (listener_type < MAX_LISTENERS))
   {
            SendHDMIEventToEPG(listener_type, f_HdmiEventStauts[listener_type]);
   }
}

#if (defined ENABLE_VWS_SUPPORT && defined ENABLE_REF_API_SUPPORT)
static STATUS SendHdcpNotificationToApplication(HDCP_STATUS hdcp_status)
{
    LOCATOR     locator = {0};
    CONTEXT_ID  context_id = 0;
    UBYTE       content_type[8] = {0};
    ULONG       char_count = 0;
    STATUS      status = ERROR;

    EPGE_ENTRY_DBG(("SendHdcpNotificationToApplication"));
    EPGE_DBG(("SendHdcpNotificationToApplication: hdcp_status = %d ", hdcp_status));

    if (OK != ENGAPIContextGetPrimaryContextID(&context_id))
    {
        EPGE_ERROR_DBG(("SendHdcpNotificationToApplication: ENGAPIContextGetPrimaryContextID failed."));
    }
    else if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator))
    {
        EPGE_ERROR_DBG(("SendHdcpNotificationToApplication: ENGAPIStreamStateGetCurrentDecoderLocatorEx failed."));
    }
    else
    {
        if (locator.loc_type == LOCATOR_TYPE_DVB_SERVICE
            || locator.loc_type == LOCATOR_TYPE_DVB_REF_SERVICE
            ||locator.loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)
        {
            char_count = snprintf((char *)locator.content_identifier,
                  EPGE_MAX_LOCATOR_URI_LENGTH,
                  "dvb://%hx.%hx.%hx",
                  locator.loc.srv_ref.original_network_id,
                  locator.loc.srv_ref.transport_stream_id,
                  locator.loc.srv_ref.service_id);

            if (!char_count|| char_count >= (EPGE_MAX_LOCATOR_URI_LENGTH-1))
            {
                EPGE_ERROR_DBG(("SendHdcpNotificationToApplication: error forming DVB url."));
            }
            else
            {
                locator.content_identifier[char_count] = '\0';
                status = (ERR_IS_OK(strcpy_s((char *)content_type,
                        sizeof(content_type)-1, "LINEAR")))? OK : ERROR;
            }
        }
        else if (LOCATOR_TYPE_XTV_EVENT == locator.loc_type)
        {
            if (OK != CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                    CU_CONTENT_TYPE_PVR, &locator.loc.xtv_prog_id ,
                    _out_ (unsigned char *)locator.content_identifier,
                    EPGE_MAX_LOCATOR_URI_LENGTH))
            {
                EPGE_ERROR_DBG(("SendHdcpNotificationToApplication: error forming PVR url."));
            }
            else
            {
                locator.content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH-1] = '\0';
                status = (ERR_IS_OK(strcpy_s((char *)content_type,
                        sizeof(content_type)-1, "PVR")))? OK : ERROR;
            }
        }

        if(status == OK)
        {
            EPGE_DBG(("SendHdcpNotificationToApplication: CI[%s] type[%s] \n",locator.content_identifier, content_type));
            TMSHdcphandler(hdcp_status, (UBYTE *)locator.content_identifier, (UBYTE *)content_type);
        }
    }

    return status;
}
#endif /* ENABLE_VWS_SUPPORT && ENABLE_REF_API_SUPPORT */

static STATUS HDMI_EventHandler(_in_ ULONG event, _in_ void *payload, _in_ BOOLEAN post_to_epg )
{

    STATUS status           = OK;
    ULONG  listener_type    = 0;
    ULONG  event_to_post    = 0;


    PL_CONTENT_PROTECTION_STATUS *cp_status  =   NULL;
    PL_HDMI_DVI_HOTPLUG          *ht_plug    =   NULL;
    PL_RESOLUTION_CHANGED        *resolution =  NULL;
    PERSISTENT_HD_PORT           persistent_hd_port = {{0}};
    BOOLEAN                      is_enable_hdmi_service = TRUE;
    BOOLEAN                      notify_epg = TRUE;
    BOOLEAN                      is_setup_done = FALSE;
#ifdef FEATURE_HDMI_CEC_SUPPORT
    STORAGE_NVRAM_HDMI_CEC_SETTINGS  cec_settings  = {0};
    OPERATING_MODES                  stb_mode      = NORMAL_MODE;
#endif


    EPGE_ENTRY_DBG(("HDMI_EventHandler"));
    EPGE_DBG(("HDMI_EventHandler:Handle event = %p, payload: %p", event, payload));

    switch(event)
    {
        case EV_HDCP_STATUS:
        {
            cp_status = (PL_CONTENT_PROTECTION_STATUS*)payload;
            if ( cp_status->port == HDMI_AV_PORT )
            {
                listener_type = LISTENR_TYPE_HDCP;
                event_to_post = cp_status->status;

#if (defined ENABLE_VWS_SUPPORT && defined ENABLE_REF_API_SUPPORT)
                if( TMSHdcphandler )
                {
                    SendHdcpNotificationToApplication(cp_status->status);
                    EPGE_DBG(("HDMI_EventHandler: event[%d] hdcp_status[%d] ",
                                event, cp_status->status));
                }
#endif /* ENABLE_VWS_SUPPORT && ENABLE_REF_API_SUPPORT */
            }
        }
        break;
        case EV_HDMI_DVI_HOTPLUG:
        {
            ht_plug = (PL_HDMI_DVI_HOTPLUG*)payload;
            if ( ht_plug->port == HDMI_AV_PORT )
            {
                listener_type = LISTENR_TYPE_HDMI;
                event_to_post = ht_plug->hotplug ? HDMI_DVI_HOTPLUG_CONNECTED : HDMI_DVI_HOTPLUG_DISCONNECTED;
#ifdef FEATURE_AMS
                ams_hdmi_status_connected = (event_to_post == HDMI_DVI_HOTPLUG_DISCONNECTED)? FALSE : TRUE;
                if(ams_hdmi_log_on_bootup == FALSE)
                {
                    LogAMSHDMIConnectionStatus(AMS_ACTION_ID_CHANGED, ams_hdmi_status_connected);
                }
#endif
                if(event_to_post == HDMI_DVI_HOTPLUG_CONNECTED)
                {
                    persistent_hd_port.port_type = HDMI_AV_PORT;
                    status  =   ENGAPIStorageGetHDPort(&persistent_hd_port);
                    if( status == OK)
                    {
#ifdef FEATURE_HDMI_ENABLER
                        VIDEOGUARD_UpdateHDMIHotPlugStatus(TRUE);
                        is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
                        is_setup_done = ENGAPIStorageIsSetupDone();
                        notify_epg = is_enable_hdmi_service;
#endif /* FEATURE_HDMI_ENABLER */
                        if((TRUE == is_enable_hdmi_service) || (FALSE == is_setup_done))
                        {
                            persistent_hd_port.port_type = HDMI_AV_PORT;
/* BEGIN_IRIS_LIVE_FIX_RESCHANGE  */
/* PURPOSE:  Updating the HDMI hotplug status to core*/
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
                             /* Updating the HDMI hotplug status to core */
                            HIDEF_UpdateHDMIHotplugStatus (TRUE);
#endif
/* END_IRIS_LIVE_FIX_RESCHANGE  */
                            status = HIDEF_SetHDPortPropertiesWithCore(&persistent_hd_port);

/* BEGIN_IRIS_LIVE_FIX_RESCHANGE  */
/* PURPOSE:  HDMI hotplug status reset update to core*/
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
                            /* Resetting the status as the status should be taken care of core */
                            HIDEF_UpdateHDMIHotplugStatus (FALSE);
#endif
/* END_IRIS_LIVE_FIX_RESCHANGE  */

#ifdef FEATURE_HDMI_ENABLER
                            status = ENGAPIHIDEFSetEnable(HDMI_AV_PORT,TRUE);
#endif /* FEATURE_HDMI_ENABLER */
                        }
                    }
                }
                else if(event_to_post == HDMI_DVI_HOTPLUG_DISCONNECTED)
                {
#ifdef FEATURE_HDMI_CEC_SUPPORT
                    if ((OK == (status = ENGAPIStorageGetHDMICECSettings(&cec_settings))
                        && cec_settings.cec_enable == TRUE)
                        && (OK == (status = ENGAPISystemGetSTBOpertingMode(&stb_mode))
                        && stb_mode == STANDBY_MODE)
                     )
                    {
                        notify_epg = FALSE;
                    }
#endif
#ifdef FEATURE_HDMI_ENABLER
                    VIDEOGUARD_UpdateHDMIHotPlugStatus(FALSE);
#endif /* FEATURE_HDMI_ENABLER */
                    status = ENGAPIHIDEFSetEnable(HDMI_AV_PORT,FALSE);
                }
                else
                {
                    /* Do Nothing */
                }
            }
        }
        break;
        case EV_AV_PORT_VIDEO_MODES_READY:
        {
            listener_type = LISTENR_TYPE_HDMI;
            event_to_post = HDMI_DVI_VIDEO_MODES_READY;
        }
        break;
        case EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION:
        /* I'v to check why not to handle*/
        break;
        case EV_RESOLUTION_CHANGED:
        {
            resolution = (PL_RESOLUTION_CHANGED*)payload;
            if((resolution->port == HDMI_AV_PORT) || (resolution->port == YPrPb_AV_PORT))
            {
                listener_type = LISTENR_TYPE_OUTPUT_RESOLUTION;
                event_to_post = resolution->video_resolution;
            }

            if(resolution->port != SD_AV_PORT)
            {
                if(f_current_HD_resolution !=  resolution->video_resolution)
                {
                    f_current_HD_resolution =  resolution->video_resolution;

                    if(f_output_window_enabled)
                    {
                        /* Output resolution has changed, Hence need to calculate & reapply the output window settings */

                        status = ENGAPISystemSetOutputVideoWindow(f_output_window.x,f_output_window.y,
                                                f_output_window.width,f_output_window.height);
                        if( status == OK)
                        {
                            status = ENGAPISystemEnableIOVideoWindows(f_input_window_enabled,f_output_window_enabled);
                        }
                    }

/**
 * Setting the PIP window coordinate when it is active when the resolution change have been triggered
 * The Main window coordiantes are set in the above line "f_output_window_enabled".
 * The PIP window alone has to be set, Prediction context has to be ignored as it does not have Display coordinate.
 * In future for any display context, set the display coordinates.
 */
#ifdef FEATURE_CONTEXT_SUPPORT
                    {
                        USHORT no_of_contexts = 0;
                        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
                        UBYTE loop_index = 0;
                        CONTEXT context = { 0 };
                        CONTEXT_ID primaryXContextID = CONTEXT_ID_INVALID;

                        status = ENGAPIStreamStateGetAppContextsList(context_id_list, &no_of_contexts);
                        if (OK == status)
                        {
                            status = ENGAPIContextGetPrimaryContextID(&primaryXContextID);

                            for (loop_index = 0; loop_index < no_of_contexts; loop_index++)
                            {
                                /* Ignore the Primary context(Main Window)
                                 * Ignore the Prediction Context
                                 * Handle only for PIP context
                                 */

                                EPGE_DBG(("HDMI_EventHandler: Context ID:%d primaryXContextID:%d", context_id_list[loop_index], primaryXContextID));

                                if((CONTEXT_ID_INVALID != context_id_list[loop_index])
                                        && (primaryXContextID != context_id_list[loop_index]))
                                {
                                    status = APIGetContext(context_id_list[loop_index], CONTEXT_TYPE_DISPLAY, &context);
                                    if (OK == status)
                                    {
                                        status = ENGAPIContextSetVideoOutputWindow(context_id_list[loop_index], &context.display_context.userop_window);
                                    }
                                }
                            }
                        }
                    }
#endif /* FEATURE_CONTEXT_SUPPORT */
                }
            }
#ifdef FEATURE_EPG_ADS
            EPGADS_HandleResolutionChange();
#endif
        }
        break;
        case EV_HDR_VIDEO_NOT_SUPPORTED:
        {
            listener_type = LISTENR_TYPE_HDMI;
            event_to_post = HDMI_HDR_VIDEO_NOT_SUPPORTED;
        }
        break;
        default:
        status = STATUS_CONTINUE;
        notify_epg = FALSE;

        break;
    }

    if(notify_epg)
    {
        f_HdmiEventStauts[listener_type] = event_to_post;
        if(post_to_epg)
        {
            EPGE_DBG(("HDMI_EventHandler: notifying the EPG"));
            status = SendHDMIEventToEPG(listener_type, event_to_post);
        }

    }
    else
    {
        EPGE_DBG(("SYSTEM_HDMI_PropagateEvent: no callback registered"));
    }

    EPGE_DBG(("HDMI_EventHandler: Return status = %u", status));
    EPGE_EXIT_DBG(("HDMI_EventHandler"));

    return status;
}


static STATUS SendHDMIEventToEPG(ULONG listener_type, ULONG event)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("SendHDMIEventToEPG"));
    EPGE_DBG(("SendHDMIEventToEPG:Handle listener_type = %p, event: %p", listener_type, event));

    if(NotifyHDMIEvent)
    {
        status = NotifyHDMIEvent(listener_type, event);
    }


    EPGE_DBG(("SendHDMIEventToEPG: Return status = %u", status));
    EPGE_EXIT_DBG(("SendHDMIEventToEPG"));

    return status;
}




#endif /* FEATURE_HDSUPPORT */

void SYSTEM_Init(void)
{

#if( !defined FEATURE_XTV_TWO_STEP_INIT && !defined FEATURE_USB_XTVLITE)
    XULONG hdd_status = 0;
#endif

    InitializeFrontEndConfiguration() ;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    InitializeTwoStepBootup();
#endif

#if( !defined FEATURE_XTV_TWO_STEP_INIT && !defined FEATURE_USB_XTVLITE)
    if((!(XTVSIM_GetHDDState(&hdd_status))) &&
        (hdd_status == DEVICEINFO_DISK_STATE_FAILED ) && (CLIENT_HddDegradedModeSupported()))
#endif
    {
        SetPVRModeBasedTunerInfo(ENGINE_DISK_PVRMODE_LIVE);
    }

    InitAppMenuBlockState();

#ifdef FEATURE_CMAF_2_0
    RegisterGfxKeyEvents();
#endif /* FEATURE_CMAF_2_0 */
}

#ifdef FEATURE_XTV_TWO_STEP_INIT

/*Function to get the current Engine state.*/
ENGINE_SYSTEM_STATE
    SYSTEM_GetEngineState(void)
    {
        EPGE_DBG(("SYSTEM_GetEngineState"));
        EPGE_DBG(("SYSTEM_GetEngineState  return : engine_system_state[%d] ", f_engine_system_state));
        return f_engine_system_state;
    }

/*Function to handle  state change notification from XTV and notify the same state to Application*/
STATUS
    SYSTEM_StateHandler(_in_ ULONG event, _in_ void *payload)
    {
        PL_STATE_CHANGE     *state_payload  = NULL;
        XSTATUS             xstatus         = NOT_OK;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        XLONG               rb_duration     = 0 ;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

#ifdef FEATURE_UPNP_MEDIASERVER
        STATUS status = OK;
        ENGINE_DISK_PVRMODE pvr_mode_status = ENGINE_DISK_PVRMODE_NONE;
        UMS_PVR_MODE ums_pvr_mode = UMS_PVR_MODE_LIVE;
#endif /*FEATURE_UPNP_MEDIASERVER*/

        EPGE_DBG(("SYSTEM_StateHandler"));
        state_payload = (PL_STATE_CHANGE*)payload;

        if((event == AP_EV_MISC_NOTIFY_SYSTEM_STATES)&& (state_payload != NULL))
        {
            EPGE_DBG(("SYSTEM_StateHandler : state [%u]", state_payload->state));

            switch(state_payload->state)
            {
                case E_XINIT_STATE_LIVE_MODE:
                    /*ULive02098252-In No RF case on HDD removal, XINIT will not notify with E_XINIT_STATE_LIVE_MODE
                                   and to avoid the box remaining in PVR after HDD removal, move the engine system state to LIVE on
                                   E_XINIT_STATE_LIVE_INITIALIZED*/
                case E_XINIT_STATE_LIVE_INITIALIZED:
#if ((defined FEATURE_LIVE_DB_SUPPORT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
                    if (f_engine_system_state != ENGINE_SYSTEM_STATE_LIVE)
                    {
                        PCDB_PopulateLiveDatabase();
                    }
#endif
                    /*Processing Engine for Live mode has already done in Entering state handler so just need to set engine state as Live*/
                    SetEngineState(ENGINE_SYSTEM_STATE_LIVE);
#ifdef FEATURE_EMS_TEST_FRAME_WORK
                    EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITLIVE_COMPLETE);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

                    break;

                case E_XINIT_STATE_PVR_MODE:
                    /*Processing Engine for PVR mode has already done in Entering state handler so just need to set engine state as PVR*/
                    SetEngineState(ENGINE_SYSTEM_STATE_PVR);

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                    EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITPVR_COMPLETE);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                    xstatus = XTVCONTROL_GetReviewBufferDuration(&rb_duration);
                    if((xstatus == OK) && (rb_duration > 0))
                    {
                        XTVREVIEWBUFFER_SetRBTransitionAction(RB_TRANSITION_ACTION_START_PENDING);
                        XTVREVIEWBUFFER_StartReviewBuffer(TRUE);
                    }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

                    /* Handle Prime Time Bookings on NVRAM Clear / Disk Format scenarios.*/
                    xstatus = XTVMANREC_OrganizePrimeTimeBookings();
                    EPGE_DBG(("ProcessEngineForPVRState: XTVMANREC_OrganizePrimeTimeBookings() returned xstatus [%u]", xstatus));
                            break;

                /**
                    ULive00636863:JEPG can call the XTV function after the system state is
                    E_XINIT_STATE_PVR_INITIALIZED.
                */
                case E_XINIT_STATE_PVR_INITIALIZED:
                    SetEngineState(ENGINE_SYSTEM_STATE_PVR);
                    break;

                case E_XINIT_STATE_RECOVERY_FAILED:
                    /*Currently Engine does not do any thing to handle RECOVERY FAILED*/
                    EPGE_FATAL_DBG(("SYSTEM_StateHandler : System failed in data recovery"));
                    break;

                default:
                    EPGE_DBG(("SYSTEM_StateHandler : default case :system_state[%d]", state_payload->state));
                    break;
            }

            if (NotifyTMSStateChangeHandler != NULL)
            {
                EPGE_DBG(("SYSTEM_StateHandler : Notifying TMS with state [%u]", state_payload->state));
                NotifyTMSStateChangeHandler((LONG)state_payload->state);
            }

            if(NotifyStateChangeHandler != NULL)
            {
                EPGE_DBG(("SYSTEM_StateHandler : Notifying EPG with state [%u]", state_payload->state));
                NotifyStateChangeHandler((LONG)state_payload->state);

            }
            else
            {
                EPGE_ERROR_DBG(("SYSTEM_StateHandler:NOTICE: cannot notify System state to EPG, as handler is not registered"));
            }
#ifdef FEATURE_UPNP_MEDIASERVER
            /*Updating the new PVR mode state to UPNP*/
            status = getDiskPVRModeStatus(state_payload->state, &pvr_mode_status);
            if (status == OK)
            {
                MapEnginePVRModeToUMSPVRMode(pvr_mode_status, &ums_pvr_mode);
                status = REMOTECDSACTION_NotifyPVRModeStatus(&ums_pvr_mode);
                if (status != OK)
                {
                    EPGE_ERROR_DBG(("SYSTEM_StateHandler:REMOTECDSACTION_NotifyPVRModeStatus:FAILED"));
                }
            }
#endif /*FEATURE_UPNP_MEDIASERVER*/
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEM_StateHandler:NOTICE: Cannot Process because payload is NULL or Event is undefined"));
        }
        EPGE_DBG(("SYSTEM_StateHandler return : status OK"));
        return OK;
    }


/*Function to handle entering state notifications*/
STATUS
SYSTEM_EnteringStateHandler(_in_ ULONG event, _in_ void *payload)
{
    XSTATUS                     xstatus                 = XSTATUS_OK;
    STATUS                      status                  = ERROR;
    BOOLEAN                     proceed                 = FALSE;
    PL_SYSTEM_ENTERING_STATE    *entering_state_payload = NULL;
    BOOLEAN                     is_full_pvr             = FALSE;
    ENGINE_DISK_PVRMODE         pvr_mode                = ENGINE_DISK_PVRMODE_NONE;

    EPGE_DBG(("SYSTEM_EnteringStateHandler"));
    entering_state_payload = (PL_SYSTEM_ENTERING_STATE*)payload;

    if(entering_state_payload != NULL)
    {
        switch(entering_state_payload->entering_state)
        {
            case XINIT_MODE_LIVE_ONLY:
                EPGE_DBG(("SYSTEM_EnteringStateHandler: ENGINE_SYSTEM_ENTERING_STATE_LIVE"));
                if(f_engine_system_state == ENGINE_SYSTEM_STATE_PVR)
                {
                    /*system is already in PVR mode and XINIT_MODE_LIVE_ONLY notification came for safe removal so
                    Engine need to uninitialize the PVR mode and set the system state based Tuner info
                    configured by client*/
                    xstatus = XTVAPPINIT_UnInitializePVRMode();
                    SetPVRModeBasedTunerInfo(ENGINE_DISK_PVRMODE_LIVE);
                    EPGE_DBG(("SYSTEM_EnteringStateHandler:XTVAPPINIT_UnInitializePVRMode:xstatus[%d]",xstatus ));
                }
                else if(f_engine_system_state == ENGINE_SYSTEM_STATE_LIVE)
                {
                    /*XINIT_MODE_LIVE_ONLY notification came for Live initialization so initialize Engine for Live state*/
                    xstatus = ProcessEngineForLiveState();
                    EPGE_DBG(("SYSTEM_EnteringStateHandler:ProcessEngineForLiveState:xstatus[%d]",xstatus ));
                }
                break;

            case XINIT_MODE_FULL_PVR:
                /*initialize Engine for PVR state and then confirm XTV about the Engine initialization*/
                EPGE_DBG(("SYSTEM_EnteringStateHandler:ENGINE_SYSTEM_ENTERING_STATE_PVR" ));
                /*default state will be PVR in case if any error occurs*/
                pvr_mode=ENGINE_DISK_PVRMODE_PVR;
                #if defined(FEATURE_USB_XTVLITE)
                     status = PLUGGABLEDEVICE_IsStorageDeviceSupportsFullPVR(ENG_BUS_TYPE_USB,&is_full_pvr);
                     if((status == OK) && (is_full_pvr == FALSE))
                    {
                        pvr_mode=ENGINE_DISK_PVRMODE_PDL;
                    }
                #endif
                SetPVRModeBasedTunerInfo(pvr_mode);
                xstatus = ProcessEngineForPVRState();
                EPGE_DBG(("SYSTEM_EnteringStateHandler:ProcessEngineForPVRState:xstatus[%d]",xstatus ));
                break;

            default:
                EPGE_DBG(("SYSTEM_EnteringStateHandler:Engine does not handle entering_state[%d]", entering_state_payload->entering_state));
                break;
        }

        if(xstatus == XSTATUS_OK)
        {
            proceed = TRUE;
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEM_EnteringStateHandler: NOTICE: Engine Initialization / UnInitialization failed"));
        }

        /*Engine does'nt notify EPG about entering state notification and sends  confirmation to XTV because its not required currently
        but in Future if required then Engine need to post the entering state notification to Application and need to wait for confirmation*/

        xstatus = XTVAPPINIT_ConfirmEnteringState(entering_state_payload->entering_state, proceed);

        EPGE_DBG(("SYSTEM_EnteringStateHandler: XTVAPPINIT_ConfirmEnteringState:xstatus[%d]",xstatus));
    }
    EPGE_DBG(("SYSTEM_EnteringStateHandler return : status OK"));
    return OK;
}

#endif /* FEATURE_XTV_TWO_STEP_INIT */

STATUS
    SYSTEM_TriggerSystemStatusNotificationHandler(_in_ ULONG event, _in_ void *payload)
    {
        PL_SYSTEM_STATUS_NOTIFICATION   *status_payload = NULL;

        EPGE_DBG(("SYSTEM_TriggerSystemStatusNotificationHandler"));
        status_payload = (PL_SYSTEM_STATUS_NOTIFICATION*)payload;

        if(status_payload != NULL)
        {
            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_CA_STATUS) ==
                ENGINE_SYSTEM_STATUS_CA_STATUS)
            {
                VIDEOGUARD_TriggerLastCAStatus();
            }

            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_SIGNAL_LOCK) ==
                ENGINE_SYSTEM_STATUS_SIGNAL_LOCK)
            {
                TRANSPORTSTREAM_TriggerLastServiceStatus();
            }
            if ((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_NIT_TABLE) ==
                ENGINE_SYSTEM_STATUS_NIT_TABLE)
            { /* Send NIT Notification */
                DVBSIM_TriggerLastSITableNotification(NIT_TABLE_ID);
            }
            if ((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_BAT_TABLE) ==
                ENGINE_SYSTEM_STATUS_BAT_TABLE)
            { /* Send BAT Notification */
                DVBSIM_TriggerLastSITableNotification(BAT_TABLE_ID);
            }
            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_STREAM_STATE) ==
                ENGINE_SYSTEM_STATUS_STREAM_STATE)
            {
                STREAMSTATE_TriggerLastStreamStatus();
            }
            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_RECORD) ==
                ENGINE_SYSTEM_STATUS_RECORD)
            {
                XTVSIM_TriggerLastXTVRecordStatus();
            }
            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_HDMI) ==
                ENGINE_SYSTEM_STATUS_HDMI)
            {
#ifdef FEATURE_HDSUPPORT
                HDMIHDCP_TrigerLastStatus(LISTENR_TYPE_HDMI);
#endif /*FEATURE_HDSUPPORT*/
            }
            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_HDCP) ==
                ENGINE_SYSTEM_STATUS_HDCP)
            {
#ifdef FEATURE_HDSUPPORT
                HDMIHDCP_TrigerLastStatus(LISTENR_TYPE_HDCP);
#endif /*FEATURE_HDSUPPORT*/
            }
            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_USER_CONFIRM_DOWNLAOD) ==
                ENGINE_SYSTEM_STATUS_USER_CONFIRM_DOWNLAOD)
            {
                SWDOWNLOAD_TriggerLastSoftwareDownloadStatus();
            }

            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_RB_STATUS) ==
                ENGINE_SYSTEM_STATUS_RB_STATUS)
            {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                XTVREVIEWBUFFER_TriggerLastRBStateChangeStatus();
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
            }

            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_STREAM_SPEED_CHANGE_STATUS) ==
                ENGINE_SYSTEM_STATUS_STREAM_SPEED_CHANGE_STATUS)
            {
                STREAMSTATE_TriggerLastStreamSpeedChangeStatus();
            }
            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_SERVICE_LIST) ==
                ENGINE_SYSTEM_STATUS_SERVICE_LIST)
            { /* Send Service List Notification */
                DVBSIM_TriggerLastServiceListNotification();
            }

            if((status_payload->notification_mask & ENGINE_SYSTEM_STATUS_WATERMARK_EVENT) ==
                ENGINE_SYSTEM_STATUS_WATERMARK_EVENT)
            {
#ifdef ENABLED_WATER_MARKING_SUPPORT
            /*Send Last watermark event to EPG */
                VIDEOGUARD_TriggerLastWatermarkEvent();
#endif/* ENABLED_WATER_MARKING_SUPPORT */
            }
        }
        return OK;
    }

STATUS
    SYSTEM_URLTriggerNotification(_in_ UBYTE* url)
    {
        STATUS  status = STATUS_CONTINUE;

        EPGE_DBG(("SYSTEM_URLTriggerNotification: url: %s", url));

        if(NotifyITVLoadStatusHandler != NULL)
        {
            SYSTEM_ResetITVUrlTiggerPendingFlag();
            EPGE_DBG(("SYSTEM_URLTriggerNotification: notifying the EPG"));
            NotifyITVLoadStatusHandler(url);
            status = OK;
        }
        else
        {
            EPGE_DBG(("SYSTEM_URLTriggerNotification: callback not registered"));
            SYSTEM_SetITVUrlTiggerPendingFlag();
        }

        EPGE_DBG(("SYSTEM_URLTriggerNotification: return status: %u", status));

        return status;
    }

BOOLEAN
    SYSTEM_IsITVLaunchAllowed(UBYTE* url)
    {
        /* Initialise the variable to default before notifiying application */
        f_is_launch_allowed = TRUE;

        if (f_launch_confirmation_handler != NULL)
        {
            /* Notify application */
            f_launch_confirmation_handler(url);
        }

        /* if application defers, the application, launch, this vairable will
           be modified be calling ENGAPISystemSetLaunchConfirmationStatus */
        return f_is_launch_allowed;
    }

STATUS
    SYSTEM_MultiKeyHandler(_in_ ULONG keyComb)
    {
        EPGE_DBG(("SYSTEM_MultiKeyHandler: key combination: %u", keyComb));

        if(NotifyMultiKeyPressedHandler != NULL)
        {
            EPGE_DBG(("SYSTEM_MultiKeyHandler: notifying the EPG"));
            NotifyMultiKeyPressedHandler(keyComb);
        }
        else
        {
            EPGE_DBG(("SYSTEM_MultiKeyHandler: callback not registered"));
        }

#ifdef FEATURE_AUTO_STANDBY
        /* Need to send the REMOVE_WARNING notification to EPG, if auto standby state is AUTO_STANDBY_WARNING_STATE */
        ENGAPIAutoStandbyActionOnKeyPressed();
#endif /*FEATURE_AUTO_STANDBY*/

        return OK;
    }

/*Default handler for the keys*/
STATUS SYSTEM_KeyHandler(_in_ ULONG event, _in_ void *payload)
{
    OPERATING_MODES mode = NORMAL_MODE;
    STATUS status = STATUS_CONTINUE;
#ifdef ENABLE_FP_MONITORING
    BOOLEAN sanction_applied = FALSE;
#endif

    EPGE_ENTRY_DBG((" SYSTEM_KeyHandler"));
    EPGE_DBG((" SYSTEM_KeyHandler: event =  0x%X", event));
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "system: SYSTEM_KeyHandler event 0x:%X application_type :%d ",event, ENGAPIStatesGetApplicationType());
#endif

    switch (event)
    {
    case EV_IR_KEY_MUTE:
        APIGetSTBOperatingMode(&mode);

    #ifdef ENABLE_FP_MONITORING
        sanction_applied = ENGAPIFPMonitorIsSanctionApplied();
        EPGE_DBG((" SYSTEM_KeyHandler: sanction_applied = %d", sanction_applied));
    #endif
        if (mode == STANDBY_MODE
#ifdef ENABLE_FP_MONITORING
            || (TRUE == sanction_applied)
#endif
            )
        {
            status = OK;
        }
        else
        {
            status = STORAGE_VolumeMute();
        }
        break;

    case EV_IR_KEY_VOLUME_UP:
    case EV_IR_KEY_VOLUME_DN:
        APIGetSTBOperatingMode(&mode);

    #ifdef ENABLE_FP_MONITORING
        sanction_applied = ENGAPIFPMonitorIsSanctionApplied();
        EPGE_DBG((" SYSTEM_KeyHandler: sanction_applied = %d", sanction_applied));
    #endif
        if (mode == STANDBY_MODE
#ifdef ENABLE_FP_MONITORING
            || (TRUE == sanction_applied)
#endif
            )
        {
            status = OK;
        }
        else
        {
            status = STORAGE_VolumeChange(event == EV_IR_KEY_VOLUME_UP ? APP_KEY_UP : APP_KEY_DOWN);
        }
        break;

    case EV_IR_KEY_STANDBY:
    case EV_FP_KEY_STANDBY:
        status = StandbyHandler(event,payload);
        break;

    default:
        status = STATUS_CONTINUE;
        break;
    }

    EPGE_EXIT_DBG((" SYSTEM_KeyHandler "));
    return status;
}

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
STATUS SYSTEM_TeletextStatusHandler(_in_ ULONG event, _in_ void* payload)
{
    EPGE_DBG(("SYSTEM_TeletextStatusHandler"));
    if (NULL != NotifyTeletextStatusHandler)
    {
        EPGE_DBG(("SYSTEM_TeletextStatusHandler Listener callback"));
        /*As of now, the core will post event notification only for stop event
        * notification.*/
        NotifyTeletextStatusHandler(TTEXT_MAGAZINE_STOPPED);
    }
    return OK;
}
#endif

STATUS
    SYSTEM_NotifySTBResetRequest()
    {
        EPGE_DBG(("SYSTEM_NotifySTBResetRequest"));

        if(NotifyData2IRDHandler != NULL)
        {
            EPGE_DBG(("SYSTEM_NotifySTBResetRequest: notify EPG"));
            NotifyData2IRDHandler(DATA2IRD_STB_RESET_REQUEST);
        }
        else if(ENGAPIStatesGetApplicationType() != A_EPG)
        {
            f_reset_emm_received_flag=TRUE;          /* Will be queried by EPG while launch */
            EPGE_DBG(("SYSTEM_NotifySTBResetRequest: exit ITV to notify STB reset request: f_reset_emm_received_flag[%d]",f_reset_emm_received_flag));
            ApplicationExitInteractive();
        }
        return OK;
    }

STATUS SYSTEM_NotifySTBDiskFormatRequest()
{
    STATUS status = ERROR;
    EPGE_DBG(("SYSTEM_NotifySTBDiskFormatRequest"));

    if(NotifyData2IRDHandler != NULL)
    {
        EPGE_DBG(("SYSTEM_NotifySTBDiskFormatRequest: notify EPG"));
        NotifyData2IRDHandler(DATA2IRD_EPG_DISK_FORMAT_REQUEST);
        status = OK;
    }
    return status;
}

STATUS SYSTEM_NotifySTBFactoryResetRequest()
{
    STATUS status = ERROR;
    EPGE_DBG(("SYSTEM_NotifySTBFactoryResetRequest\n"));

    if(NotifyData2IRDHandler != NULL)
    {
        EPGE_DBG(("SYSTEM_NotifySTBFactoryResetRequest: notify EPG"));
        NotifyData2IRDHandler(DATA2IRD_EPG_FACTORY_RESET_REQUEST);
        status = OK;
    }
    return status;
}


#ifdef FEATURE_ENHANCED_KEY_HANDLING
/* Enhanced Key Handling */
STATUS
    SYSTEM_SetKeyEventMode(_in_ KEY_EVENT_MODE key_mode)
    {
        STATUS status = ERROR;

        EPGE_DBG(("SYSTEM_SetKeyEventMode"));

        status = APISetKeyEventMode(key_mode);

        EPGE_DBG(("SYSTEM_SetKeyEventMode: return status: %u", status));

        return status;
    }
#endif /* FEATURE_ENHANCED_KEY_HANDLING */


STATUS SYSTEM_MapDisplayModeTypeToDisplayFormatType(_in_ DisplayModeType  disp_mode_type,
            _out_ DisplayFormatType *pdisp_format_type)
{
    STATUS status = OK;

    switch(disp_mode_type)
    {
        case DISPLAY_MODE_HORIZ_EXPANSION:
              *pdisp_format_type = DISPLAY_FORMAT_FIT_TO_SCREEN;
        break;

        case DISPLAY_MODE_PILLARBOX:
              *pdisp_format_type = DISPLAY_FORMAT_PILLAR_BOX;
        break;
        case DISPLAY_MODE_VERT_PAN_SCAN:
              *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
        break;
        case DISPLAY_MODE_HORIZ_COMPRESSION:
              *pdisp_format_type = DISPLAY_FORMAT_FIT_TO_SCREEN;
        break;
        case DISPLAY_MODE_LETTERBOX:
              *pdisp_format_type = DISPLAY_FORMAT_LETTER_BOX;
        break;
        case DISPLAY_MODE_HORIZ_PAN_SCAN:
              *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
        break;
        case DISPLAY_MODE_PILLAR_BOX:
              *pdisp_format_type = DISPLAY_FORMAT_PILLAR_BOX;
        break;
        case DISPLAY_MODE_LETTER_BOX:
              *pdisp_format_type = DISPLAY_FORMAT_LETTER_BOX;
        break;
        case DISPLAY_MODE_CENTER_CUT:
              *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
        break;

        case DISPLAY_MODE_FIT_TO_SCREEN:
              *pdisp_format_type = DISPLAY_FORMAT_FIT_TO_SCREEN;
        break;

        default:
            status = ERROR;
        break;
    }

    return status;
}

STATUS SYSTEM_MapDisplayFormatTypeToCoreType(_in_ DisplayFormatType disp_format_type,
            _out_ DISPLAY_FORMAT *pcore_type)
{
    STATUS status = OK;

    switch(disp_format_type)
    {
        case DISPLAY_FORMAT_PASS_THROUGH:
              *pcore_type = DF_PASS_THROUGH;
        break;

        case DISPLAY_FORMAT_LETTER_BOX:
              *pcore_type = DF_LETTER_BOX;
        break;

        case DISPLAY_FORMAT_PILLAR_BOX:
              *pcore_type = DF_PILLAR_BOX;
        break;

        case DISPLAY_FORMAT_FIT_TO_SCREEN:
              *pcore_type = DF_FIT_TO_SCREEN;
        break;

        case DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT:
              *pcore_type = DF_CENTER_CUT_12_5_PERCENT;
        break;

        case DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT:
              *pcore_type = DF_CENTER_CUT_6_25_PERCENT;
        break;

        case DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT:
              *pcore_type = DF_CENTER_CUT_3_125_PERCENT;
        break;

        case DISPLAY_FORMAT_CENTER_CUT_14_9_AND_BLACK_BARS:
            *pcore_type = DF_CENTER_CUT_TO_14_9_AND_BLACK_BARS;
        break;

        default:
            status = ERROR;
        break;
    }

    return status;
}

STATUS SYSTEM_MapCoreTypeToDisplayFormatType(_in_ DISPLAY_FORMAT core_type,
            _out_ DisplayFormatType *pdisp_format_type)
{

    STATUS status = OK;

    switch(core_type)
    {

        case DF_PASS_THROUGH:
                *pdisp_format_type = DISPLAY_FORMAT_PASS_THROUGH;
        break;

        case DF_LETTER_BOX:
                *pdisp_format_type = DISPLAY_FORMAT_LETTER_BOX;
        break;

        case DF_PILLAR_BOX:
                *pdisp_format_type = DISPLAY_FORMAT_PILLAR_BOX;
        break;

        case DF_FIT_TO_SCREEN:
                *pdisp_format_type = DISPLAY_FORMAT_FIT_TO_SCREEN;
        break;

        case DF_CENTER_CUT_12_5_PERCENT:
                *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
        break;

        case DF_CENTER_CUT_6_25_PERCENT:
                *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT;
        break;
        case DF_CENTER_CUT_3_125_PERCENT:
                *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT;
        break;

        case DF_CENTER_CUT_TO_14_9_AND_BLACK_BARS:
            *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_14_9_AND_BLACK_BARS;
        break;

        default:
            status = ERROR;
        break;

    }

    return status;
}


STATUS SYSTEM_MapDisplayFormatTypeToDisplayModeType(_in_ TV_ASPECT_RATIOS aspect_ratio,
            _in_ DisplayFormatType disp_format_type,
            _out_ DisplayModeType *pdisp_mode_type)
{

    STATUS status = OK;

    switch(disp_format_type)
    {

        case DISPLAY_FORMAT_PASS_THROUGH:
            status = ERROR;
        break;

        case DISPLAY_FORMAT_LETTER_BOX:
                *pdisp_mode_type = DISPLAY_MODE_LETTERBOX;
        break;

        case DISPLAY_FORMAT_PILLAR_BOX:
                *pdisp_mode_type = DISPLAY_MODE_PILLARBOX;
        break;

        case DISPLAY_FORMAT_FIT_TO_SCREEN:
                if(aspect_ratio == TV_4_3)
                {
                    *pdisp_mode_type = DISPLAY_MODE_HORIZ_COMPRESSION;
                }
                else if(aspect_ratio == TV_16_9)
                {
                    *pdisp_mode_type = DISPLAY_MODE_HORIZ_EXPANSION;
                }
                else if(aspect_ratio == TV_ALL_RATIOS)
                {
                    status = ERROR;
                }

        break;

        case DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT:
        case DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT:
        case DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT:
                if(aspect_ratio == TV_4_3)
                {
                    *pdisp_mode_type = DISPLAY_MODE_HORIZ_PAN_SCAN;
                }
                else if(aspect_ratio == TV_16_9)
                {
                    *pdisp_mode_type = DISPLAY_MODE_VERT_PAN_SCAN;
                }
                else if(aspect_ratio == TV_ALL_RATIOS)
                {
                    status = ERROR;
                }

        break;

        default:
            status = ERROR;
        break;

    }

    return status;
}

STATUS SYSTEM_MapCoreTypeToDisplayModeType(_in_ TV_ASPECT_RATIOS aspect_ratio,
            _in_ DISPLAY_FORMAT disp_format_type,
            _out_ DisplayModeType *pdisp_mode_type)
{
    STATUS status = OK;

    switch(disp_format_type)
    {

        case DF_PASS_THROUGH:
            status = ERROR;
        break;

        case DF_LETTER_BOX:
                *pdisp_mode_type = DISPLAY_MODE_LETTERBOX;
        break;

        case DF_PILLAR_BOX:
                *pdisp_mode_type = DISPLAY_MODE_PILLARBOX;
        break;

        case DF_FIT_TO_SCREEN:
                if(aspect_ratio == TV_4_3)
                {
                    *pdisp_mode_type = DISPLAY_MODE_HORIZ_COMPRESSION;
                }
                else if(aspect_ratio == TV_16_9)
                {
                    *pdisp_mode_type = DISPLAY_MODE_HORIZ_EXPANSION;
                }
                else if(aspect_ratio == TV_ALL_RATIOS)
                {
                    status = ERROR;
                }
        break;

        case DF_CENTER_CUT_12_5_PERCENT:
        case DF_CENTER_CUT_6_25_PERCENT:
        case DF_CENTER_CUT_3_125_PERCENT:
                if(aspect_ratio == TV_4_3)
                {
                    *pdisp_mode_type =  DISPLAY_MODE_HORIZ_PAN_SCAN;
                }
                else if(aspect_ratio == TV_16_9)
                {
                    *pdisp_mode_type = DISPLAY_MODE_VERT_PAN_SCAN;
                }
                else if(aspect_ratio == TV_ALL_RATIOS)
                {
                    status = ERROR;
                }

        break;

        default:
            status = ERROR;
        break;

    }

    return status;
}

void SYSTEM_NotifySTBOperatingModeToOtherModules(OPERATING_MODES operating_mode)
{
#ifdef ENABLE_FP_MONITORING
    FP_MONITOR_EVENT_PAYLOAD fp_payload = {0};
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};

    if(EMS_RunLevelState_IsRunning())
    {
        msg.msg_class =E_EMS_SRV_CLASS_SERVICE_DYNAMIC_STB_EVENT;
        msg.type =E_EMS_SRV_MSG_CLASS_TYPE_DEVICE_MODE;
        msg.info.ems_dynamic_stb_event_info.stb_mode = operating_mode;
        EMS_MONITOR_SendMessage(&msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifdef FEATURE_AUTO_STANDBY
        /* notify the Auto standby module about the mode change */
        AUTOSTANDBY_StandbyModeHandler(operating_mode);
#endif

        /* notify the the Operatingmode change to UserMonitoring module */
        USERMONITORING_HandleStandby(operating_mode);
        XTVSIM_HandleStandby(operating_mode);

#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE) || defined(FEATURE_AUTO_FAVOURITES)
        /* notify the the Operatingmode change to Statistics Engine module */
        STATISTICS_ENGINE_HandleStandby(operating_mode);
#endif

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
        /* Upnp MediaRenderer Services has to be disabled in Stand-by as
         * because Renderer actions like play/tune cannot be allowd in STBY mode
         */
        UPNPCLIENT_ControlServices();
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_EPG_ADS
        EPGADS_HandleStandBy(operating_mode);
#endif

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
if(operating_mode == STANDBY_MODE)
{
    SDBM_API_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON_STANDBY);
}
#endif

#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
if(operating_mode == STANDBY_MODE)
{
    EPGE_DBG(("OWR_HandleUpdate :: OWR_UPDATE_TYPE_STANDBY"));
    OWR_HandleUpdate(OWR_UPDATE_TYPE_STANDBY);
}
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
if(operating_mode == STANDBY_MODE)
{
    CASERVICEMAPPING_CopyCompressFileToFFS();
}
#endif

#ifdef FEATURE_LUMINOSITY_CONTROL
        /* This controls the luminosity of the box when box is going to standby*/
        LUMINOSITY_Control();
#endif

#ifdef ALIGN_WITH_OVP
    if(NORMAL_MODE == operating_mode && TRUE == CLIENT_GetForceSyncConfig())
    {
        CloudSync_Perform_ForcedSync();
    }
#endif

#ifdef FEATURE_PERIODIC_REBOOT
        PeriodicReboot_HandleStandbyMode(operating_mode);
#endif

#ifdef ENABLE_FP_MONITORING
    /* Notify FP monitor to stop/restart timers based on standby mode */
    fp_payload.operating_mode = operating_mode;
    FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, &fp_payload);
#endif

}

/*************************************************************************/
/* Function:      SYSTEM_GetITVExitKeyBuffer                             */
/*                                                                       */
/* Description:   Get the ITV exit key buffer                            */
/*                                                                       */
/* Returns:       status OK or ERROR                                     */
/*                                                                       */
/* Parameters:                                                           */
/*              OUT key_buffer: The keys buffered during transition      */
/*              OUT size: Number of Keys buffered                        */
/*************************************************************************/

STATUS ENGAPISYSTEMGetITVExitKeyBuffer(ULONG** key_buffer, USHORT* size)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISYSTEMGetITVExitKeyBuffer"));
    EPGE_DBG(("ENGAPISYSTEMGetITVExitKeyBuffer: key_buffer: %p, size: %p", key_buffer, size));

    status = APPSTATE_GetBufferedKeyList(key_buffer, size);

    EPGE_DBG(("ENGAPISYSTEMGetITVExitKeyBuffer: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISYSTEMGetITVExitKeyBuffer"));

    return status;
}

/*************************************************************************/
/* Function:      SYSTEM_ClearITVExitKeyBuffer                           */
/*                                                                       */
/* Description:   Clear the ITV exit Key Buffer                          */
/*                                                                       */
/* Returns:       NONE                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              NONE                                                     */
/*************************************************************************/
void ENGAPISYSTEMClearITVExitKeyBuffer()
{
    EPGE_ENTRY_DBG(("ENGAPISYSTEMClearITVExitKeyBuffer"));
    EPGE_DBG(("ENGAPISYSTEMClearITVExitKeyBuffer"));

    APPSTATE_ClearITVExitKeyBuffer();

    EPGE_EXIT_DBG(("ENGAPISYSTEMClearITVExitKeyBuffer"));
}

/*******************************************************************************
 *
 *  Function Name : SYSTEM_GetITVExitKeyBufferSize
 *  Description   : Get the Buffer Size of Keys buffered during ITV transition.
 *
 *  Parameters    : OUT USHORT* size - the number of keys buffered as defined in client.h
 *  Changes       :
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/

STATUS ENGAPISYSTEMGetITVExitKeyBufferSize(USHORT* size)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISYSTEMGetITVExitKeyBufferSize"));
    EPGE_DBG(("ENGAPISYSTEMGetITVExitKeyBufferSize: size: %p", size));

    status = APPSTATE_GetITVKeyBufferSize(size);

    EPGE_DBG(("ENGAPISYSTEMGetITVExitKeyBufferSize: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISYSTEMGetITVExitKeyBufferSize"));

    return status;
}

void
    ENGAPISystemRegisterDeviceStatusHandler( _in_ DeviceStatusHandler handler)
    {
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterDeviceStatusHandler"));
    EPGE_DBG(("ENGAPISystemRegisterDeviceStatusHandler: handler: %p", handler));

    NotifyDeviceStatusHandler = handler;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterDeviceStatusHandler"));
    }

STATUS
    SYSTEM_DeviceStatusHandler( _in_ UBYTE device_type, _in_ UBYTE device_id,
                                _in_ UBYTE status_mode, _out_ ULONG current_status)
    {

        ENGINE_HDD_STATE app_hdd_state = ENGINE_HDD_STATE_NONE;

        EPGE_DBG(("SYSTEM_DeviceStatusHandler: dev type: %u, dev id: %u, mode: %u, current status: %u: ",
                                   device_type, device_id, status_mode, current_status));

        if (device_type == DEVICE_TYPE_LNB)
        {
            if(NotifyDeviceStatusHandler != NULL)
            {
                EPGE_DBG(("SYSTEM_DeviceStatusHandler: notifying EPG abt the LNB device status change"));
                f_lnb_overcurrent_state = current_status;
                NotifyDeviceStatusHandler(device_type, device_id, status_mode, current_status);
            }
        }
        else
        {
            StopHDDFailureNotificationTimer();

            if(NotifyDeviceStatusHandler != NULL)
            {
                EPGE_DBG(("SYSTEM_DeviceStatusHandler: notifying EPG abt the device status change"));
                NotifyDeviceStatusHandler(device_type, device_id, status_mode, current_status);
            }
            else
            {
                EPGE_DBG(("SYSTEM_DeviceStatusHandler: callback not registered"));
            }

            if ((device_type == DEVICE_TYPE_HDD) &&
                (device_id == CLIENT_GetHDDSpinDownDeviceID()))
            {
                app_hdd_state = GetAppHDDPowerState (current_status);
#ifdef FEATURE_PASSIVE_STANDBY
                PMM_HandleHDDState(app_hdd_state);
#endif
#ifdef FEATURE_HOUSEKEEPING
                HOUSEKEEPING_HandleHDDState(app_hdd_state);
#endif
            }
        }

        return OK;
    }

/* Update the current status of the device in the address passed */
STATUS
    ENGAPISystemGetDeviceStatus (_in_ UBYTE device_type,
                                _in_ UBYTE device_id,
                                _in_ UBYTE status_mode,
                                _out_ ULONG *current_status)
    {
        XSTATUS  xstatus = XSTATUS_ERROR;
        ULONG    ulong_device_type = (ULONG)device_type;
        ULONG    ulong_status_mode = (ULONG)status_mode;

        EPGE_ENTRY_DBG(("ENGAPISystemGetDeviceStatus"));
        EPGE_DBG(("ENGAPISystemGetDeviceStatus: device_type: %u, device_id: %u, status_mode: %u",
                                device_type, device_id, status_mode));

        if(current_status != NULL)
        {
            if ((ulong_device_type != DEVICE_TYPE_UNDEFINED) &&
                (ulong_status_mode == DEVICE_STATUS_MODE_THERMAL_STATE))
            {
                xstatus = APIGetDeviceTemperatureState(device_type,device_id,
                                                (TEMP_WARNING_STATES*) current_status);
            }
            else
            {
                switch(device_type)
                {
                    case DEVICE_TYPE_TUNER:
                        EPGE_DBG(("DEVICE_TYPE_TUNER is not supported"));
                        break;
                    case DEVICE_TYPE_LNB:
                        *current_status = f_lnb_overcurrent_state;
                        break;
                    case DEVICE_TYPE_PHONE:
                        EPGE_DBG(("DEVICE_TYPE_PHONE is not supported"));
                        break;
                    case DEVICE_TYPE_STB:
                        EPGE_DBG(("DEVICE_TYPE_STB is not supported"));
                        break;
                    case DEVICE_TYPE_HDD:
                        if(status_mode == DEVICE_STATUS_MODE_POWER_STATE)
                        {
                            xstatus = XTVSIM_GetHDDPowerState (device_id, current_status);
                        }
                        else if(status_mode == DEVICE_STATUS_MODE_FAILED_STATE)
                        {
                            xstatus = XTVSIM_GetHDDState(current_status);
                        }
                        else
                        {
                            EPGE_DBG(("HDD DEVICE MODE is not supported"));
                        }
                        break;
                    default:
                    EPGE_ERROR_DBG(("DEVICE type is not supported"));
                    break;
                }
            }
            EPGE_DBG(("ENGAPISystemGetDeviceStatus: current_status: %ld", *current_status));
        }

        EPGE_EXIT_DBG(("ENGAPISystemGetDeviceStatus"));

        return xstatus;
    }

STATUS ENGAPISystemGetInternalDiskFailureReason (_out_ USHORT *failure_reason)
{
    STATUS  status = ERROR;

    if(NULL != failure_reason)
    {
        if(XSTATUS_OK == XTVSIM_GetInternalHDDFailureReason (failure_reason))
        {
            status = OK;
        }
        else
        {
            EPGE_DBG(("ENGAPISystemGetInternalDiskFailureReason: get HDD failure reason failed"));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemBleep
 *  Description   : makes a beep sound
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK if successful , ERROR if otherwise
 *
 ******************************************************************************/
STATUS ENGAPISystemBleep(_in_ UBYTE duration)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemBleep"));
    EPGE_DBG(("ENGAPISystemBleep\n"));

    status = APIBleep(duration);

    EPGE_DBG(("ENGAPISystemBleep: Return status: %u\n", status));
    EPGE_EXIT_DBG(("ENGAPISystemBleep"));

    return status;
}

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER

/******************************************************************************
    Function    :   ENGAPISystemEnableDisplayTeletext

    Description :   Enable or disable the Teletext magazine player based on the teletext_on input

    Parameters  :   _in_ BOOLEAN teletext_on,

    Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/

STATUS
    ENGAPISYSTEMEnableDisplayTeletext(_in_ BOOLEAN teletext_on)
    {
    STATUS status   =   ERROR;
    TAG osd_tag     =   NULL;
    XCONNECTION xconn   =   XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("ENGAPISYSTEMEnableDisplayTeletext"));
    EPGE_DBG(("ENGAPISYSTEMEnableDisplayTeletext: teletext_on: %u", teletext_on));

        /* Currenlty teletext is applicable only for primary context */
        status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, NULL) ;

    EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo() Returned: status: %u", status));

    if(status == OK )
    {
        status = ENGAPIAppStateGetOSDTag(&osd_tag);
        EPGE_DBG(("ENGAPIAppStateGetOSDTag() Returned: status: %u", status));
        if(status == OK)
        {
            status = APIDisplayTeletext(teletext_on, osd_tag, xconn);
            EPGE_DBG(("ENGAPISYSTEMEnableDisplayTeletext: status of APIdisplayteletext = %u\n", status));
        }
    }

    EPGE_DBG(("ENGAPISYSTEMEnableDisplayTeletext: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISYSTEMEnableDisplayTeletext"));

    return status;
    }

/******************************************************************************
 *  Function    :   ENGAPISystemSetTeletextTransparencyLevel
 *
 *  Description :   Sets the transparency level for the teletext magazine player.
 *
 *  Parameters  :   _in_ UBYTE transparencyLevel
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/

STATUS
    ENGAPISYSTEMSetTeletextTransparencyLevel(_in_ UBYTE transparencyLevel)
    {
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISYSTEMSetTeletextTransparencyLevel"));
    EPGE_DBG(("ENGAPISYSTEMSetTeletextTransparencyLevel: transparencyLevel: %u", transparencyLevel));

    status = APISetTeletextTransparencyLevel(transparencyLevel);

    EPGE_DBG(("ENGAPISYSTEMSetTeletextTransparencyLevel: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISYSTEMSetTeletextTransparencyLevel"));

    return status;
    }

/******************************************************************************
    Function    :   ENGAPISystemSendTeletextKey

    Description :   Sends the key to the teletext magazine player.

    Parameters  :   _in_ ULONG keyToSend

    Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/

STATUS
    ENGAPISYSTEMSendTeletextKey(_in_ ULONG keyToSend)
    {
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISYSTEMSendTeletextKey"));
    EPGE_DBG(("ENGAPISYSTEMSendTeletextKey: keyToSend: %u", keyToSend));

    status = APISendTeletextKey(keyToSend);

    EPGE_DBG(("ENGAPISYSTEMSendTeletextKey: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISYSTEMSendTeletextKey"));

        return status;
    }

void ENGAPISystemRegisterTeletextNotificationHandler(_in_ TeletextNotificationHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterTeletextNotificationHandler"));
    NotifyTeletextStatusHandler = handler;
    EPGE_DBG(("ENGAPISystemRegisterTeletextNotificationHandler [0x%x]", handler));
    EPGE_EXIT_DBG(("ENGAPISystemRegisterTeletextNotificationHandler"));
}
#endif /* FEATURE_TELETEXT_MAGAZINE_DECODER */

STATUS
    ENGAPISYSTEMSetDigitalMuteStatus (_in_ BOOLEAN digital_mute)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISYSTEMSetDigitalMuteStatus"));
    EPGE_DBG(("ENGAPISYSTEMSetDigitalMuteStatus: digital_mute: %u", digital_mute));

    status = APISetDigitalMuteStatus(digital_mute);

    EPGE_DBG(("ENGAPISYSTEMSetDigitalMuteStatus: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISYSTEMSetDigitalMuteStatus"));

    return status;
}


STATUS
    ENGAPISYSTEMGetDigitalMuteStatus (_out_ BOOLEAN *digital_mute)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISYSTEMGetDigitalMuteStatus"));
    EPGE_DBG(("ENGAPISYSTEMGetDigitalMuteStatus: digital_mute: %p", digital_mute));

    status = APIGetDigitalMuteStatus(digital_mute);

    EPGE_DBG(("ENGAPISYSTEMGetDigitalMuteStatus: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISYSTEMGetDigitalMuteStatus"));

    return status;
}

STATUS ENGAPISYSTEMSetTransientDisplayFormat (_in_ UBYTE display_mode)
{
    STATUS status = ERROR;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    int i=0;
    DisplayFormatType disp_format_type;
    NVRAM_GENERAL_SETTINGS nvramData;
    TV_ASPECT_RATIOS aspect_ratio;

    EPGE_ENTRY_DBG((" ENGAPISYSTEMSetTransientDisplayFormat "));
    EPGE_DBG(("ENGAPISYSTEMSetTransientDisplayFormat: display_mode: %d", display_mode));


    status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);
    if(status == OK)
    {
        status = STORAGE_GetGeneralSettings(&nvramData);

        if(status == OK)
        {
            aspect_ratio = (TV_ASPECT_RATIOS) ( nvramData.display_type >> ASPECT_RATIO_SHIFT );

            if( (display_mode) < DISPLAY_MODE_LAST_VALUE )
            {
                status = SYSTEM_MapDisplayModeTypeToDisplayFormatType((DisplayModeType)display_mode,&disp_format_type);
            }
            else
            {
                disp_format_type = (DisplayFormatType) display_mode;
            }


            if(status == OK)
            {
                for(i=0;i<video_output_groups.num_video_out_groups;i++)
                {
                    if(video_output_groups.video_out_group[i].video_out_group_type == STANDARD_DEFINITION)
                    {

                        status =  ENGAPISystemSetTransientAspectRatioDisplayFormat(video_output_groups.video_out_group[i].video_out_group_id,
                                aspect_ratio,disp_format_type,OVERRIDE_CURRENT_SERVICE);
                        if(status != OK)
                        {
                            EPGE_ERROR_DBG(("ENGAPIHIDEFSetAspectRatioDisplayFormat: ENGAPISystemSetTransientAspectRatioDisplayFormat failed status = %u", status));

                        }

                        break;

                    }
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPISYSTEMSetTransientDisplayFormat: SYSTEM_MapDisplayFormatTypeToCoreType failed status = %u", status));
            }


        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISYSTEMSetTransientDisplayFormat: STORAGE_GetGeneralSettings failed status = %u", status));
        }

    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISYSTEMSetTransientDisplayFormat: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
    }

    EPGE_EXIT_DBG((" ENGAPISYSTEMSetTransientDisplayFormat Return status = %u",status));
    return status ;
}

STATUS ENGAPISYSTEMGetTransientDisplayFormat (_out_ UBYTE *pdisplay_mode)
{
    STATUS status = ERROR;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    int i=0;
    DISPLAY_FORMAT core_type;
    TV_ASPECT_RATIOS aspect_ratio;
    DisplayModeType display_mode_type = 0;

    EPGE_ENTRY_DBG((" ENGAPISYSTEMGetTransientDisplayFormat "));
    EPGE_DBG(("ENGAPISYSTEMGetTransientDisplayFormat: pdisplay_mode: %p", pdisplay_mode));

    if(pdisplay_mode != NULL)
    {
        status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

        if(status == OK)
        {
            for(i=0;i<video_output_groups.num_video_out_groups;i++)
            {
                if(video_output_groups.video_out_group[i].video_out_group_type == STANDARD_DEFINITION)
                {
                    status =  APIGetCurrentDisplayFormat(video_output_groups.video_out_group[i].video_out_group_id,
                    &aspect_ratio,&core_type);

                    if(status != OK)
    {
                        EPGE_ERROR_DBG(("ENGAPISYSTEMGetTransientDisplayFormat: APIGetCurrentDisplayFormat failed status = %u", status));
    }

                    break;
                }
            }


            if(status  == OK)
            {
                if(aspect_ratio != TV_ALL_RATIOS)
                {
            status =    SYSTEM_MapCoreTypeToDisplayModeType(aspect_ratio,core_type,&display_mode_type);
            if(status == OK)
            {
                *pdisplay_mode = (UBYTE)display_mode_type;

                }
            }
                else
                {
                    status = ERROR;
                    /* If aspect ratio is TV_ALL_RATIOS , then it is a pass through mode and hence core does not
                        apply any display format settings , since APIGetCurrentDisplayFormat() returns both aspect ratio
                        and display format it cannot return any error. Also EPGE cannot map core type to DisplayModeType when
                        aspect ratio is TV_ALL_RATIOS
                    */
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISYSTEMGetTransientDisplayFormat: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
        }

    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISYSTEMGetTransientDisplayFormat: Invalid argument passed "));
    }

    EPGE_EXIT_DBG((" ENGAPISYSTEMGetTransientDisplayFormat Return status = %u",status));

    return status ;
}

#ifdef FEATURE_AUTO_STANDBY
STATUS ENGAPISYSTEMIsCurrentTimeInAutoStandbyOperatingPeriod(_out_ BOOLEAN *in_range)
{
    STATUS status = ERROR;

    if (NULL!= in_range)
    {
        status = ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod(in_range);
    }

    return status;
}
#endif /* FEATURE_AUTO_STANDBY */

#ifdef FEATURE_THERMAL_SHUTDOWN

#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
STATUS ENGAPISYSTEMGetCPUandHDDTemperature(ULONG *p_cpu_temp, ULONG *p_hdd_temp)
{
    STATUS status = ERROR;

    if ((NULL!= p_cpu_temp) && (NULL != p_hdd_temp))
    {
        status = GetCPUandHDDTemperature(p_cpu_temp,p_hdd_temp);
    }

    return status;
}
#endif

/* Temperature state change handler */
STATUS
    SYSTEM_TemperatureHandler(_in_ ULONG event, _in_ void* payload)
    {
        PL_TEMPERATURE_WARNING *temp_pl = (PL_TEMPERATURE_WARNING *)payload;
        XSTATUS xstatus = XSTATUS_ERROR;
        STATUS status = ERROR;

        f_thermal_state_timer_info.stb_reset_delay = 0;

        EPGE_DBG(("SYSTEM_TemperatureHandler: event: %ld, payload: %p", event, payload));

        if (payload != NULL)
        {
            EPGE_DBG(("SYSTEM_TemperatureHandler : warning mode = %d", temp_pl->temperature_warning));

            f_thermal_state_timer_info.stb_reset_delay =
                                    CLIENT_GetThermalShutdownDelay();
            f_thermal_state_timer_info.thermal_state = temp_pl->temperature_warning;

            if (!((f_thermal_state_timer_info.stb_reset_delay == 0) &&
                (temp_pl->temperature_warning == TEMP_SHUTDOWN)))
            {
#ifdef ENABLE_THERMAL_NOTIFICATION_WITH_CMAF_2_0
                if (ENGAPIStatesGetApplicationType() == A_ITV && (temp_pl->temperature_warning == TEMP_SHUTDOWN))
                {
                    EPGE_DBG(("SYSTEM_TemperatureHandler: exiting ITV to notify"
                        " the device temperature status change"));
                    /* ITV is running, exit it and reload EPG */
                    ENGAPIAppStateSetLastITVExitEvent(event);
                    ENGAPIAppStateSetLastITVExitDeviceStatus(temp_pl,
                                                   (UBYTE)(DEVICE_STATUS_MODE_THERMAL_STATE));
                    ApplicationExitInteractive();

                }
                if (NotifyDeviceStatusHandler != NULL)
                {
                   EPGE_DBG(("SYSTEM_TemperatureHandler: notifying the"
                                  " EPG abt device temperature status change"));

                   /* Notify the EPG about the thermal state change */
                   NotifyDeviceStatusHandler(temp_pl->device_type,
                                            temp_pl->device_number,
                                            DEVICE_STATUS_MODE_THERMAL_STATE,
                                            temp_pl->temperature_warning);
                }
                else
                {
                    EPGE_DBG(("SYSTEM_TemperatureHandler: callback not"
                              " registred to notify the device temperature status change"));
                    f_thermal_state_timer_info.stb_reset_delay = 0;
                }
#else
                if (ENGAPIStatesGetApplicationType() == A_EPG)
                {
                    if (NotifyDeviceStatusHandler != NULL)
                    {
                        EPGE_DBG(("SYSTEM_TemperatureHandler: notifying the"
                            " EPG abt device temperature status change"));

                        /* Notify the EPG about the thermal state change */
                        NotifyDeviceStatusHandler(temp_pl->device_type,
                                            temp_pl->device_number,
                                            DEVICE_STATUS_MODE_THERMAL_STATE,
                                            temp_pl->temperature_warning);
                    }
                    else
                    {
                        EPGE_DBG(("SYSTEM_TemperatureHandler: callback not"
                    " registred to notify the device temperature status change"));
                        f_thermal_state_timer_info.stb_reset_delay = 0;
                    }
                }
                else
                {
                    EPGE_DBG(("SYSTEM_TemperatureHandler: exiting ITV to notify"
                        " the device temperature status change"));
                    /* ITV is running, exit it and reload EPG */
                    ENGAPIAppStateSetLastITVExitEvent(event);
                    ENGAPIAppStateSetLastITVExitDeviceStatus(temp_pl,
                                                   (UBYTE)(DEVICE_STATUS_MODE_THERMAL_STATE));
                    ApplicationExitInteractive();
                }
#endif
            }

            if (temp_pl->temperature_warning == TEMP_SHUTDOWN)
            {
                EPGE_DBG(("SYSTEM_TemperatureHandler: Shutting down the XTV"));
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
                /* if the device type is device board ie CPU device type and has valid temperature threshold value
                    update the flag to True as box should move to passive standby due to CPU heating up*/
                    if((temp_pl->device_type == DEVICE_BOARD) && (temp_pl->cpu_temperature != INVALID_TEMPERATURE))
                    {
                        EPGE_DBG(("SYSTEM_TemperatureHandler: CPU Thermal Shutdown, move to Passive Stand by mode"));
                        /*Standby is not required on thermal shutdown case for SkyMexico.*/
#ifndef DISABLE_STANDBY_MODE_ON_THERMAL_SHUTDOWN
                        cpu_thermal_shutdown_standby_flag = TRUE;
#endif
                    }
#endif

                xstatus = ENGAPIStreamEnableStreams(XFALSE,
                                    E_XREC_WARN_REASON_THERMAL_SHUTDOWN,
                                    XPVR_ENABLED_TYPE_ALL);
#ifdef FEATURE_CONTENT_STREAMING
                STREAMSTATE_DisableAllContentStreaming(PLAYER_ERROR_REASON_THERMAL_SHUTDOWN);
#endif /* FEATURE_CONTENT_STREAMING */

#ifdef FEATURE_SYNC_AND_GO
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
                PPM_REQUESTOR_Execute_SessionDestroy(PPM_API_SESSION_STOP_OPTION_THERMAL_SHUTDOWN);
#else
                SESSION_DestroyAllSession(E_TRANSFER_MEDIA_SESSION,
                E_SESSION_DESTROY_ON_THERMAL_SHUTDOWN);
#endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */
#endif /* FEATURE_SYNC_AND_GO */
                if (xstatus != X_OK)
                {
                    EPGE_ERROR_DBG(("ENGAPIStreamEnableStreams : Recording stop failed"));
                    EPGE_DBG(("SYSTEM_TemperatureHandler: Reseting STB"));

                    status = ThermalShutdownTimer(f_thermal_state_timer_info.stb_reset_delay);

                    if (status != OK)
                    { APIResetSTB(); }
                }
            }

        }

        return OK;
    }

/*Shutdown the XTV and Resets the STB*/
static void ResetSTBOnThermalShutdown(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;

    if (f_thermal_state_timer_info.thermal_state == TEMP_SHUTDOWN)
    {
        EPGE_DBG(("ResetSTBOnThermalShutdown: Shutting down XTV"));
        xstatus = XUTIL_XTV_Term();

        if (xstatus != X_OK)
        {
            EPGE_ERROR_DBG(("XUTIL_XTV_Term : XTV shutdown failed"));
        }

        if (f_thermal_state_timer_info.stb_reset_delay == 0)
        {
            EPGE_DBG(("ResetSTBOnThermalShutdown: Reseting STB"));
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
            if(cpu_thermal_shutdown_standby_flag == TRUE)
            {
                EPGE_DBG(("SYSTEM_TemperatureHandler: CPU Thermal Shutdown, move to Passive Stand by mode with no delay"));
                ENGAPISystemSetSTBOperatingMode(STANDBY_MODE);
            }
            else
            {
#endif
            APIResetSTB();
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
            }
#endif
        }
        else
        {
            status = ThermalShutdownTimer(f_thermal_state_timer_info.stb_reset_delay);
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
            if(cpu_thermal_shutdown_standby_flag == TRUE)
            {
                EPGE_DBG(("SYSTEM_TemperatureHandler: CPU Thermal Shutdown, move to Passive Stand by mode with delay"));
                ENGAPISystemSetSTBOperatingMode(STANDBY_MODE);
             }
            else
            {
#endif
            if (status != OK)
            {APIResetSTB();}
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
            }
#endif
        }
    }
}

/*
 * starts the timer for resetting the STB.
 */
static STATUS
    ThermalShutdownTimer(ULONG time_duration)
    {
        STATUS status = ERROR;
        TIMEUTIL_TIMER *shutdown_timer =
                &(f_thermal_state_timer_info.thermal_shutdown_timer);

        EPGE_DBG(("ThermalShutdownTimer: time_duration: %u", time_duration));

        /* clears the existing timer before starting new timer*/
        TIMEUTIL_ClearTimer(shutdown_timer);

        shutdown_timer->delay = time_duration;
        shutdown_timer->timer_proc = ThermalShutdown_Timer_Callback;
        shutdown_timer->userdata = NULL;
        status = TIMEUTIL_SetTimer(shutdown_timer);

        EPGE_DBG(("ThermalShutdownTimer: Return status: %u", status));

        return status;
    }

/* Shutdown the box after the specified time elapsed */
static STATUS
    ThermalShutdown_Timer_Callback(TIMEUTIL_TIMER *timer)
    {
        EPGE_DBG(("ThermalShutdown_Timer_Callback: Reseting STB"));
        APIResetSTB();

        return OK;
    }
#endif /* FEATURE_THERMAL_SHUTDOWN */

#ifdef FEATURE_CALLER_ID_SUPPORT
void
    ENGAPISystemRegisterCallerIDDetailsNotificationHandler( _in_ CallerIDDetailsNotificationHandler handler)
    {
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterCallerIDDetailsNotificationHandler"));
    EPGE_DBG(("ENGAPISystemRegisterCallerIDDetailsNotificationHandler: handler: %p", handler));

    NotifyCallerIDHandler = handler;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterCallerIDDetailsNotificationHandler"));
    }

void
    ENGAPISystemRegisterModemLineStatusNotificationHandler( _in_ ModemLineStatusNotificationHandler handler)
    {
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterModemLineStatusNotificationHandler"));
    EPGE_DBG(("ENGAPISystemRegisterModemLineStatusNotificationHandler: handler: %p", handler));

    NotifyModemStatusChangeHandler = handler;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterModemLineStatusNotificationHandler"));
    }

/****************************************************************************
 * Function:     ENGAPISystemGetCallerIDDetails
 *
 * Description:  Get CallerID Details
 *
 * Returns:
 *                  OK    -- On Success
 *                  ERROR -- On Failure
 *
 * Parameters:   _in_ SYSTEM_CALLER_ID_DETAILS **caller_id_details
 ****************************************************************************/
STATUS
    ENGAPISystemGetCallerIDDetails(_in_ SYSTEM_CALLER_ID_DETAILS **caller_id_details)
{
    STATUS              status                  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetCallerIDDetails"));

    EPGE_DBG(("ENGAPISystemGetCallerIDDetails: caller_id_details: %p", caller_id_details));

    if(caller_id_details != NULL)
    {
        *caller_id_details = &f_caller_id_details;
        status = OK;
    }

    EPGE_DBG(("ENGAPISystemGetCallerIDDetails: Return status: %d", status));
    EPGE_EXIT_DBG(("ENGAPISystemGetCallerIDDetails"));

    return status;
}

/****************************************************************************
 * Function:     ENGAPISystemGetModemLineStatusInfo
 *
 * Description:  Get Modem Line Status Information
 *
 * Returns:
 *                  OK    -- On Success
 *                  ERROR -- On Failure
 *
 * Parameters: _in_ SYSTEM_MODEM_LINE_STATUS_CHANGE **modem_line_status_info
 ****************************************************************************/
STATUS
    ENGAPISystemGetModemLineStatusInfo(_in_ SYSTEM_MODEM_LINE_STATUS_CHANGE **modem_line_status_info)
{
    STATUS              status                  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetModemLineStatusInfo"));
    EPGE_DBG(("ENGAPISystemGetModemLineStatusInfo: modem_line_status_info: %p", modem_line_status_info));

    if(modem_line_status_info != NULL)
    {
        *modem_line_status_info = &f_modem_line_status_info;
        status = OK;
    }

    EPGE_DBG(("ENGAPISystemGetModemLineStatusInfo: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISystemGetModemLineStatusInfo"));

    return status;
}

/******************************************************************************
 *  Function    :   SYSTEM_CallerIDHandler
 *
 *  Description :
 *
 *  Parameters  :   _in_ ULONG event - event id
 *                  _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    SYSTEM_CallerIDHandler(_in_ ULONG event, _in_ void* payload)
    {
    STATUS status           = OK;
    UBYTE duration = 0;
    PL_CALLER_ID_DETAILS *temp_pl = (PL_CALLER_ID_DETAILS *)payload;

    EPGE_ENTRY_DBG(("SYSTEM_CallerIDHandler"));
    EPGE_DBG(("SYSTEM_CallerIDHandler:Handle event = %u, payload = %p",event, payload));

    ENGAPIStorageGetCallerIDDuration(&duration);
    if(payload != NULL && duration>0)
    {
        f_caller_id_details.session_tag =(ULONG)temp_pl->session_tag;
        f_caller_id_details.message_time.mutc= (ULONG)temp_pl->message_time.mutc;
        f_caller_id_details.message_time.mjd  = (USHORT)temp_pl->message_time.mjd;
        f_caller_id_details.flags= (UBYTE)temp_pl->flags;
        memcpy( (void *)&(f_caller_id_details.name),(const void *)temp_pl->name, MAX_CALLER_ID_NAME_SIZE);
        convertPackNumberToAscii((UBYTE*)&(temp_pl->number),(UBYTE*)&(f_caller_id_details.number),(UBYTE)MAX_CALLER_ID_NUMBER_SIZE);

        if(NotifyCallerIDHandler != NULL)
        {
            EPGE_DBG(("SYSTEM_CallerIDHandler: notifying the EPG abt the caller ID"));
            status = NotifyCallerIDHandler();
        }
        else
        {
            EPGE_DBG(("SYSTEM_CallerIDHandler: callback not registred to notify the caller ID"));
        }

        EPGE_DBG(("SYSTEM_CallerIDHandler:session_tag = %x\tflags = %x\tNumber= %s",f_caller_id_details.session_tag
                                                                                ,f_caller_id_details.flags,
                                                                                f_caller_id_details.number));
    }

    EPGE_DBG(("SYSTEM_CallerIDHandler: Return status %u", status));
    EPGE_EXIT_DBG(("SYSTEM_CallerIDHandler"));

    return status;
    }

/******************************************************************************
 *  Function    :   SYSTEM_MoedmStatusChangeHandler
 *
 *  Description :
 *
 *  Parameters  :   _in_ ULONG event - event id
 *                  _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    SYSTEM_MoedmStatusChangeHandler(_in_ ULONG event, _in_ void* payload)
    {
        STATUS status           = OK;
        PL_MODEM_LINE_STATUS_CHANGE *temp_pl = (PL_MODEM_LINE_STATUS_CHANGE *)payload;
        UBYTE duration = 0;

        EPGE_ENTRY_DBG(("SYSTEM_MoedmStatusChangeHandler"));
        EPGE_DBG(("SYSTEM_MoedmStatusChangeHandler:Handle event = %p, payload: %p",event, payload));

        if(payload != NULL)
        {
                ENGAPIStorageGetCallerIDDuration(&duration);
             if(duration>0)
             {
                f_modem_line_status_info.line_status = (MODEM_LINE_STATE) temp_pl->line_status;
                f_modem_line_status_info.session_tag = (ULONG) temp_pl->session_tag;

                if(NotifyModemStatusChangeHandler != NULL)
                {
                    EPGE_DBG(("SYSTEM_MoedmStatusChangeHandler: notifying the EPG abt the modem state change"));
                    status = NotifyModemStatusChangeHandler();
                }
                else
                {
                    EPGE_DBG(("SYSTEM_MoedmStatusChangeHandler: callback not registered"));
                }
                EPGE_DBG(("SYSTEM_MoedmStatusChangeHandler:session_tag = %x\tLine Status = %x",f_modem_line_status_info.session_tag
                                                                                         ,f_modem_line_status_info.line_status));
             }

            if(temp_pl->line_status != MODEM_INCOMING_RINGING)
            {
                            /* Call Answered/Ring Terminated... Reset Gloabl CallerID Data */
                memset(&f_modem_line_status_info,0,sizeof(SYSTEM_MODEM_LINE_STATUS_CHANGE));
                memset(&f_caller_id_details,0,sizeof(SYSTEM_CALLER_ID_DETAILS));
            }
        }

        EPGE_DBG(("SYSTEM_MoedmStatusChangeHandler: Return status %u", status));
        EPGE_EXIT_DBG(("SYSTEM_MoedmStatusChangeHandler"));

        return status;
    }
#endif /* FEATURE_CALLER_ID_SUPPORT */

STATUS
    ENGAPISystemGetDeviceTemperature (_in_ UBYTE device_type,
                                _in_ UBYTE device_id,
                                _out_ ULONG *current_temperature)
    {
        STATUS              status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPISystemGetDeviceTemperature"));

        /* Map the device number as Core expects */
        switch(device_id)
        {
            case E_DEVICEMAN_DEVICE_DISK1:
                status = APIGetDeviceTemperature(
                                (API_DEVICE_TYPE) device_type,
                                DEVICE_NUMBER_0,
                                (API_DEVICE_TEMPERATURE *)current_temperature);
                break;
            default:
                EPGE_ERROR_DBG(("DEVICE ID is not supported, id %d", device_id));
                break;
        }

        EPGE_DBG(("ENGAPISystemGetDeviceTemperature: Return status %u", status));
        EPGE_EXIT_DBG(("ENGAPISystemGetDeviceTemperature"));

        return status;
    }

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemInitiateSoftwareDownload
 *  Description   : resets the STB and updates the software
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK if successful , ERROR if otherwise
 *
 ******************************************************************************/

STATUS ENGAPISystemInitiateSoftwareDownload(USHORT download_type )
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemInitiateSoftwareDownload"));
    EPGE_DBG(("ENGAPISystemInitiateSoftwareDownload: download_type: %u", download_type));

    status = APIInitiateManualDownload((SW_DWLD_TYPE)download_type,DLD_ANY_AVAILABLE_VERSION);

    EPGE_DBG(("ENGAPISystemInitiateSoftwareDownload: Return status %u", status));
    EPGE_EXIT_DBG(("ENGAPISystemInitiateSoftwareDownload"));

    return status;
}

/******************************************************************************
 *  Function    :   SYSTEM_SoftwareDownloadHandler
 *
 *  Description :
 *
 *  Parameters  :   _in_ ULONG event - event id
 *                  _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    SYSTEM_SoftwareDownloadHandler(_in_ ULONG event, _in_ void* payload)
    {
        STATUS status           = OK;

        EPGE_ENTRY_DBG(("SYSTEM_SoftwareDownloadHandler"));
        EPGE_DBG(("SYSTEM_SoftwareDownloadHandler:Handle event = %u, payload: %p",event, payload));

        if(NotifySoftwareDownloadHandler != NULL)
        {
            NotifySoftwareDownloadHandler();
        }

        EPGE_DBG(("SYSTEM_SoftwareDownloadHandler: Return status: %u", status));
        EPGE_EXIT_DBG(("SYSTEM_SoftwareDownloadHandler"));

        return status;
    }

void
    ENGAPISystemRegisterSoftwareDownloadHandler( _in_ SoftwareDownloadHandler handler)
    {
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterSoftwareDownloadHandler"));
    EPGE_DBG(("ENGAPISystemRegisterSoftwareDownloadHandler: handler: %p", handler));

    NotifySoftwareDownloadHandler = handler;

    EPGE_EXIT_DBG(("ENGAPISystemRegisterSoftwareDownloadHandler"));
    }

STATUS
    ENGAPISystemGetSoftwareVersionOnAir(UBYTE *version_string)
{
    USHORT  network_id = 0 ;
    USHORT  desc_byte_processed = 0 ;
    USHORT  dwld_sw_version = 0 ;
    USHORT  desc_len    = LINK_DESC_DATA_MAX_SIZE ;
    UBYTE  *desc_buff = NULL;
    SERVICE_REF linkage_service = {0};
    STB_IDENTITY identity = {0}     ;
    STATUS status = ERROR;
    BOOLEAN version_found = FALSE;


    EPGE_ENTRY_DBG(("ENGAPISystemGetSoftwareVersionOnAir"));
    EPGE_DBG(("ENGAPISystemGetSoftwareVersionOnAir: verstion_string: %p", version_string));

    status = ENGAPIStorageGetNetworkId(&network_id);
    EPGE_DBG(("ENGAPIStorageGetNetworkId() returned: status: %u, network id: %u", status, network_id));

    status |= APIEnquireSTBIdentity(&identity);
    EPGE_DBG(("APIEnquireSTBIdentity() returned: status: %u", status));

    if(status == OK)
    {
        desc_buff = (UBYTE *)APIMalloc(LINK_DESC_DATA_MAX_SIZE);
        if(desc_buff != NULL )
        {
            status = APIGetNITLinkageDescriptor(network_id, DWLD_LINKAGE_TYPE, desc_buff, &desc_len, &linkage_service);
            EPGE_DBG(("APIGetNITLinkageDescriptor() returned: status: %u", status));

            if(status == OK)
            {
                /*atleast there should be LINK_DATA_SIZE bytes that is yet to be processed. */
                while( desc_byte_processed <= (desc_len - LINK_DATA_SIZE))
                {
                    /*Make sure manufacturer_id, model_id & hardware_id present in linkage descriptor data
                        match with the values present in linkage descriptor.
                    */
                    /*
                        Linkage descriptor data
                            manufacturer_id - uimsbf (2 bytes)
                                    zero byte : 8 bits.
                                    manufacturer ID : 8 bits

                            version_id  - uimsbf (8 bytes)
                                    zero byte : 8 bits
                                    model ID : 8
                                    zero byte : 8
                                    hardware ID : 8
                                    compression type : 3
                                    zero bytes : 13
                                    download version number : 16
                            transaction_id - uimsbf (4 bytes)
                            start_time - bslbf (5 bytes)
                    */
                    if ( ( identity.manufacturer_id == desc_buff [desc_byte_processed + 1] ) &&
                         ( identity.model_id == desc_buff [desc_byte_processed + 3]) &&
                         ( identity.hardware_id == desc_buff [desc_byte_processed + 5] ))
                    {
                        /*Take latest available software version */
                        /* 2 bytes from desc_buff needs to be taken and filled in for download version. */
                        if ( dwld_sw_version < (( desc_buff [desc_byte_processed + 8]<<8 )| desc_buff [desc_byte_processed + 9] ))
                        {
                            dwld_sw_version = ( desc_buff [desc_byte_processed + 8]<<8 )| desc_buff [desc_byte_processed + 9];
                            version_found = TRUE;
                        }
                    }
                    desc_byte_processed += LINK_DATA_SIZE;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPISystemGetSoftwareVersionOnAir- NITLinkage Descriptor couldnt be retrieved."));
            }
            APIFree(desc_buff);
        }
        else
        {
            EPGE_FATAL_DBG(("ENGAPISystemGetSoftwareVersionOnAir: APIMalloc() failed for size: %u", LINK_DESC_DATA_MAX_SIZE));
        }
    }
    if(version_found == FALSE)
    {
        status = ERROR;
    }
    else
    {
        APPBASE_Itoa( dwld_sw_version, version_string, HEXA_BASE);
    }

    EPGE_DBG(("ENGAPISystemGetSoftwareVersionOnAir:Return status = %d",status));
    EPGE_EXIT_DBG(("ENGAPISystemGetSoftwareVersionOnAir"));

    return status;
}


/******************************************************************************
 *  Function    :   ENGAPISystemGetProxyServer
 *
 *  Description : Function to get proxy server ip...
 *
 *  Parameters  :   _out_ ENG_PROXY_SETTING *proxy_setting - proxy server info
 *
 *  Returns     :   OK on success, ERROR if an error occurred .
 ****************************************************************************/

STATUS ENGAPISystemGetProxyServerSetting(_out_ ENG_PROXY_SETTING *proxy_setting)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemGetProxyServerSetting"));
    if(proxy_setting == NULL)
    {
        status = ERROR;
    }
    else
    {
        PROXY_SERVER proxy_info = {{0}} ;
        CLIENT_ConfigureProxyserver(&proxy_info);
        if(proxy_info.server_domain[0] == '\0')
        {
            status = ERROR;
        }
        else
        {
            APIStrCpy(proxy_setting->server_domain,proxy_info.server_domain);
            proxy_setting->secure_port = proxy_info.secure_port;
            proxy_setting->port = proxy_info.port;
        }

    }
    EPGE_EXIT_DBG(("ENGAPISystemGetProxyServerSetting status : %d",status));
    return status;
}

/*ULive00785683 : EPG will set the OSD state in order to stop the Finger print timer
and reset to start the timer so that the finger print will be displayed for its full
scheduled time*/
void ENGAPISystemSetFullScreenOSDState(_in_ BOOLEAN state)
{
    EPGE_ENTRY_DBG(("ENGAPISystemSetFullScreenOSDState"));
    EPGE_DBG(("ENGAPISystemSetFullScreenOSDState: Full Screen OSD state[%d]",state));
    APISetCoreConfigParam(FULL_SCREEN_OSD_STATE, (TAG)state);
    EPGE_EXIT_DBG(("ENGAPISystemSetFullScreenOSDState"));
}

STATUS ENGAPISystemCheckPassThroughAudioOnHDMI(_out_ BOOLEAN *is_pass_through_audio)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPISystemCheckPassThroughAudioOnHDMI"));
    if(is_pass_through_audio != NULL)
    {
        status = APIIsPassThroughAudioOnHDMI(is_pass_through_audio);
    }

    EPGE_EXIT_DBG(("ENGAPISystemCheckPassThroughAudioOnHDMI"));
    return (status);
}

STATUS ENGAPISystemGetMuteState(_out_ BOOLEAN *is_mute)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPISystemGetMuteState"));
    status = APIGetMuteStatus(is_mute);
    EPGE_EXIT_DBG(("ENGAPISystemGetMuteState"));
    return (status);
}

void SYSTEM_RegisterSystemUIHandlerMute(_in_ SystemUINativeMuteCallback callback)
{
    EPGE_ENTRY_DBG(("SYSTEM_RegisterSystemUIHandlerMute"));

    f_notifyMuteSystemUIHandler = callback;

    EPGE_EXIT_DBG(("SYSTEM_RegisterSystemUIHandlerMute"));
}

STATUS ENGAPISystemSetMuteState(_in_ BOOLEAN is_mute, _in_ BOOLEAN reset)
{
    STATUS status = ERROR;
    BOOLEAN muted = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISystemSetMuteState"));
    ENGAPISystemGetMuteState(&muted);
    if (f_mute_state.reset_on_itv_ext == FALSE)/*CQ 593089 Audio Mute CR, this check is performed to store the previous mute state only once */
    {
        if (reset == TRUE)
        {
            f_mute_state.previous_mute_state = muted;
            f_mute_state.reset_on_itv_ext    = TRUE;
        }
    }
    if (reset == FALSE)
    {
        f_mute_state.reset_on_itv_ext    = FALSE;
        f_mute_state.previous_mute_state = FALSE;
    }
    if (muted != is_mute)
    {
        status = APISetMuteStatus(is_mute);

        /* Notify the mute state change to TMS */
        if(f_notifyTMSSystemSettingsChange != NULL)
        {
            f_notifyTMSSystemSettingsChange(MUTE_STATUS, &is_mute);
        }

        if (f_notifyMuteSystemUIHandler != NULL)
        {
            f_notifyMuteSystemUIHandler(is_mute);
        }

        if (OK == status)
        {
#ifdef FEATURE_UPNP_MEDIARENDERER
            REMOTERCSACTION_NotifyMuteChange(is_mute);
#endif
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
            VWSS_CCS_SP_NotifyMuteChange(is_mute);
#endif
        }

    }
    EPGE_DBG(("ENGAPISystemSetMuteState: is_mute[%d] f_mute_state.reset_on_itv_ext[%d]\n", is_mute, f_mute_state.reset_on_itv_ext));
    EPGE_EXIT_DBG(("ENGAPISystemSetMuteState"));
    return status;
}

STATUS ENGAPISystemGetDefaultRepeatKeyConfig(
                _out_ ULONG *repeat_latency, _out_ ULONG *repeat_period)
{
    STATUS status = ERROR;
    UBYTE latency = 0;
    UBYTE period = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemGetDefaultRepeatKeyConfig"));

    if ((NULL != repeat_latency) && (NULL != repeat_period))
    {
      status = CLIENT_SetKeyRepeatPeriod(&latency, &period);
      EPGE_DBG(("ENGAPISystemGetDefaultRepeatKeyConfig: hold_time in ticks[%d], repeat_period in ticks[%d],CLIENT_SetKeyRepeatPeriod() returned status [%d]",
                        latency, period, status));

        if (OK == status)
        {
            /* Converting to millisecond */
            *repeat_latency = ((ULONG)latency) * 10;
            *repeat_period = ((ULONG)period) * 10;
        }
    }

    EPGE_EXIT_DBG(("ENGAPISystemGetDefaultRepeatKeyConfig"));
    return status;
}

STATUS ENGAPISystemSetRepeatKeyConfig(
            _in_ ULONG repeat_latency, _in_ ULONG repeat_period)
{
    STATUS status = ERROR;
    UBYTE latency = 0;
    UBYTE period = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemSeRepeattKeyConfig"));

    status = CLIENT_SetKeyRepeatPeriod(&latency, &period);

    if (status == OK)
    {

        /* Converting from milli second to SHIM specified units */
        repeat_latency = repeat_latency /10;
        repeat_period = repeat_period /10;

        status = APISetKeyRepeatPeriod((UBYTE)repeat_latency, (UBYTE)repeat_period);
        EPGE_DBG(("ENGAPISystemSetRepeatKeyConfig: APISetKeyRepeatPeriod(%ld,%ld) returned status [%d]",
                               repeat_latency, repeat_period, status));
    }

    EPGE_EXIT_DBG(("ENGAPISystemSetRepeatKeyConfig"));
    return status;
}

void ENGAPISystemGetAppMenuBlockState(_out_ BOOLEAN *block_state)
{
    EPGE_ENTRY_DBG(("ENGAPISystemGetAppMenuBlockState"));

    *block_state = (f_app_menu_block_state == BLOCK) ? TRUE : FALSE;
    EPGE_DBG(("ENGAPISystemGetAppMenuBlockState: block_state = %s", *block_state ? "TRUE" : "FALSE"));

    EPGE_EXIT_DBG(("ENGAPISystemGetAppMenuBlockState"));
}

STATUS ENGAPISystemSetAppMenuBlockState(_in_ UBYTE block_state)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemSetAppMenuBlockState"));

    status = STORAGE_SetAppMenuBlockState(block_state);
    EPGE_DBG(("ENGAPISystemSetAppMenuBlockState: STORAGE_SetAppMenuBlockState: status = %d",status));

    if (OK == status)
    {
        if (block_state)
        {
            /* Timer might have started on unblock EMM. Clear the timer if application
               sets block state as true to avoid un-necesary block notification*/
            ClearUnblockExpiryTimer();
        }
        f_app_menu_block_state = block_state;
    }
    EPGE_DBG(("ENGAPISystemSetAppMenuBlockState: f_app_menu_block_state = %d",f_app_menu_block_state));
    EPGE_EXIT_DBG(("ENGAPISystemSetAppMenuBlockState"));

    return status;
}

STATUS ENGAPISystemResetRepeatKeyConfig(void)
{
    STATUS status = ERROR;
    UBYTE repeat_latency = 0;
    UBYTE repeat_period = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemResetRepeatKeyConfig"));

    status = CLIENT_SetKeyRepeatPeriod(&repeat_latency, &repeat_period);
    EPGE_DBG(("ENGAPISystemResetRepeatKeyConfig: CLIENT_SetKeyRepeatPeriod() returned status [%d]", status));

    if (status == OK)
    {
        status = APISetKeyRepeatPeriod(repeat_latency,repeat_period);
        EPGE_DBG(("ENGAPISystemReseRepeattKeyConfig: APISetKeyRepeatPeriod(%d,%d) returned status [%d]",
            repeat_latency, repeat_period, status));
    }

    EPGE_EXIT_DBG(("ENGAPISystemResetRepeatKeyConfig"));
    return status;
}

#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
STATUS ENGAPISystemSetCollapsedKeyHandlingMode(_in_ ULONG mode)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemSetCollapsedKeyHandlingMode"));

    status = APIChangeKeyHandlingMode((KEY_HANDLING_MODE)mode);
    EPGE_DBG(("ENGAPISystemSetCollapsedKeyHandlingMode: mode[%d] status [%d]",
                mode, status));

    EPGE_EXIT_DBG(("ENGAPISystemSetCollapsedKeyHandlingMode"));
    return status;
}

ULONG ENGAPISystemGetCollapsedKeyHandlingMode()
{
    ULONG key_mode = KEY_HANDLING_MODE_NONE;

    EPGE_ENTRY_DBG(("ENGAPISystemGetCollapsedKeyHandlingMode"));

    key_mode = (ULONG)APIGetCurrentKeyHandlingMode();

    EPGE_DBG(("ENGAPISystemGetCollapsedKeyHandlingMode: key_mode [%ld]", key_mode));

    EPGE_EXIT_DBG(("ENGAPISystemGetCollapsedKeyHandlingMode"));
    return key_mode;
}
#endif /* FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

#ifdef FEATURE_OPEN_RG_SUPPORTED
STATUS ENGAPISystemEnableResidentialGateway(_in_ BOOLEAN enable)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPISystemEnableResidentialGateway"));
    status = APIDeviceManageOpenRG(enable);
    EPGE_DBG(("ENGAPISystemEnableResidentialGateway: enable = %d, status = %d",enable,status));
    EPGE_EXIT_DBG(("ENGAPISystemEnableResidentialGateway"));
    return status;
}
#endif /* FEATURE_OPEN_RG_SUPPORTED */

void SYSTEM_HandlePVREnableNotifcation(void)
{

    EPGE_DBG(("SYSTEM_HandlePVREnableNotifcation: E_XPVR_NOTIFY_ENABLE received"));

#ifdef FEATURE_THERMAL_SHUTDOWN
    ResetSTBOnThermalShutdown();
#endif

    if (f_unhandled_exception)
    {
        EPGE_DBG(("SYSTEM_HandlePVREnableNotifcation: Shutting down XTV"));
        XUTIL_XTV_Term();
        APIResetSTB();
    }

}


XSTATUS SYSTEM_HandleException()
{
    XSTATUS xstatus = XSTATUS_ERROR;

    f_unhandled_exception = TRUE;
    xstatus = ENGAPIStreamEnableStreams(XFALSE,
                E_XREC_ERR_REASON_UNKNOWN,
                XPVR_ENABLED_TYPE_RECORD_PLAY);

    if (xstatus != XSTATUS_OK)
    {
        EPGE_ERROR_DBG(("ENGAPIStreamEnableStreams : Recording stop failed"));
        XUTIL_XTV_Term();
        APIResetSTB();
    }
    return xstatus;
}

#ifdef FEATURE_MRDVR_SRS_CLIENT
void SYSTEM_SetBookingServer(MEDIASERVER_SETTINGS *booking_server_settings,BOOLEAN set_to_core)
{
    UPNP_CP_OPERATION cp_op_details = {0};
    UPNP_CP_OPERATION_DATA cp_op_data = {0};
    UPNP_CP_BOOKING_SERVER_DATA booking_server_details = {0};

    /*Set the UDN to DLNA module for using this device for requests*/
    DLNA_SetBookingServerDetails(booking_server_settings->device_udn);

    if(set_to_core == TRUE)
    {
        /*Set the device to core for monitoring this device*/
        cp_op_details.operation_cmd = UPNP_CP_CMD_SET_BOOKING_SERVER;
        cp_op_details.dataparam_count = 1;
        cp_op_details.operation_data = &cp_op_data;

        cp_op_data.datatype = UPNP_CP_OPR_DATA_SET_BOOKING_SERVER;
        cp_op_data.data.aggr_data.data = &booking_server_details;
        cp_op_data.data.aggr_data.data_len = sizeof(booking_server_details);

        memcpy(booking_server_details.device_udn,booking_server_settings->device_udn,MAX_UPNP_DEVICE_UDN_BUF_SIZE);
        memcpy(booking_server_details.friendly_name,booking_server_settings->friendly_name,MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE);

        APIControlUpnpCPOperation(&cp_op_details);
    }
}
#endif /* FEATURE_MRDVR_SRS_CLIENT */

STATUS SYSTEM_HandleMenuAccessControlEMM(_in_ UBYTE *payload)
{
    STATUS status = ERROR;
    APP_MENU_BLOCK_PAYLOAD_CONFIG payload_block_config = {0};
    NVRAM_APP_MENU_BLOCK_CONFIG nv_block_config = {0};

    EPGE_ENTRY_DBG(("SYSTEM_HandleMenuAccessControlEMM"));
    if (NULL != payload)
    {
        ProcessMenuAccessControlEMM(payload, &payload_block_config);
        status = STORAGE_GetAppMenuBlockConfig(&nv_block_config);
        if (OK == status)
        {
            status = HandleUpdatedAppMenuBlockConfig(&payload_block_config, &nv_block_config);
        }
    }
    EPGE_DBG(("SYSTEM_HandleMenuAccessControlEMM: status = %d",status));
    EPGE_ENTRY_DBG(("SYSTEM_HandleMenuAccessControlEMM"));
    return status;
}


static STATUS HandleMenuAccessControlBlockEMM(_in_ APP_MENU_BLOCK_PAYLOAD_CONFIG *payload_block_config,
    _in_out_ NVRAM_APP_MENU_BLOCK_CONFIG *nv_block_config)
{
    STATUS status = OK;

    if (!nv_block_config->block_state)
    {
        nv_block_config->block_state = payload_block_config->block_state;
        status = STORAGE_PutAppMenuBlockConfig(nv_block_config);
        EPGE_DBG(("HandleMenuAccessControlBlockEMM: STORAGE_PutAppMenuBlockConfig: status = %d",status));
    }
    if ((OK == status) && (!f_app_menu_block_state))
    {
        f_app_menu_block_state = payload_block_config->block_state;
        /* If on previously unblock expiry if timer
           started to set back the state as blocked. Clear the timer here. */
        ClearUnblockExpiryTimer();
        if (NULL != NotifyAppMenuConfigState)
        {
            EPGE_DBG(("HandleMenuAccessControlBlockEMM: NotifyAppMenuConfigState BLOCK = TRUE"));
            NotifyAppMenuConfigState(TRUE, 0);
        }
    }
    EPGE_DBG(("HandleMenuAccessControlBlockEMM: status = %d", status));
    return status;
}

static STATUS HandleMenuAccessControlUnblockEMM(_in_ APP_MENU_BLOCK_PAYLOAD_CONFIG *payload_block_config,
   _in_ ULONG *current_utc,  _in_out_ NVRAM_APP_MENU_BLOCK_CONFIG *nv_block_config)
{
    STATUS status = OK;
    ULONG timeout = 0;

    /* permanent unblock case. If block state is 0 (unblocked)
       and expiry time is zero. */
    if (PERMANENT_UNBLOCK == payload_block_config->unblock_expiry_time)
    {
        if (nv_block_config->block_state)
        {
            nv_block_config->block_state = payload_block_config->block_state;
            status = STORAGE_PutAppMenuBlockConfig(nv_block_config);
            EPGE_DBG(("HandleMenuAccessControlUnblockEMM: STORAGE_PutAppMenuBlockConfig: status = %d",status));
        }
        /* If on previously temporary unblock expiry if timer
           started to set back the state as blocked. Clear the timer here. */
        if (OK == status)
        {
            ClearUnblockExpiryTimer();
        }
    }

    if ((OK == status) && f_app_menu_block_state)
    {
        f_app_menu_block_state = payload_block_config->block_state;

        if (NULL != NotifyAppMenuConfigState)
        {
            EPGE_DBG(("HandleMenuAccessControlUnblockEMM: NotifyAppMenuConfigState BLOCK = FALSE",
                "unblock_expiry_time = 0x%x", payload_block_config->unblock_expiry_time));
            NotifyAppMenuConfigState(FALSE, payload_block_config->unblock_expiry_time);
        }

        if (PERMANENT_UNBLOCK != payload_block_config->unblock_expiry_time)
        {
            timeout = ((payload_block_config->unblock_expiry_time) - *current_utc);
            /* start timer for unblock expiry.
                To set the f_app_menu_block_state as back after timer expiry */
            SetUnblockExpiryTimer(timeout);
        }
    }

    EPGE_DBG(("HandleMenuAccessControlUnblockEMM: status = %d", status));
    return status;
}

static STATUS HandleUpdatedAppMenuBlockConfig(_in_ APP_MENU_BLOCK_PAYLOAD_CONFIG *payload_block_config,
    _in_out_ NVRAM_APP_MENU_BLOCK_CONFIG *nv_block_config)
{
    STATUS status = ERROR;
    ULONG current_utc = 0;

    /* If system time is not available ignore unblock EMM */
    if (TRUE == APPBASE_IsSystemTimeAvailable())
    {
        status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_utc);
    }
    EPGE_DBG(("HandleUpdatedAppMenuBlockConfig: ENGAPIAppBaseGetCurrentUTCTimeAsLong: status = %d",status));
    EPGE_DBG(("HandleUpdatedAppMenuBlockConfig: payload block state: status = %d"
        "nvram block state = %d, RAM block state = %d",payload_block_config->block_state,
        nv_block_config->block_state, f_app_menu_block_state));

    if (payload_block_config->block_state) /* Block EMM */
    {
        status = HandleMenuAccessControlBlockEMM(payload_block_config, nv_block_config);
    }
    else if ((PERMANENT_UNBLOCK == payload_block_config->unblock_expiry_time) ||
        (current_utc && ((payload_block_config->unblock_expiry_time) > current_utc))) /* Unblock EMM. Don't handle timed out EMM */
    {
        status = HandleMenuAccessControlUnblockEMM(payload_block_config, &current_utc,
            nv_block_config);
    }
    EPGE_DBG(("HandleUpdatedAppMenuBlockConfig: status = %d",status));

    return status;
}

static void SetUnblockExpiryTimer(_in_ ULONG timeout)
{
    f_timer.delay = timeout;
    f_timer.timer_proc = TimerProc;
    TIMEUTIL_SetTimer(&f_timer);
}

static void ClearUnblockExpiryTimer(void)
{
    TIMEUTIL_ClearTimer(&f_timer);
}

static STATUS TimerProc(_in_ TIMEUTIL_TIMER *threshold_timer)
{
    EPGE_DBG(("TimerProc: NotifyAppMenuConfigState BLOCK = TRUE"));

    f_app_menu_block_state = BLOCK; /* Unblock expiry timeout. Set block state as block */
    NotifyAppMenuConfigState(TRUE, 0);

    return OK;
}

/* TODO: Since for STAR TV blocke menu item ID list is not sent via EMM.
   That part is not handled currently. In future if some projects use this feature
   This function needs the changes */
static void ProcessMenuAccessControlEMM(_in_ UBYTE *payload,
    _out_ APP_MENU_BLOCK_PAYLOAD_CONFIG *block_config)
{
    UBYTE bytes_to_skip = 0;

    /* skip action_type and payload length from payload */
    bytes_to_skip = NVRAM_BYTE + NVRAM_BYTE;
    /* copy block state from payload */
    PAYLOAD_COPY(&(block_config->block_state), (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
    /* copy unblock_expiry_time from payload */
    PAYLOAD_COPY(&(block_config->unblock_expiry_time), (payload + bytes_to_skip), bytes_to_skip, NVRAM_LONG);
    APPBASE_ChangeEndianLong(&(block_config->unblock_expiry_time), sizeof(ULONG));
}

/*static functions used internally in appengine*/
static STATUS StandbyHandler(_in_ ULONG event, _in_ void* payload)
{
    OPERATING_MODES     mode            =   NORMAL_MODE;
    APPMGR_KEY_PAYLOAD *pl_key = NULL;
    UBYTE               time_duration   =   0;
    pl_key = (APPMGR_KEY_PAYLOAD*)payload;

    APIGetSTBOperatingMode(&mode);

#ifdef FEATURE_NETFLIX_APP_SUSPEND
    /* Exiting the suspended application process on pressing standby key */
    if ((mode == NORMAL_MODE) && (pl_key->is_released == FALSE))
    {
        APPMGRKillSupendedApplication();
    }
#endif

#ifdef FEATURE_AUTO_STANDBY
    if(mode == NORMAL_MODE)
    {
        AUTOSTANDBY_SetPendingActionOnStandbyKeyPress();
    }
#endif /*FEATURE_AUTO_STANDBY*/

    if(NotifyEnhancedStandbyHandler != NULL)
    {
        NotifyEnhancedStandbyHandler((UBYTE)mode, event, pl_key->last_report_time,
            (UBYTE)pl_key->state, (UBYTE)pl_key->input_source, (BOOLEAN)pl_key->is_released);
        if (mode == STANDBY_MODE)
        {
            time_duration = CLIENT_GetTimeoutValueForHDDFailureNotification();
            StartHDDFailureNotificationTimer(time_duration);
        }

    }
    else if (NotifyStandbyHandler != NULL)
    {
        EPGE_DBG(("StandbyHandler: notify EPG"));
        NotifyStandbyHandler((UBYTE)mode);
        if (mode == STANDBY_MODE)
        {
            time_duration = CLIENT_GetTimeoutValueForHDDFailureNotification();
            StartHDDFailureNotificationTimer(time_duration);
        }

    }
    else
    {
        EPGE_DBG(("StandbyHandler: callback not registered"));
        if (mode == NORMAL_MODE)
        {
            EPGE_DBG(("StandbyHandler : APPENGINE going into Standby mode"));
            /* ULive00981540 : Only the reason code needs to be stored in this handler */
            ENGAPIAppStateSetLastITVExitEvent(ITV_EXIT_REASON_STANDBY);

            /* Initiate the real (hardware) standby state */
            ENGAPISystemSetSTBOperatingMode(STANDBY_MODE);
        }
        else /* if(mode == STANDBY_MODE) */
        {
            EPGE_DBG(("StandbyHandler : APPENGINE Coming out of Standby mode"));
            /* Initiate the real (hardware) standby state */
            ENGAPISystemSetSTBOperatingMode(NORMAL_MODE);
        }
    }

#ifdef FEATURE_AUTO_STANDBY
    AUTOSTANDBY_ActionOnStandbyKeyPress();
#endif /*FEATURE_AUTO_STANDBY*/

    return OK;
}

#ifdef FEATURE_RCU_LOW_BATTERY
/*************************************************************************/
/* Function:     ResetLowBatteryStatus                       */
/*                                                                       */
/* Description:   Updates the f_is_low_battery with the current battery status*/
/*                                                                       */
/* Returns:      OK     on success                                       */
/*                                                                       */
/* Parameters:   RCU_BATTERY_STATE battery_status                           */
/*                                                                       */
/*************************************************************************/
static STATUS ResetLowBatteryStatus(RCU_BATTERY_STATE battery_status)
{
    EPGE_ENTRY_DBG(("ResetLowBatteryStatus"));
    EPGE_DBG(("ResetLowBatteryStatus => isLowBattery = %d\n", battery_status));

    /* if battery status is either low or snoozed, then make
        isLowBattery as TRUE. */
    if (battery_status == RCU_BATTERY_STATE_FULL )
    {
        f_is_low_battery = FALSE;
    }
    else
    {
        f_is_low_battery = TRUE;
    }

    EPGE_EXIT_DBG(("ResetLowBatteryStatus"));

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : LowRCUKeyTimeoutProc
 *  Description   :  LOW_RCU_BANNER_REPEAT_TIME procedure. This will be executed when repeat timer expires
 *  Parameters    : Timer and the screen id
 *  Changes       :
 *  Returns       : STATUS OK
 *  Notes         :
 ******************************************************************************/
static STATUS LowRCUKeyTimeoutProc(TIMEUTIL_TIMER *Timer)
{
    EPGE_DBG(("LowRCUKeyTimeoutProc: input = %p", Timer));
    /* Timeout has occured */
    /* It means the Low RCU Key was not received */
    /* We kill the timer */
    TIMEUTIL_ClearTimer(&f_low_RCU_key_timer);
    f_RCU_low_battery_status = RCU_BATTERY_STATE_LOW;
    ResetLowBatteryStatus(f_RCU_low_battery_status);

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : RestartLowRCUKeyTimeout
 *  Description   : This timer has to be started only on two conditions:
 *                  1) When the subscriber has pressed the Yes key
 *                  2) After every STB boot-up
 *  Parameters    : None
 *  Changes       :
 *  Returns       : STATUS
 *  Notes         :
 ******************************************************************************/
static STATUS RestartLowRCUKeyTimeout(ULONG delay)
{
    STATUS status = ERROR;

    EPGE_DBG(("RestartLowRCUKeyTimeout"));

    TIMEUTIL_ClearTimer(&f_low_RCU_key_timer);

    f_low_RCU_key_timer.delay           = delay;
    f_low_RCU_key_timer.timer_proc      = LowRCUKeyTimeoutProc;
    f_low_RCU_key_timer.userdata        = NULL;

    status = TIMEUTIL_SetTimer(&f_low_RCU_key_timer);

    EPGE_DBG(("RestartLowRCUKeyTimeout: return status: %u", status));

    return status;
}

#endif /* FEATURE_RCU_LOW_BATTERY */

/*******************************************************************************
 *
 *  Function Name : StartHDDFailureNotificationTimer
 *  Description   : This timer has to be started when:
 *                  User come out from Energy Saver Mode.
 *  Parameters    : time_duration
 *  Changes       :
 *  Returns       : STATUS
 *  Notes         :
 ******************************************************************************/
static STATUS StartHDDFailureNotificationTimer(UBYTE time_duration)
{
   STATUS             status         =  OK;
   BOOLEAN      is_rec_going         =  FALSE;

   EPGE_DBG(("StartHDDFailureNotificationTimer: duration: %u", time_duration));

#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
    PPM_IsAnyRecordingGoingOn(&is_rec_going);
#else
    status = XTVSIM_IsAnyRecordingGoingOn(&is_rec_going);
#endif

   EPGE_DBG(("XTVSIM_IsAnyRecordingGoingOn() returned: status: %u", status));

   if((is_rec_going == FALSE) && (status == OK))
   {
        TIMEUTIL_ClearTimer(&f_HDD_failure_timer);

        f_HDD_failure_timer.delay       = (ULONG)time_duration;
        f_HDD_failure_timer.timer_proc  = HDDFailureTimeoutProc;
        f_HDD_failure_timer.userdata    = NULL;

        EPGE_DBG(("StartHDDFailureNotificationTimer: setting HDD failure timer"));

        TIMEUTIL_SetTimer(&f_HDD_failure_timer);
   }
   else
   {
       EPGE_DBG(("StartHDDFailureNotificationTimer: HDD status OK, no HDD failure timer set"));
   }
   return OK;
}

/*******************************************************************************
 *
 *  Function Name : HDDFailureTimeoutProc
 *  Description   : This will be executed when timer expires.
 *  Parameters    : Timer
 *  Changes       :
 *  Returns       : STATUS
 *  Notes         :
 ******************************************************************************/
static STATUS HDDFailureTimeoutProc (TIMEUTIL_TIMER *Timer)
{
   ULONG    current_status  = E_DEVICEMAN_POWER_STATE_UNDEF;
   STATUS   status          = ERROR;

   EPGE_DBG(("HDDFailureTimeoutProc: Timer: %p", Timer));

   TIMEUTIL_ClearTimer(&f_HDD_failure_timer);
   status = XTVSIM_GetHDDPowerState (DEVICEINFO_DEVICE_DISK1,&current_status);
   EPGE_DBG(("XTVSIM_GetHDDPowerState() Returned: status: %u", status));

   if((status == OK) && (current_status == E_DEVICEMAN_POWER_STATE_UNDEF))
   {
        EPGE_DBG(("HDDFailureTimeoutProc: status: POWER_STATE_UNDEF"));

        if(ENGAPIStatesGetApplicationType() == A_EPG)
        {
            EPGE_DBG(("HDDFailureTimeoutProc: Notify EPG"));

            if(NotifyDeviceStatusHandler != NULL)
            {
                /* Notify the EPG about the HDD Power state change */
                NotifyDeviceStatusHandler(DEVICE_TYPE_HDD,
                                        DEVICEINFO_DEVICE_DISK1,
                                        DEVICE_STATUS_MODE_POWER_STATE,
                                        DEVICEINFO_DISK_STATE_FAILED);
            }
            else
            {
                EPGE_DBG(("HDDFailureTimeoutProc: Callback not registered"));
            }
        }
        else
        {
             EPGE_DBG(("HDDFailureTimeoutProc: terminating ITV to notify the EPG"));
             /* ITV is running, exit it and reload EPG */
             ENGAPIAppStateSetLastITVExitEvent(AP_EV_XDEVICE_MANAGER);
             ApplicationExitInteractive();
        }
   }

   EPGE_DBG(("HDDFailureTimeoutProc: return status: %u", status));

   return status;
}

/*******************************************************************************
 *
 *  Function Name : StopHDDFailureNotificationTimer
 *  Description   : Stop the HDD Failure timer when:
 *                  Power success notification will come.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *  Notes         :
 ******************************************************************************/
static void StopHDDFailureNotificationTimer(void)
{
    EPGE_DBG(("StopHDDFailureNotificationTimer"));
    TIMEUTIL_ClearTimer(&f_HDD_failure_timer);
}

#ifdef FEATURE_CALLER_ID_SUPPORT
static void convertPackNumberToAscii(UBYTE *data,UBYTE *ascii_string, UBYTE length)
{
    UBYTE i,j=0;
    UBYTE ch,num=0;

    EPGE_DBG(("convertPackNumberToAscii: data: %p, ascii_string: %p, length: %u", data, ascii_string, length));

    memset(ascii_string,0,length*2);  /* As we are storing two numbers in a byte.*/

    for(i=0;i<length;i++){
        ch = data[i];

        if(ch ==NUMBER_TERMINATOR_BYTE_WIDE)
            break;

     num = ((ch & 0xF0) >> 4)  + '0';/* Hi nibble*/
     if((num>='0') && (num<='9'))
     {
            ascii_string[j++] = num;
     }

      num = (ch & 0x0F) + '0';  /* Low nibble*/
      if((num>='0') && (num<='9'))
      {
             ascii_string[j++] = num;
      }
    }
}
#endif /* FEATURE_CALLER_ID_SUPPORT */

#ifdef FEATURE_XTV_TWO_STEP_INIT
static XSTATUS
    ProcessEngineForLiveState(void)
    {
        XSTATUS     xstatus     = XSTATUS_OK;

        if(f_engine_system_state != ENGINE_SYSTEM_STATE_LIVE)
        {
            /*initializing Engine for Live mode*/
            xstatus = XTVAPPINIT_InitializeLiveMode();
            EPGE_DBG(("ProcessEngineForLiveState: XTVAPPINIT_InitializeLiveMode : returned : status [%d]", xstatus));
        }
        return xstatus;
    }

 static XSTATUS
     ProcessEngineForPVRState(void)
    {
        XSTATUS     xstatus     = XSTATUS_OK;

        if(f_engine_system_state != ENGINE_SYSTEM_STATE_PVR)
        {
            if(f_engine_system_state != ENGINE_SYSTEM_STATE_LIVE)
            {
                /*Engine is not in Live state so first initialize the Live state before initializing for PVR*/
                xstatus = XTVAPPINIT_InitializeLiveMode();
                EPGE_DBG(("ProcessEngineForPVRState: XTVAPPINIT_InitializeLiveMode : returned : status [%d]", xstatus));
            }
            /*initializing Engine for PVR mode*/
            xstatus |= XTVAPPINIT_InitializePVRMode();
            EPGE_DBG(("ProcessEngineForPVRState:XTVAPPINIT_InitializePVRMode : returned : status [%d]", xstatus));
        }

        return xstatus;
    }

 static void
    SetEngineState(_in_ ENGINE_SYSTEM_STATE state)
    {
        EPGE_DBG(("SetEngineState:state[%d]",state));

        f_engine_system_state = state;
    }
 #endif /* FEATURE_XTV_TWO_STEP_INIT */

/* This function is to set the front-end tuner information based on system state
(LIVE/PVR/PDL). LIVE mode tuner info will be set on boot up with core. Based on the mode(LIVE/PVR/PDL)
tuner info will be set.Upon safe removal of HDD,core will continue to use number of tuner set in PVR mode.
If box is rebooted then STB to use tuner as per Config for LIVE mode */
static void SetPVRModeBasedTunerInfo(ENGINE_DISK_PVRMODE system_state)
{
     STATUS status = ERROR;
     USHORT loop_index = 0;
     USHORT total_frontend_tuners = 0;
     SYSTEMSTATE_FRONTEND_TUNERS_INFO *frontend_tuners_info = NULL ;

     status = CLIENT_GetSystemStateBasedFrontendTunerInfo(&total_frontend_tuners,
                                                         &frontend_tuners_info);
     EPGE_DBG(("SetPVRModeBasedTunerInfo(): status = %u"
     " total_frontend_tuners = %u, system_state = %u",status, total_frontend_tuners,system_state));

     if(status == OK)
     {
         for(loop_index = 0; loop_index < total_frontend_tuners; loop_index++)
         {
             if(frontend_tuners_info[loop_index].system_state == system_state)
            {
                SetNumberOfTuners( frontend_tuners_info[loop_index].frontend_tuner_info.frontend_type,
                frontend_tuners_info[loop_index].frontend_tuner_info.max_tuners) ;
             }
         }
     }
}

static STATUS SetNumberOfTuners( _in_ FRONTEND_TYPE frontend_type, _in_ UBYTE num_active_tuners )
{
    STATUS status = ERROR ;

    EPGE_DBG((" SetNumberOfTuners frontend_type = %d num_active_tuners = %d", frontend_type, num_active_tuners));

    status = APISetNumberOfTuners( frontend_type, num_active_tuners );
    EPGE_DBG(("SetNumberOfTuners: APISetNumberOfTuners status = %u",status));
    return status ;
}

 static STATUS CalculateActualVideoOutputWindow(_in_ VIDEO_OUTPUT_TYPE  type,
                                _in_ VIDEO_WINDOW_TYPE win,
                                _out_ VIDEO_WINDOW_TYPE * actual_win)
{
    STATUS status = ERROR;
    STATUS nv_status = ERROR;
    USHORT input_resolution = 0;
    USHORT input_screen_width = 0;
    USHORT input_screen_height = 0;
    USHORT output_screen_width = 0;
    USHORT output_screen_height = 0;
    SHORT extra_pixels_x = 0;
    SHORT extra_pixels_y = 0;
    SHORT extra_pixels_height = 0;
    SHORT extra_pixels_width = 0;
#ifdef FEATURE_CONTEXT_SUPPORT
    SECONDARY_VIDEO_OSD_GAP_FILL gap_fill[MAX_DISPLAY_RESOLUTIONS]={{0}};
#endif
    STORAGE_SD_OSD_SAFE_AREA osd_area = {0};

    status = APIDavinci_GetInputResolution(&input_resolution);
    if(status == OK)
    {
        switch(input_resolution)
        {
            case DR_720X480P:
                input_screen_width  = 720;
                input_screen_height = 480;
                break;
            case DR_720X576P:
                input_screen_width  = 720;
                input_screen_height = 576;
                break;
            case DR_1280X720P:
                input_screen_width  = 1280;
                input_screen_height = 720;
                break;
            case DR_1920X1080I:
                input_screen_width  = 1920;
                input_screen_height = 1080;
                break;
            case DR_3840X2160P:
                input_screen_width = 3840;
                input_screen_height = 2160;
                break;
            default:
                EPGE_DBG(("CalculateActualVideoOutputWindow: Unsupported Input resolution %d",input_resolution));
                status = ERROR;
                break;
        }
    }

    if(status == OK)
    {
        if(type == HIGH_DEFINITION)
        {
            switch(f_current_HD_resolution)
            {
                case DR_720X480I:
                case DR_720X480P:
                    output_screen_width  = 720;
                    output_screen_height = 480;
                    break;
                case DR_720X576I:
                case DR_720X576P:
                    output_screen_width  = 720;
                    output_screen_height = 576;
                    break;
                case DR_1280X720P:
                    output_screen_width  = 1280;
                    output_screen_height = 720;
                    break;
                case DR_1920X1080I:
                case DR_1920X1080P:
                    output_screen_width  = 1920;
                    output_screen_height = 1080;
                    break;
                case DR_3840X2160P:
                    output_screen_width = 3840;
                    output_screen_height = 2160;
                break;
                case DR_640X480P:
                    EPGE_ERROR_DBG(("CalculateActualVideoOutputWindow: Unsupported Output resolution %d",f_current_HD_resolution));
                    status = ERROR;
                    break;
                default:
                    EPGE_ERROR_DBG(("CalculateActualVideoOutputWindow: Unsupported Output resolution %d",f_current_HD_resolution));
                    status = ERROR;
                    break;
            }
        }
        else if (type == STANDARD_DEFINITION)
        {
            output_screen_width  = 720;
            switch(CLIENT_DefaultLineStd())
            {
                case dls_625_line:  /* PAL */
                    output_screen_height = 576;
                    break;
                case dls_525_line:  /* NTSC */
                    output_screen_height = 480;
                    break;
                default:
                    status = ERROR;
                    break;
            }
        }
    }
#ifdef FEATURE_CONTEXT_SUPPORT
    if (f_current_HD_resolution != -1)
    {
        CLIENT_GetSecondaryVideoOsdGapFill(&gap_fill);
        extra_pixels_x = gap_fill[f_current_HD_resolution].x_axis;
        extra_pixels_y = gap_fill[f_current_HD_resolution].y_axis;
        extra_pixels_width = gap_fill[f_current_HD_resolution].extra_width;
        extra_pixels_height = gap_fill[f_current_HD_resolution].extra_height;
        EPGE_DBG(("CalculateActualVideoOutputWindow: input_resolution[%d],f_current_HD_resolution[%d], extra_pixels[x:y:width:height]=[%d:%d:%d:%d]",
                                    input_resolution,f_current_HD_resolution, extra_pixels_x,extra_pixels_y,extra_pixels_width,extra_pixels_height));
    }
#endif
    nv_status = STORAGE_API_GetSDOSDSafeArea(&osd_area);
    /*  ULive01720385: SD UI display issue on Analog output
    If Application has resized the OSD pane , Video window also needs to be updated according to that.
    Read the OSD co-ordinates and dimension set by EPG last time from NVRAM and calculate the actual Video widow.  */
    if ((nv_status == OK) && (type == STANDARD_DEFINITION) && (status == OK))
    {
        actual_win->x = (((win.x * osd_area.width) / input_screen_width) + osd_area.x_co_ordinate);
        actual_win->y = ((((win.y+VIDEO_YCOORD_SHIFT)* osd_area.height) / input_screen_height) + osd_area.y_co_ordinate);
        actual_win->width = ((win.width * osd_area.width) / input_screen_width);
        actual_win->height = ((win.height * osd_area.height) / input_screen_height);
    }
    else if (status == OK)
    {
        actual_win->x= ((win.x* output_screen_width) / input_screen_width) + extra_pixels_x ;
        actual_win->y= (((win.y+VIDEO_YCOORD_SHIFT)* output_screen_height) / input_screen_height) + extra_pixels_y ;
        actual_win->width= ((win.width * output_screen_width) / input_screen_width) + extra_pixels_width;
        actual_win->height= ((win.height * output_screen_height) / input_screen_height) + extra_pixels_height;
    }

    return status;
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*Function to initialize system on boot up.*/

static void InitializeTwoStepBootup(void)
{
   XSTATUS        xstatus        = XSTATUS_ERROR;
   XINIT_STATE    system_state   = 0;

   EPGE_DBG(("InitializeTwoStepBootup"));

   /* Engine gets the system state on boot up and
    * change the Engine state according to XTV state.*/
   xstatus = XTVAPPINIT_GetXTVSystemState(&system_state);

   if (xstatus != XSTATUS_OK)
   {
       EPGE_DBG(("InitializeTwoStepBootup: Returned with Error xstatus: %d", xstatus));
       return;
   }

   switch (system_state)
   {
   case E_XINIT_STATE_LIVE_INITIALIZED:
   case E_XINIT_STATE_LIVE_MODE:
   case E_XINIT_STATE_NON_PVR_MODE:

       /*Processing the engine for Live mode*/
       xstatus = ProcessEngineForLiveState();
       EPGE_DBG(("SYSTEM_Init : ProcessEngineForLiveState, status [%d]", xstatus));
       if (xstatus == XSTATUS_OK)
       {
#if ((defined FEATURE_LIVE_DB_SUPPORT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
            if ((system_state == E_XINIT_STATE_LIVE_INITIALIZED) ||
                (system_state == E_XINIT_STATE_LIVE_MODE))
            {
                PCDB_PopulateLiveDatabase();
            }
#endif
           /*Setting Engine state as Live*/
           SetEngineState(ENGINE_SYSTEM_STATE_LIVE);
       }
       break;

   case E_XINIT_STATE_PVR_INITIALIZED:
   case E_XINIT_STATE_PVR_MODE:
       /*Processing the engine for Live mode*/
       xstatus = ProcessEngineForPVRState();
       EPGE_DBG(("SYSTEM_Init : ProcessEngineForPVRState, status [%d]", xstatus));
       if (xstatus == XSTATUS_OK)
       {
           /*Setting Engine state as PVR*/
           SetEngineState(ENGINE_SYSTEM_STATE_PVR);
       }
       break;

   case E_XINIT_STATE_RECOVERY_FAILED:
       EPGE_FATAL_DBG(("SYSTEM_Init : System failed in data recovery"));
       break;

   default:
       EPGE_DBG(("SYSTEM_Init : default case :system_state[%d]", system_state));
       break;
   }

   EPGE_DBG(("SYSTEM_Init : Exit"));
}

#endif /* FEATURE_XTV_TWO_STEP_INIT */

/*
    Depending on front end types, get stored configuration and set same with Core and XTv.
    If setting is failed, Core and XTv will continue to use default MAX_NUM_TUNERS value for
    active tuners and num_recordings.
*/
static void InitializeFrontEndConfiguration( void )
{
    STATUS status = ERROR;
    BOOLEAN ret = FALSE ;
    USHORT count = 0;
    USHORT num_frontend = 0;
    USHORT current_total_sr = 0;
    FRONTEND_CONFIGURATION config[ MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED ] = {{{0}, 0, 0, 0}};

    if ( OK == SYSTEM_GetFrontEndsConfiguration( config, &num_frontend ) )
    {
        for ( count = 0 ; count < num_frontend  ; count ++ )
        {
            /*Set the Active tuner for each front end with CORE */
            status = SetNumberOfTuners( config[ count ].tuner_info.frontend_type,
                                                                                        config[ count ].num_active_tuners);
            /*Set the number of SR for each front end with XTV */
            if ( XSTATUS_OK != XTVCONTROL_SetNumberOfSR(config[ count ].tuner_info.frontend_type, config[ count ].num_recordings))
            {
                status = ERROR ;
            }

            if(XSTATUS_OK != XTVCONTROL_SetLiveTunerReserved(config[ count ].is_live_tuner_reserved))
            {
                EPGE_ERROR_DBG(("InitializeFrontEndConfiguration: ERROR!!!! Failed to set live tuner reserved"));
                status = ERROR ;
            }
        }
    }

    /*CQ1496651*/
    if(OK == XTVCONTROL_GetMaxSR(&current_total_sr))
    {
        (void)APISetCoreConfigParam(SET_MAX_SR, (TAG)(ULONG)current_total_sr);
    }

    if ( OK != status )
    {
        EPGE_ERROR_DBG(("InitializeFrontEndConfiguration: ERROR!!!! Tuners & "
                                                                        " SR Setting FAILED with CORE & XTV"));
    }
    if(OK == status)
    {
        ret = ClientDisableLiveStreamingFor2TunerMode();
        if(ret == TRUE)
        {
            ControlLiveStreamingBasedOnTunerNumbers(config[SATELLITE_FRONTEND].num_active_tuners);
        }
    }
}

static void InitAppMenuBlockState(void)
{
    NVRAM_APP_MENU_BLOCK_CONFIG nv_block_config = {0};

    if (OK == STORAGE_GetAppMenuBlockConfig(&nv_block_config))
    {
        f_app_menu_block_state = nv_block_config.block_state;
    }
}

/* To get frontend configuration based on frontend type passed */
static STATUS GetFrontEndConfig ( _in_out_ FRONTEND_CONFIGURATION *frontend_config)
{
    STATUS status = ERROR ;
    USHORT count = 0 ;
    USHORT num_frontend = 0;
    FRONTEND_CONFIGURATION config[ MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED ] = {{{0}, 0, 0, 0}};

    if ( OK == SYSTEM_GetFrontEndsConfiguration(config, &num_frontend))
    {
        for ( count = 0 ; count < num_frontend ; count ++ )
        {
            if (frontend_config->tuner_info.frontend_type == config[ count ].tuner_info.frontend_type )
            {
                *frontend_config = config[ count ];
                status = OK ;
                break ;
            }
        }
    }
    else
    {
        status = APIGetNumberOfTuners( frontend_config->tuner_info.frontend_type,
                            &(frontend_config->num_active_tuners ), &(frontend_config->tuner_info.max_tuners) );
        EPGE_DBG((" GetFrontEndConfig : APIGetNumberOfTuners: status = %u, "
            "num_active_tuners = %u, max_tuners = %u",status, frontend_config->num_active_tuners, frontend_config->tuner_info.max_tuners));

         if( OK == status)
        {
            /* If number of active tuners is less than total number of tuners in STB,
            then project to define CLIENT_FRONTEND_TUNER_CONFIGURATION */
            frontend_config->num_recordings= frontend_config->num_active_tuners ;

            /* Zero indicates that no requirement of passive tuner support.
            If passive tuner support required, project to define CLIENT_FRONTEND_TUNER_CONFIGURATION*/
            frontend_config->num_passive_tuners = 0 ;
        }
    }

    EPGE_DBG((" GetFrontEndConfig : frontend_type = %u, num_active_tuners = %u,"
                        "num_recordings = %u ",frontend_config->tuner_info.frontend_type,
                        frontend_config->num_active_tuners, frontend_config->num_recordings));
    return status ;
}

/* function gets the client configuration of particular front end type passed */
static STATUS GetClientFrontEndConfig(_in_ FRONTEND_TYPE frontend_type, _out_ FRONTEND_CONFIGURATION *frontend_config)
{
    STATUS status = ERROR ;
    USHORT loop_index = 0 ;
    USHORT total_frontends = 0 ;
    FRONTEND_CONFIGURATION *client_config = NULL ;

    EPGE_DBG(("GetClientFrontEndConfig: frontend_type = %u",frontend_type));

    if( OK == CLIENT_GetFrontEndsConfiguration(&client_config, &total_frontends) )
    {
        for( loop_index = 0 ; loop_index < total_frontends; loop_index++ )
        {
            if(client_config[ loop_index ].tuner_info.frontend_type == frontend_type )
            {
                *frontend_config = client_config[ loop_index ] ;
                status = OK ;
                break;
            }
        }
    }

    EPGE_DBG(("GetClientFrontEndConfig: status = %u, frontend_type = %u, num_active_tuners = %u, "
        "num_recordings = %u",status, frontend_config->tuner_info.frontend_type, frontend_config->num_active_tuners, frontend_config->num_recordings));
    return status ;
}

static void GetLiveTunerReservedFrontEndConfig(_out_ FRONTEND_CONFIGURATION *epg_config)
{
    uint32_t total_lnb_modes = 0;
    uint32_t lnb_mode = 0;
    uint32_t lnb_index = 0;
    uint32_t *live_tuner_reserved_lnb_modes = {NULL};

    epg_config->is_live_tuner_reserved = false;
    if (OK == CLIENT_GetLiveTunerReservedLnbModes(&total_lnb_modes, &live_tuner_reserved_lnb_modes))
    {
        if (OK == ENGAPIStorageGetLNBMode(&lnb_mode))
        {
            for (lnb_index = 0;lnb_index < total_lnb_modes; lnb_index++)
            {
                if (live_tuner_reserved_lnb_modes[lnb_index] == lnb_mode)
                {
                    epg_config->is_live_tuner_reserved = true;
                    break;
                }
            }
        }
    }
    EPGE_DBG(("GetLiveTunerReservedFrontEndConfig: is_live_tuner_reserved = %u ",epg_config->is_live_tuner_reserved));
}

/* Mapping is needed as epg front end configuration structure and NvRAM front end configuration structure
formats are different*/
static void MapEPGToNvramFrontEndConfig( _in_ FRONTEND_CONFIGURATION *epg_config,
                                                        _out_ NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    nv_config->frontend_type = epg_config->tuner_info.frontend_type ;
    nv_config->num_active_tuners = epg_config->num_active_tuners ;
    nv_config->num_recordings = epg_config->num_recordings ;

    EPGE_DBG(("MapEPGToNvramFrontEndConfig: frontend_type = %u, num_active_tuners = %u, "
    "num_recordings = %u ",nv_config->frontend_type ,nv_config->num_active_tuners,nv_config->num_recordings));
}

/* Mapping is needed as epg front end configuration structure and NvRAM front end configuration structure
formats are different*/
static void MapNvramToEPGFrontEndConfig( _out_ FRONTEND_CONFIGURATION *epg_config,
                                                        _in_ NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    epg_config->tuner_info.frontend_type = nv_config->frontend_type ;
    epg_config->num_active_tuners = nv_config->num_active_tuners ;
    epg_config->num_recordings = nv_config->num_recordings ;

    GetLiveTunerReservedFrontEndConfig(epg_config);

    EPGE_DBG(("MapNvramToEPGFrontEndConfig: frontend_type = %u, num_active_tuners = %u, "
              "num_recordings = %u live_tuner_reserved = %u",
              epg_config->tuner_info.frontend_type ,epg_config->num_active_tuners,
              epg_config->num_recordings, epg_config->is_live_tuner_reserved));
}

/* Validate the inputs with Client configuration.(Only active number of tuners per frond end)*/
static STATUS ValidateFrontEndConfiguration( _in_ FRONTEND_CONFIGURATION *frontend_config,
                                                    _out_ FRONTEND_CONFIG_STATUS *error_status )
{
    FRONTEND_CONFIGURATION client_config = {{0}};

    if ( OK == GetClientFrontEndConfig( frontend_config->tuner_info.frontend_type, &client_config))
    {
        if (( frontend_config->num_active_tuners ) > ( client_config.num_active_tuners ))
        {
            *error_status = STATUS_EXCEEDS_ACTIVE_TUNER_AVAILABILITY ;
            EPGE_DBG((" SetFrontEndConfiguration STATUS_EXCEEDS_ACTIVE_TUNER_AVAILABILITY "));
            return ERROR;
        }
        if (( frontend_config->num_recordings ) > ( client_config.num_active_tuners ) ||
            (( frontend_config->num_recordings ) > ( frontend_config->num_active_tuners  )))
        {
            *error_status = STATUS_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT ;
            EPGE_DBG((" SetFrontEndConfiguration STATUS_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT"));
            return ERROR;
        }
    }

    return OK ;
}

/* Sets configuration to Core & Xtv only after validating configuration passed */
static STATUS SetFrontEndConfiguration( _in_ FRONTEND_CONFIGURATION *frontend_config,
                                                    _out_ FRONTEND_CONFIG_STATUS *error_status )
{
    STATUS status = ERROR ;
    BOOLEAN ret = FALSE ;
    NVRAM_FRONTEND_CONFIGURATION nv_config = {0} ;
    USHORT current_total_sr = 0;

    EPGE_DBG((" SetFrontEndConfiguration:  frontend_type = %u, num_active_tuners = %u, "
        "num_recordings = %u", frontend_config->tuner_info.frontend_type, frontend_config->num_active_tuners, frontend_config->num_recordings));

     if ( OK == ValidateFrontEndConfiguration(frontend_config, error_status))
    {
        /*Read NVRAM to check wether there is any actual change in setting or not*/
        nv_config.frontend_type = frontend_config->tuner_info.frontend_type ;

        if (OK == STORAGE_GetFrontEndConfiguration( &nv_config ))
        {
            if ( APPBASE_GetAbsoluteDifference( frontend_config->num_active_tuners, nv_config.num_active_tuners ) )
            {
                status = SetNumberOfTuners( frontend_config->tuner_info.frontend_type, frontend_config->num_active_tuners);
            }
            else
            {
                status = OK; /*In this case there is change in Just SR not in Active tuners so go ahead and set the SR with XTV.*/
            }

            if (( OK == status  ) &&
                  (APPBASE_GetAbsoluteDifference( frontend_config->num_recordings, nv_config.num_recordings ) ))
            {
                if( XSTATUS_OK != XTVCONTROL_SetNumberOfSR( frontend_config->tuner_info.frontend_type, frontend_config->num_recordings) )
                {
                    status = ERROR ;
                }
            }

            if(OK == status)
            {
                if(XSTATUS_OK !=  XTVCONTROL_SetLiveTunerReserved(frontend_config->is_live_tuner_reserved))
                {
                    EPGE_ERROR_DBG(("InitializeFrontEndConfiguration: ERROR!!!! Failed to set live tuner reserved"));
                    status = ERROR ;
                }
            }

            if ( OK != status)
            {
                *error_status = STATUS_FRONTEND_CONFIG_FAILED ;
            }
        }
    }

    /*CQ1496651*/
    if(OK == XTVCONTROL_GetMaxSR(&current_total_sr))
    {
        (void)APISetCoreConfigParam(SET_MAX_SR, (TAG)(ULONG)current_total_sr);
    }

    if(OK == status)
    {
    ret = ClientDisableLiveStreamingFor2TunerMode();
        if(ret == TRUE)
    {
            ControlLiveStreamingBasedOnTunerNumbers(frontend_config->num_active_tuners);
        }
     }

    EPGE_DBG((" SetFrontEndConfiguration status = %u, error_status = %u",status, *error_status));
    return status ;
}

static void ControlLiveStreamingBasedOnTunerNumbers(_in_ UBYTE num_of_tuners)
{
    if(num_of_tuners == 2)
    {
        APIEnableFeature(FEATURE_ID_LIVE_STREAMING, FALSE);
        EPGE_DBG((" 2 Tuners, Disabling LIVE Streaming "));
    }
    else
    {
        APIEnableFeature(FEATURE_ID_LIVE_STREAMING, TRUE);
        EPGE_DBG(("Enabling LIVE Streaming "));
    }
}
static ENGINE_HDD_STATE GetAppHDDPowerState (ULONG current_status)
{
    ENGINE_HDD_STATE hdd_state = ENGINE_HDD_STATE_NONE;

    switch(current_status)
    {
        case E_DEVICEMAN_POWER_STATE_ON:
            hdd_state = ENGINE_HDD_STATE_ON;
            break;

        case E_DEVICEMAN_POWER_STATE_OFF:
            hdd_state = ENGINE_HDD_STATE_OFF;
            break;

        default:
            hdd_state = ENGINE_HDD_STATE_NONE;
            break;
    }

    EPGE_DBG(("GetAppHDDPowerState : app_hdd_state[%d]", hdd_state));
    return hdd_state;
}

static void SetSrandSeed(void)
 {
    ULONG seed = 0;
    ULONG device_id = 0;
    EPGE_ENTRY_DBG(("SetSrandSeed"));
    ENGAPIAppBaseGetCurrentUTCTimeAsLong(&seed);
    EPGE_DBG((" current ansi_time [%lu]", seed));
    /*Read the smart Card id and add to seed to make it unique*/
    if (OK == VIDEOGUARD_GetSmartCardID(&device_id))
    {
       seed = device_id + seed;
    }
    srand((uint32_t)seed);
    EPGE_DBG(("seed [%ul] device_id [%d] ", seed, device_id));
 }

 STATUS SYSTEM_RemoveTransientAspectRatioDisplayFormat(void)
{
       STATUS status = ERROR;
       USHORT counter= 0;
       AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;

       TV_ASPECT_RATIOS aspect_ratio;
       DISPLAY_FORMAT display_format;

        EPGE_ENTRY_DBG(("SYSTEM_RemoveTransientAspectRatioDisplayFormat"));
        status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

        if (status == OK)
        {

            /* For each Video Group ID, read Preferred aspect ratio from CORE and apply. Then reset the override bit. */
            for (counter = 0; counter < video_output_groups.num_video_out_groups; counter++)
            {
                status = APIGetAspectRatioAndDisplayFormat(video_output_groups.video_out_group[counter].video_out_group_id,DF_TYPE_PREFERRED,
                                                            &aspect_ratio,&display_format,NULL) ;
                if(status == OK)
                {
                    status = APISetAspectRatioAndDisplayFormat(video_output_groups.video_out_group[counter].video_out_group_id, DF_TYPE_OVERRIDE,
                                                                aspect_ratio,display_format, OVERRIDE_CURRENT_SERVICE);
                }
                APISetAspectRatioAndDisplayFormat(video_output_groups.video_out_group[counter].video_out_group_id, DF_TYPE_OVERRIDE,
                TV_ALL_RATIOS, DF_INVALID_FORMAT , OVERRIDE_CURRENT_SERVICE); /* To reset the Overridemode bit*/
            }
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEM_RemoveTransientAspectRatioDisplayFormat: ENGAPISystemAPIGetVideoOutputGroups failed status  %d", status));
        }

    EPGE_DBG(("SYSTEM_RemoveTransientAspectRatioDisplayFormat[status = %d]",status));
    EPGE_EXIT_DBG(("SYSTEM_RemoveTransientAspectRatioDisplayFormat"));
    return status;
}

STATUS SYSTEM_NotifyTimeUpdate(_in_ USHORT time_type)
{
    STATUS status = ERROR;

    EPGE_DBG(("SYSTEM_NotifyTimeUpdate"));

    if (NotifyTimeUpdateHandler != NULL)
    {
        NotifyTimeUpdateHandler(time_type);
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("SYSTEM_NotifyTimeUpdate : handler is not registered"));
    }
    return status;
}

USHORT SYSTEM_GetErrorReasonFromXTVErrorReason (_in_ XSTATUS xtv_error)
{
    USHORT ret_val = DISK_FAIL_REASON_NONE;

    switch (xtv_error)
    {
        case XSTATUS_XTVFS_ERROR:
            ret_val = DISK_FAIL_REASON_OPERATION_FAILURE;
            break;

        case XSTATUS_XTVFS_ARGUMENT:
            ret_val = DISK_FAIL_REASON_WRONG_FUNCTION_ARGUMENT;
            break;

        case XSTATUS_XTVFS_DEVICE:
            ret_val = DISK_FAIL_REASON_WRONG_DRIVE_OR_INVALID_DISK;
            break;

        case XSTATUS_XTVFS_BADDIR:
            ret_val = DISK_FAIL_REASON_BAD_DIRECTORY_STRUCTURE;
            break;

        case XSTATUS_XTVFS_HARDWARE:
            ret_val = DISK_FAIL_REASON_HARDWARE;
            break;

        case XSTATUS_XTVFS_PARTITION:
            ret_val = DISK_FAIL_REASON_PARTITION_TABLE;
            break;

        default:
            ret_val = DISK_FAIL_REASON_UNKNOWN;
            break;
    }
    return ret_val;
}

STATUS SYSTEM_GetFrontEndsConfiguration( _out_ FRONTEND_CONFIGURATION *frontend_config,
                                                                                            _out_ USHORT *num_frontend)
{
    STATUS status = ERROR;
    FRONTEND_CONFIGURATION *client_config  = NULL;
    USHORT loop_index  = 0;
    NVRAM_FRONTEND_CONFIGURATION nv_config = { 0 };
    USHORT nv_frontend_config = EPGE_NV_FRONTEND_CONFIG_TYPE ;

    EPGE_ENTRY_DBG((" SYSTEM_GetFrontEndsConfiguration "));

    if (( NULL == frontend_config ) || ( NULL == num_frontend ))
    {
        EPGE_ERROR_DBG(("SYSTEM_GetFrontEndsConfiguration NULL input !!"));
        return status;
    }

    status = CLIENT_GetFrontEndsConfiguration( &client_config , num_frontend ) ;
    EPGE_DBG((" SYSTEM_GetFrontEndsConfiguration : status = %u, "
                                                                "num_frontend = %u", status, *num_frontend));
    if ( OK == status )
    {
        /*Number of front end configuraion should be alwyas less than equal to
                                MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED*/
        *num_frontend = (*num_frontend > MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED)?
            MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED : *num_frontend;

        /*Copy the clint conigured frond end config to requested structure.*/
        memcpy(frontend_config, client_config, sizeof(FRONTEND_CONFIGURATION) * ( *num_frontend));

        /*If a project does have storage for the font end configuration in Nvram then above copied
        structre from client needs to be update with NVRAM configuration.*/
        if ( EPGE_NV_FRONTEND_CONFIG_TYPE > 0 )
        {
            for ( loop_index = 0 ; loop_index < nv_frontend_config ; loop_index ++ )
            {
                nv_config.frontend_type = (frontend_config+loop_index)->tuner_info.frontend_type ;
                status = STORAGE_GetFrontEndConfiguration( &nv_config );
                if ( OK == status )
                {
                    MapNvramToEPGFrontEndConfig( (frontend_config+loop_index) , &nv_config);
                }
            }
        }
    }
    EPGE_DBG((" SYSTEM_GetFrontEndsConfiguration status = %u, "
        "                                                           num_frontend = %u",status, *num_frontend));
    EPGE_EXIT_DBG((" SYSTEM_GetFrontEndsConfiguration "));
    return status ;
}

void SYSTEM_RestoreMuteStateOnITVExit(void)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("SYSTEM_RestoreMuteStateOnITVExit"));

    if (f_mute_state.reset_on_itv_ext == TRUE)
    {
        status = APISetMuteStatus(f_mute_state.previous_mute_state);
        /*Resetting the restore flag*/
        f_mute_state.reset_on_itv_ext = FALSE;
        EPGE_DBG(("SYSTEM_RestoreMuteStateOnITVExit: f_mute_state.previous_mute_state[%d] status[%d]\n", f_mute_state.previous_mute_state, status));
    }
    else
    {
        EPGE_DBG(("SYSTEM_RestoreMuteStateOnITVExit: Mute Restore Not Required f_mute_state.reset_on_itv_ext:[%d]", f_mute_state.reset_on_itv_ext));
    }
    EPGE_EXIT_DBG(("SYSTEM_RestoreMuteStateOnITVExit"));
}

STATUS ENGAPISystemGetKeyinfo(_in_ ULONG key_index, _out_ void *payload)
{
    STATUS status = ERROR;
    APPMGR_ENHANCE_KEY_CONFIG *key_config = (APPMGR_ENHANCE_KEY_CONFIG *)payload;
    ULONG key_type = KEY_EVENT_TYPE_NONE;
#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
    UBYTE hold_time = 0;
    UBYTE repeat_period = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPISystemGetKeyinfo"));

    if (NULL != key_config)
    {
        if (OK == CLIENT_getEnhancedKeyInfo(key_index, &(key_config->key_code), &key_type))
        {
            key_config->key_type = (KEY_EVENT_TYPE)key_type;
            EPGE_DBG(("ENGAPISystemGetKeyinfo [key_code = %d, key_type = %d]", key_config->key_code, key_config->key_type));

            if (KEY_EVENT_TYPE_REPEAT == key_config->key_type)
            {
                key_config->key_duration = CLIENT_GetRepeatKeyDuration();
                key_config->key_latency = CLIENT_GetRepeatKeyLatency();
            }
            else if (KEY_EVENT_TYPE_LONG == key_config->key_type)
            {
#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
                if (CLIENT_SetKeyRepeatPeriod(&hold_time, &repeat_period) == OK)
                {
                    /* For advance key feature, duration is expected to be in units of (millisecs/10). */
                    key_config->key_duration = ((CLIENT_GetLongKeyDuration()/10)/repeat_period);
                }
#else
                key_config->key_duration = CLIENT_GetLongKeyDuration();
#endif
                key_config->key_latency = 0;
            }
            else if (KEY_EVENT_TYPE_NONE == key_config->key_type)
            {
                key_config->key_duration = 0;
                key_config->key_latency = 0;
            }
            status = OK;
         }
    }

    EPGE_DBG(("ENGAPISystemGetKeyinfo %d", status));

    EPGE_EXIT_DBG(("ENGAPISystemGetKeyinfo"));

    return status;
}

STATUS ENGAPISystemGetLegacyIAppKeyHandlingInfo(_out_ void *payload)
{
    STATUS status = ERROR;
    UBYTE hold_time = 0;
    UBYTE repeat_period= 0;
    APPMGR_CB_IAPP_LEGACY_KEY_HANDLING_INFO *key_handling_info =
                        (APPMGR_CB_IAPP_LEGACY_KEY_HANDLING_INFO*)payload;

    EPGE_ENTRY_DBG(("ENGAPISystemGetLegacyIAppKeyHandlingInfo"));

    if (NULL != key_handling_info)
    {
        key_handling_info->hold_time = hold_time;
        key_handling_info->repeat_period = repeat_period;
        key_handling_info->is_enabled = FALSE;
        key_handling_info->is_key_release_req = FALSE;

        CLIENT_IsIAppLegacyKeyHandlingEnabled(&(key_handling_info->is_enabled));
        CLIENT_IsIAppLegacyKeyReleaseRequired(&(key_handling_info->is_key_release_req));

        if (key_handling_info->is_enabled == TRUE)
        {
            status = CLIENT_SetKeyRepeatPeriod(&hold_time, &repeat_period);

            EPGE_DBG(("ENGAPISystemGetLegacyIAppKeyHandlingInfo [hold_time = %d, repeat_period = %d]", hold_time, repeat_period));

            if (status == OK)
            {
            /* Legacy SHIM durations are in millisecond/10. Hence need to convert it to
            millisecond  */
                key_handling_info->hold_time = hold_time * 10;
                key_handling_info->repeat_period = repeat_period * 10;
            }
        }
    }

    EPGE_DBG(("ENGAPISystemGetLegacyIAppKeyHandlingInfo %d", status));

    EPGE_EXIT_DBG(("ENGAPISystemGetLegacyIAppKeyHandlingInfo"));
    return status;
}

STATUS ENGAPISystemGetClientDefaultKeyConfig(_in_out_ void *payload)
{
    ULONG loop_index = 0;
    ULONG num_keys = 0;
    ULONG key_code = 0;
    ULONG key_type = KEY_EVENT_TYPE_NONE;
    STATUS status = ERROR;
    BOOLEAN found = FALSE;
    APPMGR_ENHANCE_KEY_CONFIG *key_config = (APPMGR_ENHANCE_KEY_CONFIG*)payload;

    EPGE_ENTRY_DBG(("ENGAPISystemGetClientDefaultKeyConfig"));

    if (key_config != NULL)
    {
        num_keys = CLIENT_NumEnhancedKey();
        for (loop_index = 0; loop_index < num_keys; loop_index++)
        {
            status = CLIENT_getEnhancedKeyInfo(loop_index, &key_code, &key_type);
            if ((status == OK) && (key_code == key_config->key_code))
            {
                EPGE_DBG(("ENGAPISystemGetClientDefaultKeyConfig [key_code = %d, key_type = %d]", key_code, key_type));
                ENGAPISystemGetKeyinfo(loop_index, (void *)key_config);
                /*map key type from engine type to app type*/
                if (key_type == KEY_EVENT_TYPE_REPEAT)
                {
                    key_config->key_type = APPMGR_KEY_REPEAT;
                }
                else if (key_type == KEY_EVENT_TYPE_LONG)
                {
                    key_config->key_type = APPMGR_KEY_LONG;
                }
                else if (key_type == KEY_EVENT_TYPE_NONE)
                {
                    key_config->key_type = APPMGR_KEY_NONE;
                }

                found = TRUE;
                break;
            }
        }
        if (!found)
        {
            /*request key code is not found in table so filling config type as APPMGR_KEY_NONE*/
            key_config->key_type = APPMGR_KEY_NONE;
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemGetClientDefaultKeyConfig : payload NULL ERROR"));
    }

    EPGE_DBG(("ENGAPISystemGetClientDefaultKeyConfig %d", status));

    EPGE_EXIT_DBG(("ENGAPISystemGetClientDefaultKeyConfig"));

    return status;
}


#ifdef FEATURE_SECURE_HOME_NETWORK_SUPPORT
STATUS SYSTEM_SetDrmaListenerProperties(void)
{
    STATUS status = ERROR;
    IP_VERSION version = 0;
    UBYTE local_ip_address[MAX_IP_ADDR_LEN]  = {0};
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};
    USHORT port_num = 0;
    ULONG ip_connection_state = COMM_LINK_NOT_CONNECTED;

    status = ENGAPIGetIPConnectionState(RETURN_PATH_ETHERNET, 0, &ip_connection_state);
    status |= CLIENT_GetDRMASAC4ListenerPortNumber(&port_num);

    if ((status == OK) && (ip_connection_state == COMM_LINK_CONNECTED))
    {
        if (ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version) == OK)
        {
            if (version == IP_VERSION_IPV4)
            {
                sprintf((char *)local_ip_address, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);
                status = APIDRMSetListenerProperties(local_ip_address, port_num);
                EPGE_DBG(("SYSTEM_SetDrmaListenerProperties port_num:[%d], local_ip_address[%s]",\
                             port_num, local_ip_address));
            }
            else
            {   /* Need to modify this to support IPV6 when ENGAPIStorageGetIPParameter()
                starts supporting IPV6 */
                status = ERROR;
                EPGE_DBG(("SYSTEM_SetDrmaListenerProperties IPV 6 not supported"));
            }
        }
        else
        {
             status = ERROR;
        }
    }

    EPGE_DBG(("SYSTEM_SetDrmaListenerProperties status[%d] ip_connection_state[%d]",\
                      status, ip_connection_state));
    return status;
}
#endif /* FEATURE_SECURE_HOME_NETWORK_SUPPORT */

#if (defined FEATURE_HOUSEHOLD_FILTER_ENABLED && defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS)
STATUS SYSTEM_UpdateUpnpDrmDomainId(void)
{
    STATUS status = ERROR;
    UBYTE domain_id_str[VGDRM_DOMAIN_ID_LENGTH + 1] = {0};
    UBYTE domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT domain_id_len = VGDRM_DOMAIN_ID_LENGTH;

    status = VIDEOGUARD_GetDomainId(domain_id, &domain_id_len);
    if ((OK == status) && (domain_id_len != 0))
    {
        domain_id_len++; /* To add a null char at the end of the string */
        snprintf(domain_id_str, domain_id_len,"%s",domain_id);
        status |= UPNPCLIENT_SetDeviceProperty(domain_id_str,
            UPNP_DEVICE_PROPERTY_HOUSEHOLD_TOKEN);
        EPGE_DBG(("UPNPCLIENT_SetDeviceProperty status[%s]", status));
    }
    EPGE_DBG(("SYSTEM_UpdateUpnpDrmDomainId status[%d]", status));
    return status;
}
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED && FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
/*************** Household Server Filtering Start******************/
STATUS SYSTEM_InsertDomainIdIntoBuffer(_out_ UBYTE *dst_buf,
                                _in_ UBYTE *src_buf, _in_ USHORT buf_length)
{
    STATUS status = ERROR;
    UBYTE domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT domain_id_len = VGDRM_DOMAIN_ID_LENGTH;
    UBYTE delimiter[] = {DOMAIN_ID_PREFIX};
    UBYTE domain_id_str[VGDRM_DOMAIN_ID_LENGTH + 1] = {0};
    UBYTE *sub_string_ptr = NULL;
    USHORT src_buf_length = 0;

    if (dst_buf != NULL && src_buf != NULL && buf_length != 0)
    {
        status= APIStrLen(src_buf, &src_buf_length);
        EPGE_DBG(("SYSTEM_InsertDomainIdIntoBuffer len[%d] src_buf[%s]", src_buf_length, src_buf));

        if ((status == OK) && (buf_length > src_buf_length + strlen((const char *)delimiter)))
        {
            /* Copying the input string to destination address */
            memcpy(dst_buf, src_buf, src_buf_length);

            /* Finding the substring that need to replaced with the domain_id_str */
            sub_string_ptr = (UBYTE*)(strstr ((const char *)dst_buf, (const char *)delimiter));

            /* If successfully filled go ahead and replace the string with domain_id_str */
            if (sub_string_ptr != NULL)
            {
                if (VIDEOGUARD_GetDomainId(domain_id, &domain_id_len) == OK)
                {
                    /* Creating the string to be inserted */
                    sprintf((char *)domain_id_str, "%s", domain_id);

                    /* Skip the delimiter area */
                    sub_string_ptr += strlen((const char *)delimiter);

                    /* Making space for the domain_id_str to be inserted */
                    memmove(sub_string_ptr + strlen((const char *)domain_id_str), sub_string_ptr,
                        (src_buf_length - ((sub_string_ptr - dst_buf)/sizeof(UBYTE))));

                    /* Inserting the domain_id_str & the final string is ready */
                    memcpy(sub_string_ptr, domain_id_str, strlen((const char *)domain_id_str));
                }
                else
                {
#ifdef ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT
                    TriggerSACConnectionTimer();
#endif /* ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
                    /* Remove DOMAIN_ID_PREFIX from dst_buf if domain_id is not found */
                    memmove(sub_string_ptr, sub_string_ptr + strlen((const char *)delimiter),
                        (src_buf_length - ((sub_string_ptr + strlen((const char *)delimiter)) - dst_buf)/sizeof(UBYTE)));
                    status = ERROR;
                }
            }
            EPGE_DBG(("SYSTEM_InsertDomainIdIntoBuffer des_buff[%s]", dst_buf));
        }
        else
        {
            status = ERROR;
        }
    }

    EPGE_DBG(("SYSTEM_InsertDomainIdIntoBuffer status[%d]", status));
    return status;
}

STATUS SYSTEM_DRMAStatusChangeHandler()
{
    STATUS status = ERROR;
    CLIENT_UPNP_MEDIASERVER_PROPERTIES props_data = {0};

    EPGE_ENTRY_DBG(("SYSTEM_DRMAStatusChangeHandler"));

    status = DLNA_Init();

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
    if (OK == CLIENT_GetUpnpMediaServerConfigInfo(&props_data))
    {
        status |= UPNPCLIENT_SetServerProperties(&props_data);
    }
    else
    {
        status = ERROR;
    }
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

    EPGE_DBG(("SYSTEM_DRMAStatusChangeHandler status[%d]",status));

    return status;
}
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED */

#ifdef ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : TriggerSACConnectionTimer
 *  Description   : Timer will be initiated, on the callback again it checks for the domain ID..
 *  Parameters    : Timer
 *  Changes       :
 *  Returns       : STATUS
 *  Notes         :
 ******************************************************************************/
static STATUS TriggerSACConnectionTimer (void)
{
    STATUS status = ERROR;

    if(f_ca_sac_trigger_timer_id == INVALID_TIMER_ID)
    {
        status = TIMERUTIL_StartTimer(&f_ca_sac_trigger_timer_id, CA_TRIGGER_SAC_CONNECTION_DELAY, SACConnectionTimeoutProc, NULL);
        EPGE_DBG(("TriggerSACConnectionTimer: timer_id[0x%X] TimerInMS[%d] status[0x%X]", f_ca_sac_trigger_timer_id, CA_TRIGGER_SAC_CONNECTION_DELAY, status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SACConnectionTimeoutProc
 *  Description   : This will be executed when timer expires.
 *  Parameters    : Timer
 *  Changes       :
 *  Returns       : STATUS
 *  Notes         :
 ******************************************************************************/
static STATUS SACConnectionTimeoutProc (TAG user_data)
{
    ULONG payload = 0;

    EPGE_DBG(("SACConnectionTimeoutProc: AP_EV_MISC_TRIGGER_SAC_CONNECT_EVENT"));
    APISendSelfEvent(AP_EV_MISC_TRIGGER_SAC_CONNECT_EVENT, (void *)&payload, sizeof(payload));

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : SYSTEM_TriggerSACConnection
 *  Description   : On the selfpost event AP_EV_MISC_TRIGGER_SAC_CONNECT_EVENT,
 *                  this method will be invoked. Triggers the verifier interface if the domainID is not available.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : STATUS
 *  Notes         :
 ******************************************************************************/
STATUS SYSTEM_TriggerSACConnection(void)
{
    STATUS status = ERROR;
    UBYTE domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT domain_id_len = VGDRM_DOMAIN_ID_LENGTH;

    f_ca_sac_trigger_timer_id = INVALID_TIMER_ID;

    status = VIDEOGUARD_GetDomainId(domain_id, &domain_id_len);
    EPGE_DBG(("SYSTEM_TriggerSACConnection: domain_id_len[%d] status[0x%X]", domain_id_len, status));

    if ((ERROR == status) || (domain_id_len == 0))
    {
        APIDRMTriggerSACConnection();
        status = TriggerSACConnectionTimer();
    }

    EPGE_DBG(("SYSTEM_TriggerSACConnection status[0x%X]", status));

    return status;
}
#endif /* ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

STATUS ENGAPISystemActionOnLongKeyPress (_in_ ULONG key_event)
{
    STATUS status = OK;
    SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO info = {0};

    EPGE_DBG(("ENGAPISystemActionOnLongKeyPress Entry for event 0x%x ", key_event));

    if (OK == CLIENT_GetClearNvramOnKeyPressInfo(&info))
    {
        if (info.key_code == key_event)
        {
            /* before clearing nvram set the event handlers to null so as to not handle any events */
            APPMGR_SetHandlerList(NULL);
            APPMGR_SetDefaultHandlerList(NULL);
            ClearNvramOnLongKeyPress (&info);
            /* Glow the LED continously for configured value */
            APISetFrontPanelIndicator(info.indicator_led, TRUE);
            OSTimeDly(info.led_glow_duration/TICK_TO_MILLISECS);
            if ((EV_IR_KEY_STANDBY == key_event) || (EV_FP_KEY_STANDBY == key_event))
            {
                /* Make sure the system goes to NORMAL mode after reboot. Fix for ULive01300444*/
                status = ENGAPISystemSetSTBOperatingMode(NORMAL_MODE);
            }
            /* reboot the box */
            APIResetSTB();
        }
    }
    return status;
}

static void ClearNvramOnLongKeyPress (_in_ SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO *info)
{
    STATUS status = OK;
    USHORT loop_count = 0;
    ULONG pre_clear_ticks = 0;
    ULONG post_clear_ticks = 0;
    ULONG elapsed_ticks = 0;
    BOOLEAN epg_xtv_group_area_cleared = FALSE;
    BOOLEAN ivg_casm_bmail_chaining_area_cleared = FALSE;
    BOOLEAN exit_loop = FALSE;

    if (NULL != info)
    {
        for (loop_count = 0; ((loop_count < ENG_MAX_NVRAM_AREA_TYPE) && (FALSE == exit_loop)); loop_count++)
        {
            /* get current time */
            APIGetOSTime(&pre_clear_ticks);
            /* Toggle the LED */
            APISetFrontPanelIndicator(info->indicator_led, (loop_count%2 == 0? TRUE:FALSE));

            switch (info->nv_area[loop_count])
            {
                /* EPG and XTV settings are managed by engine. need to do a reset only for one among this group*/
                case EPG_AREA_NVRAM:
                case XTV_AREA_NVRAM:
                    EPGE_DBG(("ClearNvramOnLongKeyPress :  EPG_AREA_NVRAM / XTV_AREA_NVRAM"));
                    if (FALSE == epg_xtv_group_area_cleared)
                    {
                        status = ResetEPGEngineNvramArea ();
                    }
                    epg_xtv_group_area_cleared = TRUE;
                    break;

                case SE_AREA_NVRAM:
                    EPGE_DBG(("ClearNvramOnLongKeyPress :  SE_AREA_NVRAM "));
#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE) || defined(FEATURE_AUTO_FAVOURITES)
                    SEDBM_ClearAllRecords ();
#endif
                    break;

                case IVG_AREA_NVRAM:
                case CASM_AREA_NVRAM:
                case EMAIL_AREA_NVRAM:
                case CHAINING_AREA_NVRAM:
                    /* For these areas core call should happen only once */
                    if (FALSE == ivg_casm_bmail_chaining_area_cleared)
                    {
                        status = APIEraseNvramComponentArea ((NVRAM_AREA_TYPE)info->nv_area[loop_count]);
                    }
                    ivg_casm_bmail_chaining_area_cleared = TRUE;
                    break;

                case CI_CASM_AREA_NVRAM:
                case HOST_CFG_AREA_NVRAM:
                case DRM_AREA_NVRAM:
                    status = APIEraseNvramComponentArea ((NVRAM_AREA_TYPE)info->nv_area[loop_count]);
                    break;

                default:
                    exit_loop = TRUE;
                    break;
            }
            /* get the current time and calculate elapsed time */
            APIGetOSTime(&post_clear_ticks);
            elapsed_ticks = post_clear_ticks -pre_clear_ticks;
            /* if time to clear an area is less than the interval b/w two blinks then delay for the difference amount */
            if (info->min_led_blink_duration/TICK_TO_MILLISECS > elapsed_ticks)
            {
               OSTimeDly(info->min_led_blink_duration/TICK_TO_MILLISECS - elapsed_ticks);
            }
        }
        loop_count++;
        /* If the number of times LED has to blink is greater than number of areas to clear, for remaining
           count apply the blink logic with no nvram clear */
        if (info->min_led_blink_number > loop_count)
        {
            for(loop_count = 0;loop_count < (info->min_led_blink_number - loop_count); loop_count++)
            {
                APISetFrontPanelIndicator(info->indicator_led, (loop_count%2 == 0? TRUE:FALSE));
                OSTimeDly(info->min_led_blink_duration/TICK_TO_MILLISECS);
            }
        }
    }
}

static STATUS ResetEPGEngineNvramArea (void)
{
    STATUS status = OK;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_RESET_SETTINGS reset_settings[E_NV_MAX_ITEM] = {{0}};
#else
    NVRAM_RESET_SETTINGS reset_settings[NV_MAX_ITEM] = {{0}};
#endif

    reset_settings[0].reset_item_id = NV_ALL_ITEM;
    reset_settings[0].field_reset_mask = E_NV_ALL_FIELD_MASK;
    status = ENGAPIStorageResetSettings(reset_settings);
    return status;
}

BOOLEAN ENGAPISystemisGraphicsPlaneReConfigRequired(void)
{
    BOOLEAN ret_status = CLIENT_IsGraphicsPlaneReconfigRequired();
    EPGE_DBG(("ENGAPISystemisGraphicsPlaneReConfigRequired: [%d]", ret_status));
    return ret_status;
}

STATUS ENGAPISystemGetClientValidURI(UBYTE** uri)
{
    STATUS status = ERROR;

    status = CLIENT_ValidHttpURI(uri);

    return status;
}

STATUS SYSTEM_ToggleFrontPanelLED(_in_ FEATURE_ID feature_id,_in_ ULONG state)
{
    STATUS status = ERROR;
    USHORT config_size = 0;
    LED_CONTROL_CONFIG *led_control_config = NULL;
    USHORT count = 0;
#ifdef FEATURE_DYNAMIC_RETURNPATH
    NW_DEV_TYPE nw_device_type = INVALID_DEV;
    IP_IF_TYPE active_iface_type = IP_IF_INVALID;
#endif /* FEATURE_DYNAMIC_RETURNPATH */
    BOOLEAN led_mode = FALSE;
    EPGE_ENTRY_DBG(("SYSTEM_SetFrontPanelLED"));

    status = CLIENT_GetLedControlConfiguration((void **)&led_control_config, &config_size);

#ifdef FEATURE_DYNAMIC_RETURNPATH
    status |= APIGetActiveIfaceAndNWDevType(&active_iface_type, &nw_device_type);
#endif /* FEATURE_DYNAMIC_RETURNPATH */

    if (OK == status)
    {
        for (count = 0; count < config_size; count++)
        {
            if ((led_control_config[count].feature_id == feature_id) &&
                (led_control_config[count].feature_state == state))
            {
                led_mode = led_control_config[count].led_mode;

#ifdef FEATURE_DYNAMIC_RETURNPATH
                /* ULive02383132:As per the current implementation, once the box connects to an
                                AP, the wifi LED glows throughout even if the box has switched to ethernet(ethernet is in use).
                                There is a requirement for ASTRO that the wifi LED should glow only when Wifi is
                                actually in use. */
                if ((feature_id == FEATURE_ID_IP_ETH) && (nw_device_type != WIFI_DEV))
                {
                    led_mode = FALSE;
                }
#endif /* FEATURE_DYNAMIC_RETURNPATH */

                status = ENGAPISystemSetFrontPanelIndicator(led_control_config[count].indicator, led_mode);

                EPGE_DBG(("SYSTEM_ToggleFrontPanelLED: feature_id[%d] state[%ld] indicator[%d] led_mode[%d] status[%d]",
                    feature_id,state,led_control_config[count].indicator,led_control_config[count].led_mode,status));
                /* Execute all cases. Dont break the statement */
            }
        }
    }

    EPGE_EXIT_DBG(("SYSTEM_SetFrontPanelLED"));
    return status; /* Not required to capture status */
}

BOOLEAN SYSTEM_IsFeatureAuthorizedInCardless(FEATURE_ID feature_id)
{
    CLIENT_FEATURE_IN_CARD_LESS *list = NULL;
    USHORT no_of_configs = 0;
    BOOLEAN status = FALSE;
    USHORT idx = 0;

    if (CLIENT_GetCardlessOpFeatureSupportList(&list, &no_of_configs) == OK)
    {
        for(idx = 0; idx < no_of_configs; idx++)
        {
            if( (list[idx].feature == feature_id) &&
                (list[idx].is_supported == TRUE) )
            {
                status = TRUE;
                break;
            }
        }
    }

    return status;
}

BOOLEAN SYSTEM_IsFeatureAuthorized(FEATURE_ID feature_id)
{
    FEATURE_AUTHORIZATION_INFO auth_info = {FEATURE_ID_NONE, 0, {{0}}};
    SUBSCRIPTION_STATUS subscription_status = CA_INVALID_SUBSCRIPTION;
    STATUS status = ERROR;
    BOOLEAN is_authorized = FALSE;

    auth_info.feature_id = feature_id;

    if (OK == CLIENT_GetFeatureAuthorizationInfo(&auth_info))
    {
        /* if Authorization type configured in client is
           FEATURE_AUTHORIZATION_TYPE_NONE, then no need to validate */
        if (auth_info.authorization_type == FEATURE_AUTHORIZATION_TYPE_NONE)
        {
            is_authorized = TRUE;
        }
        /* if Authorization type configured in client is
           FEATURE_AUTHORIZATION_TYPE_CA_PERSONAL_BITS, then validate personal bit in card*/
        else if (auth_info.authorization_type == FEATURE_AUTHORIZATION_TYPE_CA_PERSONAL_BITS)
        {
            is_authorized = VIDEOGUARD_IsCAPersonalBitSet (auth_info.data.ca_per_bit_info.region_id,
                                        auth_info.data.ca_per_bit_info.bit_position);
            /* set the is_authorized flag to FALSE, if toggle bit flag value
               configured in client is FALSE and bit is set in card */
            if (is_authorized == auth_info.data.ca_per_bit_info.authorization_flag)
            {
                is_authorized = TRUE;
            }
            else
            {
                is_authorized = FALSE;
            }
        }
        /* if Authorization type configured in client is
           FEATURE_AUTHORIZATION_TYPE_CA_SERVICE_ID, then validate subscription status in card*/
        else if (auth_info.authorization_type == FEATURE_AUTHORIZATION_TYPE_CA_SERVICE_ID)
        {
            status = ENGAPIVideoguardGetCASubscriptionStatus(auth_info.data.ca_service_info.ca_service_id, &subscription_status);
            EPGE_DBG(("IsFeatureAuthorized:ENGAPIVideoguardGetCASubscriptionStatus"
                "status[%d] subscripton_status[%d]", status, subscription_status));
            if ((status == OK) && (subscription_status == CA_VALID_SUBSCRIPTION))
            {
                is_authorized = TRUE;
            }
        }
        EPGE_DBG(("IsFeatureAuthorized Auth Type[0x%x] is Authorized[%d]",
            auth_info.authorization_type, is_authorized));
    }

    return is_authorized;
}

BOOLEAN SYSTEM_IsFeaturePersonalBitSet(_in_ FEATURE_ID feature_id)
{
    BOOLEAN is_authorized                = FALSE;
    FEATURE_AUTHORIZATION_INFO auth_info = {FEATURE_ID_NONE, 0, {{0}}};
    USHORT  bit_position                 = 0;
    UBYTE  *region_data_block            = NULL;
    STATUS status                        = ERROR;

    EPGE_DBG(("SYSTEM_IsFeaturePersonalBitSet: feature_id = %d", feature_id));
    auth_info.feature_id = feature_id;

    if (OK == CLIENT_GetFeatureAuthorizationInfo(&auth_info))
    {
        bit_position = auth_info.data.ca_per_bit_info.bit_position;

        status = VIDEOGUARD_GetCARegionData(auth_info.data.ca_per_bit_info.region_id, &region_data_block);

        if(status == OK)
        {
            is_authorized = (region_data_block[bit_position / NO_BITS_IN_BYTE] &
                (0x01 << (bit_position % NO_BITS_IN_BYTE)))?TRUE:FALSE;

            /* set the is_authorized flag to FALSE, if toggle bit flag value
            configured in client is FALSE and bit is set in card */
            if (is_authorized == auth_info.data.ca_per_bit_info.authorization_flag)
            {
                is_authorized = TRUE;
            }
            else
            {
                is_authorized = FALSE;
            }
        }
    }
    EPGE_DBG(("SYSTEM_IsFeaturePersonalBitSet: is_authorized = %d", is_authorized));

    return is_authorized;
}

#ifdef FEATURE_AMS
void SYSTEM_LogAMSBootupHDMIConnectionStatus(void)
{
    LogAMSHDMIConnectionStatus(AMS_ACTION_ID_NONE, ams_hdmi_status_connected);
    ams_hdmi_log_on_bootup = FALSE;
}
static void LogAMSHDMIConnectionStatus(_in_ AMS_ACTION_ID ams_action_ID, _in_ BOOLEAN hdmi_connection_status)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_HDMI_CONNECTION_STATUS;
    data.ams_log_info.action_id = ams_action_ID;

    data.data_set.hdmi_connection_data.ams_hdmi_hot_plug_connection_status = hdmi_connection_status;

    status = AMSDATA_MakePayloadAndLog(&data);
    EPGE_DBG(("LogAMSHDMIConnectionStatus: AMSDATA_MakePayloadAndLog:status[%d]",status));
}
#endif

BOOLEAN ENGAPISystemIsBrowserKeyCachingEnabled(void)
{
    BOOLEAN ret_status = FALSE;

    ret_status = CLIENT_IsBrowserKeyEventCachingEnabled();

    EPGE_DBG(("ENGAPISystemIsBrowserKeyCachingEnabled: [%d]", ret_status));
    return ret_status;

}

void ENGAPISystemSoftwareDownloadNotify(void)
{
    ULONG payload = 0;

    /* Notify software download only once */
    if(f_software_download_notified == FALSE)
    {
        f_software_download_notified = TRUE;
        APISendSelfEvent(AP_EV_MISC_SOFTWARE_DOWNLOAD_EVENT,(void *)&payload, sizeof(payload));
    }
}

void ENGAPISystemSetSoftwareDownloadState(BOOLEAN download_status)
{
    f_software_download_notified = download_status;
}

USHORT ENGAPIClientGetDefaultTuningDataListSize(USHORT tag)
{
    return CLIENT_getDefaultTuningDataListSize(tag);
}

STATUS ENGAPIClientGetDefaultTuningData(USHORT entry_point_index, DELIVERY_DESC *delivery_desc)
{
    return CLIENT_getDefaultTuningData(entry_point_index, delivery_desc);
}

/*
 * This API is tested only for ENABLE_INTERACTIVE_APPS_SUBTITLES.
 */
STATUS ENGAPISystemSetCoreConfigParam(_in_ CORE_CONFIG_PARAM param, _in_ TAG config_data)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPISystemSetCoreConfigParam: START"));

    status = APISetCoreConfigParam(param, config_data);

    EPGE_EXIT_DBG(("ENGAPISystemSetCoreConfigParam: EXIT"));
    return status;
}

STATUS ENGAPISystemGetVideoDecoderConfig(_out_ VIDEO_CONFIG *video_config)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPISystemGetVideoDecoderConfig"));

    if (video_config != NULL)
    {
        status = APIGetVideoConfig(video_config);
        EPGE_DBG(("ENGAPISystemGetVideoDecoderConfig: horiz_res[%d] vert_res[%ld] line_std_allowed[%d]",
                    video_config->horiz_res,video_config->vert_res,video_config->line_std_allowed));
    }

    EPGE_DBG(("ENGAPISystemGetVideoDecoderConfig: status[%d]", status));

    return status;
}

#if (defined FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO)
STATUS SYSTEM_HandleTranscoding(_in_ FEATURE_ID feature_id)
{
    STATUS status = ERROR;
    BOOLEAN is_authorized = FALSE;
    ULONG event_mask = 0;
    BOOLEAN ret = FALSE ;
    USHORT num_frontend = 0;
    UBYTE num_of_tuners = 0;
    FRONTEND_CONFIGURATION config[ MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED ] = {{{0}, 0, 0, 0}};

    if (feature_id == FEATURE_ID_CONTENT_STREAMING)
    {
        event_mask = EV_REQUEST_START_CONTENT_STREAMING;
    }
#ifndef FEATURE_UNIFIED_PLANNER_SUPPORT
/* If PPM is enabled, transfer events are handled in PPM module */
    else if (feature_id == FEATURE_ID_SYNC_AND_GO)
    {
        event_mask |= EV_REQUEST_START_CONTENT_TRANSFER;
    }
#endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */
    is_authorized = SYSTEM_IsFeatureAuthorized(feature_id);

    ret = ClientDisableLiveStreamingFor2TunerMode();
    if(ret == TRUE)
    {
        if ( OK == SYSTEM_GetFrontEndsConfiguration( config, &num_frontend ) )
        {
            num_of_tuners = config[SATELLITE_FRONTEND].num_active_tuners;
        }
    }

    EPGE_DBG(("SYSTEM_HandleTranscoding: is_authorized = %d", is_authorized));
    if(is_authorized == TRUE)
    {
        status = APIEnableFeature(feature_id, TRUE);
        if(feature_id == FEATURE_ID_CONTENT_STREAMING)
        {
            if(ret == TRUE)
            {
                ControlLiveStreamingBasedOnTunerNumbers(num_of_tuners);
            }
            else
            {
                status = APIEnableFeature(FEATURE_ID_LIVE_STREAMING, TRUE);
            }
        }
        if(status == OK)
        {
            status = APIRegisterNotificationHandlerCB((const UBYTE *)"APPENGINE", event_mask,
                                (FP_CORE_NOTIFICATION_HANDLER_CB)TranscodingCallback);
        }
    }
    else
    {
#ifdef FEATURE_CONTENT_STREAMING
        if (feature_id == FEATURE_ID_CONTENT_STREAMING)
        {
            STREAMSTATE_DisableAllContentStreaming(PLAYER_ERROR_REASON_AUTHORIZATION_FAILED);
        }
#endif /* FEATURE_CONTENT_STREAMING */

        status = APIEnableFeature(feature_id, FALSE);

        if(feature_id == FEATURE_ID_CONTENT_STREAMING)
        {
            status = APIEnableFeature(FEATURE_ID_LIVE_STREAMING, FALSE);
        }

        if(status == OK)
        {
            status = APIRegisterNotificationHandlerCB((const UBYTE *)"APPENGINE", event_mask, NULL);
        }
    }
    return status;
}

static STATUS TranscodingCallback(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR;

    if(NULL == payload)
    {
        EPGE_ERROR_DBG(("TranscodingCallback: Payload is NULL"));
        return status;
    }

    EPGE_DBG(("TranscodingCallback: event = %d",event));
    switch(event)
    {
#ifdef FEATURE_CONTENT_STREAMING
        case EV_REQUEST_START_CONTENT_STREAMING:
            EPGE_DBG(("TranscodingCallback: EV_REQUEST_START_CONTENT_STREAMING received"));
            status = APISendSelfEvent(AP_EV_TRANSCODE_REQUEST_STREAM_START, payload, sizeof(PL_REQUEST_START_CONTENT_STREAMING));
            break;
#endif /* FEATURE_CONTENT_STREAMING */

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
        case EV_REQUEST_START_CONTENT_TRANSFER:
            EPGE_DBG(("TranscodingCallback: EV_REQUEST_START_CONTENT_TRANSFER received"));
            status = APISendSelfEvent(AP_EV_TRANSCODE_REQUEST_TRANSFER_START, payload, sizeof(PL_REQUEST_START_CONTENT_TRANSFER));
            break;
#endif /* (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT) */

        default:
            break;
    }
    EPGE_DBG(("TranscodingCallback returns %d", status));
    return status;
}
#endif /* FEATURE_CONTENT_STREAMING || (FEATURE_SYNC_AND_GO) */
BOOLEAN ENGAPIClientIsKeyMappingRequired(void)
{
    return CLIENT_IsKeyMappingEnabled();
}

BOOLEAN ENGAPIClientIsITVSameServiceTuningNeeded(void)
{
    return CLIENT_IsITVSameServiceTuningEnabled();
}

/* API to get the mapped key for a givent key event from client config */
ULONG ENGAPIClientGetRemappedKey(ULONG key_event)
{
    ULONG mapped_key = key_event;
    mapped_key = CLIENT_GetMappedKeyEvent(key_event);

    EPGE_DBG(("ENGAPIClientGetRemappedKey: mapped key [%d]", mapped_key));
    return mapped_key;
}



STATUS ENGAPISystemGetClientNetworkInfoList(_out_ CLIENT_NETWORK_INFO_LIST *network,
                                                    _in_ NETWORK_TYPE_MASK network_mask)
{
    STATUS status   = ERROR;
    USHORT idx      = 0;
    NETWORK_CONFIG net_config = {{{0}}};
    USHORT num_of_home_nw = 0;
    USHORT *home_nw_index = NULL;

    EPGE_DBG(("ENGAPISystemGetClientNetworkInfoList:\n"));

    if(NULL != network)
    {
        network->size = 0;
        CLIENT_GetHomeNetworkInfoIndex(&home_nw_index, &num_of_home_nw);
        EPGE_DBG(("ENGAPISystemGetClientNetworkInfoList:config.type = %u, num_of_home_nw = %u\n",network_mask, num_of_home_nw));

        for(idx = 0; idx < CLIENT_GetNetworkConfigListSize(); idx++)
        {
            if(OK == ENGAPIOnSimGetClientNetworkConfigByIndex(idx, &net_config))
            {
                EPGE_DBG(("ENGAPISystemGetClientNetworkInfoList:net_config.is_home_nw = %u\n",net_config.is_home_nw));

                /*1. If requested type is home then check for whether its a home network
                2. If requested type is other then return all network including home as home also contains FTA services to scan
                */
                if(((network_mask & NETWORK_TYPE_MASK_BROADCASTER) && (TRUE == net_config.is_home_nw)) ||
                    ((network_mask & NETWORK_TYPE_MASK_OTHER) && (TRUE != net_config.is_home_nw)) ||
                    ((network_mask & NETWORK_TYPE_MASK_BROADCASTER) && (network_mask & NETWORK_TYPE_MASK_OTHER)))
                {
                    network->info[network->size] = net_config;
                    EPGE_DBG(("ENGAPISystemGetClientNetworkInfoList:idx = %u\n",network->info[network->size].network_id));
                    EPGE_DBG(("ENGAPISystemGetClientNetworkInfoList:network_name = %s\n",network->info[network->size].network_name));
                    EPGE_DBG(("ENGAPISystemGetClientNetworkInfoList:network_id = %u\n",network->info[network->size].num_network_ts));

                    network->size++;
                    EPGE_DBG(("ENGAPISystemGetClientNetworkInfoList:network->size = %u\n",network->size));
                    if(((network_mask & NETWORK_TYPE_MASK_BROADCASTER) && (!(network_mask & NETWORK_TYPE_MASK_OTHER)))
                        && (num_of_home_nw == network->size))
                    {
                        /*Dont loop thru entire list of network config so
                        break at number of home satellites  */
                        break;
                    }
                }
            }
        }

        EPGE_DBG(("ENGAPISystemGetClientNetworkInfoList:network->size = %u\n",network->size));

        network->network_mask = network_mask;
        status = OK;
    }

    return status ;
}

STATUS ENGAPISystemEnableAudioSync(BOOLEAN enable)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPISystemEnableAudioSync"));

    status = APIEnableAudioSync(enable);

    EPGE_EXIT_DBG((" ENGAPISystemEnableAudioSync: enable[%d] Return status %u ",enable,status));

    return status;
}

STATUS ENGAPISystemGetDefaultFETypeBySourceConnectionType(
        _in_ SOURCE_CONNECTION_TYPE source_connection, _out_ ULONG* front_end_source)
{
    STATUS status = ERROR;
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    EPGE_ENTRY_DBG(("ENGAPISystemGetDefaultFETypeBySourceConnectionType"));

    if((source_connection < SOURCE_CONNECTION_TYPE_INVALID) && (NULL != front_end_source))
    {
        status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
        if ((OK == status) && (MAX_SUPPORTED_FRONT_ENDS == num_of_front_end))
        {
            status = CLIENT_GetDefaultFETypeBasedOnConnectionType(source_connection, (FRONTEND_TYPE *)front_end_source);
        }
        else
#endif/* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */
        if(OK == status)
        {
        /* Incase of single frontend, need to update the primary front end what MW is having. */
            *front_end_source = front_end_types[0];
        }
    }
    EPGE_DBG(("ENGAPISystemGetDefaultFETypeBySourceConnectionType front_end_source = %ld and status = %d", *front_end_source,status));

    EPGE_EXIT_DBG((" ENGAPISystemGetDefaultFETypeBySourceConnectionType"));

    return status;
}

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
STATUS ENGAPISystemResetFETypeBySourceConnectionType(
        _in_ SOURCE_CONNECTION_TYPE source_connection)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemResetFETypeBySourceConnectionType"));

    status = APIResetFrontEndInfoBySourceConnectionType(source_connection);

    EPGE_DBG(("ENGAPISystemResetFETypeBySourceConnectionType status = %d", status));

    EPGE_EXIT_DBG((" ENGAPISystemResetFETypeBySourceConnectionType"));

    return status;
}
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

STATUS ENGAPISystemDeleteSTBCache(
        _in_ FEATURE_MASK feature_mask)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemDeleteSTBCache"));
    /*
#ifdef FEATURE_APPSTORE
    if(feature_mask & FEATURE_MASK_APPSTORE)
    {
    // Implemented in progress.
    }
#endif*/
#ifdef FEATURE_EPG_ADS
    if(feature_mask & FEATURE_MASK_EPG_ADS)
    {
        status |= DLAPIDeletePersistedAdData();
        EPGE_DBG(("DLAPIDeletePersistedAdData status = %d", status));
    }
#endif
#ifdef FEATURE_WEBKIT_BROWSER
    if(feature_mask & FEATURE_MASK_WEBKIT)
    {
        status |= deleteWebkitPersistedData();
        EPGE_DBG(("deleteWebkitPersistedData status = %d", status));
    }
#endif
#ifdef FEATURE_NETFLIX_APP
    if(feature_mask & FEATURE_MASK_NETFLIX)
    {
        status |= deleteNetflixPersistedData();
        EPGE_DBG(("deleteNetflixPersistedData status = %d", status));
    }
#endif
#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
    if (feature_mask & FEATURE_MASK_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
    {
        status |= APIResetAllOverridenLanguages();
        EPGE_DBG(("APIResetAllOverridenLanguages status = %d", status));
    }
#endif
    EPGE_DBG(("ENGAPISystemDeleteSTBCache status = %d", status));
    EPGE_EXIT_DBG((" ENGAPISystemDeleteSTBCache"));
    return status;
}

STATUS ENGAPISystemEnablePrimeTimeFeature(_in_ BOOLEAN enable)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPISystemEnablePrimeTimeFeature"));

    status = ENGAPIStorageSetPrimeTimeFeatureStatus((UBYTE)enable);
    EPGE_EXIT_DBG((" ENGAPISystemEnablePrimeTimeFeature: enable[%d] Return status %u ",enable,status));

    return status;
}

STATUS ENGAPISystemGetDefaultPrimeTimeConfig(_out_ PRIMETIME_CONFIGURATION *primetime_config)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetDefaultPrimeTimeConfig"));

    if (primetime_config != NULL)
    {
        status = CLIENT_GetPrimeTimeDefaultConfiguration(primetime_config);
        EPGE_DBG(("ENGAPISystemGetDefaultPrimeTimeConfig: status[%d] "
                    "start_time[%lu] duration[%d] num_pt_channels[%d] SGT[%d] "
                    "EGT[%d] enable_state[%d]", status,
                    primetime_config->start_time,
                    primetime_config->duration,
                    EPGE_MAX_NUM_PRIMETIME_COLLECTION_SIGNUP,
                    primetime_config->start_guard_duration,
                    primetime_config->end_guard_duration,
                    primetime_config->enable_state));
    }
    EPGE_EXIT_DBG(("ENGAPISystemGetDefaultPrimeTimeConfig"));
    return status;
}


BOOLEAN ENGAPISystemIsPrimeTimeFeatureEnabled(void)
{
    STATUS status = ERROR;
    BOOLEAN enable_status = FALSE;

    EPGE_DBG(("ENGAPISystemIsPrimeTimeFeatureEnabled"));

    status = ENGAPIStorageGetPrimeTimeFeatureStatus((UBYTE*)&enable_status);

    if (OK != status)
    {
        /* Forcing the feature to be Disabled, in case the status couldn't be read from NVRAM. */
        enable_status = FALSE;
    }
    EPGE_EXIT_DBG((" ENGAPISystemIsPrimeTimeFeatureEnabled: enable_status[%d] Return status %u ",enable_status,status));

    return enable_status;
}

USHORT ENGAPISystemGetBootUpOSDResolution()
{
    USHORT display_resolution = DR_PASS_THROUGH;

    EPGE_ENTRY_DBG(("ENGAPISystemGetBootUpOSDResolution"));

    /* If CLIENT_GetBootUpOSDResolution fails then default DR_PASS_THROUGH is returned  */
    CLIENT_GetBootUpOSDResolution(&display_resolution);

    EPGE_EXIT_DBG((" ENGAPISystemGetBootUpOSDResolution: display_resolution[%d] ",display_resolution));

    return display_resolution;
}

/*Currently the Webkit process handler are registered only when the
  Webapplication is active.So task app context only deletion is performed.*/
#ifdef FEATURE_WEBKIT_BROWSER
static STATUS deleteWebkitPersistedData(void)
{
    OFS_DIRECTORY_PARAMS dir_params = {0};
    STATUS status = ERROR;
    //Webkit directory can be changed using definex.mk change.
    const char *cache_dir = NULL;
#if defined(FEATURE_BLINK_BROWSER)
    status = BROWSER_UTILS_getBlazeCacheDirectory(&cache_dir);
    if (OK == status)
    {
        status = BROWSER_UTILS_deleteBlazeCacheDirectory(cache_dir);
    }
#else
    dir_params.remove_dir.pdir_delete_path = WEBKIT_STORAGRE_PATH;
    status = APIOfsDirectoryAction(REMOVE_DIRECTORY,dir_params);
#endif
    EPGE_DBG(("deleteWebkitPersistedData APIOfsDirectoryAction status = %d", status));
    return status;
}
#endif

/*Deletes netflix cache which will deactivate netflix account
  Deactivation must restore the Netflix application to the
  original state when initially installed on the device  */
#ifdef FEATURE_NETFLIX_APP
static STATUS deleteNetflixPersistedData(void)
{
    OFS_DIRECTORY_PARAMS dir_params = {{0}};
    STATUS status = ERROR;
    //Webkit directory can be changed using definex.mk change.
    dir_params.remove_dir.pdir_delete_path = (UBYTE*)NETFLIX_STORAGRE_PATH;
    status = APIOfsDirectoryAction(REMOVE_DIRECTORY,dir_params);
    EPGE_DBG(("deleteNetflixPersistedData APIOfsDirectoryAction status = %d", status));
    APIEraseNvramComponentArea(DRM_AREA_NVRAM);
    return status;
}
#endif

#ifdef FEATURE_UPNP_MEDIASERVER
static STATUS getDiskPVRModeStatus(_in_ XINIT_STATE state,
    _in_out_ ENGINE_DISK_PVRMODE *pvr_mode)
{
    BOOLEAN is_full_pvr = FALSE;
    STATUS status = OK;

    if (pvr_mode != NULL)
    {
        if (state == E_XINIT_STATE_LIVE_MODE)
        {
            *pvr_mode = ENGINE_DISK_PVRMODE_LIVE;
        }
        else if (state == E_XINIT_STATE_PVR_MODE)
        {
#ifdef FEATURE_USB_XTVLITE
            /* If the Disk is not connected then the pvr_mode will remain as passed */
            status = PLUGGABLEDEVICE_IsStorageDeviceSupportsFullPVR(ENG_BUS_TYPE_USB,
                        &is_full_pvr);
            if (status == OK)
            {
                if (is_full_pvr == FALSE)
                {
                    *pvr_mode = ENGINE_DISK_PVRMODE_PDL;
                }
                else
                {
                    *pvr_mode = ENGINE_DISK_PVRMODE_PVR;
                }
            }
#else
            *pvr_mode = ENGINE_DISK_PVRMODE_PVR;
#endif /* FEATURE_USB_XTVLITE */
        }
        EPGE_DBG(("getDiskPVRModeStatus status = %d pvr_mode = %d", status, *pvr_mode));
    }

    return status;
}

static void MapEnginePVRModeToUMSPVRMode(_in_ ENGINE_DISK_PVRMODE pvr_mode,
    _out_ UMS_PVR_MODE *ums_pvr_mode)
{
    if (ums_pvr_mode != NULL)
    {
        switch (pvr_mode)
        {
            case ENGINE_DISK_PVRMODE_LIVE:
                *ums_pvr_mode = UMS_PVR_MODE_LIVE;
                break;

            case ENGINE_DISK_PVRMODE_PVR:
                *ums_pvr_mode = UMS_PVR_MODE_PVR;
                break;

            case ENGINE_DISK_PVRMODE_PDL:
                *ums_pvr_mode = UMS_PVR_MODE_PDL;
                break;

            default :
                EPGE_ERROR_DBG(("MapEnginePVRModeToUMSPVRMode: Unhandled pvr_mode %d", pvr_mode));
                break;
        }
    }
}
#endif /*FEATURE_UPNP_MEDIASERVER*/


BOOLEAN ENGAPIClientIsStoreFailedAppInfoEnabled(void)
{
    BOOLEAN store_failed_appinfo_enabled = FALSE;
    store_failed_appinfo_enabled = CLIENT_IsStoreFailedAppInfoEnabled();

    EPGE_DBG(("ENGAPIClientIsStoreFailedAppInfoEnabled: mapped key [%d]", store_failed_appinfo_enabled));
    return store_failed_appinfo_enabled;
}

#ifdef FEATURE_SECURE_NVRAM_CLEAR
STATUS ENGAPIClientGetLEDInfoforSecureNVRAMClear(_out_ UBYTE *num_of_leds, _out_ UBYTE **led_info)
{
    STATUS status = ERROR;
    status = CLIENT_GetLEDInfoforSecureNVRAMClear(num_of_leds, led_info);
    return status;
}

#endif /* FEATURE_SECURE_NVRAM_CLEAR */

#if defined (FEATURE_SECURE_NVRAM_CLEAR) || defined (FEATURE_SECURE_NVRAM_CLEAR_FROM_EPG)

void ENGAPISystemSecureNvramClear(void)
{
    STATUS status = OK;
    USHORT loop_count = 0;
    BOOLEAN epg_xtv_group_area_cleared = FALSE;
    BOOLEAN ivg_casm_bmail_chaining_area_cleared = FALSE;
    APPMGR_SetHandlerList(NULL);
    APPMGR_SetDefaultHandlerList(NULL);

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    /* Clear setting values and credentials for all Pre Integrated OTT APPs */
    if (TRUE != ENGAPIPREINTOTTAPPNotifyReset())
    {
        EPGE_ERROR_DBG(("ENGAPIPREINTOTTAPPNotifyReset Failed to handle OTT APP RESET"));
    }
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

#ifdef FEATURE_DASH_WIDEVINE_DRM
    /* Delete the cert.bin*/
    VGDRM_RemoveWVProvisonCertificate();
    VGDRM_RemoveServiceCertificate();
#endif

#if defined(FEATURE_BLINK_BROWSER)
    if(OK != ENGAPISystemDeleteSTBCache(FEATURE_MASK_WEBKIT))
    {
        status = ERROR;
        EPGE_ERROR_DBG(("ENGAPISystemDeleteSTBCache-- Exit  STATUS[0x%x]", status));
    }
#endif

    /* Notify the NVRAM reset to MDM to update/remove Service logo TOC entry on doing factory reset/Secure NVRAM clear */
#ifdef FEATURE_ENC
    APIMDMNotifyResetInfo();
#endif /* FEATURE_ENC */

    for (loop_count = 1; loop_count < MAX_NVRAM_AREA_TYPE; loop_count++)
    {
        switch (loop_count)
        {
            case EPG_AREA_NVRAM:
            case XTV_AREA_NVRAM:
                EPGE_DBG(("ENGAPISystemSecureNvramClear :  EPG_AREA_NVRAM / XTV_AREA_NVRAM"));
                if (FALSE == epg_xtv_group_area_cleared)
                {
                    status = ResetEPGEngineNvramArea ();
                }
                epg_xtv_group_area_cleared = TRUE;
                break;
            case SE_AREA_NVRAM:
                EPGE_DBG(("ENGAPISystemSecureNvramClear :  SE_AREA_NVRAM "));
#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE) || defined(FEATURE_AUTO_FAVOURITES)
                SEDBM_ClearAllRecords ();
#endif
                break;
            case IVG_AREA_NVRAM:
            case CASM_AREA_NVRAM:
            case EMAIL_AREA_NVRAM:
            case CHAINING_AREA_NVRAM:
                if (FALSE == ivg_casm_bmail_chaining_area_cleared)
                {
                    status = APIEraseNvramComponentArea ((NVRAM_AREA_TYPE)loop_count);
                }
                ivg_casm_bmail_chaining_area_cleared = TRUE;
                break;
            case CI_CASM_AREA_NVRAM:
            case HOST_CFG_AREA_NVRAM:
            case DRM_AREA_NVRAM:
                status = APIEraseNvramComponentArea ((NVRAM_AREA_TYPE)loop_count);
                break;
            default:
                break;
        }
    }
    OSTimeDly(NVRAM_CLEAR_WAIT_TIME);
    APIResetSTB();
}
#endif /* FEATURE_SECURE_NVRAM_CLEAR_FROM_EPG */

 /* Get connectivity state from NWM
   * Note: Application needs to use this funciton only initial bootup.*/
STATUS ENGAPISystemGetConnectivityState(int *connection_state)
{
    EPGE_ENTRY_DBG(("ENGAPISystemGetConnectivityState"));
    STATUS ret_status=ERROR;

#ifdef ALIGN_WITH_OVP
    *connection_state = (int)VWS_NWM_GetConnectionState();
    ret_status = OK;
#endif

    EPGE_DBG(("ENGAPISystemGetConnectivityState: [%d]", *connection_state ));
    EPGE_EXIT_DBG(("ENGAPISystemGetConnectivityState"));
    return ret_status;
}

STATUS ENGAPISystemGetMgwClientState(UBYTE *mgw_client_state)
{
    STATUS status = ERROR;

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    if(mgw_client_state != NULL)
    {
        status = ENGAPIMGWClientGetState(mgw_client_state);
    }
#endif

    EPGE_DBG(("ENGAPISystemGetMgwClientState : mgw_client_state %d", *mgw_client_state ));

    return status;
}

STATUS ENGAPISystemCloseAllMediaDevice(void)
{
    STATUS status = ERROR;
    EPGE_DBG(("ENGAPISystemCloseAllMediaDevice START"));

    f_IsMediaDevInSharedMode = TRUE;

    status = APIControlHardwareDevices(HDW_CTRL_ACTION_CLOSE_MEDIA_DEVICES);

    EPGE_DBG(("ENGAPISystemCloseAllMediaDevice END"));
    return status;
}


/*
* Description : Set the required STB system mode as external app to the System mode library.
* Prerequisites : The API library has been initialized.
* Parameters : None
*
* Return :      0 to indicate success, or -1 to indicate an error with errno
*               set to one of the following error conditions:

*               ENOMEM - Insufficient memory to complete the operation.
*
* Note: if the same systemMode is called again, with current code, we are sending it to helpers.
*
*/

STATUS ENGAPISystemSwitchXSystemModeExternal(void)
{
    STATUS status = ERROR;
    EPGE_DBG(("ENGAPISystemSwitchXSystemModeExternal START"));

    status = APIXSwitchSystemModeExternal();

    EPGE_DBG(("ENGAPISystemSwitchXSystemModeExternal END"));
    return status;

}

/*
* Description : Set the required STB system mode as IUX ie CDI mode to the System mode library.
* Prerequisites : The API library has been initialized.
* Parameters : None
*
* Return :      0 to indicate success, or -1 to indicate an error with errno
*               set to one of the following error conditions:

*               ENOMEM - Insufficient memory to complete the operation.
*
* Note: if the same systemMode is called again, with current code, we are sending it to helpers.
*
*/

STATUS ENGAPISystemSwitchXSystemModeApp(void)
{
    STATUS status = ERROR;
    EPGE_DBG(("ENGAPISystemSwitchXSystemModeApp START"));

    status = APIXSwitchSystemModeApp();

    EPGE_DBG(("ENGAPISystemSwitchXSystemModeApp END"));
    return status;

}


STATUS ENGAPISystemOpenAllMediaDevice(void)
{
    STATUS status = OK;
    EPGE_DBG(("ENGAPISystemOpenAllMediaDevice START"));

    if(f_IsMediaDevInSharedMode == TRUE)
    {
        status = APIControlHardwareDevices(HDW_CTRL_ACTION_OPEN_MEDIA_DEVICES);
        EPGE_DBG(("ENGAPISystemOpenAllMediaDevice ENGAPIStorageSetAudioVolume"));
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
        if (status == OK)
        {
            ENGAPIPREINTOTTAPP_ApplyOTTCacheSettings();
        }
#endif
    }

    EPGE_DBG(("ENGAPISystemOpenAllMediaDevice END"));
    return status;
}

STATUS ENGAPISystemEnableGFXClients(BOOLEAN gfx_enable)
{
    STATUS status = OK;
    BOOLEAN control_nds_gfx_clients = FALSE;
#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
    /* f_is_wm_plane_destroyed - to check Watermark destroy or not */
    static BOOLEAN f_is_wm_plane_destroyed = FALSE;
    WM_STATUS wm_status = WM_STATUS_FAILED;
#endif
    EPGE_DBG(("ENGAPISystemEnableGFXClients START"));
    control_nds_gfx_clients = CLIENT_ControlNdsGFXClients();
    if(control_nds_gfx_clients == TRUE)
    {
        do
        {
            status = APPSTATE_EnableGFXClients(gfx_enable);
            if(OK != status)
            {
                EPGE_ERROR_DBG(("ENGAPIAppStateEnableGFXClients Failed status = %u",status));
                break;
            }

            status = APIEnableGFXClients(gfx_enable);
            if(OK != status)
            {
                EPGE_ERROR_DBG(("APIEnableGFXClients Failed status = %u",status));
                break;
            }
        }while(0);
    }
#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
    /* Whenever we launch OTT APPS.
     * MW has to close all the CDI device and while exiting need to open all CDI device.
     * so while launching ott apps we need to destroy watermark plane and canvas
     * so While exiting ott apps we need to init watermark plane and canvas.
     */
    if(FALSE == gfx_enable)
    {
        /* Disable WaterMark */
        wm_status = WaterMark_API_Disable_Wm(0);
        if(wm_status == WM_STATUS_SUCCESS)
        {
            /* By passing FALSE it will Destroy WaterMark plane */
            if (FALSE == f_is_wm_plane_destroyed)
            {
                /* Destroy WaterMark plane*/
                wm_status = WaterMark_API_Trigger_Wm(FALSE);
                if(WM_STATUS_SUCCESS != wm_status)
                {
                    EPGE_ERROR_DBG(("ENGAPIAppStateEnableGFXClients: DESTROY Plane via WaterMark_API_Trigger_Wm Failed gfx_enable:%d status = 0X%X",
                                        gfx_enable, wm_status));
                }
                else
                {
                    f_is_wm_plane_destroyed = TRUE;
                    EPGE_DBG(("ENGAPIAppStateEnableGFXClients: DESTROY Plane via WaterMark_API_Trigger_Wm succeeded gfx_enable:%d status = 0X%X",
                                        gfx_enable, wm_status));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIAppStateEnableGFXClients: already plane got Destroyed wm_plane_destroyed:%d ",
                                f_is_wm_plane_destroyed));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIAppStateEnableGFXClients: WaterMark_API_Disable_Wm Failed status = 0X%X", wm_status));
        }
    }
    else if (TRUE == gfx_enable)
    {
        /* By passing TRUE it will Init WaterMark plane.
         * Also Internally,it will enable the watermark so there is no need to explicitly enable.*/
        if (TRUE == f_is_wm_plane_destroyed)
        {
            /* INIT WaterMark plane */
            wm_status = WaterMark_API_Trigger_Wm(TRUE);
            if(WM_STATUS_SUCCESS != wm_status)
            {
                EPGE_ERROR_DBG(("ENGAPIAppStateEnableGFXClients: INIT Plane via WaterMark_API_Trigger_Wm Failed gfx_enable:%d status = 0X%X",
                                        gfx_enable, wm_status));
            }
            else
            {
                EPGE_DBG(("ENGAPIAppStateEnableGFXClients: INIT Plane via WaterMark_API_Trigger_Wm succeeded gfx_enable:%d status = 0X%X",
                                        gfx_enable, wm_status));
                f_is_wm_plane_destroyed = FALSE;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIAppStateEnableGFXClients: watermark plane still not destroyed wm_plane_destroyed :%d ",
                            f_is_wm_plane_destroyed));
    }
#endif
    EPGE_DBG(("ENGAPISystemEnableGFXClients END"));
    return status;
}

/***************************************************************************************
* Function:      ENGAPISystemGetClientRandomizedDelayDuration()
* Inputs:        client_ID - define in "CLIENT_ID_FOR_RANDOM_DELAY"
* Ouputs:        random_client_action_delay - in millisecond within the range
*                [0 to value define in CFG file section "CLIENT_RANDOM_DELAY_DURATION" or the
*                 default value define in "f_default_client_delay" array]
* Returns:       STATUS
* Description:   This function open the client cfg file and read the randomization value define
* in section "CLIENT_RANDOM_DELAY_DURATION" and call M/W API to generate the unique random number based
* SHA256 algorithum. If in any case m/W returns error or system not able to read duration from CFG file
* then standard rand() function will be called to generate the random number with range.
*
***************************************************************************************/

STATUS ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *random_client_action_delay)
{
    STATUS ret_val = ERROR;
    uint32_t client_config_delay_duration = 0;
    CA_STB_IDENTITY_EX ca_stb_identity = {{0}};

    EPGE_DBG(("ENGGetSystemClientRandomizedDelayDuration START"));
    EPGE_DBG(("ENGGetSystemClientRandomizedDelayDuration : client_id %d", client_id));

    if(client_id < CLIENT_ID_INVALID && client_id >= 0 && random_client_action_delay != NULL)
    {
        *random_client_action_delay = 0;
        /*get the client action delay value in seconds from config file*/
        if(OK == CLIENT_getActionDelayDuration(client_id, &client_config_delay_duration))
        {
            /*pass delay as seconds and get randomizied value from SHA as Milliseconds */
            if ( APICaGetCaSTBIDEx(&ca_stb_identity) == GCA_OK && client_config_delay_duration > 0)
            {
                if(HASHIG_STATUS_OK == APIGetRandTimeBasedOnSTBIDsha256HashKey( &ca_stb_identity, client_config_delay_duration, random_client_action_delay))
                {
                    ret_val = OK;
                }
            }
        }
       /* In case of API fail to read duration or STBID or SHA algo fails then standard rand function will be call  */
       if (ret_val != OK)
       {
           EPGE_DBG(("API failed so running default logic client_config_delay_duration %d",client_config_delay_duration));
           SetSrandSeed();
           *random_client_action_delay = rand() % (client_config_delay_duration * NUMBER_OF_MILLISECONDS_PER_SEC);
           ret_val = OK;
       }
    }

    EPGE_DBG(("ENGGetSystemClientRandomizedDelayDuration : random_client_action_delay %d", *random_client_action_delay));
    EPGE_DBG(("ENGGetsystemClientRandomizedDelayDuration END"));

    return ret_val;
}

/* Callback to notify SE Status through TMS to Application(QML) */
void ENGAPISystemRegisterTMSSEHandler(_in_ SubscriptionExpirationHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterTMSSEHandler"));
    EPGE_DBG(("ENGAPISystemRegisterTMSSEHandler:Input: Handler Address[%p]", handler));

    NotifyTMSSubscriptionExpirationHandler = handler;
    EPGE_EXIT_DBG(("ENGAPISystemRegisterTMSSEHandler"));
}

/*Register the SE function from application to VideoGuard*/
STATUS ENGAPISystemStartMonitoringSE(void)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemStartMonitoringSE"));
    EPGE_DBG(("ENGAPISystemStartMonitoringSE:Input: Handler Address[%p]", NotifyTMSSubscriptionExpirationHandler));

    /* Register handler to get Subscription Expiry event notification */
    ENGAPIVideoguardRegisterTMSSEHandler(NotifyTMSSubscriptionExpirationHandler);
    EPGE_EXIT_DBG(("ENGAPISystemStartMonitoringSE"));
    return status;
}

/* Function which indicates whether UI_UX APP is active or not*/
STATUS ENGAPISystemIsApplicationActive(BOOLEAN *is_app_active)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPISystemIsApplicationActive"));

    if(NULL != is_app_active)
    {
        *is_app_active = f_native_app_is_active;
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISystemIsApplicationActive : payload NULL ERROR"));
    }

    EPGE_EXIT_DBG(("ENGAPISystemIsApplicationActive"));
    return status;
}

STATUS ENGAPISystemRegisterApplicationActiveStatus(BOOLEAN app_status)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterApplicationActiveStatus"));
    EPGE_DBG(("ENGAPISystemRegisterApplicationActiveStatus:Input: app_status[%d]", app_status));

    /* Resend Active Reminder notification */
    LPS_API_MonitorReminderNotification(app_status);

    f_native_app_is_active = app_status;
    EPGE_EXIT_DBG(("ENGAPISystemRegisterApplicationActiveStatus"));
    return status;
}

/* API to check whether system has valid time or not */
BOOLEAN ENGAPISystemIsTimeValid(void)
{
    return APPBASE_IsSystemTimeAvailable();
}

/* Callback to notify Battery status through TMS to Application(QML) */
void ENGAPISystemRegisterTMSBatteryStatusHandler(_in_ RCUBatteryStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterTMSBatteryStatusHandler"));
    EPGE_DBG(("ENGAPISystemRegisterTMSBatteryStatusHandler: Handler[%p]", handler));

    NotifyTMSBatteryStatusHandler = handler;
    EPGE_EXIT_DBG(("ENGAPISystemRegisterTMSBatteryStatusHandler"));
}

STATUS ENGAPISystemRegisterBatteryStatus(_in_ BOOLEAN battery_status)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPISystemRegisterBatteryStatus"));
    EPGE_DBG(("ENGAPISystemRegisterBatteryStatus:Input: battery_status[%d]", battery_status));

#ifdef FEATURE_RCU_LOW_BATTERY
    if (TRUE == battery_status)
    {
        NotifyBatteryStatusHandler = NotifyTMSBatteryStatusHandler;
    }
    else
    {
        NotifyBatteryStatusHandler = NULL;
    }
#endif /* FEATURE_RCU_LOW_BATTERY */

    EPGE_EXIT_DBG(("ENGAPISystemRegisterBatteryStatus"));
    return status;
}

/* Here event takes EV_IR_KEY */
STATUS ENGAPISystemLowBatteryHandler(_in_ ULONG event)
{
    STATUS  ret_status = STATUS_CONTINUE;
#ifdef FEATURE_RCU_LOW_BATTERY
    ULONG   *virtual_key_event_list = NULL;
    BOOLEAN is_virtual_key = FALSE;
    UBYTE   key_event_count = 0;
    UBYTE   loop_count = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemLowBatteryHandler"));

    EPGE_DBG(("ENGAPISystemLowBatteryHandler: event: %d is_low_battery: %d", event, f_is_low_battery));

    /* This condition check will pass only if the current battery status is low battery
       or EPG has snoozed low battery notification. Or the current event is
       RCU low battery event.
    */
    if ((f_is_low_battery == TRUE) || (event == EV_IR_RCU_LOW_POWER) || isBluetoothLowBattery())
    {
        /* If project has defined the virtual keys for BLE pairing and connection assistance,
           these keys are not required for full battery detection.*/
        if (OK == CLIENT_GetVirtualKeyEventList(&virtual_key_event_list, &key_event_count))
        {
            for (loop_count = 0; loop_count < key_event_count; loop_count ++)
            {
                if (virtual_key_event_list[loop_count] == event)
                {
                    is_virtual_key = TRUE;
                    EPGE_DBG(("ENGAPISystemLowBatteryHandler: Received virtual key"));
                    break;
                }
            }
        }
        if (FALSE == is_virtual_key)
        {
            (void) ENGAPISystemDebounceLowBatteryKey(&event);
        }
        if (event == EV_IR_RCU_LOW_POWER)
        {
            ret_status = OK;
        }
    }
    EPGE_EXIT_DBG(("ENGAPISystemLowBatteryHandler"));
#endif /* FEATURE_RCU_LOW_BATTERY */
    return ret_status;
}

STATUS ENGAPISystemProcessFactoryReset(void)
{
    STATUS          status = OK;
    ULONG           reset_user_settings = E_NV_ALL_USER_SETTINGS;
#if defined(ENABLE_DRM_SUPPORT) && defined(ALIGN_WITH_OVP)
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_OK;
    uint32_t        drm_handle = VGC_INVALID_OBJECT_HANDLE;

    VGDRM_Support_GetActivationObjectHandle(&drm_handle);
    dsam_status = VGC_DSAM_Activation_PerformOperation(drm_handle,VGC_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND);
    EPGE_DBG(("ENGAPISystemProcessFactoryReset: VGC_DSAM_Activation_PerformOperation: dsam_status %d", dsam_status));

    if(dsam_status != VGC_DSAM_STATUS_OK)
    {
        EPGE_ERROR_DBG(("ENGAPISystemProcessFactoryReset: DRM Deactivation duing Factory Reset was failed "));
    }

#ifdef FEATURE_DASH_WIDEVINE_DRM
    /* Delete the cert.bin*/
    VGDRM_RemoveWVProvisonCertificate();
    VGDRM_RemoveServiceCertificate();
#endif
#ifdef FEATURE_BLINK_BROWSER
    if(OK != ENGAPISystemDeleteSTBCache(FEATURE_MASK_WEBKIT))
    {
        status = ERROR;
        EPGE_DBG(("ENGAPISystemProcessFactoryReset: ENGAPISystemDeleteSTBCache:-status[0x%x]", status));
    }
#endif
#endif
    /* Clear the download EMM info from persistence */
    if (APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_REMOVE, NULL) != OK)
    {
        EPGE_ERROR_DBG(("ENGAPISystemProcessFactoryReset: Software download EMM persistence is either not present or remove failed"));
    }
#ifdef FEATURE_BLUETOOTH
    (void) ENGAPIBluetoothClearStorage();
#endif /* FEATURE_BLUETOOTH */

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    /* Clear setting values and credentials for all Pre Inetgrated OTT APPs */
    if (TRUE != ENGAPIPREINTOTTAPPNotifyReset())
    {
        EPGE_ERROR_DBG(("ENGAPISystemProcessFactoryReset: ENGAPIPREINTOTTAPPNotifyReset Failed to notify OTT APP RESET"));
    }
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

#ifdef ENABLE_AVS_SUPPORT
    VC_HandleFactoryResetEventWrapper();
#endif

#if (defined ENABLE_REF_API_SUPPORT && defined ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT)
    APPENGINE_TMS_SendMGWSystemState(REF_DEVICES_NVRAM_RESET_STATUS, REF_DEVICES_NVRAM_RESET_INPROGRESS);
#endif /* ENABLE_REF_API_SUPPORT && ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT */

    /* Notify the NVRAM reset to MDM to update/remove Service logo TOC entry on doing factory reset/Secure NVRAM clear */
#ifdef FEATURE_ENC
    APIMDMNotifyResetInfo();
#endif /* FEATURE_ENC */

#ifdef FEATURE_CMAF_2_0
    /* Do the storage reset sync when the reset via system key action defined for the project. */
    if (TRUE == IsFactoryResetViaSystemKeyActionDefined())
    {
        /* Avoiding the issue of "video blank for a moment and resume for 2 to 3 seconds during storage reset" */
        (void)ENGAPIStreamStateStopDecoder();

        /* Block VWS request before clearing user settings */
#ifdef ENABLE_REF_API_SUPPORT
        VWSS_API_Enable_RequestsBlock();
#endif /* ENABLE_REF_API_SUPPORT */

        STORAGE_HandleFactoryReset((void *)&reset_user_settings);
    }
    else
#endif /* FEATURE_CMAF_2_0 */
    {
        /* Doing on async to respond to the VWS request faster before timeout.
         * This is added to retain the legacy behaviour where some STB with low configuration might take time
         * to reset and VWS request might be timed out */
        if (OK != (status = ENGAPIStorageResetSettingsAsync()))
        {
            EPGE_ERROR_DBG(("ENGAPISystemProcessFactoryReset: ENGAPIStorageResetSettingsAsync Failed, status[%d]", status));
        }
        else
        {
            /* Block VWS request before clearing user settings */
#ifdef ENABLE_REF_API_SUPPORT
            VWSS_API_Enable_RequestsBlock();
#endif /* ENABLE_REF_API_SUPPORT */
        }
    }

    EPGE_DBG(("ENGAPISystemProcessFactoryReset: status:%d", status));
    EPGE_EXIT_DBG(("ENGAPISystemProcessFactoryReset"));
    return status;
}

STATUS ENGAPISystemRegisterVwsEventStatus(_in_ BOOLEAN vws_event_status)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPISystemRegisterVwsEventStatus"));
    EPGE_DBG(("ENGAPISystemRegisterVwsEventStatus:Input: vws_event_status[%d]", vws_event_status));

#if (defined ENABLE_VWS_SUPPORT && defined ENABLE_REF_API_SUPPORT)
    VWSC_API_RegisterEventStatus(vws_event_status);
#endif /* ENABLE_VWS_SUPPORT && ENABLE_REF_API_SUPPORT */

    EPGE_EXIT_DBG(("ENGAPISystemRegisterVwsEventStatus"));
    return status;
}

/*Function to set household id once notified from QML*/
STATUS ENGAPISystemSetSTBHouseholdId(const char* household_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPISystemSetSTBHouseholdId"));

    if(NULL == household_id)
    {
        EPGE_ERROR_DBG(("ENGAPISystemSetSTBHouseholdId: household id is empty"));
        status = ERROR;
    }
    /* Notify the household ID  to TMS */
    if(f_notifyTMSHouseholdIdChange != NULL)
    {
        f_notifyTMSHouseholdIdChange(household_id);
    }

    EPGE_EXIT_DBG(("ENGAPISystemSetSTBHouseholdId"));
    return status;
}

/* Returns true if Card Authorization EMM is Valid.
   EMM will be invalid on the start of the day specified in EMM (Example: 30-Jun-2021 00:00)*/
BOOLEAN SYSTEM_isCardAuthCheckByPassEMMValid(void)
{
    ULONG current_time = INVALID_TIME; /* in seconds */

    ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);
    EPGE_DBG(("SYSTEM_isCardAuthCheckByPassEMMValid: f_card_auth_bypass_emm_expiration_date[%lu] current_time[%lu]",
               f_card_auth_bypass_emm_expiration_date, current_time));

    return ((f_card_auth_bypass_emm_expiration_date != 0) && (f_card_auth_bypass_emm_expiration_date > current_time)) ? TRUE : FALSE;
}

STATUS SYSTEM_HandleByPassAuthCheckForOttAppLaunch(_in_ void *payload)
{
    STATUS status = ERROR;
    EPGE_DBG(("SYSTEM_HandleByPassAuthCheckForOttAppLaunch"));

    if (NULL != payload)
    {
         status = ParseHandleByPassAuthCheckForOttAppLaunchEMMPayload((UBYTE *)payload);
    }

    return status;
}

#ifdef FEATURE_CMAF_2_0
/* AP_EV_MISC_GFX_KEY_EVENT */
void SYSTEM_HandleGfxKeyEvents(_in_ void *payload)
{
    PL_KEY_HCI  *pl_key = (PL_KEY_HCI *)payload;
    ULONG       event = 0U;

    EPGE_DBG(("SYSTEM_HandleGfxKeyEvents"));

    if (NULL != pl_key)
    {
        event = pl_key->key_event;
        EPGE_DBG(("SYSTEM_HandleGfxKeyEvents: key 0x%X state: %d", event, pl_key->key_state));

        /* Notify key to Auto standby module */
#ifdef FEATURE_AUTO_STANDBY
        AutoStandby_GfxKeyEvent();
#endif /* FEATURE_AUTO_STANDBY */

#ifdef FEATURE_RCU_LOW_BATTERY
        if (KEY_UP == pl_key->key_state) /* Process only key up */
        {
            /* Convert HDI key to CDI key */
            if (HDI_EV_IR_KEY_LOW_BATTERY == event)
            {
                event = EV_IR_RCU_LOW_POWER;
                EPGE_DBG(("SYSTEM_HandleGfxKeyEvents: low battery key received"));
            }
            else if (IS_KEY_IR_PRIVATE(event))
            {
                event = (event - HDI_EV_IR_KEY_PRIVATE_000) + EV_IR_KEY_PRIVATE_000;
            }
            else
            {
                EPGE_DBG(("SYSTEM_HandleGfxKeyEvents: HDI key to IR key mapping will be done when required, event: %d", event));
            }
            (void)ENGAPISystemLowBatteryHandler(event);
        }
#endif /* FEATURE_RCU_LOW_BATTERY */
#ifdef FEATURE_ANALYTICS_LOGGER
        if (HDI_EV_IR_KEY_STANDBY == event && KEY_DOWN == pl_key->key_state)
        {
            /* dCTAP error handling on standby key */
            CRASH_HANDLER_HandleErrorOnStandbyKey();
        }
#endif  /* FEATURE_ANALYTICS_LOGGER */
    }
}

STATUS SYSTEM_HandleSystemKeyActionReboot(void)
{
#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "system: SYSTEM_HandleSystemKeyActionReboot: Rebooting STB\n");
#endif

    APIResetSTB();
    return OK;
}

static BOOLEAN IsFactoryResetViaSystemKeyActionDefined(void)
{
    BOOLEAN is_defined = FALSE;
    USHORT  key_index = 0;

    for (key_index = 0; key_index < f_current_key_action_info.num_action; key_index ++)
    {
        if ((SYSTEM_ACTION_FACTORY_RESET == f_current_key_action_info.key_action_list[key_index].action_on_long_key) ||
            (SYSTEM_ACTION_FACTORY_RESET == f_current_key_action_info.key_action_list[key_index].action_on_single_key))
        {
            is_defined = TRUE;
            break;
        }
    }
#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "system: IsFactoryResetViaSystemKeyActionDefined: is_defined[%d]\n", is_defined);
#endif
    return is_defined;
}

static STATUS SearchInSystemKeyActionConfigList(_in_ ULONG                     key_event,
                                                _out_ SYSTEM_KEY_ACTION_CONFIG *key_action)
{
    STATUS  status = ERROR;
    USHORT  key_index = 0;

    for (key_index = 0; key_index < f_current_key_action_info.num_action; key_index ++)
    {
        if (f_current_key_action_info.key_action_list[key_index].hdi_key == key_event)
        {
            status = OK;
            *key_action = f_current_key_action_info.key_action_list[key_index];
            break;
        }
    }
    return status;
}

static STATUS ProcessSystemKeyAction(_in_ PL_KEY_HCI  *pl_key)
{
    STATUS                      status = OK;
    ULONG                       time_diff_in_ticks = 0;
    SYSTEM_KEY_ACTION_CONFIG    key_action = {0};

    if (OK == (status = SearchInSystemKeyActionConfigList(pl_key->key_event, &key_action)))
    {
        switch (pl_key->key_state)
        {
            case KEY_DOWN:
            {
                if (0 != f_current_key_action_info.hdi_key)
                {
                    EPGE_DBG(("ProcessSystemKeyAction: Multiple keys pressed...  resetting f_current_key_action_info.. "));
                    f_current_key_action_info.hdi_key = 0;
                    f_current_key_action_info.key_pressed_time_in_ticks = 0;
                }
                else
                {
                    f_current_key_action_info.hdi_key = pl_key->key_event;
                    f_current_key_action_info.key_pressed_time_in_ticks = OSTimeGet();
                }
            }
                break;

            case KEY_UP:
            {
                if (pl_key->key_event == f_current_key_action_info.hdi_key)
                {
                    time_diff_in_ticks = OSTimeGet() - f_current_key_action_info.key_pressed_time_in_ticks;
                    if ((SYSTEM_ACTION_UNKNOWN != key_action.action_on_long_key) &&
                        (time_diff_in_ticks >= (key_action.duration_in_sec * TICKS_PER_SECOND)))
                    {
                        /* KEY_UP case..Time elapsed.. Initiating the action */
                        status = f_system_key_action_handler[key_action.action_on_long_key].handler();
                    }
                    else if (SYSTEM_ACTION_UNKNOWN != key_action.action_on_single_key)
                    {
                        /* KEY_UP case.. Initiating the action */
                        status = f_system_key_action_handler[key_action.action_on_single_key].handler();
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ProcessSystemKeyAction: KEY_UP received. Action not proper or time not elapsed"));
                        f_current_key_action_info.hdi_key = 0;
                        f_current_key_action_info.key_pressed_time_in_ticks = 0;
                    }
                }
            }
                break;

            case KEY_REPEAT:
            {
                if (pl_key->key_event == f_current_key_action_info.hdi_key)
                {
                    time_diff_in_ticks = OSTimeGet() - f_current_key_action_info.key_pressed_time_in_ticks;
                    if ((SYSTEM_ACTION_UNKNOWN != key_action.action_on_long_key) &&
                        (time_diff_in_ticks >= (key_action.duration_in_sec * TICKS_PER_SECOND)))
                    {
                        /* KEY_REPEAT case..Time elapsed.. Initiating the action */
                        status = f_system_key_action_handler[key_action.action_on_long_key].handler();
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ProcessSystemKeyAction: Repeat event recieved for non-configured key...resetting f_current_key_action_info"));
                    f_current_key_action_info.hdi_key = 0;
                    f_current_key_action_info.key_pressed_time_in_ticks = 0;
                }
            }
                break;

            default:
            {
                EPGE_ERROR_DBG(("ProcessSystemKeyAction: Wrong Key state[%d] !!", pl_key->key_state));
            }
            break;
        }
    }
    return status;
}

static STATUS GfxKeyEventCallback(GfxKeyEventInfo *event_info)
{
    STATUS  status = ERROR;

    EPGE_DBG(("GfxKeyEventCallback"));

    if ((NULL != event_info) && (NULL != event_info->payload))
    {
        /* Check for system key action if defined */
        if ((f_current_key_action_info.num_action > 0) &&
            (OK == ProcessSystemKeyAction((PL_KEY_HCI *)event_info->payload)))
        {
            status = OK;
        }
        else
        {
            status = APISendSelfEvent(AP_EV_MISC_GFX_KEY_EVENT,
                        (void *)event_info->payload, (int)sizeof(PL_KEY_HCI));
            if (status != OK)
            {
                EPGE_ERROR_DBG(("GfxKeyEventCallback: Failed to post "
                    "AP_EV_MISC_GFX_KEY_EVENT status: %d", status));
            }
        }
    }
    return status;
}

static void RegisterGfxKeyEvents(void)
{
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    f_gfx_key_client_handle = APIGFXKeyEvent_RegisterKeyEvents(
                                    GfxKeyEventCallback, GFX_INPROC_CLIENT_TYPE_PASSIVE);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE  */

    EPGE_DBG(("RegisterGfxKeyEvents: handle: %d", f_gfx_key_client_handle));
    if (f_gfx_key_client_handle != 0)
    {
        /* Populate key_action_list based on client config */
        if (OK == CLIENT_GetSystemKeyActionConfig(&f_current_key_action_info.key_action_list,
                    &f_current_key_action_info.num_action))
        {
            EPGE_DBG(("RegisterGfxKeyEvents: CLIENT_GetSystemKeyActionConfig: num_action: %d",
                f_current_key_action_info.num_action));
        }
    }
}
#endif /* FEATURE_CMAF_2_0 */

/*
 * EMM Format
 * ==========
 * 2H - [1 byte] Descriptor Tag value ox1A
 * 2H - [1 byte] Payload length 0x06
 * 2H - [1 byte] Subtype 0x25
 * 2H - [1 byte] Data length 0x04
 * 12A -[4 bytes] Start Date/Time (YYYYMMDD) in packed BCD format
 *
 * The conversion from BCD to decimal is needed as the values got from
 * EMM for the Start Date/Time are considered as hex. For Ex: say the feature
 * date/time is 2021/06/30 then it will be received as 0x20 0x21 0x06 0x30
 * Which needs the BCD to decimal conversion to get the actual date/time.
 *
 * Example of EMM data
 * Desc | Len | ActType | DataLen |  Year     | Month | Date
 * 0x1A | 0x06| 0x25    | 0x04    | 0x20 0x21 | 0x06  | 0x30
 */
static STATUS ParseHandleByPassAuthCheckForOttAppLaunchEMMPayload(_in_ UBYTE *payload)
{
    STATUS status = ERROR;
    UBYTE payload_length = 0;
    int bytes_to_skip = BYPASS_CARD_AUTH_EMM_BYTES_TO_SKIP;
    USHORT years = 0;
    UBYTE months = 0;
    UBYTE days = 0;

    EPGE_DBG(("ParseHandleByPassAuthCheckForOttAppLaunchEMMPayload"));

    /* read payload data length from payload */
    payload_length = *(UBYTE *)(payload + bytes_to_skip);
    bytes_to_skip += NVRAM_BYTE;

    EPGE_DBG(("ParseHandleByPassAuthCheckForOttAppLaunchEMMPayload: payload data length[0x%X]", payload_length));

    if (payload_length >= BYPASS_CARD_AUTH_EMM_PAYLOAD_LENGTH)
    {
        EPGE_DBG(("ParseHandleByPassAuthCheckForOttAppLaunchEMMPayload: payload:: %X %X %X %X %X %X %X %X", payload[0],
        payload[1], payload[2], payload[3], payload[4], payload[5], payload[6], payload[7]));

        PAYLOAD_COPY(&years, (payload + bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
        APPBASE_ChangeEndianShort(&years);
        years = (USHORT)APPBASE_ConvertBCDtoDecimal((ULONG)years);

        PAYLOAD_COPY(&months, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
        months = (UBYTE)APPBASE_ConvertBCDtoDecimal((ULONG)months);

        PAYLOAD_COPY(&days, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
        days = (UBYTE)APPBASE_ConvertBCDtoDecimal((ULONG)days);

        /* Convert the date/time format to seconds */
        APPBASE_ConvertJupiterDateToSeconds(years, months, days, 0, 0, 0,
                                &f_card_auth_bypass_emm_expiration_date);

        EPGE_DBG(("ParseHandleByPassAuthCheckForOttAppLaunchEMMPayload: Year[%d] Month[%d] Date[%d] Expiry[%lu]",
            years, months, days, f_card_auth_bypass_emm_expiration_date));
        status = OK;
    }

    EPGE_DBG(("ParseHandleByPassAuthCheckForOttAppLaunchEMMPayload status = %d", status));
    return status;
}

STATUS ENGAPISystemSetAppExclusiveArea(OSD_WINDOW *exclusive_area)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemSetAppExclusiveArea"));

    if(NULL != exclusive_area)
    {
        EPGE_DBG(("ENGAPISystemSetAppExclusiveArea: Input: [(x,y), (w,h)] = [(%u,%u), (%u,%u)]", exclusive_area->x, exclusive_area->y, exclusive_area->width, exclusive_area->height));

        status = APISetAppExclusiveArea(exclusive_area);
    }

    EPGE_EXIT_DBG(("ENGAPISystemSetAppExclusiveArea"));

    return status;
}

