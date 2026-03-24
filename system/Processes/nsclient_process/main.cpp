/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS NS Client Process
*  Task/Module Name    :
*  File Name           :  main.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>

#if !defined(ENABLE_ANDROID_SUPPORT) && !defined(BUILD_UNIT_TEST)
#include <QtCore/qcoreapplication.h>
#endif

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "apiipc.h"
#include "apidev.h"
#include "process.h"
#include "tms_msg_target_ids.h"
#include "ns.h"
#include "clienteventlistener.h"

#ifdef ENABLE_ANDROID_SUPPORT
#include <jni.h>
#include "middleWareUtil.h"
#include "ns_android.h"
#else
#include "adaptor_bridge.h"
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
extern "C"{
extern void APIProcessSetPrivilege(char *tagname);}
#endif
#ifdef FEATURE_ANALYTICS_LOGGER
#include "crashlogger.h"
#endif
/*****************************************************************************
 Defines
 ****************************************************************************/
#define NSCLIENT_PROCESS_SEGMENT_NAME   (const char*)"NSCLIENT"

#define NSCLIENT_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#ifndef ENABLE_LP64_SUPPORT_HACK
#define NSCLIENT_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_NSCLIENT_segment, x);} while(0)   /**<  Macro for Param logging */
#define NSCLIENT_DBG_INFO(x)      do {DIAG_LOG_INFO(g_NSCLIENT_segment, x);} while(0)     /**<  Macro for Info logging */
#define NSCLIENT_DBG_WARN(x)      do {DIAG_LOG_WARN(g_NSCLIENT_segment, x);} while(0)     /**<  Macro for warning logging */
#define NSCLIENT_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_NSCLIENT_segment, x);} while(0)    /**<  Macro for error logging */
#define NSCLIENT_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_NSCLIENT_segment, x);} while(0)    /**<  Macro for fatal error logging */
#define NSCLIENT_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_NSCLIENT_segment) /**< Macro for function entry logging */
#define NSCLIENT_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_NSCLIENT_segment, x);} while(0)   /**<  Macro for return value logging */
#define NSCLIENT_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_NSCLIENT_segment, x);} while(0)  /**< Macro for function exit logging */
#else
#define NSCLIENT_DBG_PARAM(x)     //printf x   /**<  Macro for Param logging */
#define NSCLIENT_DBG_INFO(x)      //printf x
#define NSCLIENT_DBG_WARN(x)      //printf x
#define NSCLIENT_DBG_ERROR(x)     //printf x
#define NSCLIENT_DBG_FATAL(x)     //printf x
#define NSCLIENT_DBG_FN_ENTRY(x)  //printf (x)
#define NSCLIENT_DBG_RETURN(x)    //printf x
#define NSCLIENT_DBG_FN_EXIT(x)   //do {DIAG_LOG_FN_EXIT(g_NSCLIENT_segment, x);} while(0)  /**< Macro for function exit logging */
#endif

/*****************************************************************************
 Global Variables
 ****************************************************************************/
volatile sig_atomic_t fatal_error_in_progress = 0;

/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_NSCLIENT_segment;

extern "C" void NSEventsListener_CB(void *, uint32_t,  uint32_t);
/*****************************************************************************
 Static Variables
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE    f_nsclient_app_st_handle;
static NS_MSG_EVENT_LISTENER_H signal_lock_hndl = {0};
static NS_MSG_EVENT_LISTENER_H signal_lost_hndl = {0};

/*******************************************************************************
 *  Function Name : NSEventsListener_CB
 *  Description   : This is the callback that gets invoked from Notification
 *                  services module when event of interested registered through
 *                  APINSRegsiterEventListener() occurs from MW.
 *
 *  Parameters    : [in] event_msg - event payload. Refer NS_EVENT_NOTIFY_PAYLOAD
 *                  [in] msg_size - event payload size.
 *                  [in] prv_data - private data passed during
 *                                  APINSRegsiterEventListener().
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void NSEventsListener_CB(void        *event_msg,
                                uint32_t    msg_size,
                                uint32_t    prv_data)
{
    NS_EVENT_NOTIFY_PAYLOAD *event = (NS_EVENT_NOTIFY_PAYLOAD *)event_msg;

    NSCLIENT_DBG_FN_ENTRY("NSEventsListener_CB");

    NSCLIENT_DBG_INFO(("##############################################################"));
    NSCLIENT_DBG_INFO(("Function ID => 0x%X", event->function_id));
    NSCLIENT_DBG_INFO(("Message buffer => %s", event->buffer));
    NSCLIENT_DBG_INFO(("Private data => 0x%X", prv_data));
    NSCLIENT_DBG_INFO(("Message buffer size => %u", event->buffer_size));

#ifdef ENABLE_ANDROID_SUPPORT
    NSANDROID_SendMsgToCATIS((unsigned int)event->function_id,(void *)event->buffer, (unsigned int)event->buffer_size);
#else
    switch(event->function_id)
    {
        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST Received"));
            Notify_Presentation_Status((char *)"SIGNAL_LOST", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK Received"));
            Notify_Presentation_Status((char *)"SIGNAL_LOCKED", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST Received."));
            if(event->buffer && (event->buffer_size <= sizeof(event->buffer)))
            {
                Notify_BroadcastData_Status("LTV_SERVICE", (char*)(event->buffer));
            }
            else
            {
                NSCLIENT_DBG_ERROR(("Invalid Service List Status !!!"));
                Notify_BroadcastData_Status("LTV_SERVICE", "TIME_OUT");
            }
            break;

        case TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO Received"));
            if(event->buffer && (event->buffer_size <= sizeof(event->buffer)))
            {
                Notify_BroadcastData_Status("LTV_SERVICE_LOGO", (char*)(event->buffer));
            }
            break;

        case TMS_MSG_TARGET_ID_TDT_UPDATE:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_TDT_UPDATE Received"));
            Notify_TdtUpdate_Status((char *)"TDT_UPDATED");
            break;

        case TMS_MSG_TARGET_ID_TOT_UPDATE:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_TOT_UPDATE Received"));
            Notify_TotUpdate_Status( *( (int*)(event->buffer) ) );
            break;

        case TMS_MSG_TARGET_ID_RECORD_STOPPED:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_RECORD_STOPPED Received"));
            /*reason feild is not received for STOPPED case.
            Might be required for other record status notifications*/
            Notify_Record_Status("RECORD_STOPPED", "NOT_SPECIFIED", (char*)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE Received "));
            /* buffer will have 'CA-OSD number' in string format */
            Notify_CA_Status("CA_CODE", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED Received "));
            Notify_CA_System_Status("CA_SYSTEM", "PVR_AUTHORIZATION_MODIFIED", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_DEVICE_HDCP_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_DEVICE_HDCP_STATUS Received "));
            /* buffer will have 'HDCP-OSD number' in string format */
            Notify_DeviceInfo_Status("HDCP_CODE", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_DEVICE_PING_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_DEVICE_PING_STATUS Received "));
            /* buffer will have 'ping request status' in string format */
            Notify_Ping_Status((char *)"PING_STATUS", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK Received "));
            /* buffer will contain conflict initiator in json */
            Notify_Conflict_Status("CONFLICT_IMMINENT_DISK", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER Received "));
            /* buffer will contain list of conflicting items in json */
            Notify_Conflict_Status("CONFLICT_IMMINENT_TUNER", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE Recieved"));
            /*buffer will contain url of the available application*/
            Notify_Interactive_Status("APP_AVAILABLE",(char*) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS Received "));
            Notify_MediaGateway_Status((char*)"MGW_CLIENT_DRM_STATUS", (char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS Received "));
            Notify_MediaGateway_Status((char*)"MGW_CLIENT_PROXIMITY_STATUS", (char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_MGW_STATUS_CONNECTED:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_MGW_STATUS_CONNECTED Received "));
            Notify_MediaGateway_Status("MGW_CONNECTED", (char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_MGW_STATUS_DISCONNECTED:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_MGW_STATUS_DISCONNECTED Received "));
            Notify_MediaGateway_Status((char *)"MGW_DISCONNECTED", (char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_WIFI_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_WIFI_STATUS Received "));
            Notify_Wifi_Status((char *)(event->buffer));
            break;

#if defined(ALIGN_WITH_OVP) || defined (FEATURE_HMC_NWMGR_SUPPORTED)
        case TMS_MSG_TARGET_ID_NETWORK_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_NETWORK_STATUS Received "));
            Notify_Network_Status((char *)(event->buffer));
            break;
#endif
#ifdef ALIGN_WITH_OVP
        case TMS_MSG_TARGET_ID_NWM_STATE_UPDATE:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_NWM_STATE_UPDATE Received "));
            Notify_nwm_state_Update((char *)(event->buffer));
            break;
#endif
        case TMS_MSG_TARGET_ID_AUTO_STANDBY_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_AUTO_STANDBY_EVENTS Received "));
            Notify_AutoStandby_Status((char *)(event->buffer));
            break;
#ifdef FEATURE_AUTO_STANDBY_REBOOT
        case TMS_MSG_TARGET_ID_CE_SCHEDULE_REBOOT_CONFIRMATION:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_CE_SCHEDULE_REBOOT_CONFIRMATION Received: buffer[%s]", event->buffer));
            Notify_CE_ScheduleReboot_Status((char *)(event->buffer));
            break;
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

        case TMS_MSG_TARGET_ID_DOWNLOAD_SNOOZE_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_DOWNLOAD_SNOOZE_STATUS Received "));
            Notify_Snooze_Status((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_BLUETOOTH_PAIRING_STATUS_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BLUETOOTH_PAIRING_STATUS_EVENTS Received "));
            Notify_Bluetooth_Status((char *)"PAIRING_STATUS", (char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS Received "));
            Notify_Bluetooth_Status((char *)"DEVICE_DETAILS", (char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_BLUETOOTH_SCANNING_STATUS_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BLUETOOTH_SCANNING_STATUS_EVENTS Received "));
            Notify_Bluetooth_Status((char *)"SCANNING_STATUS", (char *)(event->buffer));
            break;
        case TMS_MSG_TARGET_ID_BLUETOOTH_CONNECTION_STATUS_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BLUETOOTH_CONNECTION_STATUS_EVENTS Received "));
            Notify_Bluetooth_Status((char *)"CONNECTION_STATUS", (char *)(event->buffer));
            break;
        case TMS_MSG_TARGET_ID_BLUETOOTH_DISCONNECTION_STATUS_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BLUETOOTH_DISCONNECTION_STATUS_EVENTS Received "));
            Notify_Bluetooth_Status((char *)"DISCONNECTION_STATUS", (char *)(event->buffer));
            break;
        case TMS_MSG_TARGET_ID_BLUETOOTH_REMOVE_STATUS_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BLUETOOTH_REMOVE_STATUS_EVENTS Received "));
            Notify_Bluetooth_Status((char *)"REMOVE_STATUS", (char *)(event->buffer));
            break;
        case TMS_MSG_TARGET_ID_BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS Received "));
            Notify_Bluetooth_Status((char *)"AUTO_CONNECTION_REQUEST", (char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_RCU_OTA_STATUS_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_RCU_OTA_STATUS_EVENTS Received buff: [%s]",event->buffer));
            Notify_Rcu_Ota_Info_Changed((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_SIGNAL_QUALITY_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_SIGNAL_QUALITY_STATUS Received "));
            Notify_SignalQuality_Status((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_SIGNAL_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_SIGNAL_STATUS Received"));
            Notify_Signal_Status((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_MGW_STATUS_NVRAM_RESET:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_MGW_STATUS_NVRAM_RESET Received"));
            Notify_MediaGateway_SystemState((char *)"MGW_NVRAM_RESET_INPROGRESS");
            break;

        case TMS_MSG_TARGET_ID_MGW_STATUS_HDD_FORMAT:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_MGW_STATUS_HDD_FORMAT Received"));
            Notify_MediaGateway_SystemState((char *)"MGW_HDD_FORMAT_INPROGRESS");
            break;
#ifdef FEATURE_THERMAL_SHUTDOWN
        case TMS_MSG_TARGET_ID_THERMAL_STATE:
            NSCLIENT_DBG_INFO(("Event TMS_MSG_TARGET_ID_THERMAL_STATE Received"));
            Notify_Device_Thermal_State((char *)(event->buffer));
            break;
#endif
#ifdef FEATURE_XTV_TWO_STEP_INIT
        case TMS_MSG_TARGET_ID_SYSTEM_STATE:
            NSCLIENT_DBG_INFO(("Event TMS_MSG_TARGET_ID_SYSTEM_STATE Received"));
            Notify_System_State((char *)(event->buffer));
            break;
#endif
#if defined(FEATURE_PLUGGABLE_DEVICE) && defined(FEATURE_USB_XTVLITE)
        case TMS_MSG_TARGET_ID_DEVICE_CONNECTION_STATUS:
            NSCLIENT_DBG_INFO(("Event TMS_MSG_TARGET_ID_DISK_CONNECTION_STATUS Received"));
            Notify_Device_Connection_Status((char *)(event->buffer));
        break;

        case TMS_MSG_TARGET_ID_DISK_STATUS:
            NSCLIENT_DBG_INFO(("Event TMS_MSG_TARGET_ID_DISK_STATUS Received"));
            Notify_Storage_Device_Status((char *)(event->buffer));
            break;
#endif

        case TMS_MSG_TARGET_ID_SE_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_SE_STATUS Received"));
            Notify_SE_Status("SE_STATUS", (char *)(event->buffer));
            break;
        case TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT:
            NSCLIENT_DBG_INFO(("Event TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT Received"));
            Notify_Settings_Change_status((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT:
            NSCLIENT_DBG_INFO(("Event TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT Received"));
            Notify_Settings_Initialized_Notify((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_REMINDER:
            NSCLIENT_DBG_INFO(("Event TMS_MSG_TARGET_ID_REMINDER Received"));
            Notify_Reminder_Event((char *)(event->buffer));
            break;

#ifdef FEATURE_BMAIL
        case TMS_MSG_TARGET_ID_BMAIL_STATUS:
             NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BMAIL_STATUS Received"));
             Notify_Bmail_Status((char *)(event->buffer));
             break;
#endif
#ifdef FEATURE_DCSS_REPROGRAMMING
        case TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS Received"));
            Notify_Dcss_Reprogram_Status((char *)(event->buffer));
            break;
#endif
#ifdef FEATURE_NETWORK_SCAN
        case TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE Received"));
            Notify_Network_Scan_State((char *)(event->buffer));
            break;
#endif

        case TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX Received"));
            Notify_CA_System_Status("CA_SYSTEM", "CA_CARD_CONFIG_MODIFIED", (char *) (event->buffer));
            break;

        case TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED:
           NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED Received"));
           Notify_CA_System_Status("CA_SYSTEM", "CA_CARD_PERSONAL_BIT_MODIFIED", (char *) (event->buffer));
           break;

        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM Received buf[%s]", event->buffer));
            Notify_New_Program_Status((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_PROVISION_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_PROVISION_STATUS Received buf[%s]", event->buffer));
            Notify_Provision_Status((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED Received: buffer[%s]", event->buffer));
            Notify_Customer_Info_Changed((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_BATTERY_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_BATTERY_STATUS Received: buffer[%s]", event->buffer));
            Notify_Battery_Status_Changed((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK Received"));
            Notify_Tune_To_Brodcaster_Network((char *)"TUNE_TO_BAT");
            break;

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
        case TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS Received: buffer[%s]", event->buffer));
            Notify_QR_Code_Response((char *)(event->buffer));
            break;
#endif /*ENABLE_GENERIC_QR_CODE_ENCODE*/

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
        case TMS_MSG_TARGET_ID_WATERMARK_EVENTS:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_WATERMARK_EVENTS Received: buffer[%s]", event->buffer));
            Notify_Watermark_Event((char *)(event->buffer));
            break;
#endif

        case TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED Received: buffer[%s]", event->buffer));
            Notify_VWS_Event_Changed((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED Received: buffer[%s]", event->buffer));
            Notify_Commercial_Icon_Info_Changed((char *)(event->buffer));
            break;

        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_TRANSIENT_SIGNAL_LOST:
            NSCLIENT_DBG_INFO(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS_TRANSIENT_SIGNAL_LOST Received: buffer[%s]", event->buffer));
            Notify_Transient_Signal_Status((char *)(event->buffer));
            break;

        default:
            NSCLIENT_DBG_ERROR(("Unknown Event 0x%X Received", event->function_id));
            break;
    }
#endif

    NSCLIENT_DBG_INFO(("##############################################################"));

    NSCLIENT_DBG_FN_EXIT(0);
    return;
}



/*******************************************************************************
 *  Function Name : NSClientProc_Run
 *  Description   : Init & Run the nscleint application. This will call once the RUN
 *                  event got from STARTUP process. The IPC clients to communicate
 *                  with MW process are created at this stage
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS NSClientProc_Run(void)
{
    NSCLIENT_DBG_FN_ENTRY("NSClientProc_Run");

    NSCLIENT_DBG_INFO(("[%s:%d:%s] - NSCLIENT: NSClientProc_Run is Started",
                       __FILE__, __LINE__, __FUNCTION__));

    RegisterForNSNotifications();

    NSCLIENT_DBG_FN_EXIT(SYSTEMUTIL_STATUS_OK);
    return SYSTEMUTIL_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : NSClientProc_Stop
 *  Description   : Close the all the client connection in nsclient process
 *                  First close all the Middleware client connection and at the
 *                  end close the STARTUP process client connection
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS NSClientProc_Stop(void)
{
    NS_STATUS   status = NS_STATUS_FAILURE;

    NSCLIENT_DBG_FN_ENTRY("NSClientProc_Stop");

    status = APINSUnRegsiterEventListener(signal_lost_hndl);
    if(NS_STATUS_OK != status)
    {
        NSCLIENT_DBG_ERROR(("APINSUnRegsiterEventListener failed, "
                            "status = 0x%X, handle = 0x%X",
                            status, signal_lost_hndl));
    }

    status = APINSUnRegsiterEventListener(signal_lock_hndl);
    if(NS_STATUS_OK != status)
    {
        NSCLIENT_DBG_ERROR(("APINSUnRegsiterEventListener failed, "
                            "status = 0x%X, handle = 0x%X",
                            status, signal_lock_hndl));
    }

    IPCClient_Term(f_nsclient_app_st_handle);

    NSCLIENT_DBG_FN_EXIT(SYSTEMUTIL_STATUS_OK);
    return SYSTEMUTIL_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : NSClientProc_IPCClientRequestHandler
 *  Description   : Request handler to serve a request from startup process.
 *
 *  Parameters    : [in] req_id     - Request ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS NSClientProc_IPCClientRequestHandler(uint32_t req_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    NSCLIENT_DBG_FN_ENTRY("NSClientProc_IPCClientRequestHandler");

    switch(req_id)
    {
        case IPC_PROC_EVENT_INIT:
            NSCLIENT_DBG_INFO(("Got IPC_PROC_EVENT_INIT from STARTUP Process"));
            break;

        case IPC_PROC_EVENT_RUN:
            NSCLIENT_DBG_INFO(("Got IPC_PROC_EVENT_RUN from STARTUP Process"));
            NSClientProc_Run();
            break;

        default:
            break;
    }

    /* Allocate the serialized message object */
    IPCUtil_AllocateMessage(msg, 0, 0);
    *(msg->msg_id) = 0xFF;
    IPCUtil_SerializeInt32(msg, 0);

    NSCLIENT_DBG_FN_EXIT(SYSTEMUTIL_STATUS_OK);
    return SYSTEMUTIL_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : NSClientProc_IPCCLientEventListener
 *  Description   : Event listner register for startup server startup interface
 *                  it will handle the event received from startup process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS NSClientProc_IPCCLientEventListener(uint32_t event_id,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz)
{
    NSCLIENT_DBG_FN_ENTRY("NSClientProc_IPCCLientEventListener");

    switch(event_id)
    {
        case IPC_PROC_EVENT_STOP:
            NSClientProc_Stop();
            NSCLIENT_DBG_INFO(("***** Exiting from NSCLIENT Proc %d ******", event_id));
            _exit(0);
            break;

        default:
            break;
    }

    NSCLIENT_DBG_FN_EXIT(SYSTEMUTIL_STATUS_OK);
    return SYSTEMUTIL_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : NSClientProc_IPCClientInit
 *  Description   : Create a IPC client for startup process startup interface
 *                  read the process config and connect with startup process
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void NSClientProc_IPCClientInit(void)
{
    uint32_t                bufferlen = 0U;
    SYSTEM_STATUS           status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE     cfg_file = SYSTEMCONFIG_HANDLE_INVALID;
    static IPC_CLIENT_INFO  ipc_client_info;

    NSCLIENT_DBG_FN_ENTRY("NSClientProc_IPCClientInit");

    memset((void *)&ipc_client_info, 0, sizeof(IPC_CLIENT_INFO));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            NSCLIENT_DBG_ERROR(("Can't Open %s process configuration file",
                                PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file,
                                             (const char *)NSCLIENT_PROCESS_CONFIG_SECTION_ID,
                                             (const char *)NSCLIENT_PROCESS_NAME_KEY_ID,
                                             &bufferlen,
                                             (char *)ipc_client_info.process_name);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            NSCLIENT_DBG_ERROR(("Can't Read NSCLIENT_PROCESS_NAME process name"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file,
                                             (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
                                             (const char *)STARTUP_PROCESS_NAME_KEY_ID,
                                             &bufferlen,
                                             (char *)ipc_client_info.server_process_name);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            NSCLIENT_DBG_ERROR(("Can't Read MW_PROCESS_NAME process name"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file,
                                             (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
                                             (const char *)STARTUP_PROCESS_INTF_KEY_ID,
                                             &bufferlen,
                                             (char *)ipc_client_info.interface_name);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            NSCLIENT_DBG_ERROR(("Can't Read MW_SERVER_APP_MGR_INTERFACE interface name"));
            break;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            NSCLIENT_DBG_ERROR(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file"));
            break;
        }

        NSCLIENT_DBG_INFO(("ipc_client_info.process_name = %s", ipc_client_info.process_name));
        NSCLIENT_DBG_INFO(("ipc_client_info.server_process_name = %s", ipc_client_info.server_process_name));
        NSCLIENT_DBG_INFO(("ipc_client_info.interface_name = %s", ipc_client_info.interface_name));
        NSCLIENT_DBG_INFO(("ipc_client_info.server_comp_name_index = %d", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (uint32_t)getpid();
        ipc_client_info.req_handler  = NSClientProc_IPCClientRequestHandler;
        ipc_client_info.event_handle = NSClientProc_IPCCLientEventListener;

#ifndef SYSTEMD_SUPPORT
        f_nsclient_app_st_handle = IPCClient_Create(&ipc_client_info);
#endif
        if(f_nsclient_app_st_handle  != -1)
        {
            NSCLIENT_DBG_INFO(("NSClientProc_IPCClientInit: Initialized"));
        }
        else
        {
            NSCLIENT_DBG_ERROR(("NSClientProc_IPCClientInit: Failed"));
        }

    } while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    NSCLIENT_DBG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the nsclient process
 *
 *  Parameters    : command line arguments -
 *                      argc    - Number of argument list
 *                      argv[0] - have the executable name
 *                      argv[1] - have the process name
 *  Changes       :
 *  Returns       : Will run till the execution terminate by MW process
 ******************************************************************************/
#ifndef BUILD_UNIT_TEST
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
extern "C" {
JNIEXPORT jint JNICALL Java_com_cisco_catis_util_NotificationUtil_nativeCiscoNotificationInit
  (JNIEnv *, jobject);
}

JNIEXPORT jint JNICALL Java_com_cisco_catis_util_NotificationUtil_nativeCiscoNotificationInit
  (JNIEnv *env, jobject obj)
#else
int main(int argc, char **argv)
#endif
{
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
    int argc = 5;
    char *argv[] = { "mor_NSCLIENT_EVOLUTION", "NSCLIENT", "NULL", "/NDS/bin", "NULL" };
#endif

#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

#ifdef FEATURE_ANALYTICS_LOGGER
    InstallSignal(NSCLIENT);
#endif
    if(DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if(DIAG_LOG_RegisterTraceSegment(NSCLIENT_PROCESS_SEGMENT_NAME,
                                         (uint32_t)strlen(NSCLIENT_PROCESS_SEGMENT_NAME) + 1U,
                                         NULL,
                                         &g_NSCLIENT_segment) == DIAG_LOG_STATUS_SUCCESS)
        {
            (void)DIAG_LOG_FormatTraceSegment(g_NSCLIENT_segment,
                                              "",
                                              "",
                                              "%p %t %f@%l");
        }
    }

    OSInit();

    IPCUtil_Init((uint8_t *)argv[1]);

    OSEnterCritical();
    NSClientProc_IPCClientInit();
    OSExitCritical();

#ifdef SYSTEMD_SUPPORT
    NSClientProc_Run();
#endif

#ifdef ENABLE_ANDROID_SUPPORT
    for(;;)
    {
        sleep(5000);
    }
#else
    /* QDbus connection are supposed to be made only after QCoreapplication
     * instance has been created and also in the same thread
     */
    QCoreApplication app(argc, argv);
    Adaptor_Init();
    app.exec();

#endif

    return 0;
}
#endif /*BUILD_UNIT_TEST*/

