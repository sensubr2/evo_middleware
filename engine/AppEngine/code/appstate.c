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
*  Task/Module Name    :  App Satate Machine Module                           *
*  File Name           :  AppState.c                                          *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG/ITV App state machine    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.44  $$Author:   baskara  $$Date:   Aug 27 2007 15:56:06  $ *
*                                                                             *
******************************************************************************/


#include <time.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "n3t309.h"

/* Middleware specific includes */
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apiscrmn.h"
#include "apisvm.h"
#include "apigfx.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "api_eve.h"
#include "apihdtv.h"
#include "api_dvci.h"
#include "apidbm.h"
#include "api_ieng.h"
#include "apicdb.h"
#include "apixdbg.h"
#include "apidld.h"
#include "apidlddg.h"
#include "apidev.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "api_vod.h"
#include "apioig.h"
#include "apierror.h"
#ifdef FEATURE_VOICE_RECOGNITION
#include "api_voice_recog.h"
#endif
#ifdef FEATURE_VOICE_COMMAND
#include "vcpwsc_api.h"
#endif /* FEATURE_VOICE_COMMAND */
#ifdef FEATURE_REMOTE_QUICKSET
#include "rqs_api.h"
#endif /* FEATURE_REMOTE_QUICKSET */

#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
#include "mspif.h"
#endif

#include "apiusrio.h"
#include "apimodem.h"
#include "api_upnp.h"
#include "apicc.h"
#include "apicontext.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_MOCA_SUPPORT
#include "moca_api.h"
#include "moca.h"
#endif /* FEATURE_MOCA_SUPPORT */

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* LPS */
#include "lpsapi_init.h"


/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "cfg.h"
#include "appevent.h"
#include "appbase.h"
#include "states.h"
#include "parental.h"
#include "textrev.h"
#include "istorage.h"
#include "dvbsim.h"
#include "onsim.h"
#include "keyboard.h"
#include "palette.h"
#include "system.h"
#include "stream.h"
#include "dvbeim.h"
#include "appinit.h"
#ifdef FEATURE_REPORT_STB_PUBLIC_IP
#include "subscribermanagement.h"
#endif
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "leddisplaycontroller.h"
#include "frontpanel.h"
#include "vfdfrontpanel.h"
#include "sevensegmentdisplay.h"
#include "ledfrontpanel.h"
#include "azlisting.h"
#include "extevtsearch.h"
#include "pluggabledevice.h"
#include "xtvpluggabledevice.h"
#include "xtvdevicevalidation.h"
#include "itvevent.h"
#include "videoguard.h"
#include "wifi.h"
#include "favourites.h"
#include "profile.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "diagnostics.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#include "urcm.h"
#include "appurcm.h"
#endif
#endif
#include "tpsvcaquisition.h"
#include "mediaplayer.h"
#include "playerbase.h"
#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"         /* For DAI_PROBE*/
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

#ifdef FEATURE_SWM_SUPPORT
#include "transportstream.h"
#endif /* FEATURE_SWM_SUPPORT */

#ifdef FEATURE_APPSTORE
#include "appinfo.h"
#include "serviceaccesslayer.h"
#endif

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif
/* BEGIN_IRIS_CLIENT  */
/* PURPOSE:   To handle IRIS-SDK Ad probe details with IRIS daignostics screen*/
#if defined (FEATURE_DAI_SDK) || defined (IRIS_CLIENT)
#include "adssubst.h"
#endif
/* END_IRIS_CLIENT  */
#ifdef FEATURE_VOICE_COMMAND
#include "voicecommand.h"
#endif /* FEATURE_VOICE_COMMAND */
#ifdef FEATURE_VOICE_RECOGNITION
#include "voicerecognition.h"
#endif /* FEATURE_VOICE_RECOGNITION */
#ifdef FEATURE_REMOTE_QUICKSET
#include "rcuconfig.h"
#endif /* FEATURE_REMOTE_QUICKSET */

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "db_client_api.h"
#include "dbsadapter.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "db_init.h"
#include "dp_db_planner.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrquery.h"
#include "pvrwrap_ctlg.h"
#include "pvrnvctlg.h"
#endif /* FEATURE_PPVR_SUPPORT */
#else
#include "sdbmadapter.h"
#endif /* ENABLE_EMD_SUPPORT */

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
#include "player.h"
#include "mphttpagent.h"
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

#ifdef FEATURE_IP_SUPPORT
#include "appip.h"
#include "ip.h"
#endif /* FEATURE_IP_SUPPORT */

#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
#include "session.h"
#endif

#include "biss.h"
#include "data2ird.h"
#include "brow_lib.h"

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#include "advsearch.h"

#ifdef FEATURE_OVERLAY_APP
#include "overlayapp.h"
#endif /* FEATURE_OVERLAY_APP */
#include "eitschscanstore.h"
#include "pmm.h"
#include "swdownload.h"

#ifdef FEATURE_GIRGIT_MANAGER
#include "girgitmanageradapter.h"
#include "gimapi.h"
#endif

#ifdef DROID_DEBUG
#include "nativeunittest.h"
#endif

#ifdef FEATURE_PROMO_EX_SUPPORT
#include "promoinfo.h"
#endif

#include "respool.h"

#ifdef FEATURE_EPG_ADS
#include "dltypes.h"
#include "dynamiclite.h"
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
#include "dcssprgm.h"
#endif

#ifdef FEATURE_RESOURCE_POOL
#include "resourcepool.h"
#endif

#include "context.h"

#ifdef ENABLE_CMC_UTILS
#include <stdbool.h>
#include <nds/xstd.h>
/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#endif /* ENABLE_CMC_UTILS */

#if (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING)
#include "apimdm.h"
#endif /* (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING) */

#ifdef FEATURE_RICH_METADATA
#ifdef ENABLE_EMD_SUPPORT
#include "dp_mdm.h"
#else
#include "mdm.h"
#endif /*ENABLE_EMD_SUPPORT*/
#endif /* FEATURE_RICH_METADATA */

#ifdef FEATURE_METADATA_IMAGE_CACHING
#include "imagecaching.h"
#endif /* FEATURE_METADATA_IMAGE_CACHING */

#ifdef FEATURE_GLOBAL_SEARCH
#include "gsa_api.h"
#include "globalsearch.h"
#endif /* FEATURE_GLOBAL_SEARCH */

/* FEATURE_REMOTEDIAG_PANORAMA headers */
#include "remoteaction.h"
#include "remotediag.h"
#include "remotecdsaction.h"

/* FEATURE_UPNP_MEDIARENDERER & FEATURE_UPNP_MEDIASERVER headera */
#include "remoteavtaction.h"
#include "remotercsaction.h"
#include "remotesrsaction.h"
#ifdef FEATURE_MHC_SUPPORT
#include "mhcclient.h"
#endif
#include "clientdef.h"

#ifdef FEATURE_LUMINOSITY_CONTROL
#include "luminosity.h"
#endif

#ifdef FEATURE_DUPM_SUPPORT
#include "dupm_api.h"

#include "upm.h"
#endif /* FEATURE_DUPM_SUPPORT */

#include "ppm.h"

/* For Logging */
#include "appenglog.h"

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif

#ifdef FEATURE_GPRS_PROXIMITY
#include "gprs.h"
#endif

#ifdef FEATURE_SECTION_FILTER_SUPPORT
#include "apisectn.h"
#include "sectionfilter.h"
#endif

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
#include "switchback.h"
#endif

#ifdef FEATURE_MRDVR_SRS_CLIENT
#include "srsbookingserver.h"
#endif

#ifdef FEATURE_OPEN_APP_SUPPORT
#include "packagedapp.h"
#endif

#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
#include "mgwclient.h"
#endif

#ifdef SYSTEMD_SUPPORT
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#endif

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
#include "apiqrcode.h"
#endif /*FEATURE_GENERIC_QR_CODE_SUPPORT*/

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_APPSTATE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef BOOTUP_PROFILING_ENABLED
    #define NUM_OF_APP_BOOTUP_FUNCTION  4
#endif

#ifdef BOOTUP_PROFILING_ENABLED
static void UpdateApplicationTime(USHORT time_diff,UBYTE* task_name);
#endif

#ifdef ENABLE_UPNP_CLIENT
#include "upnpclient.h"
#endif

#include "ofs.h"

#ifdef FEATURE_RF_RCU_SUPPORT
#include "rf4ce.h"
#endif

#ifdef ALIGN_WITH_OVP
#include "cloud_sync.h"
#include "device_activation.h"
#endif

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

#if (defined ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT && defined FEATURE_DISK_SPINDOWN)
#include "pmm_mgw.h"
#endif
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
#include "evojvm_dbus_init.h"
#endif

#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_tuning_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
#include "systemui_native.h"
#include "dcssprgm.h"

#ifdef FEATURE_PERIODIC_REBOOT
#include "periodicreboot.h"
#endif

#include "commercialicon.h"

/* Component version declaration */
extern char *GetReceiverSwVersion(void);
extern STATUS RegisterAPPMGRCallbacks(void);
extern char *GetMakeDate(void);

#ifdef FEATURE_ADVANCE_SEARCH
extern STATUS AdvanceSearchStatusHandler(ULONG event, void *payload);
#endif /*FEATURE_ADVANCE_SEARCH*/

extern void OFSFunction_Callback(ULONG event, void *payload, UBYTE payload_size);

#if defined(WIN32)
extern void SimInitialize_AppStart();
#endif

/* EV_MARKER events are used to send events to the ourself */
#define MARKER_HANDLE_BROWSER_EVENT     (1)
#define MID_VOLUME      (0x080)

/* Max length of the dvb service triplet */
#define MAX_DVB_URL_LENGTH (20)

static USHORT app_stack[EPGE_APPSTACK_SIZE];

#ifdef FEATURE_ANALYTICS_LOGGER
static MWProcessInitCallback f_ivp_logger_mw_init_callback = NULL;

static ComponentStatusCallback f_ivp_logger_comp_status_callback = NULL;
#endif /* FEATURE_ANALYTICS_LOGGER */

#ifdef _WIN32
    const FAT filesys[] = {0};
#else
    /* this is defined in JavaEpg.lib for the box */
    extern const FAT filesys[];
#endif

#ifdef FEATURE_JVM_FOR_CMAF_INTERACTIVE_ONLY
const FAT filesys[] = {0};
#endif

#ifdef MHDK_STBS
extern STATUS ProcessExternalFonts();
/* stores URL on iApp lanch from MHDK STBS UI */
UBYTE *g_itv_start_url=NULL;
#endif

#ifdef GRAPHICS_USE_COVERT_FP_AREA
#define Y_MARGIN 0
#else
#define Y_MARGIN 4
#endif

/* located at MHC_BUILD\MHC_BuildSystem\projects\$(CUSTOMER)\$(TARGET)\bootupscreen.c */
extern const unsigned char   bootup_screen[];
extern const unsigned short  bootup_screen_size;
#ifdef FEATURE_PPVR_SUPPORT
extern void UpdateNextReminderEvent();
#endif
#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
extern STATUS BrowserEvent_Exit(void);
#endif

/* Application Task Event Handlers */
static STATUS ApplicationStart(ULONG event, void *payload);
static STATUS ApplicationVideoConfig(ULONG event, void *payload);
static STATUS ApplicationServiceStatusChanged(ULONG event, void *payload);
static STATUS ApplicationComponentStatus(ULONG event, void *payload);
static STATUS ApplicationStillPict(ULONG event, void *payload);

static STATUS LaunchApplication(UBYTE* url);
/* Event handlers */

#ifndef DISABLE_INTERACTIVE_HANDLING
static STATUS ExitITVHandler(ULONG event, void *payload);
static STATUS ItvEventHandler (ULONG event, void *payload);
static STATUS OfsEventHandler(ULONG event, void *payload);
static STATUS   URLTriggerHandler (ULONG event, void *payload);
#endif

/* Font registration */
static STATUS RegisterFontsWithCoreAndAppMgr(void);
static STATUS MultiKeyHandler(ULONG event, void *payload);
static void   GetMultiKeyPressed(ULONG *p_keyCodes, ULONG *p_multikey_mask, USHORT key_count);
static void   ClearOSDArea(void);
#ifdef FEATURE_AUTO_STANDBY
static void   DismissAutoStandbyWarningOSDHandler(void);
#endif

/* engine-state object, and associated function pointers */
static void     engine_Display(OSDSTATE *state);
static void     engine_Remove(OSDSTATE *state);
static STATUS   StartInteractive(UBYTE *szURL);
static STATUS   ITVStartHandler(ULONG event, void *payload);

void HandlePendingMarkerEvent(void);

static void ITVServiceStatusHandler(APPMGR_SERVICE_STATUS *payload);
static void clearTimer_signal_lock(void);
static void SetTimer_signal_lock(void);
static void ResetSettingsOnITVExit(void);
static void displayBootupSplashScreen(void);
#ifdef FEATURE_MULTI_PROC_SYSTEM
static STATUS ApplicationExitInteractiveCompleted(void);
#endif /*FEATURE_MULTI_PROC_SYSTEM*/

static void ControlGfxClientsHandler(void *payload);
static void FreeUpOSD(void);
static void SoftwareDownloadEventHandler(void *payload);
static void ExitItvAppEventHandler(void *payload);

#ifdef FEATURE_APPLICATION_SIGNING

static STATUS HashfileStatusHandler(ULONG event, void *payload);
static STATUS HandleApplicationSigning(UBYTE *szURL, APPSIGN_ACTION appSignAct);
#if defined(WIN32)
void APPSTATE_SetAppsignStatus(BOOLEAN appsign_variable);
#endif/*win32*/

APPMGR_START_DATA   g_AppStartData;
static BOOLEAN AppSignStatus = TRUE;

#endif/*FEATURE_APPLICATION_SIGNING*/

static BOOLEAN IsClientDefinedITVExitEvent(ULONG event, void *payload);
static BOOLEAN IsClientDefinedITVExitMultiKey(void *payload);
static BOOLEAN IsURLTriggerAllowed(SERVICE_REF *service_ref);
static UBYTE  *f_szInteractiveTriggerURL = NULL;

static SERVICE_REF f_last_trigger_service = {0};
static ULONG f_itv_exit_event = EV_NONE;
static ULONG f_multikey_mask  = 0;
/* Used to know the exit status value why interactive is exited, this value will be set by iTV/MCHAI */
static ULONG f_itv_exit_status_code = 0;

static SERVICE_REF f_last_viewed_service = {0};

/* Store the information of the device, that caused ITV transition */
static DEVICE_STATUS_INFO f_itv_device_status_info = {DEVICE_TYPE_UNDEFINED,
                                                      0,
                                                      DEVICE_STATUS_MODE_UNDEFINED,
                                                      (ULONG)TEMP_WARNING_OFF};

static void sendIVGInitRequest(UBYTE *urlstring, USHORT len);
OSDSTATE *f_PrevState = NULL;
static BOOLEAN f_bShowingInteractive = FALSE;
static BOOLEAN f_bSendMarkerEvent = FALSE;

/*For Key buffering*/
static BOOLEAN f_in_transition = FALSE;
static USHORT f_buffered_key_count = 0;
static ULONG* f_key_buffer = NULL;

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
/* Maximum length of cmaf intent response */
#define CMAF_INTENT_RESPONSE_LENGTH 100

typedef enum
{
    APP_TYPE_UNDEFINED = 0,
    APP_TYPE_JAVA,
    APP_TYPE_LEGACY_HTML
}e_APP_Type;

static BOOLEAN f_stop_inprogress = FALSE;
static BOOLEAN f_app_launched = FALSE;
static e_APP_Type f_APP_Type = APP_TYPE_UNDEFINED;
static UBYTE* f_interactive_app_url = NULL;
static BOOLEAN f_intent_result_sent = FALSE;
static UBYTE* f_itv_app_tune_url = NULL;
#endif

#ifdef FEATURE_SECURE_NVRAM_CLEAR
static ULONG f_secure_nvm_clear_timer_id = INVALID_TIMER_ID;
#endif
static STATUS GetKeyList(ULONG** key_list, USHORT* size);

static STATUS SetEPGFonts(void);
/*Extern Functions*/
STATUS ENGAPI_KeyBufferHandler(ULONG event, void *payload);
STATUS APPSTATE_GetITVKeyBufferSize(USHORT* size);
STATUS APPSTATE_GetBufferedKeyList(ULONG** key_list, USHORT* size);
void APPSTATE_ClearITVExitKeyBuffer(void);
STATUS ENGAPIAppStateSetLastEPGServiceViewed(_in_ LOCATOR *service_locator);
STATUS ENGAPIgetCachedTriggerUrl(UBYTE* trigger_url);
USHORT ENGAPIgetCachedTriggerUrlLength(void);

void PDdbg_msg(const char *msg, ...);
static STATUS MiscEventHandler(ULONG event, void *payload);

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
STATUS QRCODE_HandleQRCodeStatusEvents (_in_ ULONG event, _in_ void* payload);
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
static STATUS DCSSHandlerReProgrammingStatusEvents(_in_ ULONG event, _in_ void* payload);
#endif

#if (defined FEATURE_AMS) && !(defined DISABLE_COMPONENT_STATUS_TO_AMS)
static STATUS UpdateAMSComponentStatus(void *payload);
#endif
static STATUS ServiceMonitorEventHandler(ULONG event, void *payload);
static STATUS DatabaseMgrEventHandler(ULONG event, void *payload);
static STATUS CaEventHandler(ULONG event, void *payload);
static STATUS AppDatabaseMgrEventHandler (ULONG event, void *payload);
static STATUS AppMiscEventHandler (ULONG event, void *payload);
#if defined (FEATURE_UPNP_MEDIARENDERER) || defined (FEATURE_UPNP_MEDIASERVER)
static STATUS UpnpRemoteActionEventHandler(ULONG event, void *payload);
#endif /* FEATURE_UPNP_MEDIARENDERER || FEATURE_UPNP_MEDIASERVER */

/* Action Handler for VWS and Service provider Event */
static STATUS VWSSActionHandler(ULONG event, void *payload);

#ifdef ENABLE_DIAL_SERVER
static STATUS DialActionHandler(ULONG event, void *payload);
#endif /* FEATURE_DIAL_SERVER */

#ifdef  FEATURE_RESOURCE_POOL
static STATUS ResourcePoolChangeCallback_GraphicsImageCaching_FEATURE_GIRGIT_MANAGER(RP_CHANGE_SUMMARY* summary, void* user_data);
#endif
#ifdef FEATURE_GIRGIT_1_0
static STATUS ResourcePoolChangeCallback_GraphicsImageCaching_FEATURE_GIRGIT_1_0(CHANGE_SUMMARY* summary, void* user_data);
#endif
#if (defined  FEATURE_MEDIA_GATEWAY_CLIENT) || (defined FEATURE_CONTENT_STREAMING) || (defined ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)
static STATUS UPLAYER_EventHandler(ULONG event, void* payload);
#endif

static STATUS RegisterFontWithAppMgr(_in_ CLIENT_FONT_EX *client_font);

STATUS CheckforIP(void);
void ENGAPIAppStateDisplayOSD(UBYTE *msg);
TAG LGGetCanvas(TAG area_tag);
#ifdef ENABLE_EPG_RELOAD
#define THRESHOLD_TIME_IP_ACQUISTION 2*60*1000/* in ms */
static ULONG ip_timer_id = INVALID_TIMER_ID;
static BOOLEAN ip_timer_running = FALSE;
static void StartIPAcquisitionTimer(ULONG delay);
static STATUS StopIPAcquisitionTimer(void);
static STATUS IPTimerExpiryProc(_in_ TAG user_data);
static STATUS IP_Handler(void);
#endif /* ENABLE_EPG_RELOAD */

#ifdef FEATURE_SECURE_NVRAM_CLEAR
static STATUS StartSecureNvramClearProcess(void);
static void BootEPG(ULONG event, void *payload);
static STATUS SecureNVMDelayedBootUpHandler(TAG *user_data);
#endif /* FEATURE_SECURE_NVRAM_CLEAR */
#if (defined FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO)
static STATUS TranscodeEventHandler(ULONG event, void *payload);
#endif /* FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO */

#ifdef FEATURE_GENIE_SUPPORT
static STATUS GenieExitReasonCode(ULONG event, void *payload);
static STATUS GenieEventHandler(ULONG event, void *payload);
#endif

#ifdef FEATURE_OPEN_APP_SUPPORT
/* Setting UserAgent for HTML5 EPG Application*/
static STATUS SetUserAgent(void);
#endif
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))

#define ITV_EXIT_REASON_STRING_REMINDER                     "REMINDER"
#define ITV_EXIT_REASON_STRING_AUTO_STANDBY_WARNING         "AUTO_STANDBY_WARNING"
#define ITV_EXIT_REASON_STRING_SIGNAL_LOSS                  "RF_REMOVED"
#define ITV_EXIT_REASON_STRING_CARD_STATUS                  "CARD_REMOVED"
#define ITV_EXIT_REASON_STRING_NO_WIFI_ACCESS_POINT_DATA    "NO_WIFI_ACCESS_POINT_DATA"
#define ITV_EXIT_REASON_STRING_SI_MONITORING_TIMER_EXPIRED  "SI_MONITORING_TIMER_EXPIRED"
#define ITV_EXIT_REASON_STRING_OVER_AIR_MSG                 "OVER_AIR_MSG"
#define ITV_EXIT_REASON_STRING_VIEWING_PROBLEM              "VIEWING_PROBLEM"
#define ITV_EXIT_REASON_STRING_CUSTOMER_INFO_NEW            "CUSTOMER_INFO_NEW"
#define ITV_EXIT_REASON_STRING_CUSTOMER_INFO_CHANGED        "CUSTOMER_INFO_CHANGED"

typedef enum
{
    ZERO_KEY = 0,
    ONE_KEY = 1,
    TWO_KEY = 2,
    THREE_KEY = 3,
    FOUR_KEY = 4,
    FIVE_KEY = 5,
    SIX_KEY = 6,
    SEVEN_KEY = 7,
    EIGHT_KEY = 8,
    NINE_KEY = 9,
    BACK_KEY = 10,
    CHANNEL_UP = 11,
    CHANNEL_DN = 12,
    GUIDE_KEY = 13,
    MENU_KEY = 14,
    VOLUME_UP =15,
    VOLUME_DOWN =16,
    MUTE=17,
    INFO=18,
    RIGHT=19,
    LEFT=20,
    UP=21,
    DOWN=22,
    SELECT=23,
    RED=24,
    GREEN=25,
    YELLOW=26,
    BLUE=27,
    RADIO=28,
    SET_TV=29,
    LANGUAGE=30,
    VIDEO_RESOLUTION=31,
    FAVOURITE=32,
    PLAY=33,
    RECORD=34,
    STOP=35,
    PAUSE=36,
    REWIND=37,
    FAST_FORWARD=38,
    SKIP_REWIND=39,
    SKIP_FORWARD=40,
    SEARCH=41,
    LIBRARY=42,
    VOD=43,
    APPS=44,
    SETTINGS=45,
    YOUTUBE=46,
    NETFLIX=47,
    PRIMEVIDEO=48,
    EXIT_KEY=49,
    STORE=50,
    SPORTS=51,
    MOVIES=52,
    MIC=53,
    XSTREAM=54
} e_HOT_KEY;
static STATUS ExecuteJavaAppFDR(ULONG event, void* payload);
static STATUS HideJavaAppFDR(ULONG event, void* payload);
static void DetermineAppType(UBYTE *urlPath, e_APP_Type *appType);
static void ResetItvAppTuneUrl(void);
static void NotifyEvoJvmStatus(UBYTE *payload, UBYTE *status);
static void NotifyEvoJvmStatusWithUrl(UBYTE **url);
static STATUS Evo_Jvm_Init(void);

/*****************************************************************************
*
* Function Name :   getKeyStringForEPG
* Description   :   Helper function for ENGAPIAppStateNotifySignalToCmaf
*                   to get the which key is pressed
* Parameters    :   key event
* Returns       :   hot key enum which is pressed
*
*****************************************************************************/
static e_HOT_KEY getKeyStringForEPG(ULONG event);
/*****************************************************************************
*
* Function Name :   getCustomKeyString
* Description   :   Helper function for ENGAPIAppStateNotifySignalToCmaf
*                   to get custom key string
* Parameters    :   key event, key enum
* Returns       :   hot key enum which is pressed
*
*****************************************************************************/
static e_HOT_KEY getCustomKeyString(ULONG event, e_HOT_KEY default_key);
/*****************************************************************************
*
* Function Name :   sendKeyEventToCmaf
* Description   :   Helper function for ENGAPIAppStateNotifySignalToCmaf
*                   to form and send the key event information to cmaf
* Parameters    :   key enum
* Returns       :   void
*
*****************************************************************************/
static void sendKeyEventToCmaf(e_HOT_KEY key);

/*****************************************************************************
*
* Function Name :   ExitJavaAppOnStandby
* Description   :   Exit the java applicatio on standby key press
*
* Parameters    :   void
* Returns       :   void
*
*****************************************************************************/
void ExitJavaAppOnStandby(void);

/*****************************************************************************
*
* Function Name :   NotifySystemEventToCmaf
* Description   :   Notify the system event itv exit to cmaf
*
* Parameters    :   itv exit string, dvl url, tune reqd
* Returns       :   void
*
*****************************************************************************/
static void NotifySystemEventToCmaf(UBYTE *str_exit_reason, UBYTE **url, BOOLEAN is_tune_req);
/*****************************************************************************
*
* Function Name :   IsTuneRequired
* Description   :   Returns the tune required parameter on itv exit
*
* Parameters    :   void
* Returns       :   tune reqd
*
*****************************************************************************/
static BOOLEAN IsTuneRequired(void);

/*Method maps exit reason evnt to exit reason string.*/
static void MapExitReasonEventToExitReasonString(
    _in_ ITV_EXIT_REASON_CODE event, _out_ UBYTE **itv_ext_reason_str);

#endif
/*This API will decide if EPGInit is required, based on target*/
static STATUS IsEPGInitRequired(void);

/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
void WK_DSMCC_Notify(ULONG event, void *payload);
#endif

/*
    This variable stores whether there has been a transition to interactive application
    has occured or not. On a transition, this is set to FALSE.

*/
static BOOLEAN f_hasTransitionOccured = FALSE;

/* Holds the Event Reminder notification to Interactive Application is enabled or not*/
static BOOLEAN f_enable_Itv_reminder_notification = FALSE;

/* Holds the xtv event locator of the reminder event  which caused the interactive exit */
static LOCATOR f_reminder_event_locator = {0};

UBYTE *szTriggerURL = NULL;
UBYTE g_szInteractiveStartPage[256]; /* enough for xxxxx:iiaaa.bbb.ccc.ddd/ */
DEF_LINE_STD g_dlsDefLineStandard=dls_625_line;
TABLE_TYPE g_ttServiceListingTable = BAT;

/* Line handlers */
BOOLEAN g_bLines_625=TRUE;

/* Holds the PPC info of the PDL download which caused the interactive exit */
static STREAM_PPC_INFO f_ppc_info = {0};

#ifdef BOOTUP_PROFILING_ENABLED
        INIT_TASKS application_function[NUM_OF_APP_BOOTUP_FUNCTION];
        USHORT app_fun_count = 0;
        ULONG start_time;
        ULONG end_time;
        ULONG app_start_time;
#endif

/* Temporay defines which would be in core but is missing as of now - request is with
 * the core team to add these missing defines
 */

/*
 * The service monitor mask in the core EV_SERVICE_MONITOR_MASK is defined as 0xFFFF0000UL.
 * With that even HDMI events fall under the same group event.  In order to differentiate HDMI events
 * and service monitor events, this mask is introduced here.
 */

#define EV_SERVICE_MONITOR_MASK_    0xFFFFFF00UL

/*****************************************************************************
 Event Handlers
 ****************************************************************************/

/* The  evnt_hndl_start is an array which is used to map the event to its handler               */
/* The evnt_hndl_start map only those event which needs to be handled before the                */
/* application is started.                                                                      */
/* FORMAT                                                                                       */
/*                                                                                              */
/*   EVENT_NAME,                                EVENT_MASK,             Event_Handler_Function  */
/* TODO: put back static once dependencies fixed */
static const EVENTHDL evnt_hndl_start[] = {
#ifndef FEATURE_MULTI_PROC_SYSTEM
    {EV_STARTUP,                            EVENT_MASK_NONE,            ApplicationStart},

    /* catch all 'un-terminated' events */
    {EV_NONE,                               EVENT_MASK_NONE,            NULL}
#else /*FEATURE_MULTI_PROC_SYSTEM*/
    {EV_STARTUP,                            EVENT_MASK_NONE,            ApplicationStart, NULL},

    /* catch all 'un-terminated' events */
    {EV_NONE,                               EVENT_MASK_NONE,            NULL, NULL}
#endif /*FEATURE_MULTI_PROC_SYSTEM*/
};


/* The  evnt_hndl_default is an array which is used to map the event to its handler             */
/* The evnt_hndl_default map only those event which needs to be handled after the               */
/* application is started.                                                                      */
/* FORMAT                                                                                       */
/*                                                                                              */
/*   EVENT_NAME,                                EVENT_MASK,             Event_Handler_Function  */
static const EVENTHDL evnt_hndl_default[] = {
#ifndef FEATURE_MULTI_PROC_SYSTEM
    /*There is a new variable (Proxyhandler)added in EVENTHDL to support FEATURE_MULTI_PROC_SYSTEM under feature diversity.
    Going forward It will moved out of feature diversity and will be used only for FEATURE_MULTI_PROC_SYSTEM
    and hence two definitions will be removed in near future*/
    {EV_MISCELANEOUS,                       EV_MISCELANEOUS_MASK,       MiscEventHandler},
    /* CQ 140776 - IVG events need to be handled by engine */
#ifndef DISABLE_INTERACTIVE_HANDLING
    {EV_CA_IVG_STATUS,                      EVENT_MASK_NONE,            ITVEVENT_IVGHandler},
    {EV_KEY,                                EV_KEY_MASK,                ExitITVHandler},
    {AP_EV_ITV_NOTIFY,                      AP_EV_ITV_NOTIFY_MASK,      ItvEventHandler},
    /* All the OFS/Trigger events are handled here */
    {EV_OFS_OBJECT_ACQUIRED,                EV_OFS_MASK,                OfsEventHandler},
    {EV_MARKER,                             EVENT_MASK_NONE,            URLTriggerHandler},
#endif
    {EV_CONDITIONAL_ACCESS,                 EV_CONDITIONAL_ACCESS_MSK,  CaEventHandler},
#ifdef FEATURE_GENIE_SUPPORT
    {AP_EV_GENIE_EXIT_REASON_CODE,          EVENT_MASK_NONE, 			GenieExitReasonCode},
    {AP_EV_GENIE_NOTIFY,                    AP_EV_GENIE_NOTIFY_MASK,    GenieEventHandler},
#endif
    {AP_EV_PURCHASE_NOTIFY,                 AP_EV_PURCHASE_NOTIFY_MASK,  CaEventHandler},
    {AP_EV_XPVR_NOTIFY,                     AP_EV_XPVR_NOTIFY_MASK,     STREAM_Handler},
    {EV_KEY,                                EV_KEY_MASK,                SYSTEM_KeyHandler},
    {EV_DRAW_STILL_PICT_STATUS,             EVENT_MASK_NONE,            ApplicationStillPict},
    /* SI/DB Events ...         */
    {EV_DB_MANAGER,                         EV_DB_MANAGER_MSK,          DatabaseMgrEventHandler},
    /* SI table statu self event posting */
    {AP_EV_DB_MANAGER,                      AP_EV_DB_MANAGER_MASK,      AppDatabaseMgrEventHandler},
    {AP_EV_SDBM_NOTIFY,                     AP_EV_SDBM_NOTIFY_MASK,     AppDatabaseMgrEventHandler},
    {AP_EV_EPG_RESTRICTION,                 AP_EV_EPG_RESTRICTION_MASK, VIDEOGUARD_Handler},
    {AP_EV_MISC_NOTIFY,                     AP_EV_MISC_NOTIFY_MASK,     AppMiscEventHandler},
    {EV_SERVICE_MONITOR,                    EV_SERVICE_MONITOR_MASK_,   ServiceMonitorEventHandler},
    /*CQ:664426 EV_KEY-ExitITVHandler should validated first to exit ITV based on client request*/
    {EV_FP_KEY_MULTI,                       EVENT_MASK_NONE,            MultiKeyHandler},
    {EV_KEY,                                EV_KEY_MASK,                ENGAPI_KeyBufferHandler},
#ifdef FEATURE_ENHANCED_KEY_HANDLING
#ifndef DISABLE_INTERACTIVE_HANDLING
    {EV_KEY_EX,                             EVENT_MASK_NONE,            ExitITVHandler},
#endif
#endif /* FEATURE_ENHANCED_KEY_HANDLING */
#if defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && defined (FEATURE_UNIFIED_CONFLICT_HANDLING)
    {AP_EV_XCONFLICT_NOTIFY, AP_EV_XCONFLICT_MASK, APPURCM_EventHandler},
#else
    {AP_EV_XCONFLICT_NOTIFY,                AP_EV_XCONFLICT_MASK,       XTVSIM_Handler},
#endif
    {AP_EV_XCATALOG_NOTIFY,                 AP_EV_XCATALOG_NOTIFY_MASK, XTVSIM_Handler},
    {AP_EV_XDEVICE_MANAGER,                 AP_EV_XDEVICE_MANAGER_MASK, XTVSIM_Handler},
    {AP_EV_XSIGNUP_NOTIFY,                  AP_EV_XSIGNUP_NOTIFY_MASK,  XTVSIGNUP_Handler},
#ifdef FEATURE_HDSUPPORT
    /* Event handlers for HDMI events. */
    {HDTV_EVENT_START,                      EV_HDMI_MSK,                SYSTEM_HDMIEventHandler},
#endif /* FEATURE_HDSUPPORT */
#ifdef FEATURE_APPLICATION_SIGNING
    /* application signing handler*/
    {EV_IENG_HASHFILE_STATUS,               EVENT_MASK_NONE,            HashfileStatusHandler},
#endif
#ifdef FEATURE_IP_SUPPORT
    {EV_OIG_SERVER_REQUEST_STATUS,          EVENT_MASK_NONE,            IPEvent_Handler},
    {EV_PROV_SERVER_STATUS,                 EVENT_MASK_NONE,            IPEvent_Handler},
#endif /* FEATURE_IP_SUPPORT */
#ifdef FEATURE_PLUGGABLE_DEVICE
    /*for device notification from Core*/
    {EV_PNP_DEVICE,                         EV_PNP_DEVICE_MASK,         PLUGGABLEDEVICE_Handler},
#endif/* FEATURE_PLUGGABLE_DEVICE */
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
    /*Storage Device */
    {AP_EV_XDEVMAN_NOTIFY,                  AP_EV_XDEVMAN_NOTIFY_MASK,  XTVPLUGGABLEDEVICE_StorageDeviceStatusHandler},
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING */
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK) || defined(FEATURE_CABLE_VOD) || defined(FEATURE_IP_VOD)
    {EV_PLAYER_BASE,                        EV_PLAYER_MASK,             PLAYERBASE_EventHandler},
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK || FEATURE_CABLE_VOD || FEATURE_IP_VOD */

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    {EV_WIFI_DEVICE_SCAN_STATUS, EVENT_MASK_NONE, WIFI_EventHandler},
    {EV_WIFI_AP_CONNECTION_STATUS, EVENT_MASK_NONE, WIFI_EventHandler},
    {EV_WIFI_WPS_REGISTRATION_STATUS, EVENT_MASK_NONE, WIFI_EventHandler},
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_WIFI_AP_SUPPORT
    {EV_WIFI_AP_STA_ASSOCIATION_STATUS, EVENT_MASK_NONE, WIFI_EventHandler},
#endif /* FEATURE_WIFI_AP_SUPPORT */
#ifdef FEATURE_BLUETOOTH
    {EV_BT_BASE, EV_BT_MASK, BLUETOOTH_EventHandler, NULL},
#endif /* FEATURE_BLUETOOTH */
/* BEGIN_IRIS_CLIENT  */
/* PURPOSE:   To handle IRIS-SDK Ad probe details with IRIS daignostics screen*/
#if defined (FEATURE_DAI_SDK) || defined (IRIS_CLIENT)
    {EV_DAI_ADS_EVENT_BASE, EV_DAI_ADS_EVENT_MASK, ADSUBST_EventHandler},
#endif /* FEATURE_DAI_SDK | IRIS_CLIENT */
/* END_IRIS_CLIENT  */

#if defined(FEATURE_UPNP_MEDIARENDERER) || defined(FEATURE_UPNP_MEDIASERVER)
    {EV_UPNP_BASE, EV_UPNP_MASK, UpnpRemoteActionEventHandler},
#endif /* FEATURE_UPNP_MEDIARENDERER || FEATURE_UPNP_MEDIASERVER */
    {EV_VWSS_BASE ,EV_VWSS_MASK ,VWSSActionHandler},
#ifdef ENABLE_DIAL_SERVER
    {EV_DIAL_SERVER_BASE ,EV_DIAL_SERVER_MASK ,DialActionHandler},
#endif
    {EV_CA_MW_PARENTAL_RATING, EVENT_MASK_NONE, VIDEOGUARD_Handler},
#ifdef FEATURE_APPSTORE
    {EV_APPSTORE, EVENT_APPSTORE_MASK, AppStoreEventHandler},
#endif
#if (defined  FEATURE_MEDIA_GATEWAY_CLIENT) || (defined FEATURE_CONTENT_STREAMING) || (defined ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)
    {AP_EV_UPLAYER_STREAM_NOTIFY, AP_EV_UPLAYER_STREAM_NOTIFY_MASK, UPLAYER_EventHandler},
#endif /* FEATURE_MEDIA_GATEWAY_CLIENT || FEATURE_CONTENT_STREAMING ||ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT*/

#ifdef FEATURE_MRDVR_SRS_CLIENT
    {EV_SRS_BOOKING_SERVER_BASE, EV_SRS_BOOKING_SERVER_MASK, SRSBOOKINGSERVER_StatusHandler},
#endif /* FEATURE_MRDVR_SRS_CLIENT */

#if (defined FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO)
    {AP_EV_TRANSCODE_NOTIFY, AP_EV_TRANSCODE_NOTIFY_MASK, TranscodeEventHandler},
#endif /* FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO */
#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
    {EV_QR_CODE_BITMAP_STATUS, EVENT_MASK_NONE, QRCODE_HandleQRCodeStatusEvents, NULL},
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
    {EV_DCSS_REPROGRAM_STATUS , EVENT_MASK_NONE, DCSSHandlerReProgrammingStatusEvents},
#endif

#ifdef FEATURE_MHC_SUPPORT
    {AP_EV_MHC_CLIENT_NOTIFY, AP_EV_MHC_CLIENT_NOTIFY_MASK, MHCCLIENT_EventHandler},
#endif
#ifdef ENABLED_WATER_MARKING_SUPPORT
    {EV_WM_EVENT_BASE,        EV_WM_EVENT_MASK,      VIDEOGUARD_Handler},
#endif /*ENABLED_WATER_MARKING_SUPPORT*/
    /* catch all 'un-terminated' events */
    {EV_NONE,                               EVENT_MASK_NONE,            NULL}

#else /*FEATURE_MULTI_PROC_SYSTEM*/
    {EV_MISCELANEOUS,                       EV_MISCELANEOUS_MASK,       MiscEventHandler, NULL},
    /* CQ 140776 - IVG events need to be handled by engine */
#ifndef DISABLE_INTERACTIVE_HANDLING
    {EV_CA_IVG_STATUS,                      EVENT_MASK_NONE,            ITVEVENT_IVGHandler, NULL},
    {EV_KEY,                                EV_KEY_MASK,                ExitITVHandler, NULL},
    {AP_EV_ITV_NOTIFY,                      AP_EV_ITV_NOTIFY_MASK,      ItvEventHandler, NULL},
    /* All the OFS/Trigger events are handled here */
    {EV_OFS_OBJECT_ACQUIRED,                EV_OFS_MASK,                OfsEventHandler, NULL},
    {EV_MARKER,                             EVENT_MASK_NONE,            URLTriggerHandler, NULL},
#endif
    {EV_CONDITIONAL_ACCESS,                 EV_CONDITIONAL_ACCESS_MSK,  CaEventHandler, NULL},
    {AP_EV_PURCHASE_NOTIFY,                 AP_EV_PURCHASE_NOTIFY_MASK,  CaEventHandler, NULL},
    {AP_EV_XPVR_NOTIFY,                     AP_EV_XPVR_NOTIFY_MASK,     STREAM_Handler, NULL},
    {EV_KEY,                                EV_KEY_MASK,                SYSTEM_KeyHandler, NULL},
    {EV_DRAW_STILL_PICT_STATUS,             EVENT_MASK_NONE,            ApplicationStillPict, NULL},
    /* SI/DB Events ...         */
    {EV_DB_MANAGER,                         EV_DB_MANAGER_MSK,          DatabaseMgrEventHandler, NULL},
    /* SI table statu self event posting */
    {AP_EV_DB_MANAGER,                      AP_EV_DB_MANAGER_MASK,      AppDatabaseMgrEventHandler, NULL},
    {AP_EV_SDBM_NOTIFY,                     AP_EV_SDBM_NOTIFY_MASK,     AppDatabaseMgrEventHandler, NULL},
    {AP_EV_EPG_RESTRICTION,                 AP_EV_EPG_RESTRICTION_MASK, VIDEOGUARD_Handler, NULL},
    {EV_CA_MW_PARENTAL_RATING, EVENT_MASK_NONE, VIDEOGUARD_Handler, NULL},
    {AP_EV_MISC_NOTIFY,                     AP_EV_MISC_NOTIFY_MASK,     AppMiscEventHandler, NULL},
    {EV_SERVICE_MONITOR,                    EV_SERVICE_MONITOR_MASK_,   ServiceMonitorEventHandler, NULL},

    /*CQ:664426 EV_KEY-ExitITVHandler should validated first to exit ITV based on client request*/
    {EV_FP_KEY_MULTI,                       EVENT_MASK_NONE,            MultiKeyHandler, NULL},
    {EV_KEY,                                EV_KEY_MASK,                ENGAPI_KeyBufferHandler, NULL},
#ifdef FEATURE_ENHANCED_KEY_HANDLING
#ifndef DISABLE_INTERACTIVE_HANDLING
    {EV_KEY_EX,                             EVENT_MASK_NONE,            ExitITVHandler, NULL},
#endif
#endif /* FEATURE_ENHANCED_KEY_HANDLING */
#if defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && defined (FEATURE_UNIFIED_CONFLICT_HANDLING)
        {AP_EV_XCONFLICT_NOTIFY,            AP_EV_XCONFLICT_MASK,       APPURCM_EventHandler, NULL},
#else
        {AP_EV_XCONFLICT_NOTIFY,            AP_EV_XCONFLICT_MASK,       XTVSIM_Handler, NULL},
#endif
    {AP_EV_XCATALOG_NOTIFY,                 AP_EV_XCATALOG_NOTIFY_MASK, XTVSIM_Handler, NULL},
    {AP_EV_XDEVICE_MANAGER,                 AP_EV_XDEVICE_MANAGER_MASK, XTVSIM_Handler, NULL},
    {AP_EV_XSIGNUP_NOTIFY,                  AP_EV_XSIGNUP_NOTIFY_MASK,  XTVSIGNUP_Handler, NULL},
#ifdef FEATURE_HDSUPPORT
    /* Event handlers for HDMI events. */
    {HDTV_EVENT_START,                      EV_HDMI_MSK,                SYSTEM_HDMIEventHandler, NULL},
#endif /* FEATURE_HDSUPPORT */
#ifdef FEATURE_APPLICATION_SIGNING
    /* application signing handler*/
    {EV_IENG_HASHFILE_STATUS,               EVENT_MASK_NONE,            HashfileStatusHandler, NULL},
#endif
#ifdef FEATURE_IP_SUPPORT
    {EV_OIG_SERVER_REQUEST_STATUS,          EVENT_MASK_NONE,            IPEvent_Handler, NULL},
    {EV_PROV_SERVER_STATUS,                 EVENT_MASK_NONE,            IPEvent_Handler, NULL},
#endif /* FEATURE_IP_SUPPORT */
#ifdef FEATURE_PLUGGABLE_DEVICE
    /*for device notification from Core*/
    {EV_PNP_DEVICE,                         EV_PNP_DEVICE_MASK,         PLUGGABLEDEVICE_Handler, NULL},
#endif/* FEATURE_PLUGGABLE_DEVICE */
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
    /*Storage Device */
    {AP_EV_XDEVMAN_NOTIFY,                  AP_EV_XDEVMAN_NOTIFY_MASK,  XTVPLUGGABLEDEVICE_StorageDeviceStatusHandler, NULL},
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING */

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK) || defined(FEATURE_CABLE_VOD) || defined(FEATURE_IP_VOD)
    {EV_PLAYER_BASE,                        EV_PLAYER_MASK,     		PLAYERBASE_EventHandler, NULL},
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK || FEATURE_CABLE_VOD || FEATURE_IP_VOD */

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    {EV_WIFI_DEVICE_SCAN_STATUS, EVENT_MASK_NONE, WIFI_EventHandler, NULL},
    {EV_WIFI_AP_CONNECTION_STATUS, EVENT_MASK_NONE, WIFI_EventHandler, NULL},
    {EV_WIFI_WPS_REGISTRATION_STATUS, EVENT_MASK_NONE, WIFI_EventHandler, NULL},
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_BLUETOOTH
    {EV_BT_BASE, EV_BT_MASK, BLUETOOTH_EventHandler, NULL},
#endif /* FEATURE_BLUETOOTH */
/* BEGIN_IRIS_CLIENT  */
/* PURPOSE:  To handle IRIS-SDK Ad probe details with IRIS daignostics screen */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_CLIENT)
    {EV_DAI_ADS_EVENT_BASE, EV_DAI_ADS_EVENT_MASK, ADSUBST_EventHandler, NULL},
#endif /* FEATURE_DAI_SDK | IRIS_CLIENT */
/* END_IRIS_CLIENT  */

#if defined(FEATURE_UPNP_MEDIARENDERER) || defined(FEATURE_UPNP_MEDIASERVER)
    {EV_UPNP_BASE, EV_UPNP_MASK, UpnpRemoteActionEventHandler, NULL},
#endif /* FEATURE_UPNP_MEDIARENDERER || FEATURE_UPNP_MEDIASERVER */
    {EV_VWSS_BASE ,EV_VWSS_MASK ,VWSSActionHandler,NULL},
#ifdef ENABLE_DIAL_SERVER
    {EV_DIAL_SERVER_BASE ,EV_DIAL_SERVER_MASK ,DialActionHandler,NULL},
#endif

#ifdef FEATURE_APPSTORE
    {EV_APPSTORE, EVENT_APPSTORE_MASK, AppStoreEventHandler, NULL},
#endif
#if (defined  FEATURE_MEDIA_GATEWAY_CLIENT) || (defined FEATURE_CONTENT_STREAMING) || (defined ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)
    {AP_EV_UPLAYER_STREAM_NOTIFY, AP_EV_UPLAYER_STREAM_NOTIFY_MASK, UPLAYER_EventHandler, NULL},
#endif /* FEATURE_MEDIA_GATEWAY_CLIENT || FEATURE_CONTENT_STREAMING || ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT */

#if (defined FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO)
{AP_EV_TRANSCODE_NOTIFY, AP_EV_TRANSCODE_NOTIFY_MASK, TranscodeEventHandler, NULL},
#endif /* FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO */

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
    {EV_QR_CODE_BITMAP_STATUS, EVENT_MASK_NONE, QRCODE_HandleQRCodeStatusEvents, NULL},
#endif /* FEATURE_GENERIC_QR_CODE_SUPPORT */

#ifdef FEATURE_DCSS_REPROGRAMMING
   {EV_DCSS_REPROGRAM_STATUS , EVENT_MASK_NONE, DCSSHandlerReProgrammingStatusEvents},
#endif

#ifdef FEATURE_MHC_SUPPORT
    {AP_EV_MHC_CLIENT_NOTIFY, AP_EV_MHC_CLIENT_NOTIFY_MASK, MHCCLIENT_EventHandler, NULL},
#endif
#ifdef ENABLED_WATER_MARKING_SUPPORT
    {EV_WM_EVENT_BASE,        EV_WM_EVENT_MASK,      VIDEOGUARD_Handler,NULL},
#endif /*ENABLED_WATER_MARKING_SUPPORT*/

    {AP_EV_COMMERCIAL_ICON_NOTIFY, AP_EV_COMMERCIAL_ICON_NOTIFY_MASK, COMMERCIAL_ICON_EventHandler, NULL},

    /* catch all 'un-terminated' events */
    {EV_NONE,                               EVENT_MASK_NONE,            NULL, NULL}
#endif/*FEATURE_MULTI_PROC_SYSTEM*/
};




/*****************************************************************************
 Static Data
 ****************************************************************************/
/* Trigger Page State object, and associated function pointers */
static void TriggerPage_Display(OSDSTATE *state);
static void TriggerPage_Remove(OSDSTATE *state);

#ifdef FEATURE_CLOSED_CAPTIONS
/* ULive01501382:CLONE of 1163494: CLONE of 1288956: Configuring the Closed Caption display params */
static void SetClosedCaptionConfigParams(void);
static void SetClosedCaptionVBIInsertationOnOff(void);
#endif /* FEATURE_CLOSED_CAPTIONS */

OSDSTATE native_state = {(const EVENTHDL *)&evnt_hndl_default, /* Engine state */
                                    engine_Display,
                                    engine_Remove,
                                    0,
                                    0,
                                    0,
                                    0};
OSDSTATE engine_state = {(const EVENTHDL *)&evnt_hndl_default, /* Engine state */
                                    engine_Display,
                                    engine_Remove,
                                    0,
                                    0,
                                    0,
                                    0};
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
OSDSTATE TriggerPage_State = {(const EVENTHDL *)&evnt_hndl_default,
                                    TriggerPage_Display,
                                    TriggerPage_Remove,
                                    0,
                                    0,
                                    0,
                                    0};
#else
OSDSTATE TriggerPage_State = {NULL,
                                    TriggerPage_Display,
                                    TriggerPage_Remove,
                                    0,
                                    0,
                                    0,
                                    0};
#endif
OSDSTATE ErrorMessage_state = {NULL,
                                    TriggerPage_Display,
                                    TriggerPage_Remove,
                                    0,
                                    0,
                                    0,
                                    0
};

static OSDYUVCOLOUR palette[256] = {{0}};/*fill with zeros*/

#ifdef HD_SUPPORT
static OSDAREA def_area = { 0, 0, MAX_X_COORDS, MAX_625_Y_COORDS, palette, TWO_FIVE_SIX_COLOURS };
#else
static OSDAREA def_area = { 0, Y_MARGIN, MAX_X_COORDS, MAX_625_Y_COORDS - Y_MARGIN, palette, TWO_FIVE_SIX_COLOURS };
#endif

static TAG tarea=NULL;
static TAG offscreen_tag=NULL;

static const APPMGR_KEYBOARD *keyboards[] = {&PCeng_heb, &PCara_rus};

USHORT CurrentVerticalResolution;


#ifdef RETURN_PATH_SUPPORTED
UBYTE g_ubServerIPAddress_a=0;
UBYTE g_ubServerIPAddress_b=0;
UBYTE g_ubServerIPAddress_c=0;
UBYTE g_ubServerIPAddress_d=0;
USHORT g_usServerPortNum=0;
#endif /* RETURN_PATH_SUPPORTED */


/****** HD OSD AppMgr callback requests *******/

static STATUS iADKRecreateOsd(ULONG opId, void *data);
static STATUS iADKGetCurrentVideoResolution(ULONG opId, void *data);

#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
static STATUS iADKCreateOSD(ULONG opId, void *data);
static STATUS iADKDestroyOSD(ULONG opId, void *data);
static STATUS CreateOSD(void);
static STATUS DestroyOSD(void);
#endif
static APPMGR_CALLBACK_ENTRY APPMGRRegisteredInterfaces[] = {
    {APPMGR_CB_REQUEST_RECREATE_OSD,                iADKRecreateOsd},
    {APPMGR_CB_GET_VIDEO_RESOLUTION,                iADKGetCurrentVideoResolution},
#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
    {APPMGR_CB_REQUEST_CREATE_OSD,                  iADKCreateOSD},
    {APPMGR_CB_REQUEST_DESTROY_OSD,                 iADKDestroyOSD},
#endif
    {0L,                                            NULL}
};

static STATUS iADKGetCurrentVideoResolution(ULONG opId, void *data)
{
    APPMGR_CB_GET_VIDEO_RESOLUTION_DATA* prVideoResolution = (APPMGR_CB_GET_VIDEO_RESOLUTION_DATA*)data;

    /* Need to get the current video settings */

    prVideoResolution->u16Height = def_area.height;
    prVideoResolution->u16Width = def_area.width;
    return OK;
}


static void
    ReconfigureOSD(USHORT width, USHORT height);

static STATUS iADKRecreateOsd(ULONG opId, void *data)
{
  STATUS status = ILLEGAL_PARAMETER;

  if(data != NULL)
  {
      APPMGR_CB_REQUEST_RECREATE_OSD_DATA *osd_data =
                   (APPMGR_CB_REQUEST_RECREATE_OSD_DATA*)data;

      tarea = NULL;

      if( OK == APIDavinci_SetInputResolution( osd_data->u16DisplayResolution))
      {
       /* Setting up the OSD */
#ifdef HD_SUPPORT
          ReconfigureOSD(APIDavinci_GetCurrentOSDWidth(), APIDavinci_GetCurrentOSDHeight());
#else
          ReconfigureOSD(APIDavinci_GetCurrentOSDWidth(), APIDavinci_GetCurrentOSDHeight() - Y_MARGIN);
#endif
          osd_data->rNewOffScreenAreaTag = offscreen_tag;
          osd_data->rNewAreaTag = tarea;
          status = OK;
#ifdef COVERT_FP_EX
          APICAUpdateInputResolution();
#endif  /*COVERT_FP_EX*/
      }

  }
  return status;
}

/****** End - HD OSD AppMgr callback requests *******/

#ifdef FEATURE_ANALYTICS_LOGGER
STATUS ENGAPIAppStateRegisterMWInitHandler(MWProcessInitCallback handler)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAppStateRegisterMWInitHandler"));

    if (NULL != handler)
    {
        EPGE_DBG(("ENGAPIAppStateRegisterMWInitHandler: " \
                            "Valid handler id"));
        f_ivp_logger_mw_init_callback = handler;
        status = OK;
    }
    else
    {
        EPGE_DBG(("ENGAPIAppStateRegisterMWInitHandler: " \
                            "Handler is NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIAppStateRegisterMWInitHandler"));
    return (status);
}

STATUS ENGAPIAppStateRegisterComponentStatusHandler(ComponentStatusCallback handler)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAppStateRegisterComponentStatusHandler"));

    if (NULL != handler)
    {
        EPGE_DBG(("ENGAPIAppStateRegisterComponentStatusHandler: " \
                            "Valid handler id"));
        f_ivp_logger_comp_status_callback = handler;
        status = OK;
    }
    else
    {
        f_ivp_logger_comp_status_callback = NULL;
        EPGE_DBG(("ENGAPIAppStateRegisterComponentStatusHandler: " \
                            "Handler is NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIAppStateRegisterComponentStatusHandler"));
    return (status);
}
#endif /* FEATURE_ANALYTICS_LOGGER */

/*****************************************************************************
*
* Function Name :   GetApplicationStack
* Description   :   Gets the size of the Application stack
* Parameters    :
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
STATUS GetApplicationStack(void **base_addr, ULONG *size)
{
     EPGE_ENTRY_DBG((" GetApplicationStack"));
    *base_addr = app_stack;
    *size = sizeof(app_stack);
    EPGE_EXIT_DBG((" GetApplicationStack"));
    return(OK);
}

/*****************************************************************************
*
* Function Name :   InitApplication
* Description   :   Application Task (bootjava.exe) Initialiation function.
*                   Enables the main Event Handler, which listens for
*                   EV_STARTUP event, which starts the application task.
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void InitApplication(void)
{
    STATUS              status = ERROR;
    TABLE_TYPE_PID      table_typepid = {0};
    USHORT              pid_index = 0;
    USHORT              display_resolution = 0;
#ifdef DYNAMIC_BAT_PID_HANDLING
    UBYTE               region_block_index = 0;
    USHORT              region_bit_location = 0;
    TABLE_TYPE_PID      ghost_bat_type_pid[2] = {0};
    BOOLEAN             result = FALSE;
#endif

    APPDebugRegisterCompXDebug("EPGE",&g_epge_comp_id);
    EPGE_ENTRY_DBG(("InitApplication "));
    EPGE_DBG(("InitApplication : setting Default handler to evnt_hndl_start"));
#ifdef FEATURE_OVERLAY_APP
    APPMGRRegisterEventHandler();
    APPMGRPushRunHandlerList((EVENTHDL*)evnt_hndl_start);
#else
    APPMGR_InitHandlerList(evnt_hndl_start);
#endif
    if(CLIENT_GetBootUpOSDResolution(&display_resolution) == OK)
    {
        EPGE_DBG(("APIDavinci_SetInputResolution resolution=%d", display_resolution));
        if(display_resolution < MAX_DISPLAY_RESOLUTIONS)
        {
            APIDavinci_SetInputResolution(display_resolution);
        }
    }

    displayBootupSplashScreen();

#ifdef FEATURE_THIRDPARTYAPP_DATA
    if (OK != (status = ThirdPartyAppData_DbusInit()))
    {
       EPGE_DBG(("ThirdPartyAppData_DbusInit  Failed at InitApplication"));
    }
    else
    {
        EPGE_DBG(("ThirdPartyAppData_DbusInit  Succeeded at InitApplication"));
    }
#endif

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
   if (OK != (status = Evo_Jvm_Init()))
   {
       EPGE_DBG(("Evo_Jvm_DbusInit  Failed at InitApplication"));
   }
   else
   {
       EPGE_DBG(("Evo_Jvm_DbusInit  Succeeded at InitApplication"));
   }
#endif

    APPINIT_Init();

    /*Since App Engine is controller for LPS so App Engine triggers LPS_Init*/
    LPS_API_Init();

   /* CQ1468026:Price value is not shown on purchase confirm popup
    *
    * Below piece of code is moved from ApplicationStart to here because
    * NewCo has ghost pid for Multpricing table,whose collection will be triggered
    * by verifier upon invokation. Since verifier task is getting invoked prior to application
    * so this will leads to wrong pid selection in core, hence results in table time out.
    */

    if( CLIENT_EnableNonStdTablePID() == TRUE)
    {
         for(pid_index = 0; pid_index < CLIENT_GetMaxTablePidInfo(); pid_index++)
         {
            status = CLIENT_GetTablePidData(pid_index, &table_typepid);
            if(status == OK)
            {
                if ((FALSE == CLIENT_EnableChannelStackingLNBFSupport()) ||
                        ((TRUE == CLIENT_EnableChannelStackingLNBFSupport()) && (NIT != table_typepid.table_type)))
                {
                    status = APISetTablePID(table_typepid.table_type, table_typepid.pid);
                }
            }
         }
    }
    else
    {
#ifdef FEATURE_DCSS_REPROGRAMMING
        DCSSReprogram_SetNITPIDForLastReprogStage();
#endif
    }


#ifdef DYNAMIC_BAT_PID_HANDLING
    /* CQ1502212: Dynamic BAT PID usage*/
    /* Check SmartCard personal bit */
    region_block_index = CLIENT_GetPersonalAreaForDynamicBATPid();
    region_bit_location = CLIENT_GetPersonalBitForDynamicBATPid();
    result = VIDEOGUARD_IsCAPersonalBitSet(region_block_index, region_bit_location);
    EPGE_DBG(("VIDEOGUARD_IsCAPersonalBitSet returned in InitApplication. result = %d, region_block_index = %d, region_bit_location = %d", result, region_block_index, region_bit_location));

    if(result == FALSE)
    {
        /*if personal bit is not set or Smartcard is not insert -> failure return, then use private BAT PID*/
        status = CLIENT_GetGhostBATPid(&ghost_bat_type_pid);
        if(status == OK)
        {
            status = APISetTablePID(ghost_bat_type_pid[0].table_type, ghost_bat_type_pid[0].pid);
            EPGE_DBG(("APISetTablePID returned in InitApplication. Status = %d, ghost_bat_type_pid.table_type = %d, ghost_bat_type_pid.pid = %d", status, ghost_bat_type_pid[0].table_type, ghost_bat_type_pid[0].pid));
        }
    }
#endif

#ifdef FEATURE_BLUETOOTH
    ENGAPIBluetoothInit();
#endif

    if (TRUE == CLIENT_IsNativeSystemUIEnabled())
    {
        SYSTEMUI_Init();
    }

#ifdef FEATURE_MULTI_PROC_SYSTEM
    InitCrashHandler();
#endif /* FEATURE_MULTI_PROC_SYSTEM */

    EPGE_EXIT_DBG((" InitApplication"));


}

/*********************External Functions exposed*****************************/

/*
    This method tells if there has been a transition from EPG to interactive atleast
    once or not. Returns the value of fIsStartup.
*/
BOOLEAN
    ENGAPIAppStateHasTransitionOccured(void)
    {
        return f_hasTransitionOccured;
    }


/*******************************************************************************
 *
 *  Function Name : APPSTATE_GetLastITVExitEvent
 *  Description   : Gets the event that LAST caused ITV to exit.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
ULONG
    ENGAPIAppStateGetLastITVExitEvent(void)
    {
        return f_itv_exit_event;
    }

/*****************************************************************************
*
* Function Name :   ENGAPIAppStateGetOSDTag
* Description   :   Gets the osd tag
* Parameters    :   Pointer to TAG, to return the osd tag to the caller
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
STATUS
    ENGAPIAppStateGetOSDTag(TAG *osd_tarea)
{
    STATUS status = ERROR;

    if (tarea)
    {
        *osd_tarea = tarea;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateSetLastITVExitStatusCode
 *  Description   : Sets the exit status code why iTv got exited. Will be set by iTV app via MCHAI
 *
 *  Parameters    : status_code
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void
    ENGAPIAppStateSetLastITVExitStatusCode(ULONG status_code)
{
    f_itv_exit_status_code = status_code;
}


/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateGetLastITVExitStatusCode
 *  Description   : Gets the last ITV exit status code.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG ENGAPIAppStateGetLastITVExitStatusCode(void)
{
    return f_itv_exit_status_code;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateSetLastITVExitEvent
 *  Description   : Gets the event that LAST caused ITV to exit.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void
    ENGAPIAppStateSetLastITVExitEvent(ULONG event)
{
    f_itv_exit_event = event;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateGetITVExitReasonCode
 *  Description   : Gets the ITV exit reason.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : ITV_EXIT_REASON_CODE
 *
 ******************************************************************************/
ITV_EXIT_REASON_CODE ENGAPIAppStateGetITVExitReasonCode(void)
{
    EPGE_ENTRY_DBG(("[%s] ENTRY:",__FUNCTION__));
    ITV_EXIT_REASON_CODE reason = ITV_EXIT_REASON_UNKNOWN;

    if ((f_itv_exit_event & EV_KEY_MASK) == EV_KEY)
    {
        reason = ITV_EXIT_REASON_KEY_PRESS;
    }
    else if (f_itv_exit_event == ITV_EXIT_REASON_STANDBY)
    {
        reason = ITV_EXIT_REASON_STANDBY;
    }
#ifdef FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL
    /* ULive02105167 - ITV will be exited on disorderly terminated stoarage device status notification from XTV with the below reason code*/
    else if (f_itv_exit_event == ITV_EXIT_REASON_DEVICE_UNORDERLY_DEACTIVATED)
    {
        reason = ITV_EXIT_REASON_DEVICE_UNORDERLY_DEACTIVATED;
    }
#endif
    else
    {
        switch(f_itv_exit_event)
        {
            case AP_EV_ITV_AUTO_STANDBY_WARNING:
                reason = ITV_EXIT_REASON_AUTO_STANDBY_WARNING;
                break;
            case EV_TEMPERATURE_WARNING:
                reason = ITV_EXIT_REASON_THERMAL_STATE_CHANGE;
                break;

            case AP_EV_XCATALOG_NOTIFY_REMIND:
                reason = ITV_EXIT_REASON_REMINDER;
                break;

            case AP_EV_XCATALOG_NOTIFY_AUTO_TUNE:
                reason = ITV_EXIT_REASON_REMINDER_AUTO_TUNE;
                break;

            case AP_EV_XCATALOG_NOTIFY_PPC:
                reason = ITV_EXIT_REASON_PPC;
                break;

            case AP_EV_XCONFLICT_NOTIFY:
                reason = ITV_EXIT_REASON_CONFLICT;
                break;

            case AP_EV_ITV_BOOK_FROM_ITV:
                reason = ITV_EXIT_REASON_BOOK_FROM_ITV;
                break;

            case AP_EV_XDEVICE_MANAGER:
                reason = ITV_EXIT_REASON_HDD_POWER_STATE_CHANGE;
                break;

            case AP_EV_ITV_RECORDED_EOF:
                reason = ITV_EXIT_REASON_RECORDED_EOF;
                break;

            case AP_EV_ITV_USER_MONITORING_TIMER_EXPIRED:
                reason = ITV_EXIT_REASON_USER_MONITORING_TIMER_EXPIRED;
                break;

            case AP_EV_ITV_USER_MONITORING_EMM_RECEIVED:
                reason = ITV_EXIT_REASON_USER_MONITORING_EMM_RECEIVED;
                break;

            case AP_EV_ITV_SI_MONITORING_TIMER_EXPIRED:
                reason = ITV_EXIT_REASON_SI_MONITORING_TIMER_EXPIRED;
                break;

            case EV_PNP_DEVICE_ATTACH:
                reason = ITV_EXIT_REASON_DEVICE_ATTACHED;
                break;

            case EV_PNP_DEVICE_DETACH:
                reason = ITV_EXIT_REASON_DEVICE_DETACHED;
                break;

            case AP_EV_ITV_STOP_PLAYBACK:
                reason = ITV_EXIT_REASON_STOP_PLAYBACK;
                break;

            case EV_SERVICE_STATUS:
                reason = ITV_EXIT_REASON_SIGNAL_LOSS;
                break;

            case EV_CA_MSG_DISPLAY:
                reason = ITV_EXIT_REASON_OVER_AIR_MSG;
                break;

            case EV_CA_EXTENDED_MSG_DISPLAY:
                reason = ITV_EXIT_REASON_OVER_AIR_MSG;
                break;

            case EV_CA_CARD_STATUS:
                reason = ITV_EXIT_REASON_CARD_STATUS;
                break;

            case EV_CA_EVENT_VIEWING_STATUS:
            case EV_CADRM_VIEWING_STATUS:
                reason = ITV_EXIT_REASON_VIEWING_PROBLEM;
                break;

            case AP_EV_MISC_PROFILE_VIEWING_STATUS_CHANGE:
                reason = ITV_EXIT_REASON_PROFILE_VIEWING_BLOCKED;
                break;

            case EV_UMR_AVT_COMMAND:
            case AP_EV_MISC_PANORAMA_NOTIFICATION :
            case AP_EV_MISC_REMOTE_BOOK_NOTIFICATION:
                reason = ITV_EXIT_REASON_REMOTE_ACTION;
                break;

            case AP_EV_EPG_RESTRICTION_TIME_BASED_BLOCKED:
                reason = ITV_EXIT_REASON_TIME_BASED_BLOCKED;
                break;

            case AP_EV_ITV_FORCE_TUNE:
                reason = ITV_EXIT_REASON_FORCE_TUNE;
                break;

            case EV_OFS_COMM_LINK_STATUS:
                reason = ITV_EXIT_REASON_NO_WIFI_ACCESS_POINT_DATA;
                break;

            case AP_EV_MISC_TIMER_EXPIRED:
                reason = ITV_EXIT_REASON_TIMER_EXPIRED;
                break;

            case AP_EV_ITV_WATERMARK_EVENT_RECEIVED:
                reason = ITV_EXIT_REASON_WATERMARK_EVENT_RECEIVED;
                break;

            case AP_EV_MISC_RTN_NEW:
                reason = ITV_EXIT_REASON_RTN_NEW;
                break;

            case AP_EV_MISC_RTN_CHANGED:
                reason = ITV_EXIT_REASON_RTN_CHANGED;
                break;

            case AP_EV_MISC_SOFTWARE_DOWNLOAD_EVENT:
                reason = ITV_EXIT_REASON_SOFTWARE_DOWNLOAD;
                break;

            case AP_EV_MISC_EXIT_ITV_APP:
                reason = ITV_EXIT_REASON_EPG_REQUEST;
                break;

#ifdef FEATURE_PERIODIC_REBOOT
            case AP_EV_ITV_EXIT_PERIODIC_REBOOT:
                reason = PeriodicReboot_GetReasonCodeForITVExit();
                break;
#endif /*FEATURE_PERIODIC_REBOOT*/

            case AP_EV_ITV_EXIT_TUNE_BACK_TIMER_EXPIRED:
                reason = ITV_EXIT_REASON_SEG_SERVICE_TUNE_BACK_TIMER_EXPIRED;
                break;

            case AP_EV_MISC_EXIT_ITV_ON_SANCTION_OSD:
                reason = ITV_EXIT_REASON_FP_SANCTION_OSD;
                break;

            default:
                /* Default Case unknown is initailized at the begining */
                break;
        }
    }

    EPGE_DBG(("End reason[%d]: ", reason));
    return reason;
}

/* Stores the details of the device, that LAST caused ITV exit */
void ENGAPIAppStateSetLastITVExitDeviceStatus(
                                       PL_TEMPERATURE_WARNING *temp_pl,
                                       UBYTE status_mode)
{
    EPGE_ENTRY_DBG((" ENGAPIAppStateSetLastITVExitDeviceStatus"));

    if (temp_pl != NULL)
    {
        f_itv_device_status_info.device_id      = temp_pl->device_number;
        f_itv_device_status_info.device_type    = temp_pl->device_type;
        f_itv_device_status_info.status_mode    = status_mode;
        f_itv_device_status_info.current_status = temp_pl->temperature_warning;
    }
    else
    {
        EPGE_DBG((" ENGAPIAppStateSetLastITVExitDeviceStatus(): Device status update failed "));
    }
    EPGE_EXIT_DBG((" ENGAPIAppStateSetLastITVExitDeviceStatus"));
}

/* Puts the details of the device, that LAST caused ITV to exit into
  * device_info structure
*/
STATUS ENGAPIAppStateGetDeviceCacheForITVExit(DEVICE_STATUS_INFO *device_info)
{
    STATUS status = ERROR;
    ULONG ulong_device_type = f_itv_device_status_info.device_type;

    EPGE_ENTRY_DBG((" ENGAPIAppStateGetDeviceCacheForITVExit"));

    if ((device_info != NULL) &&
        (ulong_device_type != DEVICE_TYPE_UNDEFINED))
    {
        device_info->device_type  = f_itv_device_status_info.device_type;
        device_info->device_id    = f_itv_device_status_info.device_id;
        device_info->status_mode = f_itv_device_status_info.status_mode;
        device_info->current_status = f_itv_device_status_info.current_status;
        status = OK;
    }

    EPGE_EXIT_DBG((" ENGAPIAppStateGetDeviceCacheForITVExit"));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateGetITVExitKeyCode
 *  Description   : Gets the ITV exit key code.
 *
 *  Parameters    : ULONG *key_code
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPIAppStateGetITVExitKeyCode(ULONG *key_code)
{
    STATUS status = ERROR;

    if((f_itv_exit_event & EV_KEY_MASK) == EV_KEY)
    {
        *key_code = f_itv_exit_event;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateGetMultiKeyCombination
 *  Description   : Gets the last pressed MULTI KEY combination.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : ULONG - Combination of keys pressed
 *
 ******************************************************************************/
ULONG ENGAPIAppStateGetMultiKeyCombination(void)
{
    return f_multikey_mask;
}

/*******************************************************************************
 *
 *  Function Name   : ENGAPIAppStateEnableITVReminderNotification
 *  Description     : Enable/Disable the Event Reminder notification to Interactive Application
 *                  IApp can register/Deregister the handler for handling reminder notifications
 *
 *  Parameters  : BOOLEAN *enable
 *  Changes     :
 *  Returns     : STATUS
 *
 ******************************************************************************/
STATUS ENGAPIAppStateEnableITVReminderNotification(_in_ BOOLEAN enable)
{
    f_enable_Itv_reminder_notification = enable;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : ENGAPIAppStateIsITVReminderNotificationEnabled
 *  Description     : Gets the Reminder Event notification to Interactive Application is enabled or not
 *
 *  Parameters  : NONE
 *  Changes     :
 *  Returns     : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN ENGAPIAppStateIsITVReminderNotificationEnabled(void)
{
    return f_enable_Itv_reminder_notification;
}

/*******************************************************************************
 *
 *  Function Name   : ENGAPIAppStateSetReminderLocator
 *  Description     : Sets the xtv event locator of the reminder event
 *                  which caused the interactive exit
 *
 *  Parameters  : BOOLEAN *enable
 *  Changes     :
 *  Returns     : STATUS
 *
 ******************************************************************************/
STATUS ENGAPIAppStateSetReminderLocator(_in_ LOCATOR *xtv_event_loc)
{
    STATUS status = ERROR;

    if(xtv_event_loc != NULL)
    {
        f_reminder_event_locator = *xtv_event_loc;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : ENGAPIAppStateGetReminderLocator
 *  Description     : Gets the xtv event locator of the reminder event
 *                  which caused the interactive exit
 *
 *  Parameters  : NONE
 *  Changes     :
 *  Returns     : BOOLEAN
 *
 ******************************************************************************/
STATUS ENGAPIAppStateGetReminderLocator(_out_ LOCATOR *xtv_event_loc)
{
    STATUS status = ERROR;

    if(f_reminder_event_locator.loc_type != LOCATOR_TYPE_UNKNOWN && xtv_event_loc != NULL)
    {
        *xtv_event_loc = f_reminder_event_locator;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : ENGAPIAppStateGetPPCInfo
 *  Description     : Gets the PPC state of the download event which caused
 *                    the interactive exit
 *
 *  Parameters  : STREAM_PPC_INFO
 *  Changes     :
 *  Returns     : STATUS
 *
 ******************************************************************************/
STATUS ENGAPIAppStateGetPPCInfo(_out_ STREAM_PPC_INFO *ppc_info)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIAppStateGetPPCInfo:progId[%d] state[%d]",f_ppc_info.program_id, f_ppc_info.ppc_state));

    if (f_ppc_info.ppc_state != XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ILLEGAL && ppc_info != NULL)
    {
        *ppc_info = f_ppc_info;
        EPGE_DBG(("ENGAPIAppStateGetPPCInfo: <OUT>progId[%d] state[%d]",ppc_info->program_id, ppc_info->ppc_state));
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : ENGAPIAppStateSetPPCInfo
 *  Description     : Sets the PPC state of the download event which caused
 *                    the interactive exit
 *
 *  Parameters      : STREAM_PPC_INFO *ppc_state
 *  Changes         :
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS ENGAPIAppStateSetPPCInfo(_in_ STREAM_PPC_INFO *ppc_info)
{
    STATUS status = ERROR;

    if(ppc_info != NULL)
    {
        f_ppc_info = *ppc_info;
        EPGE_DBG(("ENGAPIAppStateSetPPCInfo:progId[%d] state[%d]",f_ppc_info.program_id, f_ppc_info.ppc_state));
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIIsITVExitByError
 *  Description   : (CQ148140)returns whether the ITV is exit by error or not
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN
    ENGAPIIsITVExitByError(void)
    {

        USHORT  ErrorCode = APPMGR_ERROR_UNKNOWN;
        BOOLEAN Error_Status = FALSE;
        STATUS  Status = NOT_OK;

        EPGE_ENTRY_DBG((" ENGAPIIsITVExitByError"));
        Status = APPMGRGetApplicationErrorCode (&ErrorCode);
        if (Status == OK && ErrorCode == APPMGR_ERROR_NONE)
        {
            Error_Status = FALSE;
        }
        else
    {
            Error_Status = TRUE;
        EPGE_ERROR_DBG((" ITV GET EXITED BY ERROR, ErrorCode = %d",ErrorCode));
        }
        return Error_Status;
    EPGE_EXIT_DBG((" ENGAPIIsITVExitByError"));
    }

/*******************************************************************************
 *
 *  Function Name : ENGAPIAppStateSetLastEPGServiceViewed
 *  Description   : Gets the last service viewed before launch iApp from JEPG.
 *
 *  Parameters    : Service locator
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS
    ENGAPIAppStateSetLastEPGServiceViewed(_in_ LOCATOR *service_locator)
    {
        STATUS              status = ERROR;
        DVB_SERVICE_INFO    service_info= {0};

     EPGE_ENTRY_DBG(("ENGAPIAppStateSetLastEPGServiceViewed"));
        status = DVBSIM_getDVBServiceInfo(service_locator, &service_info);
        if (status == OK)
        {
            f_last_viewed_service.service_id            = service_info.serv_ref.service_id;
            f_last_viewed_service.transport_stream_id   = service_info.serv_ref.transport_stream_id;
            f_last_viewed_service.original_network_id   = service_info.serv_ref.original_network_id;
        }
        else
        {
            SERVICE_REF     service_ref;
            SERVICE_STATUS  service_status;

        EPGE_DBG((" Locator Received is NULL "));
            /* Get the current service */
            status = APPMGRServiceCurrentServiceStatus(&service_ref, &service_status, 0);
         EPGE_DBG((" APPMGRServiceCurrentServiceStatus Status = %d",status));
            memcpy (&f_last_viewed_service, &service_ref, sizeof(SERVICE_REF));
        }
        EPGE_EXIT_DBG(("ENGAPIAppStateSetLastEPGServiceViewed"));
        return status;
    }

/****************Functions Internal To AppEngine ****************************/

/*****************************************************************************
* Function Name :   ConfigureProxyServer
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
#ifdef RETURN_PATH_SUPPORTED
STATUS
    ConfigureProxyServer(void)
    {
        PROXY_SERVER proxy = {{0}};
        STATUS status=OK;
        EPGE_ENTRY_DBG((" ConfigureProxyServer"));
        CLIENT_ConfigureProxyserver(&proxy);
        status = APIOfsConfigProxyServer(&proxy);
        /* ULive01115178 - Needs to be done for APIOFSObjectOpenEx support */
        status |= APIOfsConfigProxyServerEx(&proxy,OFSFunction_Callback);
     EPGE_EXIT_DBG((" ConfigureProxyServer"));
        return(status);
    }
#endif /* RETURN_PATH_SUPPORTED */

/*****************************************************************************
*
* Function Name :   ConfigureServer
* Description   :   Initilaize the string which contains the 'start page' address
*                   Usually file:/index.htm, or jei:/index.htm
* Parameters    :
* Changes       :   g_szInteractiveStartPage
* Returns       :   OK
*
*****************************************************************************/
STATUS
    ConfigureServer(void)
    {
        STATUS status=OK;

    EPGE_ENTRY_DBG((" ConfigureServer"));
    #ifdef RETURN_PATH_SUPPORTED
        if (g_ubServerIPAddress_a || g_ubServerIPAddress_b || g_ubServerIPAddress_c || g_ubServerIPAddress_d)
        {
            APISprintf(0, g_szInteractiveStartPage, (UBYTE *)"http:ii%d.%d.%d.%d:%d/",
                            g_ubServerIPAddress_a, g_ubServerIPAddress_b, g_ubServerIPAddress_c, g_ubServerIPAddress_d,
                            g_usServerPortNum);
        }
        else
    #endif
        {
#ifdef FEATURE_GIRGIT_MANAGER
            /* IF an EPG Update is available in the STB, and if that
             * EPG Update includes an Application (Fdr file),
             * then that Application should be launched.
             */
            if(GiMAPIGirgitManagerGetEpgUpdateAppUrl(g_szInteractiveStartPage) != GiM_OK)
            {
#endif
                CLIENT_GetDefaultAppUrl(g_szInteractiveStartPage);
#ifdef FEATURE_GIRGIT_MANAGER
            }
#endif
        }
     EPGE_EXIT_DBG((" ConfigureServer"));
        return(status);
    }

/*******************************************************************************
 *
 *  Function Name : APPSTATE_EnableGFXClients
 *  Description   : Enables/Disables the graphics operations
 *
 *  Parameters    : BOOLEAN gfx_enable
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APPSTATE_EnableGFXClients(BOOLEAN gfx_enable)
{
    STATUS status = ERROR;
    PL_CONTROL_GFX_CLIENTS payload = {0};

    EPGE_ENTRY_DBG(("APPSTATE_EnableGFXClients"));

    payload.enable = gfx_enable;
    status = APISendSelfEvent(AP_EV_MISC_CONTROL_GFX_CLIENTS, &payload, sizeof(PL_CONTROL_GFX_CLIENTS));

    EPGE_EXIT_DBG(("APPSTATE_EnableGFXClients"));
    return status;
}

/*****************************************************************************
*
* Function Name :   FreeUpOSD
* Description   :   Free up OSD area created
* Parameters    :
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static void FreeUpOSD(void)
{
    EPGE_ENTRY_DBG(("FreeUpOSD"));

#ifndef FEATURE_MULTIPLE_SURFACE_PLANES
    if (tarea)
    {
        APIFreeOSDArea(tarea);
        tarea = NULL;
    }
#ifndef FEATURE_MULTIPLE_SURFACE_CANVAS
    if (offscreen_tag)
    {
        APIFreeOSDArea(offscreen_tag);
        offscreen_tag = NULL;
    }
#endif /* FEATURE_MULTIPLE_SURFACE_CANVAS */
#endif /* FEATURE_MULTIPLE_SURFACE_PLANES */

    EPGE_EXIT_DBG(("FreeUpOSD"));

}

/*****************************************************************************
*
* Function Name :   SetupOSD
* Description   :   Initial state parameters ???
* Parameters    :
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
void
    SetupOSD(void)
    {
        STATUS status;

    EPGE_ENTRY_DBG((" SetupOSD"));
        if ((CurrentVerticalResolution!=def_area.height) && tarea)
        {
            EPGE_DBG(("Freeing the area with vertical resolution [%d]",CurrentVerticalResolution));
            EPGE_DBG(("Previous def_area height [%d]",def_area.height));
            APIFreeOSDArea(tarea);
            def_area.height=CurrentVerticalResolution;
            tarea = NULL;
            if (offscreen_tag)
            {
                EPGE_DBG(("Freeing offscreen tag [%d]",offscreen_tag));
                APIFreeOSDArea(offscreen_tag);
                offscreen_tag = NULL;
            }
        }

#ifndef FEATURE_MULTIPLE_SURFACE_PLANES
        if (!tarea)
        {
            USHORT display_resolution = 0;

#ifdef HD_SUPPORT
            def_area.width = 1280;
            def_area.height = 720;
#endif /* HD_SUPPORT    */

        if(CLIENT_GetBootUpOSDResolution(&display_resolution) == OK)
        {
            if((display_resolution == DR_1280X720P) || (display_resolution == DR_1920X1080I))
            {
                def_area.width = 1280;
                def_area.height = 720;/*TODO :: Recommendation from Graphics team is 720. But that can be done only when Coverted FP reserved area is considered all around*/
                                      /*Changed to 720 as coverted FP is not used */
            }
        }
            status = APIRequestOSDArea(&def_area, &tarea);
            EPGE_DBG(("setUpOSD def_area height[%d] and width[%d]",def_area.height, def_area.width));
            EPGE_DBG(("setUpOSD return of APIRequestOSDArea status[%d] and tarea[%p]",status,tarea));

            if (status != OK)
            {
                /* Try again with 525 line area */
                /* 256 colours */
                EPGE_DBG(("setUpOSD status is not OK"));
                def_area.height = (MAX_525_Y_COORDS - 4);
                status = APIRequestOSDArea(&def_area, &tarea);
            }
            EPGE_DBG(("setUpOSD def_area height[%d] and width[%d]",def_area.height, def_area.width));
            EPGE_DBG(("setUpOSD return of APIRequestOSDArea status[%d] values tarea[%p]",status,tarea));


#if 0
            if (status==OK)
            {
                status = APISetAreaPalette(tarea, palette);
            }
#endif
#ifndef FEATURE_MULTIPLE_SURFACE_CANVAS

            if (status==OK)
            {
                status = APIRequestOffscreenArea(&def_area, &offscreen_tag);

#if 0
                if (status==OK)
                {
                    status = APISetAreaPalette(offscreen_tag, palette);
                }
#endif


            }
#endif /* FEATURE_MULTIPLE_SURFACE_CANVAS */
        }
#endif /*FEATURE_MULTIPLE_SURFACE_PLANES*/
        engine_state.area_tag = tarea;
        ErrorMessage_state.area_tag = tarea;
        native_state.area_tag = tarea;
        EPGE_DBG(("[%s] exit values tarea[%p] and offscreen_tag[%p]",__FUNCTION__,tarea,offscreen_tag));
        EPGE_EXIT_DBG((" SetupOSD"));
    }

/* functions to read/write setup data from the NVRam */
/*****************************************************************************
*
* Function Name :   App_HideBrowser
* Description   :   Hide the browser
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void
    App_HideBrowser(void) /* ML: not used... */
    {
        if (f_bShowingInteractive)
        {
            APPMGRHide ();
            f_bShowingInteractive = FALSE;
        }
    }

/* Sets the return path configuration based on client coniguration
   NOTE: RETURN_PATH_SUPPORTED is an Engine internal macro which will be
   enabled with project features FEATURE_PSTN_CALLBACK OR FEATURE_IP_SUPPORT.
*/
#ifdef RETURN_PATH_SUPPORTED
USHORT
    APPSTATE_SetupReturnPath( void )
    {
        RETURN_PATH_CFG_STRUCT cfg = {0};
        IP_NETWK_IFACE ret_path_cfg = {0};

        EPGE_ENTRY_DBG((" APPSTATE_SetupReturnPath"));

    CLIENT_GetReturnpathDetails(&cfg);

        if ((cfg.return_path_type & RPATH_MASK_ETHERNET) != 0)
    {
            memset(&ret_path_cfg, 0, sizeof(IP_NETWK_IFACE));
            ret_path_cfg.ifType = IP_IF_ETHERNET;
            Browser_StoreReturnPathConfig( &ret_path_cfg );
            APIOfsConfigReturnPath(&ret_path_cfg);
            APIOfsConfigReturnPathEx(&ret_path_cfg, OFSFunction_Callback );
        }

        if ((cfg.return_path_type & RPATH_MASK_INT_PSTN) != 0)
        {
            memset(&ret_path_cfg, 0, sizeof(IP_NETWK_IFACE));
            ret_path_cfg.ifType = IP_IF_INT_PSTN;
        APIStrnCpy(ret_path_cfg.un_cfg.i_pstn.ppp.user_name, cfg.ppp.user_name, PAP_USER_NAME_MAXSIZE);         /* logon user name */
              APIStrnCpy(ret_path_cfg.un_cfg.i_pstn.ppp.user_password, cfg.ppp.user_password, PAP_USER_PASSWORD_MAXSIZE);/* logon password */
              APIStrnCpy(ret_path_cfg.un_cfg.i_pstn.remote_dial_num, cfg.remote_dial_num, PSTN_MODEM_DIAL_STRING_MAXSIZE);/* dialing number */
              ret_path_cfg.un_cfg.i_pstn.retries= cfg.retries;              /* number of retries when modem fails to connect */
              ret_path_cfg.un_cfg.i_pstn.retry_delay = cfg.retry_delay;          /* delay between redial attempts (secs) */
            Browser_StoreReturnPathConfig( &ret_path_cfg );
            APIOfsConfigReturnPath(&ret_path_cfg);
            APIOfsConfigReturnPathEx(&ret_path_cfg, OFSFunction_Callback );
        }

        if ((cfg.return_path_type & RPATH_MASK_EXT_PSTN) != 0)
        {
            memset(&ret_path_cfg, 0, sizeof(IP_NETWK_IFACE));
            ret_path_cfg.ifType = IP_IF_EXT_PSTN;
                APIStrnCpy(ret_path_cfg.un_cfg.x_pstn.ppp.user_name, cfg.ppp.user_name, PAP_USER_NAME_MAXSIZE);        /* logon user name */
                APIStrnCpy(ret_path_cfg.un_cfg.x_pstn.ppp.user_password, cfg.ppp.user_password, PAP_USER_PASSWORD_MAXSIZE);/* logon password */
                APIStrnCpy(ret_path_cfg.un_cfg.x_pstn.remote_dial_num, cfg.remote_dial_num, PSTN_MODEM_DIAL_STRING_MAXSIZE);/* dialing number */
                ret_path_cfg.un_cfg.x_pstn.baudrate = cfg.baudrate;     /* 9600 baud */
                ret_path_cfg.un_cfg.x_pstn.inactivity_timeout = cfg.inactivity_timeout; /* modem link inactivity timeout (secs) */
                ret_path_cfg.un_cfg.x_pstn.retries = cfg.retries;                 /* number of retries when modem fails to connect */
                ret_path_cfg.un_cfg.x_pstn.retry_delay = cfg.retry_delay;          /* delay between redial attempts (secs) */
            Browser_StoreReturnPathConfig( &ret_path_cfg );
            APIOfsConfigReturnPath(&ret_path_cfg);
            APIOfsConfigReturnPathEx(&ret_path_cfg, OFSFunction_Callback );
        }

        if ((cfg.return_path_type & RPATH_MASK_CABLE) != 0)
        {
            memset(&ret_path_cfg, 0, sizeof(IP_NETWK_IFACE));
            ret_path_cfg.ifType = IP_IF_CABLE;
                ret_path_cfg.un_cfg.cable.access_mode = cfg.access_mode;
                ret_path_cfg.un_cfg.cable.ip_bandwidth = cfg.ip_bandwidth;  /* kbits/sec */
                ret_path_cfg.un_cfg.cable.cable_standard = cfg.cable_standard;
                ret_path_cfg.un_cfg.cable.fdc_frequency = cfg.fdc_frequency;
                ret_path_cfg.un_cfg.cable.symbol_rate = cfg.symbol_rate;
            Browser_StoreReturnPathConfig( &ret_path_cfg );
            APIOfsConfigReturnPath(&ret_path_cfg);
            APIOfsConfigReturnPathEx(&ret_path_cfg, OFSFunction_Callback );
        }

        if ((cfg.return_path_type & RPATH_MASK_RS232) != 0)
        {
            memset(&ret_path_cfg, 0, sizeof(IP_NETWK_IFACE));
            ret_path_cfg.ifType = IP_IF_RS232;
              APIStrnCpy(ret_path_cfg.un_cfg.rs232.ppp.user_name, cfg.ppp.user_name, PAP_USER_NAME_MAXSIZE);        /* logon user name */
              APIStrnCpy(ret_path_cfg.un_cfg.rs232.ppp.user_password, cfg.ppp.user_password, PAP_USER_PASSWORD_MAXSIZE);/* logon password */
              ret_path_cfg.un_cfg.rs232.baudrate = cfg.baudrate;             /* baud/100 */
            Browser_StoreReturnPathConfig( &ret_path_cfg );
            APIOfsConfigReturnPath(&ret_path_cfg);
            APIOfsConfigReturnPathEx(&ret_path_cfg, OFSFunction_Callback );
        }
    ConfigureProxyServer();

        EPGE_EXIT_DBG((" APPSTATE_SetupReturnPath"));

       return OK;
    }
#endif /* RETURN_PATH_SUPPORTED */


/*****************************************************************************
*
* Function Name : HandlePendingMarkerEvent
* Description   : Handles any pending marker event used to retry starting the
*                 Browser i.e. sends a marker event if required.
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void
    HandlePendingMarkerEvent(void)
    {
        if (f_bSendMarkerEvent)
        {
            APISetMarkerEvent(MARKER_HANDLE_BROWSER_EVENT);
            f_bSendMarkerEvent = FALSE;
        }
    }

/* Gets the client specific application name of fdr in the format "/filename.fdr" */
STATUS
    APPSTATE_GetAppFDRName(UBYTE *app_fdr_name)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("APPSTATE_GetAppFDRName"));
        if(app_fdr_name != NULL)
        {
            status = CLIENT_GetAppFDRName(app_fdr_name);
            EPGE_DBG(("APPSTATE_GetAppFDRName() returns FDR Name [%s]",app_fdr_name));
        }
        else
        {
            EPGE_ERROR_DBG(("APPSTATE_GetAppFDRName: [INVALID PARAMETER: app_fdr_name is NULL.]"));
        }

        EPGE_EXIT_DBG(("APPSTATE_GetAppFDRName: status [%d]",status));
        return status;
}

/*****************************************************************************
*
* Function Name :   APPSTATE_SetInteractiveFonts
* Description   :   Sets Interactive fonts from client list to
*					Panorama font Engine
* Parameters    :   void
* Returns       :   OK, ILLEGAL_FEATURE
*
*****************************************************************************/
STATUS APPSTATE_SetInteractiveFonts(void)
{
	APP_FONTS font_info ={0};
	STATUS status = ILLEGAL_FEATURE;
	FONT_NAME_LIST *currentFontName = NULL;
	FONT_NAME_LIST *prevFontName = NULL, *nextFontName = NULL;

	if(OK == CLIENT_GetInteractive_App_Fonts(&font_info))
	{
		USHORT font_cnt = 0;
		for(font_cnt = 0 ; font_cnt<font_info.number_of_fonts ; font_cnt++)
		{
			currentFontName = (FONT_NAME_LIST *)APIMalloc(sizeof(FONT_NAME_LIST));
			currentFontName->name = font_info.font_names[font_cnt];
			currentFontName->next = prevFontName;
			prevFontName = currentFontName;
		}
		if(currentFontName)
		{
			status = APIDavinci_UpdateFontScriptList(currentFontName);
			while(currentFontName)
			{
				nextFontName = currentFontName->next;
				APIFree(currentFontName);
				currentFontName = nextFontName;
			}
		}
	}
	return status;
}

/****************************Static Functions *************************************/
#ifdef  FEATURE_RESOURCE_POOL
static STATUS ResourcePoolChangeCallback_GraphicsImageCaching_FEATURE_GIRGIT_MANAGER(RP_CHANGE_SUMMARY* summary, void* user_data)
{
    return APIDavinci_PurgeCanavsCache(summary->RID_list, summary->number_of_resources);
}
#endif

#ifdef FEATURE_GIRGIT_1_0
static STATUS ResourcePoolChangeCallback_GraphicsImageCaching_FEATURE_GIRGIT_1_0(CHANGE_SUMMARY* summary, void* user_data)
{
    return APIDavinci_PurgeCanavsCache(summary->resourceID, summary->size);
}
#endif

/*****************************************************************************
*
* Function Name :   ApplicationStart
* Description   :   Entry Point for the Application Task (bootjava). Triggered
*                   by the EV_STARTUP event. Enable the default event handler.
*                   Initialise the Application Manager, set the callback
*                   functions, and Init MicroChai by letting it register its callbacks.
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS ApplicationStart(ULONG event, void *payload)
{
    STATUS              status;
#ifndef FEATURE_LONG_REPEAT_KEY_SUPPORT
    UBYTE               hold_time = 0;
    UBYTE               repeat_period = 0;
#endif
    OSDYUVCOLOUR        bg_colour={24, 128, 128, 0xD8}; /* black */
    ISO639              default_si_lang = {{0}};
    ULONG               SpoofValue = 0;
    OOB_CONFIG_PARAM    oob_config_data = {0};
    OSDYUVCOLOUR        overt_fp_clut[FP_CLUT_TWO_FIFTY_FIVE_COLORS] = {{0}};
    UBYTE               fp_clut_color_depth = FP_CLUT_TWO_FIFTY_FIVE_COLORS;
    TABLE_TYPE_LINKAGE_DESC ssu_table_type_supported = TABLE_TYPE_NIT;
#ifdef FEATURE_IP_SUPPORT
    PROVISION_INFORMATION prov_info = {{0}};
    USHORT                prov_info_type = 0;
    USHORT                address_index = 0;
    USHORT                num_of_mcast_address = 0;
#endif /*FEATURE_IP_SUPPORT*/
    UBYTE               char_set = 0;
#ifdef FEATURE_EPG_ADS
    USHORT zone_id = 0;
#endif
    SUB_CC_DISPLAY_PREF subt_pref = {{0}};
    SUBTITLE_STANDARD *subt_standard = NULL;
    USHORT num_subt_pref = 0;
    USHORT loop_subt_pref = 0;
    TABLE_TYPE_PID      table_typepid = {0};
    USHORT              pid_index = 0;
    BOOLEAN is_super_lnb_active = FALSE;

#ifdef BOOTUP_PROFILING_ENABLED
    APIGetTimeInMS(&app_start_time);
#endif
#ifdef FEATURE_PPVR_SUPPORT
    ULONG ppvr_payload = DP_EVENT_APP_INITIALIZED;
    STATUS int_status = ERROR;
#endif /* FEATURE_PPVR_SUPPORT */
    USHORT nit_pid = 0;

    EPGE_DBG(("ApplicationStart: EV_STARTUP caught..."));
    EPGE_IPC_MILESTONE_DBG(("IPCMSB1 APPLICATION START"));
    EPGE_MGW_MILESTONE_DBG(("MGWMSB1 APPLICATION START"));

    /* Initialise Flash Filesystem */
    FMInit ((const FAT *)filesys);

    /* TODO : define the proper impl in future */

#if defined(WIN32)
    SimInitialize_AppStart();
#endif

    SpoofValue = CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue();

    if (0 !=  SpoofValue)
    {
        ssu_table_type_supported = CLIENT_GetDownloadSpoofing_OUI_SSU_Table_Type();

        if(ssu_table_type_supported == TABLE_TYPE_NIT)
        {
            /* To enable the DOWNLOAD_SPOOFING feature using NIT */
            APISetCoreConfigParam(DOWNLOAD_SPOOFING, (TAG)SpoofValue);
        }
        else if(ssu_table_type_supported == TABLE_TYPE_BAT)
        {
            /* To enable the DOWNLOAD_SPOOFING feature using DVB standard SSU BAT (0xFF00)*/
            APISetCoreConfigParam(ENABLE_SSU_BAT, (TAG)SpoofValue);
        }
    }

    /* Initialise YUV palette from 256 colour RGB palette */
#ifndef FEATURE_DV3
    PALETTE_ConvertRGBToYUV(default_rgb_palette, palette, 256);
#endif /* FEATURE_DV3 */
    /* CQ#253061: setting the client specific finger printing color palette values */
    if( CLIENT_GetFingerprintClutColorDepth(&fp_clut_color_depth) == OK)
    {
        if((CLIENT_GetFingerprintClutColors(overt_fp_clut,fp_clut_color_depth)) == OK)
        {
            APICaRegisterOvertFingerprintCLUT (overt_fp_clut, fp_clut_color_depth);
        }
    }

    APPMGREnableEnhancedKeyHandling(CLIENT_IsEnhancedKeyEnableOnBootUp());

/* If FEATURE_LONG_REPEAT_KEY_SUPPORT is enabled Engine will generate the
repeat and long key notifications. Hence we should not set these values with core which
will trigger default repeat notifications from SHIM. */
#ifndef FEATURE_LONG_REPEAT_KEY_SUPPORT
    if (CLIENT_SetKeyRepeatPeriod(&hold_time,&repeat_period) == OK)
    {
        APISetKeyRepeatPeriod(hold_time,repeat_period);
    }
#endif

    /*Set the Core config param to set Sattellite Tuning Mode*/
    APISetCoreConfigParam(SET_SATELLITE_GENERIC_TUNING, (TAG)CLIENT_GetSatelliteTuningMode());

    /*Set the Core config param to enable/disable the multiple go for subtitle object*/
    APISetCoreConfigParam (ENABLE_MULTIPLE_GO_FOR_SUBTITLES, (TAG) CLIENT_IsMultipleGoForSubtitleEnabled());

    /*Set the Core config param to set the teletext subtitle default transparency*/
    APISetCoreConfigParam (TELETEXT_SUBTITLE_BG_TRANSPARENCY, (TAG) CLIENT_GetDefaultTtxtSubtitleTransparency());

    /*Set the Core config param to set the Teletext Magazine player default transparency*/
    APISetCoreConfigParam (TELETEXT_MAGAZINE_BG_TRANSPARENCY, (TAG) CLIENT_GetTeletextDefaultTransparencyLevel());

    /*Set the Core config param whether to support HD recordings or not*/
    APISetCoreConfigParam ( ENABLE_HD_SUPPORT , (TAG)CLIENT_IsHDSupported());

    /* ULive00774064: Setting this CORE CONFIG param is not required as it is replaced by USER_CONFIRM_DOWNLOAD*/
    /* APISetCoreConfigParam(USER_CONFIRM_IMMEDIATE_DOWNLOAD , (TAG)CLIENT_IsUserConfirmedSoftwareDownloadEnabled());*/

    /*Set the Core config param for how long the box needs to wait in standby before software download.*/
    APISetCoreConfigParam(SOFTWARE_DOWNLOAD_WAIT_TIME,(TAG)CLIENT_GetSoftwareDownloadStandbyWaitTime());

    APISetCoreConfigParam(KEEP_DISPLAY_FORMAT_IN_DOWNSCALED_VIDEO,(TAG)CLIENT_IsKeepDisplayFormatInPIGWindow());


#ifdef FEATURE_AMS
    /*Set the Core config param to support AMS version display in diagnostic screen*/
    APISetCoreConfigParam(ENABLE_AMS, (TAG)TRUE);
#endif /* FEATURE_AMS */

    if (CLIENT_IsSoftwareDownloadNotificationReq() == TRUE)
    {
        APISetCoreConfigParam(USER_CONFIRM_DOWNLOAD,(TAG)TRUE);
    }

    if ( (CLIENT_GetOCTConfigParam(&oob_config_data)) != ERROR )
    {
        APISetCoreConfigParam ( OCT_SATELLITE, (TAG)(&oob_config_data));
    }

    if (CLIENT_IsVolumeCompensationEnabled())
    {
        APISetCoreConfigParam(SET_VOLUME_BOUQUET, (TAG)(NULL));
    }

    if(CLIENT_GetDVBCharSetPrefix(&char_set) == OK)
    {
        APISetCoreConfigParam(DVB_TEXT_PREFIX,(TAG)(ULONG)char_set);
    }

    if (CLIENT_DisablePrivateDataSpecifier() == TRUE)
    {
        APISetCoreConfigParam(IGNORE_NDS_PRIVATE_DATA_SPECIFIER,(TAG)TRUE);
    }

#ifdef FEATURE_IP_SUPPORT
    /*If configuration document or OCT support is not there in any of IPTV project then
      engine needs to configure the default EMM and SI multicast address with core.*/
    num_of_mcast_address = CLIENT_getNumOfDefaultMulticastAddress();/*configure only if there is valid address defined*/
    for (address_index = 0; address_index < num_of_mcast_address; address_index++ )
    {
        status = CLIENT_getDefaultMuticastAddressList(address_index, &prov_info_type, &prov_info);
        EPGE_DBG(("ApplicationStart CLIENT_getDefaultMuticastAddressList status =%d ", status));
        if (OK == status)
        {
            EPGE_DBG(("ApplicationStart address_index =%d", address_index));
            EPGE_DBG(("ApplicationStart prov_info_type = 0x%x Size=%d", prov_info_type, prov_info.ip_info_list.size));
            status = APISetProvisionInformation(prov_info_type, &prov_info);
            EPGE_DBG(("ApplicationStart APISetProvisionInformation status =%d ", status));
        }
    }
#endif /*FEATURE_IP_SUPPORT*/

    status = CLIENT_GetDefaultSiLanguagePref( &default_si_lang );

    if ( status == OK )
    {
        APISetSiDefaultLang( default_si_lang );
    }

    if (CLIENT_IsEITScheduleNotificationDisabled())
    {
        APISetCoreConfigParam(UNSUBSCRIBE_EIT_SCHED_NOTIFICATIONS, (TAG)TRUE);
    }

    /*Set the Core config param to Unsubscribe table Acq notifications */
    APISetCoreConfigParam(UNSUBSCRIBE_TABLE_ACQ_NOTIFICATIONS,(TAG)CLIENT_GetUnsubscribedTableInformation());

#ifdef FEATURE_EPG_ADS
    zone_id = CLIENT_GetBootUpAdIframeZoneID();
    if (zone_id != DL_INVALID_ZONE_ID)
    {
        DLAPISetConfigParam(DL_CONFIG_BOOTUP_IFRAME_ZONE_ID, (void *)((ULONG)zone_id));
    }

    zone_id = CLIENT_GetBootUpAdVideoZoneID();
    if (zone_id != DL_INVALID_ZONE_ID)
    {
        DLAPISetConfigParam(DL_CONFIG_BOOTUP_VIDEO_ZONE_ID, (void *)((ULONG)zone_id));
    }
#endif

    APISetEmailIndicator(FALSE);

    g_dlsDefLineStandard = CLIENT_DefaultLineStd();

    g_bLines_625=(g_dlsDefLineStandard == dls_625_line ? TRUE : FALSE);

    CurrentVerticalResolution= (g_bLines_625 ? (MAX_625_Y_COORDS - 4) : (MAX_525_Y_COORDS - 4));

    def_area.height=CurrentVerticalResolution;

    EPGE_DBG(("g_dlsDefLineStandard[%d] g_bLines_625[%d] CurrentVerticalResolution[%d]",
        g_dlsDefLineStandard, g_bLines_625, CurrentVerticalResolution));

#ifdef BOOTUP_PROFILING_ENABLED
        APIGetTimeInMS(&start_time);
#endif

#ifndef ENABLE_ANDROID_SUPPORT
        SetupOSD();
#endif //!ENABLE_ANDROID_SUPPORT

#ifdef BOOTUP_PROFILING_ENABLED
        APIGetTimeInMS(&end_time);
        UpdateApplicationTime((end_time - start_time),"SetupOSD");
#endif

#ifdef ENABLE_ANDROID_SUPPORT
    {
        FONT *subtitle_font = NULL;
        /*Register the Client specific Core font for subtitle */
        if(NULL != (subtitle_font = CLIENT_ClientSubtitleFont()))
        {
            APISetSubtitleFont(subtitle_font);
        }
        else
        {
            /* Register the multiple subtitle fonts for text based subtitles with Core */
            APIRegisterSubtitleFonts(CLIENT_GetSubtitleFontList(), CLIENT_GetSubtitleFontCount());
            /* Register the multiple replacement triplets for different language with Core */
            APIRegisterTeletextTriplets(CLIENT_GetTeletextTripletList(), CLIENT_GetTeletextTripletsCount());
        }
    }
#endif //ENABLE_ANDROID_SUPPORT

#ifndef FEATURE_MULTIPLE_SURFACE_PLANES
#ifndef DISABLE_DROID_GRAPHICS
    if (tarea)
    {
        ClearOSDArea();
#endif //DISABLE_DROID_GRAPHICS
#endif /* FEATURE_MULTIPLE_SURFACE_PLANES */
        /* Get the client configured backgroud colour. */
        CLIENT_GetDefaultBackgroundColour(&bg_colour);
        /* Set the background plane colour - don't care if this fails really... */
        APISetBackground(&bg_colour);

        APPMGRInit();

        APISetEventCallback(APPMGR_SendCoreEventToApplication);

        APPMGRKeepIFrameOnAppStart(TRUE);

        RegisterAPPMGRCallbacks();

        /** HD OSD - **/
        APPMGRRegisterCallbacks(&(APPMGRRegisteredInterfaces[0]));


    #ifdef WIN32
        {
        /* Registering the VOD callbacks for simulation */
        extern void Simulator_RegisterVODCallbacks();
        Simulator_RegisterVODCallbacks();
        }
    #endif

        /* TODO: move this to APPMGRImpl.c */
        APPMGRRegisterKeyboards(keyboards, sizeof(keyboards) / sizeof(APPMGR_KEYBOARD *));

#ifdef FEATURE_OVERLAY_APP
        APPMGRPopRunHandlerList();
#endif /* FEATURE_OVERLAY_APP */

        /* AppManager will decide what are the ENGINES to be intialized
           Previously the ENGINE intialization was done in AppEngine
           Now AppManager will do the initialization */
        status = AppMgr_Engine_Init();

        if (status == OK)
        {
            RegisterFontsWithCoreAndAppMgr();
            /* Hebrew Text Reversal Algorithm (post word wrap) */
            APPMGRRegisterTextModifierFn((UBYTE) CHARSET_HEBREW, (BOOLEAN) TRUE, (APPMGR_MODIFY_TEXT_BUFFER_FN) TEXTFMT_ReverseHebrewText);
            /* Arabic Text PreProcess Algorithm (pre word wrap) */
            APPMGRRegisterTextModifierFn(CHARSET_ARABIC, FALSE, (APPMGR_MODIFY_TEXT_BUFFER_FN) TEXTFMT_ProcessArabicText);
            /* Arabic Text Reversal Algorithm (post word wrap) */
            APPMGRRegisterTextModifierFn(CHARSET_ARABIC, TRUE, (APPMGR_MODIFY_TEXT_BUFFER_FN) TEXTFMT_ReverseArabicText);
        }
        APIRequestSecondTick(TRUE);
        APIRequestMinuteTick(TRUE);
#ifndef FEATURE_MULTIPLE_SURFACE_PLANES
#ifndef DISABLE_DROID_GRAPHICS
    }
#endif //DISABLE_DROID_GRAPHICS
#endif /* FEATURE_MULTIPLE_SURFACE_PLANES */

#ifdef ENABLE_EMD_SUPPORT
    DBSAdapter_Init();
#else
    /* APPINIT_Startup inits SDBM ONS DB which requires client config values */
    SDBMAdapter_init(); /* SDBM task initialisation */
#endif

    FrontPanel_Init();

#ifdef BOOTUP_PROFILING_ENABLED
    APIGetTimeInMS(&start_time);
#endif

    /* Systemstring init before appengine init so that systemstring APIs can be accessed*/
#ifdef ENABLE_CMC_UTILS
    SYSTEMSTRING_Init();
#endif

    APPINIT_Startup(); /* Startup EPG Engine features that occur after task initialisation */

#ifdef FEATURE_ANALYTICS_LOGGER
    if (NULL != f_ivp_logger_mw_init_callback)
    {
        f_ivp_logger_mw_init_callback();
    }
#endif /* FEATURE_ANALYTICS_LOGGER */

    status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);

    if ((OK == status) && (TRUE == is_super_lnb_active) && (TRUE == CLIENT_EnableNonStdTablePID()))
    {
         for(pid_index = 0; pid_index < CLIENT_GetMaxTablePidInfo(); pid_index++)
         {
            status = CLIENT_GetTablePidData(pid_index, &table_typepid);
            if(status == OK)
            {
                if ((NIT == table_typepid.table_type))
                {
                    /*If DCSS NIT PID is persisted use that value*/
                    if (OK == ENGAPIStorageGetDCSSNITPID(&nit_pid))
                    {
                        table_typepid.pid = nit_pid;
                    }
                    status = APISetTablePID(table_typepid.table_type, table_typepid.pid);
                    break;
                }
            }
         }
    }
    else
    {
#ifdef FEATURE_DCSS_REPROGRAMMING
        if ((OK == status) && (TRUE == is_super_lnb_active))
        {
            DCSSReprogram_SetNITPIDForLastReprogStage();
        }
#endif
    }

#ifdef FEATURE_PPVR_SUPPORT
    int_status = APISendSelfEvent(AP_EV_MISC_DP_EVENT_APP_INITIALIZED,
                                                        &ppvr_payload,
                                                        sizeof(USHORT));
    if( ERROR == int_status )
    {
        EPGE_DBG(("APPINIT_Startup: Sennt PPVR event failed!!, status = %d",int_status));
    }
#endif

    status  = ENGAPISystemEnableVideoPlane(FALSE);
    EPGE_DBG(("APPINIT_Startup: ENGAPISystemEnableVideoPlane status = %d",status));
#ifdef BOOTUP_PROFILING_ENABLED
    APIGetTimeInMS(&end_time);
    UpdateApplicationTime((end_time - start_time),"APPINIT_Startup");
#endif

#if (defined (STBS) || defined (ENABLE_VSTB_PROFILE))
    /* reading the bouquet ID memcfg, Since we dont have smartcard .can be changed for the different stream*/
    ENGAPIVideoguardSetBouquetID(EPGE_STBS_BOUQUET_ID);
#endif


#ifdef FEATURE_GIRGIT_1_0
    ENGAPIResourcePoolRegisterForChangeNotification(0, ID_IMAGES, (RPChangeCallback)ResourcePoolChangeCallback_GraphicsImageCaching_FEATURE_GIRGIT_1_0);
#endif
#ifdef FEATURE_RESOURCE_POOL
    RPAPIRegisterResourcePoolUpdateListener(RESOURCE_POOL_HANDLE_ALL, (RPChangeListener)ResourcePoolChangeCallback_GraphicsImageCaching_FEATURE_GIRGIT_MANAGER, RESOURCE_SCHEMA_FILTER_GIRGIT_IMAGE);
#endif

#ifdef FEATURE_PSEUDO_PF
    APISetCoreConfigParam (PF_SCHEDULING_MODE_FOR_PSEUDO_PF_ENABLED,
                            (TAG)CLIENT_GetPsuedoPFSchedulingMode ());
#endif /* FEATURE_PSEUDO_PF */

    /* This will set the interactive home page */
    ConfigureServer();
    PMM_Init();

#ifdef FEATURE_PERIODIC_REBOOT
    PeriodicReboot_Init();
#endif

#ifdef FEATURE_LUMINOSITY_CONTROL
    LUMINOSITY_Control();
#endif
/* ULive00895397- Changes required for BAT update during VOD Playback. */
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
    APISetCoreConfigParam(VOD_NETWORK_ID, (TAG)(ULONG)CLIENT_GetNITCableVODotherNetworkId());
#endif


    /* Registering APPMGR_EV_APPLICATION_STATE_ITV_TRANSITION event with the internal event queue */
    status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_ITV_START, ITVStartHandler);

    status = CLIENT_GetSubtitlePreferenceOrder(&subt_standard, &num_subt_pref);
    EPGE_DBG(("ApplicationStart: CLIENT_GetSubtitlePreferenceOrder: status[%d] num_subt_pref[%d]",
               status, num_subt_pref));

    if (status == OK)
    {
        for (loop_subt_pref = 0; loop_subt_pref < num_subt_pref; loop_subt_pref ++)
        {
            subt_pref.display_pref[loop_subt_pref] = subt_standard[loop_subt_pref];
        }

        /* Setting the preference order with CORE */
        APISetCoreConfigParam(SELECT_SUB_CC_DISPLAY_PREFERENCE, (TAG)&subt_pref);
    }

    /* Setting the enable/disable subtitle on default language with CORE */
    APISetCoreConfigParam(DISABLE_SUBTITLES_IN_DEFAULT_LANGUAGE,
            (TAG)CLIENT_DisableSubtitlesInDefaultLanguage());

    /* Setting the Closed Caption config params
     * ULive01501382:CLONE of 1163494: CLONE of 1288956: Configuring the Closed Caption display params
     */
#ifdef FEATURE_CLOSED_CAPTIONS
    SetClosedCaptionConfigParams();
    SetClosedCaptionVBIInsertationOnOff();
#endif /* FEATURE_CLOSED_CAPTIONS */

#ifdef FEATURE_UPNP_MEDIARENDERER
    status |= REMOTERCSACTION_InitHandler();
    status |= REMOTEAVTACTION_InitHandler();
#endif /* FEATURE_UPNP_MEDIARENDERER */

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
    UPNPCLIENT_ControlServices();
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

EPGE_DBG(("ApplicationStart : URL path of assets : [%s]",CLIENT_GetResidentThemeCatalogURL()));

#ifdef FEATURE_OPEN_APP_SUPPORT
    SetUserAgent();
#endif

#ifdef ENABLE_EPG_RELOAD
    if (strstr(CLIENT_GetResidentThemeCatalogURL(),"http") != NULL)/* Loading of assets from IP source */
    {
        status = CheckforIP();
        if (status == OK)/* IP acquired */
        {
            EPGE_DBG(("ApplicationStart : IP_STATUS_SUCCESS Go Ahead with EPG Initialisation"));
            APPSTATE_EPGInit();
        }
        else/* If IP not acquired immediately, start a timer for IP to acquire and then load the assets. Here default handler is set to handle all the events coming */
        {
            EPGE_DBG(("ApplicationStart : Setting handler to evnt_hndl_default in case of HTTP loading of assets"));
            status = SetDefaultHandlerList((EVENTHDL *)evnt_hndl_default);
            EPGE_DBG(("ApplicationStart : SetDefaultHandlerList return status = %d",status));
            StartIPAcquisitionTimer(THRESHOLD_TIME_IP_ACQUISTION);
        }
    }
    else/* Loading of assets from a non-IP source */
    {
        EPGE_DBG(("ApplicationStart : Loading of assets from non-IP source"));
        APPSTATE_EPGInit();
    }
#else
#if defined(FEATURE_OPEN_APP_SUPPORT) && defined(FEATURE_APPSTORE)
    status = SetDefaultHandlerList((EVENTHDL *)evnt_hndl_default);
    /*This code is commented out because HTML EPG is not needed now*/
    /*EPGE_DBG(("ApplicationStart: Install Packeged EPG: Start"));
    if(status == OK)
    {
        status = PACKAGEDAPP_Install();
    }
    EPGE_DBG(("ApplicationStart: Install Packeged EPG status[%d]", status));*/
#endif
#ifdef FEATURE_SECURE_NVRAM_CLEAR
	StartSecureNvramClearProcess();
#else
    EPGE_DBG(("ApplicationStart: Launch EPG"));
    APPSTATE_EPGInit();
#endif /* FEATURE_SECURE_NVRAM_CLEAR */
#endif /* ENABLE_EPG_RELOAD */

/* ULive02091651 - Middleware should be initialized during boot-up based on project config for platforms using Open Application APIs */
#ifdef FEATURE_OPEN_APP_SUPPORT

    /* Claim control of the fullscreen OSD before we startup Davinci */
    status = APISetCoreConfigParam(INTERACTIVE_APP_RUNNING, (TAG)TRUE);
    EPGE_DBG(("ApplicationStart : APISetCoreConfigParam return INTERACTIVE_APP_RUNNING status = %d",status));
    status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)TRUE);
    EPGE_DBG(("ApplicationStart : APISetCoreConfigParam return ENABLE_INTERACTIVE_APPS_SUBTITLES status = %d",status));

    status = APIEnableVideoPlane(TRUE);
    EPGE_DBG(("ApplicationStart : APIEnableVideoPlane return status = %d",status));
    status = ENGAPIVideoguardSetBouquetID(CLIENT_GetDefaultCardBouquetID());
    EPGE_DBG(("ApplicationStart : ENGAPIVideoguardSetBouquetID return status = %d",status));
#endif
    SetEPGFonts();
#ifdef SYSTEMD_SUPPORT
    status = APINotifySystemd(SD_MW_STATE_APPTASK_INIT_READY);
    if(status != OK)
    {
         status = ERROR;
    }
    EPGE_DBG(("ApplicationStart : systemd notification on MW tasks completion, return status = %d",status));
#endif
#ifdef FEATURE_MOCA_SUPPORT
        MoCA_Init();
#endif

    return (status);
}

static void
    ClearOSDArea(void)
    {
        if (tarea)
        {
            APIClearArea(tarea, 0);
            APIShowArea(tarea, TRUE);
#ifndef FEATURE_MULTIPLE_SURFACE_CANVAS
            if (offscreen_tag)
            {
                APIClearArea(offscreen_tag, 0);
            }
#endif /* FEATURE_MULTIPLE_SURFACE_CANVAS */
        }
    }
#ifdef FEATURE_SECURE_NVRAM_CLEAR
static STATUS StartSecureNvramClearProcess(void)
{
    STATUS status = ERROR;
    UBYTE num_of_keys = 0;
    UBYTE num_of_leds = 0;
    UBYTE loop_count = 0;
    UBYTE *led_info = NULL;
    ChangeState(&engine_state);
    status = CLIENT_GetNumOfKeysforSecureNVRAMClear(&num_of_keys);
    if (OK == status)
    {
        APPMGREnableSecureNVRAMKeyProcessing(num_of_keys, CLIENT_GetSecureNVRAMClearKeyInfo());
        status = CLIENT_GetLEDInfoforSecureNVRAMClear(&num_of_leds, &led_info);
        if (OK == status)
        {
            for (loop_count = 0; loop_count < num_of_leds; loop_count++)
            {
                APISetFrontPanelIndicator(*(led_info+ loop_count) , TRUE);
            }
            ENGAPIAppStateSetAlarmforNVMClear();
        }
    }
    return status;
}
static void BootEPG(ULONG event, void *payload)
{
    UBYTE num_of_leds = 0;
    UBYTE loop_count = 0;
    UBYTE *led_info = NULL;
    OPERATING_MODES mode;
    CLIENT_GetLEDInfoforSecureNVRAMClear(&num_of_leds, &led_info);
    for (loop_count = 0; loop_count < num_of_leds; loop_count++)
    {
        APISetFrontPanelIndicator(*(led_info+ loop_count) , FALSE);
    }
	APIGetStandby(&mode);
	if(mode == STANDBY_MODE)
	{
		APISetFrontPanelIndicator(INDICATOR_STANDBY , TRUE);
	}
    APPMGRDisableSecureNVRAMKeyProcessing();
    APPSTATE_EPGInit();
}
static STATUS SecureNVMDelayedBootUpHandler(TAG *user_data)
{
    ULONG payload = 0;
    APISendSelfEvent(AP_EV_MISC_DELAYED_STARTUP_EVENT, (void *)&payload, sizeof(payload));
    return OK;
}
#endif /* FEATURE_SECURE_NVRAM_CLEAR */

/*****************************************************************************
*
* Function Name : ResetSettingsOnITVExit
* Description   : Resets the settings based on the settings masked passed,
                  on interactive app exit.
* Parameters    : ULONG *settings - contains masks for the properties to be reset on
                  interactive app exit.
* Changes       :
* Returns       : void
*
*****************************************************************************/
static void ResetSettingsOnITVExit(void)
{
    STATUS status              = ERROR;
    UBYTE font_list_size       = 0;
    UBYTE font_count           = 0;
    ULONG settings             = RESET_SETTINGS_NONE;
    CLIENT_FONT_EX client_font = {0};

    status = CLIENT_GetITVExitResetSettings(&settings);

    if ((OK == status) && (settings & RESET_SETTINGS_FONT))
    {
        font_list_size = CLIENT_NumClientFonts();
        for (font_count=0; font_count < font_list_size; font_count++)
        {
            status = CLIENT_GetClientFont(font_count,(CLIENT_FONT_EX*) &client_font);
            if (status == OK)
            {
                status = APPMGRReleaseFont(client_font.core_font);
                EPGE_DBG(("ResetSettingsOnITVExit : APPMGRReleaseFont return status = %d",status));
                if (status == OK)
                {
                    status = APIDavinci_UnregisterFont(client_font.core_font);
                    EPGE_DBG(("ResetSettingsOnITVExit : APIDavinci_UnregisterFont return status = %d",status));
                }
            }
        }

        RegisterFontsWithCoreAndAppMgr();

    }

}

/*****************************************************************************
*
* Function Name :   ApplicationStillPict
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS
    ApplicationStillPict(ULONG event, void *payload)
    {
        APIEnableStillPlane(TRUE);
        return OK;
    }

static  TIMEUTIL_TIMER
    f_signal_lock_timer    = {0, NULL, NULL};

/* Notification for current locking status */
static STATUS
    TimerProc_signalLoc (_in_ TIMEUTIL_TIMER *timer)
    {
        if (ENGAPIStatesGetApplicationType() == A_ITV)
        {
            f_itv_exit_event = EV_SERVICE_STATUS;
        }
        ApplicationExitInteractive();
        return OK;
    }

static void
    clearTimer_signal_lock()
    {
        TIMEUTIL_ClearTimer(&f_signal_lock_timer);
    }

static void SetTimer_signal_lock()
{
    f_signal_lock_timer.delay = (ULONG) CLIENT_GetTimeoutSignalLockNotification();
    f_signal_lock_timer.timer_proc = (TIMEUTIL_TIMER_PROC) TimerProc_signalLoc;
    TIMEUTIL_SetTimer(&f_signal_lock_timer);
}


#ifdef FEATURE_GENIE_SUPPORT
/*****************************************************************************
*
* Function Name :   GenieExitReasonCode
* Description   :
* Parameters    :   event    the event fired
*                   payload  the event payload
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static STATUS GenieExitReasonCode(ULONG event, void *payload)
{
	ULONG  *genie_payload = (ULONG *)payload;
    STATUS status         = NOT_OK;

	if((event == AP_EV_GENIE_EXIT_REASON_CODE) && (genie_payload != NULL))
	{
		f_itv_exit_event = *genie_payload;
		status = ApplicationExitInteractive();
	}

	return(status);
}

/*****************************************************************************
*
* Function Name :   GenieEventHandler
* Description   :
* Parameters    :   event    the event fired
*                   payload  the event payload
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static STATUS GenieEventHandler(ULONG event, void *payload)
{
   	ULONG *smartCardState = NULL;

	EPGE_DBG(("GenieEventHandler Entry, event:[0x%x]", event));

    switch (event)
    {
	    case AP_EV_GENIE_EVENT_CARD_SIMULATION:
			smartCardState = (ULONG *)payload;
			ENGAPIGENIESUPPORTSetSmartCardStatus(*smartCardState);
		break;

	    default:
	        break;
    }

    EPGE_DBG(("GenieEventHandler exit"));

    return OK;
}
#endif /* FEATURE_GENIE_SUPPORT */

#ifndef DISABLE_INTERACTIVE_HANDLING
/*****************************************************************************
*
* Function Name :   ExitITVHandler
* Description   :   Handler for events that may cause iTV to
*                   be unloaded. The status of iTV is checked, and the event
*                   that caused iTV exit is re-fired at the EPG Engine/EPG.
*                   The start URL for ITV may also be re-fired.
* Parameters    :   event       the event fired
*                   payload     the event payload
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static STATUS ExitITVHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_CONTINUE;
    PL_CA_OSD_MSG osd_msg = {0};
    PL_CA_EVENT_VIEWING_STATUS * ca_event_viewing_status = NULL;
    PL_CA_EVENT_VIEWING_STATUS ca_viewing_status  = {{0}};
    PL_CADRM_VIEWING_STATUS *cadrm_viewing_status = NULL;
    LOCATOR evt_loc = {0};

#ifdef FEATURE_ENHANCED_KEY_HANDLING
    /* Get the event from payload for enhanced key handling */
    if(event == EV_KEY_EX)
    {
        event = ((PL_KEY_EX*)payload)->key_event_id;
    }
#endif /* FEATURE_ENHANCED_KEY_HANDLING */
#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "appstate: ExitITVHandler event 0x:%X application_type :%d ",event, ENGAPIStatesGetApplicationType());
#endif

    if (ENGAPIStatesGetApplicationType() == A_ITV)
    {

        /* Conditional ITV Exit : loss of signal */
        if (event == EV_SERVICE_STATUS)
        {
            status = STATUS_CONTINUE;
            ITVServiceStatusHandler((APPMGR_SERVICE_STATUS *)payload);
        }
        else
        {
            switch(event)
            {
                case EV_FP_KEY_SELECT:
                case EV_IR_KEY_SELECT:
                case EV_FP_KEY_HELP:
                case EV_IR_KEY_HELP:
                case EV_FP_KEY_PLAY:
                case EV_IR_KEY_PLAY:
                case EV_IR_KEY_STOP:
                case EV_FP_KEY_STOP:
                case EV_IR_KEY_PAUSE:
                case EV_FP_KEY_PAUSE:
                case EV_IR_KEY_REWIND:
                case EV_FP_KEY_REWIND:
                case EV_IR_KEY_FASTFORWARD:
                case EV_FP_KEY_FASTFORWARD:
                case EV_IR_KEY_SKIP_REWIND:
                case EV_FP_KEY_SKIP_REWIND:
                case EV_IR_KEY_SKIP_FORWARD:
                case EV_FP_KEY_SKIP_FORWARD:
                case EV_IR_KEY_RECORD:
                case EV_IR_KEY_INTERACTIVE:
                case EV_IR_KEY_BMAIL:
                case EV_FP_KEY_BMAIL:
                case EV_IR_KEY_CHANNEL_UP:
                case EV_IR_KEY_CHANNEL_DN:
                case EV_FP_KEY_CHANNEL_UP:
                case EV_FP_KEY_CHANNEL_DN:
                case EV_IR_KEY_INFO:
                case EV_FP_KEY_INFO:
                case EV_FP_KEY_INFO_INTERACTIVE:
                case EV_IR_KEY_GUIDE:
                case EV_FP_KEY_GUIDE:
                case EV_IR_KEY_MENU:
                case EV_FP_KEY_MENU:
                case EV_IR_KEY_PRIVATE_00:
                case EV_IR_KEY_PRIVATE_01:
                case EV_IR_KEY_PRIVATE_02:
                case EV_IR_KEY_PRIVATE_03:
                case EV_IR_KEY_PRIVATE_04: /*MRN-13082007-CQ148141*/
                case EV_IR_KEY_CANCEL:
                case EV_IR_KEY_TV:
                case EV_IR_KEY_MOSAIC:
                case EV_FP_KEY_MOSAIC:
                case AP_EV_ITV_BRODCASTER_NETWORK_TUNE:
                case AP_EV_ITV_AUTO_STANDBY_WARNING:
                case EV_IR_KEY_CUST_SERV: /*CQ247375 */
                case EV_IR_KEY_BOX_OFFICE:
                case AP_EV_ITV_EXIT_ANDROID:
                case AP_EV_ITV_EXIT_PERIODIC_REBOOT:
                {
                    status = OK;
                    f_itv_exit_event = event;
                    ApplicationExitInteractive();
                }
                break;

                case EV_CA_MSG_DISPLAY:
                {
                    osd_msg = *((PL_CA_OSD_MSG *) payload);
                    if(osd_msg.msg_number != 0)
                    {
                        f_itv_exit_event = event;
                        ApplicationExitInteractive();
                    }
                }
                break;

                case EV_CA_EXTENDED_MSG_DISPLAY:
                {
                    osd_msg = *((PL_CA_OSD_MSG *) payload);
                    if(osd_msg.msg_number != 0)
                    {
                        f_itv_exit_event = event;
                        ApplicationExitInteractive();
                    }
                }
                break;

                case EV_CA_CARD_STATUS:
                {
                    PL_CA_CARD_STATUS* card_status_payload = (PL_CA_CARD_STATUS*)payload;
                        if( (card_status_payload->card_status != CA_CARD_READY) &&
                            (card_status_payload->card_status != CA_CARD_INSERTED ))
                    {
                        f_itv_exit_event = event;
                        ApplicationExitInteractive();
                    }
                }
                break;

                case EV_CA_EVENT_VIEWING_STATUS:
                case EV_CADRM_VIEWING_STATUS:
                {
                    if(CLIENT_ExitInteractiveForUnhandledViewingProblem() == TRUE)
                    {
                        if(EV_CADRM_VIEWING_STATUS == event)
                        {
                            cadrm_viewing_status = (PL_CADRM_VIEWING_STATUS *)payload;
                            if((CADRM_EVENT_REF_TYPE_DVB_EVENT != cadrm_viewing_status->generic_event_ref.type) || \
                               (CADRM_ENCRYPTION_TYPE_CA != cadrm_viewing_status->encryption_type))
                            {
                                break;
                            }

                            ca_viewing_status.event_ref = cadrm_viewing_status->generic_event_ref.event_ref.dvb_ref;
                            ca_viewing_status.stream_types = cadrm_viewing_status->stream_types;

                            /* As of now, ITV Exit handler supported 1st index of ca viewing problem array.
                             * In future, we will enhance it to multiple index if requirement comes for same.
                             */
                            ca_viewing_status.viewing_problem = cadrm_viewing_status->viewing_problem_ca[0];
                            ca_event_viewing_status = &ca_viewing_status;
                        }
                        else
                        {
                            ca_event_viewing_status = (PL_CA_EVENT_VIEWING_STATUS *)payload;
                        }

                        evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
                        (evt_loc.loc).evt_ref = ca_event_viewing_status->event_ref;

                        /* Exit ITV application if Data component for currently tuned service is de
                        authorized or primary component for currently tuned service is de authorized */
                        if (ca_event_viewing_status->viewing_problem & CLIENT_GetInteractiveExitViewingProblems())
                        {
                            if ((ca_event_viewing_status->stream_types & CA_STREAM_TYPE_DSMCC_MASK) ||
                                (VIDEOGUARD_IsPreferredComponent(&evt_loc, ca_event_viewing_status->stream_types) == TRUE))
                            {
                                EPGE_DBG(("ExitITVHandler: Data component or Primary component for the service is de authorized"));
                                f_itv_exit_event = event;
                                ApplicationExitInteractive();
                            }
                        }
                    }
                }
                break;

                case EV_OFS_COMM_LINK_STATUS:
                {
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
                    /* We need to exit iTV and show the wifi device scan pop-up to user if there is no wifi access
                    point stored in NVRAM for which dynamic switching to wifi cannot happen. */
                    if ((IsClientDefinedITVExitEvent(event, payload)) &&
                        (TRUE == Wifi_IsITVExitEvent(event, payload)))
                    {
                        EPGE_DBG(("ExitITVHandler: Exiting the iTV as STB is not having wifi router details "));

                        f_itv_exit_event = event;
                        ApplicationExitInteractive();
                    }
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
                }
                break;

                default:
                {
                    if((event & EV_IR_KEY_NUMBER_MASK) == EV_IR_KEY_NUMBER)
                    {
                        f_itv_exit_event = event;
                         f_in_transition = TRUE;
                        ApplicationExitInteractive();
                    }
                    else if(IsClientDefinedITVExitEvent(event, payload))
                    {
                        f_itv_exit_event = event;
                        ApplicationExitInteractive();
                    }
                }
            }
        }
    }

    return status;
}
#endif
static void ITVServiceStatusHandler(APPMGR_SERVICE_STATUS *payload)
{
    XSTATUS     xstatus           = XSTATUS_ERROR;
    BOOLEAN     service_status_action_req   = FALSE;
    XCONNECTION cur_decoder_xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type       = STREAM_TYPE_NONE;

    EPGE_DBG(("ITVServiceStatusHandler: xConnection[%ld] ",payload->xConnection));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&cur_decoder_xconn, &stream_type);

    /* ULive00862651 - Playback of TS Streaming fails and application jumps to FSV if playback is performed when STB is rebooted without signal cable */
    if (xstatus == XSTATUS_OK)
    {
        /* Application has to be killed only if it is launched from LIVE and the signal status has come for the current xconn */
        if ((stream_type == STREAM_TYPE_LIVE) && ((XCONNECTION)payload->xConnection == cur_decoder_xconn))
        {
            service_status_action_req = TRUE;
        }
    }

    if (TRUE == service_status_action_req)
    {
        switch(payload->status)
        {
            case SS_NO_SIGNAL_LOCK:
            case SS_AWAITING_SIGNAL_LOCK:
                clearTimer_signal_lock();
                SetTimer_signal_lock();
                break;

            case SS_NO_SERVICE_SELECTED:
            case SS_AWAITING_SERVICE_INFORMATION:
            case SS_SERVICE_UNAVAILABLE:
            case SS_SERVICE_RUNNING:
                clearTimer_signal_lock();
                break;
            default:
                EPGE_ERROR_DBG((" Invalid Service Status = %d",payload->status));
                break;
        }
    }
}

/*****************************************************************************
*
* Function Name :   ApplicationComponentStatus
* Description   :
* Parameters    :
* Changes       :
* Returns       :   OK
*
*****************************************************************************/

static STATUS
    ApplicationComponentStatus(ULONG event, void *payload)
    {
    PL_COMPONENT_STATUS     *pl = NULL;

    if(payload != NULL)
    {
        pl     = (PL_COMPONENT_STATUS *)payload;

#ifdef _DEBUG
            if(pl->component == CT_VIDEO)
            {
            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got CT_VIDEO for xconn = %ld & COMPONENT_STATUS = %ld ",pl->xconnection,pl->status));
            }
#endif  /* _DEBUG */

#ifdef FEATURE_APPSTORE
        if( (pl->component == CT_DSMCC) && (pl->status == CS_RUNNING_TIMEOUT) )
        {
            SAL_ComponentStatusHandler(event, payload);
        }
        else
        {
            EPGE_DBG(("No need of passing this event to AppStore (SAL_ComponentStatusHandler) "));
        }
#endif

#ifdef FEATURE_BISS
        BISS_HandleServiceStatus(event, payload);
#endif /* FEATURE_BISS */

        /* CQ13472 WG : Do not enable or disable the video plane on receipt of
           component status events.  Otherwise this may cause problems when
           surfing to another service using a DVB URL whilst interactive is
           still showing i.e. i-frame backgrounds and quarter screen video
           windows disappearing.

        */

#ifdef FEATURE_ANALYTICS_LOGGER
        if (f_ivp_logger_comp_status_callback != NULL)
        {
            f_ivp_logger_comp_status_callback(payload);
        }
#endif

    }
    else
    {
        EPGE_ERROR_DBG(("null payload!!!!"));
    }

        return OK;

    }

/*****************************************************************************
*
* Function Name :   ApplicationVideoConfig
* Description   :
* Parameters    :
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static STATUS
    ApplicationVideoConfig(ULONG event, void *payload)
    {
        BOOLEAN b625lines;
        PL_VIDEO_PARAMETERS *pl = (PL_VIDEO_PARAMETERS *)payload;
        if (pl->video_config.line_std_allowed==TRUE)
        {
        if(pl->video_config.vert_res  > MAX_525_Y_COORDS)
        {
            b625lines=TRUE;
        }
        else
        {
            b625lines=FALSE;
        }

            if (g_bLines_625 != b625lines)
            {
                CurrentVerticalResolution= (b625lines ? (MAX_625_Y_COORDS - 4) : (MAX_525_Y_COORDS - 4));
                g_bLines_625 = b625lines;
                /* Refresh current state */
                /*ChangeState(NULL); */
            }
        }
        return(OK);
    }

/*****************************************************************************
*
* Function Name :   ApplicationServiceStatusChanged
* Description   :   handler for EV_SERVICE_STATUS
*                   Which denotes and change in signal status (lock acquired/lost)
*                   Passes it to ITV app via APPMGRHandleServiceStatusEvent()
* Parameters    :
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static STATUS
    ApplicationServiceStatusChanged(ULONG event, void *payload)
    {
        PL_SERVICE_STATUS *pl = (PL_SERVICE_STATUS *)payload;
        STATUS                  appManagerStatus;
        APPMGR_SERVICE_STATUS   appManagerPayload;

        /* Fill in the App Manager (API neutral) service status structure */
        appManagerPayload.serviceRef = pl->service_ref;
        appManagerPayload.status = pl->status;
        appManagerPayload.xConnection = 0;  /* iADK does not use X connections */
        appManagerStatus = APPMGRHandleServiceStatusEvent(EV_SERVICE_STATUS,
                                                          &appManagerPayload);

        if (appManagerStatus == STATUS_DEFER_DEFAULT)
        {
            /* TODO : Need to implement the proper handler. */
        }
        /*
          TODO:Exit ITV only if signal has been lost...Needs to be done,
          It need changes in ExitITVHandler for SERVICE_STATUS Handler case,
          After the fix return status needs to different on conditions
        */

        /* Hande signal lock status in Appstore */
#ifdef FEATURE_APPSTORE
        SAL_SignalStatusHandler(event, payload);
#endif
        return appManagerStatus;
    }


/*****************************************************************************
*
* Function Name :   StoreCurrentServiceInAppMgr
* Description   :
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS
    StoreCurrentServiceInAppMgr(void)
    {
        STATUS          status = ERROR;

        status = APPMGRSetLastEPGServiceViewed(&f_last_viewed_service);
        return (status);
    }

/*****************************************************************************
*
* Function Name :   engine_Display
* Description   :   Display function associated with the Engine state
*                   If the previous state was not error, call
*                   APPMGRStartApplication("index.htm") which will start
*                   the EPG, through auto-loading "DirecTV.fdr", etc.
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void
    engine_Display(OSDSTATE *state)
    {
        STATUS status = OK;
        APPMGR_START_DATA   start = {0};

#ifdef FEATURE_OPEN_APP_SUPPORT
        ENGAPIStatesSetApplicationType(A_EPG);
#endif

        if (f_PrevState == &ErrorMessage_state)
        {
            start.szStartURL = NULL;
            start.onExit = ApplicationExitInteractive;
#ifdef FEATURE_MULTI_PROC_SYSTEM
            start.onExitCompleted = ApplicationExitInteractiveCompleted;
#endif /*FEATURE_MULTI_PROC_SYSTEM*/
            start.area_tag = tarea;
            start.offscreen_area_tag = offscreen_tag;
            start.protect_still_plane = FALSE;
            start.video_shown = TRUE;
            start.is_overlay_app = FALSE;
            start.engine_type = APPMGR_ENGINE_TYPE_NONE;
            start.appName           = NULL;
            start.offscreen_plane_id = NULL;
            start.onscreen_plane_id = NULL;
#if ((!defined FEATURE_CMAF_2_0) || (defined DROID_DEBUG))
            status = APPMGRStartApplication (&start);
#endif
        }
        else
        {
            ConfigureServer();
            start.szStartURL = g_szInteractiveStartPage; /* jei://index.html */
#ifdef FEATURE_MULTI_PROC_SYSTEM
            start.onExitCompleted = ApplicationExitInteractiveCompleted;
#endif /*FEATURE_MULTI_PROC_SYSTEM*/
            start.onExit = ApplicationExitInteractive;
            start.area_tag = tarea;
            start.offscreen_area_tag = offscreen_tag;
            start.protect_still_plane = FALSE;
            start.video_shown = TRUE;
            start.is_overlay_app = FALSE;
            start.engine_type = APPMGR_ENGINE_TYPE_NONE;
            start.appName      = NULL;
            start.offscreen_plane_id = NULL;
            start.onscreen_plane_id = NULL;
#if ((!defined FEATURE_CMAF_2_0) || (defined DROID_DEBUG))
            status = APPMGRStartApplication (&start);
#endif
        }

        if (status == OK)
        {
            f_bShowingInteractive = TRUE;
        }
        else
        {

            EPGE_ERROR_DBG(("engine_Display : APPMGRStartApplication failed (errno=%d)\n", status));
#ifdef FEATURE_APPLICATION_SIGNING
            APPMGRSetHashfileConfiguration(FALSE);
#endif
            ChangeState(&native_state);
            ENGAPIStatesSetApplicationType(A_NONE);
        }
    }

/*****************************************************************************
*
* Function Name :   engine_Remove
* Description   :   Remove the engine screen
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void
    engine_Remove(OSDSTATE *state)
    {
        APPMGRHide(); /* calls Microchai_AppMgr_Hide() in VM, which shuts down EPG */
        f_bShowingInteractive = FALSE;

        /* Reset the palette */
        APISetAreaPalette(tarea, palette);
    }

#ifdef FEATURE_MULTI_PROC_SYSTEM
static STATUS ApplicationExitInteractiveCompleted(void)
{
    ClearOSDArea();
    ChangeState(&engine_state);
    return OK;
}
#endif /*FEATURE_MULTI_PROC_SYSTEM*/


/*****************************************************************************
*
* Function Name :   ApplicationExitInteractive
* Description   :   Called by the APPMGRApplicationFinished(TRUE)
*                   i.e. when exiting any Application (ITV App or EPG App)
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS ApplicationExitInteractive(void)
{
    EPGE_ENTRY_DBG((" [%s] ENTRY", __FUNCTION__));
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
       ENGAPIAppStateNotifySignalToCmaf(ENGAPIAppStateGetITVExitReasonCode());
#else
 #ifndef _DEBUG
#ifdef EPGENGINE_CONFIG_ENABLE_EXCEPTION_HANDLING

    USHORT errorcode = APPMGR_ERROR_NONE;
#endif
#endif
    if( ENGAPIStatesGetApplicationType() != A_EPG )
    {
    	SetEPGFonts();
        /*
            Clearing the application stack and initiating with new
            Application to launch that */
        /* stop the appmanager */

#ifdef FEATURE_APPLICATION_SIGNING
        APPMGRSetHashfileConfiguration(FALSE);
#endif
        ITVEVENT_OnApplicationExit();
        APPMGRHide();
#ifndef FEATURE_MULTI_PROC_SYSTEM
        ClearOSDArea();
        ResetSettingsOnITVExit();
        ChangeState(&engine_state);
#endif
    }
#ifndef _DEBUG
#ifdef EPGENGINE_CONFIG_ENABLE_EXCEPTION_HANDLING
    else
    {
        /* Getting the last error code from AppManager */
        APPMGRGetApplicationErrorCode(&errorcode);
        /* EPG should be brought down only for ERROR cases (unhandled exception) */
        if (errorcode == APPMGR_ERROR_MCHAI_UNHANDLED_EXCEPTION)
        {
            SYSTEM_HandleException();
        }
    }
#endif
#endif
#endif
    return(OK);
}

/*****************************************************************************
*
* Function Name :   StartInteractive
* Description   :   Try to start the iTV App and show the required URL
*                   Load the OSDSTATE TriggerPage with the supplied
*                   URL, and call ChangeState to Display that URL
* Parameters    :   trigger URL
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS
    StartInteractive(UBYTE *szURL)
    {
        STATUS status = NOT_OK;

        #ifdef FEATURE_IVG
        if(CLIENT_GetIVGEnableStatus() == TRUE)
        {
            APIInitIvg(szURL);
        }
        #endif

        /* If we are allowed to show interactive */
#ifndef FEATURE_CMAF_2_0
        if (CanShowBrowser())
#endif
        {
            if(szURL)
            {
                f_szInteractiveTriggerURL = szURL;
                ChangeState(&TriggerPage_State);
                status = OK;
            }

            f_szInteractiveTriggerURL = NULL;
        }

        return(status);
    }

/*****************************************************************************
*
* Function Name :   TriggerPage_Display
* Description   :   "Display" method. Associated with OSDSTATE TriggerPage_State
*                   Called to display f_szInteractiveTriggerURL, set by
*                   StartInteractive().
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void
    TriggerPage_Display(OSDSTATE *state)
    {
        STATUS              status;
        APPMGR_START_DATA   start = {0};

        StoreCurrentServiceInAppMgr();
        start.szStartURL = f_szInteractiveTriggerURL;
        start.onExit = ApplicationExitInteractive;
#ifdef FEATURE_MULTI_PROC_SYSTEM
        start.onExitCompleted = ApplicationExitInteractiveCompleted;
#endif /*FEATURE_MULTI_PROC_SYSTEM*/
        start.area_tag = tarea;
        start.offscreen_area_tag = offscreen_tag;
        start.protect_still_plane = FALSE;
        start.video_shown = TRUE;
        start.is_overlay_app = FALSE;
        start.engine_type = APPMGR_ENGINE_TYPE_NONE;
        start.appName = NULL;
        start.offscreen_plane_id = NULL;
        start.onscreen_plane_id = NULL;
#ifdef FEATURE_APPLICATION_SIGNING

        g_AppStartData= start;
        status =  HandleApplicationSigning(f_szInteractiveTriggerURL, ACTION_START_ITVENGINE);
        if (status == OK)
        {
            f_bShowingInteractive=TRUE;
        }
#else
        status = APPMGRStartApplication (&start);

        if (status == OK)
        {
            f_bShowingInteractive=TRUE;
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
            Evo_Jvm_notifyLoadStatus("OK");
#endif
        }
#endif
        if (status!=OK)
        {
            EPGE_ERROR_DBG(("TriggerPage_Display : APPMGRStartApplication failed (errno=%d)\n", status));
#ifdef FEATURE_APPLICATION_SIGNING
            APPMGRSetHashfileConfiguration(FALSE);
#endif
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
            Evo_Jvm_notifyLoadStatus("NOT_OK");
#endif
            ChangeState(&native_state);
        }
    }

/*****************************************************************************
*
* Function Name :   TriggerPage_Remove
* Description   :   Kill the Application when in Trigger state
*                   Called from ???
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void
    TriggerPage_Remove(OSDSTATE *state)
    {
        APPMGRHide();
        f_bShowingInteractive=FALSE;

        /* Reset the palette */
        APISetAreaPalette(tarea, palette);
    }

#ifndef DISABLE_INTERACTIVE_HANDLING

/*****************************************************************************
*
* Function Name :   URLTriggerHandler
* Description   :   Event handler for URL triggers not handled by the application
*                   (Mchai or HTML engines). If Mchai is loaded, the HTML
*                   engine will be loaded (if necessary) and the URL will be
*                   displayed, or the iTV Java Application will start
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS
    URLTriggerHandler (ULONG event, void *payload)
    {
        STATUS status = OK;
        UBYTE *szURL = NULL;
        UBYTE *tempURL = NULL;
        BOOLEAN bRetryTriggerEvent = FALSE;
        SERVICE_STATUS service_status;
        SERVICE_REF service_ref;
        BOOLEAN bClearPendingTrigger = FALSE;
        PL_OFS_START_URL_TRIGGER *pl_trigger = NULL;
#ifdef FEATURE_JVM_FOR_CMAF
        e_APP_Type appType = APP_TYPE_UNDEFINED;
#endif

        switch (event)
        {
            case EV_OFS_START_URL_TRIGGER:
            {

                pl_trigger = (PL_OFS_START_URL_TRIGGER *)payload;

                /* Store the current service for ITV apps reference during ITV execution */
                StoreCurrentServiceInAppMgr();

                if (pl_trigger && pl_trigger->payload_len)
                {
                    f_last_trigger_service = pl_trigger->service_ref;
                    bRetryTriggerEvent = FALSE;

                    SYSTEM_ResetITVUrlTiggerPendingFlag();

                    /* Free trigger URL */
                    if (szTriggerURL)
                    {
                        APIFree(szTriggerURL);
                        szTriggerURL = NULL;
                    }

#ifdef FEATURE_JVM_FOR_CMAF
                    szURL = APIMalloc(pl_trigger->payload_len);
                    if (szURL)
                    {
                        if (APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szURL,
                                                             pl_trigger->payload_len) == OK)
                        {
                            if(f_bShowingInteractive)
                            {
                                /*url trigger not consumed by appication. Kill the current interactive and launch new url trigger.*/
                                if(APP_TYPE_JAVA == f_APP_Type)
                                {
                                    MicroChai_abort(TRUE);
                                    f_app_launched = FALSE;
                                    f_stop_inprogress = FALSE;
                                    f_APP_Type = APP_TYPE_UNDEFINED;
                                }

                                DetermineAppType(szURL, &appType);

                                if(APP_TYPE_JAVA == appType)
                                {
                                    f_bShowingInteractive = TRUE;

                                    status = MicroChai_show(szURL, tarea, offscreen_tag);

                                    f_app_launched = TRUE;
                                    f_stop_inprogress = FALSE;
                                    f_APP_Type = APP_TYPE_JAVA;
                                }
                            }
                            else
                            {
                                /* To make sure that currently tuned service and app url are in sync */
                                tempURL = APIMalloc(pl_trigger->payload_len + MAX_DVB_URL_LENGTH);
                                if (tempURL)
                                {
                                    memset (tempURL, 0 , sizeof(tempURL));
                                    sprintf((UBYTE *)tempURL,"%s;dvb://%x.%x.%x",szURL,pl_trigger->service_ref.original_network_id,
                                                     pl_trigger->service_ref.transport_stream_id,pl_trigger->service_ref.service_id );
                                    APIFree(szURL);
                                                                       
                                    szURL = tempURL;
                                }
                                EPGE_DBG(("APPSTATE.c  URLTriggerHandler : APIOfsReadStartUrlTriggerPayload returnd OK ; url : %s\n",szURL));
                                SYSTEM_URLTriggerNotification(szURL);
                            }
                        }
                        
                        APIFree(szURL);
                        szURL = NULL;
                        tempURL = NULL;
                        
                    }
#else
                    /* If an interactive engine is running (HTML engine or JEPG Engine) then pass the trigger
                    straight on to it (99.9% of cases) */
                    if (f_bShowingInteractive) /* set on entry to engine_State */
                    {
                        /* In EPG-mode, all URIs are stored and Java notifications are sent */
                        if( ENGAPIStatesGetApplicationType() == A_ITV )
                        {
                            /* cache the url in case of A_ITV also */
                            szURL = APIMalloc(pl_trigger->payload_len);
                            if (szURL)
                            {
                                /* fetch the URI string... */
#ifdef MHDK_STBS
                                status = APPMGRGetiAppURL(pl_trigger->tag, szURL, pl_trigger->payload_len);
#else
                                status =  APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szURL, pl_trigger->payload_len);
#endif /* MHDK_STBS */
                                if (status == OK)
                                {
                                    if(IsURLTriggerAllowed(&pl_trigger->service_ref) == TRUE)
                                    {
                                        szTriggerURL = APIMalloc(pl_trigger->payload_len);
                                        if ((szTriggerURL) && ((ULONG)pl_trigger->tag != CLIENT_GetInvalidIntteractiveCarouselPID ()))
                                        {
                                            strcpy((char*)szTriggerURL, (char*)szURL);
                                            SYSTEM_SetITVUrlTiggerPendingFlag();
                                        }
                                    }
                                }
                                APIFree(szURL);
                                szURL = NULL;
                            }
                            APPMGRHandleTriggerEvent (event, payload);
                        }
                        else
                        {
                             /* Get the URL from the URI */
                            szURL = APIMalloc(pl_trigger->payload_len);
                            if (szURL)
                            {
                                /* fetch the URI string... */
#ifdef MHDK_STBS
                                status = APPMGRGetiAppURL(pl_trigger->tag, szURL, pl_trigger->payload_len);
#else
                                status =  APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szURL, pl_trigger->payload_len);
#endif
                                if (status == OK)
                                {
                                    if(IsURLTriggerAllowed(&pl_trigger->service_ref) == TRUE)
                                    {
#ifdef FEATURE_GIRGIT_MANAGER
                                        if ((NULL != strstr((const char*)szURL, (const char*)"cfg.bin")) ||
                                            (NULL != strstr((const char*)szURL, (const char*)"thidx.bin")) ||
                                            (NULL != strstr((const char*)szURL, (const char*)"theme_catalog.bin")))
                                        {
                                            HandleGirgitEvent(event, szURL);
                                        }
                                        else
#endif
                                        {
                                            /* load ITV application... URL = URI */
                                            szTriggerURL = APIMalloc(pl_trigger->payload_len);
                                            if ((szTriggerURL) && ((ULONG)pl_trigger->tag != CLIENT_GetInvalidIntteractiveCarouselPID ()))
                                            {
                                                strcpy((char*)szTriggerURL, (char*)szURL);
                                                sendIVGInitRequest(szTriggerURL, pl_trigger->payload_len);
#ifdef FEATURE_APPLICATION_SIGNING
                                                if(AppSignStatus)
                                                {
                                                status = HandleApplicationSigning(szTriggerURL, ACTION_TRIGER_EPG_TO_ITV);
                                                }
                                                else
                                                {
                                                    /*status = SYSTEM_URLTriggerNotification(szTriggerURL);*/
                                                    status = LaunchApplication(szTriggerURL);
                                                }
#else
                                                /*status = SYSTEM_URLTriggerNotification(szTriggerURL);*/
                                                status = LaunchApplication(szTriggerURL);
#endif /* FEATURE_APPLICATION_SIGNING */
                                            }
                                        }
                                    }
                                }
                                APIFree(szURL);
                                szURL = NULL;
                            }
                            else
                            {
                                EPGE_FATAL_DBG((" APIMalloc(pl_trigger->payload_len) Memory Allocation Failed "));
                            }
                        }
                    }
                    else
                    {
                        /* Should only do the following for START_PAGE triggers when OFS design complete */
                        /*       Ignore all other triggers which involve the browser */

                        /* Try and start the browser with the trigger URL */
                        szURL = APIMalloc(pl_trigger->payload_len);
                        if (szURL)
                        {
                            if (APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szURL,
                                pl_trigger->payload_len) == OK)
                            {
                                    if ((ULONG)pl_trigger->tag != CLIENT_GetInvalidIntteractiveCarouselPID ())
                                    {
                                        if (StartInteractive(szURL) != OK) /* TODO: This may know be wrong... (not follow ITV rules... take out? */
                                        {
                                            bRetryTriggerEvent = TRUE;
                                        }
                                    }
                            }
                            APIFree(szURL);
                            szURL = NULL;
                        }
                        else
                        {
                            EPGE_FATAL_DBG((" APIMalloc(pl_trigger->payload_len) Memory Allocation Failed "));
                        }
                    }

                    if (bRetryTriggerEvent)
                    {
                        /* Keep one (and only one) trigger URL locally until
                           we are ready to start the browser */
                        szTriggerURL = APIMalloc(pl_trigger->payload_len);
                        if (szTriggerURL)
                        {
                            if (APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szTriggerURL,
                                pl_trigger->payload_len) == OK)
                            {
                                APPMGRServiceCurrentServiceStatus(&f_last_trigger_service, &service_status, 0);

                                /* Flag that will send ourselves a marker event so that
                                   we can retry this trigger later */
                                f_bSendMarkerEvent = TRUE;
                            }
                            /* Clean up */
                            else
                            {
                                APIFree(szTriggerURL);

                                szTriggerURL = NULL;
                            }
                        }
                        else
                        {
                            EPGE_FATAL_DBG((" APIMalloc(pl_trigger->payload_len) Memory Allocation Failed "));
                        }
                    }
#endif /*FEATURE_JVM_FOR_CMAF */
                }
            }
            break;

            case EV_MARKER:
                /* Check to see whether we have a URL to retry string the Browser with */
                if (szTriggerURL && *szTriggerURL)
                {
                    /* Get the current service */
                    APPMGRServiceCurrentServiceStatus(&service_ref, &service_status, 0);

                    /* If we are on the same service as we were when the trigger
                       was first received */
                    if (APPBASE_CompareDVBServiceRef(&service_ref, &f_last_trigger_service))
                    {

                        {
                            /* Attempt to start the Browser */
                            if (StartInteractive(szTriggerURL) == OK)
                            {
                                bClearPendingTrigger = TRUE;
                            }
                            else
                            {
                                /* Retry again later */
                                f_bSendMarkerEvent = TRUE;
                            }
                        }
                    }
                    /* Must have changed to a different service since receiving
                       the original trigger */
                    else
                    {
                        bClearPendingTrigger = TRUE;
                    }

                    /* Clear the pending trigger if required */
                    if (bClearPendingTrigger)
                    {
                        APIFree(szTriggerURL);
                        szTriggerURL = NULL;
                    }
                }
                break;

            case EV_TICK_SECOND:
                /* JamesW, AppMgr integration - the browser now has a
                   handler for second tick and will return defer default
                   so that the iPG can handle it too */
                /* Browser_SecondTick(event, payload); */
                break;
            default:
                EPGE_ERROR_DBG((" Invalid Event Type"));
                break;
        }

        return(status);
    }

#endif

/*****************************************************************************
*
* Function Name :   MultiKeyHandler
* Description   :   Handler to process Front Panel Multi-key event
*                   (EV_FP_KEY_MULTI), parse payload, and re-fire
*                   custom multi-key events
*
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static STATUS
    MultiKeyHandler(ULONG event, void *payload)
    {
        PL_FP_KEY_MULTI *p_multi_payload = NULL;

        /* Parse the PL_FP_KEY_MULTI payload to find out which events were fired... */
        p_multi_payload = (PL_FP_KEY_MULTI*)payload;
        f_multikey_mask = 0;

        if (p_multi_payload != NULL)
        {
            GetMultiKeyPressed(&p_multi_payload->key[0], &f_multikey_mask, p_multi_payload->num_keys);
        }

        SYSTEM_MultiKeyHandler(f_multikey_mask);

        return OK;
    }

#ifdef FEATURE_AUTO_STANDBY

/**********************************************************************************************
*
* Function Name :   DismissAutoStandbyWarningOSDHandler
* Description   :   this Handler is usedto notify EPG to dismiss the AUTOSTANDBY
*                   warning OSD in case of any UPNP event.
* Parameters    :   Nothing.
* Changes       :
* Returns       :   Nothing
*
***********************************************************************************************/
static void
    DismissAutoStandbyWarningOSDHandler()
    {
        /* Need to send the REMOVE_WARNING notification to EPG, if auto standby
           state is AUTO_STANDBY_WARNING_STATE */
        ENGAPIAutoStandbyActionOnKeyPressed();
    }

#endif /*FEATURE_AUTO_STANDBY*/

/*****************************************************************************
*
* Function Name :   GetMultiKeyPressed
* Description   :   Process Front Panel MultiKey event
*                   (EV_FP_KEY_MULTI), parse payload, and fill key combination in
*                   *p_multikey_mask
* Parameters    :   IN ULONG *p_keyCodes - Multiple key's Scan code,
*                   USHORT key_count - Key count
*                   OUT ULONG *p_multikey_mask - Combination of all keys
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static void
    GetMultiKeyPressed(ULONG *p_keyCodes, ULONG *p_multikey_mask, USHORT key_count)
    {
        UBYTE counter = 0;

        for (; counter < key_count; counter++)
        {
            switch (p_keyCodes[counter])
            {
            case EV_FP_KEY_STANDBY:
                *p_multikey_mask = (*p_multikey_mask | FP_POWER);
                break;
            case EV_FP_KEY_GUIDE:
                *p_multikey_mask = (*p_multikey_mask | FP_GUIDE);
                break;
            case EV_FP_KEY_MENU:
                *p_multikey_mask = (*p_multikey_mask | FP_MENU);
                break;
            case EV_FP_KEY_UP:
                *p_multikey_mask = (*p_multikey_mask | FP_UP);
                break;
            case EV_FP_KEY_DOWN:
                *p_multikey_mask = (*p_multikey_mask | FP_DOWN);
                break;
            case EV_FP_KEY_LEFT:
                *p_multikey_mask = (*p_multikey_mask | FP_LEFT);
                break;
            case EV_FP_KEY_RIGHT:
                *p_multikey_mask = (*p_multikey_mask | FP_RIGHT);
                break;
            case EV_FP_KEY_SELECT:
                *p_multikey_mask = (*p_multikey_mask | FP_SELECT);
                break;
            case EV_FP_KEY_INFO_INTERACTIVE:
                *p_multikey_mask = (*p_multikey_mask | FP_ACTIVE);
                break;
            case EV_FP_KEY_INFO:
                *p_multikey_mask = (*p_multikey_mask | FP_INFO);
                break;
            case EV_FP_KEY_CHANNEL_UP:
                *p_multikey_mask = (*p_multikey_mask | FP_CHAN_UP);
                break;
            case EV_FP_KEY_CHANNEL_DN:
                *p_multikey_mask = (*p_multikey_mask | FP_CHAN_DN);
                break;
            case EV_FP_KEY_MOSAIC:
                *p_multikey_mask = (*p_multikey_mask | FP_MOSAIC);
                break;
            case EV_FP_KEY_CANCEL:
                *p_multikey_mask = (*p_multikey_mask | FP_GO_BACK);
                break;
            case EV_FP_KEY_RECORD:
                *p_multikey_mask = (*p_multikey_mask | FP_RECORD);
                break;
            case EV_FP_KEY_STOP:
                *p_multikey_mask = (*p_multikey_mask | FP_STOP);
                break;
            case EV_FP_KEY_VOLUME_UP:
                *p_multikey_mask = (*p_multikey_mask | FP_VOL_UP);
                break;
            case EV_FP_KEY_VOLUME_DN:
                *p_multikey_mask = (*p_multikey_mask | FP_VOL_DN);
                break;
            case EV_FP_KEY_TV:
                *p_multikey_mask = (*p_multikey_mask | FP_TV);
                break;
            default:
                EPGE_DBG(("WARNING : MultiKeyHandler : Invalid or unrecognized multi-key-press event member (key=%u). IGNORED!!!\n", p_keyCodes[counter]));
                break;
            }
        }
    }

/*******************************************************************************
 *
 *  Function Name : RegisterFontsWithCore
 *  Description   : Register client fonts with Core and  client fonts
 *                  with interactive engine App Manager.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS
    RegisterFontsWithCoreAndAppMgr(void)
    {
        STATUS status = ERROR;
        CLIENT_FONT_EX client_font = {0};
        CLIENT_FONT_EX *cc_fonts = NULL;
        FONT *subtitle_font = NULL;
        USHORT font_list_size = 0;
        USHORT font_count = 0;
        USHORT num_fonts = 0;

        font_list_size = CLIENT_NumClientFonts();

        for (font_count=0; font_count < font_list_size; font_count++)
        {
            status = CLIENT_GetClientFont(font_count,(CLIENT_FONT_EX*) &client_font);

            if (status == OK)
            {
                status = RegisterFontWithAppMgr(&client_font);
            }
        }   /* For loop */
#ifdef ITV_EXCLUSIVE_FONT
		font_list_size = CLIENT_NumITVClientFonts();
        EPGE_DBG(("RegisterFontsWithCoreAndAppMgr : CLIENT_NumITVClientFonts: font_list_size[%d]",
                   font_list_size));
        for (font_count=0; font_count < font_list_size; font_count++)
        {
            status = CLIENT_GetITVClientFont(font_count,(CLIENT_FONT_EX*) &client_font);
        	EPGE_DBG(("RegisterFontsWithCoreAndAppMgr : CLIENT_GetITVClientFont:  status[%d]",
                   status));
            if (status == OK)
            {
                status = RegisterFontWithAppMgr(&client_font);
            }
        }   /* For loop */
#endif /* ITV_EXCLUSIVE_FONT */

#if (defined(WIN32) || defined(MHDK_STBS))
        ProcessExternalFonts();
#endif

        /*Register the Client specific Core font for subtitle */
        subtitle_font = CLIENT_ClientSubtitleFont();

        if(subtitle_font != NULL)
        {
            APISetSubtitleFont(subtitle_font);
        }
        else
        {
            /* Register the multiple subtitle fonts for text based subtitles with Core */
            APIRegisterSubtitleFonts(CLIENT_GetSubtitleFontList(), CLIENT_GetSubtitleFontCount());
            /* Register the multiple replacement triplets for different language with Core */
            APIRegisterTeletextTriplets(CLIENT_GetTeletextTripletList(), CLIENT_GetTeletextTripletsCount());
        }

        /* Register the closed caption fonts */
        status = CLIENT_GetClosedCaptionFonts(&cc_fonts, &num_fonts);
        EPGE_DBG(("RegisterFontsWithCoreAndAppMgr: CLIENT_GetClosedCaptionFonts: status[%d] num_fonts[%d]",
                   status, num_fonts));
        if (status == OK)
        {
            for (font_count = 0; font_count < num_fonts; font_count++)
            {
                status = RegisterFontWithAppMgr(&cc_fonts[font_count]);
            }

            /* ULive01713769 : API exposed for setting the CLIENT_FONT_EX structure to Core */
            status = APICCaptionSetFonts(&cc_fonts[0], &cc_fonts[1],
                   &cc_fonts[2], &cc_fonts[3], &cc_fonts[4],
                   &cc_fonts[5], &cc_fonts[6], &cc_fonts[7]);
            EPGE_DBG(("RegisterFontsWithCoreAndAppMgr: APICCaptionSetFonts: status[%d] num_fonts[%d]",
                       status, num_fonts));
        }

        return status;
    }

/*****************************************************************************
*
* Function Name :   ITVStartHandler
* Description   :   Handler for the events that start the ITV.
*
* Parameters    :   event
*                   payload
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
static STATUS
    ITVStartHandler(ULONG event, void *payload)
    {
        STATUS status = OK;
        ITVURL_PAYLOAD *url_payload = NULL;
        UBYTE* app_url = NULL;
        APPMGR_ENGINE_TYPE engine_type = APPMGR_ENGINE_TYPE_NONE;
        BOOLEAN is_launch_allowed = TRUE;
        BOOLEAN is_equal = FALSE;
        APPMGR_SHOW_DATA appmgr_show_data;
        url_payload = (ITVURL_PAYLOAD*)payload;

        f_itv_exit_event = EV_NONE; /* Set the exit event to EV_NONE */
        f_itv_exit_status_code = 0;  /* Set the exit status code to 0 */

        if((url_payload != NULL) && (url_payload->url_length != 0))
        {
            /* ITV is laucnhed with a valid URL. */
            app_url = url_payload->url;
        }
        else
        {
            /* ITV is laucnhed with a Dummy URL. ITV should be launched with a URL cached in Engine from a URL Trigger.*/
            app_url = szTriggerURL;
        }

        status = APIStrCmp(app_url, szTriggerURL, &is_equal);

        /* ULive00998073. Querying EPG for non-triggered URLs is causing osd freeze */
        if (OK == status && TRUE == is_equal)
        {
            is_launch_allowed = SYSTEM_IsITVLaunchAllowed(app_url);
        }

        engine_type = url_payload->engine_type;


        EPGE_DBG(("AppEngine: ITVStartHandler() is called with URL [%s] and Triggered URL is [%s]",url_payload->url, szTriggerURL));

        if (TRUE == is_launch_allowed)
        {
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
             SWITCHBACK_HandleSystemEvent();
#endif
            /* TODO: we should use an iADK function here */
            status = APPMGRClearApplicationStack();
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ERROR: StartItv_Handler : can't clear Application Stack. ITV launch aborted \n"));
            }
            else
            {
                EPGE_DBG(("EPG approved ITV launch, Launching ITV with url [%s].\n",app_url));
                f_hasTransitionOccured = TRUE;

                StoreCurrentServiceInAppMgr();

#ifdef FEATURE_OVERLAY_APP
                if (OVERLAYAPP_IsOverlayAppURL(app_url) == TRUE)
                {
                    APPMGR_CB_OVERLAY_PROPERTIES overlay_properties = {0};
                    overlay_properties.url = app_url;
                    overlay_properties.valid_overlay_properties = FALSE;
                    overlay_properties.overlay_properties.engine_type = engine_type;
                    OVERLAYAPP_LaunchOverlayApplication(&overlay_properties);
                }
                else
#endif /* FEATURE_OVERLAY_APP */
                {
                    appmgr_show_data.url        = app_url;
                    appmgr_show_data.engineType     = engine_type;
                    appmgr_show_data.appType    = APPMGR_CONTENT_TYPE_UNKNOWN;
                    appmgr_show_data.appName    = NULL;
                    status = APPMGRShowApplication(appmgr_show_data);
#ifdef FEATURE_EMS_TEST_FRAME_WORK
                    if (IsEMSRequestedTuneToChannel() && status == OK)
                    {
                        EMS_SRV_MSG             msg={0};
                        EPGE_DBG(("Sending interactive show application message to EMS"));
                        msg.msg_class = E_EMS_SRV_CLASS_TUNE_TO_CHANNEL;
                        msg.type = E_EMS_SRV_MSG_CLASS_TYPE_INTERACTIVE_APPLICATION_STARTED;
                        EMS_SRV_SendMessage(&msg);
                    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
                }

                if (status != OK)
                {
                    EPGE_ERROR_DBG(("ERROR: StartItv_Handler : problem with URL in APPMGRShowApplication().\n"));
                }
            }
            /* URL is required if JEPG retires to launch iApp after iApp exit by
             * info key, banner key etc. This URL will be freed when the new URL
             * notification is received from core.
             */
        }
        else
        {
            EPGE_DBG(("ITVStartHandler: Launch of url [%s] is defered by EPG ", app_url));
        }
        return OK;
    }


/* For SD->HD->SD Transitions */
static void
    ReconfigureOSD(USHORT width, USHORT height)
    {
#ifdef FEATURE_MULTIPLE_SURFACE_PLANES
    if( ENGAPIStatesGetApplicationType() == A_ITV )
      {
#endif /* FEATURE_MULTIPLE_SURFACE_PLANES */
        STATUS status;
        USHORT tempWidth, tempHeight;

        tempWidth  = def_area.width;
        tempHeight = def_area.height;

        def_area.width  = width;
        def_area.height = height;

        if (!tarea)
        {
            status = APIRequestOSDArea(&def_area, &tarea);
            if (status != OK)
            {
                /* Try again with previous resolution */
                def_area.width  = tempWidth;
                def_area.height = tempHeight;
                status = APIRequestOSDArea(&def_area, &tarea);
            }

            if (status==OK)
            {
#ifdef FEATURE_MULTIPLE_SURFACE_CANVAS
                if( ENGAPIStatesGetApplicationType() == A_ITV )
                {
#endif /* FEATURE_MULTIPLE_SURFACE_CANVAS */
                status = APIRequestOffscreenArea(&def_area, &offscreen_tag);
#ifdef FEATURE_MULTIPLE_SURFACE_CANVAS
                }
#endif /* FEATURE_MULTIPLE_SURFACE_CANVAS */
            }
        }

        engine_state.area_tag = tarea;
        ErrorMessage_state.area_tag = tarea;
        native_state.area_tag = tarea;

#ifdef FEATURE_MULTIPLE_SURFACE_PLANES
      }
#endif /* FEATURE_MULTIPLE_SURFACE_PLANES */
    }

/*******************************************************************************
 *
 *  Function Name : IsClientDefinedITVExitEvent
 *  Description   : Check the event is need to quit the ITV.
 *
 *  Parameters    : IN ULONG event - Current event, void *payload - Multi Keys array
 *  Changes       :
 *  Returns       : STATUS: TRUE if ITV needs to Quit, FALSE otherwise.
 *
 ******************************************************************************/
static BOOLEAN IsClientDefinedITVExitEvent(ULONG event, void *payload)
{
    BOOLEAN is_itv_exit_event       = FALSE;
    USHORT  event_index             = 0;
    ULONG   *client_itv_exit_events = NULL;
    USHORT  max_events_count        = 0;
    STATUS  status                  = ERROR;

    status = CLIENT_GetInteractiveExitKey(&client_itv_exit_events,&max_events_count);

    if ((status == OK) && (client_itv_exit_events != NULL))
    {
        for (; event_index < max_events_count; event_index++)
        {
            if (event == *client_itv_exit_events)
            {
                if (event == EV_FP_KEY_MULTI)
                {
                    is_itv_exit_event = IsClientDefinedITVExitMultiKey(payload);
                }
                else
                {
                    is_itv_exit_event = TRUE;
                }
                break;
            }
            client_itv_exit_events++;
        }
    }
    return is_itv_exit_event;
}

/*******************************************************************************
 *
 *  Function Name : IsClientDefinedITVExitMultiKey
 *  Description   : Check the Multi key is need to quit the ITV.
 *
 *  Parameters    : void *payload - Multi Keys count and key scan codes
 *  Changes       :
 *  Returns       : STATUS: TRUE if ITV needs to Quit, FALSE otherwise.
 *
 ******************************************************************************/
static BOOLEAN IsClientDefinedITVExitMultiKey(void *payload)
{
    PL_FP_KEY_MULTI *p_multi_payload        = (PL_FP_KEY_MULTI*)payload;
    ULONG       *client_itv_exit_multikey   = NULL;
    ULONG       core_multikey_mask          = 0;
    STATUS      status                      = ERROR;
    USHORT      multikey_list_count         = 0;
    USHORT      multikey_list_index         = 0;
    BOOLEAN     is_itv_exit_multikey        = FALSE;

    /* Get the Multi key list and number of Multi key count */
    status = CLIENT_GetITVExitMultikey(&client_itv_exit_multikey, &multikey_list_count);

    if ((status == OK) && (p_multi_payload != NULL))
    {
        /* Combine the key scan codes in core_multikey_mask variable */
        GetMultiKeyPressed(&p_multi_payload->key[0], &core_multikey_mask, p_multi_payload->num_keys);

        /* Check Client requested Multi key exit combination matches with core multikey*/
        for (; multikey_list_index < multikey_list_count; multikey_list_index++)
        {
            if (core_multikey_mask == client_itv_exit_multikey[multikey_list_index])
            {
                f_multikey_mask = core_multikey_mask;
                is_itv_exit_multikey = TRUE;
                break;
            }
        }
    }
    return is_itv_exit_multikey;
}

STATUS ENGAPI_KeyBufferHandler(ULONG event, void *payload)
{
    USHORT buffer_index     = 0;
    USHORT buffer_size  = 0;

    EPGE_ENTRY_DBG((" ENGAPI_KeyBufferHandler "));

    if(f_in_transition == TRUE)
    {
        buffer_size = CLIENT_GetITVTransitoinKeyBufferSize();
        if (f_key_buffer == NULL)
        {
            f_key_buffer = (ULONG*)APIMalloc(buffer_size*sizeof(ULONG));
        }

        if (f_key_buffer)
        {

            buffer_index = (f_buffered_key_count % buffer_size);
            *(f_key_buffer + buffer_index) = event;
            f_buffered_key_count++;
        }

    }
    EPGE_EXIT_DBG((" ENGAPI_KeyBufferHandler"));
    return OK;
}
#ifdef FEATURE_SECURE_NVRAM_CLEAR
void ENGAPIAppStateSetAlarmforNVMClear(void)
{
    UBYTE delay_in_seconds = CLIENT_GetSecureNVRAMClearKeyWaitTime();
    TIMERUTIL_StartTimer(&f_secure_nvm_clear_timer_id, delay_in_seconds * NUMBER_OF_MILLISECONDS_PER_SEC, (TIMER_CALLBACK)SecureNVMDelayedBootUpHandler, NULL);
}
void ENGAPIAppStateCancelAlarmforNVMClear(void)
{
    TIMERUTIL_StopTimer(f_secure_nvm_clear_timer_id);
}
#endif /* FEATURE_SECURE_NVRAM_CLEAR */
/*******************************************************************************
 *
 *  Function Name : APPSTATE_GetITVKeyBufferSize
 *  Description   : Get the Buffer Size of Keys buffered during ITV transition.
 *
 *  Parameters    : OUT USHORT* size - the number of keys buffered as defined in client.h
 *  Changes       :
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/
STATUS APPSTATE_GetITVKeyBufferSize(USHORT* size)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG((" APPSTATE_GetITVKeyBufferSize "));
    if (size != NULL)
    {
        *size = (USHORT)CLIENT_GetITVTransitoinKeyBufferSize();
        status = OK;
    }
    EPGE_EXIT_DBG((" APPSTATE_GetITVKeyBufferSize "));
    return status;
}

/* Modifies the key buffer, f_key_buffer such as to be presented to EPG */
static STATUS GetKeyList(ULONG** key_list, USHORT* size)
{
    STATUS status           = ERROR;
    USHORT buffer_size      = 0;
    ULONG* temp_key_list    = NULL;
    SHORT count             = 0;

    USHORT buffer_index         = 0;

    buffer_size = CLIENT_GetITVTransitoinKeyBufferSize();
    *size       = ((f_buffered_key_count < buffer_size) ? f_buffered_key_count : buffer_size);

    if (*size > 0)
    {
        temp_key_list   = (ULONG*)APIMalloc((*size)*sizeof(ULONG));
        if(temp_key_list == NULL)
        {
          EPGE_FATAL_DBG((" Memory Allocation Failed"));
        }
        else
        {
        count       = (f_buffered_key_count % buffer_size) - 1;

        if(count < 0)
        {
            count =  buffer_size - 1;
        }
        while (buffer_index < *size)
        {
            *(temp_key_list+buffer_index) = f_key_buffer[count];
            buffer_index++;

            if (count == 0)
            {
                count = buffer_size - 1;
            }
            else
            {
                count--;
            }
        }

        for(buffer_index=0; buffer_index<buffer_size; buffer_index++)
        {
            f_key_buffer[buffer_index] = (buffer_index < *size) ? temp_key_list[buffer_index] : 0;
        }

        *key_list   = f_key_buffer;
        status      = OK;

        APIFree(temp_key_list);
    }
        }
    return status;

}


/*************************************************************************/
/* Function:      APPSTATE_GetBufferedKeyList                            */
/*                                                                       */
/* Description:   Get the ITV exit key buffer                            */
/*                                                                       */
/* Returns:       status OK or ERROR                                     */
/*                                                                       */
/* Parameters:                                                           */
/*              OUT key_buffer: The keys buffered during transition      */
/*              OUT size: Number of Keys buffered                        */
/*************************************************************************/

STATUS APPSTATE_GetBufferedKeyList(ULONG** key_list, USHORT* size)
{
    STATUS status       = ERROR;
    EPGE_ENTRY_DBG(("APPSTATE_GetBufferedKeyList"));
    if ((f_in_transition == TRUE) && (f_key_buffer != NULL) &&
        (key_list != NULL)        && (size != NULL))
    {
        status = GetKeyList(key_list, size);
    }
    EPGE_EXIT_DBG(("APPSTATE_GetBufferedKeyList"));
    return status;
}

/*************************************************************************/
/* Function:      APPSTATE_ClearITVExitKeyBuffer                         */
/*                                                                       */
/* Description:   Clear the ITV exit Key Buffer                          */
/*                                                                       */
/* Returns:       NONE                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              NONE                                                     */
/*************************************************************************/
void APPSTATE_ClearITVExitKeyBuffer(void)
{
    f_in_transition         = FALSE;
    f_buffered_key_count    = 0;
    EPGE_ENTRY_DBG((" APPSTATE_ClearITVExitKeyBuffer"));

    APIFree(f_key_buffer);
    f_key_buffer = NULL;
    EPGE_EXIT_DBG((" APPSTATE_ClearITVExitKeyBuffer"));
}
#ifdef FEATURE_APPLICATION_SIGNING

/*****************************************************************************
*
* Function Name : HashfileStatusHandler
* Description   : Handler for EV_IENG_HASHFILE_STATUS events
*
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : STATUS_DEFER_DEFAULT
*
*****************************************************************************/

static STATUS HashfileStatusHandler(ULONG event, void *payload)
{

    STATUS status = OK;
    APPMGR_SHOW_DATA appmgr_show_data;

    PL_HASHFILE_STATUS_NOTIFICATION *pl = (PL_HASHFILE_STATUS_NOTIFICATION *) payload;

    if (pl)
    {
        if(pl->hashfile_status == HASHFILE_VALID)
        {
            APPSIGN_ACTION appSignAction = ACTION_DO_NOTHING;
            APPMGRGetApplicationSigningAction(&appSignAction);
            APPMGRSetApplicationSigningAction(ACTION_DO_NOTHING);
            switch(appSignAction)
            {

                 case ACTION_START_ITVENGINE:
                    {
                        status = APPMGRStartApplication (&g_AppStartData);
                        if(status != OK)
                        {
                            APPENGINE_DebugMessage("TriggerPage_Display : APPMGRStartApplication failed (errno=%d)\n", status);
                            APPENGINE_DebugMessage("TriggerPage_Display : ChangeState()\n", status);
                            APPMGRSetHashfileConfiguration(FALSE);
                            ChangeState(&native_state);
                        }
                    }
                      break;
                 case ACTION_SHOW_APPLICATION:
                 appmgr_show_data.url           = pl->szURL;
             appmgr_show_data.engineType    = APPMGR_ENGINE_TYPE_LEGACY;
             appmgr_show_data.appType   = APPMGR_CONTENT_TYPE_UNKNOWN;
             appmgr_show_data.appName   = NULL;
                      APPMGRShowApplication (appmgr_show_data);
                      break;
                 case ACTION_TRIGER_EPG_TO_ITV:
                     /*SYSTEM_URLTriggerNotification(pl->szURL);*/
                     LaunchApplication(pl->szURL);
                     break;
                 default:
                     break;
            }
         }
        else if((pl->hashfile_status == HASHFILE_INVALID) || (pl->hashfile_status == HASHFILE_NOT_ACQUIRED))
        {
            if( ENGAPIStatesGetApplicationType() == A_ITV )
            {
                APPMGRApplicationFinished(FALSE);
            }
            else
            {
                int err_code = 1 ;
                APPMGRSetHashfileConfiguration(FALSE);
                APPMGRInvokeOperation(APPMGR_CB_HASHFILE_INVALID, &err_code);

            }

        }
    }

    return status;
}



/*****************************************************************************
*
* Function Name : HandleApplicationSigning
* Description   : Handler for EV_IENG_HASHFILE_STATUS events
*
*
* Parameters    : UBYTE *
*                 APPSIGN_ACTION
* Changes       :
* Returns       : STATUS_DEFER_DEFAULT
*
*****************************************************************************/
static STATUS HandleApplicationSigning(UBYTE *szURL, APPSIGN_ACTION appSignAct)
{
    STATUS rc = OK;

        APPMGRSetHashfileConfiguration(TRUE);
        APPMGRSetApplicationSigningAction(appSignAct);
        rc = APIInitAppVerification(szURL);

    return rc;
 }
#if defined(WIN32)
/*****************************************************************************
*
* Function Name : APPSTATE_SetAppsignStatus
* Description   : set the static variable HashFileRequired for checking
*                 FEATURE_APPLICATION_SIGNING is required or not.This function
*                 used only for simulator.
*
*
* Parameters    : BOOLEAN
*
* Changes       :
* Returns       : STATUS
*
*****************************************************************************/
void APPSTATE_SetAppsignStatus(BOOLEAN appsign_variable)
{
    AppSignStatus = appsign_variable;
}
#endif /*WIN32*/
#endif /*FEATURE_APPLICATION_SIGNING*/
/*****************************************************************************
*
* Function Name : sendIVGInitRequest
* Description   : Identify that triger has come for interactive & send a iCo file request
*
*
* Parameters    : UBYTE *
*                 int
* Changes       :
* Returns       : void
*
*****************************************************************************/

 static void sendIVGInitRequest(UBYTE *urlstring, USHORT len)
 {


    BOOLEAN iTVURL = FALSE;
    APPMGRDetermineInteractiveAppURL(urlstring, len, &iTVURL );

    #ifdef FEATURE_IVG
    if(iTVURL == TRUE && (CLIENT_GetIVGEnableStatus() == TRUE))
    {
        APIInitIvg(urlstring);
    }
    #endif
 }

static STATUS LaunchApplication(UBYTE* url)
{
    STATUS status = ERROR;

#ifdef FEATURE_OVERLAY_APP
    if (OVERLAYAPP_IsOverlayAppURL (url) == TRUE)
    {
        APPMGR_CB_OVERLAY_PROPERTIES overlay_properties = {0};
        overlay_properties.url = url;
        overlay_properties.valid_overlay_properties = FALSE;
        status = OVERLAYAPP_LaunchOverlayApplication(&overlay_properties);
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
        status = XTVDEVICEVALIDATION_HandleWhiteListTrigger(url);
        if (status != STATUS_CONTINUE)
        {
            EPGE_DBG((" LaunchApplication : processed in Pluggable device "));
        }
        else
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING  */
        {
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
            if (TPSVCACQ_IsAcqInProgress())
            {
                status = ENGAPITPSvcAcqHandleSvcListDldTrigger(url);
            }
            else
#endif /* FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION */
            {
                status = SYSTEM_URLTriggerNotification(url);
            }
        }
    }
    return status;
}

static void displayBootupSplashScreen(void)
{
    STATUS status = ERROR;
    OPERATING_MODES stand_by;
    BOOLEAN enable = TRUE;
#ifdef FEATURE_HDSUPPORT
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT video_output_port = {0};
#endif

   if(bootup_screen_size > 0)
     {
        EPGE_DBG(("Boot Up Screen is available"));

        if(APIGetStartupOperatingMode(&stand_by) == OK)
        {
            if (stand_by == NORMAL_MODE)
            {
                EPGE_DBG(("STB is NORMAL MODE .. trying to display"));
#ifdef FEATURE_HDSUPPORT
                /* ULive01462083: Enable the port if it is active port*/
                if (EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT)
                {
                    status = STORAGE_GetActiveVideoOutputPorts(&video_output_port);
                    enable = (video_output_port.port_mask & HDMI_PORT_BITMASK) ? TRUE : FALSE;
                }
#endif /* FEATURE_HDSUPPORT */

                /* HDMI Hotpulg event detected after engine init... so  Enabling HDMI_AV_PORT to display the bootup screen on HDMI */
                APIEnableAVOutputPort(HDMI_AV_PORT, enable);

                /* Disabling videoplane.... as we are going to display bootup screen in stillplane */
                status  = ENGAPISystemEnableVideoPlane(FALSE);
                EPGE_DBG(("APIEnableVideoPlane status = %d",status));

                status |= APIEnableStillPlane(TRUE);
                EPGE_DBG(("APIEnableStillPlane status = %d",status));

                if(OK == status)
                {
#ifdef FEATURE_NGBH_SUPPORT
                    status = ENGAPIEPGADSDisplaySplashScreen();
                    if(status != OK)
#endif
                    {
                        status = APIDrawDataToStillPlane((UBYTE*)bootup_screen, bootup_screen_size, 0, 0, 0);
                        EPGE_DBG(("APIDrawDataToStillPlane status = %d",status));
                    }
                }
            }
            else
            {
                EPGE_DBG(("STB is not in NORMAL MODE .. not displaying the bootup screen"));
            }
        }
        else
        {
            EPGE_DBG(("APIGetStartupOperatingMode return status is not OK"));
        }
     }
     else
     {
         EPGE_DBG(("Boot Up Screen is NOT available"));
     }
}
#ifdef FEATURE_OVERLAY_APP
STATUS APPSTATE_NotifyMessageHandler(_in_ ULONG event,
                                _in_ void *payload)
{
    STATUS                      status  = OK;

    EPGE_DBG(("APPSTATE_NotifyMessageHandler: Parameter: event = [0x%x]", event));

    APPMGRNotifyApplicationMessage(payload);

    return status;
}
#endif /*FEATURE_OVERLAY_APP*/

#ifdef MHDK_STBS
/* Prepare PL_OFS_START_URL_TRIGGER payload and do a self post for iApp launch
from MHDK STBS UI */

void AppEvent_OfsStartPageTrigger(char *szURL)
{
    PL_OFS_START_URL_TRIGGER payload;

    LOCATOR decoder_service_loc = {0};

    /* To retrieve the service Locator for the current showing */
    STREAMSTATE_GetCurrentDecoderServiceLocator(&decoder_service_loc);


    /*Free g_itv_start_url if it holds a start URL*/
    if(NULL != g_itv_start_url )
    {
        APIFree((void *)g_itv_start_url );
        g_itv_start_url = NULL;
    }

    g_itv_start_url = (UBYTE *)APIMalloc(strlen(szURL)+1);

    if(NULL != g_itv_start_url )
    {
         strcpy(g_itv_start_url, szURL);

         payload.tag = (TAG)0xFFFFFFFF;/*Dummy Tag*/
         payload.payload_len = strlen(szURL)+1;

         payload.service_ref.service_id = decoder_service_loc.loc.srv_ref.service_id  ;
         payload.service_ref.transport_stream_id =   decoder_service_loc.loc.srv_ref.transport_stream_id;
         payload.service_ref.original_network_id =  decoder_service_loc.loc.srv_ref.original_network_id ;

         APISendSelfEvent(EV_OFS_START_URL_TRIGGER, &payload, sizeof(PL_OFS_START_URL_TRIGGER));

        }

}

#endif /* MHDK_STBS */

/* Handler for all miscellaneous events */
static STATUS MiscEventHandler(ULONG event, void *payload)
{
    EPGE_DBG(("Event 0x%08X captured by MiscEventHandler", event));

    switch (event)
    {
    case EV_ALARM_CALL:
        APPBASE_AlarmCallHandler(event, payload);
        break;

    case EV_TICK_SECOND:
        TIMEUTIL_SecondHandler(event, payload);
        break;

#ifdef DROID_DEBUG
    case EV_DROID_TEST_RESULT:
        DROID_Event_Handler(event, payload);
        break;
#endif

    case EV_TICK_MINUTE:
#ifdef FEATURE_VFD_FRONTPANEL
        VFDFrontPanel_Handler(event, payload);
#endif /* FEATURE_VFD_FRONTPANEL */
        LEDFrontPanel_Handler(event, payload);
        LedDisplayController_Handler(event, payload);
        break;


#ifdef FEATURE_THERMAL_SHUTDOWN
    case EV_TEMPERATURE_WARNING:
        SYSTEM_TemperatureHandler(event, payload);
        break;
#endif

#ifdef FEATURE_CALLER_ID_SUPPORT
    case EV_CALLER_ID_DETAILS:
        SYSTEM_CallerIDHandler(event, payload);
        break;

    case EV_MODEM_LINE_STATUS_CHANGE:
        SYSTEM_MoedmStatusChangeHandler(event, payload);
        break;
#endif

    case EV_USER_CONFIRM_IMMEDIATE_DWLD:
        SYSTEM_SoftwareDownloadHandler(event, payload);
        break;

    case EV_USER_CONFIRM_DOWNLOAD:
    case EV_FORCED_SOFTWARE_DOWNLOAD:
        SWDOWNLOAD_EventHandler(event,payload);
        break;

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
    case EV_TTXT_MAGAZINE_STOPPED:
        SYSTEM_TeletextStatusHandler(event, payload);
        break;
#endif

#ifdef FEATURE_GPRS_PROXIMITY
    case EV_GPRS_SCAN_FINISHED:
    case EV_GPRS_STATUS:
        GPRS_EventHandler(event,payload);
        break;
#endif

#ifdef FEATURE_RF_RCU_SUPPORT
    case EV_RF_DEVICE_INITIATE_PAIRING:
    case EV_RF_DEVICE_PAIRING_KEY_INFO:
    case EV_RF_DEVICE_PAIRING_STATUS:
    case EV_RF_DEVICE_UNPAIRING_STATUS:
    case EV_RF_DEVICE_BATTERY_STATUS:
    case EV_RF_DEVICE_RESET_STATUS:
        RF4CE_EventHandler(event,payload);
        break;
#endif /* FEATURE_RF_RCU_SUPPORT  */

    case EV_LNB_OVERCURRENT_STATUS:
        TRANSPORTSTREAM_Handler(event,payload);
        break;
#if (defined ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT && defined FEATURE_DISK_SPINDOWN)
    case EV_MGW_SW_DLD_CHECK_HDD_POWER_STATE:
    case EV_MGW_SW_DLD_RESET_HDD_POWER_USAGE:
        PMMMGW_EventHandler(event, payload);
        break;
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    case EV_MGW_GATEWAY_STATUS_EVENT:
        MGWCLIENT_EventHandler(AP_EV_MISC_GATEWAY_STATUS_EVENT, payload);
        break;
#endif

#ifdef FEATURE_TFTP_SERVER_SUPPORT_ENABLE
    case EV_TFTP_SERVICE_START:
        APITriggerTftpService();
        break;
#endif
    default:
        EPGE_DBG(("Event 0x%08X not serviced by MiscEventHandler", event));
        break;
    }

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
     * the events belonging to this mask would have been serviced here. */
    return OK;
}

#if (defined FEATURE_AMS) && !(defined DISABLE_COMPONENT_STATUS_TO_AMS)
static STATUS UpdateAMSComponentStatus(void *payload)
{
    static XBOOL g_ams_log_on_bootup    = XTRUE;
    PL_COMPONENT_STATUS     *pl         = (PL_COMPONENT_STATUS *)payload;
    ULONG time_interval = 0;
    if(XTRUE == g_ams_log_on_bootup)
    {
        /* Avoiding multiple logging the language information into AMS Engine.
          Note : Later this part of code will be removed once the cache mechanism
                 for pushing the data into AMS Engine is implemented. */
        g_ams_log_on_bootup = XFALSE;
        STORAGE_LogAMSBootupSystemLanguage();
        /*Current tuner setting needs to be logged only on signal lock during bootup*/
        STORAGE_LogAMSBootupNumberOfTunerSettings();
        /*Current LNB Type setting needs to be logged only on signal lock during bootup*/
        POST_AMS_LNB_TYPE_DATA(TRUE, FALSE, 0, 0, 0, 0, 0, 0);
        /*Logging current parental rating setting during bootup*/
        STORAGE_LogAMSBootupParentalRating();
        /*Logging active SATCR user band info during bootup*/
        STORAGE_LogAMSBootupSatCRUserBandInfo();
        /*Logging Satellite configuration info during bootup*/
        STORAGE_LogAMSBootupLNBSatelliteConfig();
        /*Logging Network preference info during bootup*/
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
        STORAGE_LogAMSBootupNetworkPreference();
#endif
        SYSTEM_LogAMSBootupHDMIConnectionStatus();
        STORAGE_LogAMSBootupDiskSpaceDeletionMode();

        /* Get periodic time interval for satellite settings logging */
        if (OK == CLIENT_GetPeriodicTimeIntervalForSatelliteSettingsAMSLogging(&time_interval))
        {
            AMSDATA_LogSatelliteSettingsData(&time_interval);
        }

        /*Logging Favourite list during bootup*/
        if (TRUE == ClientEnableFavouriteListAMSLoggingOnBootup())
        {
            AMSDATA_LogFavouriteListOnBoot();
        }
    }
    else
    {
        if (CS_RUNNING == pl->status)
        {
            /* Logging Audio and Subtitle Language into AMS Engine along with the Live viewing event*/
            STREAM_UpdateAMSComponentCurrentLanguage(pl->xconnection, pl->component);
        }
    }
}
#endif

/* Handler for all Service Monitor Events */
static STATUS ServiceMonitorEventHandler(ULONG event, void *payload)
{
    EPGE_DBG(("Event 0x%08X captured by ServiceMonitorEventHandler", event));

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
    PL_COMPONENT_STATUS     *pl = NULL;
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    switch(event)
    {
    case EV_SERVICE_STATUS:
#ifndef DISABLE_INTERACTIVE_HANDLING
        ExitITVHandler(event, payload);
#endif
        TRANSPORTSTREAM_Handler(event, payload);
        ApplicationServiceStatusChanged(event, payload);
#ifdef FEATURE_MHC_SUPPORT
#ifdef FEATURE_GIRGIT_MANAGER
        GIM_FILESYSTEM_ServiceStateHandler(payload);
#endif
#endif
        break;

    case EV_VIDEO_PARAMETERS:
        ApplicationVideoConfig(event, payload);
        break;

    case EV_COMPONENT_STATUS:
        CONTEXT_HandleComponentStatus(event, payload);
        ApplicationComponentStatus(event, payload);
#if (defined FEATURE_AMS) && !(defined DISABLE_COMPONENT_STATUS_TO_AMS)
        UpdateAMSComponentStatus(payload);
#endif
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        if((payload != NULL) && (IsEMSRequestedTuneToChannel()))
        {
            pl = (PL_COMPONENT_STATUS *)payload;
            EPGE_DBG(("Sending Message to EMS"));
            msg.msg_class =E_EMS_SRV_CLASS_SERVICE_COMPONENT_STATUS;
            msg.type = E_EMS_SRV_MSG_CLASS_TYPE_SERVICE_COMPONENT_STATUS;
            msg.info.ems_tune_info.component_type = pl->component;
            msg.info.ems_tune_info.component_status = pl->status;
            EMS_SRV_SendMessage(&msg);
        }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
        break;

    case EV_EITSC_SCAN_STATUS:
        EITSCHSCANSTORE_StatusHandler(event, payload);
        break;

#ifdef FEATURE_SWM_SUPPORT
    case EV_FTM_TUNER_STATUS:
    case EV_FTM_DETECTION_STATUS:
        TRANSPORTSTREAM_SwmStatusHandler(event, payload);
            break;
#endif /* FEATURE_SWM_SUPPORT */

    default:
        TRANSPORTSTREAM_Handler(event, payload);
        break;
    }

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
     * the events belonging to this mask would have been serviced here. */
    return OK;
}

#ifdef  FEATURE_DCSS_REPROGRAMMING
/* Main Handler for all the DCSS related events */
static STATUS DCSSHandlerReProgrammingStatusEvents(_in_ ULONG event, _in_ void* payload)
{

   STATUS   status = ERROR;

   EPGE_ENTRY_DBG((" DCSSHandlerReProgrammingStatusEvents Handler"));
   EPGE_DBG((" DCSSHandlerReProgrammingStatusEvents Handler: event =  0x%X", event));
   if (payload != NULL)
   {
        status = DCSSReprogram_Handler(event, payload);
        if (status != ERROR)
        {
            EPGE_DBG((" DCSSHandlerReProgrammingStatusEvents Success\n"));
        }
        else
        {
           EPGE_DBG((" DCSSHandlerReProgrammingStatusEvents failed Status = %u", status));
        }
    }
    else
    {
        EPGE_DBG((" DCSSHandlerReProgrammingStatusEvents :payload is NULL"));
     }
   EPGE_EXIT_DBG((" DCSSHandlerReProgrammingStatusEvents "));
   return status;
}

#endif
/* Handler for all Database Manager Events */
static STATUS DatabaseMgrEventHandler(ULONG event, void *payload)
{

    EPGE_DBG(("Event 0x%08X captured by DatabaseMgrEventHandler", event));

    switch(event)
    {
    case EV_NEW_PAT_SUB_TABLE:
        DVBSIM_ProcessNewPat(payload);
        break;
    case EV_NEW_TDT_SUB_TABLE:
        DVBSIM_Handler(event, payload);
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
        PSCAdapter_TableUpdateHandler(event, payload);
#endif
        break;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    case EV_CDB_EITSC_FLASH_OPERATION_STATUS:
        EITSCHSCANSTORE_StatusHandler(event, payload);
        break;
#endif

    case EV_AZ_LIST_SEARCH_RESULT_READY:
        DVBSIM_Handler(event, payload);
#ifdef FEATURE_AZ_SEARCH
        AZLISTING_Handler(event, payload);
#endif /* FEATURE_AZ_SEARCH */
        break;

    /*Core post the EV_NEW_PUSH_CRID once a new push event is there*/
    case EV_NEW_PUSH_CRID:
        XTVSIGNUP_Handler(event, payload);
        break;

#ifdef FEATURE_IP_SUPPORT
    case EV_NEW_OCT_ACQ_NOTIFY:
    case EV_NEW_CONFIG_DOC_ACQUIRED:
        IPEvent_Handler(event, payload);
        break;
#endif /* FEATURE_IP_SUPPORT */

#ifdef FEATURE_ADVANCE_SEARCH
    case EV_CDB_SEARCH_COMPLETE:
        AdvanceSearchStatusHandler(event, payload);
        break;
#endif /* FEATURE_ADVANCE_SEARCH*/

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
#if defined(FEATURE_CABLE_VOD) || defined(FEATURE_IP_VOD)
	case EV_VOD_NODE_GROUP_ID_ACQ_STATUS:
	case EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS:
		PLAYERBASE_EventHandler(event, payload);
		break;
#endif /* End #if */
#endif

    default:
        DVBSIM_Handler(event, payload);
        break;
    }

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
    * the events belonging to this mask would have been serviced here. */
    return OK;
}

void WK_DSMCC_Notify(ULONG event, void *payload)
{
    OFS_FILE_ACQUIRED_STATUS pld = {0};

    switch(event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
        pld.status = OFS_FILE_OBJECT_ACQUIRED;
        pld.object_tag = ((PL_OFS_OBJECT_ACQUIRED*)payload)->object_tag;
        pld.size = ((PL_OFS_OBJECT_ACQUIRED*)payload)->object_size;
        break;

        case EV_OFS_OBJECT_NOT_ACQUIRED:
        pld.status = OFS_FILE_OBJECT_NOT_ACQUIRED;
        break;

        default:
        break;
    }
#ifdef ENABLE_OFS
    OFS_NotifyToClient(pld);
#endif
}

#ifndef DISABLE_INTERACTIVE_HANDLING

/* Handler for OFS Events */
static STATUS OfsEventHandler(ULONG event, void *payload)
{

    EPGE_DBG(("Event 0x%08X captured by OfsEventHandler", event));

    switch(event)
    {
    case EV_OFS_START_URL_TRIGGER:
        URLTriggerHandler(event, payload);
#ifdef ENGINE_AIT_SUPPORT_ENABLED
        AITHANDLER_NotificationHandler(event, payload);
#endif
        break;

    case EV_OFS_OBJECT_ACQUIRED:
#ifdef ENGINE_AIT_SUPPORT_ENABLED
       AITHANDLER_NotificationHandler(event,payload);
#endif
    case EV_OFS_OBJECT_NOT_ACQUIRED:
#ifdef FEATURE_MULTI_PROC_SYSTEM
    FM_EventHandler(event,payload);
#endif
#ifdef FEATURE_APPSTORE
        if(payload != NULL)
        {
            PL_OFS_OBJECT_ACQUIRED *oa_payload = (PL_OFS_OBJECT_ACQUIRED *)payload;
            EPGE_DBG(("OFS_EventHandler: event - %d -> object tag = %d\n", event, oa_payload->object_tag));
            if(oa_payload->object_tag == SAL_GetFileObjectTag())
            {
                AppStoreEventHandler(event, payload);
                break;
            }
        }
        else
        {
            EPGE_DBG(("OFS_EventHandler : invalid payload!!!!"));
        }
#endif
         if(APPMGROFSHandler(event, payload) != STATUS_DEFER_DEFAULT)
         {
            break;
         }
#ifdef FEATURE_PROMO_EX_SUPPORT
        PROMOINFO_OFSHandler(event, payload);
#endif
#ifdef FEATURE_GIRGIT_MANAGER
        HandleGirgitEvent(event, payload);
#elif defined FEATURE_GIRGIT_1_0
        RESPOOL_Handler(event, payload);
#endif
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
        XTVEIM_OFSHandler(event, payload);
#endif

#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
       if (TPSVCACQ_IsAcqInProgress() == TRUE)
       {
           TPSVCACQ_OFSHandler(event, payload);
       }
#endif

        break;


    case EV_OFS_SRG_ACQUIRED:
#ifdef FEATURE_APPSTORE
        SAL_SRGRespHandler(event,payload);
#endif
#ifdef ENGINE_AIT_SUPPORT_ENABLED
        AITHANDLER_NotificationHandler(event,payload);
#endif
        break;

#if ((defined ENABLE_BG_DEVICE_DISCOVERY) || (defined ENABLE_EPG_RELOAD) || (defined FEATURE_SECURE_HOME_NETWORK_SUPPORT) || (defined RETURN_PATH_SUPPORTED) || (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT))
    case EV_OFS_COMM_LINK_STATUS:
#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
        MGWCLIENT_HandleDiscoveryOperation();
#endif

#ifdef ENABLE_BG_DEVICE_DISCOVERY
/* For other than Java applications , Engine triggers background device discovery
 * and maintains discovery session within AppEngine.
 */
        UPNPCLIENT_ControlCPOperations();
#endif /* ENABLE_BG_DEVICE_DISCOVERY */

#ifdef FEATURE_SECURE_HOME_NETWORK_SUPPORT
        EPGE_DBG(("OfsEventHandler EV_OFS_COMM_LINK_STATUS got. Seting the DRM listner properies\n"));
        /* When IP address is acquired Engine need to update
        the DRM with new listner properties */
        SYSTEM_SetDrmaListenerProperties();
#endif /* FEATURE_SECURE_HOME_NETWORK_SUPPORT */

#ifdef ENABLE_EPG_RELOAD
        IP_Handler();
#endif /* ENABLE_EPG_RELOAD */

#ifdef RETURN_PATH_SUPPORTED
        /* As we have condition check for wifi in itv exit handler, always we are handling for returnpath
        enabled. So that later it can be enahanced for return path without wifi also. */
        ExitITVHandler(event, payload);
#endif /* RETURN_PATH_SUPPORTED */
        break;
#endif /* ENABLE_BG_DEVICE_DISCOVERY || ENABLE_EPG_RELOAD || FEATURE_SECURE_HOME_NETWORK_SUPPORT || RETURN_PATH_SUPPORTED */

    default:
        EPGE_DBG(("Event 0x%08X not serviced by OfsEventHandler", event));
        break;
    }

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
     * the events belonging to this mask would have been serviced here. */
    return OK;
}
#endif

static STATUS CaEventHandler(ULONG event, void *payload)
{
    STATUS status = OK;
    PL_CA_CARD_STATUS* card_status_payload = (PL_CA_CARD_STATUS*)payload;

    EPGE_DBG(("Event 0x%08X captured by CaEventHandler", event));

    status = VIDEOGUARD_Handler(event, payload);

#ifndef DISABLE_INTERACTIVE_HANDLING
    if (STATUS_CONTINUE == status)
    {
        /* CQ 140776 - IVG events need to be handled by engine, however CA events should cause iApps to exit
        So de-registered the ExitITVHandler for EV_CA_EVENT */
        ExitITVHandler(event, payload);
    }
#endif

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
     * the events belonging to this mask would have been serviced here. */
    return OK;
}

#ifndef DISABLE_INTERACTIVE_HANDLING
static STATUS ItvEventHandler (ULONG event, void *payload)
{

    EPGE_DBG(("Event 0x%08X captured by ItvEventHandler", event));

    switch(event)
    {
        case AP_EV_ITV_BRODCASTER_NETWORK_TUNE:
        case AP_EV_ITV_AUTO_STANDBY_WARNING:
        case AP_EV_ITV_FAILED_TO_TUNE:
        case AP_EV_ITV_EXIT_ANDROID:
        case AP_EV_ITV_EXIT_PERIODIC_REBOOT:

            ExitITVHandler (event, payload);
            break;

        case AP_EV_ITV_PENDING:
            ITVStartHandler(event, payload);
            break;

#ifdef FEATURE_OVERLAY_APP
        case AP_EV_ITV_APP_NOTIFY_MESSAGE:
            APPSTATE_NotifyMessageHandler(event, payload);
            break;
#endif /* FEATURE_OVERLAY_APP */

        default:
            EPGE_DBG(("Event 0x%08X not serviced by ItvEventHandler", event));
            break;
    }

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
     * the events belonging to this mask would have been serviced here. */
    return OK;
}
#endif

#if (defined  FEATURE_MEDIA_GATEWAY_CLIENT) || (defined FEATURE_CONTENT_STREAMING) || (defined ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)
static STATUS UPLAYER_EventHandler(ULONG event, void* payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    EPGE_DBG(("UPLAYER_EventHandler event Recieved : [0x%x]", event));

#if defined(ENGINE_ENABLE_MEDIAPLAYER_SUPPORT) && (defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK))
    status = MPHTTPAGENT_UplayerEventHandler(event, payload);
#endif

    if (status != OK)
    {
        status = STREAMSTATE_UplayerEventHandler(event, payload);
    }

    EPGE_DBG(("UPLAYER_EventHandler status = %d", status));

    return status;
}
#endif

static STATUS AppDatabaseMgrEventHandler (ULONG event, void *payload)
{
    EPGE_DBG(("Event 0x%08X captured by AppDatabaseMgrEventHandler", event));

    DVBSIM_Handler(event, payload);

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
     * the events belonging to this mask would have been serviced here. */

    return OK;
}

static STATUS AppMiscEventHandler (ULONG event, void *payload)
{
    EPGE_DBG(("Event 0x%08X captured by AppMiscEventHandler", event));

    switch(event)
    {

    case AP_EV_MISC_RB_FAILURE_EVENT:
        STREAMSTATE_HandleRBfailure(payload);
        break;

#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
    case AP_EV_MISC_SESSION_EVENT:
        SESSION_Handler(event, payload);
        break;
#endif /* FEATURE_IP_PDL||FEATURE_SYNC_AND_GO */

    case AP_EV_MISC_EXT_SEARCH_RESULT_READY:
    case AP_EV_MISC_GENRE_SEARCH_COMPLETE_EVENT:
        EXTEVTSEARCH_Handler(event, payload);
        break;

#ifdef FEATURE_HOUSEKEEPING
    case AP_EV_MISC_HOUSE_KEEPING_ACTIVITY:
        HOUSEKEEPING_Handler(event, payload);
        break;
#endif

    case AP_EV_MISC_PMM_EVENT:
        PMM_Handler(event, payload);
        break;

    case AP_EV_MISC_NOTIFY_MANUAL_TUNE_INITIATED:
        ONSIM_PostManualTuneHandler(event, payload);
        break;

#ifdef FEATURE_PLUGGABLE_DEVICE
    case AP_EV_MISC_NOTIFY_ENGINE_VALIDATION_REPORT:
        PLUGGABLEDEVICE_Handler(event, payload);
        break;
#endif

#if defined(FEATURE_USB_XTVLITE) || defined(EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING)
    case AP_EV_MISC_NOTIFY_PVR_STATUS:
        XTVPLUGGABLEDEVICE_StorageDeviceStatusHandler(event, payload);
        break;
#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT
        /*System state events*/
    case AP_EV_MISC_NOTIFY_SYSTEM_STATES:
        SYSTEM_StateHandler(event, payload);
        break;

        /*System state events*/
    case AP_EV_MISC_NOTIFY_SYSTEM_ENTERING_STATE:
        SYSTEM_EnteringStateHandler(event, payload);
        break;
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    case AP_EV_MISC_SYSTEM_STATUS_NOTIFICATION:
        SYSTEM_TriggerSystemStatusNotificationHandler(event, payload);
        break;

#ifdef FEATURE_PROMO_EX_SUPPORT
    case AP_EV_MISC_PROMO_UPDATE_EVENT:
        PROMOINFO_Handler(event, payload);
        break;
#endif

#ifdef FEATURE_MEDIA_EXTENDER
    case AP_EV_MISC_DLNA_NOTIFICATION:
        DLNA_Handler(event, payload);
        break;
#endif /* FEATURE_MEDIA_EXTENDER */

#ifdef FEATURE_EPG_ADS
    case AP_EV_MISC_DL_AD_ACQUISITION_EVENT:
    case AP_EV_MISC_DL_AD_EVENT:
        EPGADS_Handler(event, payload);
        break;
#endif /* FEATURE_EPG_ADS */

#ifdef FEATURE_GIRGIT_MANAGER
    case AP_EV_MISC_GiM_EXECUTE_UPDATE:
        HandleGirgitEvent(event, payload);
        break;

    case AP_EV_MISC_GiM_MHC_APP_FOUND:
#ifdef FEATURE_MHC_SUPPORT
        GIM_FILESYSTEM_CreateMHCSession();
#endif
    break;
#endif /* FEATURE_GIRGIT_MANAGER */

#ifdef FEATURE_GLOBAL_SEARCH
    case AP_EV_MISC_GLOBAL_SEARCH_EVENT:
        GLOBALSEARCH_Handler(event, payload);
        break;
#endif /* FEATURE_GLOBAL_SEARCH */

    case AP_EV_MISC_START_SE_MONITORING:
        VIDEOGUARD_MonitorSE();
        break;

#ifdef FEATURE_RICH_METADATA
    case AP_EV_MISC_RICH_METADATA_EVENT:
        MDM_Handler(event, payload);
        break;
#endif /* FEATURE_RICH_METADATA */

    case AP_EV_MISC_PROFILE_VIEWING_STATUS_CHANGE:
        PROFILE_HandleStatusChange(event, payload);
    break;

#ifdef FEATURE_AUTO_FAVOURITES
    case AP_EV_MISC_AUTO_FAV_DELETE:
        AUTOFAVOURITES_HandleDeleteNotification(event, payload);
    break;
#endif /* FEATURE_AUTO_FAVOURITES */

#ifdef FEATURE_REMOTEDIAG_PANORAMA
    case AP_EV_MISC_PANORAMA_NOTIFICATION :
        REMOTEDIAG_Handler(event, payload);
        break;
#endif /* FEATURE_REMOTEDIAG_PANORAMA */

#ifdef FEATURE_REMOTE_BOOKING
#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
    case AP_EV_MISC_REMOTE_BOOK_NOTIFICATION :
        REMOTEACTION_EventHandler(event, payload);
        break;
#endif
#endif /* FEATURE_REMOTE_BOOKING */

#ifdef FEATURE_IP_SUPPORT
    case AP_EV_MISC_PING_REQUEST_STATUS_EVENT:
    case AP_EV_MISC_NAME_RESOUTION_REQUEST_STATUS_EVENT:
        IPEvent_Handler (event, payload);
        break;
#endif /* FEATURE_IP_SUPPORT */

#ifdef FEATURE_METADATA_IMAGE_CACHING
    case AP_EV_MISC_METADATA_IMAGE_CACHING:
        EPGE_DBG((" AP_EV_MISC_METADATA_IMAGE_CACHING is serviced by AppMiscEventHandler"));
        IMAGECACHING_Handler(event,payload);
    break;
#endif /*FEATURE_METADATA_IMAGE_CACHING*/

    case AP_EV_MISC_SI_METADATA_EVENT:
        DVBEIM_Handler(event, payload);
        break;

#ifdef FEATURE_MR_DVR_SERVER
    case AP_EV_MISC_ARA_NOTIFICATION:
        /* To handle the ARA callback for stream started and stop
           notifications for MRDVR*/
        STREAM_ARAEventHandler(event, payload);
        break;
#endif

#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
    case AP_EV_MISC_PPM_EVENT:
        PPM_EventHandler(event, payload);
        break;
#endif

    case AP_EV_MISC_CONTEXT_SWAP_EVENT:
    case AP_EV_MISC_CONTEXT_SWAP_EX_EVENT:
        CONTEXT_Handler(event, payload);
        break;

#ifdef FEATURE_DUPM_SUPPORT
    case AP_EV_MISC_UPM_RESPONSE_EVENT:
    case AP_EV_MISC_UPM_PROPERTY_CHANGE_EVENT:
        UPM_Handler(event, payload);
        break;
#endif /* FEATURE_DUPM_SUPPORT */

    case AP_EV_MISC_TIMER_EXPIRED:
        EPGE_DBG(("AP_EV_MISC_TIMER_EXPIRED"));
        TIMERUTIL_Handler(event, payload);
        break;

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
    case AP_EV_MISC_UPNP_MGR_STATUS_EVENT:
        EPGE_DBG(("AP_EV_MISC_UPNP_MGR_STATUS_EVENT"));
        UPNPCLIENT_Handler(payload);
        break;
#endif

#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
    case AP_EV_MISC_GATEWAY_STATUS_EVENT:
        EPGE_DBG(("AP_EV_MISC_GATEWAY_STATUS_EVENT"));
        MGWCLIENT_EventHandler(event, payload);
        break;

#ifdef ENABLE_IP_CLIENT_ONEWAY
    case AP_EV_MISC_START_ONE_WAY_DRM_AUTH_EVENT:
        EPGE_DBG(("AP_EV_MISC_START_ONE_WAY_DRM_AUTH_EVENT"));
        MGWCLIENT_EventHandler(event, payload);
        break;
#endif
#endif

#ifdef FEATURE_SECTION_FILTER_SUPPORT
    case AP_EV_MISC_SECTION_FILTER_EVENT:
        EPGE_DBG(("AP_EV_MISC_SECTION_FILTER_EVENT"));
        SECTIONFILTER_Handler(event, payload);
        break;
#endif

#ifdef FEATURE_PPVR_SUPPORT
    case AP_EV_MISC_DP_EVENT_APP_INITIALIZED:
        DBP_SetCurrentSystemMode(PVRDB_DB_TYPE_PLANNER,DBP_GetCurrentSystemMode());
        UpdateNextReminderEvent();
        break;
#endif

#ifdef FEATURE_PASSIVE_STANDBY
    case AP_EV_MISC_PASSIVE_STANDBY:
        EPGE_DBG(("AP_EV_MISC_PASSIVE_STANDBY"));
        PMM_HandlePassiveStandby(event, payload);
        break;
#endif

    case AP_EV_MISC_CMDC_SERVER_STATUS:
        EPGE_DBG(("AP_EV_MISC_CMDC_SERVER_STATUS"));
        DIAGNOSTICS_Handler(event, payload);
        break;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
     case AP_EV_MISC_RB_DISK_FULL_EVENT:
        XTVREVIEWBUFFER_HandleRBFailureForFullDisk(payload);
        break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

#ifdef FEATURE_PCM_PLAYER_SUPPORT
    case AP_EV_MISC_PCM_AUDIO_DATA_ACQUIRED:
        EPGE_DBG(("AP_EV_MISC_AUDIO_DATA_ACQUIRED"));
        MEDIAPLAYER_ParsePcmData(payload);
        break;

    case AP_EV_MISC_PCM_AUDIO_DATA_ACQUISITION_FAILED:
        EPGE_DBG(("AP_EV_MISC_PCM_AUDIO_DATA_ACQUIRED_FAILED"));
        MEDIAPLAYER_HandlePcmDataAcquisitionFailure(payload);
        break;

    case AP_EV_MISC_PCM_AUDIO_PAUSED:
        EPGE_DBG(("AP_EV_MISC_PCM_AUDIO_PAUSED"));
        MEDIAPLAYER_HandlePcmAudioPaused(payload);
        break;

    case AP_EV_MISC_PCM_AUDIO_STOPPED:
        EPGE_DBG(("AP_EV_MISC_PCM_AUDIO_STOPPED"));
        MEDIAPLAYER_HandlePcmAudioStopped(payload);
        break;
#endif

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
    case AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE:
        SUBSCRIBERMANAGEMENT_HandleRenewalHttpResponse(event, payload);
        break;

    case AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE:
        SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse(event, payload);
        break;
#endif

#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
    case AP_EV_MISC_HTTP_ASYNC_RESP_CB:
        EPGE_DBG(("AP_EV_MISC_HTTP_ASYNC_RESP_CB"));
        MGWCLIENT_EventHandler(event, payload);
        break;
#endif
#if (defined FEATURE_MEDIA_GATEWAY_CLIENT && defined ENABLE_MGW_IPC_TIME_SUPPORT )
    case AP_EV_MISC_MGW_DB_INFO_CHANGED:
    case AP_EV_MISC_MGW_TIME_CHANGED_CB:
    case AP_EV_MISC_MGW_DB_INFO_HTTP_ASYNC_RESP_CB:
    case AP_EV_MISC_XMPP_CONNECTION_STATUS_CB:
    case AP_EV_MISC_MGW_SYSTEM_STATE_EVENT:
        MGWCLIENT_EventHandler(event, payload);
        break;
#endif
#if (defined FEATURE_MEDIA_GATEWAY_CLIENT && defined ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
    case AP_EV_MISC_IPC_SW_UPDATE_EVENT:
        EPGE_DBG(("AP_EV_MISC_IPC_SW_UPDATE_EVENT"));
        MGWCLIENT_EventHandler(event, payload);
        break;
#endif

#ifdef FEATURE_VOICE_RECOGNITION
    case AP_EV_MISC_VOICE_RECOGNITION_EVENT:
        VoiceRecognitionHandler(event, payload);
        break;
#endif /* FEATURE_VOICE_RECOGNITION */

#ifdef FEATURE_VOICE_COMMAND
    case AP_EV_MISC_VOICE_COMMAND_EVENT:
        VOICECOMMAND_EventHandler(event, payload);
        break;
#endif /* FEATURE_VOICE_COMMAND */

#ifdef FEATURE_VOICE_ASSISTANT
case AP_EV_MISC_VOICE_ASSISTANT_EVENT:
	VOICEASSISTANT_EventHandler(event, payload);
	break;
#endif /* FEATURE_VOICE_ASSISTANT */

#ifdef FEATURE_REMOTE_QUICKSET
    case AP_EV_MISC_RCU_CONFIG_RESPONSE_CB:
        RCUCONFIG_EventHandler(event, payload);
        break;
#endif /* FEATURE_REMOTE_QUICKSET */

    case AP_EV_MISC_FORMAT_DISK:
        XTVCONTROL_HandleFormatDisk(payload);
        break;
    case AP_EV_MISC_FACTORY_RESET:
        STORAGE_HandleFactoryReset(payload);
        break;
#ifdef CSDS_SUPPORT_ENABLED
    case AP_EV_MISC_CSDSC_SGW_URL_UPDATE:
        SetSecureGatewayURL(payload);
        break;
#endif /* CSDS_SUPPORT_ENABLED */
#ifdef FEATURE_SECURE_NVRAM_CLEAR
	case AP_EV_MISC_DELAYED_STARTUP_EVENT:
		BootEPG(event, payload);
		break;
#endif

#ifdef ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT
    case AP_EV_MISC_TRIGGER_SAC_CONNECT_EVENT:
        SYSTEM_TriggerSACConnection();
        break;
#endif /* ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#ifdef ALIGN_WITH_OVP
    case AP_EV_MISC_CLOUDSYNC_PERFORM_SYNC:
    case AP_EV_MISC_CLOUDSYNC_HTTP_ASYNC_RESP_CB:
    case AP_EV_MISC_CLOUDSYNC_SYNC_PREFERENCES:
    case AP_EV_MISC_CLOUDSYNC_SYNC_FAV_CHANNELS:
    case AP_EV_MISC_CLOUDSYNC_SYNC_BLOCKED_CHANNELS:
    case AP_EV_MISC_CLOUDSYNC_PERFORM_FORCED_SYNC:
    case AP_EV_MISC_CLOUDSYNC_SYNC_DEPLOYMENT_MODE:
    case AP_EV_MISC_CLOUDSYNC_SYNC_PROFILE:
        CloudSync_EventHandler(event, payload);
    break;
#endif
#ifdef FEATURE_MOCA_SUPPORT
    case AP_EV_MISC_MOCA_NETWORK_EVENT_NOTIFY:
        MoCA_Handler(event, payload);
        break;
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    case AP_EV_MISC_HMC_NWMGR_EVENT:
        Hmc_Nwmgr_Event_Handler(payload);
        break;
#endif
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    case AP_EV_MISC_IPC_XTV_EVENT_METADATA_EVENT:
        STREAMSTATE_IPCMetadataHandler(payload);
        break;
#endif
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
    case AP_EV_MISC_RECOMMENDATION_START_EVENT:
         OWR_StartAcquisition();
        break;

    case AP_EV_MISC_RECOMMENDATION_UPDATE_EVENT:
        OWR_HandleRecommendationUpdate(payload);
        break;
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
    case AP_EV_MISC_SUBSCRIPTION_SLOT_READ_EVENT:
        CASERVICEMAPPING_PrepareCAServiceBitmap();
        break;
#endif
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
    case AP_EV_MISC_RECOMMENDATION_RC_LIST_UPDATED:
        DVBSIM_OWRRCDataChanged();
        break;
#endif

    case AP_EV_MISC_CONTROL_GFX_CLIENTS:
        ControlGfxClientsHandler(payload);
        break;

    case AP_EV_MISC_RTN_EVENT:
        VIDEOGUARD_HandleRtnUpdated(payload);
        break;

    case AP_EV_MISC_SOFTWARE_DOWNLOAD_EVENT:
        SoftwareDownloadEventHandler(payload);
        break;

    case AP_EV_MISC_EXIT_ITV_APP:
        ExitItvAppEventHandler(payload);
        break;

#ifdef FEATURE_CMAF_2_0
    case AP_EV_MISC_GFX_KEY_EVENT:
        SYSTEM_HandleGfxKeyEvents(payload);
        break;
#endif /* FEATURE_CMAF_2_0 */

    case AP_EV_MISC_PROFILE_AVATAR_HTTP_REQUEST:
    case AP_EV_MISC_PROFILE_AVATAR_HTTP_ASYNC_RESP_CB:
        PROFILE_EventHandler(event, payload);
        break;
    
#ifdef FEATURE_CHANNEL_SEGMENTATION
    case AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT:
        CSPROFILE_HandleAttributeUpdate(payload);
        break;
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

    default:
        EPGE_DBG(("Event 0x%08X not serviced by AppMiscEventHandler", event));
        break;
    }

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
     * the events belonging to this mask would have been serviced here. */
    return OK;
}

#if defined(FEATURE_UPNP_MEDIARENDERER) || defined(FEATURE_UPNP_MEDIASERVER)
static STATUS UpnpRemoteActionEventHandler(ULONG event, void *payload)
{
    STATUS status = ERROR;

    EPGE_DBG(("Event 0x%08X captured by UpnpRemoteActionEventHandler", event));

#ifdef FEATURE_AUTO_STANDBY
    /*Setting the current ticks to the last upnp event global variable in case of an UPNP event */
    APISetTimeLastUpnpEvent();
    DismissAutoStandbyWarningOSDHandler();
#endif /*FEATURE_AUTO_STANDBY*/

    switch (event)
    {
#ifdef FEATURE_UPNP_MEDIASERVER
        case EV_UMS_CDS_ACTION_REQUEST:
            status = REMOTECDSACTION_Handler (event, payload);
            break;
#endif

#ifdef FEATURE_UPNP_MEDIARENDERER
        case EV_UMR_AVT_COMMAND:
            status = REMOTEAVTACTION_Handler(payload);
            break;
        case EV_UMR_RCS_COMMAND:
            status = REMOTERCSACTION_Handler(payload);
            break;
#endif

#ifdef FEATURE_UPNP_MEDIASERVER
        case EV_UMS_SRS_ACTION_REQUEST:
            status = REMOTESRSACTION_Handler(payload);
            break;
#endif

        default:
            EPGE_DBG(("Event 0x%08X not serviced by UpnpRemoteActionEventHandler", event));
            break;
    }

    EPGE_DBG(("UpnpRemoteActionEventHandler status = %d", status));

    /* Terminating further check for events in the default event handler list */
    /* STATUS_CONTINUE or ERROR doesn't server any purpose here because all of
     * the events belonging to this mask would have been serviced here. */
    return OK;
}
#endif /* FEATURE_UPNP_MEDIARENDERER || FEATURE_UPNP_MEDIASERVER */

static STATUS VWSSActionHandler(ULONG event, void *payload)
{
    STATUS status = ERROR;
    EPGE_DBG(("Event 0x%08X captured by VWSSActionHandler", event));
    switch (event)
    {
#if (defined ALIGN_WITH_OVP)
        case EV_VWSS_DEVICE_ACTIVATION_HTTP_REQUEST:
              DeviceActivation_HandleSendActivationHttpRequest();
        break;
#endif
#if (defined(FEATURE_LEGACY_VSOAPI_SUPPORT) || ( defined(ENABLE_REF_API_SUPPORT) && !(defined FEATURE_OPEN_APP_SUPPORT)) )
        case EV_VWSS_CCS_PLAYOUT_MAIN:
        case EV_VWSS_CCS_PLAYOUT_MAIN_SPEED:
        case EV_VWSS_CCS_PLAYOUT_MAIN_POSITION:
        case EV_VWSS_CCS_PLAYOUT_MAIN_VOLUME:
        case EV_VWSS_CCS_UI_DIALOG:
        case EV_VWSS_PDL_BOOKING:
            {
               if(payload != NULL)
               {
                    REMOTE_ACTION_PAYLOAD **remote_action_payload = (REMOTE_ACTION_PAYLOAD **)payload;
                    status=REMOTEACTION_NotifyRemoteAction(*remote_action_payload);
                    /*REMOTEACTION_NotifyRemoteAction already took a copy of payload. Free it here.*/
                    APIFree(*remote_action_payload);
                    *remote_action_payload = NULL;
                }
                else
                {
                    EPGE_ERROR_DBG(("payload is NULL"));
                }
            }
        break;
#endif
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
        case EV_VWS_CSDS_MVS_REQUEST:
            PREINTOTTAPPFetchTPAVersionInfo();
        break;
#endif /*FEATURE_PRE_INTEGRATED_OTT_APPS*/
        default:
            EPGE_DBG(("Event 0x%08X not serviced by VWSSActionHandler", event));
        break;
    }
    return OK;
}


#ifdef ENABLE_DIAL_SERVER
static STATUS DialActionHandler(ULONG event, void *payload)
{
    STATUS status = ERROR;

    EPGE_DBG(("Event 0x%08X captured by DialActionHandler", event));

    switch (event)
    {
        case EV_DIAL_SERVER_LAUNCH_APP:
        case EV_DIAL_SERVER_EXIT_APP:
            {
                if(payload != NULL)
                {
                    REMOTE_ACTION_PAYLOAD **remote_action_payload = (REMOTE_ACTION_PAYLOAD **)payload;

                    status=REMOTEACTION_NotifyRemoteAction(*remote_action_payload);
                    if (((*remote_action_payload)->data.dial_payload) != NULL)
                    {
                        APIFree((*remote_action_payload)->data.dial_payload);
                    }
                    APIFree(*remote_action_payload);
                    *remote_action_payload = NULL;
                }
            }
        break;
        default:
            EPGE_DBG(("Event 0x%08X not serviced by DialActionHandler", event));
        break;
    }
    return OK;
}
#endif /* FEATURE_DIAL_SERVER */

static void SoftwareDownloadEventHandler(void *payload)
{
    /* Kill the iTV App if running */
    if (ENGAPIStatesGetApplicationType() == A_ITV)
    {
        f_itv_exit_event = AP_EV_MISC_SOFTWARE_DOWNLOAD_EVENT;

        EPGE_DBG(("SoftwareDownloadEventHandler: InteractiveApp is Active... exiting Interactive"));
        ApplicationExitInteractive();
    }
}

static void ExitItvAppEventHandler(void *payload)
{
    /* Kill the iTV App if running */
    if (ENGAPIStatesGetApplicationType() == A_ITV)
    {
        f_itv_exit_event = AP_EV_MISC_EXIT_ITV_APP;

        EPGE_DBG(("ExitItvAppEventHandler: InteractiveApp is Active... exiting Interactive"));
        ApplicationExitInteractive();
    }
}


static void ControlGfxClientsHandler(void *payload)
{
    if(payload != NULL)
    {
        PL_CONTROL_GFX_CLIENTS *control_gfx_clients = (PL_CONTROL_GFX_CLIENTS *)payload;

        if(control_gfx_clients->enable == TRUE)
        {
            SetupOSD();
        }
        else
        {
            FreeUpOSD();
        }
    }
}

static BOOLEAN IsURLTriggerAllowed(SERVICE_REF *service_ref)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN ret = FALSE;
    TUNE_STATE tune_state = 0 ;
    LOCATOR current_service_locator = {0};
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    BOOLEAN is_allowed = TRUE;

    if((TRUE == CLIENT_AreThirdPartyIAppsBlocked()) && (FALSE == IsHomeNetworkService(service_ref)))
    {
        is_allowed = FALSE;
    }

    if (TRUE == is_allowed)
    {
            if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
            {
                xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
            }

            if (xstatus == XSTATUS_OK)
            {
                if (stream_type == STREAM_TYPE_LIVE)
                {
                    ENGAPIStreamStateGetTuneStatus(context_id, &tune_state);
                    xstatus = STREAMSTATE_GetCurrentDecoderServiceLocator(&current_service_locator);

                    /*CQ00467500 - validation check for matching the service reference of URL with current decoding service*/
                    if ((xstatus == XSTATUS_OK) && (tune_state == TUNE_STATE_INITIATED)
                        && (APPBASE_CompareDVBServiceRef(service_ref, &(current_service_locator.loc.srv_ref))))
                    {
                        ret = TRUE;
                    }
                }
                else if (stream_type == STREAM_TYPE_PLAYBACK)
                {
                    ret = TRUE;
                }
            }
            else
            {
                EPGE_DBG(("IsURLTriggerAllowed : ENGAPIStreamGetCurrentDecoderInfo returns[%d]",xstatus));
            }
    }
    else
    {
        EPGE_DBG(("IsURLTriggerAllowed : IsHomeNetworkService returns[%d]",is_allowed));
    }
    return ret;
}

BOOLEAN APPSTATE_IsURLPendingForCurrentService(void)
{
    return IsURLTriggerAllowed(&f_last_trigger_service);
}

static STATUS RegisterFontWithAppMgr(_in_ CLIENT_FONT_EX *client_font)
{
    STATUS status = ERROR;
    ULONG core_font_size  = 0;
    APP_FONT app_font = {0};
    CORE_FONT *core_font = NULL;
    UBYTE *core_font_data = NULL;

    core_font = client_font->core_font;

    EPGE_DBG(("char_set[%d] font_type[%d]", core_font->char_set, core_font->font_type));
    EPGE_DBG(("char_set[%d] point_size[%d] register[%d] name[%s]",
       client_font->charset, client_font->point_size, client_font->registerWithAppMgr,
       client_font->font_face_name));

    /* register font with AppMgr */
    if (client_font->registerWithAppMgr == TRUE)
    {
        if (core_font->font_type == TYPE_FFS_FONT)
        {
            core_font_data = (UBYTE *)core_font->font_ptr.ffs_font->ffs;
            core_font_size = core_font->font_ptr.ffs_font->length;
        }
        else if (core_font->font_type == TYPE_FFS_EXT_FONT)
        {
            core_font_data = (UBYTE *)core_font->font_ptr.ffs_ext_font->ffs;
            core_font_size = core_font->font_ptr.ffs_ext_font->length;
        }
        else
        {
            core_font_data = (UBYTE *)core_font->font_ptr.generic_font;
            core_font_size = 0;
        }

        EPGE_DBG(("RegisterFontWithAppMgr : APPMGRRegisterFont"));
        app_font.coreFont        = core_font;
        app_font.coreFontData    = core_font_data;
        app_font.coreFontSize    = core_font_size;
        app_font.fontName        = client_font->font_face_name;
        app_font.dynamicRegister = client_font->dynamicRegister;
        app_font.langCharset     = client_font->charset;
        app_font.visibleCharset  = core_font->char_set;
        app_font.pointSize       = client_font->point_size;
        app_font.font_type       = core_font->font_type;
        app_font.fontStyle       = client_font->fontStyle;
        app_font.fontFamily      = client_font->fontFamily;

        status = APPMGRRegisterFontEx (&app_font);
    }
    else
    {
        EPGE_DBG(("RegisterFontWithAppMgr : APIRegisterFont"));
        APIRegisterFont(core_font);
    }

    return status;
}


STATUS ENGAPIgetCachedTriggerUrl(UBYTE* trigger_url)
{
    STATUS ret_status = ERROR;
    if(szTriggerURL != NULL)
    {
        strcpy((char *)trigger_url, (char *)szTriggerURL);
        ret_status = OK;
        EPGE_DBG(("ENGAPIgetCachedTriggerUrl : cached url is [%s]", trigger_url));
    }
    else
    {
        EPGE_DBG(("ENGAPIgetCachedTriggerUrl : szTriggerURL is NULL"));
    }

    return ret_status;
}

USHORT ENGAPIgetCachedTriggerUrlLength(void)
{
    if(szTriggerURL != NULL)
    {
        return strlen((char*)szTriggerURL);
    }

    return 0;
}

#ifdef BOOTUP_PROFILING_ENABLED
static void UpdateApplicationTime(USHORT time_diff,UBYTE* fun_name)
{
    if (app_fun_count < NUM_OF_APP_BOOTUP_FUNCTION)
    {
         memcpy(&application_function[app_fun_count].fun_name, fun_name, strlen(fun_name));
         application_function[app_fun_count++].time_taken = time_diff;
    }
}
#endif

#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
static STATUS iADKCreateOSD(ULONG opId, void *data)
{
    STATUS status = ERROR;
    APPMGR_CB_REQUEST_CREATE_OSD_DATA *pl = (APPMGR_CB_REQUEST_CREATE_OSD_DATA *)data;

    status = CreateOSD();
    if(status == OK)
    {
        pl->fgAreaTag = tarea;
        pl->bgAreaTag = offscreen_tag;
    }
    return status;
}

static STATUS iADKDestroyOSD(ULONG opId, void *data)
{
    return DestroyOSD();
}


static STATUS CreateOSD()
{
    STATUS status = ERROR;
    USHORT display_resolution = 0;

    EPGE_DBG(("CreateOSD: tarea = %u offscreen_tag  = %u\n", tarea, offscreen_tag));
    if (!tarea || !offscreen_tag)
    {
#ifdef HD_SUPPORT
            def_area.width = 1280;
            def_area.height = 720;
#endif /* HD_SUPPORT    */
    if(CLIENT_GetBootUpOSDResolution(&display_resolution) == OK)
    {
        if((display_resolution == DR_1280X720P) || (display_resolution == DR_1920X1080I))
        {
            def_area.width = 1280;
            def_area.height = 720;
        }
    }
#ifndef FEATURE_MULTIPLE_SURFACE_CANVAS
        status = APIRequestOSDArea(&def_area, &tarea);
        if (status != OK)
        {
            /* Try again with 525 line area */
            /* 256 colours */
            def_area.height = (MAX_525_Y_COORDS - 4);
            status = APIRequestOSDArea(&def_area, &tarea);
        }
        if (status==OK )
#endif /* FEATURE_MULTIPLE_SURFACE_CANVAS */

        {
            status = APIRequestOffscreenArea(&def_area, &offscreen_tag);
        }
    }
    EPGE_DBG(("CreateOSD: tarea = %u offscreen_tag = %u \n", tarea, offscreen_tag));
    return status;
}

static STATUS DestroyOSD()
{
    EPGE_DBG(("DestroyOSD: tarea = %u offscreen_tag = %u \n", tarea, offscreen_tag));
#ifndef FEATURE_MULTIPLE_SURFACE_CANVAS
    if(tarea)
    {
        APIFreeOSDArea(tarea);
    }
#endif /* FEATURE_MULTIPLE_SURFACE_CANVAS */
    if (offscreen_tag)
    {
        APIFreeOSDArea(offscreen_tag);
    }
#ifndef FEATURE_MULTIPLE_SURFACE_CANVAS
    tarea = NULL;
#endif /* FEATURE_MULTIPLE_SURFACE_CANVAS */
    offscreen_tag = NULL;
    return OK;
}
#endif

/*
 * GIRGITMANAGER_Init() and ChangeState() have been moved from ApplicationStart() to APPSTATE_EPGInit().
 * In case of loading of assets from a non-IP source, this function is called directly from ApplicationStart().
 * In case of an IP source, we wait for EV_OFS_COMM_LINK_STATUS event and the IP_Handler calls APPSTATE_EPGInit().
 * These changes are done as part of EPG RELOAD feature.
 */
void APPSTATE_EPGInit(void)
{
    EPGE_DBG(("APPSTATE_EPGInit : Start"));

    EPGE_DBG(("APPSTATE_EPGInit : GIRGITMANAGER_Init started"));
#ifdef FEATURE_GIRGIT_MANAGER
    GIRGITMANAGER_Init();
#endif

#ifdef BOOTUP_PROFILING_ENABLED
    Debug_UpdateBootupTime("Execute FDR Called","APPE");
    APIGetTimeInMS(&start_time);
#endif

#ifndef FEATURE_SECURE_NVRAM_CLEAR
#if !((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    EPGE_DBG(("APPSTATE_EPGInit : ChangeState started"));
    ChangeState(&engine_state);
    EPGE_DBG(("APPSTATE_EPGInit : ChangeState done"));
#endif
#endif

#ifdef BOOTUP_PROFILING_ENABLED
    APIGetTimeInMS(&end_time);
    UpdateApplicationTime((end_time - start_time),"FDR_init");
    Debug_UpdateBootupTime("Execute FDR Executed","APPE");
#endif

#ifdef BOOTUP_PROFILING_ENABLED
    APIGetTimeInMS(&end_time);
    UpdateApplicationTime((end_time - app_start_time),"Total Time");
    API_SetApplicationDataToCore(app_fun_count,application_function);
#endif

    EPGE_DBG(("APPSTATE_EPGInit : End"));
}

/* Function to check if IP is acquired or not */
STATUS CheckforIP(void)
{
    STATUS status = ERROR;
    #ifdef FEATURE_IP_SUPPORT
    ULONG ip_status = IP_STATUS_UNKNOWN;
    status = ENGAPIGetIPConnectionStatus(&ip_status);
    if ((status == OK) && (ip_status == IP_STATUS_SUCCESS))
    {
        EPGE_DBG(("CheckforIP : IP acquired"));
        status = OK;
    }
    else
    {
        EPGE_DBG(("CheckforIP : IP not acquired"));
        status = ERROR;
    }
    #endif /*FEATURE_IP_SUPPORT*/
    return status;
}

/* Function to display OSD.
Parameter : OSD message to be shown */
void ENGAPIAppStateDisplayOSD(UBYTE *msg)
{
    STATUS status = OK;
    DavinciCanvas *epgcanvas;
    DavinciFont *epgfont;
    CLIENT_FONT_EX client_font = {0};
    USHORT font_list_size = 0;
    USHORT font_count = 0;
    BOOLEAN font_available = FALSE;

    EPGE_DBG(("ENGAPIAppStateDisplayOSD : Msg to be displayed : %s",msg));

    font_list_size = CLIENT_NumClientFonts();

    for (font_count=0; font_count < font_list_size; font_count++)
    {
        status = CLIENT_GetClientFont(font_count,(CLIENT_FONT_EX*) &client_font);
        if (status == OK)
        {
            if (client_font.point_size > 0)
            {
                font_available = TRUE;
                break;
            }
        }
    }
    if (font_available == FALSE)
    {
        client_font.point_size = 20;
    }

    epgcanvas = (DavinciCanvas *)LGGetCanvas(tarea);
    APIDavinci_CreateFont(client_font.font_face_name, client_font.point_size, &epgfont);
    APIDavinci_SetBrushColorRGBA(epgcanvas,0XFFFFFFFF);
    APIDavinci_SetFont(epgcanvas, epgfont);
    APIDavinci_FillRect(epgcanvas, 0, 0, APIDavinci_GetCurrentOSDWidth(), APIDavinci_GetCurrentOSDHeight());
    APIDavinci_DrawText(epgcanvas, msg, (APIDavinci_GetCurrentOSDWidth()/4), (APIDavinci_GetCurrentOSDHeight()/2));
    APIShowArea(tarea, TRUE);

    EPGE_DBG(("ENGAPIAppStateDisplayOSD : Exit"));
}

#ifdef ENABLE_EPG_RELOAD
/* Starts the timer for IP acquistion .i.e. for the event EV_OFS_COMM_LINK_STATUS */
static void StartIPAcquisitionTimer(ULONG delay)
{
    STATUS status = ERROR;

    if (delay)
    {
        if (StopIPAcquisitionTimer() == OK)
        {
            status = TIMERUTIL_StartTimer(&ip_timer_id, delay, IPTimerExpiryProc,NULL);
            if (status == OK)
            {
                ip_timer_running = TRUE;
            }
        }
    }
    EPGE_DBG(("StartIPAcquisitionTimer TIMERUTIL_StartTimer return status : %d",status));
}

/* Stops the timer for IP acquistion */
static STATUS StopIPAcquisitionTimer(void)
{
    STATUS status = OK;

    if (ip_timer_id != INVALID_TIMER_ID)
    {
        status = TIMERUTIL_StopTimer(ip_timer_id);
        ip_timer_id = INVALID_TIMER_ID;
        ip_timer_running = FALSE;
    }
    EPGE_DBG(("StopIPAcquisitionTimer TIMERUTIL_StopTimer return status : %d",status));
    return status;
}

/* Handler to handle EV_OFS_COMM_LINK_STATUS event in case of loading of assets from an IP source */
static STATUS IP_Handler(void)
{
    STATUS status = ERROR;
    ULONG ip_connection_state = COMM_LINK_ERROR;

    status = ENGAPIGetIPConnectionState(RETURN_PATH_ETHERNET, 0, &ip_connection_state);
    EPGE_DBG(("IP_Handler : ip_connection_state = %d    status = %d", ip_connection_state, status));
    if ((status == OK) && (ip_connection_state == COMM_LINK_CONNECTED))
    {
        if (ip_timer_running == TRUE)
        {
            status = StopIPAcquisitionTimer();
            APPSTATE_EPGInit();
        }
    }

    EPGE_DBG(("IP_Handler return status : %d",status));
    return status;
}

/* Proc to execute on timeout of IPAcquisitionTimer */
static STATUS IPTimerExpiryProc(_in_ TAG user_data)
{
    STATUS status = ERROR;
    UBYTE osd_message[100];

    EPGE_DBG(("IPTimerExpiryProc : Enter"));
    status = CheckforIP();
    if (status == OK)/* IP acquired .. Load EPG */
    {
        APPSTATE_EPGInit();
    }
    else /* Display msg as IP not acquired and hence epg cannot be loaded */
    {
        ip_timer_running = FALSE;
        APIStrCpy(osd_message,(const UBYTE *)"No IP .. EPG cannot be loaded");
        ENGAPIAppStateDisplayOSD(osd_message);
    }
    return status;
}
#endif

#ifdef FEATURE_CLOSED_CAPTIONS
/* ULive01501382:CLONE of 1163494: CLONE of 1288956: Configuring the Closed Caption display params */
/*****************************************************************************
*
* Function Name :   SetClosedCaptionConfigParams
* Description   :   Sets the Closed Caption params
*
* Changes       :   none
* Returns       :   none
*
*****************************************************************************/
static void SetClosedCaptionConfigParams(void)
{
    STATUS status = ERROR;
    APICC_CONFIG_PARAMS cc_config = {0};

    status = CLIENT_GetClosedCaptionConfigParams((void *)&cc_config);
    EPGE_DBG(("SetClosedCaptionConfigParams: CLIENT_GetClosedCaptionConfigParams, status[%d]",
                status));
    if (status == OK)
    {
        status = APICCaptionSetConfigParam(&cc_config);
        EPGE_DBG(("SetClosedCaptionConfigParams: APICCaptionSetConfigParam, status[%d]"
            "PS[%d] FONT[%d] BGC[%d] FGC[%d] WC[%d] BGO[%d] FGO[%d] WO[%d] BS[%d]",
                    status, cc_config.ePenSize, cc_config.eCurrentFont,
                    cc_config.eBackgroundColour, cc_config.eForegroundColour,
                    cc_config.eWindowColour, cc_config.eBackgroundOpacity,
                    cc_config.eForegroundOpacity, cc_config.eWindowOpacity,
                    cc_config.eBorderStyle));
    }
    return;
}

/*****************************************************************************
*
* Function Name :   SetClosedCaptionVBIInsertationOnOff
* Description   :   Sets the Closed Caption VBI insertion On Off flag
*
* Changes       :   none
* Returns       :   none
*
*****************************************************************************/
static void SetClosedCaptionVBIInsertationOnOff(void)
{
    STATUS status = ERROR;

    status = APISetCoreConfigParam(ENABLE_CC_VBI, (TAG)CLIENT_isCCInsertionOnVBIEnabled());
    EPGE_DBG(("SetClosedCaptionVBIInsertationOnOff: APISetCoreConfigParam, status[%d]",
                status));
    return;
}
#endif /* FEATURE_CLOSED_CAPTIONS */

#if (defined FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO)
static STATUS TranscodeEventHandler(ULONG event, void *payload)
{
    EPGE_DBG(("TranscodeEventHandler: event = %d", event));
    switch (event)
    {
#ifdef FEATURE_CONTENT_STREAMING
        case AP_EV_TRANSCODE_REQUEST_STREAM_START:
            STREAMSTATE_CoreEventHandler(event, payload);
            break;
#endif /* FEATURE_CONTENT_STREAMING */

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
        case AP_EV_TRANSCODE_REQUEST_TRANSFER_START:
            SESSION_CoreEventHandler(event, payload);
            break;
#endif /* FEATURE_SYNC_AND_GO && !FEATURE_UNIFIED_PLANNER_SUPPORT */

        default:
            break;
    }
    return OK;
}
#endif /* FEATURE_CONTENT_STREAMING || defined FEATURE_SYNC_AND_GO */

#ifdef FEATURE_OPEN_APP_SUPPORT
static STATUS SetUserAgent(void)
{
    UBYTE userAgentBuff[MAX_USERAGENT_BUFFERSIZE];
    UBYTE *userAgentCommentBuff[MAX_USERAGENT_COMMENTS] = {NULL};
    USHORT number_of_useragentComments = 0;
    USHORT current_dispResln = 0;
    COLOUR_DEPTH colour_depth;
    STATUS status = ERROR;
    UBYTE *ColourDepthString[] = {(UBYTE *)"OSD: 2", (UBYTE *)"OSD: 4", (UBYTE *)"OSD: 8", (UBYTE *)"",
                                  (UBYTE *)"OSD: 16", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"",
                                  (UBYTE *)"OSD: 24", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"",
                                  (UBYTE *)"", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"OSD: 32"};

    EPGE_ENTRY_DBG(("SetUserAgent: Setting User agent on behalf of Middleware"));

    APIDavinci_GetColourDepth(&colour_depth);
    userAgentCommentBuff[number_of_useragentComments++] = ColourDepthString[colour_depth];

#if API>=40
    APIDavinci_GetInputResolution(&current_dispResln);
    switch (current_dispResln)
    {
    case DR_1280X720P:
    case DR_1920X1080I:
        userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"HD";
        break;
    default:
        userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"SD";
        break;
    }
    EPGE_DBG(("SetUserAgent: current display resolution = %d", current_dispResln));
#else
    userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"SD";
#endif

    status = APICreateUserAgentString(userAgentBuff, (const UBYTE*)"NDS App Engine",(const UBYTE*) "Apr 09 2014", userAgentCommentBuff,
        number_of_useragentComments);

    if(status == OK)
    {
        status = APIOfsConfigUserAgent(userAgentBuff);
    }
    else
    {
        EPGE_ERROR_DBG(("SetUserAgent: Failed to create User Agent status[%d]", status));
    }

    EPGE_EXIT_DBG(("SetUserAgent: User Agent String:%s, Status:%d", userAgentBuff, status));
    return status;
}
#endif

#ifdef ITV_EXCLUSIVE_FONT
/*****************************************************************************
*
* Function Name :   ENGAPIRegisterEPGFonts
* Description   :   Registers only EPG fonts with appmanager, links the
* 					fonts back to graphics list.
*
* Parameters    :   void
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS ENGAPIRegisterEPGFonts(void)
{
	STATUS status = ERROR;
	CLIENT_FONT_EX client_font = {0};
	USHORT font_list_size = 0;
	USHORT font_count = 0;

	EPGE_ENTRY_DBG(("ENGAPIRegisterEPGFonts"));
	font_list_size = CLIENT_NumClientFonts();
	for (font_count=0; font_count < font_list_size; font_count++)
	{
	    status = CLIENT_GetClientFont(font_count,(CLIENT_FONT_EX*) &client_font);
	    if (status == OK)
	    {
	      	status = APPMGRAddStaticFont(&client_font);
	    }
	    else
	    {
	    	EPGE_ERROR_DBG(("ENGAPIRegisterEPGFonts: Failed to add EPG fonts"));
	    }
	}  /* For loop */
	EPGE_DBG(("ENGAPIRegisterEPGFonts status[%d]",status));
	EPGE_EXIT_DBG(("ENGAPIRegisterEPGFonts"));
	return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIRegisterITVFonts
* Description   :   Registers only ITV fonts with appmanager, links the
* 					fonts back to graphics list.
*
* Parameters    :   void
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS ENGAPIRegisterITVFonts(void)
{
	STATUS status = ERROR;
	CLIENT_FONT_EX client_font = {0};
	USHORT font_list_size = 0;
	USHORT font_count = 0;

	EPGE_ENTRY_DBG(("ENGAPIRegisterITVFonts"));
	font_list_size = CLIENT_NumITVClientFonts();
	for (font_count=0; font_count < font_list_size; font_count++)
	{
	    status = CLIENT_GetITVClientFont(font_count,(CLIENT_FONT_EX*) &client_font);
	    if (status == OK)
	    {
	        status = APPMGRAddStaticFont(&client_font);
	    }
	    else
	    {
	    	EPGE_ERROR_DBG(("ENGAPIRegisterITVFonts: Failed to add ITV fonts"));
	    }
	}  /* For loop */
	EPGE_DBG(("ENGAPIRegisterITVFonts status[%d]",status));
	EPGE_EXIT_DBG(("ENGAPIRegisterITVFonts"));
	return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIUnRegisterITVFonts
* Description   :   DeRegisters only ITV fonts from appmanager, delinks the
* 					font from graphics list.
*
* Parameters    :   void
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS ENGAPIUnRegisterITVFonts(void)
{
	STATUS status = ERROR;
	CLIENT_FONT_EX client_font = {0};
	USHORT font_list_size = 0;
	USHORT font_count = 0;

	EPGE_ENTRY_DBG(("ENGAPIUnRegisterITVFonts"));
	font_list_size = CLIENT_NumITVClientFonts();
	for (font_count=0; font_count < font_list_size; font_count++)
	{
   	    status = CLIENT_GetITVClientFont(font_count,(CLIENT_FONT_EX*) &client_font);
	    if (status == OK)
	    {
	        status = APPMGRRemoveStaticFont(client_font.font_face_name);
	    }
	    else
	    {
	    	EPGE_ERROR_DBG(("ENGAPIUnRegisterITVFonts: Failed to remove ITV fonts"));
	    }
	}  /* For loop */
	EPGE_DBG(("ENGAPIUnRegisterITVFonts status[%d]",status));
	EPGE_EXIT_DBG(("ENGAPIUnRegisterITVFonts"));
	return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIUnRegisterEPGFonts
* Description   :   DeRegisters only EPG fonts from appmanager, delinks the
* 					font from graphics list.
*
* Parameters    :   void
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS ENGAPIUnRegisterEPGFonts(void)
{
	STATUS status = ERROR;
	CLIENT_FONT_EX client_font = {0};
	USHORT font_list_size = 0;
	USHORT font_count = 0;

	EPGE_ENTRY_DBG(("ENGAPIUnRegisterEPGFonts"));
	font_list_size = CLIENT_NumClientFonts();
	for (font_count=0; font_count < font_list_size; font_count++)
	{
   	    status = CLIENT_GetClientFont(font_count,(CLIENT_FONT_EX*) &client_font);
	    if (status == OK)
	    {
	        status = APPMGRRemoveStaticFont(client_font.font_face_name);
	    }
	    else
	    {
	    	EPGE_ERROR_DBG(("ENGAPIUnRegisterEPGFonts: Failed to remove EPG fonts"));
	    }
	}   /* For loop */
	EPGE_DBG(("ENGAPIUnRegisterEPGFonts status[%d]",status));
	EPGE_EXIT_DBG(("ENGAPIUnRegisterEPGFonts"));
	return status;
}
#endif /* ITV_EXCLUSIVE_FONT */

/*****************************************************************************
*
* Function Name :   SetEPGFonts
* Description   :   Sets Epg fonts from client list to Panorama font Engine
*
* Parameters    :   void
* Returns       :   OK, ILLEGAL_FEATURE
*
*****************************************************************************/
static STATUS SetEPGFonts(void)
{
	APP_FONTS font_info ={0};
	STATUS status = ILLEGAL_FEATURE;
	FONT_NAME_LIST *currentFontName = NULL;
	FONT_NAME_LIST *prevFontName = NULL, *nextFontName = NULL;

	if(OK == CLIENT_GetEPG_App_Fonts(&font_info))
	{
		USHORT font_cnt = 0;
		for(font_cnt = 0 ; font_cnt<font_info.number_of_fonts ; font_cnt++)
		{
			currentFontName = (FONT_NAME_LIST *)APIMalloc(sizeof(FONT_NAME_LIST));
			currentFontName->name = font_info.font_names[font_cnt];
			currentFontName->next = prevFontName;
			prevFontName = currentFontName;
		}
		if(currentFontName)
		{
			status = APIDavinci_UpdateFontScriptList(currentFontName);
			while(currentFontName)
			{
				nextFontName = currentFontName->next;
				APIFree(currentFontName);
				currentFontName = nextFontName;
			}
		}

	}
	return status;
}
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
STATUS Evo_Jvm_Init(void)
{
    STATUS    status  = OK;
    status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_LAUNCH_EVOJVM_APP, ExecuteJavaAppFDR);
    status |= APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_HIDE_EVOJVM_APP, HideJavaAppFDR);
    status |= Evo_Jvm_DbusInit();
    return status;
}

void ENGAPIAppStateExecuteAppFDR(UBYTE *urlPath)
{
    EPGE_ENTRY_DBG(("ENGAPIAppStateExecuteAppFDR"));
    if(NULL != urlPath)
    {
        f_stop_inprogress = FALSE;
        APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_LAUNCH_EVOJVM_APP, urlPath, strlen((const char *)urlPath)+1);
    }
    else
    {
        EPGE_ERROR_DBG(("URL is Empty"));
    }
    EPGE_EXIT_DBG(("ENGAPIAppStateExecuteAppFDR"));
}

STATUS ENGAPIAppStateHideAppFDR(UBYTE *payload, UBYTE *status)
{
    APP_HIDE_PARAMS hide_param = {0};
    STATUS ret_status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIAppStateHideAppFDR"));
    EPGE_DBG(("ENGAPIAppStateHideAppFDR payload:%p status:%p",payload,status));

    if ( f_stop_inprogress == FALSE && f_app_launched == TRUE )
    {
        f_stop_inprogress = TRUE;
        if ( payload != NULL )
        {
            hide_param.payload = (UBYTE*)APIMalloc(strlen((const char*)payload) + 1);
            if ( hide_param.payload != NULL )
            {
                APISprintf(0, hide_param.payload, (UBYTE*)"%s", payload);
            }
        }

        if ( status != NULL )
        {
            hide_param.status = (UBYTE*)APIMalloc(strlen((const char*)status) + 1);
            if ( hide_param.status != NULL )
            {
                APISprintf(0, hide_param.status, (UBYTE*)"%s", status);
            }
        }
        EPGE_DBG(("Posting HIDE_JAVA_FDR with payload[%p] status[%p]",hide_param.payload, hide_param.status));
        APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_HIDE_EVOJVM_APP, &hide_param, sizeof(APP_HIDE_PARAMS));
        ret_status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ignoring the hide request as stop_inprogress[%d] app_launched[%d], ",f_stop_inprogress, f_app_launched));
    }

    EPGE_EXIT_DBG(("ENGAPIAppStateHideAppFDR"));
    return ret_status;
}

static STATUS HideJavaAppFDR(ULONG event, void* payload)
{
    int status = OK;
    APP_HIDE_PARAMS *hide_param = (APP_HIDE_PARAMS*)payload;

    EPGE_DBG(("Hide JAVA FDR with payload[%p] status[%p]",hide_param->payload, hide_param->status));

    APIUnRegisterGXFKeyEvents();

    if(APP_TYPE_LEGACY_HTML == f_APP_Type)
    {
#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
        Browser_Hide();
        f_bShowingInteractive = FALSE;
#endif
    }
    else if(APP_TYPE_JAVA == f_APP_Type)
    {
        MicroChai_abort(FALSE);
        f_bShowingInteractive = FALSE;
    }

    ENGAPIStatesSetApplicationType(A_NONE);
    APPMGR_SetHandlerList(NULL);

    /*
    Old flow via AppManager is disabled. Usage reference can be found in ApplicationExitInteractive()
    ChangeState(&engine_state);
    */
    if ( hide_param->status != NULL && hide_param->payload != NULL )
    {
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "app_state calling Evo_Jvm_notifyStatus payload:%s status:%s ", hide_param->payload, hide_param->status);
#endif /* ENABLE_CMAF_LOGS */
        EPGE_DBG(("calling Evo_Jvm_notifyStatus with payload[%s] status [%s] ",hide_param->payload, hide_param->status));
        Evo_Jvm_notifyStatus((const char*)hide_param->payload, (const char*)hide_param->status);
    }
    else if ( hide_param->payload != NULL )
    {
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "app_state calling Evo_Jvm_notifyUnhandledBackKey payload:%s ", hide_param->payload);
#endif /* ENABLE_CMAF_LOGS */
        EPGE_DBG(("calling Evo_Jvm_notifyUnhandledBackKey with payload[%s] ",hide_param->payload));
        Evo_Jvm_notifyUnhandledBackKey((const char*)hide_param->payload);
    }

    if ( hide_param->status != NULL )
    {
        APIFree(hide_param->status);
        hide_param->status = NULL;
    }

    if ( hide_param->payload != NULL )
    {
        APIFree(hide_param->payload);
        hide_param->payload = NULL;
    }

    f_app_launched = FALSE;
    f_stop_inprogress = FALSE;
    f_APP_Type = APP_TYPE_UNDEFINED;

    return status;
}
static STATUS ExecuteJavaAppFDR(ULONG event, void* payload)
{
    int status = ERROR;
    e_APP_Type appType = APP_TYPE_UNDEFINED;
    LOCATOR service_locator = {0};
    UBYTE *urlPath = (UBYTE*)payload;
    BOOLEAN tune_reqd = FALSE;
    SERVICE_REF serv_ref = {0};
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_DBG(("Launch JAVA FDR : URL : %s", urlPath));

    APIRegisterForGFXKeyEvents();

    DetermineAppType(urlPath, &appType);

    if(APP_TYPE_LEGACY_HTML == appType)
    {
#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
        f_bShowingInteractive = TRUE;
        status = Browser_Show(urlPath, tarea, offscreen_tag, NULL, FALSE, TRUE);
#endif
        f_app_launched = TRUE;
        f_stop_inprogress = FALSE;

        f_APP_Type = APP_TYPE_LEGACY_HTML;
        if (f_interactive_app_url != NULL)
        {
            APIFree(f_interactive_app_url);
            f_interactive_app_url = NULL;
        }
    }
    else if(APP_TYPE_JAVA == appType)
    {
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        msg.msg_class = E_EMS_SRV_CLASS_TUNE_TO_CHANNEL;
        msg.type = E_EMS_SRV_MSG_CLASS_TYPE_INTERACTIVE_APPLICATION_STARTED;
        EMS_SRV_SendMessage(&msg);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
        if ((CLIENT_PureInteractiveExitExtension() == FALSE) || (OK != APPMGREnquireLastEPGServiceViewed(&serv_ref)))
        {
            STREAMSTATE_GetCurrentLiveLocator(&service_locator);
            ENGAPIAppStateSetLastEPGServiceViewed(&service_locator);
        }
        StoreCurrentServiceInAppMgr();
        ENGAPIAppStateSetLastITVExitEvent(ITV_EXIT_REASON_UNKNOWN);
        ResetItvAppTuneUrl();

        f_bShowingInteractive = TRUE;

        status = MicroChai_show(urlPath, tarea, offscreen_tag) ;

        f_app_launched = TRUE;
        f_stop_inprogress = FALSE;
        f_APP_Type = APP_TYPE_JAVA;
    }

    if( status != OK )
    {
        if (CLIENT_PureInteractiveExitExtension() == TRUE)
        {
            tune_reqd = IsTuneRequired();
            NotifySystemEventToCmaf((UBYTE*)"LOAD", &f_itv_app_tune_url, tune_reqd);
            ResetItvAppTuneUrl();
        }
        else
        {
            NotifyEvoJvmStatus((UBYTE*)"LOAD", (UBYTE*)"NOT_OK");
        }
    }
    else
    {
        f_intent_result_sent = FALSE;
    }
    /*
    Old flow via AppManager is disabled. Usage reference can be found in URLTriggerHandler()
    StartInteractive((UBYTE*)urlPath);
    */
    return status;
}

void ExitJavaAppOnStandby()
{
    EPGE_ENTRY_DBG(("[%s] ENTRY", __FUNCTION__));

    if(ENGAPIStatesGetApplicationType() == A_ITV)
    {
        ENGAPIAppStateSetLastITVExitEvent(ITV_EXIT_REASON_STANDBY);
        ApplicationExitInteractive();
        f_bShowingInteractive = FALSE;

        /* Reset the palette */
        APISetAreaPalette(tarea, palette);
    }

    EPGE_EXIT_DBG(("[%s] Exit", __FUNCTION__));
}

static e_HOT_KEY getCustomKeyString(ULONG event, e_HOT_KEY default_key)
{
    STATUS status = OK;
    KEY_MAPPING_INFO *key_mapping_info = NULL;
    UBYTE key_map_count = 0;
    UBYTE loop = 0;
    e_HOT_KEY hot_key = default_key;

    status = CLIENT_GetKeyEventMappingForEPG(&key_mapping_info,&key_map_count);
    if(status == OK)
    {
        for(loop = 0; loop < key_map_count; loop++)
        {
            if(key_mapping_info[loop].key_event == event)
            {
                hot_key = key_mapping_info[loop].key_value;
                break;
            }
        }
    }
    EPGE_DBG(("getCustomKeyString: default_key is [%d], custom key [%d]", default_key, hot_key));
    return hot_key;
}

static void DetermineAppType(UBYTE *urlPath, e_APP_Type *appType)
{
    char	*lc_url;  /* lower case version of passed URL */
    size_t	url_len;

    /*
    * As of now , this function is handling only APP_TYPE '.fdr' and '.htm'
    * If more extention types need to be handled,
    * please refer to 'APPMGRDetermineContentType' in appmgrutil.c file
    */
    *appType = APP_TYPE_UNDEFINED;
    if ((urlPath != NULL) && (appType != NULL))
    {
        url_len = strlen((char *)urlPath);
        lc_url = APIMalloc(url_len);
        if (lc_url != NULL)
        {
            size_t i;
            for (i=0; i < url_len; i++)
            {
                lc_url[i] = (char)tolower((char)urlPath[i]);
            }

            if ((url_len >= 4) &&
                (strncmp(lc_url + url_len - 4, ".fdr", 4) == 0))
            {
                *appType = APP_TYPE_JAVA;
            }
            else if ((url_len >= 4) &&
                (strncmp(lc_url + url_len - 4, ".htm", 4) == 0))
            {
                *appType = APP_TYPE_LEGACY_HTML;
            }

            APIFree(lc_url);
        }
        EPGE_DBG(("DetermineAppType -> url = %s, contentType = %d ", urlPath, *appType));
    }
}

static e_HOT_KEY getKeyStringForEPG(ULONG event)
{
    e_HOT_KEY res = BACK_KEY;

    switch( event )
    {
        case EV_IR_KEY_CHANNEL_UP:
        case EV_FP_KEY_CHANNEL_UP:
            res = CHANNEL_UP;
            break;
        case EV_IR_KEY_CHANNEL_DN:
        case EV_FP_KEY_CHANNEL_DN:
            res = CHANNEL_DN;
            break;
        case EV_IR_KEY_GUIDE:
        case EV_FP_KEY_GUIDE:
            res = GUIDE_KEY;
            break;
        case EV_IR_KEY_PRIVATE_009:
        case EV_FP_KEY_PRIVATE_000:
        case EV_IR_KEY_MENU:
        case EV_FP_KEY_MENU:
            res = MENU_KEY;
            break;
        case EV_IR_KEY_VOLUME_UP:
        case EV_FP_KEY_VOLUME_UP:
            res = VOLUME_UP;
            break;
        case EV_IR_KEY_VOLUME_DN:
        case EV_FP_KEY_VOLUME_DN:
            res = VOLUME_DOWN;
            break;
        case EV_IR_KEY_MUTE:
        case EV_FP_KEY_MUTE:
            res = MUTE;
            break;
        case EV_IR_KEY_INFO:
        case EV_FP_KEY_INFO:
            res = INFO;
            break;
        case EV_IR_KEY_RIGHT:
        case EV_FP_KEY_RIGHT:
            res = RIGHT;
            break;
        case EV_IR_KEY_LEFT:
        case EV_FP_KEY_LEFT:
            res = LEFT;
            break;
        case EV_IR_KEY_DOWN:
        case EV_FP_KEY_DOWN:
            res = DOWN;
            break;
        case EV_IR_KEY_UP:
        case EV_FP_KEY_UP:
            res = UP;
            break;
        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:
            res = SELECT;
            break;
        case EV_IR_KEY_RED:
        case EV_FP_KEY_RED:
            res = RED;
            break;
        case EV_IR_KEY_GREEN:
        case EV_FP_KEY_GREEN:
            res = GREEN;
        break;
        case EV_IR_KEY_YELLOW:
        case EV_FP_KEY_YELLOW:
            res = YELLOW;
            break;
        case EV_IR_KEY_BLUE:
        case EV_FP_KEY_BLUE:
            res = BLUE;
            break;
        case EV_IR_KEY_PLAY:
        case EV_FP_KEY_PLAY:
            res = PLAY;
            break;
        case EV_IR_KEY_RECORD:
        case EV_FP_KEY_RECORD:
            res = RECORD;
            break;
        case EV_IR_KEY_STOP:
        case EV_FP_KEY_STOP:
            res = STOP;
            break;
        case EV_IR_KEY_PAUSE:
        case EV_FP_KEY_PAUSE:
            res = PAUSE;
            break;
        case EV_IR_KEY_REWIND:
        case EV_FP_KEY_REWIND:
            res = REWIND;
            break;
        case EV_IR_KEY_FASTFORWARD:
        case EV_FP_KEY_FASTFORWARD:
            res = FAST_FORWARD;
            break;
        case EV_IR_KEY_SKIP_REWIND:
        case EV_FP_KEY_SKIP_REWIND:
            res = SKIP_REWIND;
            break;
        case EV_IR_KEY_SKIP_FORWARD:
        case EV_FP_KEY_SKIP_FORWARD:
            res = SKIP_FORWARD;
            break;
        case EV_IR_KEY_PRIVATE_000:
            res = SETTINGS;
            break;
        case EV_IR_KEY_PRIVATE_001:
            res = RADIO;
            break;
        case EV_IR_KEY_PRIVATE_002:
            res = getCustomKeyString(event, LANGUAGE);
            break;
        case EV_IR_KEY_PRIVATE_003:
            res = FAVOURITE;
            break;
        case EV_IR_KEY_PRIVATE_004:
            res = getCustomKeyString(event, VIDEO_RESOLUTION);
            break;
        case EV_IR_KEY_PRIVATE_005:
            res = SET_TV;
            break;
        case EV_IR_KEY_PRIVATE_006:
            res = VOD;
            break;
        case EV_IR_KEY_PRIVATE_024:
        case EV_IR_KEY_PRIVATE_007:
            res = LIBRARY;
            break;
        case EV_IR_KEY_PRIVATE_008:
            res = SEARCH;
            break;
        case EV_IR_KEY_PRIVATE_030:
            res = PRIMEVIDEO;
            break;
        case EV_IR_KEY_PRIVATE_031:
            res = NETFLIX;
            break;
        case EV_IR_KEY_PRIVATE_032:
            res = YOUTUBE;
            break;
        case EV_IR_KEY_PRIVATE_011:
        case EV_IR_KEY_INTERACTIVE:
            res = getCustomKeyString(event, APPS);
            break;
        case EV_IR_KEY_PRIVATE_012:
            res = getCustomKeyString(event, STORE);
            break;
        case EV_IR_KEY_PRIVATE_013:
            res = getCustomKeyString(event, SPORTS);
            break;
        case EV_IR_KEY_PRIVATE_014:
            res = MOVIES;
            break;
        case EV_IR_KEY_PRIVATE_035:
            res = MIC;
            break;
        default:
            if((event & EV_IR_KEY_NUMBER_MASK) == EV_IR_KEY_NUMBER)
            {
                res = (e_HOT_KEY)(event & 0xF );
                EPGE_DBG(("Number Key Pressed: %d ",res));
            }
            else
            {
                res = BACK_KEY;
            }
            break;
    }
    EPGE_DBG(("event:[0x%x] Result: [%d]", event, res));
    return res;
}

static void NotifySystemEventToCmaf(UBYTE *str_exit_reason, UBYTE **url, BOOLEAN is_tune_req)
{
    UBYTE *action_str = NULL;
    ULONG url_length = 0;
    ULONG str_index = 0;

    if (url != NULL && *url != NULL)
    {
        APIStrLen((char *)url, &url_length);
    }

    action_str = (UBYTE *)APIMalloc(url_length + CMAF_INTENT_RESPONSE_LENGTH);
    if (action_str != NULL)
    {
#ifdef SAFEC_LIB_SUPPORT
        memzero_s(action_str, (url_length + CMAF_INTENT_RESPONSE_LENGTH));
#else
        memset(action_str, 0, (url_length + CMAF_INTENT_RESPONSE_LENGTH));
#endif
        if (str_exit_reason != NULL)
        {
            str_index = snprintf(action_str, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"%s\",\"tune\":\"%s", str_exit_reason, is_tune_req ? "true" : "false");
        }
        else
        {
            str_index = snprintf(action_str, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"tune\":\"%s", is_tune_req ? "true" : "false");
        }
        if ((url_length > 0) && (str_index > 0) && (str_index <= CMAF_INTENT_RESPONSE_LENGTH ))
        {
            snprintf(&action_str[str_index], (url_length + CMAF_INTENT_RESPONSE_LENGTH) - str_index, (UBYTE *)"\",\"uri\":\"%s", *url);
        }
        NotifyEvoJvmStatus((UBYTE *)action_str, (UBYTE *)"NOT_OK");
        EPGE_DBG(("NotifySystemEventToCmaf action_str: %s", action_str));
        APIFree(action_str);
        action_str = NULL;
    }
    else
    {
        EPGE_ERROR_DBG(("NotifySystemEventToCmaf Memory allocation for action_str failed"));
    }
}

static void NotifyKeyEventToCmaf(e_HOT_KEY key, UBYTE **url, BOOLEAN is_tune_req)
{
    UBYTE *json_str_local = NULL;
    ULONG url_length = 0;
    ULONG str_index = 0;
    BOOLEAN is_key_pressed = TRUE;

    if (url != NULL && *url != NULL)
    {
        APIStrLen((char *)url, &url_length);
    }

    json_str_local = (UBYTE *)APIMalloc(url_length + CMAF_INTENT_RESPONSE_LENGTH);
    if (json_str_local != NULL)
    {
        switch (key)
        {
            case GUIDE_KEY:
            {
                str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"GUIDE_KEY\",\"status\":\"OK\",\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                break;
            }
            case MENU_KEY:
            {
                str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"MENU_KEY\",\"status\":\"OK\",\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                break;
            }
            case BACK_KEY:
            {
                snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"BACK_KEY\",\"status\":\"OK\"}");
                break;
            }
            case EXIT_KEY:
            {
                str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"EXIT_KEY\",\"status\":\"OK\",\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                break;
            }
            case CHANNEL_UP:
            {
                snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"CHANNEL_UP\",\"status\":\"OK\"}");
                break;
            }
            case CHANNEL_DN:
            {
                snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"CHANNEL_DOWN\",\"status\":\"OK\"}");
                break;
            }
            case INFO:
            {
                snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"INFO\",\"status\":\"OK\"}");
                break;
            }
            case SELECT:
            {
                if (url_length > 0)
                {
                    str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"SELECT\",\"status\":\"OK\",\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                }
                else
                {
                    snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"SELECT\",\"status\":\"OK\"}");
                }
                break;
            }
            case PLAY:
            {
                snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"PLAY\",\"status\":\"OK\"}");
                break;
            }
            case STOP:
            {
                snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"STOP\",\"status\":\"OK\"}");
                break;
            }
            case PAUSE:
            {
                snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"PAUSE\",\"status\":\"OK\"}");
                break;
            }
            case XSTREAM:
            {
                str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"XSTREAM_KEY\",\"status\":\"OK\",\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                break;
            }
            case YOUTUBE:
            {
                str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"YOUTUBE_KEY\",\"status\":\"OK\",\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                break;
            }
            case PRIMEVIDEO:
            {
                str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"AMAZONPRIME_KEY\",\"status\":\"OK\",\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                break;
            }
            case SEARCH:
            {
                str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"SEARCH\",\"status\":\"OK\",\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                break;
            }
            case ZERO_KEY:
            case ONE_KEY:
            case TWO_KEY:
            case THREE_KEY:
            case FOUR_KEY:
            case FIVE_KEY:
            case SIX_KEY:
            case SEVEN_KEY:
            case EIGHT_KEY:
            case NINE_KEY:
            {
                snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"action\":\"NUMBER_KEY\",\"status\":\"OK\",\"number\":\"%d\"}",key);
                break;
            }
            default:
            {
                EPGE_DBG(("NotifyKeyEventToCmaf Default handling"));
                str_index = snprintf(json_str_local, CMAF_INTENT_RESPONSE_LENGTH, (UBYTE *)"{\"tune\":\"%s\"}", is_tune_req ? "true" : "false");
                break;
            }
        }

        if ((url_length > 0) && (str_index > 0) && (str_index <= CMAF_INTENT_RESPONSE_LENGTH ))
        {
            /* Making [str_index - 1] to read the value from } and append the uri*/
            snprintf(&json_str_local[str_index - 1], (url_length + CMAF_INTENT_RESPONSE_LENGTH) - str_index, (UBYTE *)",\"uri\":\"%s\"}", *url);
        }
        if (is_key_pressed == TRUE)
        {
            NotifyEvoJvmStatus((UBYTE *)json_str_local, NULL);
        }
        EPGE_DBG(("NotifyKeyEventToCmaf json_str_local: %s", json_str_local));
        APIFree(json_str_local);
        json_str_local = NULL;
    }
    else
    {
        EPGE_ERROR_DBG(("NotifyKeyEventToCmaf Memory allocation for json_str_local failed"));
    }
}
static void sendKeyEventToCmaf(e_HOT_KEY key)
{
    char json_str[CMAF_INTENT_RESPONSE_LENGTH] = {0};
    SERVICE_TYPE service_type = 0;
    LOCATOR service_locator = {0};
    BOOLEAN tune_reqd = FALSE;

    EPGE_DBG(("sendKeyEventToCmaf: keyPressed[%d] f_interactive_app_url[%s] f_itv_app_tune_url[%s]", key, f_interactive_app_url, f_itv_app_tune_url));

    if (f_interactive_app_url != NULL)
    {
        NotifyEvoJvmStatusWithUrl(&f_interactive_app_url);
    }
    else if (CLIENT_PureInteractiveExitExtension() == TRUE)
    {
        tune_reqd = IsTuneRequired();
        NotifyKeyEventToCmaf(key, &f_itv_app_tune_url, tune_reqd);
        ResetItvAppTuneUrl();
    }
    else if (f_itv_app_tune_url != NULL)
    {
        NotifyEvoJvmStatusWithUrl(&f_itv_app_tune_url);
    }
    else
    {
      switch(key)
      {
        case CHANNEL_UP:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"CHANNEL_UP\",\"status\":\"OK\"}",NULL);
                break;
            }
        case CHANNEL_DN:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"CHANNEL_DOWN\",\"status\":\"OK\"}",NULL);
                break;
            }
        case GUIDE_KEY:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"GUIDE_KEY\",\"status\":\"OK\"}",NULL);
                break;
            }
        case MENU_KEY:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"MENU_KEY\",\"status\":\"OK\"}",NULL);
                break;
            }
        /* For volume related keys, without exiting the interactive, the volume actions are executed*/
        case VOLUME_UP:
            //fall through
        case VOLUME_DOWN:
            //fall through
        case MUTE:
            {
                f_intent_result_sent = FALSE;
                break;
            }
        case INFO:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"INFO\",\"status\":\"OK\"}",NULL);
                break;
            }
        case RIGHT:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"RIGHT\",\"status\":\"OK\"}",NULL);
                break;
            }
        case LEFT:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"LEFT\",\"status\":\"OK\"}",NULL);
                break;
            }
        case UP:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"UP\",\"status\":\"OK\"}",NULL);
                break;
            }
        case DOWN:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"DOWN\",\"status\":\"OK\"}",NULL);
                break;
            }
        case SELECT:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"SELECT\",\"status\":\"OK\"}",NULL);
                break;
            }
        case RED:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"RED\",\"status\":\"OK\"}",NULL);
                break;
            }
        case GREEN:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"GREEN\",\"status\":\"OK\"}",NULL);
                break;
            }
        case YELLOW:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"YELLOW\",\"status\":\"OK\"}",NULL);
                break;
            }
        case BLUE:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"BLUE\",\"status\":\"OK\"}",NULL);
                break;
            }
        case PLAY:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"PLAY\",\"status\":\"OK\"}",NULL);
                break;
            }
        case RECORD:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"RECORD\",\"status\":\"OK\"}",NULL);
                break;
            }
        case STOP:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"STOP\",\"status\":\"OK\"}",NULL);
                break;
            }
        case PAUSE:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"PAUSE\",\"status\":\"OK\"}",NULL);
                break;
            }
        case REWIND:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"REWIND\",\"status\":\"OK\"}",NULL);
                break;
            }
        case FAST_FORWARD:
            {
                //on live play, dont exit itv app on forward key as no action expected from epg
                f_intent_result_sent = FALSE;
                break;
            }
        case SKIP_REWIND:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"SKIP_REWIND\",\"status\":\"OK\"}",NULL);
                break;
            }
        case SKIP_FORWARD:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"SKIP_FORWARD\",\"status\":\"OK\"}",NULL);
                break;
            }
        case RADIO:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"RADIO\",\"status\":\"OK\"}",NULL);
                break;
            }
        case SET_TV:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"SET_TV\",\"status\":\"OK\"}",NULL);
                break;
            }
        case LANGUAGE:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"LANGUAGE\",\"status\":\"OK\"}",NULL);
                break;
            }
        case VIDEO_RESOLUTION:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"VIDEO_RESOLUTION\",\"status\":\"OK\"}",NULL);
                break;
            }
        case FAVOURITE:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"FAVOURITE\",\"status\":\"OK\"}",NULL);
                break;
            }
        case SEARCH:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"SEARCH\",\"status\":\"OK\"}",NULL);
                break;
            }
        case LIBRARY:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"LIBRARY\",\"status\":\"OK\"}",NULL);
                break;
            }
        case VOD:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"VOD\",\"status\":\"OK\"}",NULL);
                break;
            }
        case APPS:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"APPS\",\"status\":\"OK\"}",NULL);
                break;
            }
        case SETTINGS:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"SETTINGS\",\"status\":\"OK\"}",NULL);
                break;
            }
        case YOUTUBE:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"YOUTUBE\",\"status\":\"OK\"}",NULL);
                break;
            }
        case NETFLIX:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"NETFLIX\",\"status\":\"OK\"}",NULL);
                break;
            }
        case PRIMEVIDEO:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"PRIMEVIDEO\",\"status\":\"OK\"}",NULL);
                break;
            }
        case BACK_KEY:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"BACK_KEY\",\"status\":\"OK\"}",NULL);
                break;
            }
        case STORE:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"STORE\",\"status\":\"OK\"}",NULL);
                break;
            }
        case SPORTS:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"SPORTS\",\"status\":\"OK\"}",NULL);
                break;
            }
        case MOVIES:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"MOVIES\",\"status\":\"OK\"}",NULL);
                break;
            }
        case MIC:
            {
                NotifyEvoJvmStatus((UBYTE*)"{\"action\":\"MIC\",\"status\":\"OK\"}",NULL);
                break;
            }
        case ZERO_KEY:
        case ONE_KEY:
        case TWO_KEY:
        case THREE_KEY:
        case FOUR_KEY:
        case FIVE_KEY:
        case SIX_KEY:
        case SEVEN_KEY:
        case EIGHT_KEY:
        case NINE_KEY:
            {
                APISprintf(0, (UBYTE*)json_str, (UBYTE*)"%s%d%s", "{\"action\":\"NUMBER_KEY\",\"status\":\"OK\",\"number\":",key,"}");
                EPGE_DBG(("Number key json msg: %s ",json_str));
                NotifyEvoJvmStatus( (UBYTE*)json_str,NULL);
                break;
            }
        default:
            {
                break;
            }
       }
    }
}

void ENGAPIAppStateNotifySignalToCmaf(ITV_EXIT_REASON_CODE event)
{
    ULONG keyEvent = 0;
    e_HOT_KEY key = BACK_KEY;
    BOOLEAN tune_reqd = FALSE;
    UBYTE *itv_ext_reason_str = NULL;

    EPGE_DBG(("[%s] event is: [%d]", __FUNCTION__, event));
    EPGE_DBG(("[%s] app is: [%d]", __FUNCTION__, ENGAPIStatesGetApplicationType()));
#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "app_state ENGAPIAppStateNotifySignalToCmaf with event:%d app_type:%d intent_response_sent:%d ", event, ENGAPIStatesGetApplicationType(), f_intent_result_sent);
#endif /* ENABLE_CMAF_LOGS */

    if(ENGAPIStatesGetApplicationType() == A_ITV && f_intent_result_sent == FALSE)
    {
        f_intent_result_sent = TRUE;

        if((CLIENT_PureInteractiveExitExtension() == FALSE) && (f_itv_app_tune_url != NULL) )
        {
            EPGE_DBG(("set the event from [%d] to ITV_EXIT_REASON_KEY_PRESS to handle DVB URL tune case ",event));
            event = ITV_EXIT_REASON_KEY_PRESS;
        }
        switch(event)
        {
            case ITV_EXIT_REASON_KEY_PRESS:
                {
                    keyEvent = ENGAPIAppStateGetLastITVExitEvent();
                    key = getKeyStringForEPG( keyEvent );
                    sendKeyEventToCmaf(key);
                }
                break;
            case ITV_EXIT_REASON_STANDBY:
                {
                    EPGE_DBG(("[%s] standby key", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"STANDBY_KEY",(UBYTE*)"OK");
                }
                break;
            case ITV_EXIT_REASON_UNKNOWN:
                {
                    if (CLIENT_PureInteractiveExitExtension() == TRUE)
                    {
                        tune_reqd = IsTuneRequired();
                        NotifySystemEventToCmaf("UNKNOWN", &f_itv_app_tune_url, tune_reqd);
                        ResetItvAppTuneUrl();
                    }
                    else
                    {
                        EPGE_DBG(("[%s] unknown case", __FUNCTION__));
                        /* Allow further intent response as actual reason comes little later for key code exits */
                        f_intent_result_sent = FALSE;
                        NotifyEvoJvmStatus((UBYTE*)"UNKNOWN", (UBYTE*)"NOT_OK");
                    }
                }
                break;
            case ITV_EXIT_REASON_CONFLICT:
                {
                    EPGE_DBG(("[%s] CONFLICT event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"CONFLICT", (UBYTE*)"NOT_OK");
                }
                break;
            /* Below events are handled as legacy iTV exit Events */
            case ITV_EXIT_REASON_THERMAL_STATE_CHANGE:
                {
                    EPGE_DBG(("[%s] THERMAL_STATE_CHANGE event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"THERMAL_STATE_CHANGE", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_FORCE_TUNE:
                {
                    EPGE_DBG(("[%s] FORCE_TUNE event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"FORCE_TUNE", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_REMINDER:
            case ITV_EXIT_REASON_AUTO_STANDBY_WARNING:
            case ITV_EXIT_REASON_SIGNAL_LOSS:
            case ITV_EXIT_REASON_CARD_STATUS:
            case ITV_EXIT_REASON_NO_WIFI_ACCESS_POINT_DATA:
            case ITV_EXIT_REASON_SI_MONITORING_TIMER_EXPIRED:
            case ITV_EXIT_REASON_OVER_AIR_MSG:
            case ITV_EXIT_REASON_VIEWING_PROBLEM:
            case ITV_EXIT_REASON_RTN_NEW:
            case ITV_EXIT_REASON_RTN_CHANGED:
                {
                    EPGE_DBG(("[%s] event[%d]", __FUNCTION__, event));
                    MapExitReasonEventToExitReasonString(event, &itv_ext_reason_str);
                    if (CLIENT_PureInteractiveExitExtension() == TRUE)
                    {
                        tune_reqd = IsTuneRequired();
                        NotifySystemEventToCmaf(itv_ext_reason_str, &f_itv_app_tune_url, tune_reqd);
                        ResetItvAppTuneUrl();
                    }
                    else
                    {
                        NotifyEvoJvmStatus(itv_ext_reason_str, (UBYTE *)"NOT_OK");
                    }
                }
                break;
            case ITV_EXIT_REASON_BOOK_FROM_ITV:
                {
                    EPGE_DBG(("[%s] BOOK_FROM_ITV event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"BOOK_FROM_ITV", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_HDD_POWER_STATE_CHANGE:
                {
                    EPGE_DBG(("[%s] HDD_POWER_STATE_CHANGE event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"HDD_POWER_STATE_CHANGE", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_REMINDER_AUTO_TUNE:
                {
                    EPGE_DBG(("[%s] REMINDER_AUTO_TUNE event", __FUNCTION__));
                    if (CLIENT_PureInteractiveExitExtension() == TRUE)
                    {
                        NotifySystemEventToCmaf((UBYTE*)"REMINDER_AUTO_TUNE", NULL, FALSE);
                    }
                    else
                    {
                        NotifyEvoJvmStatus((UBYTE*)"REMINDER_AUTO_TUNE", (UBYTE*)"NOT_OK");
                    }
                }
                break;
            case ITV_EXIT_REASON_RECORDED_EOF:
                {
                    EPGE_DBG(("[%s] RECORDED_EOF event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"RECORDED_EOF", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_USER_MONITORING_TIMER_EXPIRED:
                {
                    EPGE_DBG(("[%s] USER_MONITORING_TIMER_EXPIRED event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"USER_MONITORING_TIMER_EXPIRED", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_USER_MONITORING_EMM_RECEIVED:
                {
                    EPGE_DBG(("[%s] USER_MONITORING_EMM_RECEIVED event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"USER_MONITORING_EMM_RECEIVED", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_DEVICE_ATTACHED:
                {
                    EPGE_DBG(("[%s] DEVICE_ATTACHED event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"DEVICE_ATTACHED", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_DEVICE_DETACHED:
                {
                    EPGE_DBG(("[%s] DEVICE_DETACHED event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"DEVICE_DETACHED", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_STOP_PLAYBACK:
                {
                    EPGE_DBG(("[%s] STOP_PLAYBACK event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"STOP_PLAYBACK", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_PROFILE_VIEWING_BLOCKED:
                {
                    EPGE_DBG(("[%s] PROFILE_VIEWING_BLOCKED event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"PROFILE_VIEWING_BLOCKED", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_REMOTE_ACTION:
                {
                    EPGE_DBG(("[%s] REMOTE_ACTION event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"REMOTE_ACTION", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_PPC:
                {
                    EPGE_DBG(("[%s] PPC event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"PPC", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_TIME_BASED_BLOCKED:
                {
                    EPGE_DBG(("[%s] TIME_BASED_BLOCKED event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"TIME_BASED_BLOCKED", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_DEVICE_UNORDERLY_DEACTIVATED:
                {
                    EPGE_DBG(("[%s] DEVICE_UNORDERLY_DEACTIVATED event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"DEVICE_UNORDERLY_DEACTIVATED", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_TIMER_EXPIRED:
                {
                    EPGE_DBG(("[%s] TIMER_EXPIRED event", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"TIMER_EXPIRED", (UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_SOFTWARE_DOWNLOAD:
                {
                    EPGE_DBG(("[%s] ccpm  error", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"SOFTWARE_DOWNLOAD",(UBYTE*)"NOT_OK");
                }
                break;
            case ITV_EXIT_REASON_EPG_REQUEST:
                {
                    EPGE_DBG(("[%s] UI UX EPG request to exit itv app ", __FUNCTION__));
                    NotifyEvoJvmStatus((UBYTE*)"EPG_REQUEST_TO_EXIT_APP",(UBYTE*)"NOT_OK");
                }
                break;

            default :
                {
                    EPGE_DBG(("[%s] default case", __FUNCTION__));
                }
            break;
        }
    }
}

static void MapExitReasonEventToExitReasonString(
    _in_ ITV_EXIT_REASON_CODE event, _out_ UBYTE **itv_ext_reason_str)
{
    if(itv_ext_reason_str != NULL)
    {
        switch (event)
        {
            case ITV_EXIT_REASON_REMINDER:
                *itv_ext_reason_str = (UBYTE*)ITV_EXIT_REASON_STRING_REMINDER;
                break;

            case ITV_EXIT_REASON_AUTO_STANDBY_WARNING:
                *itv_ext_reason_str = (UBYTE*)ITV_EXIT_REASON_STRING_AUTO_STANDBY_WARNING;
                break;

            case ITV_EXIT_REASON_SIGNAL_LOSS:
                *itv_ext_reason_str = (UBYTE*) ITV_EXIT_REASON_STRING_SIGNAL_LOSS;
                break;

            case ITV_EXIT_REASON_CARD_STATUS:
                *itv_ext_reason_str = (UBYTE*) ITV_EXIT_REASON_STRING_CARD_STATUS;
                break;

            case ITV_EXIT_REASON_NO_WIFI_ACCESS_POINT_DATA:
                *itv_ext_reason_str = (UBYTE*) ITV_EXIT_REASON_STRING_NO_WIFI_ACCESS_POINT_DATA;
                break;

            case ITV_EXIT_REASON_SI_MONITORING_TIMER_EXPIRED:
                *itv_ext_reason_str = (UBYTE*) ITV_EXIT_REASON_STRING_SI_MONITORING_TIMER_EXPIRED;
                break;

            case ITV_EXIT_REASON_OVER_AIR_MSG:
                *itv_ext_reason_str = (UBYTE*)ITV_EXIT_REASON_STRING_OVER_AIR_MSG;
                break;

            case ITV_EXIT_REASON_VIEWING_PROBLEM:
                *itv_ext_reason_str = (UBYTE*)ITV_EXIT_REASON_STRING_VIEWING_PROBLEM;
                break;

            case ITV_EXIT_REASON_RTN_NEW:
                *itv_ext_reason_str = (UBYTE*)ITV_EXIT_REASON_STRING_CUSTOMER_INFO_NEW;
                break;

            case ITV_EXIT_REASON_RTN_CHANGED:
                *itv_ext_reason_str = (UBYTE*)ITV_EXIT_REASON_STRING_CUSTOMER_INFO_CHANGED;
                break;

            default :
                EPGE_ERROR_DBG(("Invalid ITV exit reason event : [%d]", event));
                break;
        }
    }
}

static BOOLEAN IsTuneRequired (void)
{
    /*
    * If the service tuned by the app is pure interactive service, then on exit the application has to tune back to the service present in the backstack
    * If the service tuned by the app is enhanced interactive, then the application should be updated with the app tuned url. Tune is not required.
    */
    SERVICE_TYPE service_type = 0;
    LOCATOR service_locator = {0};
    BOOLEAN tune_reqd = FALSE;
    USHORT  ch_no = 0;

    if (f_itv_app_tune_url != NULL)
    {
        /*
        * If the service tuned by the app is Non EPG Service (pure interactive service or with no LCN),
        * then on exit the application has to tune back to the service present in the backstack.
        *
        * If the service tuned by the app is enhanced interactive,
        * then the application should be updated with the app tuned url. Tune is not required.
        */
        STREAMSTATE_GetCurrentLiveLocator(&service_locator);
        APIServiceType(&service_locator.loc.srv_ref, &service_type);
        APIServiceRefToPseudoCh(&service_locator.loc.srv_ref, &ch_no, BAT);
        if (service_type == SRVC_TYPE_PURE_INTERACTIVE || ch_no == 0)
        {
            ResetItvAppTuneUrl();
            tune_reqd = TRUE;
            EPGE_DBG(("IsTuneRequired : service is pure interactive "));
        }
    }
    else
    {
        tune_reqd = FALSE;
    }
    EPGE_DBG(("IsTuneRequired : tune_reqd [%d] ",tune_reqd));
    return tune_reqd;
}

static void NotifyEvoJvmStatus(UBYTE *payload, UBYTE *status)
{
    STATUS ret_status = NOT_OK;
    /* Exit the MCHAI engine & then notify to cmaf with intent result, since there is a significant delay involved
       for CMAF to hide mchai and till that time all timers, alarms are active in mchai engine which is not expected.
       when alarms are fired in that duration, mchai exception occurs in loop and leads to middleware process crash.
     */
    ret_status = ENGAPIAppStateHideAppFDR(payload, status);
    EPGE_DBG(("ENGAPIAppStateHideAppFDR returned status:%d ",ret_status));
}

static void NotifyEvoJvmStatusWithUrl(UBYTE **url)
{
    UBYTE* json_str_local = NULL;
    if ( url != NULL && *url != NULL )
    {
        EPGE_DBG(("NotifyEvoJvmStatusWithUrl ptr:%p (url:%s)\n", *url, *url));
        json_str_local =  (UBYTE*)APIMalloc(strlen((const char*)*url) + CMAF_INTENT_RESPONSE_LENGTH);
        if ( json_str_local != NULL )
        {
           APISprintf(0, json_str_local, (UBYTE*)"{\"action\":\"BACK_KEY\",\"status\":\"OK\",\"uri\":\"%s\"}", *url);
           NotifyEvoJvmStatus((UBYTE*)json_str_local,NULL);
           EPGE_DBG(("NotifyEvoJvmStatusWithUrl status payload(json_str_local:%s)\n", (const char*)json_str_local));
#if defined(ENABLE_CMAF_LOGS)
           syslog(LOG_INFO, "app_state NotifyEvoJvmStatusWithUrl payload(json_str_local:%s)\n", (const char*)json_str_local);
#endif /* ENABLE_CMAF_LOGS */

           /* Free the url as soon as it is consumed */
           APIFree(json_str_local);
           json_str_local = NULL;
        }
        APIFree(*url);
        *url = NULL;
    }

}


STATUS ENGAPIAppStateExecuteInteractiveApp(UBYTE *url)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIAppStateExecuteInteractiveApp"));
    if(NULL != url)
    {

        if (f_interactive_app_url != NULL)
        {
            APIFree(f_interactive_app_url);
            f_interactive_app_url = NULL;
        }

        if( (f_interactive_app_url = (UBYTE*)APIMalloc(strlen((char *)url)+1)) != NULL)
        {
             strcpy ((char *)f_interactive_app_url, (char *)url);
#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
             BrowserEvent_Exit();
             status = OK;
#endif
        }
        else
        {
            EPGE_ERROR_DBG(("Malloc failed: Size[ %d ]", strlen((char *)url)+1 ));
        }

    }
    else
    {
        EPGE_ERROR_DBG(("URL is Empty"));
    }
    EPGE_EXIT_DBG(("ENGAPIAppStateExecuteInteractiveApp"));
    return status;
}
static void ResetItvAppTuneUrl(void)
{
    if (f_itv_app_tune_url != NULL)
    {
        APIFree(f_itv_app_tune_url);
        f_itv_app_tune_url = NULL;
    }
}

void ENGAPIUpdateItvAppTuneUrl(UBYTE *url)
{
    ULONG url_length = 0;
    if ( url != NULL )
    {
        url_length = strlen((const char *)url)+1;
        ResetItvAppTuneUrl();
        EPGE_DBG((" updating with dvb uri[%s] length[%d]",url, url_length));

        if( (f_itv_app_tune_url = (UBYTE*)APIMalloc(url_length)) != NULL)
        {
             strncpy ((char *)f_itv_app_tune_url, (char *)url, url_length);
        }
        else
        {
            EPGE_ERROR_DBG(("Malloc failed: Size[ %d ]", url_length ));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("url param null error"));
    }
}

#endif
