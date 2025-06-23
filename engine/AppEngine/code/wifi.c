/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Wifi module                                         *
*  File Name           :  wifi.c                                              *
*  Author              :  Kartikay Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of wifi            *
                          operations                                          *
*                                                                             *
*                                                                             *
*******************************************************************************/


/***************************  NOTE  ******************************************
WIFI Feature has been implemented with fully compliant with WIFi
Helper FOS-ICD-061 3.00 specification.Any changes in this spec should also be
taken care while using below file for WiFi feature.
All wifi state are being implmeneted as per this spec.
******************************************************************************/

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT

#include <string.h>

/* System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidev.h"
#include "apicagen.h"
#include "apidld.h"
#include "apigui.h"
#include "apisienq.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "istorage.h"
#include "dvbsim.h"
#include "stream.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "appeng_mutex.h"
#include "wifi.h"
#ifdef FEATURE_WIFI_AP_SUPPORT
#include "wifi_accesspoint.h"
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "netutils.h"
#include "apphmc_nwmgr.h"
#endif
#include "clientdef.h"

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "ipevent.h"
#include "netutils.h"
#include "apphmc_nwmgr.h"
#endif

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottapp.h"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* For Logging */
#include "applog.h"

#define HEX_BASE                            (16)
#define MAX_STB_PROP_DATA_LENGTH            (255)
#define STRING_TO_ULONG(s,p,base)           strtoul(s,p,base)

#if (defined _DEBUG || defined WIN32)
#define EPGE_DBG(params) ENG_WIFI_DBG(params)
#else
#define EPGE_DBG(params)
#endif

#ifdef IVP_WIFI_DEBUG_WITH_PRINTF
#define EPGE_DBG(params) printf("[AppEngine :: %s %d] %s ==> ", __FILE__, __LINE__, __func__); printf params; printf("\n"); fflush(0)
#define EPGE_ERROR_DBG(params) printf("[AppEngine :: %s %d] %s ==> ", __FILE__, __LINE__, __func__); printf params; printf("\n"); fflush(0)
#endif /* IVP_WIFI_DEBUG_WITH_PRINTF */

/* Masks for setting the wifi status flag.*/
typedef enum _WIFI_STATUS_FLAG_MASK
{
    WIFI_STATUS_MASK_NONE                = 0x00,
    WIFI_STATUS_OPERATING_MODE_MASK      = 0x01,
    WIFI_STATUS_WEP_AUTH_MASK            = 0x02,
    WIFI_STATUS_ASCII_ENABLE_MASK        = 0x04,
    WIFI_STATUS_MODE_ENABLE_MASK         = 0x08,
    WIFI_STATUS_IS_ACTIVE_MASK           = 0x10,
    WIFI_STATUS_IS_AUTO_CONNECT_MASK     = 0x20,
    WIFI_STATUS_RF_BAND_5GHZ_MASK        = 0x40,
    WIFI_STATUS_MESH_ROAMING_ENABLE_MASK = 0x80
}WIFI_STATUS_FLAG_MASK;

#define WIFI_RETRY_TIMEOUT_AFTER_SCANNING   (3 * 1000) /* 3 Sec */

/*static variables*/
static WIFI_STATES       f_wifi_state;
static WIFI_DEVICE_POWER_STATE  f_wifi_power_state;
static UBYTE             f_wifi_device_handle;
static BOOLEAN           f_wifi_device_attach_status;
static ULONG             f_ap_connection_timer_id = INVALID_TIMER_ID;
static CLIENT_WIFI_CONNECTION_CONFIG f_ap_connect_retries;

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static BOOLEAN f_auto_switch_disabled = FALSE;
static WIFI_AUTOSWITCH_STATES f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_DISABLED;
static VALID_AP_ENTRIES f_valid_ap_entries[EPGE_NV_WIFI_INFO_COUNT] = {0};
static LONG f_pending_access_points_to_be_tried = 0;
static LONG f_no_of_auto_switch_access_points=0;
static LONG f_ap_to_try_on_auto_switch_exhaust = 0;
static LONG f_persistent_ind_of_dropped_ap = INVALID_INDEX;
static BOOLEAN f_is_auto_switch_applicable = FALSE;
static BOOLEAN f_user_requested_action = FALSE;
static ULONG   f_mesh_roaming_timer_id = INVALID_TIMER_ID;
#endif


static ENG_WIFI_CONNECTION_INFO f_ap_connection_info;
static BOOLEAN f_is_wifi_device_configured;
static ENG_WIFI_DEVICE_CAPS f_dev_capabilities;
#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN
static COUNTRY_CODE f_wifi_country_code = {0};
#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */
static BOOLEAN f_wifi_in_use;
/*Write AP details to NVRAM, only when connect request is from user*/
static BOOLEAN f_wifi_is_req_from_user = FALSE;
/* To know mesh roaming status update request is in progress or not. */
static BOOLEAN f_roaming_status_update_inprogress = FALSE;

#ifdef FEATURE_WIFI_AP_SUPPORT
ENG_WIFI_DEVICE_INFO g_eng_wifi_device_info[NUM_WIFI_DEVICES_SUPPORTED] = {0};
#endif

/*Wifi status notification callback*/
static NotifyWifiStatusCallBack f_notifyWifiStatusHandler = NULL;
static NotifyWifiStatusCallBack f_notifyTMSWifiStatusHandler = NULL;

static void NotifyWifiStatus(_in_ ULONG device_handle, _in_ ULONG event_type,
    _in_ ULONG event_status);
static void StartConnectionRetryTimer(_in_ ULONG time_out);
static void StopConnectionRetryTimer(void);
static STATUS DoWifiConnectionRetryOnTimerExpire(_in_ TAG user_data);
static STATUS RetryAccessPointConnection(_in_ UBYTE device_handle);
static STATUS PersistConnectedAccessPointInfo(void);
static STATUS MapAPConnectionInfoToPersistentInfo(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info);
static STATUS InitConnectionRetriesClientConfiguration(void);
static STATUS AbortWifiCurrentOperation(UBYTE device_handle);
static STATUS ConfigureAndInitialiseWifiDevice(UBYTE device_handle, UBYTE operating_mode, UBYTE roaming_status);
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static STATUS HandleBridgeWifiInterfaceModification(void);
#endif

#ifdef FEATURE_AMS
static void LogWifiAction(_in_ AMS_ACTION_ID ams_action_ID, _in_ AMS_WIFI_ACTION_TYPE wifi_action_type);
#endif
#if (defined _DEBUG  || defined WIN32)
static void PrintPersistentInfo(WIFI_PERSISTENT_INFO wifi_persistent_info);
static void PrintConnectionInfo(WIFI_CONNECTION_INFO *wifi_connection_info);
#endif  /*(defined _DEBUG  || defined WIN32) */
static STATUS SetPersistentWifiInfoUsingIndex(WIFI_PERSISTENT_INFO *wifi_persistent_info, USHORT wifi_info_index);
static STATUS GetPersistentWifiInfoUsingIndex(WIFI_PERSISTENT_INFO *wifi_persistent_info, USHORT wifi_info_index);
static STATUS GetPersistentWiFiIndexUsingMac(_in_ UBYTE *accesspoint_mac, _out_ USHORT *wifi_info_index, UBYTE *auto_connect_enabled);
static STATUS GetPreferedBootupAccessPoint(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info, _in_ LONG *new_index);
static STATUS GetPersistentWifiFreeSlot(USHORT *wifi_info_index);
static STATUS GetActiveWifiInfoIndex(USHORT *wifi_info_index);
static STATUS CompareMac(const UBYTE *mac1, const UBYTE *mac2);
static void ResetPersistentActiveWifiState(void);
static STATUS ResetPersistentWifiInfo(USHORT wifi_info_index);
static STATUS GetWifiInfoAndIndexUsingMac(UBYTE *accesspoint_mac, WIFI_PERSISTENT_INFO *wifi_info, USHORT *wifi_info_index);
static STATUS ManagePersistentWifiInfoList(USHORT wifi_info_ind);
static void SetWiFiDownloadParams(_in_ NVRAM_WIFI_INFO *wifi_info);
static STATUS GetConnectedWifiAPBandInfo(_in_ UBYTE device_handle,_in_out_ WIFI_GET_AP_BAND_INFO *ap_info);
static STATUS ConfigureDeviceRoamingStatus(_in_ UBYTE device_handle,_in_ WIFI_INTERFACE_CONFIG_EX * interface_config);
static STATUS PersistMeshRoamingStatus(void);
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static STATUS HandleAutoSwitchForBootup(UBYTE device_handle);
static STATUS ConnectToAccessPointForAutoSwitch(UBYTE wifi_device_handle, LONG persisted_ap_ind);
static STATUS PopulateAPListForAutoSwitch(WIFI_SCAN_INFO_EX* wifi_scan_info_ex, ULONG scan_count);
static void SortPreferredAccessPointsBySignalStrength(VALID_AP_ENTRIES* ap_list, ULONG no_of_entries);
static void AutoSwitchScanCompletedHandler(BOOLEAN* start_retry_timer,
                                               BOOLEAN* notify_event_to_app);
static void AutoSwitchConnectionSuccessHandler(BOOLEAN* start_retry_timer,
                                                                BOOLEAN* notify_event_to_app);
static void AutoSwitchConnectionDropHandler(BOOLEAN* start_retry_timer,
                                                           BOOLEAN* notify_event_to_app);
static void AutoSwitchConnectionTimeoutHandler(BOOLEAN* start_retry_timer,
                                                               BOOLEAN* notify_event_to_app);
static void AutoSwitchScanTimeoutHandler(BOOLEAN* start_retry_timer,
                                                      BOOLEAN* notify_event_to_app);
static void AutoSwitchEventHandler(WIFI_EVENT_TYPE event_type,
                                                    UBYTE event_desc,
                                                   BOOLEAN* start_retry_timer,
                                                   BOOLEAN* notify_event_to_app);
static void HandleScanCompletedStatus(UBYTE wifi_device_handle);
static void ResetAutoSwitchData(void);
static STATUS ConnectToPersistedAccessPoint(UBYTE wifi_device_handle, LONG persisted_ap_ind);
static STATUS ParsePersistedAPListforAutoSwitch(BOOLEAN* is_last_connected_AP_preferred,
                                                               LONG* persisted_ind_of_last_connected_AP,
                                                               ULONG* no_of_preferred_APs,
                                                               LONG* no_of_non_preferred_APs);
static STATUS HandleAutoSwitchOnConnectionDrop(UBYTE device_handle, BOOLEAN* start_retry_timer,
                                                            BOOLEAN* notify_event_to_app);
static STATUS GetPersistentIndOfPreferredApExceptGiven(LONG* persistent_ind, LONG ind_to_exclude);
static STATUS CheckIsAutoSwitchApplicable(BOOLEAN* is_auto_switch_applicable);
static STATUS InitiateScanForAutoSwitch(void);
static void UpdateAutoSwitchApplicabilityStatus(void);
static void StartMeshRoamingTimer(_in_ ULONG time_out);
static void StopMeshRoamingTimer(void);
static STATUS DoWifiAutoSwitchOnTimerExpire(_in_ TAG user_data);

/*****************************************************************************************
Add the auto switch handler for events like SCAN_COMPLETED, COONECTION_ESTABLISHED...
specific to event groups like SCAN, CONNECTION etc..
******************************************************************************************/
static WIFI_AUTO_SWITCH_HANDLER f_auto_switch_handlers[WIFI_EVENT_TYPE_MAX][WIFI_NO_OF_EVENT_DESCRIPTION_MAX] =
                                                            {   {{ WIFI_EVENT_DESC_DEV_SCAN_COMPLETED,     AutoSwitchScanCompletedHandler},
                                                                 { WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT,       AutoSwitchScanTimeoutHandler}},

                                                                {{ WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED, AutoSwitchConnectionSuccessHandler},
                                                                 { WIFI_EVENT_DESC_AP_CONNECT_DROPPED,     AutoSwitchConnectionDropHandler},
                                                                 { WIFI_EVENT_DESC_AP_CONNECT_TIMEOUT,     AutoSwitchConnectionTimeoutHandler}}
                                                            };
#endif

void ENGAPIWifiRegisterStatusHandler(
    _in_ NotifyWifiStatusCallBack wifiStatusHandler)
{
    WIFI_MODULE_LOCK;

    EPGE_DBG(("ENGAPIWifiRegisterStatusHandler WifiStatusHandler = 0x%x",
              wifiStatusHandler));
    f_notifyWifiStatusHandler = wifiStatusHandler;

    WIFI_MODULE_UNLOCK;
}

void ENGAPIWifiRegisterTMSStatusHandler(_in_ NotifyWifiStatusCallBack wifiStatusHandler)
{
    WIFI_MODULE_LOCK;

    EPGE_DBG(("ENGAPIWifiRegisterTMSStatusHandler WifiStatusHandler = 0x%x",
              wifiStatusHandler));
    f_notifyTMSWifiStatusHandler = wifiStatusHandler;

    WIFI_MODULE_UNLOCK;
}

/*Configure Wifi Device*/
STATUS ENGAPIWifiConfigureDevice(_in_ UBYTE device_handle,
    _in_ WIFI_INTERFACE_CONFIG * interface_config)
{
    STATUS  status = ERROR;
    WIFI_SET_PARAM  wifi_set_param = { 0 };

    WIFI_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIWifiConfigureDevice"));
    EPGE_DBG(("ENGAPIWifiConfigureDevice::device_handle %u", device_handle));
    if (NULL != interface_config)
    {
        if(f_is_wifi_device_configured && (f_ap_connection_info.operating_mode == interface_config->operating_mode))
        {
            /*Returning success in case of device is already configured*/
            WIFI_MODULE_UNLOCK;
            return OK;
        }

#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN
        if(OK == WIFI_GetWifiRegulatoryDomain(&interface_config->regulatory_domain))
#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */
        {
            wifi_set_param.interface_config = interface_config;
            status = APIWifiSetParam(device_handle, WIFI_SET_PARAM_INTERFACE_CONFIGURATION,
                                &wifi_set_param);
            if (OK == status)
            {
                f_is_wifi_device_configured = TRUE;
                f_ap_connection_info.operating_mode = interface_config->operating_mode;
            }
        }
    }
    EPGE_DBG(("ENGAPIWifiConfigureDevice::f_ap_connection_info.operating_mode [%d] status %d",
        f_ap_connection_info.operating_mode, status));
    EPGE_EXIT_DBG(("ENGAPIWifiConfigureDevice"));

    WIFI_MODULE_UNLOCK;
    return status;
}

/*Get power mode of connected wifi device*/
UBYTE ENGAPIWifiGetPowerMode(void)
{
    EPGE_DBG(("ENGAPIWifiGetPowerMode f_wifi_power_state = %d",
              f_wifi_power_state));
    return ((f_wifi_power_state==WIFI_POWER_MODE_ON) ? WIFI_POWER_MODE_ON : WIFI_POWER_MODE_OFF);
}

/*Setting power mode*/
STATUS ENGAPIWifiSetPowerMode(_in_ UBYTE device_handle, _in_ UBYTE *power_state)
{
    STATUS  status = ERROR;
    WIFI_SET_PARAM  wifi_set_param = {0};
    WIFI_INTERFACE_CONFIG  interface_config = {0};
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    USHORT wifi_info_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIWifiSetPowerMode"));
    if (NULL == power_state)
    {
        goto Exit;
    }

    WIFI_MODULE_LOCK;
    EPGE_DBG(("ENGAPIWifiSetPowerMode::device_handle %d f_wifi_power_state = %d \
              power_state=%d", device_handle, f_wifi_power_state, *power_state));

    if (f_wifi_power_state == *power_state)
    {
        status = WIFI_DEVICE_SAME_POWER_STATE;
#ifdef ENABLE_WIFI_DEFER_RESET
        ENGAPIWifiResetParam(device_handle);
#endif
        WIFI_MODULE_UNLOCK;
        goto Exit;
    }
    if ((WIFI_POWER_MODE_OFF == *power_state) && (f_wifi_state != WIFI_STATE_IDLE))
    {
         /* Check if any ongoing scan or any connection is established.
           If yes abort the scan and disconnect to the access point */
           status = AbortWifiCurrentOperation(device_handle);
    }
    if ((WIFI_POWER_MODE_ON == *power_state)&& (!f_is_wifi_device_configured))
    {
        /*Configure the device before settting power mode ON, if device is not configured.
        In case of MASTER mode, valid operating mode need to be set.*/
        if (WIFI_OPERATING_MODE_MANAGED == f_ap_connection_info.operating_mode)
        {
            /*Set Null to regulatory domain in case of managed mode */
            memset(interface_config.regulatory_domain, 0x00,
                   WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
        }
        /* In case of master mode we need to fill the valid domain */
        interface_config.operating_mode = f_ap_connection_info.operating_mode;
        status = ENGAPIWifiConfigureDevice(device_handle, &interface_config);
    }
    if (WIFI_STATE_IDLE == f_wifi_state)
    {
        wifi_set_param.power_state = power_state;
        status = APIWifiSetParam(device_handle, WIFI_SET_PARAM_POWER_MODE, &wifi_set_param);
        EPGE_DBG(("APIWifiSetParam status %d power_state = %d", status,
        *power_state));
    }
    if (OK == status)
    {
        f_wifi_power_state = *power_state;
        if (WIFI_POWER_MODE_OFF == f_wifi_power_state)
        {
            /*While powering off, configure device should be false*/
            f_is_wifi_device_configured = FALSE;
        }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        else
        {
            UpdateAutoSwitchApplicabilityStatus();
        }
#endif
        f_ap_connection_info.wifi_enable = (UBYTE)((WIFI_POWER_MODE_ON == f_wifi_power_state)?TRUE:FALSE);
        /* If the power request is not from user, dont update NVRAM */
        if (TRUE == f_wifi_is_req_from_user)
        {
            if(GetActiveWifiInfoIndex(&wifi_info_index) != OK)
            {
                EPGE_ERROR_DBG(("GetActiveWifiInfoIndex failed to get acive wifi from persistent store"));
                /* Continuing with 0th Index */
            }
            status = GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index);
            /* Power mode need to be set in NVRAM even if it has default values */
            if ((status == OK) || (DEFAULT_WIFI_PERSISTENT_INFO == status))
            {
               wifi_persistent_info.wifi_enable = f_ap_connection_info.wifi_enable;
               status = SetPersistentWifiInfoUsingIndex( &wifi_persistent_info,wifi_info_index);
               if (OK == status)
               {
                   f_wifi_is_req_from_user = FALSE;
               }
            }
        }

    }

  WIFI_MODULE_UNLOCK;

  Exit:
    EPGE_DBG(("ENGAPIWifiSetPowerMode:: f_wifi_power_state [%d] return status %d",
                f_wifi_power_state, status));
    EPGE_EXIT_DBG(("ENGAPIWifiSetPowerMode"));
    return status;
}

/*scan request*/
STATUS ENGAPIWifiStartScan(_in_ UBYTE device_handle, _in_ ULONG scan_time_out)
{
    STATUS  status = ERROR;
    WIFI_OPERATION_PARAM  wifi_op_param = { 0 };
    WIFI_SCAN_REQ_INFO  req_info = { 0 };
    BOOLEAN is_connected_scan = FALSE;
    BOOLEAN is_connection_dropped = FALSE;

    WIFI_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIWifiStartScan"));

    EPGE_DBG(("ENGAPIWifiStartScan::device_handle %d scan_time_out %d f_dev_capabilities.features 0x%X f_wifi_state 0x%X",
              device_handle, scan_time_out,f_dev_capabilities.features,f_wifi_state));
    /*Check if any connection is established and scan request comes,then
      first disconnect to access point and do scan*/
    if (WIFI_STATE_IDLE != f_wifi_state)
    {
        if ((f_wifi_state == WIFI_STATE_CONNECTED) && (f_dev_capabilities.features & WIFI_FEATURE_SCAN_CONNECTED))
        {
            is_connected_scan = TRUE;
        }
        else
        {
            if ((f_wifi_state == WIFI_STATE_CONNECTING) || (f_wifi_state == WIFI_STATE_CONNECTION_DROP))
            {
                is_connection_dropped = TRUE;
            }
            status = AbortWifiCurrentOperation(device_handle);
        }
    }
    /*Since Wifi helper supports scanning of access points while connection is already established
            So allow scan in idle or connected state.*/
    if ((WIFI_STATE_IDLE == f_wifi_state) || is_connected_scan)
    {
        req_info.time_out_value = scan_time_out;
        wifi_op_param.scan_request_info = &req_info;
        status = APIWifiPerformOperation(device_handle, WIFI_OPERATION_START_SCAN, &wifi_op_param);
        if (OK == status)
        {
            if (is_connected_scan)
            {
                f_wifi_state = WIFI_STATE_CONNECTED_SCANNING;
            }
            else if (is_connection_dropped)
            {
                f_wifi_state = WIFI_STATE_CONNECTION_DROP_SCANNING;
            }
            else
            {
                f_wifi_state = WIFI_STATE_SCANNING;
            }
        }
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        else
        {
            /*
             * If there is a failure in the scanning then HMC should move to offline state
             * if HMC state is undefined and preference is WIFI
             */
            EPGE_DBG(("Case: WIFI_OPERATION_START_SCAN failed"));
            ENGAPIHmcNwmgrWifiConnectionFailed();
         }
#endif
    }
    EPGE_DBG(("ENGAPIWifiStartScan::f_wifi_state [%d] status %d",f_wifi_state,status));

    EPGE_EXIT_DBG(("ENGAPIWifiStartScan"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*abort scan*/
STATUS ENGAPIWifiAbortScan(_in_ UBYTE device_handle)
{
    STATUS  status = ERROR;

    WIFI_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIWifiAbortScan"));

    EPGE_DBG(("ENGAPIWifiAbortScan:: device_handle %d", device_handle));
    /* As scanning can be aborted only in WIFI_STATE_SCANNING or WIFI_STATE_CONNECTED_SCANNING
       or WIFI_STATE_CONNECTION_DROP_SCANNING state so we need this check. */
    if ((WIFI_STATE_SCANNING == f_wifi_state) || (WIFI_STATE_CONNECTED_SCANNING == f_wifi_state)
        || (WIFI_STATE_CONNECTION_DROP_SCANNING == f_wifi_state))
    {
        status = APIWifiPerformOperation(device_handle, WIFI_OPERATION_CANCEL_SCAN, NULL);
        if (OK == status)
        {
            if (WIFI_STATE_CONNECTED_SCANNING == f_wifi_state)
            {
                f_wifi_state = WIFI_STATE_CONNECTED;
            }
            else if (WIFI_STATE_CONNECTION_DROP_SCANNING == f_wifi_state)
            {
                f_wifi_state = WIFI_STATE_CONNECTION_DROP;

                /* Start the retry timer if scanning aborted */
                StartConnectionRetryTimer(f_ap_connect_retries.time_out);
            }
            else
            {
                f_wifi_state = WIFI_STATE_IDLE;
            }
        }
    }
    EPGE_DBG(("ENGAPIWifiAbortScant f_wifi_state [%d] return status %d",
            f_wifi_state, status));

    EPGE_EXIT_DBG(("ENGAPIWifiAbortScant"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Get no of scanned access points */
STATUS ENGAPIWifiGetScanResultCount(_in_ UBYTE device_handle, _out_ ULONG * scan_count)
{
    STATUS  status = ERROR;
    WIFI_GET_PARAM  wifi_get_param = {0, };

    WIFI_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIWifiGetScanResultCount"));

    EPGE_DBG(("ENGAPIWifiGetScanResultCount::device_handle %d", device_handle));
    /* Get scan results and result count can called in any state apart from WPS reg. */
    if ((NULL != scan_count) && (WIFI_STATE_WPS_REGISTRATING != f_wifi_state))
    {
        wifi_get_param.num_scan_entries = scan_count;
        status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT, &wifi_get_param);
    }
    else
    {
        EPGE_DBG(("ERROR!! GetScanResultCount called during WIFI_STATE_WPS_REGISTRATING"));
    }
    EPGE_DBG(("ENGAPIWifiGetScanResultCount status %d, scan_count[%d] ",
              status, *scan_count));

    EPGE_EXIT_DBG(("ENGAPIWifiGetScanResultCount"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*
** This function gets the operating band information i.e 2.4/5GHz
** of the Access point to which the STB is currently connected.
** Input : device handle and mac address of the AP
** [out] Band information 0 => 2.4Ghz :: 1 => 5Ghz
*/
static STATUS GetConnectedWifiAPBandInfo(_in_ UBYTE device_handle,_in_out_ WIFI_GET_AP_BAND_INFO *ap_info)
{
    STATUS  status = ERROR;
    WIFI_GET_PARAM  wifi_get_param = {0};
    WIFI_GET_PARAM wifi_connected_ap = {0};
    WIFI_AP ap_mac_ssid = {0};

    WIFI_MODULE_LOCK;

    EPGE_ENTRY_DBG(("GetConnectedWifiAPBandInfo"));

    EPGE_DBG(("GetConnectedWifiAPBandInfo::device_handle %d", device_handle));

    if (NULL != ap_info)
    {
        wifi_get_param.ap_band_info = ap_info;
        if((TRUE == Client_GetDefaultWifiAPBssidCheckAllowedStatus())&& (f_ap_connection_info.mesh_roaming_enabled == TRUE))
        {
            /*
            ** In case of roaming enabled, we need to get the connected
            ** AP details from driver as NVRAM may have stale data.
            */
            wifi_connected_ap.connected_ap = &ap_mac_ssid;
            memset_s(wifi_get_param.ap_band_info->mac_addr,WIFI_MAC_ADDR_MAX_LENGTH,0x0,WIFI_MAC_ADDR_MAX_LENGTH);
            status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_CONNECTED_AP_SSID_AND_MAC, &wifi_connected_ap);
            memcpy_s(wifi_get_param.ap_band_info->mac_addr ,WIFI_MAC_ADDR_MAX_LENGTH,wifi_connected_ap.connected_ap->mac_address,WIFI_MAC_ADDR_MAX_LENGTH);
        }
        status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_AP_BAND_INFO, &wifi_get_param);
        EPGE_DBG(("GetConnectedWifiAPBandInfo status %d  band[%d]", status,(ap_info->band_info)));
    }

    EPGE_EXIT_DBG(("GetConnectedWifiAPBandInfo"));
    WIFI_MODULE_UNLOCK;
    return status;
}
STATUS ENGAPIWifiGetScanResult(_in_ UBYTE device_handle, _in_out_ WIFI_SCAN_INFO_EX *wifi_scan_info)
{
    STATUS  status = ERROR;
    WIFI_GET_PARAM  wifi_get_param = {0, };

    WIFI_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIWifiGetScanResult"));

    EPGE_DBG(("ENGAPIWifiGetScanResult::device_handle %d", device_handle));
    /* Get scan results and result count can called in any state apart from WPS reg. */
    if ((NULL != wifi_scan_info) && (WIFI_STATE_WPS_REGISTRATING != f_wifi_state))
    {
        wifi_get_param.scan_info = wifi_scan_info;
        status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_SCAN_RESULT_EX, &wifi_get_param);
    }
    else
    {
        EPGE_DBG(("ERROR!! ENGAPIWifiGetScanResult called during WIFI_STATE_WPS_REGISTRATING"));
    }
    EPGE_DBG(("ENGAPIWifiGetScanResult status %d", status));

    EPGE_EXIT_DBG(("ENGAPIWifiGetScanResult"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Connect to access point*/
STATUS ENGAPIWifiConnectToAccessPoint(_in_ UBYTE device_handle,
    _in_ WIFI_CONNECTION_INFO *wifi_connection_info, _in_ UBYTE connection_type)
{
    STATUS  status = ERROR;
    WIFI_OPERATION_PARAM  wifi_op_param = {0, };

    EPGE_ENTRY_DBG(("ENGAPIWifiConnectToAccessPoint"));

    EPGE_DBG(("ENGAPIWifiConnectToAccessPoint:: f_wifi_state = %d device_handle %d f_wifi_in_use = %d", f_wifi_state, device_handle, f_wifi_in_use));
    if ((NULL == wifi_connection_info) || (TRUE != f_wifi_in_use))
    {
        return status;
    }
#if (defined _DEBUG  || defined WIN32)
    PrintConnectionInfo(wifi_connection_info);
#endif

    WIFI_MODULE_LOCK;

    if (WIFI_STATE_IDLE != f_wifi_state)
    {   /*Before attempting connection It should check the current state.
        According to WiFi helper specification, helper takes any connect request
        from upper layer only when it is in IDLE state.
        If there is any ongoing Scan/Connection/WPS registration, first abort them,
        then make a try for fresh connect.*/
        status = AbortWifiCurrentOperation(device_handle);
    }
    if (WIFI_STATE_IDLE == f_wifi_state)
    {
        wifi_op_param.connection_info = wifi_connection_info;
        status = APIWifiPerformOperation(device_handle, WIFI_OPERATION_CONNECT, &wifi_op_param);
        if (OK == status)
        {
            f_wifi_state = WIFI_STATE_CONNECTING;
            /* Fill connection info in to static structure.
               Used to set persistent memory */
            memcpy(&f_ap_connection_info.connection_info, wifi_connection_info,
                   sizeof(WIFI_CONNECTION_INFO));
            f_ap_connection_info.connection_type = connection_type;
        }
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        else
        {
            /*
             * If there is a failure in the wifi connect then HMC should move to offline state
             * if HMC state is undefined and preference is WIFI
             */
            EPGE_DBG(("Case: WIFI_OPERATION_CONNECT failed"));
            ENGAPIHmcNwmgrWifiConnectionFailed();
         }
#endif
    }
    EPGE_DBG(("ENGAPIWifiConnectToAccessPoint status %d f_wifi_state = %d ",
              status, f_wifi_state));
    if (OK == status)
    {
        /*Triggered from user/application layer - As this is ENGAPI call*/
        f_wifi_is_req_from_user = TRUE;
    }

    EPGE_EXIT_DBG(("ENGAPIWifiConnectToAccessPoint"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Disconnect to access point*/
STATUS ENGAPIWifiDisconnectFromAccessPoint(_in_ UBYTE device_handle)
{
    STATUS  status = ERROR;

    WIFI_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIWifiDisconnectFromAccessPoint"));

    EPGE_DBG(("ENGAPIWifiDisconnectFromAccessPoint::device_handle %d",
              device_handle));

    if (INVALID_TIMER_ID != f_ap_connection_timer_id)
    {
        StopConnectionRetryTimer();
    }
    /*Disconnet can be call only in connecting/connected/connection drop state.*/
    if ((WIFI_STATE_CONNECTING == f_wifi_state)||(WIFI_STATE_CONNECTED == f_wifi_state)
        || (WIFI_STATE_CONNECTION_DROP == f_wifi_state) || (WIFI_STATE_CONNECTED_SCANNING == f_wifi_state)
        || (WIFI_STATE_CONNECTION_DROP_SCANNING == f_wifi_state))
    {
        status = APIWifiPerformOperation(device_handle, WIFI_OPERATION_DISCONNECT, NULL);

        SYSTEM_ToggleFrontPanelLED(FEATURE_ID_WI_FI, WIFI_STATE_CONNECTION_DROP);

        /*Do not check status in case of disconnecting.Update wifi state as idle*/
        f_wifi_state = WIFI_STATE_IDLE;
    }
    EPGE_DBG(("ENGAPIWifiDisconnectFromAccessPoint f_wifi_state [%d] status %d",
            f_wifi_state, status));

    EPGE_EXIT_DBG(("ENGAPIWifiDisconnectFromAccessPoint"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Initaite WPS registration*/
STATUS ENGAPIWifiInitiateWpsRegistration(_in_ UBYTE device_handle,
    _in_ WIFI_WPS_REGISTER_INFO * wps_register_info)
{
    STATUS   status = ERROR;
    WIFI_OPERATION_PARAM  wifi_op_param = {0, };

    EPGE_ENTRY_DBG(("ENGAPIWifiInitiateWpsRegistration"));

    EPGE_DBG(("ENGAPIWifiInitiateWpsRegistration::device_handle %d",
              device_handle));
    if (NULL == wps_register_info)
    {
        return status;
    }
    WIFI_MODULE_LOCK;
    if (f_wifi_state != WIFI_STATE_IDLE)
    {
        status = AbortWifiCurrentOperation(device_handle);
    }
    if (WIFI_STATE_IDLE == f_wifi_state)
    {
        wifi_op_param.register_info = wps_register_info;
        status = APIWifiPerformOperation(device_handle, WIFI_OPERATION_START_WPS_REGISTRATION,
            &wifi_op_param);
        if (OK == status)
        {
            f_wifi_state = WIFI_STATE_WPS_REGISTRATING;
        }
    }
    EPGE_DBG(("ENGAPIWifiInitiateWpsRegistration status %d f_wifi_state = %d",
              status, f_wifi_state));

    EPGE_EXIT_DBG(("ENGAPIWifiInitiateWpsRegistration"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/* Generate WPS password */
STATUS ENGAPIWifiGetWpsGeneratedPassword(_in_ UBYTE device_handle,
    _out_ UBYTE * device_passwd)
{
    STATUS  status = ERROR;
    WIFI_GET_PARAM  wifi_get_param = { 0 };

    EPGE_ENTRY_DBG(("ENGAPIWifiGetWpsGeneratedPassword"));

    if (NULL == device_passwd)
    {
        return status;
    }
    WIFI_MODULE_LOCK;
    if (WIFI_STATE_IDLE != f_wifi_state)
    {
        status = AbortWifiCurrentOperation(device_handle);
    }
    if (WIFI_STATE_IDLE == f_wifi_state)
    {
        wifi_get_param.device_pwd = device_passwd;
        status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_WPS_GENERATED_PASSWORD, &wifi_get_param);
    }
    EPGE_DBG(("ENGAPIWifiGetWpsGeneratedPassword status %d", status));

    EPGE_EXIT_DBG(("ENGAPIWifiGetWpsGeneratedPassword"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Cancel WPS registration*/
STATUS ENGAPIWifiCancelWpsRegistration(_in_ UBYTE device_handle)
{
    STATUS  status = ERROR;

    WIFI_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIWifiCancelWpsRegistration"));

    EPGE_DBG(("ENGAPIWifiCancelWpsRegistration::device_handle %d",
              device_handle));

    if (WIFI_STATE_WPS_REGISTRATING == f_wifi_state)
    {
        status = APIWifiPerformOperation(device_handle, WIFI_OPERATION_CANCEL_WPS_REGISTRATION, NULL);
        if (OK == status)
        {
            f_wifi_state = WIFI_STATE_IDLE;
        }
    }
    EPGE_DBG(("ENGAPIWifiCancelWpsRegistration f_wifi_state [%d] status %d",
                f_wifi_state, status));

    EPGE_EXIT_DBG(("ENGAPIWifiCancelWpsRegistration"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Get WiFi presistent info*/
STATUS ENGAPIWifiGetPersistentInfo(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info, _in_ USHORT wifi_info_index)
{
    STATUS  status = ERROR;

    WIFI_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIWifiGetPersistentInfo"));

    if ((NULL != wifi_persistent_info) &&
         (wifi_info_index < EPGE_NV_WIFI_INFO_COUNT) )
    {
        status = GetPersistentWifiInfoUsingIndex(wifi_persistent_info,wifi_info_index);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIWifiGetPersistentInfo: Invalid parameter"));
    }
    EPGE_DBG(("ENGAPIWifiGetPersistentInfo status %d", status));

    EPGE_EXIT_DBG(("ENGAPIWifiGetPersistentInfo"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Set WiFi presistent info*/
STATUS ENGAPIWifiSetPersistentInfo(_in_ WIFI_PERSISTENT_INFO *wifi_persistent_info, _in_ USHORT wifi_info_index)
{
    STATUS  status = ERROR;

    WIFI_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIWifiSetPersistentInfo"));

    if ((NULL != wifi_persistent_info) &&
         (wifi_info_index < EPGE_NV_WIFI_INFO_COUNT) )
    {
        status = SetPersistentWifiInfoUsingIndex(wifi_persistent_info,wifi_info_index);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIWifiSetPersistentInfo: Invalid parameter"));
    }
    EPGE_DBG(("ENGAPIWifiSetPersistentInfo status %d", status));

    EPGE_EXIT_DBG(("ENGAPIWifiSetPersistentInfo"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Get access point info*/
STATUS ENGAPIWifiGetAccessPointInfo(_in_ UBYTE device_handle,
    _in_out_ WIFI_GET_AP_INFO_EX * wifi_ap_info)
{
    STATUS  status = ERROR;
    WIFI_GET_PARAM  wifi_get_param = { 0 };
    UBYTE signal_strength = 0;
    WIFI_GET_PARAM  wifi_connected_ap = { 0 };
    WIFI_AP ap_info  = { 0 };
    WIFI_CONNECTION_INFO_EX connected_ap_info_ex = { 0 };

    WIFI_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIWifiGetAccessPointInfo"));

    if (NULL != wifi_ap_info)
    {
        if (Client_GetWifiAPInfoWithoutMacDependency() == FALSE)
        {
            EPGE_DBG(("Client_GetWifiAPInfoWithoutMacDependency disabled"));

            wifi_get_param.ap_information_ex = wifi_ap_info;

            if((TRUE == Client_GetDefaultWifiAPBssidCheckAllowedStatus())&& (f_ap_connection_info.mesh_roaming_enabled == TRUE))
            {
                /*
                ** In case of roaming enabled, we need to get the connected
                ** AP details from driver as NVRAM may have stale data.
                */
                wifi_connected_ap.connected_ap = &ap_info;
                memset_s(wifi_get_param.ap_information_ex->mac_addr,WIFI_MAC_ADDR_MAX_LENGTH,0x0,WIFI_MAC_ADDR_MAX_LENGTH);
                status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_CONNECTED_AP_SSID_AND_MAC, &wifi_connected_ap);
                memcpy_s(wifi_get_param.ap_information_ex->mac_addr,WIFI_MAC_ADDR_MAX_LENGTH,wifi_connected_ap.connected_ap->mac_address,WIFI_MAC_ADDR_MAX_LENGTH);
            }
            status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_AP_INFO_WITH_MAC_EX, &wifi_get_param);
            /* Check if it is the Connected Access Point and if the stored
               AP MAC Address matches with the Application passed MAC Adress*/
            /* ULive01481982 : This logic is to get the dynamic signal strength
               of the connected access point */
            if ((f_wifi_state == WIFI_STATE_CONNECTED) &&
                (device_handle == f_wifi_device_handle) && (status == OK))
            {
               if (((memcmp((void*)wifi_get_param.ap_information_ex->mac_addr,
                          (void*) f_ap_connection_info.connection_info.wifi_ap.mac_address, WIFI_MAC_ADDR_MAX_LENGTH)) == 0))
               {
                    wifi_get_param.signal_strength = &signal_strength;
                    if ((APIWifiGetParam(device_handle, WIFI_GET_PARAM_CONNECTED_AP_SIGNAL_STRENGTH, &wifi_get_param)) == OK)
                    {
                        wifi_ap_info->ap_info_ex.rx_signal_strength = signal_strength;
                    }
               }
            }
        }
        else
        {
            EPGE_DBG(("Client_GetWifiAPInfoWithoutMacDependency enabled"));
            if ((NULL != wifi_ap_info) && (WIFI_STATE_CONNECTED == f_wifi_state))
            {
                memset_s(&connected_ap_info_ex, sizeof(WIFI_CONNECTION_INFO_EX), 0x0, sizeof(WIFI_CONNECTION_INFO_EX));
                wifi_get_param.connected_ap_ex = &connected_ap_info_ex;
                status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_CONNECTED_AP_INFO_EX, &wifi_get_param);

                if (status == OK)
                {
                    wifi_ap_info->ap_info_ex = connected_ap_info_ex.ap_info_ex;
                }
            }
        }
    }
    EPGE_DBG(("ENGAPIWifiGetAccessPointInfo status %d", status));

    EPGE_EXIT_DBG(("ENGAPIWifiGetAccessPointInfo"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Get WPS supported AP credentials*/
STATUS ENGAPIWifiGetWpsAPCredentials(_in_ UBYTE device_handle,
    _out_ WIFI_AP_CREDENTIALS *wps_ap_credentials)
{
    STATUS  status = ERROR;
    WIFI_GET_PARAM  wifi_get_param = { 0 };

    WIFI_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIWifiGetWpsAPCredentials"));

    if ((NULL != wps_ap_credentials) && (WIFI_STATE_IDLE == f_wifi_state))
    {
        wifi_get_param.credentials = wps_ap_credentials;
        status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_WPS_CREDENTIALS, &wifi_get_param);
    }
    EPGE_DBG(("ENGAPIWifiGetWpsAPCredentials status %d", status));

    EPGE_EXIT_DBG(("ENGAPIWifiGetWpsAPCredentials"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Get connected access point information*/
STATUS ENGAPIWifiGetConnectedAPInfo(_in_ UBYTE device_handle,
    _out_ WIFI_AP *connected_ap_info)
{
    STATUS  status = ERROR;
    WIFI_GET_PARAM  wifi_get_param = { 0 };

    WIFI_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIWifiGetConnectedAPInfo"));

    if ((NULL != connected_ap_info) && (WIFI_STATE_CONNECTED == f_wifi_state))
    {
        wifi_get_param.connected_ap = connected_ap_info;
        status = APIWifiGetParam(device_handle, WIFI_GET_PARAM_CONNECTED_AP_SSID_AND_MAC, &wifi_get_param);
    }
    EPGE_DBG(("ENGAPIWifiGetConnectedAPInfo status %d", status));

    EPGE_EXIT_DBG(("ENGAPIWifiGetConnectedAPInfo"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/*Get persistent WPS supported AP credentials*/
STATUS ENGAPIWifiGetAPCredentialsFromPersistentInfo(
    _in_ WIFI_PERSISTENT_INFO *wifi_persistent_info,
    _out_ WIFI_AP_CREDENTIALS *ap_credentials)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIWifiGetAPCredentialsFromPersistentInfo"));

    if ((NULL != wifi_persistent_info) && (NULL != ap_credentials))
    {
        /*Filling ap_credentials from persistent info */
        memcpy(ap_credentials->ap.access_point_name,
               wifi_persistent_info->access_point_name,
               WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy(ap_credentials->ap.mac_address,
               wifi_persistent_info->mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
        ap_credentials->ap_connect.encryption_type =
               wifi_persistent_info->encryption_type;

        switch (wifi_persistent_info->encryption_type)
        {
        case WIFI_ENCRYPTION_NONE:
        case WIFI_ENCRYPTION_UNSUPPORTED:
            break;

        case WIFI_ENCRYPTION_WEP64:
            ap_credentials->ap_connect.encryption.wifi_wep64.auth_alg =
                wifi_persistent_info->wep_auth_alg;
            memcpy(ap_credentials->ap_connect.encryption.wifi_wep64.key,
                   wifi_persistent_info->encryption_key,
                   WIFI_WEP64_KEY_MAX_LENGTH);
            break;

        case WIFI_ENCRYPTION_WEP128:
            ap_credentials->ap_connect.encryption.wifi_wep128.auth_alg =
                wifi_persistent_info->wep_auth_alg;
            memcpy(ap_credentials->ap_connect.encryption.wifi_wep128.key,
                   wifi_persistent_info->encryption_key,
                   WIFI_WEP128_KEY_MAX_LENGTH);
            break;

        case WIFI_ENCRYPTION_WPA:
        case WIFI_ENCRYPTION_WPA2:
        case WIFI_ENCRYPTION_WPA2_MIXED:
            ap_credentials->ap_connect.encryption.wifi_wpa.is_ascii =
                    wifi_persistent_info->ascii_enable;

            if (ap_credentials->ap_connect.encryption.wifi_wpa.is_ascii)
            {
                ap_credentials->ap_connect.encryption.wifi_wpa.wpa_select.
                pass_phrase.length =
                strlen((const char *)wifi_persistent_info->encryption_key);

                memcpy(ap_credentials->ap_connect.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,
                    wifi_persistent_info->encryption_key, WIFI_WPA_ASCII_KEY_MAX_LENGTH);
            }
            else
            {
                memcpy(ap_credentials->ap_connect.encryption.wifi_wpa.wpa_select.pre_shared_key,
                    wifi_persistent_info->encryption_key, WIFI_WPA_KEY_MAX_LENGTH);
            }

            break;
        }
        status = OK;
    }

    EPGE_EXIT_DBG(("ENGAPIWifiGetAPCredentialsFromPersistentInfo status =%d",
                   status));
    return status;
}

/*Get AP Received signal strength*/
USHORT ENGAPIWifiGetAPSignalStrength(_in_ AP_SIG_STRENGTH_TYPE sig_strength_type)
{
    USHORT signal_strength = 0;

    EPGE_ENTRY_DBG(("ENGAPIWifiGetAPSignalStrength"));
    if (sig_strength_type == WIFI_MAX_SIG_STRENGTH)
    {
        signal_strength = WIFI_AP_SIGNAL_STRENGTH_MAX_VALUE;
    }
    else
    {
        signal_strength = WIFI_AP_SIGNAL_STRENGTH_MIN_VALUE;
    }
    EPGE_DBG(("ENGAPIWifiGetAPSignalStrength sig_strength_type = %d signal_strength = %d",sig_strength_type, signal_strength));

    EPGE_EXIT_DBG(("ENGAPIWifiGetAPSignalStrength"));
    return signal_strength;
}

/*Get timeout for given wifi operation*/
ULONG ENGAPIWifiGetTimeOutValues(_in_ WIFI_TIME_OUT_TYPES time_out_type)
{
    STATUS status = ERROR;
    CLIENT_WIFI_TIMEOUT_CONFIG timeout_config = {0};
    ULONG retval = 0;

    timeout_config.timeout_type = time_out_type;
    /*Client call to get Timeout values */
    status = CLIENT_GetWifiTimeOutValues(&timeout_config);
    if (OK == status)
    {
        retval = timeout_config.timeout;
    }
    return retval;
}

/*Gives the status of wifi connection */
BOOLEAN ENGAPIWifiIsConnected(void)
{
    return ((WIFI_STATE_CONNECTED == f_wifi_state)?TRUE : FALSE);
}

/*Gives the wifi state */
WIFI_STATES ENGAPIWifiGetWifiState(void)
{
    return f_wifi_state;
}

UBYTE ENGAPIWifiGetWifiDeviceHandle(void)
{
    return f_wifi_device_handle;
}


UBYTE ENGAPIWifiGetOperatingMode(void)
{
    return f_ap_connection_info.operating_mode;
}

STATUS ENGAPIWifiGetWifiRegulatoryDomain(_out_ UBYTE * wifi_domain)
{
    STATUS status = ERROR;
#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN

    if (f_is_wifi_device_configured)
    {
        status = WIFI_GetWifiRegulatoryDomain(wifi_domain);
    }
    EPGE_DBG(("ENGAPIWifiGetWifiRegulatoryDomain f_is_wifi_device_configured = %d status = %d", f_is_wifi_device_configured, status));
#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */

    return (status);
}

STATUS ENGAPIWifiGetCountryCode(_out_ COUNTRY_CODE * country_code)
{
    STATUS status = ERROR;
#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN

    if ((NULL != country_code) && (f_is_wifi_device_configured) && (f_wifi_country_code.country[0] != 0))
    {
        memcpy(country_code,&f_wifi_country_code, sizeof(COUNTRY_CODE));
        status = OK;
    }
    EPGE_DBG(("ENGAPIWifiGetCountryCode f_is_wifi_device_configured = %d country_code.country = [%c %c %c] status = %d", f_is_wifi_device_configured, country_code->country[0], country_code->country[1], country_code->country[2], status));
#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */

    return (status);
}

void ENGAPIWifiSetMode(BOOLEAN in_use)
{
    f_wifi_in_use = in_use;
}

BOOLEAN ENGAPIWifiGetMode(void)
{
    return f_wifi_in_use;
}

/* This funtion gets active wifi info */
STATUS ENGAPIGetActiveWifiInfo(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info)
{
    USHORT idx = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetActiveWifiInfo"));

    if(NULL != wifi_persistent_info)
    {
        if(EPGE_NV_WIFI_INFO_COUNT > 1)
        {
            for(idx = 0; idx < EPGE_NV_WIFI_INFO_COUNT; idx++)
            {
#ifndef SAFEC_LIB_SUPPORT
                memset(&wifi_persistent_info,0,sizeof(WIFI_PERSISTENT_INFO));
#else
                if(EOK != memzero_s(wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO)))
                {
                    EPGE_ERROR_DBG(("ENGAPIGetActiveWifiInfo : memset_s failure.."));
                    break;
                }
#endif
                if (OK != GetPersistentWifiInfoUsingIndex(wifi_persistent_info,idx))
                {
                    EPGE_ERROR_DBG(("ENGAPIGetActiveWifiInfo : Persistent value retrival failure.."));
                    break;
                }

                if(wifi_persistent_info->is_active == TRUE)
                {
                    status = OK;
                    break;
                }
            }
        }
        else /* legacy projects where EPGE_NV_WIFI_INFO_COUNT is set to 1 */
        {
            status = GetPersistentWifiInfoUsingIndex(wifi_persistent_info,0);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGetActiveWifiInfo. NULL Input"));
    }

    EPGE_EXIT_DBG(("ENGAPIGetActiveWifiInfo"));
    return status;
}

/* This is to reset wifi info of given MAC */
STATUS ENGAPIWifiResetPersistentInfo(_in_ UBYTE *accesspoint_mac,_out_ BOOLEAN *is_active)
{
    USHORT wifi_info_index = 0;
    STATUS status = OK;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    WIFI_PERSISTENT_INFO wifi_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIWifiResetPersistentInfo"));
    do
    {
        if( (accesspoint_mac == NULL) || (is_active == NULL) )
        {
            EPGE_ERROR_DBG(("ENGAPIWifiResetPersistentInfo. NULL Input"));
            status = ERROR;
            break;
        }

        *is_active = FALSE;
        if( EPGE_NV_WIFI_INFO_COUNT == 1 )/* only one wifi info stored in NVRAM */
        {
            /* Reset  wifi info */
            *is_active = TRUE; /* Since it is single wifi info managed it is default active one */
            if(ERROR == ResetPersistentWifiInfo(wifi_info_index))
            {
                EPGE_ERROR_DBG(("ENGAPIWifiResetPersistentInfo : ResetPersistentWifiInfo failure.."));
                status =  ERROR;
            }
        }
        else if( EPGE_NV_WIFI_INFO_COUNT > 1 ) /* if there are more than one entry */
        {
            if (ERROR == GetWifiInfoAndIndexUsingMac(accesspoint_mac,&wifi_info,&wifi_info_index))
            {
                EPGE_ERROR_DBG(("ENGAPIWifiResetPersistentInfo : Persistent value retrival failure for given mac.."));
                status = ERROR;
                break;
            }
            else  if (OK != ManagePersistentWifiInfoList(wifi_info_index) )
            {
                EPGE_ERROR_DBG(("ENGAPIWifiResetPersistentInfo : ManagePersistentWifiInfoList failure.."));
                status = ERROR;
                break;
            }
            /* If the current deleted wifi AP was active then Set the wifi enable state to  0th Index */
            if( wifi_info.is_active == TRUE )
            {
                *is_active = TRUE;
                wifi_info_index = 0;/* Get the first index wifi info and update current wifi enable state */
#ifndef SAFEC_LIB_SUPPORT
                memset(&wifi_persistent_info,0,sizeof(WIFI_PERSISTENT_INFO));
#else
                if(EOK != memzero_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO)))
                {
                    EPGE_ERROR_DBG(("ENGAPIWifiResetPersistentInfo : memset_s failure.."));
                    status = ERROR;
                    break;
                }
#endif
                if (ERROR == GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index))
                {
                    EPGE_ERROR_DBG(("ENGAPIWifiResetPersistentInfo : Persistent value retrival failure.."));
                    status = ERROR;
                    break;
                }
                else if ((wifi_persistent_info.wifi_enable != wifi_info.wifi_enable) ||
                        (wifi_persistent_info.mesh_roaming_enabled != wifi_info.mesh_roaming_enabled))
                {
                    wifi_persistent_info.wifi_enable = wifi_info.wifi_enable;
                    wifi_persistent_info.mesh_roaming_enabled = wifi_info.mesh_roaming_enabled;
                    if (ERROR == SetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index))
                    {
                        EPGE_ERROR_DBG(("ENGAPIWifiResetPersistentInfo: SetPersistentWifiInfoUsingIndex failed\n"));
                        status = ERROR;
                        break;
                    }
                }
            }
        }
    }
    while(0);

    EPGE_EXIT_DBG(("ENGAPIWifiResetPersistentInfo"));
    return status;
}

/* Function to set the user preference of selecting the input
Access point as auto connect.That means in case of auto switch use cases
the particular AP will be considered for connection.*/
STATUS ENGAPIWifiUpdateAPSettings( _in_ WIFI_AP_SETTINGS_INFO *wifi_ap_info)
{

    USHORT wifi_info_index = 0;
    STATUS  status = ERROR;
    WIFI_PERSISTENT_INFO  wifi_info = {{0}};

    WIFI_MODULE_LOCK;

    do
    {
        if((NULL == wifi_ap_info) || (NULL == wifi_ap_info->mac_address))
        {
            EPGE_ERROR_DBG(("ENGAPIWifiUpdateAPSettings  input is NULL"));
            break;
        }

        if(OK != GetWifiInfoAndIndexUsingMac(wifi_ap_info->mac_address, &wifi_info, &wifi_info_index))
        {
            EPGE_ERROR_DBG(("ENGAPIWifiUpdateAPSettings  failed to get the WIFI AP details"));
            break;
        }
        /* This is to avoid storing of same user preference  in NVRAM*/
        else if(wifi_ap_info->is_auto_connect == wifi_info.auto_connect_enabled)
        {
            status = OK;
            EPGE_DBG(("ENGAPIWifiUpdateAPSettings user preference of auto connect already stored !!!"));
            break;
        }
        else
        {
            wifi_info.auto_connect_enabled = wifi_ap_info->is_auto_connect;
            status = SetPersistentWifiInfoUsingIndex( &wifi_info,wifi_info_index);
        }
    }
    while(FALSE);

    EPGE_EXIT_DBG(("ENGAPIWifiUpdateAPSettings"));
    WIFI_MODULE_UNLOCK;
    return status;
}

/**********************************************************************************
 * Description      : Provides the status if autoswitch allowed or not
 *
 *
 * Input Parameter  : None
 * Output Parameter : None
 * Return Value:    : TRUE if auto switch allowed, FALSE otherwise
 *
 **********************************************************************************/
BOOLEAN ENGAPIWifiIsAutoSwitchAllowed(void)
{
    BOOLEAN is_auto_switch_allowed = FALSE;
    BOOLEAN is_autoswitch_allowed_as_per_app_status = FALSE;

    STATUS  status = ERROR;

    EPGE_DBG(("ENGAPIWifiIsAutoSwitchAllowed : Entry..!!"));

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    /*******************************************************************************
        On the following conditions Autoswitch shall not be allowed.

       1. When Third party app is active.

       2. When user is in screens from which new APs shall be connected or removed.

    ********************************************************************************/

    status = CheckIsAutoSwitchApplicable(&is_autoswitch_allowed_as_per_app_status);

    WIFI_MODULE_LOCK;

    if ((WIFI_AUTO_SWITCH_STATE_DISABLED != f_auto_switch_state) &&
        (TRUE == is_autoswitch_allowed_as_per_app_status))
    {
        is_auto_switch_allowed = TRUE;
    }

    WIFI_MODULE_UNLOCK;
#endif

    EPGE_DBG(("ENGAPIWifiIsAutoSwitchAllowed : is_auto_switch_allowed %d", is_auto_switch_allowed));
    EPGE_DBG(("ENGAPIWifiIsAutoSwitchAllowed : Exit..!!"));
    return is_auto_switch_allowed;
}


/**********************************************************************************
 * Description      : Provides the auto switch applicability status
 *
 *                    As per requirement, auto switch is applicable based on
 *                    certain conditions of the Access points in NVRAM
 *
 *                    Following are the cases in which auto switch is not applicable
 *                    ***************************************************************
 *                    1. If last connected AP is preferred and there is only one
 *                       preferred AP in the NVRAM
 *
 *                    2. If last connected AP is non-preferred and there is no
 *                       preferred AP in the NVRAM
 *
 *                    3. Not able to find last successfully connected AP
 *                    ***************************************************************

 * Input Parameter  : None
 * Output Parameter : None
 * Return Value:    : TRUE if auto switch applicable, FALSE otherwise
 *
 **********************************************************************************/
BOOLEAN ENGAPIWifiGetAutoSwitchApplicabilityStatus(void)
{
    BOOLEAN is_auto_switch_applicable = FALSE;
    EPGE_DBG(("ENGAPIWifiGetAutoSwitchApplicabilityStatus : Entry..!!"));

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    WIFI_MODULE_LOCK;
    if (WIFI_POWER_MODE_ON == f_wifi_power_state)
    {
        is_auto_switch_applicable = f_is_auto_switch_applicable;
    }
    WIFI_MODULE_UNLOCK;
#endif

    EPGE_DBG(("ENGAPIWifiGetAutoSwitchApplicabilityStatus : is_auto_switch_applicable %d", is_auto_switch_applicable));
    EPGE_DBG(("ENGAPIWifiGetAutoSwitchApplicabilityStatus : Exit..!!"));
    return is_auto_switch_applicable;
}

BOOLEAN ENGAPIWifiIsAutoSwitchInProgress(void)
{
    BOOLEAN is_auto_switch_in_progress = FALSE;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    WIFI_MODULE_LOCK;
    EPGE_DBG(("ENGAPIWifiIsAutoSwitchInProgress : wifi_pwr_st %d AutoSwitch_applicable %d AutoSwitch_state %d ",
    f_wifi_power_state, f_is_auto_switch_applicable, f_auto_switch_state));

    if (WIFI_POWER_MODE_ON == f_wifi_power_state && f_is_auto_switch_applicable == TRUE)
    {
        if (f_auto_switch_state  != WIFI_AUTO_SWITCH_STATE_IDLE &&
            f_auto_switch_state  != WIFI_AUTO_SWITCH_STATE_DISABLED )
        {
            is_auto_switch_in_progress = TRUE;
        }
    }
    WIFI_MODULE_UNLOCK;
#endif
    EPGE_DBG(("ENGAPIWifiIsAutoSwitchInProgress : is_auto_switch_in_progress %d", is_auto_switch_in_progress));

    return is_auto_switch_in_progress;
}

void WIFI_Init(void)
{
    STATUS  status = ERROR;
#ifdef FEATURE_WIFI_AP_SUPPORT
    UBYTE dev_index;
#endif

    EPGE_ENTRY_DBG(("WIFI_Init"));

    f_wifi_state = WIFI_STATE_IDLE;
    f_wifi_power_state = WIFI_DEVICE_POWER_STATE_NONE;
    f_wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    f_wifi_device_attach_status = FALSE;
    f_ap_connection_timer_id = INVALID_TIMER_ID;
    f_is_wifi_device_configured = FALSE;
    f_wifi_in_use = TRUE;
    memset(&f_ap_connection_info,0x00,sizeof(ENG_WIFI_CONNECTION_INFO));
    memset(&f_ap_connect_retries,0x00,sizeof(CLIENT_WIFI_CONNECTION_CONFIG));
    memset(&f_dev_capabilities,0x00,sizeof(ENG_WIFI_DEVICE_CAPS));
    f_ap_connection_info.wifi_enable = (UBYTE)FALSE;
    f_ap_connection_info.mesh_roaming_enabled = (UBYTE)FALSE;

#ifdef FEATURE_WIFI_AP_SUPPORT
    for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
    {
        g_eng_wifi_device_info[dev_index].device_handle = INVALID_WIFI_DEVICE_HANDLE;
    }
    WIFI_ACCESSPOINT_Init();
#endif
    status = InitConnectionRetriesClientConfiguration();
    EPGE_DBG(("WIFI_Init InitConnectionRetriesClientConfiguration status = %d", status));

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_DISABLED;
    ResetAutoSwitchData();
#endif
    EPGE_EXIT_DBG(("WIFI_Init"));
}

/*Notifier the Wifi status*/
STATUS WIFI_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = OK;
    PL_WIFI_EVENTS  *pl = (PL_WIFI_EVENTS *) payload;
    UBYTE  event_type = WIFI_EV_INVALID;
    BOOLEAN  start_retry_timer = FALSE;
    ULONG retry_time_out = f_ap_connect_retries.time_out;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    BOOLEAN notify_event_to_app = TRUE;
#endif
    EPGE_DBG(("WIFI_StatusHandler : Input : event[%u]", event));
    if ((NULL == pl) || (f_wifi_device_handle != pl->device_number))
    {
        return ERROR;
    }

    WIFI_MODULE_LOCK;

    switch (event)
    {
    case EV_WIFI_DEVICE_SCAN_STATUS:
        EPGE_DBG(("Case: EV_WIFI_DEVICE_SCAN_STATUS f_wifi_state =%d pl->event_description= %d ",
                  f_wifi_state,pl->event_description));
        if (WIFI_STATE_CONNECTED_SCANNING == f_wifi_state)
        {
            f_wifi_state = WIFI_STATE_CONNECTED;
        }
        else if (WIFI_STATE_CONNECTION_DROP_SCANNING == f_wifi_state)
        {
            /* Start the retry timer once scanning completed */
            f_wifi_state = WIFI_STATE_CONNECTION_DROP;
            retry_time_out = WIFI_RETRY_TIMEOUT_AFTER_SCANNING;
            start_retry_timer = TRUE;

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            /********************************************
               Handle the scan result notification
               if scan is trigerred bcoz of auto switch
            ********************************************/
            AutoSwitchEventHandler(WIFI_EVENT_TYPE_SCAN,
                                        pl->event_description,
                                        &start_retry_timer,
                                        &notify_event_to_app);
#endif
        }
        else
        {
            f_wifi_state = WIFI_STATE_IDLE;
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
            if(pl->event_description == WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT)
            {
                /*
                 * If there is a timeout in the scanning.
                 * then HMC should move to offline state and if HMC state is undefined
                 * and preference is WIFI
                 */
                EPGE_DBG(("Case: EV_WIFI_DEVICE_SCAN_STATUS and WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT "));
                ENGAPIHmcNwmgrWifiConnectionFailed();
            }
#endif
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            /********************************************
               Handle the scan result notification
               if scan is trigerred bcoz of auto switch
            ********************************************/
            AutoSwitchEventHandler(WIFI_EVENT_TYPE_SCAN,
                                        pl->event_description,
                                        &start_retry_timer,
                                        &notify_event_to_app);
#endif
        }
        event_type = WIFI_EV_SCAN;
        break;

    case EV_WIFI_AP_CONNECTION_STATUS:
        EPGE_DBG(("Case: EV_WIFI_AP_CONNECTION_STATUS f_wifi_state =%d pl->event_description = %d",
            f_wifi_state,pl->event_description));

        /*Check for connection status */
        if (WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED == pl->event_description)
        {
            f_wifi_state = WIFI_STATE_CONNECTED;
            /*Destroy the connection retry timer if connection is established */
            StopConnectionRetryTimer();
            /*Dont disturb the NVRAM data, if the connect request is triggered internally from middleware */
            if (TRUE == f_wifi_is_req_from_user)
            {
                /*Persist the successfully connected Access Point information in NVRAM */
                PersistConnectedAccessPointInfo();
                f_wifi_is_req_from_user = FALSE;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
                f_user_requested_action = TRUE;
#endif
            }
        }
        else /*Time out and conection drop , In both the case start the retry timer*/
        {
            f_wifi_state = WIFI_STATE_CONNECTION_DROP;
            /*On connection failure, retry connection with old saved credentials from NVRAM*/
            start_retry_timer = TRUE;

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            if (WIFI_EVENT_DESC_AP_CONNECT_DROPPED == pl->event_description)
            {
                /**********************************************************
                    Drop event need to be notified to application before
                    auto switch starts.Otherwise the details of the access
                    point attempted during auto switch process will be
                    notified along with the drop event
                **********************************************************/
                notify_event_to_app = FALSE;

                NotifyWifiStatus(pl->device_number, WIFI_EV_CONNECTION, pl->event_description);
            }
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
            /*
             * If there is a WIFI drop or the connect failed or connect timeout
             * then HMC should move to offline state and if HMC state is undefined
             * and preference is WIFI
             */
            ENGAPIHmcNwmgrWifiConnectionFailed();
#endif
        }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        /*************************************************
           Handle the connection status notification and
           initiate autoswitch if all conditions met
        *************************************************/
        AutoSwitchEventHandler(WIFI_EVENT_TYPE_CONNECTION,
                                    pl->event_description,
                                    &start_retry_timer,
                                    &notify_event_to_app);
        EPGE_DBG(("notify_event_to_app %d, start_retry_timer %d",
           notify_event_to_app,start_retry_timer));

#endif
        event_type = WIFI_EV_CONNECTION;
#ifdef FEATURE_AMS
        LogWifiAction(AMS_ACTION_ID_CHANGED,
                      (WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED == pl->event_description)? AMS_WIFI_ACTION_AP_CONNECT_ESTABLISHED : AMS_WIFI_ACTION_AP_CONNECT_DROPPED);
#endif
        break;

    case EV_WIFI_WPS_REGISTRATION_STATUS:
        EPGE_DBG(("Case: EV_WIFI_WPS_REGISTRATION_STATUS pl->event_description = %d",
                  pl->event_description));
        f_wifi_state = WIFI_STATE_IDLE;
        event_type = WIFI_EV_WPS_REGISTRATION;

        if (WIFI_EVENT_DESC_WPS_REGISTRATION_FAILED == pl->event_description ||
            WIFI_EVENT_DESC_WPS_MULTIPLE_PBC_SESSIONS_DETECTED == pl->event_description ||
            WIFI_EVENT_DESC_WPS_INVALID_PIN == pl->event_description ||
            WIFI_EVENT_DESC_WPS_REGISTRATION_TIMEOUT == pl->event_description)
        {
            /* f_wifi_state needs to be set inorder to trigger retry so that,
               Wifi go ahead with reconnection to the stored WiFi parameter */
            f_wifi_state = WIFI_STATE_CONNECTION_DROP;
            /* On connection failure, retry connection with old saved credentials from NVRAM */
            start_retry_timer = TRUE;
        }
        break;

#ifdef FEATURE_WIFI_AP_SUPPORT
    case EV_WIFI_AP_STA_ASSOCIATION_STATUS:
        /*
         * Currently the event value is being printed in the AppEngine.
         * When the requirement arises to pass this event to UI, it will be implemented.
         */
        EPGE_DBG(("Case: EV_WIFI_AP_STA_ASSOCIATION_STATUS pl->event_description = %d",
                  pl->event_description));
        break;
#endif
    default:
        EPGE_DBG(("Event Does't consumed by WIFI_EventHandler"));
        status = STATUS_CONTINUE;
        break;
    }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    if (notify_event_to_app == TRUE)
#endif
    {
        NotifyWifiStatus(pl->device_number, event_type, pl->event_description);
    }

    if (start_retry_timer)
    {   /*If connection is being droped or time-ed out the engine need to start
          the retry timer to attmep the connection again*/
        /*start connection re-try timer */
        StartConnectionRetryTimer(retry_time_out);
    }
    WIFI_MODULE_UNLOCK;
    return status;
}

STATUS WIFI_HandleDeviceAttach(_in_ UBYTE device_handle, _in_ ENG_WIFI_DEVICE_CAPS *dev_caps)
{
    STATUS  status = ERROR;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    BOOLEAN start_device_config = TRUE;
    USHORT wifi_info_index = 0;
    LONG new_index = INVALID_INDEX;
#ifdef FEATURE_WIFI_AP_SUPPORT
    UBYTE dev_index = 0;
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_br0;
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_br1;
    UBYTE default_wifi_name[MAX_IFACE_NAME_LENGTH];
    int32_t result = 0;
#endif

    EPGE_ENTRY_DBG(("WIFI_HandleDeviceAttach"));

    if (NULL == dev_caps)
    {
        return status;
    }

    EPGE_DBG(("WIFI_HandleDeviceAttach f_wifi_device_handle = %d", f_wifi_device_handle));
#ifdef FEATURE_WIFI_AP_SUPPORT
    for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
    {
        if(g_eng_wifi_device_info[dev_index].device_handle == INVALID_WIFI_DEVICE_HANDLE)
        {
            g_eng_wifi_device_info[dev_index].device_handle = device_handle;
            g_eng_wifi_device_info[dev_index].frequency_band = dev_caps->frequencyBands;
            WiFiGetDeviceName(device_handle, g_eng_wifi_device_info[dev_index].interface_name);
            g_eng_wifi_device_info[dev_index].operating_mode = WIFI_OPERATING_MODE_MASTER;
            break;
        }
    }
    EPGE_DBG(("WIFI_HandleDeviceAttach   operating_modes value is  = %d",
        dev_caps->operating_modes));
    if((dev_caps->operating_modes & WIFI_OPERATING_MODE_MASTER) &&
         WIFI_ACCESSPOINT_IsPreferredInterfaceMaster(device_handle))
    {
        /*
          * The capability of the wifi device is matching with the operating frequency of the AP
          * Hence Attaching this as the AP
          */
        WIFI_ACCESSPOINT_HandleDeviceAttach(device_handle, dev_caps);
    }
    else
    {
        g_eng_wifi_device_info[dev_index].operating_mode = WIFI_OPERATING_MODE_MANAGED;

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        /*Verify Accesspoint is part of br0 bridge and add to it*/
        status = WiFiGetDeviceName(device_handle, wifi_name);
        status |= CLIENT_GetBridgeDefaultWifiInterface(default_wifi_name);

        if(status == OK)
        {
            strcmp_s((const char *)wifi_name,MAX_IFACE_NAME_LENGTH,(const char *)default_wifi_name,&result);
            if(!result)/*if match*/
            {
                bridge_br0.bridge_type = HMC_NWMGR_BRIDGE_TYPE_BR0;
                strcpy_s((char * )bridge_br0.add_iface_name,MAX_IFACE_NAME_LENGTH,"");
                strcpy_s((char * )bridge_br0.remove_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)wifi_name);
                bridge_br1.bridge_type = HMC_NWMGR_BRIDGE_TYPE_BR1;
                strcpy_s((char * )bridge_br1.add_iface_name,MAX_IFACE_NAME_LENGTH,(const char *)wifi_name);
                strcpy_s((char * )bridge_br1.remove_iface_name,MAX_IFACE_NAME_LENGTH,"");

                status = HmcNwmgrBridgeSwapInterface(&bridge_br0,&bridge_br1);
            }
        }
#endif

#endif
    status = APIOfsEnableWifiDevice(device_handle, TRUE);
    if(OK != status)
    {
        EPGE_DBG(("WIFI_HandleDeviceAttach status = %d", status));
        return status;
    }
    /*Caching the wifi device device capabilities*/
    memcpy(&f_dev_capabilities,dev_caps,sizeof(ENG_WIFI_DEVICE_CAPS));

#ifdef FEATURE_AMS
    LogWifiAction(AMS_ACTION_ID_CHANGED, AMS_WIFI_ACTION_DEVICE_ATTACHED);
#endif
    EPGE_DBG(("WIFI_HandleDeviceAttach : deviceHndl[%u]", device_handle));
    f_wifi_device_handle = device_handle;
    f_wifi_device_attach_status = TRUE;
    /*Check if Persistent info already contains last connected access point information
    If yes , try to configure and connect the access point with persistent information.*/
    if(GetActiveWifiInfoIndex(&wifi_info_index) != OK)
    {
        EPGE_ERROR_DBG(("GetActiveWifiInfoIndex failed to get acive wifi from persistent store"));
        /*Upon boot up, get connected to the First Persistent AP which ever was saved as autoconnect in case of multiple Access point if user has choosen to delete last active AP and not connected to any of the stored ones*/
        if(OK == GetPreferedBootupAccessPoint(&wifi_persistent_info, &new_index))
        {
            wifi_persistent_info.is_active = TRUE;
            if(OK == SetPersistentWifiInfoUsingIndex(&wifi_persistent_info, new_index))
            {
                EPGE_DBG(("WIFI_HandleDeviceAttach: sucessfully set the saved AP of index %d", new_index));
            }
            else
            {
                EPGE_DBG(("WIFI_HandleDeviceAttach: Failed to set the saved AP Info using Index %d", new_index));
            }
        }
        else
        {
            EPGE_DBG(("WIFI_HandleDeviceAttach: Failed to get the persistent (saved AP) Info using Index %d ", new_index ));
        }
    }
    else
    {
        status = GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index);
    }
#ifndef FEATURE_OPEN_APP_SUPPORT
    if (FALSE == CLIENT_EnableWifiDeviceOnBootUp())
    {
      if (wifi_persistent_info.wifi_enable != TRUE)
      {
         start_device_config = FALSE;
      }
    }

    if (OK == status)
    {
#if (defined _DEBUG  || defined WIN32)
        PrintPersistentInfo(wifi_persistent_info);
#endif
        if (start_device_config)
        {
            status = ConfigureAndInitialiseWifiDevice(device_handle,wifi_persistent_info.operating_mode,wifi_persistent_info.mesh_roaming_enabled);

            if ((OK == status) && (WIFI_OPERATING_MODE_MANAGED == wifi_persistent_info.operating_mode))
            {   /*Retry to last sucessfully conncted access point*/
                /* This will handle the case no to connect to any AP in case of multiple
                    Access point if user has choosen to delete last active AP and not
                    connected to any of the stored ones.*/
                if ( ( EPGE_NV_WIFI_INFO_COUNT <= 1 ) ||
                    ( wifi_persistent_info.is_active == TRUE ) )
                {
                    status = RetryAccessPointConnection(device_handle);
                }
            }
        }
    }
    else if (DEFAULT_WIFI_PERSISTENT_INFO == status)
    {
        /* Configure as managed mode by default and set the power mode ON
        This Configuration is done for the default persistent information i.e. FTI*/
        status = ConfigureAndInitialiseWifiDevice(device_handle,WIFI_OPERATING_MODE_MANAGED,WIFI_ROAMING_DISABLED);
    }
    else
    {
        EPGE_DBG(("GetPersistentWifiInfoUsingIndex fails status = %d", status));
    }
#else
    /* In IVP, Enable Wifi based on the wifi_enable variable stored in NVRAM */
    EPGE_DBG(("GetPersistentWifiInfoUsingIndex wifi_persistent_info.wifi_enable = %d mesh roam = %d", wifi_persistent_info.wifi_enable,wifi_persistent_info.mesh_roaming_enabled));
    if (wifi_persistent_info.wifi_enable == TRUE)
    {
        status = ConfigureAndInitialiseWifiDevice(device_handle,wifi_persistent_info.operating_mode,wifi_persistent_info.mesh_roaming_enabled);
        if ((OK == status) && (WIFI_OPERATING_MODE_MANAGED == wifi_persistent_info.operating_mode))
        {
            /* This will handle the case no to connect to any AP in case of multiple
                Access point if user has choosen to delete last active AP and not
                connected to any of the stored ones.*/
            if ( ( EPGE_NV_WIFI_INFO_COUNT <= 1 ) ||
                ( wifi_persistent_info.is_active == TRUE ) )
            {
#ifndef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
                /*Retry to last sucessfully conncted access point*/
                status = RetryAccessPointConnection(device_handle);
#else
                if (f_wifi_state == WIFI_STATE_IDLE)
                {
                    /**********************************
                       Go for auto switch logic
                       to select the access point on
                       bootup,WIFI enable use cases
                     *********************************/
                    status = HandleAutoSwitchForBootup(device_handle);
                }
#endif
            }
            /* When multiple accesspoint store is enabled i.e. EPGE_NV_WIFI_INFO_COUNT > 1
                and no active access point then return Default WiFi persistent info. */
            else if( ( EPGE_NV_WIFI_INFO_COUNT > 1 ) &&
                    ( wifi_persistent_info.is_active == FALSE ) )
            {
                status = DEFAULT_WIFI_PERSISTENT_INFO;
            }
        }

        /*When no access point is available*/
        if (status == DEFAULT_WIFI_PERSISTENT_INFO)
        {
            SYSTEM_ToggleFrontPanelLED(FEATURE_ID_WI_FI, WIFI_STATE_CONNECTION_DROP);
        }
    }
    else
    {
        EPGE_DBG(("WIFI_HandleDeviceAttach wifi_persistent_info mesh_roaming_enabled [%d] ", wifi_persistent_info.mesh_roaming_enabled));
        if (wifi_persistent_info.mesh_roaming_enabled == TRUE)
        {
            /* In settings diagonstics screen, need to show proper mesh roaming settings value */
            f_ap_connection_info.mesh_roaming_enabled = (UBYTE)TRUE;
        }
        /*Disable the WiFi LED and reboot the box, it should display in OFF state*/
        SYSTEM_ToggleFrontPanelLED(FEATURE_ID_WI_FI, WIFI_STATE_CONNECTION_DROP);
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    EPGE_DBG(("WIFI_HandleDeviceAttach : f_wifi_power_state [%d] exit [%d] f_ap_connection_info.operating_mode[%d]",
            f_wifi_power_state, status, f_ap_connection_info.operating_mode));

#ifdef FEATURE_WIFI_AP_SUPPORT
    }
#endif
    EPGE_EXIT_DBG(("WIFI_HandleDeviceAttach"));
    return status;
}

STATUS WIFI_HandleDeviceDetach(_in_ UBYTE device_handle)
{
    STATUS status = ERROR;
    UBYTE  power_mode = WIFI_POWER_MODE_OFF;
    PL_PNP_DEVICE_STATUS_EX device_payload;
#ifdef FEATURE_WIFI_AP_SUPPORT
        UBYTE dev_index = 0;
#endif

    EPGE_ENTRY_DBG(("WIFI_HandleDeviceDetach"));

    status = APIOfsEnableWifiDevice(device_handle, FALSE);
    if(OK == status)
    {
        /*Setting power mode to off. This API needs to call to clean-up the helper states*/
        status = ENGAPIWifiSetPowerMode(device_handle,&power_mode);
        /*Clean up all state and variables on detach*/
        f_wifi_device_attach_status = FALSE;
        f_wifi_power_state = WIFI_DEVICE_POWER_STATE_NONE;
        f_is_wifi_device_configured = FALSE;
        f_wifi_state = WIFI_STATE_IDLE;
        f_wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
        f_ap_connection_timer_id = INVALID_TIMER_ID;
        memset(&f_ap_connection_info,0x00,sizeof(ENG_WIFI_CONNECTION_INFO));
        memset(&f_dev_capabilities,0x00,sizeof(WIFI_DEVICE_CAPS));

        memset(&device_payload, 0, sizeof(PL_PNP_DEVICE_STATUS_EX));
#ifdef FEATURE_WIFI_AP_SUPPORT
        for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
        {
            if(g_eng_wifi_device_info[dev_index].device_handle == device_handle)
            {
                g_eng_wifi_device_info[dev_index].device_handle = INVALID_WIFI_DEVICE_HANDLE;
                break;
            }
        }
#else
        status = PLUGGABLEDEVICE_CheckAndGetAlternateWiFiDevice(device_handle, &device_payload);

        if(OK == status)
        {
            /*
                        This self posting is done just keep the flow as it is when plugin notification comes from Core.
                        Anyway the device is already in the f_pluggable_device_container list, and again this will not be added to list
                       */
            status = APISendSelfEvent(EV_PNP_DEVICE_ATTACH, (void *)&device_payload, sizeof(PL_PNP_DEVICE_STATUS_EX));
        }
        else
        {
            EPGE_ERROR_DBG(("WIFI_HandleDeviceDetach APISendSelfEvent failed status = %d", status));
        }
#endif

#ifdef FEATURE_AMS
        LogWifiAction(AMS_ACTION_ID_CHANGED, AMS_WIFI_ACTION_DEVICE_DETACHED);
#endif
    }
    else
    {
        EPGE_ERROR_DBG(("WIFI_HandleDeviceDetach APIOfsEnableWifiDevice failed status = %d", status));
    }

    EPGE_EXIT_DBG(("WIFI_HandleDeviceDetach"));
    return OK;
}


STATUS WIFI_HandlePassiveStandby(_in_ OPERATING_MODES mode)
{
    STATUS status = OK;

    if (SHUTDOWN_MODE == mode)
    {
        if (TRUE == f_wifi_device_attach_status)
        {
            WIFI_HandleDeviceDetach(f_wifi_device_handle);
        }
    }
    else if (STANDBY_MODE == mode)
    {
        WIFI_Init();
    }

    return status;
}

#ifdef FEATURE_WIFI_AP_SUPPORT
/*****************************************************************************
*
* Function Name :   WIFI_ReConfigureInterface_STA
* Description   :   Function to reconfigure the WIFI device as reciever (STA)
*
* Parameters    :   Input device_handle - WIFI device handle

*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_ReConfigureInterface_STA(_in_ UBYTE device_handle)
{
    STATUS status = ERROR;
    UBYTE  power_mode = WIFI_POWER_MODE_OFF;

    /*Value is overriden and changed, need to update NVRAM*/
    f_wifi_is_req_from_user = TRUE;
    status = ENGAPIWifiSetPowerMode(device_handle,&power_mode);
    if(status  == OK || status  == WIFI_DEVICE_SAME_POWER_STATE)
    {
        /*Clean up all state and variables on detach*/
        f_wifi_device_attach_status = FALSE;
        f_wifi_power_state = WIFI_DEVICE_POWER_STATE_NONE;
        f_is_wifi_device_configured = FALSE;
        f_wifi_state = WIFI_STATE_IDLE;
        f_wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
        f_ap_connection_timer_id = INVALID_TIMER_ID;
        memset(&f_ap_connection_info,0x00,sizeof(ENG_WIFI_CONNECTION_INFO));
        /*Setting power mode to off. This API needs to call to clean-up the helper states*/
        status = APIOfsEnableWifiDevice(device_handle, TRUE);
        /*Value is overriden and changed, need to update NVRAM*/
        f_wifi_is_req_from_user = TRUE;
        status = ConfigureAndInitialiseWifiDevice(device_handle,WIFI_OPERATING_MODE_MANAGED,WIFI_ROAMING_DISABLED);
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   WIFI_SwapDeviceCapabilities
* Description   :   Function to swap device capabilities of WiFi Staion and AP.
*
* Parameters    :   In/Out ENG_WIFI_DEVICE_CAPS - AP device capability

*
* Returns       :   void
*****************************************************************************/
void WIFI_SwapDeviceCapabilities(ENG_WIFI_DEVICE_CAPS * caps)
{
    ENG_WIFI_DEVICE_CAPS sta_caps = {0};

    if(caps  != NULL)
    {
        memcpy(&sta_caps,&f_dev_capabilities,sizeof(ENG_WIFI_DEVICE_CAPS));
        memcpy(&f_dev_capabilities,caps,sizeof(ENG_WIFI_DEVICE_CAPS));
        memcpy(caps,&sta_caps,sizeof(ENG_WIFI_DEVICE_CAPS));
    }

}

#endif

#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN
/*****************************************************************************
*
* Function Name :   WIFI_SetWifiRegulatoryDomain
* Description   :   function to  set the wifi regulatory domain to the driver
*                   On recieving the smart card country code we set the corresponding
*                   wifi domain to the driver.
*                   If the CA CONFIG event reaches before the device attach notification,
*                   this function just caches the dvb country code and exits.
*                   If the attach notification comes first,
*                   the wifi device configure will fail since the country code is null. In this case on receiving
*                   CA CONFIG event we mock wifi device detach and attach .to configure and initialize the wifi device.
*
* Parameters    :   dvb_country_code - smart card country code
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_SetWifiRegulatoryDomain(_in_ COUNTRY_CODE *dvb_country_code)
{
    UBYTE device_handle = INVALID_WIFI_DEVICE_HANDLE;
    WIFI_SET_PARAM set_param = {0};
    WIFI_INTERFACE_CONFIG  interface_config = {0};
    UBYTE  power_mode = WIFI_POWER_MODE_OFF;
    ENG_WIFI_DEVICE_CAPS dev_caps;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {0};
    STATUS ret_status = OK;
    USHORT wifi_info_index = 0;

    if (NULL != dvb_country_code)
    {
        EPGE_DBG(("dvb_country_code = [%c][%c][%c]",dvb_country_code->country[0],dvb_country_code->country[1],dvb_country_code->country[2]));

        if (memcmp(&f_wifi_country_code, dvb_country_code,sizeof(COUNTRY_CODE))!= 0)
        {

            /* cache the dvb country code for future wifi configure operations */
            memcpy(&f_wifi_country_code, dvb_country_code, sizeof(COUNTRY_CODE));

            if(GetActiveWifiInfoIndex(&wifi_info_index) != OK)
            {
                EPGE_ERROR_DBG(("GetActiveWifiInfoIndex failed to get persistent store index"));
                /* This is required to get wifi_enable state in case of multiple
                    Access point if user has choosen to delete last active AP and not
                    connected to any of the stored ones.*/
                if( EPGE_NV_WIFI_INFO_COUNT > 1 )
                {
                    ret_status = GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index);
                }
            }
            else
            {
                /* Get the wifi persistent info */
                ret_status = GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index);
            }

            if ((TRUE == f_wifi_device_attach_status) &&
                (((OK == ret_status) && (TRUE == wifi_persistent_info.wifi_enable)) || (DEFAULT_WIFI_PERSISTENT_INFO == ret_status)))
            {
                /* device is already attached, get the wifi regulatory domain from client, and mock wifi device detach and attach*/
                if (OK == CLIENT_GetWifiRegulatoryDomain( dvb_country_code, &interface_config.regulatory_domain))
                {
                    EPGE_DBG(("wifi_reg_domain = [%c][%c][%c][%c]",interface_config.regulatory_domain[0],interface_config.regulatory_domain[1],interface_config.regulatory_domain[2],interface_config.regulatory_domain[3]));

                    device_handle = ENGAPIWifiGetWifiDeviceHandle();

                    if (f_is_wifi_device_configured == TRUE)
                    {
                        interface_config.operating_mode =f_ap_connection_info.operating_mode;
                    }
                    else
                    {
                        interface_config.operating_mode = WIFI_OPERATING_MODE_MANAGED;
                    }

                    /* backup the device capabilities */
                    memcpy (&dev_caps, &f_dev_capabilities, sizeof(ENG_WIFI_DEVICE_CAPS));
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
                    HandleBridgeWifiInterfaceModification();
#endif
                    /*Value is overriden and changed by MW, no need to update NVRAM*/
                    f_wifi_is_req_from_user = FALSE;
                    /* calling handler for device detach */
                    /* WIFI_HandleDeviceDetach()  is commented as the NVRAM unnecessary write is taken care
                    WIFI_HandleDeviceDetach(device_handle);*/
                    /* calling handler for device attach */
                    WIFI_HandleDeviceAttach(device_handle,&dev_caps);
                }
            }
#ifdef FEATURE_WIFI_AP_SUPPORT
            if(TRUE == WIFI_ACCESSPOINT_GetWifiDeviceAttachStatus())
            {
                device_handle = ENGAPIWifiAccessPointGetWifiDeviceHandle();
                ret_status = WIFI_ACCESSPOINT_GetWifiDeviceCapabilities(&dev_caps);

                if(ret_status == OK)
                {
                    WIFI_ACCESSPOINT_HandleDeviceDetach(device_handle);
                    WIFI_ACCESSPOINT_HandleDeviceAttach(device_handle, &dev_caps);
                }
            }
#endif /*FEATURE_WIFI_AP_SUPPORT*/
        }
    }
    return (OK);
}

/*****************************************************************************
*
* Function Name :   WIFI_GetWifiRegulatoryDomain
* Description   :   function to  get the wifi regulatory domain.
*
*
* Parameters    :   wifi_domain - wifi regulatory domain.
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_GetWifiRegulatoryDomain(_out_ UBYTE *wifi_domain)
{
    STATUS ret_status = ERROR;

    if (NULL != wifi_domain)
    {
        if (f_wifi_country_code.country[0] != 0)
        {
            if (OK == CLIENT_GetWifiRegulatoryDomain( &f_wifi_country_code, wifi_domain))
            {
                ret_status = OK;
            }
        }
        EPGE_DBG(("wifi_reg_domain = [%c][%c][%c][%c] ret_status = %d",wifi_domain[0],wifi_domain[1],wifi_domain[2],wifi_domain[3], ret_status));
    }

    return(ret_status);
}

#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */

BOOLEAN Wifi_IsITVExitEvent(ULONG event, void *payload)
{
    BOOLEAN status = FALSE;
    WIFI_PERSISTENT_INFO wifi_persistent_info;
    PL_OFS_COMM_LINK_STATUS *ofs_comm_link_status = NULL;
    USHORT wifi_info_index = 0;

    /* Initialising the persistent information */
    memset(&wifi_persistent_info, 0x00, sizeof(WIFI_PERSISTENT_INFO));

    switch(event)
    {
        case EV_OFS_COMM_LINK_STATUS:
        {
            ofs_comm_link_status = (PL_OFS_COMM_LINK_STATUS*)payload;

            if(GetActiveWifiInfoIndex(&wifi_info_index) != OK)
            {
                EPGE_ERROR_DBG(("GetActiveWifiInfoIndex failed to get acive wifi from persistent store"));
            }

            if ((TRUE == f_wifi_in_use) && /* check if the wifi mode is enabled */
                (MODEM_NOT_CONNECTED == ofs_comm_link_status->conx_state) &&    /* comm link status should be modem not connected */
                (TRUE == f_is_wifi_device_configured) &&                    /* Check if wifi device is configured */
                (OK != GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index))) /* Need to check if valid AP is stored in NVRAM */
            {
                EPGE_DBG(("Wifi_IsITVExitEvent: No Access point is stored in NVRAM, so exiting iTV APP"));
                status = TRUE;
            }
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
            if (MODEM_IS_CONNECTED == ofs_comm_link_status->conx_state || MODEM_NOT_CONNECTED == ofs_comm_link_status->conx_state)
            {
                EPGE_DBG(("Wifi_IsITVExitEvent: network event[%d], so exiting iTV APP",ofs_comm_link_status->conx_state));
                status = TRUE;
            }
#endif
        }
        break;

        default:
            /* As of now we dont have any event to handle and by default status is set to FALSE */
            EPGE_DBG(("Wifi_IsITVExitEvent: !! This event is not HANDLED !!"));
            break;
    }

    return status;
}

STATUS ENGAPIWifiSetPowerModeAndConnect(_in_ UBYTE power_mode)
{
    STATUS status = ERROR;
    WIFI_INTERFACE_CONFIG  interface_config = {0};
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    UBYTE operating_mode = WIFI_OPERATING_MODE_MANAGED;  /* Default operating Mode will be Managed */
    UBYTE device_handle = INVALID_WIFI_DEVICE_HANDLE;
    USHORT wifi_info_index = 0;

    WIFI_MODULE_LOCK;

    if(GetActiveWifiInfoIndex(&wifi_info_index) != OK)
    {
        EPGE_ERROR_DBG(("GetActiveWifiInfoIndex failed to get acive wifi from persistent store"));
    }

    if (OK == GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index))
    {
        operating_mode = wifi_persistent_info.operating_mode;
    }

    EPGE_DBG(("operating_mode = %d", operating_mode));
    if (WIFI_OPERATING_MODE_MANAGED == operating_mode)
    {
        /*Set Null to regulatory domain in case of managed mode */
        memset(interface_config.regulatory_domain, 0x00,
               WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
    }

    interface_config.operating_mode = operating_mode;
    device_handle = ENGAPIWifiGetWifiDeviceHandle();
    /*Request from user*/
    f_wifi_is_req_from_user = TRUE;
    /* Configure and Enable/Disable wifi device */
    if (OK != (status = ENGAPIWifiConfigureDevice(
        device_handle, &interface_config)))
    {
        EPGE_DBG(("ENGAPIWifiConfigureDevice failed Status:[%d]",status));
    }
    else if (OK != (status = ENGAPIWifiSetPowerMode(
        device_handle, &power_mode)))
    {
        if (WIFI_DEVICE_SAME_POWER_STATE == status)
        {
            status = OK;
        }
        else
        {
            status = ERROR;
            EPGE_DBG(("ENGAPIWifiSetPowerMode failed Status:[%d]",status));
        }
    }
    else if ((WIFI_POWER_MODE_ON == power_mode) && (OK == status) &&
        (WIFI_OPERATING_MODE_MANAGED == wifi_persistent_info.operating_mode))
    {
        /*We are retrying the AP to connect, no need to update NVRAM*/
        f_wifi_is_req_from_user = FALSE;
        /*Retry to last sucessfully connected access point*/
        /* No need to send status of connecting to AP, since it
        will fail if NVRAM doesn't have AP details or default details */
#ifndef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        RetryAccessPointConnection(device_handle);
#else

        if (f_wifi_state == WIFI_STATE_IDLE)
        {
            /**********************************
               Go for auto switch logic
               to select the access point on
               bootup,WIFI enable use cases
             *********************************/
            status = HandleAutoSwitchForBootup(device_handle);
        }
#endif
    }

    WIFI_MODULE_UNLOCK;
    EPGE_DBG(("ENGAPIWifiSetPowerMode exit status %d",status));
    return status;
}

/*Get Mesh roaming status*/
UBYTE ENGAPIWifiGetMeshRoamingStatus(void)
{
    EPGE_DBG(("ENGAPIWifiGetMeshRoamingStatus f_ap_connection_info.mesh_roaming_enabled = %d",
              f_ap_connection_info.mesh_roaming_enabled));
    return (f_ap_connection_info.mesh_roaming_enabled);
}

BOOLEAN ENGAPIWifiIsMeshRoamingTimerActive(void)
{
    BOOLEAN status = FALSE;

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    status = (INVALID_TIMER_ID != f_mesh_roaming_timer_id) ? TRUE :FALSE;
#endif
    return status;
}

/* Returns TRUE while enable/disable of mesh roaming status is in progress.*/
BOOLEAN ENGAPIWifiIsMeshRoamingStatusUpdateInProgress(void)
{
    return f_roaming_status_update_inprogress;
}

STATUS ENGAPIWifiEnableRoaming(UBYTE mesh_roaming)
{
    STATUS status = ERROR;
    UBYTE power_mode = WIFI_POWER_MODE_OFF;
    WIFI_INTERFACE_CONFIG_EX  interfaceConfigEx = {0};
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    UBYTE operating_mode = WIFI_OPERATING_MODE_MANAGED; /* Default operating Mode will be Managed */
    UBYTE device_handle = INVALID_WIFI_DEVICE_HANDLE;
    USHORT wifi_info_index = 0;
    WIFI_DEVICE_POWER_STATE prev_power_state= f_wifi_power_state;/*store wifi status before starting*/

    WIFI_MODULE_LOCK;
    if(f_ap_connection_info.mesh_roaming_enabled == mesh_roaming)
    {
        EPGE_DBG(("Same roaming state f_ap_connection_info.mesh_roaming_enabled :%d", f_ap_connection_info.mesh_roaming_enabled));
        WIFI_MODULE_UNLOCK;
        return OK;
    }
    f_roaming_status_update_inprogress = TRUE;

    if(GetActiveWifiInfoIndex(&wifi_info_index) != OK)
    {
        EPGE_ERROR_DBG(("GetActiveWifiInfoIndex failed to get acive wifi from persistent store"));
        /* Continuing with 0th Index */
    }
    if (OK == GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index))
    {
        operating_mode = wifi_persistent_info.operating_mode;
    }
    if (WIFI_OPERATING_MODE_MANAGED == operating_mode)
    {
        /*Set Null to regulatory domain in case of managed mode */
#ifndef SAFEC_LIB_SUPPORT
        memset(interfaceConfigEx.regulatory_domain, 0x00,
               WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
#else
        memset_s(interfaceConfigEx.regulatory_domain,WIFI_REGULATORY_DOMAIN_MAX_LENGTH,0,WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
#endif
    }

    interfaceConfigEx.operating_mode = operating_mode;
    interfaceConfigEx.roaming_state = mesh_roaming;
    device_handle = f_wifi_device_handle;
    /*Request not from user*/
    f_wifi_is_req_from_user = FALSE;
    status = ENGAPIWifiSetPowerMode(device_handle, &power_mode);
    if ((OK != status) && (WIFI_DEVICE_SAME_POWER_STATE != status))
    {
        status = ERROR;
        EPGE_ERROR_DBG(("ENGAPIWifiSetPowerMode failed Status:[%d]",status));
    }
    else if (OK != (status = ConfigureDeviceRoamingStatus(
        device_handle, &interfaceConfigEx)))
    {
        EPGE_ERROR_DBG(("ConfigureDeviceRoamingStatus failed Status:[%d]",status));
    }
    else
    {
        f_ap_connection_info.mesh_roaming_enabled = interfaceConfigEx.roaming_state;
        /*Save mesh roaming status in persistent storage*/
        PersistMeshRoamingStatus();
    }
    if(prev_power_state == WIFI_DEVICE_POWER_ON)
    {
        /*
        ** If previous Power state was ON then power back (on) wifi device
        ** and connect back. Else do not power ON.
        */
        power_mode = WIFI_POWER_MODE_ON;
        if (OK != (status = ENGAPIWifiSetPowerMode(
        device_handle, &power_mode)))
        {
            status = ERROR;
            EPGE_DBG(("ENGAPIWifiSetPowerMode failed Status:[%d]",status));
        }
        else if (WIFI_OPERATING_MODE_MANAGED == wifi_persistent_info.operating_mode)
        {
            /*We are retrying the AP to connect, no need to update NVRAM*/
            f_wifi_is_req_from_user = FALSE;
            /*Retry to last sucessfully connected access point*/
            /* No need to send status of connecting to AP, since it
            will fail if NVRAM doesn't have AP details or default details */
#ifndef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            RetryAccessPointConnection(device_handle);
#else

            if (f_wifi_state == WIFI_STATE_IDLE)
            {
                /******************************************
                   Go for auto switch logic
                   to select the access point on
                   bootup,WIFI enable and roaming use cases
                 ******************************************/
                status = HandleAutoSwitchForBootup(device_handle);
            }
#endif
        }
    }
    f_roaming_status_update_inprogress = FALSE;
    WIFI_MODULE_UNLOCK;
    return status;
}

/******************************************************************************
 * Description      : Gets the current status of Auto Switch functionality.
 *
 * Input Parameter  : None
 *
 * Output Parameter : None
 *
 * Return Value:    : TRUE - if Auto switch is disabled
 *                    FALSE - if Auto switch is enabled
 *
 *****************************************************************************/
BOOLEAN ENGAPIWifiIsAutoSwitchDisabled(void)
{
    BOOLEAN auto_switch_disabled = FALSE;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    auto_switch_disabled = f_auto_switch_disabled;
#endif
    return auto_switch_disabled;
}


/********************Static Functions******************************************************/
/*App notifier - wifi status*/
static void NotifyWifiStatus(_in_ ULONG device_handle, _in_ ULONG event_type,
    _in_ ULONG event_status)
{
    EPGE_DBG(("NotifyWifiStatus: Input event_type [%d]  event_status [%d] device handle =%d",
              event_type, event_status, device_handle));

    SYSTEM_ToggleFrontPanelLED(FEATURE_ID_WI_FI, f_wifi_state);

    if (NULL != f_notifyWifiStatusHandler)
    {
        f_notifyWifiStatusHandler(device_handle, event_type, event_status, f_ap_connection_info);
    }
    else
    {
        EPGE_DBG(("ERROR : NotifyWifiStatus : EPG Handler is NOT registered"));
    }

    if(NULL != f_notifyTMSWifiStatusHandler)
    {
        f_notifyTMSWifiStatusHandler(device_handle, event_type, event_status, f_ap_connection_info);
        EPGE_DBG(("NotifyWifiStatus: TMS Handler notified"));
    }

}

/*Start Timer for connection retries handling*/
static void StartConnectionRetryTimer(_in_ ULONG time_out)
{
    EPGE_DBG(("StartConnectionRetryTimer f_ap_connect_retries.timeout =%d\
              f_ap_connect_retries.retries =%d f_wifi_state: %d", time_out,
              f_ap_connect_retries.retries, f_wifi_state));

    /*Stop the timer if already created*/
    StopConnectionRetryTimer();
    /*Start the connection retry timer*/
    TIMERUTIL_StartTimer(&f_ap_connection_timer_id,
                             time_out,
                             DoWifiConnectionRetryOnTimerExpire, NULL);
}

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
/******************************************************************************
 * Description      : Disable the auto switch functionality.
 *                    Called when user attempts a connection request.
 *                    On going auto switch process need to be aborted
 *                    when this API is called
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : None
 *
 * Return Value:    : STATUS - OK on Success ERROR on Failure
 *
 *****************************************************************************/
STATUS ENGAPIDisableAutoSwitch(void)
{
    EPGE_DBG(("ENGAPIDisableAutoSwitch...Entry..!! "));
    STATUS status = NOT_OK;

    WIFI_MODULE_LOCK;

    f_auto_switch_disabled = TRUE;

    if ((f_auto_switch_state >  WIFI_AUTO_SWITCH_STATE_IDLE) &&
        (f_auto_switch_state <  WIFI_AUTO_SWITCH_STATE_DISABLED))
    {
        /*****  Recursive locks caused issues so unlocked the semaphore here ****/
        WIFI_MODULE_UNLOCK;
        status = AbortWifiCurrentOperation(f_wifi_device_handle);

        /*****************************************************
           Notify auto switch failure because we are
           disabling the same
        *****************************************************/
        NotifyWifiStatus(f_wifi_device_handle,
                         WIFI_EV_AUTO_SWITCH,
                         WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_WITH_FAILURE);
    }
    else
    {
        WIFI_MODULE_UNLOCK;
        status = OK;
    }

    WIFI_MODULE_LOCK;

    ResetAutoSwitchData();
    f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_DISABLED;

    WIFI_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIDisableAutoSwitch...status.. %d!! ",status));
    EPGE_DBG(("ENGAPIDisableAutoSwitch...Exit..!! "));
    return status;
}

/*************************************************************************************
 * Description      : Enable the auto switch functionality back.
 *                    Called when user attemptet connection request is complete
 *                    with success or failure.
 *                    From now the auto switching should be allowed in relavant cases
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : None
 *
 * Return Value:    : STATUS - OK on Success ERROR on Failure
 *
 *************************************************************************************/
STATUS ENGAPIEnableAutoSwitch(void)
{
    EPGE_DBG(("ENGAPIEnableAutoSwitch...Entry..!! "));
    WIFI_MODULE_LOCK;

    f_auto_switch_disabled = FALSE;
    f_user_requested_action = FALSE;
    f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;

    WIFI_MODULE_UNLOCK;
    EPGE_DBG(("ENGAPIEnableAutoSwitch...Exit..!! "));
    return OK;
}

/******************************************************************************
 * Description      : Fetches the persistent index of preferred AP in the NVRAM
 *                    if it is same as the argument ind_to_exclude
 *
 *
 * Input Parameter  : ind_to_exclude - index to be excluded during search
 *
 * Output Parameter : persistent_ind - persistent index of the nth preferred
 *                    AP in the NVRAM
 *
 * Return Value:    : STATUS - OK on Success ERROR on Failure
 *
 *****************************************************************************/
static STATUS GetPersistentIndOfPreferredApExceptGiven(LONG* persistent_ind, LONG ind_to_exclude)
{
    LONG idx = INVALID_INDEX;
    STATUS status = ERROR;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {0};

    EPGE_ENTRY_DBG(("GetPersistentIndOfNthPreferredAp "));

    for(idx = 0; idx < EPGE_NV_WIFI_INFO_COUNT; idx++)
    {
#ifndef SAFEC_LIB_SUPPORT
        memset(&wifi_persistent_info, 0, sizeof(WIFI_PERSISTENT_INFO));
#else
        if(EOK != memset_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO),0,sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG(("GetPersistentIndOfNthPreferredAp : memset_s failure.."));
            break;
        }
#endif
        if (OK != GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,idx))
        {
            EPGE_ERROR_DBG(("GetPersistentIndOfNthPreferredAp : Persistent value retrival failure.."));
            break;
        }
        else
        {
            if ((wifi_persistent_info.auto_connect_enabled == TRUE)&&
                (wifi_persistent_info.access_point_name[0] != '\0'))
            {
                if (idx != ind_to_exclude)
                {
                    *persistent_ind = idx;
                    status = OK;
                    break;
                }
            }
        }
    }

    EPGE_DBG(("GetPersistentIndOfNthPreferredAp.. status = %d", status));
    EPGE_EXIT_DBG(("GetPersistentIndOfNthPreferredAp "));
    return status;
}


/******************************************************************************
 * Description      : Resets the global data used for auto switch
 *
 *
 * Input Parameter  : None
 * Output Parameter : None
 * Return Value:    : None
 *
 *****************************************************************************/
static void ResetAutoSwitchData(void)
{
    EPGE_ENTRY_DBG(("ResetAutoSwitchData"));

    f_pending_access_points_to_be_tried = 0;
    f_no_of_auto_switch_access_points = 0;
    f_persistent_ind_of_dropped_ap = INVALID_INDEX;

#ifndef SAFEC_LIB_SUPPORT
    memset(&f_valid_ap_entries, 0, (sizeof(VALID_AP_ENTRIES)*EPGE_NV_WIFI_INFO_COUNT));
#else
    if(EOK != memzero_s(f_valid_ap_entries, (sizeof(VALID_AP_ENTRIES)*EPGE_NV_WIFI_INFO_COUNT)))
    {
        EPGE_ERROR_DBG(("ResetAutoSwitchData : memset_s failure.."));
    }
#endif

    EPGE_EXIT_DBG(("ResetAutoSwitchData "));
}


/******************************************************************************
 * Description      : Finds if it is ok to do auto switch now
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : isAutoSwitchApplicable
 *
 * Return Value:    : OK if succeeds, NOT_OK if fails
 *
 *****************************************************************************/
static STATUS CheckIsAutoSwitchApplicable(BOOLEAN* is_auto_switch_applicable)
{
    STATUS status = ERROR;
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    UBYTE is_ott_app_active = FALSE;
#endif
    OPERATING_MODES stb_mode = STANDBY_MODE;

    EPGE_ENTRY_DBG(("CheckIsAutoSwitchApplicable "));

    *is_auto_switch_applicable = TRUE;

    status = ENGAPISystemGetSTBOpertingMode(&stb_mode);

    if (OK == status)
    {
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
        /*********************************************
           In Standby mode, the auto switch shall
           be applicable. In normal mode if OTT App
           is active then auto switch is not applicable.
           ie, auto switch is applicable in both UI/UX
           and java iTv app states
        *********************************************/
        if (NORMAL_MODE == stb_mode)
        {
            status = ENGAPIPREINTOTTAPPGetOTTAppActiveStatus(&is_ott_app_active);

            if (OK == status)
            {
                if (TRUE == is_ott_app_active)
                {
                    *is_auto_switch_applicable = FALSE;
                }
            }
            else
            {
                EPGE_DBG(("CheckIsAutoSwitchApplicable: Could not fetch app active status %d",status));
            }
        }
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
    }
    else
    {
        EPGE_DBG(("CheckIsAutoSwitchApplicable: Could not fetch stb mode %d",status));
    }

    EPGE_DBG(("CheckIsAutoSwitchApplicable status %d",status));
    EPGE_EXIT_DBG(("CheckIsAutoSwitchApplicable "));
    return status;
}

/******************************************************************************
 * Description      : Handles the Scan status when auto switch mode is active
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : start_retry_timer - update this if retry timer to be started
 *                    notify_event_to_app - update this if app to be notified
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static void AutoSwitchScanCompletedHandler(BOOLEAN* start_retry_timer,
                                                      BOOLEAN* notify_event_to_app)
{
    EPGE_ENTRY_DBG(("AutoSwitchScanCompletedHandler "));

    if (f_auto_switch_state == WIFI_AUTO_SWITCH_STATE_SCANNING)
    {
        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_SELECTING_AP;

        HandleScanCompletedStatus(f_wifi_device_handle);

        *start_retry_timer = FALSE;
        *notify_event_to_app = FALSE;
    }
    EPGE_EXIT_DBG(("AutoSwitchScanCompletedHandler "));
}

/******************************************************************************
 * Description      : Handles the Scan Timeout when auto switch mode is active
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : start_retry_timer - update this if retry timer to be started
 *                    notify_event_to_app - update this if app to be notified
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static void AutoSwitchScanTimeoutHandler(BOOLEAN* start_retry_timer,
                                                      BOOLEAN* notify_event_to_app)
{
    EPGE_ENTRY_DBG(("AutoSwitchScanTimeoutHandler "));

    if (f_auto_switch_state == WIFI_AUTO_SWITCH_STATE_SCANNING)
    {
        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;
    }
    EPGE_EXIT_DBG(("AutoSwitchScanTimeoutHandler "));
}

/******************************************************************************
 * Description      : Handles the Connection request success event when auto
 *                    switch mode is active
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : start_retry_timer - update this if retry timer to be started
 *                    notify_event_to_app - update this if app to be notified
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static void AutoSwitchConnectionSuccessHandler(BOOLEAN* start_retry_timer,
                                                                  BOOLEAN* notify_event_to_app)
{
    STATUS status = ERROR;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    UBYTE auto_connect_enabled = FALSE;

    EPGE_ENTRY_DBG(("AutoSwitchConnectionSuccessHandler "));
    EPGE_DBG(("AutoSwitchConnectionSuccessHandler: f_auto_switch_state %d ",f_auto_switch_state));

    if (FALSE == f_user_requested_action)
    {
        status = PersistConnectedAccessPointInfo();

        if (status != OK)
        {
            EPGE_ERROR_DBG(("AutoSwitchConnectionSuccessHandler: Failed to persist the AP info %d ",status));
        }

        if (f_auto_switch_state == WIFI_AUTO_SWITCH_STATE_CONNECTING_TO_AP)
        {
            ResetAutoSwitchData();

            /***  additional notification required ????????????  */
        }

        status = MapAPConnectionInfoToPersistentInfo(&wifi_persistent_info);

        if (OK == status)
        {
            /***** Cache the persistent index of the connected Access point ***/
            status = GetPersistentWiFiIndexUsingMac(wifi_persistent_info.mac_address,
                                                    &f_ap_to_try_on_auto_switch_exhaust,
                                                    &auto_connect_enabled);
        }


        NotifyWifiStatus(f_wifi_device_handle,
                         WIFI_EV_AUTO_SWITCH,
                         WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_SUCCESSFULLY);


        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;
    }
    else
    {
        f_user_requested_action = FALSE;
    }
    EPGE_DBG(("AutoSwitchConnectionSuccessHandler: status %d ", status));
    EPGE_EXIT_DBG(("AutoSwitchConnectionSuccessHandler "));
}

/******************************************************************************
 * Description      : Handles the Connection Drop event when auto switch mode
 *                    active
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : start_retry_timer - update this if retry timer to be started
 *                    notify_event_to_app - update this if app to be notified
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static void AutoSwitchConnectionDropHandler(BOOLEAN* start_retry_timer,
                                                            BOOLEAN* notify_event_to_app)
{
    BOOLEAN isAutoSwitchApplicable = FALSE;
    STATUS status = ERROR;
    ULONG time_out = 0;
    UBYTE mesh_roaming_enabled = f_ap_connection_info.mesh_roaming_enabled;

    EPGE_ENTRY_DBG(("AutoSwitchConnectionDropHandler "));

    time_out = CLIENT_GetWifiAutoSwitchDelayDuration();
    EPGE_DBG(("AutoSwitchConnectionDropHandler: mesh_roaming_enabled: %d time_out:%d ",mesh_roaming_enabled, time_out));

    if ((mesh_roaming_enabled == TRUE) && (time_out != 0))
    {
        StartMeshRoamingTimer(time_out);
        /* while waiting for mesh roaming to happen, dont start the retry timer for last
           access point */
        *start_retry_timer = FALSE;
        status = OK;
    }
    else
    {
        status = CheckIsAutoSwitchApplicable(&isAutoSwitchApplicable);

        if ((OK == status) && (TRUE == isAutoSwitchApplicable))
        {
            status = HandleAutoSwitchOnConnectionDrop(f_wifi_device_handle,
                                             start_retry_timer,
                                             notify_event_to_app);
        }
        else
        {
            EPGE_ERROR_DBG(("AutoSwitchConnectionDropHandler: Auto switch is not applicable"));
        }
    }

    /*******************************************************
        In Drop case, before the auto switch handler invoked,
        the drop event has been notified to application.So
        prevent duplicate notification
    *******************************************************/
    *notify_event_to_app = FALSE;

    EPGE_DBG(("AutoSwitchConnectionDropHandler: status %d ",status));
    EPGE_EXIT_DBG(("AutoSwitchConnectionDropHandler "));
}

/******************************************************************************
 * Description      : Handles the Initial Connection request timeout case when
 *                    Auto switch mode is active
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : start_retry_timer - update this if retry timer to be started
 *                    notify_event_to_app - update this if app to be notified
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static STATUS AutoSwitchInitialConnectReqHandler(BOOLEAN* start_retry_timer,
                                                            BOOLEAN* notify_event_to_app)
{
    STATUS status = ERROR;
    BOOLEAN is_last_connected_AP_preferred = FALSE;
    LONG persisted_ind_of_last_connected_AP = INVALID_INDEX;
    ULONG no_of_preferred_APs = 0;
    LONG persisted_ind_of_lastPreferred_AP = INVALID_INDEX;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {0};
    USHORT wifi_info_index = 0;
    LONG persisted_ap_ind = INVALID_INDEX;

    EPGE_DBG(("AutoSwitchInitialConnectReqHandler "));

    status = MapAPConnectionInfoToPersistentInfo(&wifi_persistent_info);

    if (OK == status)
    {
        /* In case of multiple wifi AP stored in NVRAM find index using MAC */
        if(EPGE_NV_WIFI_INFO_COUNT > ONE_WIFI_AP)
        {
            status = GetWifiInfoAndIndexUsingMac(wifi_persistent_info.mac_address, &wifi_persistent_info, &wifi_info_index);
        }
    }

    if (status == OK)
    {
        status = ParsePersistedAPListforAutoSwitch(&is_last_connected_AP_preferred,
                                          &persisted_ind_of_last_connected_AP,
                                          &no_of_preferred_APs,
                                          &persisted_ind_of_lastPreferred_AP);
        /*************************************************************************************
            Attempt to connect to the last connected AP has failed.
            If the failed one is preferred AP, initiate scanning
            if no of preferred AP is more than 2.
        *************************************************************************************/

        if ((wifi_persistent_info.auto_connect_enabled == TRUE)&&
            (OK == status))
        {
            *start_retry_timer = FALSE;

            if (no_of_preferred_APs > TWO_WIFI_AP)
            {
                EPGE_DBG(("AutoSwitchInitialConnectReqHandler: More than two preferred APs present"));

                status = InitiateScanForAutoSwitch();
            }
            else if (no_of_preferred_APs == TWO_WIFI_AP)
            {
                /***************************************
                    Connection req for one of the two
                    available APs failed.Find persistent
                    index of the other preferred AP and
                    connect to that
                 ***************************************/
                EPGE_DBG(("AutoSwitchInitialConnectReqHandler: Two preferred APs present"));

                persisted_ap_ind = INVALID_INDEX;

                status = GetPersistentIndOfPreferredApExceptGiven(&persisted_ap_ind, wifi_info_index);

                if (persisted_ap_ind != INVALID_INDEX)
                {

                    f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_CONNECTING_TO_AP;

                    status = ConnectToPersistedAccessPoint(f_wifi_device_handle, persisted_ap_ind);
                }
            }
            else
            {
                /**********************************************
                    Connection req for the only available
                    preferred AP is failed. Move to IDLE state
                ***********************************************/
                f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;

                EPGE_DBG(("AutoSwitchInitialConnectReqHandler: No further Auto switch action possible"));

                status = NOT_OK;
            }
            if (NOT_OK == status)
            {
                NotifyWifiStatus(f_wifi_device_handle,
                                 WIFI_EV_AUTO_SWITCH,
                                 WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_WITH_FAILURE);

                *start_retry_timer = TRUE;
            }
        }
        else
        {
            f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;
            EPGE_DBG(("AutoSwitchInitialConnectReqHandler: Further Scan not applicable"));
            *start_retry_timer = TRUE;
        }
    }
    else
    {
        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;
        EPGE_ERROR_DBG(("AutoSwitchInitialConnectReqHandler: Could not fetch the scan results"));
        *start_retry_timer = TRUE;
    }
    EPGE_DBG(("AutoSwitchInitialConnectReqHandler "));
    return status;
}

/******************************************************************************
 * Description      : Handles the Interim Connection request timeout case when
 *                    Auto switch mode is active
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : start_retry_timer - update this if retry timer to be started
 *                    notify_event_to_app - update this if app to be notified
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static STATUS AutoSwitchInterimConnectReqHandler(BOOLEAN* start_retry_timer,
                                                            BOOLEAN* notify_event_to_app)
{
    LONG cur_ac_ap_indx = INVALID_INDEX;
    USHORT ap_ind = 0;
    STATUS status = ERROR;

    EPGE_DBG(("AutoSwitchConnectionTimeoutHandler "));

    EPGE_DBG(("AutoSwitchInterimConnectReqHandler :  f_pending_access_points_to_be_tried %d",f_pending_access_points_to_be_tried));
    EPGE_DBG(("AutoSwitchInterimConnectReqHandler :  f_no_of_auto_switch_access_points %d",f_no_of_auto_switch_access_points));

    if (f_pending_access_points_to_be_tried > 0)
    {
        cur_ac_ap_indx = f_no_of_auto_switch_access_points-f_pending_access_points_to_be_tried;

        ap_ind = f_valid_ap_entries[cur_ac_ap_indx].persisted_ind;

        status = ConnectToPersistedAccessPoint(f_wifi_device_handle, ap_ind);

        if (status != OK)
        {
            EPGE_ERROR_DBG(("AutoSwitchInterimConnectReqHandler :  Failed to initiate interim connection request"));

            /**************************************************************************************************
                Fix me : If the interim connection req could not be attempted, do the pending action here ???
            ***************************************************************************************************/
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AutoSwitchInterimConnectReqHandler :  AutoSwitch logic Exhaused *************"));

        NotifyWifiStatus(f_wifi_device_handle,
                         WIFI_EV_AUTO_SWITCH,
                         WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_WITH_FAILURE);

        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;

        ResetAutoSwitchData();

        status = ConnectToPersistedAccessPoint(f_wifi_device_handle, f_ap_to_try_on_auto_switch_exhaust);
        if (status != OK)
        {
            EPGE_ERROR_DBG(("AutoSwitchInterimConnectReqHandler :  Failed to initiate final recovery connection request"));

            /***************************************************************************************
                Fix me : If final recovery connection req could not attempted, what to do here ???
            ***************************************************************************************/
        }
    }

    *start_retry_timer  = FALSE;

    EPGE_EXIT_DBG(("AutoSwitchInterimConnectReqHandler "));
    return status;
}

/******************************************************************************
 * Description      : Handles the Connection request timeout case when Auto
 *                    switch mode is active
 *
 *
 * Input Parameter  : None
 *
 * Output Parameter : start_retry_timer - update this if retry timer to be started
 *                    notify_event_to_app - update this if app to be notified
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static void AutoSwitchConnectionTimeoutHandler(BOOLEAN* start_retry_timer,
                                                                BOOLEAN* notify_event_to_app)
{
    STATUS status = ERROR;

    EPGE_DBG(("AutoSwitchConnectionTimeoutHandler : f_auto_switch_state %d",f_auto_switch_state));

    if (f_auto_switch_state == WIFI_AUTO_SWITCH_STATE_INIT)
    {
        status = AutoSwitchInitialConnectReqHandler(start_retry_timer, notify_event_to_app);

        if ((f_auto_switch_state != WIFI_AUTO_SWITCH_STATE_IDLE) &&
            (f_auto_switch_state != WIFI_AUTO_SWITCH_STATE_DISABLED))
        {
            /*******************************************************
                Timeout failure happening during autoswitch process
                should not be notified to application
            *******************************************************/
            *notify_event_to_app = FALSE;
        }
    }
    else if (f_auto_switch_state == WIFI_AUTO_SWITCH_STATE_CONNECTING_TO_AP)
    {
        status = AutoSwitchInterimConnectReqHandler(start_retry_timer, notify_event_to_app);

        if ((f_auto_switch_state != WIFI_AUTO_SWITCH_STATE_IDLE) &&
            (f_auto_switch_state != WIFI_AUTO_SWITCH_STATE_DISABLED))
        {
            /*******************************************************
                Timeout failure happening during autoswitch process
                should not be notified to application
            *******************************************************/
            *notify_event_to_app = FALSE;
        }
    }
    else
    {
        EPGE_DBG(("AutoSwitchConnectionTimeoutHandler: Timeout occured when AutoSwitch is not in progress... *************"));
    }

    EPGE_DBG((" AutoSwitchConnectionTimeoutHandler...status = %d",status));
    EPGE_EXIT_DBG(("AutoSwitchConnectionTimeoutHandler "));
}

/******************************************************************************
 * Description      : Looks for auto switch handler matching the event desc of
 *                    given WIFI event type and invokes the same
 *
 *
 * Input Parameter  : event_type - type of the WIFI event
 *                    event_desc - specific event of given event type
 *
 * Output Parameter : start_retry_timer - update this if retry timer to be started
 *                    notify_event_to_app - update this if app to be notified
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static void AutoSwitchEventHandler(WIFI_EVENT_TYPE event_type,
                                                    UBYTE event_desc,
                                                    BOOLEAN* start_retry_timer,
                                                    BOOLEAN* notify_event_to_app)
{
    ULONG no_of_handlers_per_event_type = 0;
    ULONG index = 0;

    EPGE_ENTRY_DBG(("AutoSwitchEventHandler "));
    EPGE_DBG(("AutoSwitchEventHandler : event_type %d, event desc %d",event_type, event_desc));

    if (TRUE == f_auto_switch_disabled)
    {
        EPGE_DBG(("AutoSwitchEventHandler : Autoswitch is disabled...Ignore the events...!!"));
        return;
    }

    no_of_handlers_per_event_type = sizeof(f_auto_switch_handlers[event_type])/sizeof(WIFI_AUTO_SWITCH_HANDLER);

    for (index=0; index < no_of_handlers_per_event_type; index++)
    {
        if (f_auto_switch_handlers[event_type][index].wifi_event_desc == event_desc)
        {
            if (f_auto_switch_handlers[event_type][index].autoSwitchHandler != NULL)
            {
                EPGE_DBG(("AutoSwitchEventHandler : Invoking handler of mathing evet desc"));

                f_auto_switch_handlers[event_type][index].autoSwitchHandler(start_retry_timer,
                                                                            notify_event_to_app);
                break;
            }
        }
    }
    EPGE_EXIT_DBG(("AutoSwitchEventHandler "));
}

/******************************************************************************
 * Description      : Sorts the AP list based on signal strength
 *
 * Input Parameter  : ap_list       - list of Access Points
 *                    no_of_entries - no of APs in list
 *
 * Output Parameter : ap_list - sorted AP list
 * Return Value:    : None
 *
 *****************************************************************************/
static void SortPreferredAccessPointsBySignalStrength(VALID_AP_ENTRIES* ap_list, ULONG no_of_entries)
{
    ULONG index1 = 0;
    ULONG index2=0;
    VALID_AP_ENTRIES tmp={0};

    EPGE_ENTRY_DBG(("SortPreferredAccessPointsBySignalStrength "));

    for (index1=0; index1 < (no_of_entries-1); index1++)
    {
        for (index2=0; index2 < ((no_of_entries-1)-index1); index2++)
        {
            if (ap_list[index2].signal_strength <
                ap_list[index2+1].signal_strength)
            {
                {
                    tmp = ap_list[index2];
                    ap_list[index2] = ap_list[index2+1];
                    ap_list[index2+1] = tmp;
                }
            }
        }
    }

#if (defined _DEBUG  || defined WIN32)
    for (index1=0; index1<no_of_entries; index1++)
    {
        EPGE_DBG(("SortPreferredAccessPointsBySignalStrength: After sort AP[%d].Signal Strength %d",index1,
                                                           f_valid_ap_entries[index1].signal_strength));
        EPGE_DBG(("SortPreferredAccessPointsBySignalStrength: After sort AP[%d].persisted_ind %d",index1,
                                                         f_valid_ap_entries[index1].persisted_ind));
    }
#endif

    EPGE_EXIT_DBG(("SortPreferredAccessPointsBySignalStrength "));

}

/******************************************************************************
 * Description      : Populates the AP List with preferred APs
 *
 * Input Parameter  : wifi_scan_info_ex - List of scanned AP Info
 *                    scan_count - no of scan entries
 *
 * Output Parameter : None
 * Return Value:    : status = OK if success FAILURE status otherwise
 *
 *****************************************************************************/
static STATUS PopulateAPListForAutoSwitch(WIFI_SCAN_INFO_EX* wifi_scan_info_ex, ULONG scan_count)
{
    WIFI_PERSISTENT_INFO wifi_persistent_info = {0};
    ULONG persisted_ind = 0;
    ULONG scan_res_ind = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("PopulateAPListForAutoSwitch "));

    for(persisted_ind = 0; persisted_ind < EPGE_NV_WIFI_INFO_COUNT; persisted_ind++)
    {
#ifndef SAFEC_LIB_SUPPORT
        memset(&wifi_persistent_info,0,sizeof(WIFI_PERSISTENT_INFO));
#else
        if(EOK != memzero_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG((" memset_s failure.."));
            break;
        }
#endif
        if (OK != GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,persisted_ind))
        {
            EPGE_ERROR_DBG((" Persistent value retrival failure for index %d",persisted_ind));
            break;
        }

        EPGE_DBG(("PopulateAPListForAutoSwitch.. persisted_ind %d f_persistent_ind_of %d",persisted_ind, f_persistent_ind_of_dropped_ap));

        if (persisted_ind == f_persistent_ind_of_dropped_ap)
        {
            continue;
        }

        for (scan_res_ind=0; scan_res_ind<scan_count; scan_res_ind++)
        {
            if (OK == CompareMac(wifi_persistent_info.mac_address,
                                 wifi_scan_info_ex->scan_informations_ex[scan_res_ind].ap.mac_address))
            {
                EPGE_DBG(("PopulateAPListForAutoSwitch.. persisted_ind %d available now",persisted_ind));

                if (wifi_persistent_info.auto_connect_enabled == TRUE)
                {
                    /* Attempt to connect would have been made already
                    for Active preferred AP. So skip it while attempting
                    AP list retrieved from the scan result*/

                    EPGE_DBG(("PopulateAPListForAutoSwitch.. persisted_ind %d is ac enabled",persisted_ind));

                    if (wifi_persistent_info.is_active == FALSE)
                    {
                        f_valid_ap_entries[f_no_of_auto_switch_access_points].persisted_ind = persisted_ind;
                        f_valid_ap_entries[f_no_of_auto_switch_access_points++].signal_strength = wifi_scan_info_ex->scan_informations_ex[scan_res_ind].ap_info_ex.rx_signal_strength;
                        status = OK;
                        EPGE_DBG(("PopulateAPListForAutoSwitch.. persisted_ind %d added to valid list",f_no_of_auto_switch_access_points));
                    }
                }
                break;
            }
        }
    }

    EPGE_DBG(("PopulateAPListForAutoSwitch.. f_no_of_auto_switch_access_points = %d ",f_no_of_auto_switch_access_points));

    EPGE_DBG(("PopulateAPListForAutoSwitch.. status = %d ",status));
    EPGE_EXIT_DBG(("PopulateAPListForAutoSwitch "));
    return status;
}

/******************************************************************************
 * Description      : Handles the Scan compleed case
 *                    1. Fetches the scan result
 *                    2. Creates a list of persisted preferred APs
 *                       which are present in scan result
 *                    3. Sorts the list basd on signal strength
 *                    4. Connection request made to the preferred
 *                       AP with highest signal strength
 *                    5. If no valid preferred APs found,connection
 *                       request made to last active persisted AP
 *
 * Input Parameter  : device_handle - WIFI device handle
 * Output Parameter : None
 * Return Value:    : None
 *
 *****************************************************************************/
static void HandleScanCompletedStatus(UBYTE wifi_device_handle)
{
    WIFI_AP_SCAN_INFO_EX* p_ap_scan_info_ex = NULL;
    WIFI_SCAN_INFO_EX wifi_scan_info_ex = {0,};
    WIFI_GET_PARAM  wifi_get_param = {0, };
    ULONG scan_count = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("HandleScanCompletedStatus"));

    /* Get no of Access Points retrieved in scannning */
    if (WIFI_STATE_WPS_REGISTRATING != f_wifi_state)
    {
        wifi_get_param.num_scan_entries = &scan_count;
        status = APIWifiGetParam(wifi_device_handle,
                                 WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT,
                                 &wifi_get_param);
    }

    EPGE_DBG(("HandleScanCompletedStatus: Get_Scan_Count Status = %d, Scan result count %d",status, scan_count));

    if ( (OK == status) && (scan_count != 0))
    {
        /* Get scan results and result count can called in any state apart from WPS reg. */
        if (WIFI_STATE_WPS_REGISTRATING != f_wifi_state)
        {

            p_ap_scan_info_ex = (WIFI_AP_SCAN_INFO_EX*)APIMalloc(scan_count * sizeof(WIFI_AP_SCAN_INFO_EX));
            if (p_ap_scan_info_ex != NULL)
            {
                wifi_scan_info_ex.scan_informations_ex = p_ap_scan_info_ex;
                wifi_scan_info_ex.num_scan_results = scan_count;
                wifi_get_param.scan_info_ex = &wifi_scan_info_ex;
                status = APIWifiGetParam(wifi_device_handle,
                                         WIFI_GET_PARAM_SCAN_RESULT_EX,
                                         &wifi_get_param);
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("HandleScanCompletedStatus:  Failed to allocate memory for fetching scan result"));
            }
        }

        EPGE_DBG(("HandleScanCompletedStatus: Status = %d, Scan Info num_scan_results %d",
                                                status,wifi_scan_info_ex.num_scan_results));

        /******************************************************
           Loop through persisted AP entries and
           check if the entry is present in scanned AP list
           and populate the Auto Connect AP entries in a list
        ******************************************************/

        if((status == OK) && (EPGE_NV_WIFI_INFO_COUNT > 1))
        {
            status = PopulateAPListForAutoSwitch(&wifi_scan_info_ex, scan_count);

            f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_CONNECTING_TO_AP;

            if (f_no_of_auto_switch_access_points > 0)
            {
                /*****************************************************************
                 Re-order the preferrred AP list based on signal strength
                /****************************************************************/

                SortPreferredAccessPointsBySignalStrength(f_valid_ap_entries, f_no_of_auto_switch_access_points);

                f_pending_access_points_to_be_tried = f_no_of_auto_switch_access_points;

                /*****************************************************************
                  Attempt to connect to First AP in the Auto Connect AP list
                /****************************************************************/
                status = ConnectToPersistedAccessPoint(wifi_device_handle,
                                                   f_valid_ap_entries[FIRST_AC_AP_INDEX].persisted_ind);
            }
            else
            {
                EPGE_ERROR_DBG(("HandleScanCompletedStatus: AutoSwitch logic cannot be performed becoz no suitable APs to try.."));
                status = NOT_OK; /* This is required to notify the Auto switch failure to application */
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandleScanCompletedStatus:  AutoSwitch logic cannot be performed becoz of failure to retrieve the scan result.."));
        }
        if (p_ap_scan_info_ex != NULL)
        {
            APIFree(p_ap_scan_info_ex);
            p_ap_scan_info_ex = NULL;
        }
    }

    if ((scan_count == 0)||(status != OK))
    {
        NotifyWifiStatus(f_wifi_device_handle,
                         WIFI_EV_AUTO_SWITCH,
                         WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_WITH_FAILURE);

        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;

        ResetAutoSwitchData();

        status = ConnectToPersistedAccessPoint(f_wifi_device_handle, f_ap_to_try_on_auto_switch_exhaust);

        /* Notification to be done here once the required notify info is defined
           NotifyWifiStatus(wifi_device_handle, EV_WIFI_AUTOSWITCH_STATUS, WIFI_EVENT_DESC_AUTOSWITCH_FAILED); */
    }
    EPGE_DBG(("HandleScanCompletedStatus: Status %d",status));
    EPGE_EXIT_DBG(("HandleScanCompletedStatus"));
}

static STATUS ConnectToPersistedAccessPoint(UBYTE wifi_device_handle, LONG persisted_ap_ind)
{
    STATUS status = ERROR;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {0};
    WIFI_CONNECTION_INFO  wifi_connection_info = {{{ 0 }}};
    WIFI_AP_CREDENTIALS  ap_credentials = {{{ 0 }}};
    CLIENT_WIFI_TIMEOUT_CONFIG timeout_config = {0};

    EPGE_ENTRY_DBG(("ConnectToPersistedAccessPoint"));

    if (persisted_ap_ind != INVALID_INDEX)
    {
        status = GetPersistentWifiInfoUsingIndex(&wifi_persistent_info, persisted_ap_ind);

        if ((OK == status) && (WIFI_OPERATING_MODE_MANAGED == wifi_persistent_info.operating_mode))
        {
            if (OK == ENGAPIWifiGetAPCredentialsFromPersistentInfo(&wifi_persistent_info,
                      &ap_credentials))
            {
                /*Try to connect with retrieved access point information */
#ifndef SAFEC_SUPPORT
                memcpy(&wifi_connection_info.wifi_ap, &ap_credentials.ap, sizeof(WIFI_AP));
                memcpy(&wifi_connection_info.encryption_info, &ap_credentials.ap_connect,
                                                          sizeof(WIFI_AP_CONNECT_DETAILS));

#else
                if (EOK == memcpy_s(&wifi_connection_info.wifi_ap, sizeof(WIFI_AP),
                                 &ap_credentials.ap, sizeof(WIFI_AP)))
                {
                    if (EOK == memcpy_s(&wifi_connection_info.encryption_info, sizeof(WIFI_AP_CONNECT_DETAILS),
                           &ap_credentials.ap_connect, sizeof(WIFI_AP_CONNECT_DETAILS)))
                    {
                        status = OK;
                    }
                }
#endif
                if (OK == status)
                {
                    timeout_config.timeout_type = WIFI_TIMEOUT_AP_CONNECTION;
                    status = CLIENT_GetWifiTimeOutValues(&timeout_config);
                    if (OK == status)
                    {
                        wifi_connection_info.time_out_value = timeout_config.timeout;
                    }
                    status = ENGAPIWifiConnectToAccessPoint(wifi_device_handle, &wifi_connection_info,
                              wifi_persistent_info.connection_type);
                    if (status != OK)
                    {
                        EPGE_ERROR_DBG(("ConnectToPersistedAccessPoint : ENGAPIWifiConnectToAccessPoint returned status as %d", status));
                    }
                    else
                    {
                        f_wifi_is_req_from_user = FALSE;

                        EPGE_DBG(("ConnectToPersistedAccessPoint: Sent connect request for the given AP %s", wifi_persistent_info.access_point_name));
                    }
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ConnectToPersistedAccessPoint : Failed to fetch the AP credentials from Persisted storage", status));
            }
        }
        else
        {
            EPGE_DBG(("ConnectToPersistedAccessPoint : Given AP not found in persistent storage"));
        }

        if (f_auto_switch_state == WIFI_AUTO_SWITCH_STATE_CONNECTING_TO_AP)
        {
            f_pending_access_points_to_be_tried--;
        }
    }
    else
    {
        EPGE_DBG(("ConnectToPersistedAccessPoint :  AutoSwitch logic Exhaused *************"));
    }

    EPGE_EXIT_DBG(("ConnectToPersistedAccessPoint"));
    return status;
}

/******************************************************************************
 * Description      : Parse through the persisted AP list and provides info
 *                    about APs
 *
 * Input Parameter  : None
 *
 * Output Parameter : is_last_connected_AP_preferred,persisted_ind_of_last_connected_AP
 *                    no_of_preferred_APs,persisted_ind_of_lastPreferred_AP
 *
 * Return Value:    : None
 *
 *****************************************************************************/
static STATUS ParsePersistedAPListforAutoSwitch(BOOLEAN* is_last_connected_AP_preferred,
                                                               LONG* persisted_ind_of_last_connected_AP,
                                                               ULONG* no_of_preferred_APs,
                                                               LONG* persisted_ind_of_lastPreferred_AP)
{
    WIFI_PERSISTENT_INFO wifi_persistent_info = {0};
    LONG persisted_ind = 0;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ParsePersistedAPListforAutoSwitch "));

    *no_of_preferred_APs = 0;

    for(persisted_ind = 0; persisted_ind < EPGE_NV_WIFI_INFO_COUNT; persisted_ind++)
    {
#ifndef SAFEC_LIB_SUPPORT
        memset(&wifi_persistent_info,0, sizeof(WIFI_PERSISTENT_INFO));
#else
        if(EOK != memzero_s(&wifi_persistent_info, sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG(("ParsePersistedAPListforAutoSwitch :  memset_s failure.."));
            status = ERROR;
        }
#endif
        if (OK == status)
        {
            if (OK == GetPersistentWifiInfoUsingIndex(&wifi_persistent_info, persisted_ind))
            {
                EPGE_DBG(("ParsePersistedAPListforAutoSwitch: Persisted AP Info AP Name %s",
                                   wifi_persistent_info.access_point_name));
                EPGE_DBG(("ParsePersistedAPListforAutoSwitch: Persisted AP Info MAC Address %s",
                                   wifi_persistent_info.mac_address));
                if (wifi_persistent_info.is_active == TRUE)
                {
                    EPGE_DBG(("ParsePersistedAPListforAutoSwitch:AP %s which is at index %d is the last active one\n", wifi_persistent_info.access_point_name,persisted_ind));
                    *persisted_ind_of_last_connected_AP = persisted_ind;

                    if (wifi_persistent_info.auto_connect_enabled == TRUE)
                    {
                        *is_last_connected_AP_preferred = TRUE;
                        EPGE_DBG(("ParsePersistedAPListforAutoSwitch: Last connected AP is a preferred AP\n"));
                    }
                }
                if (wifi_persistent_info.auto_connect_enabled == TRUE)
                {
                    EPGE_DBG(("ParsePersistedAPListforAutoSwitch:  AP - %s is auto_connect_enabled",
                                       wifi_persistent_info.access_point_name));

                    (*no_of_preferred_APs)++;
                    *persisted_ind_of_lastPreferred_AP = persisted_ind;
                }
            }
            else
            {
                EPGE_DBG(("ParsePersistedAPListforAutoSwitch: Failed to fetch the persisted info of the given peristent index\n"));
            }
        }
    }

    EPGE_DBG(("ParsePersistedAPListforAutoSwitch: Status %d\n", status));
    EPGE_EXIT_DBG(("ParsePersistedAPListforAutoSwitch "));
    return status;
}

/******************************************************************************
 * Description      : Starts the scan for auto switch
 *
 * Input Parameter  : None
 *
 * Output Parameter : None
 *
 * Return Value:    : status = OK if success FAILURE otherwise
 *
 *****************************************************************************/
static STATUS InitiateScanForAutoSwitch(void)
{
    ULONG scan_timeout = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("InitiateScanForAutoSwitch"));

    f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_SCANNING;

    scan_timeout = ENGAPIWifiGetTimeOutValues(WIFI_TIMEOUT_AP_SCAN);

    if (scan_timeout == 0)
    {
        scan_timeout = REF_WIFI_SCAN_TIMEOUT;
    }

    /* start wifi scan and passing default scan timeout value as 9sec */
    if (OK != (status = ENGAPIWifiStartScan(f_wifi_device_handle, scan_timeout)))
    {
        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;

        EPGE_ERROR_DBG(("InitiateScanForAutoSwitch: Failed to intitate the scanning scan_status = %d", status));

        /**********************************************************************
           Fix me : If scan could not be initiated,do the pending action
           (like attempting to connect to last connected AP) here
        ***********************************************************************/
    }

    EPGE_DBG(("InitiateScanForAutoSwitch: Status %d\n", status));
    EPGE_EXIT_DBG(("InitiateScanForAutoSwitch"));
    return status;
}
/******************************************************************************
 * Description      : Handle Connection drop case for autoswitch
 *
 * Input Parameter  : device_handle - WIFI device handle
 *
 * Output Parameter : start_retry_timer - flag to indicate if retry required or not
 *                    notify_event_to_app - flag to indicate if notification application required or not
 *
 * Return Value:    : status = OK if success FAILURE otherwise
 *
 *****************************************************************************/
static STATUS HandleAutoSwitchOnConnectionDrop(UBYTE device_handle,
                                                            BOOLEAN* start_retry_timer,
                                                            BOOLEAN* notify_event_to_app)

{
    LONG persisted_ind_of_last_connected_AP = INVALID_INDEX;
    LONG persisted_ind_of_lastPreferred_AP = INVALID_INDEX;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {0};
    BOOLEAN is_last_connected_AP_preferred = FALSE;
    LONG persisted_ap_ind = INVALID_INDEX;
    ULONG no_of_preferred_APs = 0;
    USHORT wifi_info_index = 0;
    STATUS status = ERROR;

    EPGE_DBG(("HandleAutoSwitchOnConnectionDrop"));

    status = MapAPConnectionInfoToPersistentInfo(&wifi_persistent_info);

    if (OK == status)
    {
        /* In case of multiple wifi AP stored in NVRAM find index using MAC */
        if(EPGE_NV_WIFI_INFO_COUNT > ONE_WIFI_AP)
        {
            status = GetWifiInfoAndIndexUsingMac(wifi_persistent_info.mac_address,
                                                 &wifi_persistent_info,
                                                 &wifi_info_index);
        }
    }

    if (OK == status)
    {
        status = ParsePersistedAPListforAutoSwitch(&is_last_connected_AP_preferred,
                                          &persisted_ind_of_last_connected_AP,
                                          &no_of_preferred_APs,
                                          &persisted_ind_of_lastPreferred_AP);
        /*************************************************************************************
            If the dropped AP is preferred AP, initiate scanning
            if no of preferred AP is more than 2.
        *************************************************************************************/

        if ((OK == status) && (persisted_ind_of_last_connected_AP != INVALID_INDEX))
        {
            if (TRUE == ENGAPIWifiGetAutoSwitchApplicabilityStatus())
            {
                NotifyWifiStatus(f_wifi_device_handle,
                                 WIFI_EV_AUTO_SWITCH,
                                 WIFI_EVENT_DESC_AUTO_SWITCH_STARTED);
            }

            status = NOT_OK;
            if (wifi_persistent_info.auto_connect_enabled == TRUE)
            {
                if (no_of_preferred_APs > TWO_WIFI_AP)
                {
                    /******************************************
                        Connection drop notified for one of
                        the preferred APs.Initiate scanning
                     ******************************************/
                    f_persistent_ind_of_dropped_ap = wifi_info_index;

                    EPGE_ERROR_DBG(("HandleAutoSwitchOnConnectionDrop: Ap%d need to be excluded during auto switch ",
                                    f_persistent_ind_of_dropped_ap));

                    status = InitiateScanForAutoSwitch();
                }
                else if (TWO_WIFI_AP == no_of_preferred_APs)
                {
                    /******************************************
                        Connection drop notified for one of
                        the two preferred APs.Find persistent
                        index of the other preferred AP and
                        connect to that
                     ******************************************/

                    persisted_ap_ind = INVALID_INDEX;

                    status = GetPersistentIndOfPreferredApExceptGiven(&persisted_ap_ind, wifi_info_index);

                    if ((OK == status) && (persisted_ap_ind != INVALID_INDEX))
                    {
                        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_CONNECTING_TO_AP;

                        status = ConnectToPersistedAccessPoint(f_wifi_device_handle, persisted_ap_ind);
                        EPGE_DBG(("HandleAutoSwitchOnConnectionDrop:f_auto_switch_state %d", f_auto_switch_state));

                    }
                }
                else
                {
                    /**********************************************
                      Connection of the only available preferred
                      AP dropped.Move to IDLE state and allow retry
                    ***********************************************/
                    f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;
                }
            }
            else
            {

                /**********************************************
                  Connection drop notified for non-preferred AP
                  If more than one preferred AP present in NVRAM
                  initiate scanning
                ***********************************************/
                if (no_of_preferred_APs > ONE_WIFI_AP)
                {
                    f_persistent_ind_of_dropped_ap = wifi_info_index;

                    EPGE_ERROR_DBG(("HandleAutoSwitchOnConnectionDrop: Ap%d need to be excluded during auto switch ",
                                     f_persistent_ind_of_dropped_ap));

                    status = InitiateScanForAutoSwitch();
                }
                else if (ONE_WIFI_AP == no_of_preferred_APs)
                {
                    /***************************************
                        Connection drop notified for a non
                        preferred AP.Find persistent index of
                        the preferred AP and connect to that
                     ***************************************/

                    persisted_ap_ind = INVALID_INDEX;

                    status = GetPersistentIndOfPreferredApExceptGiven(&persisted_ap_ind, INVALID_INDEX);

                    if (persisted_ap_ind != INVALID_INDEX)
                    {
                        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_CONNECTING_TO_AP;

                        status = ConnectToPersistedAccessPoint(f_wifi_device_handle, persisted_ap_ind);
                        EPGE_DBG(("HandleAutoSwitchOnConnectionDrop:f_auto_switch_state %d", f_auto_switch_state));
                    }
                    else
                    {
                        status = NOT_OK;
                    }
                }
            }

            if (OK == status)
            {
                /***************************************************
                  Connection request is made to one of the access
                  points based auto switch algorithm. So no need to
                  retry the last connected Access point
                 ***************************************************/
                *start_retry_timer = FALSE;
            }
            else
            {
                NotifyWifiStatus(f_wifi_device_handle,
                                 WIFI_EV_AUTO_SWITCH,
                                 WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_WITH_FAILURE);
            }
        }
        else
        {
            f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;
            EPGE_DBG(("HandleAutoSwitchOnConnectionDrop: Further Scan not applicable"));
        }
    }
    else
    {
        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;
        EPGE_ERROR_DBG(("HandleAutoSwitchOnConnectionDrop: Could not fetch the scan results"));
    }

    EPGE_DBG(("HandleAutoSwitchOnConnectionDrop:Status %d", status));
    EPGE_EXIT_DBG(("HandleAutoSwitchOnConnectionDrop"));
    return status;
}

/******************************************************************************
 * Description      : Starts scanning on bootup if the criteria is met
 *
 * Input Parameter  : device_handle - WIFI device handle
 * Output Parameter : None
 * Return Value:    : status = OK if success FAILURE status otherwise
 *
 *****************************************************************************/
static STATUS HandleAutoSwitchForBootup(UBYTE device_handle)
{
    STATUS status = ERROR;
    BOOLEAN is_last_connected_AP_preferred = FALSE;
    LONG persisted_ind_of_last_connected_AP = INVALID_INDEX;
    LONG persistent_ap_index_to_connect = INVALID_INDEX;
    ULONG no_of_preferred_APs = 0;
    LONG persisted_ind_of_lastPreferred_AP = INVALID_INDEX;

    EPGE_ENTRY_DBG(("HandleAutoSwitchForBootup"));

    if (f_wifi_power_state == WIFI_POWER_MODE_ON)
    {
        status = ParsePersistedAPListforAutoSwitch(&is_last_connected_AP_preferred,
                                          &persisted_ind_of_last_connected_AP,
                                          &no_of_preferred_APs,
                                          &persisted_ind_of_lastPreferred_AP);

        /*** Check if last connected AP index is valid ***/
        if ((OK == status) && (persisted_ind_of_last_connected_AP != INVALID_INDEX))
        {
            f_ap_to_try_on_auto_switch_exhaust = persisted_ind_of_last_connected_AP;

            if (TRUE == ENGAPIWifiGetAutoSwitchApplicabilityStatus())
            {
                NotifyWifiStatus(f_wifi_device_handle,
                                 WIFI_EV_AUTO_SWITCH,
                                 WIFI_EVENT_DESC_AUTO_SWITCH_STARTED);
            }

            /*************************************************************************************
                Connect to last connected non-preferred AP ,if No preferred APs found in NVRAM,
                If last connected AP is preferred one, Try to connect ot the same
            *************************************************************************************/
            if ((no_of_preferred_APs <= ONE_WIFI_AP) || (is_last_connected_AP_preferred == TRUE))
            {

                if ((no_of_preferred_APs == ONE_WIFI_AP) && (is_last_connected_AP_preferred == FALSE))
                {
                    persistent_ap_index_to_connect = persisted_ind_of_lastPreferred_AP;
                }
                else
                {
                    persistent_ap_index_to_connect = persisted_ind_of_last_connected_AP;
                }

                f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_INIT;
                status = ConnectToPersistedAccessPoint(device_handle, persistent_ap_index_to_connect);

                if (status != OK)
                {
                    EPGE_ERROR_DBG(("HandleAutoSwitchForBootup: Failed to connect to the AP  status %d", status));

                    /**********************************************************************
                        Fix me : If connection not attempted, do the pending action here
                    ***********************************************************************/
                }
            }
            else
            {
                /*************************************************************************************
                    Initiate scanning if mutiple preferred APs present in NVRAM and
                    last connected AP is not preferred one
                *************************************************************************************/
                status = InitiateScanForAutoSwitch();
            }

            if (NOT_OK == status )
            {
                NotifyWifiStatus(f_wifi_device_handle,
                                 WIFI_EV_AUTO_SWITCH,
                                 WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_WITH_FAILURE);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandleAutoSwitchForBootup: Failed to find the Last connected AP = %d", status));
            f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_IDLE;
        }
    }
    else
    {
        EPGE_DBG(("HandleAutoSwitchForBootup: WIFI not yet enabled"));
        f_auto_switch_state = WIFI_AUTO_SWITCH_STATE_DISABLED;
    }

    EPGE_DBG(("HandleAutoSwitchForBootup:Status %d", status));
    EPGE_EXIT_DBG(("HandleAutoSwitchForBootup"));
    return status;
}

/************************************************************************************
 * Description      : Parses Access point details in NVRAM and derives the
 *                    status of auto siwtch applicability
 *
 *                    As per requirement, auto switch is applicable based on
 *                    certain conditions of the Access points in NVRAM
 *
 *                    Following are the cases in which auto switch is not applicable
 *                    ***************************************************************
 *                    1. If last connected AP is preferred and there is only one
 *                       preferred AP in the NVRAM
 *
 *                    2. If last connected AP is non-preferred and there is no
 *                       preferred AP in the NVRAM
 *
 *                    3. Not able to find last successfully connected AP
 *                    ***************************************************************
 * Input Parameter  : None
 * Output Parameter : None
 * Return Value:    : None
 *
 *************************************************************************************/
static void UpdateAutoSwitchApplicabilityStatus(void)
{
    STATUS status = ERROR;
    BOOLEAN is_last_connected_AP_preferred = FALSE;
    LONG persisted_ind_of_last_connected_AP = INVALID_INDEX;
    ULONG no_of_preferred_APs = 0;
    LONG persisted_ind_of_lastPreferred_AP = INVALID_INDEX;
    BOOLEAN is_auto_switch_applicable = FALSE;

    EPGE_ENTRY_DBG(("UpdateAutoSwitchApplicabilityStatus "));


    status = ParsePersistedAPListforAutoSwitch(&is_last_connected_AP_preferred,
                                      &persisted_ind_of_last_connected_AP,
                                      &no_of_preferred_APs,
                                      &persisted_ind_of_lastPreferred_AP);

    if ((OK == status)&&
        (persisted_ind_of_last_connected_AP != INVALID_INDEX))
    {
        is_auto_switch_applicable = TRUE;

        if ((FALSE == is_last_connected_AP_preferred))
        {
            if (0 == no_of_preferred_APs)
            {
                is_auto_switch_applicable = FALSE;
            }
        }
        else if (ONE_WIFI_AP == no_of_preferred_APs)
        {
            is_auto_switch_applicable = FALSE;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("UpdateAutoSwitchApplicabilityStatus :Failed to parse the NVRAM WIFI entries status %s, persisted_ind_of_last_connected_AP %d",status, persisted_ind_of_last_connected_AP));
    }

    WIFI_MODULE_LOCK;
    f_is_auto_switch_applicable = is_auto_switch_applicable;
    WIFI_MODULE_UNLOCK;


    EPGE_DBG(("UpdateAutoSwitchApplicabilityStatus : status %s, is_auto_switch_applicable %d",status, is_auto_switch_applicable));

    EPGE_EXIT_DBG(("UpdateAutoSwitchApplicabilityStatus "));
}

/*Start Timer for mesh router roaming delay handling.
  Need to delay few seconds before MW wifi auto switch functionality,
  so that driver can switch to another mesh node if available.
  */
static void StartMeshRoamingTimer(_in_ ULONG time_out)
{
    /*Stop the timer if already created*/
    StopMeshRoamingTimer();
    /*Start the connection retry timer*/
    TIMERUTIL_StartTimer(&f_mesh_roaming_timer_id,
                             time_out,
                             DoWifiAutoSwitchOnTimerExpire, NULL);
    EPGE_DBG(("StartMeshRoamingTimer timeout =%d mesh_roaming_timer_id:%ld", time_out, f_mesh_roaming_timer_id));
}

/*Stop Timer for mesh router roaming handling */
static void StopMeshRoamingTimer(void)
{
    EPGE_ENTRY_DBG(("StopMeshRoamingTimer"));
    if (INVALID_TIMER_ID != f_mesh_roaming_timer_id)
    {
        EPGE_DBG(("StopMeshRoamingTimer stopping the timer_id:%ld",f_mesh_roaming_timer_id));
        TIMERUTIL_StopTimer(f_mesh_roaming_timer_id);
        f_mesh_roaming_timer_id = INVALID_TIMER_ID;
    }
    EPGE_EXIT_DBG(("StopMeshRoamingTimer"));
}

/*Timer callback for mesh router roaming handling
  On Timer expiry, MW can start wifi auto switch operation.
  */
static STATUS DoWifiAutoSwitchOnTimerExpire(_in_ TAG user_data)
{
    BOOLEAN isAutoSwitchApplicable = FALSE;
    BOOLEAN start_retry_timer = TRUE;
    BOOLEAN notify_event_to_app = FALSE;
    STATUS status = ERROR;

    EPGE_DBG(("DoWifiAutoSwitchOnTimerExpire"));
    f_mesh_roaming_timer_id = INVALID_TIMER_ID;

    if (WIFI_STATE_CONNECTED == f_wifi_state)
    {
        EPGE_DBG(("Mesh roaming got connected success, no need for MW wifi auto switch"));
        return OK;
    }

    status = CheckIsAutoSwitchApplicable(&isAutoSwitchApplicable);

    if ((OK == status) && (TRUE == isAutoSwitchApplicable))
    {
        status = HandleAutoSwitchOnConnectionDrop(f_wifi_device_handle,
                                         &start_retry_timer,
                                         &notify_event_to_app);
        if (start_retry_timer == TRUE)
        {
            StartConnectionRetryTimer(f_ap_connect_retries.time_out);
        }
    }
    else
    {
        EPGE_DBG(("DoWifiAutoSwitchOnTimerExpire: Auto switch is not applicable"));

        StartConnectionRetryTimer(f_ap_connect_retries.time_out);
    }

    return OK;
}

#endif

/*Retry access point connection over boot/device attach*/
static STATUS RetryAccessPointConnection(_in_ UBYTE device_handle)
{
    STATUS  status = ERROR;
    WIFI_AP_CREDENTIALS  ap_credentials = {{{ 0 }}};
    WIFI_CONNECTION_INFO  wifi_connection_info = {{{ 0 }}};
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    CLIENT_WIFI_TIMEOUT_CONFIG timeout_config = {0};
    USHORT wifi_info_index = 0;

    EPGE_DBG((" WIFI Engine RetryAccessPointConnection device_handle = %d", device_handle));

    if(GetActiveWifiInfoIndex(&wifi_info_index) != OK)
    {
        EPGE_ERROR_DBG(("GetActiveWifiInfoIndex failed to get acive wifi from persistent store"));
    }
    else
    {
        status = GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index);
    }
    if ((OK == status) && (WIFI_OPERATING_MODE_MANAGED == wifi_persistent_info.operating_mode))
    {
        if (OK == ENGAPIWifiGetAPCredentialsFromPersistentInfo(&wifi_persistent_info,
                  &ap_credentials))
        {
            /*Try to connect with retrieved access point information */
            memcpy(&wifi_connection_info.wifi_ap, &ap_credentials.ap,
                   sizeof(WIFI_AP));
            memcpy(&wifi_connection_info.encryption_info,
                   &ap_credentials.ap_connect, sizeof(WIFI_AP_CONNECT_DETAILS));
            timeout_config.timeout_type = WIFI_TIMEOUT_AP_CONNECTION;
            status = CLIENT_GetWifiTimeOutValues(&timeout_config);
            if (OK == status)
            {
                wifi_connection_info.time_out_value = timeout_config.timeout;
            }
            status = ENGAPIWifiConnectToAccessPoint(device_handle, &wifi_connection_info,
                      wifi_persistent_info.connection_type);
            if (OK == status)
            {
                /* Internally triggered from middleware - Retry call from MW
                 * when connection established notificaiton comes, that time
                 * should not be updated
                 */
                f_wifi_is_req_from_user = FALSE;
            }
        }
    }

    return status;
}

/*Timer callback for AP connection retry */
static STATUS DoWifiConnectionRetryOnTimerExpire(_in_ TAG user_data)
{
    EPGE_DBG(("DoWifiConnectionRetryOnTimerExpire f_ap_connect_retries.retries =%d f_wifi_state: %d",
              f_ap_connect_retries.retries, f_wifi_state));

    if ((WIFI_STATE_CONNECTION_DROP == f_wifi_state) && (f_ap_connection_timer_id != INVALID_TIMER_ID))
    {
        /*retry for connection to an access point */
        RetryAccessPointConnection(f_wifi_device_handle);
    }
    else
    {
        /*Stop the timer */
        StopConnectionRetryTimer();
    }
    return OK;
}

/* Function to fill persistent info structure from connection information */
static STATUS MapAPConnectionInfoToPersistentInfo(
    _out_ WIFI_PERSISTENT_INFO* wifi_persistent_info)
{
    STATUS  status = ERROR;
    WIFI_AP connected_ap_info = {{0}};
    WIFI_GET_AP_BAND_INFO ap_band_info = {{0}};


    if (NULL != wifi_persistent_info)
    {
        /*Filling ap_credentials from persistent info */
        memcpy(wifi_persistent_info->access_point_name,
               f_ap_connection_info.connection_info.wifi_ap.access_point_name,
               WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        /*In case of manual connection, application doesn't pass the mac address for the connected access point.
                  So update the mac address of connected AP explicitly in case of manual connection*/
        if (f_ap_connection_info.connection_type == WIFI_CONNECTION_TYPE_MANUAL)
        {
            status = ENGAPIWifiGetConnectedAPInfo(f_wifi_device_handle,&connected_ap_info);
            if (OK == status)
            {
                memcpy(wifi_persistent_info->mac_address,
                   connected_ap_info.mac_address,
                   WIFI_MAC_ADDR_MAX_LENGTH);
                memcpy(f_ap_connection_info.connection_info.wifi_ap.mac_address,
                    connected_ap_info.mac_address,WIFI_MAC_ADDR_MAX_LENGTH);
            }
        }
        else
        {
            memcpy(wifi_persistent_info->mac_address,
                   f_ap_connection_info.connection_info.wifi_ap.mac_address,
                   WIFI_MAC_ADDR_MAX_LENGTH);
        }
        wifi_persistent_info->encryption_type =
            f_ap_connection_info.connection_info.encryption_info.encryption_type;
        wifi_persistent_info->connection_type =
            f_ap_connection_info.connection_type;
        wifi_persistent_info->wifi_enable = f_ap_connection_info.wifi_enable;
        wifi_persistent_info->operating_mode =
            f_ap_connection_info.operating_mode;
        wifi_persistent_info->mesh_roaming_enabled = f_ap_connection_info.mesh_roaming_enabled;

        /* AP operating band details i.e 2.4/5Ghz*/
#ifndef SAFEC_LIB_SUPPORT
        memcpy(ap_band_info.mac_addr,wifi_persistent_info->mac_address,
                    WIFI_MAC_ADDR_MAX_LENGTH);
#else
        memcpy_s(ap_band_info.mac_addr,WIFI_MAC_ADDR_MAX_LENGTH,
                    wifi_persistent_info->mac_address,WIFI_MAC_ADDR_MAX_LENGTH);
#endif

        /*
        ** The below code for saving band info is placed under switch "FEATURE_WIFI_AUTO_SWITCH_SUPPORT"
        ** temporarily and will be put later under an appropriate switch
        */
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        status = GetConnectedWifiAPBandInfo(f_wifi_device_handle, &ap_band_info);
        if(OK == status)
        {
            if(ap_band_info.band_info == WIFI_FREQUENCY_BAND_5GHZ)
            {
                wifi_persistent_info->rf_band = TRUE;
            }
            else
            {
                wifi_persistent_info->rf_band = FALSE;
            }
        }
#endif

        switch (f_ap_connection_info.connection_info.encryption_info.encryption_type)
        {
        case WIFI_ENCRYPTION_NONE:
        case WIFI_ENCRYPTION_UNSUPPORTED:
            break;
        case WIFI_ENCRYPTION_WEP64:
            wifi_persistent_info->wep_auth_alg =
                f_ap_connection_info.connection_info.encryption_info.encryption.
                wifi_wep64.auth_alg;
            memcpy(wifi_persistent_info->encryption_key,
                   f_ap_connection_info.connection_info.encryption_info.
                   encryption.wifi_wep64.key, WIFI_WEP64_KEY_MAX_LENGTH);
            break;
        case WIFI_ENCRYPTION_WEP128:
            wifi_persistent_info->wep_auth_alg =
                f_ap_connection_info.connection_info.encryption_info.encryption.
                wifi_wep128.auth_alg;
            memcpy(wifi_persistent_info->encryption_key,
                   f_ap_connection_info.connection_info.encryption_info.
                   encryption.wifi_wep128.key, WIFI_WEP128_KEY_MAX_LENGTH);
            break;
        case WIFI_ENCRYPTION_WPA:
        case WIFI_ENCRYPTION_WPA2:
        case WIFI_ENCRYPTION_WPA2_MIXED:
            wifi_persistent_info->ascii_enable =
                f_ap_connection_info.connection_info.encryption_info.encryption.
                wifi_wpa.is_ascii;

            if (wifi_persistent_info->ascii_enable)
            {
                memcpy(wifi_persistent_info->encryption_key,
                f_ap_connection_info.connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,
                WIFI_WPA_ASCII_KEY_MAX_LENGTH);
            }
            else
            {
                memcpy(wifi_persistent_info->encryption_key,
                f_ap_connection_info.connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pre_shared_key,
                WIFI_WPA_KEY_MAX_LENGTH);
            }
            break;
        }
        status = OK;
    }
    return status;
}

/*Stop Timer for connection retry handling */
static void StopConnectionRetryTimer(void)
{
    EPGE_ENTRY_DBG(("StopConnectionRetryTimer"));
    if (INVALID_TIMER_ID != f_ap_connection_timer_id)
    {
        TIMERUTIL_StopTimer(f_ap_connection_timer_id);
        f_ap_connection_timer_id = INVALID_TIMER_ID;
    }
    EPGE_EXIT_DBG(("StopConnectionRetryTimer"));
}

/*Get the first Persistant AP/Prefered AP which has been present in the AutoConnectlist*/
static STATUS GetPreferedBootupAccessPoint(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info, _in_ LONG *new_index)
{
    USHORT wifi_index = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("GetPreferedBootupAccessPoint"));
    if( EPGE_NV_WIFI_INFO_COUNT > 1 )
    {
        for(wifi_index = 0; wifi_index < EPGE_NV_WIFI_INFO_COUNT; wifi_index++)
        {

            if (OK != GetPersistentWifiInfoUsingIndex(wifi_persistent_info, wifi_index))
            {
                EPGE_ERROR_DBG(("GetPreferedBootupAccessPoint : Persistent value retrival completed..index=%d",wifi_index));
                break;
            }

            if(wifi_persistent_info->auto_connect_enabled == TRUE)
            {
                EPGE_DBG(("GetPreferedBootupAccessPoint :Index [%d] is auto connect enabled", wifi_index));
                *new_index = wifi_index;
                status = OK;
                break;
            }
        }
    }
    /* legacy projects where EPGE_NV_WIFI_INFO_COUNT is set to 1 */
    else if(EPGE_NV_WIFI_INFO_COUNT == 1)
    {
        *new_index = 0;
        status = OK;
    }
    /* when EPGE_NV_WIFI_INFO_COUNT is 0 */
    else
    {
        EPGE_ERROR_DBG(("GetPreferedBootupAccessPoint : No saved AP's in NVRAM "));
    }

    EPGE_EXIT_DBG(("GetPreferedBootupAccessPoint"));
    return status;
}

/*Get WiFi presistent info using Index*/
static STATUS GetPersistentWifiInfoUsingIndex(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info, _in_ USHORT wifi_info_index)
{
    STATUS  status = ERROR;
    NVRAM_WIFI_INFO  nv_info = { 0 };

    EPGE_DBG(("GetPersistentWifiInfoUsingIndex index[%u]",wifi_info_index));

    if (OK == STORAGE_GetWifiInformation(&nv_info,wifi_info_index))
    {
        EPGE_DBG(("wifi_persistent_info:access_point_name =%s",
                  nv_info.access_point_name));
#ifndef SAFEC_LIB_SUPPORT
        memcpy(wifi_persistent_info->access_point_name,
               nv_info.access_point_name,
               WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy(wifi_persistent_info->mac_address, nv_info.mac_address,
               WIFI_MAC_ADDR_MAX_LENGTH);
#else
        memcpy_s(wifi_persistent_info->access_point_name,WIFI_ACCESS_POINT_NAME_MAX_LENGTH,
               nv_info.access_point_name,
               WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy_s(wifi_persistent_info->mac_address,WIFI_MAC_ADDR_MAX_LENGTH,
               nv_info.mac_address,WIFI_MAC_ADDR_MAX_LENGTH);
#endif
        wifi_persistent_info->connection_type = nv_info.connection_type;
        wifi_persistent_info->encryption_type = nv_info.encryption_type;
        /*filling wifi status flag information
        1 bit : operating mode (0: managed mode, 1: Master mode)
        2 bit : wep auth algorithms
        3 bit : ascii enable (0:False, 1:True)
        4 bit : wifi enable (0:False, 1:True)
        5 bit : is currently active AP (0:False, 1:True)
        6 bit : auto conect enable (0:False, 1:True)
        7 bit : AP operation band (1: 5Ghz, 0: 2.4Ghz)
        8 bit : mesh roaming enabled status (1: enable, 0:Disable)*/

        if(nv_info.status_flag & WIFI_STATUS_OPERATING_MODE_MASK)
        {
            wifi_persistent_info->operating_mode = WIFI_OPERATING_MODE_MASTER;
        }
        else
        {
            wifi_persistent_info->operating_mode = WIFI_OPERATING_MODE_MANAGED;
        }

        if(nv_info.status_flag & WIFI_STATUS_WEP_AUTH_MASK)
        {
            wifi_persistent_info->wep_auth_alg = WIFI_WEP_AUTH_ALG_SHARED_KEY;
        }
        else
        {
            wifi_persistent_info->wep_auth_alg = WIFI_WEP_AUTH_ALG_OPEN;
        }
        wifi_persistent_info->ascii_enable = (nv_info.status_flag & WIFI_STATUS_ASCII_ENABLE_MASK) >> 2;
        wifi_persistent_info->wifi_enable = (nv_info.status_flag & WIFI_STATUS_MODE_ENABLE_MASK) >> 3;
        wifi_persistent_info->is_active = ((nv_info.status_flag & WIFI_STATUS_IS_ACTIVE_MASK) ? TRUE : FALSE);
        wifi_persistent_info->auto_connect_enabled = (nv_info.status_flag & WIFI_STATUS_IS_AUTO_CONNECT_MASK) >> 5;
        wifi_persistent_info->rf_band = ((nv_info.status_flag & WIFI_STATUS_RF_BAND_5GHZ_MASK) ? TRUE : FALSE);
        wifi_persistent_info->mesh_roaming_enabled = (nv_info.status_flag & WIFI_STATUS_MESH_ROAMING_ENABLE_MASK) >> 7;
        /* Ascii or non-ascii encryption key comes into use case for WPA/WPA2
           encrytpioin types. If the encryption key is ASCII then the max data
           copied into the buffer should be 64 bytes(WIFI_WPA_ASCII_KEY_MAX_LENGTH),
           else if its a non-ascii key then 32 bytes(WIFI_WPA_KEY_MAX_LENGTH).
        */
        if (wifi_persistent_info->ascii_enable)
        {
#ifndef SAFEC_LIB_SUPPORT
            memcpy(wifi_persistent_info->encryption_key, nv_info.encryption_key,
                   WIFI_WPA_ASCII_KEY_MAX_LENGTH);
#else
            memcpy_s(wifi_persistent_info->encryption_key,WIFI_WPA_ASCII_KEY_MAX_LENGTH,
                   nv_info.encryption_key,WIFI_WPA_ASCII_KEY_MAX_LENGTH);
#endif
        }
        else
        {
#ifndef SAFEC_LIB_SUPPORT
            memcpy(wifi_persistent_info->encryption_key, nv_info.encryption_key,
                   WIFI_WPA_KEY_MAX_LENGTH);
#else
            memcpy_s(wifi_persistent_info->encryption_key,WIFI_WPA_KEY_MAX_LENGTH,
                   nv_info.encryption_key,WIFI_WPA_KEY_MAX_LENGTH);
#endif
        }

        if (NV_WIFI_CONNECTION_TYPE_NONE == nv_info.connection_type)
        {
            /*Check for default WIFI persistent info and tell the status
            to EPG not to try connection attempt with this persistent info */
            return (STATUS)DEFAULT_WIFI_PERSISTENT_INFO;
        }
        else
        {
            status = OK;
        }
    }
    EPGE_DBG(("GetPersistentWifiInfoUsingIndex status %d", status));

    return status;
}


/*Get WiFi presistent info index using MAC*/
static STATUS GetPersistentWiFiIndexUsingMac(_in_ UBYTE *accesspoint_mac, _out_ USHORT *wifi_info_index, UBYTE *auto_connect_enabled)
{
    USHORT nv_index = 0;
    STATUS status = OK;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};

    for(nv_index = 0; nv_index < EPGE_NV_WIFI_INFO_COUNT; nv_index++)
    {
#ifndef SAFEC_LIB_SUPPORT
        memset(&wifi_persistent_info,0,sizeof(WIFI_PERSISTENT_INFO));
#else
        if(EOK != memzero_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG(("GetPersistentWiFiIndexUsingMac : memzero_s failure.."));
            status = NOT_OK;
            break;
        }
#endif
        if (OK != GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,nv_index))
        {
            EPGE_ERROR_DBG(("GetPersistentWiFiIndexUsingMac : Persistent value retrival completed.."));
            status = NOT_OK;
            break;
        }
        if( (wifi_persistent_info.access_point_name[0] != '\0') &&
            (CompareMac(accesspoint_mac,wifi_persistent_info.mac_address) == OK ) )
        {
            /********************************************************
                To reduce NVRAM access and to get both values
                (auto_connect_enabled and index) in single scan of
                NVRAM, auto_connect_enabled is added in API argument
                and updated here
            *********************************************************/
            *auto_connect_enabled = wifi_persistent_info.auto_connect_enabled;
            EPGE_DBG(("GetPersistentWiFiIndexUsingMac [AP=%s] [auto connect =%d] status %d",wifi_persistent_info.access_point_name,*auto_connect_enabled, status));
            break;
        }
    }

    if(nv_index == EPGE_NV_WIFI_INFO_COUNT)
    {
        EPGE_ERROR_DBG(("GetPersistentWiFiIndexUsingMac : Matching MAC Persistent value retrival failure.."));
        status = NOT_OK;
    }

    if(status == OK)
    {
        *wifi_info_index = nv_index;
    }

    return status;
}

/*Set WiFi presistent info to given index*/
static STATUS SetPersistentWifiInfoUsingIndex(_in_ WIFI_PERSISTENT_INFO *wifi_persistent_info, _in_ USHORT wifi_info_index)
{
    STATUS  status = ERROR;
    NVRAM_WIFI_INFO  nv_info = {0, };
    UBYTE status_flag = 0;
    UBYTE mask = 1;

    EPGE_DBG(("SetPersistentWifiInfoUsingIndex index[%u]",wifi_info_index));
#if (defined _DEBUG  || defined WIN32)
    PrintPersistentInfo(*wifi_persistent_info);
#endif
    if (NULL != wifi_persistent_info)
    {
        if (wifi_persistent_info->ascii_enable)
        {
#ifndef SAFEC_LIB_SUPPORT
            memcpy(nv_info.encryption_key, wifi_persistent_info->encryption_key,
                   WIFI_WPA_ASCII_KEY_MAX_LENGTH);
#else
            memcpy_s(nv_info.encryption_key, WIFI_WPA_ASCII_KEY_MAX_LENGTH,
                   wifi_persistent_info->encryption_key, WIFI_WPA_ASCII_KEY_MAX_LENGTH);
#endif
        }
        else
        {
#ifndef SAFEC_LIB_SUPPORT
            memcpy(nv_info.encryption_key, wifi_persistent_info->encryption_key,
                   WIFI_WPA_KEY_MAX_LENGTH);
#else
            memcpy_s(nv_info.encryption_key, WIFI_WPA_KEY_MAX_LENGTH,
                   wifi_persistent_info->encryption_key, WIFI_WPA_KEY_MAX_LENGTH);
#endif`
        }

#ifndef SAFEC_LIB_SUPPORT
        memcpy(nv_info.access_point_name,
               wifi_persistent_info->access_point_name,
               WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy(nv_info.mac_address, wifi_persistent_info->mac_address,
               WIFI_MAC_ADDR_MAX_LENGTH);
#else
        memcpy_s(nv_info.access_point_name, WIFI_ACCESS_POINT_NAME_MAX_LENGTH,
               wifi_persistent_info->access_point_name, WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy_s(nv_info.mac_address, WIFI_MAC_ADDR_MAX_LENGTH,
               wifi_persistent_info->mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
#endif
        nv_info.connection_type = wifi_persistent_info->connection_type;
        nv_info.encryption_type = wifi_persistent_info->encryption_type;
        if (WIFI_OPERATING_MODE_MANAGED == wifi_persistent_info->operating_mode)
        {
            status_flag = 0;
        }
        else
        {
            status_flag = 1;
        }
        if (WIFI_WEP_AUTH_ALG_OPEN == wifi_persistent_info->wep_auth_alg)
        {
            status_flag |= ((mask << 1) & 0);
        }
        /* Keeping this else under comment still for reference.
           Note ((mask << 1) & 1) is always 0 irrespective of operand
        else
        {
            status_flag |= ((mask << 1) & 1);
        }*/
        status_flag |= (wifi_persistent_info->ascii_enable << 2);
        status_flag |= (wifi_persistent_info->wifi_enable << 3);

        if( (EPGE_NV_WIFI_INFO_COUNT <= 1) /* legacy flow to work without setting is_active*/
            || (wifi_persistent_info->is_active == TRUE) )
        {
            status_flag |= (mask << 4);
        }

        if(EPGE_NV_WIFI_INFO_COUNT > 1)
        {
            /*5th bit indication for user preference, whether AP is selected for auto connect*/
            status_flag |= (wifi_persistent_info->auto_connect_enabled << 5);

            /*If the 6th bit is set that indicates the AP is 5Ghz else its 2.4Ghz */
            if(wifi_persistent_info->rf_band == TRUE)
            {
                status_flag |= (mask << 6);
            }
        }

        /* 7th bit will indication for mesh roaming enabled status */
        status_flag |= (wifi_persistent_info->mesh_roaming_enabled << 7);

        nv_info.status_flag = status_flag;
        /*write wifi info in to peristent memory */
        status = STORAGE_PutWifiInformation(&nv_info,wifi_info_index);

        /* Should be called only after updating information into NVRAM */
        SetWiFiDownloadParams(&nv_info);
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        UpdateAutoSwitchApplicabilityStatus();
#endif
        EPGE_DBG(("SetPersistentWifiInfoUsingIndex wifi_info_index [%d] auto[%d] band[%d] [mesh_roaming=%d] [flag= 0x%X]", wifi_info_index,wifi_persistent_info->auto_connect_enabled,wifi_persistent_info->rf_band,wifi_persistent_info->mesh_roaming_enabled,nv_info.status_flag));
    }
    EPGE_DBG(("wifi_persistent_info:access_point_name =%s",
              nv_info.access_point_name));

    EPGE_DBG(("SetPersistentWifiInfoUsingIndex status %d", status));
    return status;
}

static void SetWiFiDownloadParams(_in_ NVRAM_WIFI_INFO *wifi_info)
{
    STATUS status = ERROR;
    WIFI_PARAMS wifi_params = {0};
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;
    USHORT curr_bl2_ver = 0x0;
    UBYTE mac[FDCA_WIFI_AP_MAC_ADDR_MAX_LEN] = {0};
    UBYTE mesh_mac_first_byte = 0x02;
    int32_t roaming_supported_bl2_ver = 0;

    if (NULL != wifi_info)
    {
#ifndef SAFEC_LIB_SUPPORT
        memcpy(wifi_params.ssid_name, wifi_info->access_point_name, FDCA_WIFI_AP_NAME_MAX_LEN);
        memcpy(wifi_params.ssid_key, wifi_info->encryption_key, FDCA_WIFI_ENCRYPTION_KEY_MAX_LEN);
        memcpy(wifi_params.mac, wifi_info->mac_address, FDCA_WIFI_AP_MAC_ADDR_MAX_LEN);
#else
        memcpy_s(wifi_params.ssid_name, FDCA_WIFI_AP_NAME_MAX_LEN, wifi_info->access_point_name, WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy_s(wifi_params.ssid_key, FDCA_WIFI_ENCRYPTION_KEY_MAX_LEN, wifi_info->encryption_key, WIFI_WPA_ASCII_KEY_MAX_LENGTH);
#endif /* SAFEC_LIB_SUPPORT */

        if((FALSE == Client_GetDefaultWifiAPBssidCheckAllowedStatus())|| (f_ap_connection_info.mesh_roaming_enabled == WIFI_ROAMING_DISABLED))
        {
            memcpy_s(wifi_params.mac, FDCA_WIFI_AP_MAC_ADDR_MAX_LEN, wifi_info->mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
        }
        else
        {
            /* Get the BL2 version  */
            memset_s(data, MAX_STB_PROP_DATA_LENGTH, 0, MAX_STB_PROP_DATA_LENGTH);
            status = APIGetSTBProperty(PROPERTY_BSL2_SW_VER, MAX_STB_PROP_DATA_LENGTH, &data[0], &length);
            if(OK == status)
            {
                curr_bl2_ver = (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
            }
            memset_s(mac, FDCA_WIFI_AP_MAC_ADDR_MAX_LEN, 0, FDCA_WIFI_AP_MAC_ADDR_MAX_LEN);

            /* Get mesh roaming supported loader version  from client config*/
            roaming_supported_bl2_ver = Client_GetLoaderVersionForWiFiMeshRoamingSuport();
            /*
            ** If current BL2 version is less than roaming supported loader version
            ** or if failed to get the loder version then
            ** set the mac id to [02:00:00:00:00:00] else to [00:00:00:00:00:00]
            */
            if((status != OK) || (curr_bl2_ver < roaming_supported_bl2_ver))
            {
                mac[0]= mesh_mac_first_byte;
            }
            memcpy_s(wifi_params.mac, FDCA_WIFI_AP_MAC_ADDR_MAX_LEN, mac, WIFI_MAC_ADDR_MAX_LENGTH);
        }

        wifi_params.connection_type = wifi_info->connection_type;
        wifi_params.encryption_type = wifi_info->encryption_type;

        status = APISetDownloadWiFiParameters(&wifi_params);
        if (status != OK)
        {
            EPGE_DBG(("Failed to update the WiFi Parameters into FDCA status %d", status));
        }
    }

    return status;
}

/* Compare the mac address */
static STATUS CompareMac(const UBYTE *mac1, const UBYTE *mac2)
{
    STATUS status = NOT_OK;
    USHORT mac_index = 0;
    for( mac_index = 0; mac_index < WIFI_MAC_ADDR_MAX_LENGTH; mac_index++ )
    {
        if( mac1[mac_index] != mac2[mac_index] )
        {
            break;
        }
    }
    if( mac_index == WIFI_MAC_ADDR_MAX_LENGTH )
    {
        status = OK;
    }
    return status;
}

static STATUS GetPersistentWifiFreeSlot(USHORT *wifi_info_index)
{
    STATUS status = OK;
    USHORT nv_index = 0;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    UBYTE mac_address[WIFI_MAC_ADDR_MAX_LENGTH] = {0};

    for(nv_index = 0; nv_index < EPGE_NV_WIFI_INFO_COUNT; nv_index++)
    {
        if (OK != GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,nv_index))
        {
            EPGE_DBG(("GetPersistentWifiFreeSlot : Persistent value retrival completed.."));
            break;
        }
        if(CompareMac(mac_address,wifi_persistent_info.mac_address) == OK )
        {
            EPGE_DBG(("GetPersistentWifiFreeSlot free Wifi AP info index is = %d",nv_index));
            break;
        }
    }

    if(index == EPGE_NV_WIFI_INFO_COUNT)
    {
        EPGE_ERROR_DBG(("GetPersistentWifiFreeSlot : No Free slot.."));
        status = NOT_OK;
    }
    else
    {
        *wifi_info_index = nv_index;
    }

    return status;
}

/* Get active wifi info index */
static STATUS GetActiveWifiInfoIndex(USHORT *wifi_info_index)
{
    USHORT wifi_index = 0;
    STATUS status = ERROR;
    WIFI_PERSISTENT_INFO wifi_persistent_info={{0}};

    EPGE_ENTRY_DBG(("GetActiveWifiInfoIndex"));

    if( EPGE_NV_WIFI_INFO_COUNT > 1 )
    {
        for(wifi_index = 0; wifi_index < EPGE_NV_WIFI_INFO_COUNT; wifi_index++)
        {
#ifndef SAFEC_LIB_SUPPORT
            memset(&wifi_persistent_info,0,sizeof(WIFI_PERSISTENT_INFO));
#else
            if(EOK != memzero_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO)))
            {
                EPGE_ERROR_DBG(("GetActiveWifiInfoIndex : memzero_s failure.."));
                break;
            }
#endif
            if (OK != GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_index))
            {
                EPGE_ERROR_DBG(("GetActiveWifiInfoIndex : Persistent value retrival completed..index=%d",wifi_index));
                break;
            }

            if(wifi_persistent_info.is_active == TRUE)
            {
                *wifi_info_index = wifi_index;
                status = OK;
                break;
            }
        }
    }
    else /* legacy projects where EPGE_NV_WIFI_INFO_COUNT is set to 1 */
    {
        *wifi_info_index = 0;
        status = OK;
    }

    EPGE_EXIT_DBG(("GetActiveWifiInfoIndex"));
    return status;
}

static void ResetPersistentActiveWifiState(void)
{
    USHORT nv_index = 0;
    WIFI_PERSISTENT_INFO wifi_persistent_info={{0}};

    EPGE_ENTRY_DBG(("ResetPersistentActiveWifiState"));

    for(nv_index = 0; nv_index < EPGE_NV_WIFI_INFO_COUNT; nv_index++)
    {
#ifndef SAFEC_LIB_SUPPORT
        memset(&wifi_persistent_info,0,sizeof(WIFI_PERSISTENT_INFO));
#else
        if(EOK != memzero_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG(("ResetPersistentActiveWifiState : memzero_s failure.."));
            break;
        }
#endif
        if (OK != GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,nv_index))
        {
            EPGE_DBG(("ResetPersistentActiveWifiState : Persistent value retrival completed.."));
            break;
        }

        if(wifi_persistent_info.is_active == TRUE)
        {
            EPGE_DBG(("ResetPersistentActiveWifiState Active Wifi AP info index is =%d",
                      nv_index));
            wifi_persistent_info.is_active = FALSE;
            SetPersistentWifiInfoUsingIndex(&wifi_persistent_info,nv_index);
            break;
        }
    }
    EPGE_EXIT_DBG(("ResetPersistentActiveWifiState"));
}

/* Resets the wifi info for the given wifi info index */
static STATUS ResetPersistentWifiInfo(USHORT wifi_info_index)
{
    STATUS status = OK;
    WIFI_PERSISTENT_INFO wifi_info = {{0}};

    EPGE_ENTRY_DBG(("ResetPersistentWifiInfo"));

    if(wifi_info_index < EPGE_NV_WIFI_INFO_COUNT )
    {
        /* Reset  wifi info */
#ifdef SAFEC_LIB_SUPPORT
        memset(&wifi_info,0,sizeof(WIFI_PERSISTENT_INFO));
#else
        if(EOK != memzero_s(&wifi_info,sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG(("ResetPersistentWifiInfo : memset_s failure.."));
            status =  ERROR;
        }
        else
#endif
        {
            wifi_info.connection_type = 0xff;
            wifi_info.operating_mode = 1;
            wifi_info.wifi_enable = 1;
            wifi_info.ascii_enable = 0;
            wifi_info.encryption_type = 0;
            wifi_info.wep_auth_alg = 1;
            wifi_info.is_active = FALSE;
            wifi_info.mesh_roaming_enabled = WIFI_ROAMING_DISABLED;
            if(ERROR != SetPersistentWifiInfoUsingIndex(&wifi_info,wifi_info_index))
            {
                EPGE_DBG(("ResetPersistentWifiInfo: Reset success through SetPersistentWifiInfoUsingIndex\n"));
            }
            else
            {
                EPGE_ERROR_DBG(("ResetPersistentWifiInfo : SetPersistentWifiInfoUsingIndex failure.."));
                status =  ERROR;
            }
        }
    }

    EPGE_EXIT_DBG(("ResetPersistentWifiInfo"));
    return status;
}

/* Manages the list of wifi info in the NVRAM */
static STATUS ManagePersistentWifiInfoList(USHORT wifi_info_ind)
{
    STATUS status = OK;
    WIFI_PERSISTENT_INFO wifi_info = {{0}};
    UBYTE mac_address[WIFI_MAC_ADDR_MAX_LENGTH] = {0};
    USHORT wifi_info_index = wifi_info_ind;

    EPGE_ENTRY_DBG(("ManagePersistentWifiInfoList"));

    do
    {
        if ((EPGE_NV_WIFI_INFO_COUNT <= 1) ||/* if it is with single entry Just Reset no movement */
            (wifi_info_index >= (EPGE_NV_WIFI_INFO_COUNT - 1)))/* Clear request is with last index */
        {
            break;
        }

#ifndef SAFEC_LIB_SUPPORT
        memset(&wifi_info,0,sizeof(WIFI_PERSISTENT_INFO);
#else
        if(EOK != memzero_s(&wifi_info,sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG(("ManagePersistentWifiInfoList : memzero_s failure.."));
            status = ERROR;
            break;
        }
#endif
        /* Get the next wifi info from NVRAM */
        if (OK != GetPersistentWifiInfoUsingIndex(&wifi_info,wifi_info_index + 1))
        {
            EPGE_DBG(("ManagePersistentWifiInfoList : Persistent value retrival complete.."));
            /* Not an error no more updated element in the NVRAM */
            break;
        }
        else if( (wifi_info.access_point_name[0] == '\0') ||
            (CompareMac(mac_address,wifi_info.mac_address) == OK ) )
        {
            break;
        }
        /* Copy the wifi info data to the current index */
        else if (OK != SetPersistentWifiInfoUsingIndex(&wifi_info,wifi_info_index))
        {
            EPGE_ERROR_DBG(("ManagePersistentWifiInfoList : Persistent value Store failure.."));
            status =  ERROR;
            break;
        }
        else
        {
            wifi_info_index ++;
        }
    }
    while(1);

    /* reset the last index of the NVRAM */
    if ( (wifi_info_index < EPGE_NV_WIFI_INFO_COUNT ) &&
        (status ==  OK ) )
    {
        /* Reset  wifi info */
        if(ERROR == ResetPersistentWifiInfo(wifi_info_index))
        {
            EPGE_ERROR_DBG(("ManagePersistentWifiInfoList : ResetPersistentWifiInfo failure.."));
            status =  ERROR;
        }
    }

    EPGE_EXIT_DBG(("ManagePersistentWifiInfoList"));
    return status;
}

/*Get WiFi presistent info index using MAC*/
static STATUS GetWifiInfoAndIndexUsingMac(UBYTE *accesspoint_mac, WIFI_PERSISTENT_INFO *wifi_info, USHORT *wifi_info_index)
{
    USHORT idx = 0;
    STATUS status = OK;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};

    EPGE_ENTRY_DBG(("GetWifiInfoAndIndexUsingMac"));

    for(idx = 0; idx < EPGE_NV_WIFI_INFO_COUNT; idx++)
    {
        if(EOK != memset_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO),0,sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG(("GetWifiInfoAndIndexUsingMac : memset_s failure.."));
            status = ERROR;
            break;
        }
        if (OK != GetPersistentWifiInfoUsingIndex(&wifi_persistent_info,idx))
        {
            EPGE_ERROR_DBG(("GetWifiInfoAndIndexUsingMac : Persistent value retrival failure.."));
            status = ERROR;
            break;
        }
        if( (wifi_persistent_info.access_point_name[0] != '\0') &&
            (CompareMac(accesspoint_mac,wifi_persistent_info.mac_address) == OK ) )
        {
            EPGE_ERROR_DBG(("GetWifiInfoAndIndexUsingMac : matching MAC found.."));
            break;
        }
    }

    if(idx == EPGE_NV_WIFI_INFO_COUNT)
    {
        EPGE_ERROR_DBG(("GetWifiInfoAndIndexUsingMac : Matching MAC Persistent value retrival failure.."));
        status = ERROR;
    }

    if(status == OK)
    {
        if (EOK !=memcpy_s(wifi_info,sizeof(WIFI_PERSISTENT_INFO),
            &wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO)))
        {
            EPGE_ERROR_DBG(("GetWifiInfoAndIndexUsingMac memcpy_s failed "));
            status = ERROR;
        }
        else
        {
            *wifi_info_index = idx;
        }
    }

    EPGE_EXIT_DBG(("GetWifiInfoAndIndexUsingMac"));
    return status;
}


/*Save wifi connection info (alread connected only) */
static STATUS PersistConnectedAccessPointInfo(void)
{
    STATUS  status = ERROR;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    USHORT wifi_info_index=0;
    UBYTE auto_connect_enabled = FALSE;

    EPGE_ENTRY_DBG(("PersistConnectedAccessPointInfo"));

    status = MapAPConnectionInfoToPersistentInfo(&wifi_persistent_info);

    if (OK == status)
    {
        /* In case of multiple wifi AP stored in NVRAM find index using MAC */
        if(EPGE_NV_WIFI_INFO_COUNT > 1)
        {
            EPGE_DBG(("PersistConnectedAccessPointInfo : new access point store request.."));
            if(OK != GetPersistentWiFiIndexUsingMac(wifi_persistent_info.mac_address, &wifi_info_index,&auto_connect_enabled))
            {
                GetPersistentWifiFreeSlot(&wifi_info_index);
            }
            wifi_persistent_info.auto_connect_enabled = auto_connect_enabled;
            /* This is to reset the active state for the previously connected
               access point */
            ResetPersistentActiveWifiState();
        }
        EPGE_DBG(("PersistConnectedAccessPointInfo Wifi AP info index is =%d  auto connect[%d] band[%d] mesh_roaming[%d]",
                  wifi_info_index,wifi_persistent_info.auto_connect_enabled,wifi_persistent_info.rf_band,f_ap_connection_info.mesh_roaming_enabled));

        wifi_persistent_info.is_active = TRUE;
        wifi_persistent_info.wifi_enable = f_ap_connection_info.wifi_enable;
        wifi_persistent_info.mesh_roaming_enabled = f_ap_connection_info.mesh_roaming_enabled;

        status = SetPersistentWifiInfoUsingIndex(&wifi_persistent_info,wifi_info_index);
    }
    EPGE_DBG(("PersistConnectedAccessPointInfo:: return status %d",
              status));
    EPGE_EXIT_DBG(("PersistConnectedAccessPointInfo"));

    return status;
}

/*Getconnection retries*/
static STATUS InitConnectionRetriesClientConfiguration(void)
{
    STATUS  status = ERROR;
    CLIENT_WIFI_CONNECTION_CONFIG config = { 0 };

    status = CLIENT_GetWifiConnectionRetriesConfiguration(&config);
    if (OK == status)
    {
        f_ap_connect_retries.time_out = config.time_out;
        f_ap_connect_retries.retries = config.retries;/*Currently retry are not used*/
    }
    return status;
}

static STATUS AbortWifiCurrentOperation(UBYTE device_handle)
{
    STATUS status = ERROR;

    EPGE_DBG(("Before AbortWifiCurrentOperation device_handle = %d f_wifi_state = %d", device_handle, f_wifi_state));

    switch (f_wifi_state)
    {
    case WIFI_STATE_SCANNING:
    case WIFI_STATE_CONNECTED_SCANNING:
    case WIFI_STATE_CONNECTION_DROP_SCANNING:
        status = ENGAPIWifiAbortScan(device_handle);
        break;

    case WIFI_STATE_CONNECTING:
    case WIFI_STATE_CONNECTED:
    case WIFI_STATE_CONNECTION_DROP:
        status = ENGAPIWifiDisconnectFromAccessPoint(device_handle);
        break;

    case WIFI_STATE_WPS_REGISTRATING:
        status = ENGAPIWifiCancelWpsRegistration(device_handle);
        break;

    default:
        EPGE_DBG(("AbortWifiCurrentOperation:: Nothing to Abort"));
        status = OK;
        break;
    }
    /*As we are aborting the ongoing wifi operations we need to stop the retry timer
      if it's running.*/
    if (INVALID_TIMER_ID != f_ap_connection_timer_id)
    {
        StopConnectionRetryTimer();
    }
    EPGE_DBG(("After AbortWifiCurrentOperation status = %d f_wifi_state = %d", status, f_wifi_state));
    return status;
}

static STATUS ConfigureAndInitialiseWifiDevice(UBYTE device_handle, UBYTE operating_mode, UBYTE roaming_status)
{
    STATUS status = ERROR;
    WIFI_INTERFACE_CONFIG  interface_config = {0};
    UBYTE power_mode = WIFI_POWER_MODE_OFF;
    WIFI_INTERFACE_CONFIG_EX  interface_config_ex = {0};

#ifdef FEATURE_GENIE_SUPPORT
    /* Making sure that Wifi Device power is OFF before configuration. */
    ENGAPIWifiSetPowerMode(device_handle, &power_mode);
#endif /* FEATURE_GENIE_SUPPORT */
    power_mode = WIFI_POWER_MODE_ON;

    if (WIFI_OPERATING_MODE_MANAGED == operating_mode)
    {
        /*Set Null to regulatory domain in case of managed mode */
        memset(interface_config.regulatory_domain, 0x00,
               WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
    }
    interface_config.operating_mode = operating_mode;
    if (OK == ENGAPIWifiConfigureDevice(device_handle, &interface_config))
    {
        f_wifi_device_handle = device_handle;
        f_wifi_device_attach_status = TRUE;
        f_ap_connection_info.mesh_roaming_enabled = roaming_status;
        if(TRUE == Client_GetDefaultWifiAPBssidCheckAllowedStatus())
        {
            interface_config_ex.operating_mode = operating_mode;
            interface_config_ex.roaming_state = roaming_status;

            memset_s(interface_config.regulatory_domain,WIFI_REGULATORY_DOMAIN_MAX_LENGTH, 0x00,
                   WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
            status = ConfigureDeviceRoamingStatus(device_handle, &interface_config_ex);
        }
        status = ENGAPIWifiSetPowerMode(device_handle, &power_mode);
    }
    return status;
}

/*Configure Wifi Device roaming status*/
static STATUS ConfigureDeviceRoamingStatus(_in_ UBYTE device_handle,
    _in_ WIFI_INTERFACE_CONFIG_EX * interface_config)
{
    STATUS  status = ERROR;
    WIFI_SET_PARAM  wifi_set_param = { 0 };


    EPGE_ENTRY_DBG(("ConfigureDeviceRoamingStatus"));
    EPGE_DBG(("ConfigureDeviceRoamingStatus::device_handle %u", device_handle));
    if (NULL != interface_config)
    {
#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN
        if(OK == WIFI_GetWifiRegulatoryDomain(&interface_config->regulatory_domain))
#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */
        {
            wifi_set_param.interface_config_ex = interface_config;
            status = APIWifiSetParam(device_handle, WIFI_SET_PARAM_INTERFACE_CONFIGURATION_EX,
                                &wifi_set_param);
            if (OK == status)
            {
                f_ap_connection_info.operating_mode = interface_config->operating_mode;
            }
            else
            {
                EPGE_ERROR_DBG(("ConfigureDeviceRoamingStatus::Failed to configure roaming status %d",status));
            }
        }
    }
    EPGE_DBG(("ConfigureDeviceRoamingStatus::f_ap_connection_info.operating_mode [%d] roaming [%d] status %d",
        f_ap_connection_info.operating_mode,interface_config->roaming_state, status));
    EPGE_EXIT_DBG(("ConfigureDeviceRoamingStatus"));

    return status;
}

/* Function to set the user preference of enabling  the mesh roaming
functionality.On enabling this Mesh roaming feature will be enabled from driver.
This API stores this user preference to persistant storage.*/
static STATUS PersistMeshRoamingStatus(void)
{

    USHORT wifi_info_index = 0;
    STATUS  status = ERROR;
    WIFI_PERSISTENT_INFO  wifi_info = {{0}};

    WIFI_MODULE_LOCK;

    do
    {
       if(GetActiveWifiInfoIndex(&wifi_info_index) != OK)
        {
            EPGE_ERROR_DBG(("GetActiveWifiInfoIndex failed to get acive wifi from persistent store"));
            /* Continuing with 0th Index */
        }
        status = GetPersistentWifiInfoUsingIndex(&wifi_info,wifi_info_index);
        /* Mesh roaming need to be set in NVRAM even if it has default values */
        if ((status == OK) || (DEFAULT_WIFI_PERSISTENT_INFO == status))
        {
            /* This is to avoid storing of same user preference  in NVRAM*/
            if(wifi_info.mesh_roaming_enabled == f_ap_connection_info.mesh_roaming_enabled)
            {
                status = OK;
                EPGE_DBG(("PersistMeshRoamingStatus user preference of mesh roaming already stored !!!"));
                break;
            }
            else
            {
                wifi_info.mesh_roaming_enabled = f_ap_connection_info.mesh_roaming_enabled;
                status = SetPersistentWifiInfoUsingIndex( &wifi_info,wifi_info_index);
            }
        }
    }
    while(FALSE);

    EPGE_DBG(("PersistMeshRoamingStatus::roaming status [%d] status %d",
        f_ap_connection_info.mesh_roaming_enabled, status));
    EPGE_EXIT_DBG(("PersistMeshRoamingStatus"));
    WIFI_MODULE_UNLOCK;
    return status;
}


#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static STATUS HandleBridgeWifiInterfaceModification(void)
{
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_br0;
    HMC_NWMGR_BRIDGE_SWAP_INTERFACES bridge_br1;
    UBYTE default_wifi_name[MAX_IFACE_NAME_LENGTH];
    int32_t result = 0;
    STATUS status = ERROR;
    UBYTE dev_index = 0;

    for (dev_index = 0; dev_index < NUM_WIFI_DEVICES_SUPPORTED; dev_index++)
    {
        if((g_eng_wifi_device_info[dev_index].device_handle != INVALID_WIFI_DEVICE_HANDLE)
            && (g_eng_wifi_device_info[dev_index].operating_mode == WIFI_OPERATING_MODE_MANAGED))
        {
            status = CLIENT_GetBridgeDefaultWifiInterface(default_wifi_name);
            EPGE_DBG(("default_wifi_name=%s g_eng_wifi_device_info[dev_index].interface_name %s status %d",
                default_wifi_name,g_eng_wifi_device_info[dev_index].interface_name,status));
            if(status == OK)
            {
                strcmp_s((const char *)g_eng_wifi_device_info[dev_index].interface_name,MAX_IFACE_NAME_LENGTH,
                    (const char *)default_wifi_name,&result);
                if(!result)/*if match*/
                {
                    bridge_br0.bridge_type = HMC_NWMGR_BRIDGE_TYPE_BR0;
                    strcpy_s((char * )bridge_br0.add_iface_name,MAX_IFACE_NAME_LENGTH,
                        (char *)g_eng_wifi_device_info[dev_index].interface_name);
                    strcpy_s((char * )bridge_br0.remove_iface_name,MAX_IFACE_NAME_LENGTH,"");
                    bridge_br1.bridge_type = HMC_NWMGR_BRIDGE_TYPE_BR1;
                    strcpy_s((char * )bridge_br1.add_iface_name,MAX_IFACE_NAME_LENGTH,"");
                    strcpy_s((char * )bridge_br1.remove_iface_name,MAX_IFACE_NAME_LENGTH,
                        (char *)g_eng_wifi_device_info[dev_index].interface_name);
                    status = HmcNwmgrBridgeSwapInterface(&bridge_br0,&bridge_br1);
                    EPGE_DBG(("HandleBridgeWifiInterfaceModification HmcNwmgrBridgeSwapInterface  status = %d ",
                        status));
                    break;
                }
            }
        }
    }
    EPGE_DBG(("HandleBridgeWifiInterfaceModification status = %d ", status));
    return status;
}
#endif


#ifdef FEATURE_AMS
static void LogWifiAction(_in_ AMS_ACTION_ID ams_action_ID, _in_ AMS_WIFI_ACTION_TYPE wifi_action_type)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_WIFI_ACTION;
    data.ams_log_info.action_id = ams_action_ID;

    data.data_set.wifi_action_data.wifi_action_type = wifi_action_type;

    status = AMSDATA_MakePayloadAndLog(&data);
    EPGE_DBG(("LogWifiAction: AMSDATA_MakePayloadAndLog:status[%d]",status));
}
#endif

#if (defined _DEBUG  || defined WIN32)
static void PrintPersistentInfo(WIFI_PERSISTENT_INFO wifi_persistent_info)
{
    USHORT addr_index = 0;
    EPGE_DBG(("wifi_persistent_info encryption_key =%s",
              wifi_persistent_info.encryption_key));
    EPGE_DBG(("wifi_persistent_info:access_point_name =%s",
              wifi_persistent_info.access_point_name));
    for (addr_index = 0; addr_index < WIFI_MAC_ADDR_MAX_LENGTH; addr_index++)
    {
        EPGE_DBG(("wifi_persistent_info:mac_address [%d]= %x\t",addr_index,
            wifi_persistent_info.mac_address[addr_index]));
    }
    EPGE_DBG(("wifi_persistent_info:connection_type =%d",
              wifi_persistent_info.connection_type));
    EPGE_DBG(("wifi_persistent_info:operating_mode=%d",
              wifi_persistent_info.operating_mode));
    EPGE_DBG(("wifi_persistent_info:encryption_type=%d",
              wifi_persistent_info.encryption_type));
    EPGE_DBG(("wifi_persistent_info:wep_auth_alg=%d",
              wifi_persistent_info.wep_auth_alg));
    EPGE_DBG(("wifi_persistent_info:ascii_enable=%d",
              wifi_persistent_info.ascii_enable));
    EPGE_DBG(("wifi_persistent_info:wifi_enable=%d",
              wifi_persistent_info.wifi_enable));
}

static void PrintConnectionInfo(WIFI_CONNECTION_INFO * connection_info)
{
    USHORT addr_index = 0;

    EPGE_DBG(("############CONNECTION INFO FOR CONNECT CALL ###########"));

    EPGE_DBG(("Access Point_name =%s",
              connection_info->wifi_ap.access_point_name));
    EPGE_DBG(("MAC ADDR ="));
    for (addr_index = 0; addr_index < 6; addr_index++)
    {
        EPGE_DBG(("%x", connection_info->wifi_ap.mac_address[addr_index]));
    }
    EPGE_DBG(("Encryption Type =%d",
              connection_info->encryption_info.encryption_type));
    if ((connection_info->encryption_info.encryption_type ==
         WIFI_ENCRYPTION_WPA)
        || (connection_info->encryption_info.encryption_type ==
            WIFI_ENCRYPTION_WPA2) || (connection_info->encryption_info.encryption_type ==
            WIFI_ENCRYPTION_WPA2_MIXED))
    {
        if (connection_info->encryption_info.encryption.wifi_wpa.is_ascii)
        {
            EPGE_DBG(("EncryptionKey = %s is_ascii = %d",
                connection_info->encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,
                connection_info->encryption_info.encryption.wifi_wpa.is_ascii));
        }
        else
        {
            EPGE_DBG(("EncryptionKey = %s is_ascii = %d",
                connection_info->encryption_info.encryption.wifi_wpa.wpa_select.pre_shared_key,
                connection_info->encryption_info.encryption.wifi_wpa.is_ascii));
        }
    }
    else if (connection_info->encryption_info.encryption_type ==
             WIFI_ENCRYPTION_WEP64)
    {
        EPGE_DBG(("EncryptionKey = %s",
                  connection_info->encryption_info.encryption.wifi_wep64.key));
    }
    else if (connection_info->encryption_info.encryption_type ==
             WIFI_ENCRYPTION_WEP128)
    {
        EPGE_DBG(("EncryptionKey = %s",
                  connection_info->encryption_info.encryption.wifi_wep128.key));
    }
    EPGE_DBG(("Ascii Key Length=%d",
              connection_info->encryption_info.encryption.wifi_wpa.wpa_select.
              pass_phrase.length));
    EPGE_DBG(("Ascii enable=%d",
              connection_info->encryption_info.encryption.wifi_wpa.is_ascii));
}
#endif /*(defined _DEBUG  || defined WIN32)*/

#ifdef ENABLE_WIFI_DEFER_RESET
void ENGAPIWifiResetParam(UBYTE device_number)
{
    APIWifiResetParam(device_number);
}
#endif
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

