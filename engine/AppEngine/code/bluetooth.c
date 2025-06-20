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
*  Task/Module Name    :  bluetooth module                                    *
*  File Name           :  bluetooth.c                                         *
*  Author              :  Ritesh                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of bluetooth       *
                          operations                                          *
*                                                                             *
*                                                                             *
*******************************************************************************/

/* ANSI includes */
#include <string.h> /* for memcpy */
#include <stdio.h> /*For snprintf */
#include <stdint.h>

/* System common headers */
#include "xtv1_037.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apigui.h"
#include "apierror.h"
#include "apidev.h"
#include "apiinit.h"
#include "tv_core.h"
#include "appbase.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "storage.h"

/* Bluetooth Includes */
#include "bluetooth.h"

/*For Logger*/
#include "applog.h"

/* BT Manager Includes */
#include "btmanager.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"


/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_BLUETOOTH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef BT_DEBUG_WITH_PRINTF
#undef EPGE_DBG
#define EPGE_DBG(params)  printf("bluetooth.c %d> <%s> ", __LINE__, __FUNCTION__); printf params; printf("\n"); fflush(stdout);
#define EPGE_ERROR_DBG(params)  printf("bluetooth.c %d> <%s> <ERR> ", __LINE__, __FUNCTION__); printf params; printf("\n"); fflush(stdout);
#endif /* BT_DEBUG_WITH_PRINTF */

#define HOG_UUID                                "00001812-0000-1000-8000-00805f9b34fb"
#define BATTERY_UUID                            "0000180f-0000-1000-8000-00805f9b34fb"

#define HSP_HS_UUID                             "00001108-0000-1000-8000-00805f9b34fb"
#define A2DP_SINK_UUID                          "0000110b-0000-1000-8000-00805f9b34fb"
#define ADVANCED_AUDIO_UUID                     "0000110d-0000-1000-8000-00805f9b34fb"
#define A2DP_SOURCE_UUID                        "0000110a-0000-1000-8000-00805f9b34fb"

#define SECONDS_PER_MINUTE                                                      60
#define PAIRING_TIMEOUT                     (15) /* 15 Seconds */
#define CONNECT_TIMEOUT                   (15) /* 15 Seconds */
#define DISCONNECT_TIMEOUT                   (15) /* 15 Seconds */

#define INVALID_VALUE               (0xFF)
#define ADAPTER_ID                      0
#define INVALID_TIMER_ID            0xFFFFFFFF

#define BT_UAPI_VER_STR_FORMAT      "%d.%d.%d"  /* <vendor_id>.<major_ver>.<minor_ver>*/
#define RCU_SW_VER_DISPLAY_FORMAT   "%d.%d"     /* <major_ver>.<minor_ver>*/
#define NUM_SW_VERSION_FIELDS       3

#define SET_STATE(__X__)    f_bt_state = __X__;
#ifndef FEATURE_BLUEZ_GATT
#define RCU_OTA_ACTION_TIMER_DELAY      (2000)  /*MiliSecond*/
#else
#define RCU_OTA_ACTION_TIMER_DELAY      (30000)  /*MiliSecond*/
#endif
#define RCU_INVALID_BATTERY_PERCENTAGE  0
#define MILISEC_TO_MICROSEC (1000)
typedef enum {
    BT_PROCESS_ACTION_NONE,
    BT_PROCESS_ACTION_CONNECT,
    BT_PROCESS_ACTION_PAIR,
    BT_PROCESS_ACTION_SENT_CONNECT_REQ_TO_APP
}BT_PROCESS_ACTION;

typedef enum{
    BT_UUID_RCU_OTA_READ_OFFSET,
    BT_UUID_RCU_OTA_WRITE_OFFSET,
    BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET,
    BT_UUID_MAX_OFFSET
}BT_UUID_OFFSET;
typedef struct
{
    BT_PROCESS_ACTION action;
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
    BTM_REMOTE_DEVICE_INFO device;
}BT_PROCESS_ACTION_DATA;

typedef enum _BT_DEVICE_GATT_UUID_STATE
{
    BT_DEVICE_GATT_UUID_STATE_ADDED = BTM_DEVICE_GATT_UUID_STATE_ADDED,
    BT_DEVICE_GATT_UUID_STATE_REMOVED = BTM_DEVICE_GATT_UUID_STATE_REMOVED,
    BT_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED = BTM_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED,
    BT_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED_STOPPED = BTM_DEVICE_GATT_UUID_STATE_STOP_WRITE_ACQUIRED,
    BT_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED = BTM_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED,
    BT_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED_STOPPED = BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY_ACUIRED,
    BT_DEVICE_GATT_UUID_STATE_NOTIFYING = BTM_DEVICE_GATT_UUID_STATE_NOTIFYING,
    BT_DEVICE_GATT_UUID_STATE_NOTIFY_STOPPED = BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY,
    BT_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED_REQUESTED,
    BT_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED_REQUESTED,
    BT_DEVICE_GATT_UUID_STATE_NOTIFY_REQUESTED
}BT_DEVICE_GATT_UUID_STATE;

typedef union _bt_device_gatt_uuid_property_value
{
    uint8_t primary;
    uint32_t flag;
}BT_DEVICE_GATT_UUID_PROPERTY_VALUE;
typedef struct _bt_device_gatt_data
{
    BTM_GATT_RESOURCE_TYPE resource_type;
    BT_DEVICE_GATT_UUID_PROPERTY_VALUE uuid_prop;
    BTM_DEVICE_GATT_UUID_TYPE uuid_type;
    BT_DEVICE_GATT_UUID_STATE uuid_state;
    int uuid_fd;
    char uuid[BTM_DEVICE_SERVICE_UUIDS_LENGTH];
}BT_DEVICE_GATT_DATA;

typedef struct {
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
    BTM_DEVICE_CONNECTION_STATUS device_connect;
    UBYTE battery_percenatge;
    UBYTE srv_rslvd;
    RCU_OTA_STATUS ota_upgrade_status;
    BT_DEVICE_GATT_DATA gatt_data[BT_UUID_MAX_OFFSET];
}BT_RCU_STATUS;

BOOLEAN f_rcu_ota_update_is_supported;
static BT_RCU_STATUS f_rcu_info;

/* Auto standby timer handle */
static TIMEUTIL_TIMER f_ble_action_timer = {0, NULL, NULL};
static ULONG f_rcu_ota_trigger_timer_id = INVALID_TIMER_ID;

static const char* rcu_filter_transport = "le";
static const char *rcu_filter_uuids[] = {HOG_UUID};
static const char *headeset_filter_uuids[] = {HSP_HS_UUID,A2DP_SINK_UUID,ADVANCED_AUDIO_UUID,A2DP_SOURCE_UUID};
static USHORT f_discoveryFillterMask = BT_DEVICE_FILTER_BITMASK_NONE;

static BT_ACTION_TIMER_USER_DATA f_bt_userdata = {0};
static BT_PROCESS_STATE f_bt_state = BT_PROCESS_STATE_IDLE;
static UBYTE f_ble_action_timer_running  = FALSE;
static UBYTE f_rcu_ota_action_timer_running = FALSE;
static BT_PROCESS_ACTION_DATA f_bt_action_data;
static UBYTE f_action_performed_address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
static UBYTE f_active_headset_dev_addr[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];

/* Bluetooth status notification callback*/
static NotifyBluetoothPairingStatusCallBack f_notifyBluetoothPairnigStatusHandler = NULL;
static NotifyBluetoothPairingConfirmationRequestCallBack f_notifyBluetoothPairnigConfirmationRequestHandler = NULL;

/* To notify BT pairing status through TMS to applications */
static NotifyBluetoothPairingStatusCallBack f_notifyTMSBluetoothPairingStatusHandler = NULL;

static NotifyBluetoothDiscoveryUpdateCallback f_notifyBluetoothDeviceDiscoveryUpdateHandler = NULL;
static NotifyBluetoothDiscoveryUpdateCallback f_notifyTMSBluetoothDeviceDiscoveryUpdateHandler = NULL;

static NotifyBluetoothDevicRemoveStatusCallback f_NotifyBluetoothDevicRemoveStatusHandler = NULL;
static NotifyBluetoothDeviceConnectStatusCallack  f_NotifyTMSBluetoothDeviceConnectStatusHandler=NULL;
static NotifyBluetoothDeviceConnectStatusCallack f_NotifyTMSBluetoothDeviceDisconnectStatusHandler=NULL;

static NotifyBluetoothDeviceAutoConnectRequestcallback  f_NotifyTMSBluetoothDeviceAutoConnectRequestHandler=NULL;
static NotifyBluetoothScanningStatusCallback f_notifyTMSBluetoothScanningStatusHandler = NULL;
static NotifyRCUOtaStatusCallback f_notifyTMSRCUOtaStatusHandler = NULL;

static ULONG scanning_st = SCAN_IDLE;
static UBYTE auto_connect=INVALID_VALUE;

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
static void NotifyBluetoothPairingStatus(_in_ USHORT adapter_id, _in_ ULONG request_handle, _in_ ULONG pairing_status);

static void NotifyBluetoothPairingConfirmationRequest(_in_ USHORT adapter_id, _in_ ULONG request_handle, _in_ UBYTE *remote_address, _in_ ULONG pairing_request, _in_ BTM_PAIRING_REQUEST_INFO pairing_request_info);

static void NotifyBluetoothDiscoveryUpdateStatus(_in_ BTM_PL_DISCOVERY_UPDATE_STATUS *updateData);

static void NotifyBluetoothScanningStatus(_in_ ULONG scan_id, _in_ ULONG scanning_status, _in_ ULONG num_scanned_devices);

static void NotifyBluetoothDevicRemoveStatus(_in_ UBYTE *remote_address, _in_ ULONG remove_status);

static void NotifyBluetoothDeviceConnectStatus(_in_ UBYTE *remote_address, _in_ ULONG  connected);

static void NotifyBluetoothDeviceAutoConnectRequest(_in_ BTM_REMOTE_DEVICE_INFO* device_info);

static void NotifyRCUOtaStatus(_in_ ULONG download_percent,_in_ BTM_RCU_OTA_STATUS status,_in_ UBYTE *remote_address);

static STATUS GetAlreadyConnectedHeadsetAddress(USHORT bluetooth_adapter_id, char* device_address);

static STATUS StartBluetoothActionTimer(UBYTE state, ULONG time_duration, UBYTE* address);

static void StopBluetoothActionTimer(void);

static void HandleBTHeadsetEvent(void);

static void SetActiveHeadsetDevice(const char* address);

static void ResetActiveHeadsetDevice(const char* address);

static void BluetoothRCUOTAActionTimerCallback(TIMEUTIL_TIMER *timer);
static void RequestForGattResource(BTMD_DEV_TYPE device_type,BT_UUID_OFFSET uuid_ofset);
static void RequestToReleaseGattResource(BTMD_DEV_TYPE device_type, BTM_GATT_RESOURCE_TYPE resource_type);


/******************************************************************************
 * Function:      ENGAPIBluetoothInit()
 * Inputs:        void
 * Ouputs:        None
 * Returns:       void
 * Description:  Init appengine bluetooth module
 ******************************************************************************/
void ENGAPIBluetoothInit(void)
{
    /* Normally bluetooth events are propagated via APPTask. If APPTask hung means, no events are probagated to UI.
         We observed this and decided to propagate events via dispatcher task itself via registereing event handler
         Prerequisite: Don't call btmanager's sync api's with this context */
    BTM_RegisterEventHandlerClbk(BLUETOOTH_EventHandler);
    f_bt_action_data.action = BT_PROCESS_ACTION_NONE;
    memset(f_action_performed_address, 0x0, sizeof(f_action_performed_address));
    memset(f_bt_action_data.address, 0x0, sizeof(f_bt_action_data.address));
    memset(&f_bt_action_data.device, 0x0, sizeof(BTM_REMOTE_DEVICE_INFO));

    memset_s(&f_rcu_info,sizeof(BT_RCU_STATUS), 0x0, sizeof(BT_RCU_STATUS));
    f_rcu_info.device_connect = BTM_DEVICE_DISCONNECTED;
    f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_NONE;
    f_rcu_ota_update_is_supported = CLIENT_IsRcuSWUpdateSupported();
    EPGE_DBG(("ENGAPIBluetoothInit:Input: rcu_ota_is_supported = %d ", f_rcu_ota_update_is_supported));
}

/******************************************************************************
 * Function:      ENGAPIBluetoothSetAutoConnect()
 * Inputs:        auto_connect
 * Ouputs:        None
 * Returns:       void
 * Description:  Setting auto connect flag.
 ******************************************************************************/
void ENGAPIBluetoothSetAutoConnect(UBYTE isAutoConnect)
{
    EPGE_DBG(("ENGAPIBluetoothSetAutoConnect:Input: isAutoConnect = %d", isAutoConnect));
    auto_connect = isAutoConnect;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothRegisterPairingStatusHandler()
 * Inputs:        bluetoothPairingStatusHandler
 * Ouputs:        None
 * Returns:       void
 * Description:  RegisterPairingStatusHandler
 ******************************************************************************/
void ENGAPIBluetoothRegisterPairingStatusHandler(
    _in_ NotifyBluetoothPairingStatusCallBack bluetoothPairingStatusHandler)
{
    f_notifyBluetoothPairnigStatusHandler = bluetoothPairingStatusHandler;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothRegisterPairingConfirmationRequestHandler()
 * Inputs:        bluetoothPairingConfirmationRequestHandler
 * Ouputs:        None
 * Returns:       None
 * Description:   RegisterPairingConfirmationRequestHandler
 ******************************************************************************/
void ENGAPIBluetoothRegisterPairingConfirmationRequestHandler(
    _in_ NotifyBluetoothPairingConfirmationRequestCallBack bluetoothPairingConfirmationRequestHandler)
{
    f_notifyBluetoothPairnigConfirmationRequestHandler = bluetoothPairingConfirmationRequestHandler;
}

/***********************************************************************************
.* Function:     ENGAPIBluetoothRegisterTMSRemoveStatusHandler()
.* Inputs:               tmsbluetoothremovetStatusHandler
.* Ouputs:               None
.* Returns:              None
.* Description:  Callback to notify BT remove Status through TMS to Application
 ************************************************************************************/

void ENGAPIBluetoothRegisterTMSRemoveStatusHandler(_in_ NotifyBluetoothDevicRemoveStatusCallback tmsbluetoothremovetStatusHandler)
{
    EPGE_ENTRY_DBG(("ENGAPIBluetoothRegisterTMSRemoveStatusHandler"));
    EPGE_DBG(("ENGAPIBluetoothRegisterTMSRemoveStatusHandler:Input: Handler Address = 0x%x", tmsbluetoothremovetStatusHandler));
    f_NotifyBluetoothDevicRemoveStatusHandler = tmsbluetoothremovetStatusHandler;
    EPGE_EXIT_DBG(("ENGAPIBluetoothRegisterTMSRemoveStatusHandler"));
}

/***********************************************************************************
 * Function:     ENGAPIBluetoothRegisterTMSConnectStatusHandler()
 * Inputs:               tmsbluetoothConnectStatusHandler
 * Ouputs:               None
 * Returns:              None
 * Description:  Callback to notify BT connect Status through TMS to Application
 **********************************************************************************/

void ENGAPIBluetoothRegisterTMSConnectStatusHandler(_in_ NotifyBluetoothDeviceConnectStatusCallack tmsbluetoothConnectStatusHandler)
{
    EPGE_ENTRY_DBG(("ENGAPIBluetoothRegisterTMSConnectStatusHandler"));
    EPGE_DBG(("ENGAPIBluetoothRegisterTMSConnectStatusHandler:Input: Handler Address = 0x%x", tmsbluetoothConnectStatusHandler));
    f_NotifyTMSBluetoothDeviceConnectStatusHandler = tmsbluetoothConnectStatusHandler;
    EPGE_EXIT_DBG(("ENGAPIBluetoothRegisterTMSConnectStatusHandler"));
}

/***********************************************************************************
 * Function:     ENGAPIBluetoothRegisterTMSAutoConnectRequestHandler()
 * Inputs:               bluetoothAutoConnectRequestHandler
 * Ouputs:               None
 * Returns:              None
 * Description:  Callback to notify BT auto connect Status through  to Application
 **********************************************************************************/

void ENGAPIBluetoothRegisterTMSAutoConnectRequestHandler(_in_ NotifyBluetoothDeviceAutoConnectRequestcallback tmsbluetoothAutoConnectRequestHandler)
{
    EPGE_ENTRY_DBG(("ENGAPIBluetoothAutoConnectRequestHandler"));
    EPGE_DBG(("ENGAPIBluetoothAutoConnectRequestHandler:Input: Handler Address = 0x%x", tmsbluetoothAutoConnectRequestHandler));
    f_NotifyTMSBluetoothDeviceAutoConnectRequestHandler = tmsbluetoothAutoConnectRequestHandler;
    EPGE_EXIT_DBG(("ENGAPIBluetoothAutoConnectRequestHandler"));
}
/***********************************************************************************
 * Function:     ENGAPIBluetoothRegisterTMSDisconnectStatusHandler()
 * Inputs:               tmsbluetoothDisconnectStatusHandler
 * Ouputs:               None
 * Returns:              None
 * Description:  Callback to notify BT disconnect Status through TMS to Application
 *********************************************************************************/
void ENGAPIBluetoothRegisterTMSDisconnectStatusHandler(_in_ NotifyBluetoothDeviceConnectStatusCallack tmsbluetoothDisconnectStatusHandler)
{
   EPGE_ENTRY_DBG(("ENGAPIBluetoothRegisterTMSDisconnectStatusHandler"));
   f_NotifyTMSBluetoothDeviceDisconnectStatusHandler = tmsbluetoothDisconnectStatusHandler;
   EPGE_EXIT_DBG(("ENGAPIBluetoothRegisterTMSDisconnectStatusHandler"));
}

/******************************************************************************
 * Function:      ENGAPIRegisterTMSRCUOTAStatusHandler()
 * Inputs:        tmsRCUOtaUpdateStatusHandler
 * Ouputs:        None
 * Returns:       None
 * Description:   Callback to notify rcu ota update status through TMS to Application
 ******************************************************************************/
void ENGAPIRegisterTMSRCUOTAStatusHandler(_in_ NotifyRCUOtaStatusCallback tmsRCUOtaStatusHandler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterTMSRCUOTAStatusHandler"));
    EPGE_DBG(("ENGAPIRegisterTMSRCUOTAStatusHandler:Input: Handler Address = 0x%x", tmsRCUOtaStatusHandler));
    f_notifyTMSRCUOtaStatusHandler = tmsRCUOtaStatusHandler;
    EPGE_EXIT_DBG(("ENGAPIRegisterTMSRCUOTAStatusHandler"));
}

static void SetActiveHeadsetDevice(const char* address)
{
   EPGE_ENTRY_DBG(("SetActiveHeadsetDevice: addr = %s", address));
    strcpy((char*)f_active_headset_dev_addr,address);
}

static void ResetActiveHeadsetDevice(const char* address)
{
   EPGE_ENTRY_DBG(("ResetActiveHeadsetDevice: addr = %s f_active_headset_dev_addr = %s", address, f_active_headset_dev_addr));
   if(!strcmp((const char*)f_active_headset_dev_addr, address))
        memset(f_active_headset_dev_addr, 0x0, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);
}

static void HandleBTHeadsetEvent( )
{
    EPGE_DBG(("HandleBTHeadsetEvent: f_bt_action_data.action = %d ", f_bt_action_data.action));

    if(f_bt_action_data.action == BT_PROCESS_ACTION_PAIR)
    {
        BTM_PairRemoteDevice(ADAPTER_ID, (char *)f_bt_action_data.address);
        StartBluetoothActionTimer(BT_PROCESS_STATE_PAIR_IN_PROGRESS, PAIRING_TIMEOUT, (UBYTE*)f_bt_action_data.address);
        SET_STATE(BT_PROCESS_STATE_PAIR_IN_PROGRESS);
        EPGE_DBG(("HandleBTHeadsetEvent - PAIR: bluetooth_adapter_id [%u] remote_dev->address [%s]", ADAPTER_ID, f_bt_action_data.address));
    }
    else if(f_bt_action_data.action == BT_PROCESS_ACTION_CONNECT)
    {
        SetActiveHeadsetDevice((const char*)f_bt_action_data.address);
        BTM_ConnectRemoteDevice(ADAPTER_ID, (char *)f_bt_action_data.address);
        StartBluetoothActionTimer(BT_PROCESS_STATE_CONNECT_IN_PROGRESS, CONNECT_TIMEOUT, (UBYTE*)f_bt_action_data.address);
        SET_STATE(BT_PROCESS_STATE_CONNECT_IN_PROGRESS);
        EPGE_DBG(("HandleBTHeadsetEvent - CONNECT: bluetooth_adapter_id [%u] remote_dev->address [%s]", ADAPTER_ID, f_bt_action_data.address));
    }
    else if(f_bt_action_data.action == BT_PROCESS_ACTION_SENT_CONNECT_REQ_TO_APP)
    {
        if(auto_connect == INVALID_VALUE)
        {
            STORAGE_BT_ADAPTER_DEVICE_SETTINGS bt_adapter_setting = {0};
            STATUS status = ERROR;
            status = ENGAPIStorageGetBTAdapterDeviceSettings(&bt_adapter_setting);
            if(status == OK)
            {
               auto_connect = bt_adapter_setting.auto_connect;
            }
            EPGE_DBG(("HandleBTHeadsetEvent - auto_connect = %x, status = %x", auto_connect, status));
        }
        EPGE_DBG(("HandleBTHeadsetEvent - CONNECT REQ TO APP {auto_connect = %d}", auto_connect));
        if(auto_connect==TRUE)
        {
            NotifyBluetoothDeviceAutoConnectRequest(&f_bt_action_data.device);
        }
        memset(&f_bt_action_data.device, 0x0, sizeof(BTM_REMOTE_DEVICE_INFO));
    }
    f_bt_action_data.action = BT_PROCESS_ACTION_NONE;
    f_bt_action_data.address[0] = '\0';
}

/******************************************************************************
 * Function:      BluetoothActionTimerCallback()
 * Inputs:        timer
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Discovery timer callback
 ******************************************************************************/
static STATUS BluetoothActionTimerCallback(TIMEUTIL_TIMER *timer)
{
    STATUS status;

    EPGE_DBG(("BluetoothActionTimerCallback: f_bt_userdata.state = %d  f_bt_userdata.address = %s", f_bt_userdata.state, f_bt_userdata.address));

    switch(f_bt_userdata.state)
    {
        case BT_PROCESS_STATE_SCAN_IN_PROGRESS:
        {
            USHORT num_devices;
            BTMD_DEV_TYPE device_type;
            if( f_discoveryFillterMask == BT_DEVICE_FILTER_BITMASK_RCU)
                device_type = BTMD_DEV_TYPE_RCU;
            else if(f_discoveryFillterMask == BT_DEVICE_FILTER_BITMASK_HEADSET || f_discoveryFillterMask == BT_DEVICE_FILTER_BITMASK_HEADSET_UUID)
                device_type = BTMD_DEV_TYPE_HEADSET;
            else
                device_type = BTMD_DEV_TYPE_UNKNOWN;
            BTM_GetNumberOfDiscoveredDevicesByDeviceType((BTM_ADAPTER_ID)ADAPTER_ID,device_type,&num_devices);
            NotifyBluetoothScanningStatus(BLUETOOTH_SCAN_ID, (ULONG)BTM_SCANNING_TIMEOUT, num_devices);
            status = BTM_StopRemoteDeviceDiscovery(ADAPTER_ID);
        }
            break;

        case BT_PROCESS_STATE_PAIR_IN_PROGRESS:
        {
            NotifyBluetoothPairingStatus((BTM_ADAPTER_ID)ADAPTER_ID, 1, (ULONG)BTM_PAIRING_TIMEOUT);
        }
            break;

        case BT_PROCESS_STATE_CONNECT_IN_PROGRESS:
        {
            ULONG  connected_state = BTM_DEVICE_CONNECT_TIMEOUT;

            BTM_ResetLastReqHandle((const char*)f_bt_userdata.address);
            ResetActiveHeadsetDevice((const char*)f_bt_userdata.address);
            NotifyBluetoothDeviceConnectStatus((UBYTE *)f_bt_userdata.address, (ULONG)connected_state);
        }
            break;

        case BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS:
        {
            BTM_ResetLastReqHandle((const char*)f_bt_userdata.address);
            NotifyBluetoothDeviceConnectStatus((UBYTE *)f_bt_userdata.address, (ULONG)BTM_DEVICE_DISCONNECT_TIMEOUT);
        }
            break;

        default:
            break;
    }

    SET_STATE(BT_PROCESS_STATE_IDLE);
    f_bt_userdata.state = BT_PROCESS_STATE_IDLE;
    f_bt_userdata.address[0] = '\0';
    f_ble_action_timer_running = FALSE;
    memset(&f_bt_action_data.device, 0x0, sizeof(BTM_REMOTE_DEVICE_INFO));
    return status;
}

static void BluetoothRCUOTAActionTimerCallback(TIMEUTIL_TIMER *timer)
{
    STATUS status = NOT_OK;
    EPGE_DBG(("BluetoothRCUOTAActionTimerCallback: device_connect = %d  ota_upgrade_status = %d", f_rcu_info.device_connect,f_rcu_info.ota_upgrade_status));

    f_rcu_ota_action_timer_running = FALSE;
    if((f_rcu_info.device_connect == BTM_DEVICE_CONNECTED) && (f_rcu_info.ota_upgrade_status == RCU_OTA_STATUS_ABORTED))
    {
#ifdef FEATURE_BLUEZ_GATT
        /*
         *Make the RCU upgrade state as interrupted state and try to Acquire
         *Gatt Resources. If the resource acquistion successful, 
         *OTA shall get triggered
         */
        EPGE_DBG(("RCU is in connected state,Try to acquire Gatt Resource,and Make the upgrade state as{%d}",RCU_OTA_STATUS_INTERRUPTED));
        f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_INTERRUPTED;
        RequestForGattResource(BTMD_DEV_TYPE_RCU,BT_UUID_MAX_OFFSET);
#else
        EPGE_DBG(("Trigger the rcu ota update"));
        status = BTM_StartRcuOtaUpdate(f_rcu_info.address);
        if(status == OK)
        {
            f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_INITIATED;
        }
#endif
    }
}

/******************************************************************************
 * Function:      StartBluetoothActionTimer()
 * Inputs:        state
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Start the bluetooth action timer
 ******************************************************************************/
static STATUS StartBluetoothActionTimer(UBYTE state, ULONG time_duration, UBYTE* address)
{
    STATUS status = ERROR;

    // for safety.
    StopBluetoothActionTimer();

    f_bt_userdata.state = state;
    if(address)
        strcpy((char*)f_bt_userdata.address, (const char*)address);

    EPGE_DBG(("StartBluetoothActionTimer: time_duration = %u state = %d ", time_duration, f_bt_userdata.state));

    f_ble_action_timer.delay      = time_duration;
    f_ble_action_timer.timer_proc = BluetoothActionTimerCallback;

    status = TIMEUTIL_SetTimer(&f_ble_action_timer);

    if(status == OK)
    {
        f_ble_action_timer_running = TRUE;
    }

    EPGE_DBG(("StartBluetoothActionTimer: Return status: %u", status));
    return status;
}

/******************************************************************************
 * Function:      StopBluetoothActionTimer()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   Stop the bluetooth action timer
 ******************************************************************************/
static void StopBluetoothActionTimer(void)
{
    EPGE_DBG(("StopBluetoothActionTimer"));

    if(f_ble_action_timer_running == TRUE )
    {
        TIMEUTIL_ClearTimer(&f_ble_action_timer);
        f_ble_action_timer_running = FALSE;
    }
    SET_STATE(BT_PROCESS_STATE_IDLE);
    f_bt_userdata.state = BT_PROCESS_STATE_IDLE;
    f_bt_userdata.address[0] = '\0';
}

/******************************************************************************
 * Function:      RequestToReleaseGattResource()
 * Inputs:        BTMD_DEV_TYPE,BTM_GATT_RESOURCE_TYPE
 * Ouputs:        None
 * Returns:       None
 * Description:   Request to release Gatt Resource based on the UUID state
 ******************************************************************************/

static void RequestToReleaseGattResource(BTMD_DEV_TYPE device_type, BTM_GATT_RESOURCE_TYPE resource_type)
{
    BTM_PL_DEVICE_GATT_STATUS dev_gatt_status = {0};

    if((device_type == BTMD_DEV_TYPE_RCU) && (resource_type == BTM_GATT_RESOURCE_TYPE_OTA))
    {
        if(((f_rcu_info.gatt_data[BT_UUID_RCU_OTA_WRITE_OFFSET].uuid_type == BTM_DEVICE_GATT_UUID_TYPE_CHARACTERISTIC) &&
            (f_rcu_info.gatt_data[BT_UUID_RCU_OTA_WRITE_OFFSET].uuid_state == BT_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED) &&
            (f_rcu_info.gatt_data[BT_UUID_RCU_OTA_WRITE_OFFSET].uuid_prop.flag & BTM_GATT_UUID_FLAG_WRITE_WITHOUT_RESPONSE)) ||
            ((f_rcu_info.gatt_data[BT_UUID_RCU_OTA_READ_OFFSET].uuid_type == BTM_DEVICE_GATT_UUID_TYPE_CHARACTERISTIC) &&
            (f_rcu_info.gatt_data[BT_UUID_RCU_OTA_READ_OFFSET].uuid_state == BT_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED) &&
            (f_rcu_info.gatt_data[BT_UUID_RCU_OTA_READ_OFFSET].uuid_prop.flag & BTM_GATT_UUID_FLAG_NOTIFY)))
        {
            EPGE_DBG(("Triger Closing of Gatt Resource for OTA"));
            /*For OTA, only one request is enough to clean up both read and write UUID
            * Hence UUID info is not required to provide, respective vendor sdk shall
            * have the information cached in local data structure.
            */
            strcpy_s(dev_gatt_status.dev_addr,BTM_DEVICE_ADDRESS_LENGTH,f_rcu_info.address);
            dev_gatt_status.device_type = device_type;
            dev_gatt_status.resource_type = resource_type;
            if(OK == BTM_RemoteDevicCloseGattResource(&dev_gatt_status))
            {
                EPGE_DBG(("Posting of Gatt OTA Resource Release Success!!!!"));
                f_rcu_info.gatt_data[BT_UUID_RCU_OTA_READ_OFFSET].uuid_fd = 0;
                f_rcu_info.gatt_data[BT_UUID_RCU_OTA_WRITE_OFFSET].uuid_fd = 0;
            }
        }
    }
    if((device_type == BTMD_DEV_TYPE_RCU) && (resource_type == BTM_GATT_RESOURCE_TYPE_BATTERY_LEVEL))
    {
        if((f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid_type == BTM_DEVICE_GATT_UUID_TYPE_CHARACTERISTIC) &&
            (f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid_state == BT_DEVICE_GATT_UUID_STATE_NOTIFYING) &&
            (f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid_prop.flag & BTM_GATT_UUID_FLAG_NOTIFY))
        {
            strcpy_s(dev_gatt_status.dev_addr,BTM_DEVICE_ADDRESS_LENGTH,f_rcu_info.address);
            strcpy_s(dev_gatt_status.uuid,BTM_DEVICE_SERVICE_UUIDS_LENGTH,f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid);
            dev_gatt_status.device_type = device_type;
            dev_gatt_status.uuid_prop.uuid_state = f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid_state;
            dev_gatt_status.uuid_type = f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid_type;
            dev_gatt_status.uuid_prop.flag = f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid_prop.flag;
            dev_gatt_status.resource_type = f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].resource_type;
            dev_gatt_status.uuid_fd = f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid_fd;
            EPGE_DBG(("Triger Closing of Gatt Resource for Battery Level: offset[%d],UUID{%s},state{%d},prop{%d},fd{%d}",
                BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET,dev_gatt_status.uuid,dev_gatt_status.uuid_prop.uuid_state,dev_gatt_status.uuid_prop.flag,dev_gatt_status.uuid_fd));
            if(OK == BTM_RemoteDevicCloseGattResource(&dev_gatt_status))
            {
                EPGE_DBG(("Posting of Gatt Battery Level Resource Release Success!!!!"));
                f_rcu_info.gatt_data[BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET].uuid_fd = 0;
            }
        }
    }
}

/******************************************************************************
 * Function:      RequestRCUGattResource()
 * Inputs:        BTMD_DEV_TYPE,BT_UUID_OFFSET
 * Ouputs:        None
 * Returns:       None
 * Description:   Request for the Gatt Resource based on the UUID state
 ******************************************************************************/
static void RequestForGattResource(BTMD_DEV_TYPE device_type, BT_UUID_OFFSET uuid_ofset)
{
    BTM_PL_DEVICE_GATT_STATUS dev_gatt_status = {0};
    BT_UUID_OFFSET offset = BT_UUID_MAX_OFFSET;

    /* Once an UUID interface has been added with the device, the UUID need to be acquired to get the UUID fd.
    * To acquire the UUID, the device has to be in connected and service resolved state.
    * Hence the acquition request is checked on each time after receiving of following events -
    * "BTM_DEVICE_GATT_UUID_STATE_ADDED", "BTM_DEVICE_CONNECTED" and "EV_BT_SERVICE_RESOLVE_STATUS = TRUE"
    * Once an UUID has been acquired, its respective fd is requested to be monitored (if the fd is valid),
    * to start the data transfer process.
    */

    EPGE_DBG(("RequestForGattResource:device connect = {%d}, service resolved = {%d}",
        f_rcu_info.device_connect,f_rcu_info.srv_rslvd));
    if((device_type == BTMD_DEV_TYPE_RCU) &&
        (f_rcu_info.device_connect == BTM_DEVICE_CONNECTED) &&
        (f_rcu_info.srv_rslvd == TRUE))
    {

        /* If uuid_ofset value is BT_UUID_MAX_OFFSET, then request is for all uuids
         *  otherwise its for specific uuid
         */
        offset = (uuid_ofset == BT_UUID_MAX_OFFSET)? 0 : uuid_ofset;
        do
        {
            if(((offset == BT_UUID_RCU_OTA_READ_OFFSET) &&
                 ((f_rcu_info.gatt_data[offset].uuid_state == BT_DEVICE_GATT_UUID_STATE_ADDED) ||
                   (f_rcu_info.gatt_data[offset].uuid_state == BT_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED) ||
                   (f_rcu_info.gatt_data[offset].uuid_state == BT_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED_STOPPED)))||
               ((offset == BT_UUID_RCU_OTA_WRITE_OFFSET) &&
                ((f_rcu_info.gatt_data[offset].uuid_state == BT_DEVICE_GATT_UUID_STATE_ADDED) ||
                  (f_rcu_info.gatt_data[offset].uuid_state == BT_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED) ||
                  (f_rcu_info.gatt_data[offset].uuid_state == BT_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED_STOPPED)))||
                ((offset == BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET) &&
                ((f_rcu_info.gatt_data[offset].uuid_state == BT_DEVICE_GATT_UUID_STATE_ADDED) ||
                (f_rcu_info.gatt_data[offset].uuid_state == BT_DEVICE_GATT_UUID_STATE_NOTIFY_STOPPED))))
            {
                strcpy_s(dev_gatt_status.dev_addr,BTM_DEVICE_ADDRESS_LENGTH,f_rcu_info.address);
                strcpy_s(dev_gatt_status.uuid,BTM_DEVICE_SERVICE_UUIDS_LENGTH,f_rcu_info.gatt_data[offset].uuid);
                dev_gatt_status.device_type = device_type;
                dev_gatt_status.uuid_prop.uuid_state = f_rcu_info.gatt_data[offset].uuid_state;
                dev_gatt_status.uuid_type = f_rcu_info.gatt_data[offset].uuid_type;
                dev_gatt_status.uuid_prop.flag = f_rcu_info.gatt_data[offset].uuid_prop.flag;
                dev_gatt_status.resource_type = f_rcu_info.gatt_data[offset].resource_type;
                dev_gatt_status.uuid_fd = f_rcu_info.gatt_data[offset].uuid_fd;
                EPGE_DBG(("RequestForGattResource offset[%d],UUID{%s},state{%d},prop{%d},fd{%d}",
                    offset,dev_gatt_status.uuid,dev_gatt_status.uuid_prop.uuid_state,dev_gatt_status.uuid_prop.flag,dev_gatt_status.uuid_fd));
                do
                {
                    if(((dev_gatt_status.uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED) ||
                        (dev_gatt_status.uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED)) &&
                        (dev_gatt_status.uuid_fd <= 0))
                    {
                        break;
                    }
                    if(OK == BTM_RemoteDeviceAcquireGattResource(&dev_gatt_status))
                    {
                        EPGE_DBG(("RequestForGattResource Succes for UUID{%s} state{%d}",dev_gatt_status.uuid,dev_gatt_status.uuid_prop.uuid_state));
                        if((offset == BT_UUID_RCU_OTA_WRITE_OFFSET) &&
                            ((dev_gatt_status.uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_ADDED) ||
                             (dev_gatt_status.uuid_prop.uuid_state == BT_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED_STOPPED)))
                        {
                            f_rcu_info.gatt_data[offset].uuid_state = BT_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED_REQUESTED;
                            EPGE_DBG(("RequestForGattResource Succes for UUID{%s} state changed to{%d}",f_rcu_info.gatt_data[offset].uuid,f_rcu_info.gatt_data[offset].uuid_state));
                        }
                        if((offset == BT_UUID_RCU_OTA_READ_OFFSET) &&
                            ((dev_gatt_status.uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_ADDED) ||
                             (dev_gatt_status.uuid_prop.uuid_state == BT_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED_STOPPED)))
                        {
                            f_rcu_info.gatt_data[offset].uuid_state = BT_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED_REQUESTED;
                            EPGE_DBG(("RequestForGattResource Succes for UUID{%s} state changed to{%d}",f_rcu_info.gatt_data[offset].uuid,f_rcu_info.gatt_data[offset].uuid_state));
                        }
                        if((offset == BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET) &&
                            ((dev_gatt_status.uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_ADDED)||
                            (dev_gatt_status.uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY)))
                        {
                            f_rcu_info.gatt_data[offset].uuid_state = BT_DEVICE_GATT_UUID_STATE_NOTIFY_REQUESTED;
                            EPGE_DBG(("RequestForGattResource Succes for UUID{%s} state changed to{%d}",f_rcu_info.gatt_data[offset].uuid,f_rcu_info.gatt_data[offset].uuid_state));
                        }
                    }
                }while(0);
            }
            offset = (uuid_ofset == BT_UUID_MAX_OFFSET) ? (offset+1) : BT_UUID_MAX_OFFSET;
        }while(offset < BT_UUID_MAX_OFFSET);
    }
}

/******************************************************************************
 * Function:      BLUETOOTH_EventHandler()
 * Inputs:        event, payload
 * Ouputs:        None
 * Returns:       Status
 * Description:   Notifies the Bluetooth status
 ******************************************************************************/
STATUS BLUETOOTH_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = OK;
    errno_t err_status = EINVAL;
    int32_t str_cmp_result = 0;
    BTM_PL_PAIRING_CONFIRMATION_REQUEST  *pairing_confirmation_pl = NULL;
    BTM_PL_PAIRING_STATUS *pairing_status_pl = NULL;
    BTM_PL_DISCOVERY_UPDATE_STATUS update_status_pl = {0};
    BTM_PL_SCANNING_STATUS *scan_status_pl = NULL;
    PL_REMOTE_DEVICE_PAIR_REQUEST remote_device_pair_req = {0};
    BTM_REMOTE_DEVICE removed_remote_dev = {0};
    BTM_PL_CONNECT_STATUS *connect_status=NULL;
    BTM_PL_MEDIA_TRANSPORT_STATUS* media_transport_status = NULL;
    BTM_SCAN_RESULT *pld_for_btry_status = NULL;
    BTMD_DEV_TYPE device = BTMD_DEV_TYPE_UNKNOWN;
    BTM_PL_RCU_OTA_DOWNLOAD_STATUS *pld_rcu_ota_status = NULL;
    BTM_PL_DEVICE_GATT_STATUS *pld_dev_gatt_status = NULL;
    BTM_PL_SERVICE_RESOLVE_STATUS *pld_dev_srv_rslv_status = NULL;
    uint32_t bt_discovery_timeout;

    EPGE_ENTRY_DBG(("BLUETOOTH_EventHandler"));

    switch (event)
    {
    case EV_BT_PAIRING_CONFIRMATION_REQUEST:
        pairing_confirmation_pl = (BTM_PL_PAIRING_CONFIRMATION_REQUEST *) payload;
        EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_PAIRING_CONFIRMATION_REQUEST from remote_address [%s] handle [%d]",
            pairing_confirmation_pl->remote_address, pairing_confirmation_pl->h_request));
        NotifyBluetoothPairingConfirmationRequest((BTM_ADAPTER_ID)pairing_confirmation_pl->adapter_id, pairing_confirmation_pl->h_request, (UBYTE *)pairing_confirmation_pl->remote_address, (ULONG)pairing_confirmation_pl->request, pairing_confirmation_pl->info);
        break;

    case EV_BT_PAIRING_STATUS:
        StopBluetoothActionTimer();
        pairing_status_pl = (BTM_PL_PAIRING_STATUS *) payload;
        EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_PAIRING_STATUS handle [%d] pairing_status_pl->dev_type = %d pairing_status_pl->dev_type = %d", pairing_status_pl->h_request, pairing_status_pl->status, pairing_status_pl->dev_type));
        if(pairing_status_pl->dev_type == BTMD_DEV_TYPE_HEADSET && pairing_status_pl->status == BTM_PAIRING_STATUS_SUCCEED)
        {
            EPGE_DBG(("BLUETOOTH_EventHandler: Initiate connect {address [%s]}", pairing_status_pl->address));
            SetActiveHeadsetDevice((const char*)pairing_status_pl->address);
            status = BTM_ConnectRemoteDevice(pairing_status_pl->adapter_id, (char *)pairing_status_pl->address);
            StartBluetoothActionTimer(BT_PROCESS_STATE_CONNECT_IN_PROGRESS, CONNECT_TIMEOUT, (UBYTE*)pairing_status_pl->address);
            SET_STATE(BT_PROCESS_STATE_CONNECT_IN_PROGRESS);
        }
        NotifyBluetoothPairingStatus((BTM_ADAPTER_ID)pairing_status_pl->adapter_id, pairing_status_pl->h_request, (ULONG)pairing_status_pl->status);
        break;

    case EV_BT_REMOTE_DEVICE_FOUND:
        err_status = memcpy_s(&update_status_pl, sizeof(BTM_PL_DISCOVERY_UPDATE_STATUS), payload, sizeof(BTM_PL_DISCOVERY_UPDATE_STATUS));
        if (EOK == err_status)
        {
            EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_REMOTE_DEVICE_FOUND Address = %s\n name = %s\n friendly_name = %s\n icon = %s\n dev_class = %d\n Paired = %d Connected = %d\n",
                  update_status_pl.address, update_status_pl.name, update_status_pl.friendly_name, update_status_pl.icon, update_status_pl.dev_class, update_status_pl.paired, update_status_pl.connected));
            if( f_discoveryFillterMask == BT_DEVICE_FILTER_BITMASK_RCU)
            {
                strcmp_s((const char*)update_status_pl.appearance,BTM_DEVICE_APPEARANCE_NAME_LENGTH,BTM_RCU_APPEARANCE_TYPE,&str_cmp_result);
                EPGE_DBG(("BLUETOOTH_EventHandler: f_bt_state = %d update_status_pl.appearance [%s] str_cmp_result [%d]", f_bt_state, update_status_pl.appearance, str_cmp_result));
                if(str_cmp_result == 0)
                {
                    NotifyBluetoothDiscoveryUpdateStatus(&update_status_pl);
                    if( f_bt_state == BT_PROCESS_STATE_SCAN_IN_PROGRESS )
                    {
                            BTM_StopRemoteDeviceDiscovery((BTM_ADAPTER_ID)ADAPTER_ID);
                            StopBluetoothActionTimer();
                            BTM_PairRemoteDevice((BTM_ADAPTER_ID)ADAPTER_ID, (char*)update_status_pl.address);
                            StartBluetoothActionTimer(BT_PROCESS_STATE_PAIR_IN_PROGRESS,PAIRING_TIMEOUT,(UBYTE*)update_status_pl.address);
                            SET_STATE(BT_PROCESS_STATE_PAIR_IN_PROGRESS);
                            strcpy_s((char*)f_rcu_info.address,BTM_DEVICE_ADDRESS_LENGTH,(const char*)update_status_pl.address);
                            f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_NOT_INITIATED;
                            EPGE_DBG(("BLUETOOTH_EventHandler: dev_address= [%s] ",f_rcu_info.address));
                    }
                }
            }
            else if(f_discoveryFillterMask == BT_DEVICE_FILTER_BITMASK_HEADSET_UUID || f_discoveryFillterMask == BT_DEVICE_FILTER_BITMASK_HEADSET)
            {
                strcmp_s((const char*)update_status_pl.icon,BTM_DEVICE_ICON_NAME_LENGTH,BTM_HEADSET_ICON,&str_cmp_result);
                EPGE_DBG(("BLUETOOTH_EventHandler: update_status_pl.icon [%s] str_cmp_result [%d]", update_status_pl.icon, str_cmp_result));
                if(str_cmp_result == 0)
                {
                    NotifyBluetoothDiscoveryUpdateStatus(&update_status_pl);
                }
            }
            else
            {
                if(ERR_IS_OK (strcmp_s((const char*)update_status_pl.appearance,BTM_DEVICE_APPEARANCE_NAME_LENGTH,BTM_RCU_APPEARANCE_TYPE,
                &str_cmp_result))&& (!str_cmp_result))
                {
                    strcpy_s((char*)f_rcu_info.address,BTM_DEVICE_ADDRESS_LENGTH,(const char*)update_status_pl.address);
                    f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_NOT_INITIATED;
                    EPGE_DBG(("BLUETOOTH_EventHandler: dev_address= [%s] ",f_rcu_info.address));
                }
                NotifyBluetoothDiscoveryUpdateStatus(&update_status_pl);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("BLUETOOTH_EventHandler: Memcpy Failed for device found payload\n"));
        }
        break;

    case EV_BT_SCANNING_STATUS:
        scan_status_pl = (BTM_PL_SCANNING_STATUS *) payload;
        EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_SCANNING_STATUS state [%d] num_scanned_devices [%d]",
        scan_status_pl->state, scan_status_pl->num_scanned_devices));
        NotifyBluetoothScanningStatus(BLUETOOTH_SCAN_ID, (ULONG)scan_status_pl->state, scan_status_pl->num_scanned_devices);
        break;

    case EV_BT_PAIR_REQUEST:
        err_status = memcpy_s(&remote_device_pair_req, sizeof(PL_REMOTE_DEVICE_PAIR_REQUEST), payload, sizeof(PL_REMOTE_DEVICE_PAIR_REQUEST));
        if (EOK == err_status)
        {
            EPGE_DBG((" -EV_BT_PAIR_REQUEST - Address = %s\n", remote_device_pair_req.remote_dev));
            status = BTM_PairRemoteDevice((BTM_ADAPTER_ID)remote_device_pair_req.bluetooth_adapter_id, (char *)remote_device_pair_req.remote_dev.address);
        }
        else
        {
            EPGE_ERROR_DBG(("BLUETOOTH_EventHandler: Memcpy Failed for pair request\n"));
        }
        break;

    case EV_BT_REMOTE_DEVICE_DISAPPEARED:
        err_status = memcpy_s(&removed_remote_dev, sizeof(BTM_REMOTE_DEVICE), payload, sizeof(BTM_REMOTE_DEVICE));
        if (EOK == err_status)
        {
            EPGE_DBG((" -EV_BT_REMOTE_DEVICE_DISAPPEARED - Address = %s\n", removed_remote_dev.address));
            NotifyBluetoothDevicRemoveStatus((UBYTE*)removed_remote_dev.address, (ULONG)RESPONSE_OK);
        }
        else
        {
            EPGE_ERROR_DBG(("BLUETOOTH_EventHandler: Memcpy Failed for remove device\n"));
        }
        break;

    case EV_BT_CONNECT_STATUS:
        connect_status = (BTM_PL_CONNECT_STATUS *)payload;
        do
        {
            EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_CONNECT_STATUS { state=%d,h_request = %x,f_action_performed_address = %s,connect_status->addr = %s", \
                                        connect_status->ev_connect, connect_status->h_request, f_action_performed_address, connect_status->device.address));
            EPGE_DBG(("EV_BT_CONNECT_STATUS:  state=%d = f_active_headset_dev_addr = %s connect_address = %s", \
                            connect_status->ev_connect, f_active_headset_dev_addr, connect_status->device.address));
            EPGE_DBG(("BLUETOOTH_EventHandler: BEFORE OF BTMRDConvertAppearanceValue {%s:  %d} {%s} icon: %s p:%d c:%d ",
                connect_status->device.appearance,connect_status->device.num_services,
                connect_status->device.name,connect_status->device.icon,connect_status->device.paired,connect_status->device.connected));

            if(ERR_IS_OK(strcmp_s((char*)BTM_RCU_APPEARANCE_TYPE,BTM_DEVICE_APPEARANCE_NAME_LENGTH,
                            (char*)connect_status->device.appearance,&str_cmp_result))
                            && (!str_cmp_result))
            {
                device = BTMD_DEV_TYPE_RCU;
            }
            else if(ERR_IS_OK (strcmp_s(connect_status->device.icon,BTM_DEVICE_ICON_NAME_LENGTH,BTM_HEADSET_ICON,
                &str_cmp_result))&& (!str_cmp_result))
            {
                device = BTMD_DEV_TYPE_HEADSET;
            }
            else
            {
                EPGE_DBG(("BLUETOOTH_EventHandler: BLE device is =[ %d ] ",device));
            }

            if(device == BTMD_DEV_TYPE_HEADSET)
            {
                /* Handling the use case of auto disconnect previous connected Headset and connect new. headset */
                if(connect_status->ev_connect == BTM_DEVICE_DISCONNECTED && \
                        !strcmp((const char*)f_action_performed_address, (const char*)connect_status->device.address))
                {
                    memset(f_action_performed_address, 0x0, sizeof(f_action_performed_address));
                    HandleBTHeadsetEvent();
                    EPGE_DBG(("BLUETOOTH_EventHandler: HandleBTHeadsetEvent"));
                    break;
                }
                else if((connect_status->ev_connect == BTM_DEVICE_CONNECTED) && strcmp((char*)f_active_headset_dev_addr, (char*)connect_status->device.address))
                {
                    EPGE_DBG(("BLUETOOTH_EventHandler: <AUTO CONNECT DETECTED>disconnect device {address = %s}", connect_status->device.address));
                    status = BTM_DisConnectRemoteDevice((BTM_ADAPTER_ID)ADAPTER_ID,(char *)connect_status->device.address);
                    strcpy((char*)f_action_performed_address, (const char*)connect_status->device.address);
                    f_bt_action_data.action = BT_PROCESS_ACTION_SENT_CONNECT_REQ_TO_APP;
                    strcpy((char*)f_bt_action_data.address,(const char*)connect_status->device.address);
                    memcpy(&f_bt_action_data.device, &connect_status->device, sizeof(BTM_REMOTE_DEVICE_INFO));
                    break;
                }
                else
                {
                    EPGE_DBG(("EV_BT_CONNECT_STATUS:  f_bt_state=%d = f_bt_userdata.address = %s connect_address = %s", \
                                 f_bt_state, f_bt_userdata.address, connect_status->device.address));
                     if((f_bt_state == BT_PROCESS_STATE_CONNECT_IN_PROGRESS ||  f_bt_state == BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS)
                        && !strcmp((const char*)f_bt_userdata.address,(const char*)connect_status->device.address))
                    {
                        StopBluetoothActionTimer();
                        NotifyBluetoothDeviceConnectStatus((UBYTE*)connect_status->device.address,(ULONG)connect_status->ev_connect);
                    }
                }
            }
            else if((device == BTMD_DEV_TYPE_RCU) && (ERR_IS_OK(strcmp_s((const char*)f_rcu_info.address,BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH,
            (const char*)connect_status->device.address,&str_cmp_result))&& (!str_cmp_result)))
            {
                f_rcu_info.device_connect = connect_status->ev_connect;
                EPGE_DBG(("EV_BT_CONNECT_STATUS: dev_address = %s connect_status = %d ota trigger state=%d rcu_ota_supported =%d ",
                f_rcu_info.address,f_rcu_info.device_connect,f_rcu_info.ota_upgrade_status,f_rcu_ota_update_is_supported));
                EPGE_DBG(("EV_BT_CONNECT_STATUS:RCU OTA Read UUID State = %d,prop =%d ,service_resolved = %d",
                    f_rcu_info.gatt_data[BT_UUID_RCU_OTA_READ_OFFSET].uuid_state,f_rcu_info.gatt_data[BT_UUID_RCU_OTA_READ_OFFSET].uuid_prop.flag,f_rcu_info.srv_rslvd));
                /* If the RCU OTA Read and Write UUID has been added but not been acquired
                * make a request to acquire the UUID
                */
                if(connect_status->ev_connect == BTM_DEVICE_CONNECTED)
                {
                    RequestForGattResource(device,BT_UUID_MAX_OFFSET);
                }
                if(connect_status->ev_connect == BTM_DEVICE_DISCONNECTED)
                {
                    RequestToReleaseGattResource(device,BTM_GATT_RESOURCE_TYPE_OTA);
                    RequestToReleaseGattResource(device,BTM_GATT_RESOURCE_TYPE_BATTERY_LEVEL);
                }
            }
            else
            {
                EPGE_DBG(("BLUETOOTH_EventHandler: device = %d ", device));
            }
        }while(FALSE);
      break;

    case EV_BT_REMOVED_ALL:
        EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_REMOVED_ALL f_bt_state = %d ", f_bt_state));
        if( f_bt_state == BT_PROCESS_STATE_REMOVE_IN_PROGRESS )
        {
            BTM_SCAN_FILTER filter = {0};
            UBYTE index = 0, uuidlen = 0;
            if(f_discoveryFillterMask & BT_DEVICE_FILTER_BITMASK_RCU)
            {
                memset(&filter,0,sizeof(BTM_SCAN_FILTER));
                for(index = 0; (index < (sizeof(rcu_filter_uuids)/sizeof(char*)) && uuidlen < BTM_MAX_SERVICE_FILTERS); ++index)
                {
                    strcpy((char*)filter.uuids[uuidlen], (const char*)rcu_filter_uuids[index]);
                    ++uuidlen;
                }
                strcpy((char*)filter.transport,(const char*)rcu_filter_transport);
                filter.filter_by = BTM_SCAN_FILTER_BY_SERVICE_UUID | BTM_SCAN_FILTER_BY_TRANSPORT;
                status = BTM_SetDiscoveryFilter(ADAPTER_ID, &filter);
                memset_s(&f_rcu_info,sizeof(BT_RCU_STATUS), 0x0, sizeof(BT_RCU_STATUS));
                f_rcu_info.device_connect = BTM_DEVICE_DISCONNECTED;
                f_rcu_info.battery_percenatge = RCU_INVALID_BATTERY_PERCENTAGE;
                f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_NONE;
                f_rcu_ota_update_is_supported = CLIENT_IsRcuSWUpdateSupported();
                EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_REMOVED_ALL rcu_ota_is_supported = %d ",f_rcu_ota_update_is_supported));
            }
            status = BTM_InitiateRemoteDeviceDiscovery(ADAPTER_ID);
            bt_discovery_timeout = CLIENT_GetBTDiscoveryTimeout();
            EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_REMOVED_ALL bt_discovery_timeout = %d ",bt_discovery_timeout));
            StartBluetoothActionTimer(BT_PROCESS_STATE_SCAN_IN_PROGRESS, (ULONG)bt_discovery_timeout, NULL);
            SET_STATE(BT_PROCESS_STATE_SCAN_IN_PROGRESS);
        }
        break;

    case EV_BT_MEDIA_TRANSPORT_STATUS:
        media_transport_status = (BTM_PL_MEDIA_TRANSPORT_STATUS*)payload;
        EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_MEDIA_TRANSPORT_STATUS {addr = %s status = %d}", media_transport_status->address, media_transport_status->status));
        if(media_transport_status->status == BTM_DEVICE_MEDIA_TRANSPORT_STATUS_IDLE)
            ResetActiveHeadsetDevice(media_transport_status->address);
        break;
    case EV_BT_BATTERY_STATUS:
        pld_for_btry_status = (BTM_SCAN_RESULT*)payload;
        EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_BATTERY_STATUS {addr = %s Battery status = %d}",pld_for_btry_status->address,pld_for_btry_status->battery_percentage));

        if((ERR_IS_OK(strcmp_s((const char*)f_rcu_info.address,BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH,
            (const char*)pld_for_btry_status->address,&str_cmp_result)) && (!str_cmp_result)) &&
        (ERR_IS_OK(strcmp_s((char*)BTM_RCU_APPEARANCE_TYPE,BTM_DEVICE_APPEARANCE_NAME_LENGTH,
            (char*)pld_for_btry_status->appearance,&str_cmp_result)) && (!str_cmp_result)))
        {
            f_rcu_info.battery_percenatge = pld_for_btry_status->battery_percentage;
            EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_BATTERY_STATUS { Battery percentage = %d}",f_rcu_info.battery_percenatge));
        }
        break;
    case EV_BT_SERVICE_RESOLVE_STATUS:
        pld_dev_srv_rslv_status = (BTM_PL_SERVICE_RESOLVE_STATUS*)payload;
        if(pld_dev_srv_rslv_status != NULL)
        {
            EPGE_DBG(("BLUETOOTH_EventHandler : EV_BT_SERVICE_RESOLVE_STATUS dev={%s},service_resolved status={%d},connected={%d},paired={%d}",
                pld_dev_srv_rslv_status->addr,pld_dev_srv_rslv_status->service_resolved,pld_dev_srv_rslv_status->is_connected,pld_dev_srv_rslv_status->is_paired));
            /* If the RCU OTA Read and Write UUID has been added but not been acquired
            * make a request to acquire the UUID
            */
            if(pld_dev_srv_rslv_status->device_type == BTMD_DEV_TYPE_RCU)
            {
                f_rcu_info.srv_rslvd = pld_dev_srv_rslv_status->service_resolved;
                if(pld_dev_srv_rslv_status->service_resolved == TRUE)
                {
                    RequestForGattResource(pld_dev_srv_rslv_status->device_type,BT_UUID_MAX_OFFSET);
                }
            }
        }
        break;
    case EV_BT_GATT_STATUS:
        pld_dev_gatt_status = (BTM_PL_DEVICE_GATT_STATUS*)payload;
        int ofst = BT_UUID_MAX_OFFSET;
        if(pld_dev_gatt_status != NULL)
        {
            EPGE_DBG(("BLUETOOTH_EventHandler:EV_BT_GATT_STATUS dev={%s}, dev_type={%d},uuid_type={%d},uuid{%s},uuid state{%d},property change {0x%x}",
                pld_dev_gatt_status->dev_addr,pld_dev_gatt_status->device_type,pld_dev_gatt_status->uuid_type,pld_dev_gatt_status->uuid,pld_dev_gatt_status->uuid_prop.uuid_state,pld_dev_gatt_status->uuid_prop_type));
            if(pld_dev_gatt_status->device_type == BTMD_DEV_TYPE_RCU)
            {
                switch(pld_dev_gatt_status->uuid_type)
                {
                    case BTM_DEVICE_GATT_UUID_TYPE_SERVICE:
                         if(pld_dev_gatt_status->uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_ADDED)
                         {
                            /*This is a special case for  OMNI RCU sdk on MTK stack.
                            * As of today there is no valid usecase to handle XBT_GATT_UUID_TYPE_SERVICE
                            * in Bluez stack
                            */
                            status = BTM_RemoteDeviceAcquireGattResource(pld_dev_gatt_status);
                         }
                         break;
                    case BTM_DEVICE_GATT_UUID_TYPE_CHARACTERISTIC:
                        if(pld_dev_gatt_status->uuid_prop_type & 
                            (BTM_GATT_UUID_PROPERTY_TYPE_STATE_CHANGE | BTM_GATT_UUID_PROPERTY_TYPE_FLAG))
                        {
                            if((pld_dev_gatt_status->uuid_prop.flag & BTM_GATT_UUID_FLAG_NOTIFY) &&
                                (pld_dev_gatt_status->resource_type == BTM_GATT_RESOURCE_TYPE_OTA) &&
                                (f_rcu_ota_update_is_supported))
                            {
                                ofst = BT_UUID_RCU_OTA_READ_OFFSET;
                            }
                            if((pld_dev_gatt_status->uuid_prop.flag & BTM_GATT_UUID_FLAG_WRITE_WITHOUT_RESPONSE) &&
                                (pld_dev_gatt_status->resource_type == BTM_GATT_RESOURCE_TYPE_OTA) &&
                                (f_rcu_ota_update_is_supported))
                            {
                                ofst = BT_UUID_RCU_OTA_WRITE_OFFSET;
                            }
                            if((pld_dev_gatt_status->uuid_prop.flag & (BTM_GATT_UUID_FLAG_NOTIFY | BTM_GATT_UUID_FLAG_READ)) &&
                                (pld_dev_gatt_status->resource_type == BTM_GATT_RESOURCE_TYPE_BATTERY_LEVEL))
                            {
                                ofst = BT_UUID_BATTERY_LVL_NOTIFICATION_OFFSET;
                            }
                            /* Store the Gatt Info into Global data structure */
                            if((ofst >= 0) && (ofst < BT_UUID_MAX_OFFSET))
                            {
                                f_rcu_info.gatt_data[ofst].resource_type = pld_dev_gatt_status->resource_type;
                                f_rcu_info.gatt_data[ofst].uuid_prop.flag = pld_dev_gatt_status->uuid_prop.flag;
                                f_rcu_info.gatt_data[ofst].uuid_type = pld_dev_gatt_status->uuid_type;
                                f_rcu_info.gatt_data[ofst].uuid_state = pld_dev_gatt_status->uuid_prop.uuid_state;
                                f_rcu_info.gatt_data[ofst].uuid_fd = pld_dev_gatt_status->uuid_fd;
                                strcpy_s(f_rcu_info.gatt_data[ofst].uuid,BTM_DEVICE_SERVICE_UUIDS_LENGTH,pld_dev_gatt_status->uuid);
                                EPGE_DBG(("BLUETOOTH_EventHandler:EV_BT_GATT_STATUS offset[%d],uuid_type={%d},uuid{%s},uuid state{%d}, uuid prop{0x%x},uuid fd{%d}",
                                            ofst,f_rcu_info.gatt_data[ofst].uuid_type,f_rcu_info.gatt_data[ofst].uuid,
                                            f_rcu_info.gatt_data[ofst].uuid_state,f_rcu_info.gatt_data[ofst].uuid_prop.flag,
                                            f_rcu_info.gatt_data[ofst].uuid_fd));
                            }
                            if((pld_dev_gatt_status->uuid_prop.uuid_state != BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY) &&
                                (pld_dev_gatt_status->uuid_prop.uuid_state != BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY_ACUIRED) &&
                                (pld_dev_gatt_status->uuid_prop.uuid_state != BTM_DEVICE_GATT_UUID_STATE_STOP_WRITE_ACQUIRED) &&
                                (pld_dev_gatt_status->uuid_prop.uuid_state != BTM_DEVICE_GATT_UUID_STATE_REMOVED) &&
                                (ofst != BT_UUID_MAX_OFFSET))
                            {
                                RequestForGattResource(pld_dev_gatt_status->device_type,ofst);
                            }
                            if((pld_dev_gatt_status->uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY_ACUIRED) ||
                                (pld_dev_gatt_status->uuid_prop.uuid_state == BTM_DEVICE_GATT_UUID_STATE_STOP_WRITE_ACQUIRED))
                            {
                                EPGE_DBG(("BLUETOOTH_EventHandler:uuid_state{%d}",pld_dev_gatt_status->uuid_prop.uuid_state));
                                if((f_rcu_info.gatt_data[BT_UUID_RCU_OTA_READ_OFFSET].uuid_state == BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY_ACUIRED) &&
                                    (f_rcu_info.gatt_data[BT_UUID_RCU_OTA_WRITE_OFFSET].uuid_state == BTM_DEVICE_GATT_UUID_STATE_STOP_WRITE_ACQUIRED))
                                {
                                    EPGE_DBG(("BLUETOOTH_EventHandler:{%d} and {%d} are in stopped state and OTA state{%d}",
                                        BT_UUID_RCU_OTA_READ_OFFSET,BT_UUID_RCU_OTA_WRITE_OFFSET,f_rcu_info.ota_upgrade_status));
                                    if((f_rcu_info.ota_upgrade_status == RCU_OTA_STATUS_INPROGRESS)||
                                        (f_rcu_info.ota_upgrade_status == RCU_OTA_STATUS_STARTED))
                                    {
                                        EPGE_DBG(("BLUETOOTH_EventHandler:Making OTA state as %d",RCU_OTA_STATUS_INTERRUPTED));
                                        f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_INTERRUPTED;
                                    }
                                }
                            }
                        }
                        break;
                    case BTM_DEVICE_GATT_UUID_TYPE_DESCRIPTOR:
                        break;
                    default:
                        break;
                }
            }
        }
        break;
    case EV_BT_RCU_OTA_DOWNLOAD_STATUS:
        pld_rcu_ota_status = (BTM_PL_RCU_OTA_DOWNLOAD_STATUS*)payload;

        if(pld_rcu_ota_status != NULL)
        {
            EPGE_DBG(("BLUETOOTH_EventHandler: EV_BT_RCU_OTA_DOWNLOAD_PROGRESS {download percentage = %d} address=%s status= %d ",
                pld_rcu_ota_status->download_percent,pld_rcu_ota_status->remote_address,pld_rcu_ota_status->status));
            /* Algorithm explanation
            1. After first Gatt connection is established, when ever RCU version information is available and OTA not initiated we trigger OTA.
            2. when ever there is a second connection for the same MACID ,OTA trigger will be initiated state
                RCU_OTA_STATUS_INITIATED.so OTA update will not be triggeres.
            3. when ever there is a previously failed OTA for ABORTED, NOT_CONNECTED,LOW_BATTERY
                we check for ota status RCU_OTA_STATUS_INTERRUPTED and reinitiate the OTA trigger
                irrespective of first or subsiquent connection.
            */
            if(pld_rcu_ota_status->status == BTM_RCU_OTA_STATUS_VERSION_AVAILABLE)
            {
                if((f_rcu_ota_update_is_supported) &&
                (f_rcu_info.ota_upgrade_status == RCU_OTA_STATUS_NOT_INITIATED || f_rcu_info.ota_upgrade_status == RCU_OTA_STATUS_INTERRUPTED))
                {
                    EPGE_DBG(("Trigger the rcu ota update"));
                    status = BTM_StartRcuOtaUpdate(pld_rcu_ota_status->remote_address);
                    if (status == OK)
                    {
                        f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_INITIATED;
                    }
                }
                else
                {
                    /*Need to release the OTA resource*/
                    RequestToReleaseGattResource(BTMD_DEV_TYPE_RCU,BTM_GATT_RESOURCE_TYPE_OTA);
                }
            }
            else
            {
                NotifyRCUOtaStatus(pld_rcu_ota_status->download_percent,pld_rcu_ota_status->status,pld_rcu_ota_status->remote_address);

                if((pld_rcu_ota_status->status == BTM_RCU_OTA_STATUS_BATTERY_LOW) || (pld_rcu_ota_status->status == BTM_RCU_OTA_STATUS_NOT_CONNECTED))
                {
                    f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_INTERRUPTED;
                }
                else if((f_rcu_ota_update_is_supported) && (pld_rcu_ota_status->status == BTM_RCU_OTA_STATUS_ABORTED) && (f_rcu_ota_action_timer_running == FALSE))
                {
                    status = TIMERUTIL_StartTimer(&f_rcu_ota_trigger_timer_id,RCU_OTA_ACTION_TIMER_DELAY,BluetoothRCUOTAActionTimerCallback,NULL);
                    if(status == OK)
                    {
                        f_rcu_ota_action_timer_running = TRUE;
                    }
                }
            }
        }
        break;
    default:
        break;
    }
    EPGE_EXIT_DBG(("BLUETOOTH_EventHandler"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothStartBluetoothAdapter()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   StartBluetoothAdapter
 ******************************************************************************/
STATUS ENGAPIBluetoothStartBluetoothAdapter(_in_ USHORT bluetooth_adapter_id)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothStartBluetoothAdapter"));
    status = BTM_StartAdapter(bluetooth_adapter_id);
    EPGE_DBG(("ENGAPIBluetoothStartBluetoothAdapter: bluetooth_adapter_id [%d] BTM_StartAdapter status [%d]", bluetooth_adapter_id, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothStartBluetoothAdapter"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothGetBluetoothAdapterInfo()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        bluetooth_adapter_info
 * Returns:       STATUS
 * Description:   GetBluetoothAdapterInfo
 ******************************************************************************/
STATUS ENGAPIBluetoothGetBluetoothAdapterInfo(
    _in_ USHORT bluetooth_adapter_id, _out_ BLUETOOTH_ADAPTER_INFO *bluetooth_adapter_info)
{
    STATUS  status = ERROR;
    BTM_ADAPTER_INFO adapter_info;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothGetBluetoothAdapterInfo"));
    status = BTM_GetAdapterInfo(bluetooth_adapter_id, &adapter_info);
    EPGE_DBG(("ENGAPIBluetoothStartBluetoothAdapter: BTM_GetAdapterInfo status [%d]", status));
    if(status == OK)
    {
        bluetooth_adapter_info->device_class = adapter_info.dev_class;
        memcpy(bluetooth_adapter_info->address, adapter_info.address, BTM_DEVICE_ADDRESS_LENGTH);
        memcpy(bluetooth_adapter_info->friendly_name, adapter_info.friendly_name, BTM_DEVICE_NAME_LENGTH);
        bluetooth_adapter_info->adapter_states.discoverable = adapter_info.discoverable;
        bluetooth_adapter_info->adapter_states.poweredOn = adapter_info.powered;
        bluetooth_adapter_info->adapter_states.pairable = adapter_info.pairable;
        bluetooth_adapter_info->adapter_states.discovering = adapter_info.discovering;
        bluetooth_adapter_info->adapter_states.pairable_timeout = adapter_info.pairable_timeout;
        bluetooth_adapter_info->adapter_states.discoverable_timeout = adapter_info.discoverable_timeout;
        EPGE_DBG(("ENGAPIBluetoothStartBluetoothAdapter: address [%s] friendly_name [%s]", bluetooth_adapter_info->address, bluetooth_adapter_info->friendly_name));
    }
    EPGE_EXIT_DBG(("ENGAPIBluetoothGetBluetoothAdapterInfo"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothSetBluetoothAdapterInfo()
 * Inputs:        bluetooth_adapter_id, adapter_property, adapter_property_val
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   SetBluetoothAdapterInfo
 ******************************************************************************/
STATUS ENGAPIBluetoothSetBluetoothAdapterInfo(
    _in_ USHORT bluetooth_adapter_id, _in_ ADAPTER_PROPERTY adapter_property, _in_ ADAPTER_PROPERTY_VAL *adapter_property_val)
{
    STATUS  status = OK;
    BTM_ADAPTOR_PROPERTY property;
    BTM_PROPERTY_VAL val;

    EPGE_ENTRY_DBG(("ENGAPIBluetoothSetBluetoothAdapterInfo"));

    switch (adapter_property)
    {
    case ADAPTER_PROPERTY_FRIENDLY_NAME:
        property = BTM_ADAPTOR_PROPERTY_FRIENDLY_NAME;
        break;
    case ADAPTER_PROPERTY_POWERED:
        property = BTM_ADAPTOR_PROPERTY_POWERED;
        break;
    case ADAPTER_PROPERTY_DISCOVERABLE:
        property = BTM_ADAPTOR_PROPERTY_DISCOVERABLE;
        break;
    case ADAPTER_PROPERTY_PAIRABLE:
        property = BTM_ADAPTOR_PROPERTY_PAIRABLE;
        break;
    case ADAPTER_PROPERTY_PAIRABLE_TIMEOUT:
        property = BTM_ADAPTOR_PROPERTY_PAIRABLE_TIMEOUT;
        break;
    case ADAPTER_PROPERTY_DISCOVERABLE_TIMEOUT:
        property = BTM_ADAPTOR_PROPERTY_DISCOVERABLE_TIMEOUT;
        break;
    default:
        status = NOT_OK;
        break;
    }

    if (status == OK)
    {
        memcpy(&val, adapter_property_val, sizeof(adapter_property_val));
        status = BTM_SetAdapterProperty(bluetooth_adapter_id, property, val);
    }
    EPGE_DBG(("ENGAPIBluetoothSetBluetoothAdapterInfo: adapter_property [%u] adapter_property_val [%u] status [%d]", adapter_property, val.val_word, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothSetBluetoothAdapterInfo"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothSetDiscoveryFilter()
 * Inputs:        bluetooth_adapter_id, discovery_dev_type
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   ENGAPIBluetoothSetDiscoveryFilter
 ******************************************************************************/
STATUS ENGAPIBluetoothSetDiscoveryFilter(_in_ USHORT bluetooth_adapter_id, _in_ USHORT discovery_dev_type)
{
    STATUS  status = OK;
    UBYTE index = 0, uuidlen = 0;
    BTM_SCAN_FILTER filter;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothSetDiscoveryFilter"));

    memset(&filter,0,sizeof(BTM_SCAN_FILTER));
    f_discoveryFillterMask = discovery_dev_type;
    if( discovery_dev_type != BT_DEVICE_FILTER_BITMASK_NONE && discovery_dev_type != BT_DEVICE_FILTER_BITMASK_ALL)
    {
        if(discovery_dev_type & BT_DEVICE_FILTER_BITMASK_RCU)
        {
            for(index = 0; (index < (sizeof(rcu_filter_uuids)/sizeof(char*)) && uuidlen < BTM_MAX_SERVICE_FILTERS); ++index)
            {
                strcpy((char*)filter.uuids[uuidlen], (const char*)rcu_filter_uuids[index]);
                ++uuidlen;
            }
            strcpy((char*)filter.transport,(const char*)rcu_filter_transport);
            filter.filter_by = BTM_SCAN_FILTER_BY_SERVICE_UUID | BTM_SCAN_FILTER_BY_TRANSPORT;
        }
        if(discovery_dev_type & BT_DEVICE_FILTER_BITMASK_HEADSET_UUID)
        {
            for(index = 0; (index < (sizeof(headeset_filter_uuids)/sizeof(char*)) && uuidlen < BTM_MAX_SERVICE_FILTERS); ++index)
            {
                strcpy((char*)filter.uuids[uuidlen], (const char*)headeset_filter_uuids[index]);
                ++uuidlen;
            }
            filter.filter_by = BTM_SCAN_FILTER_BY_SERVICE_UUID;
        }
    }

    /* For RCU, we will start the discovery after removed_all notification came.*/
    if(discovery_dev_type != BT_DEVICE_FILTER_BITMASK_RCU)
    {
        status = BTM_SetDiscoveryFilter(bluetooth_adapter_id, &filter);
    }
    EPGE_DBG(("ENGAPIBluetoothSetDiscoveryFilter: bluetooth_adapter_id [%u] discovery_dev_type [%d] status[%d]", bluetooth_adapter_id, discovery_dev_type, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothSetDiscoveryFilter"));
    return status;
}
/******************************************************************************
 * Function:      ENGAPIBluetoothStartScan()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Start scan.
 ******************************************************************************/
STATUS ENGAPIBluetoothStartScan(_in_ USHORT bluetooth_adapter_id)
{
    STATUS  status = ERROR;
    uint32_t bt_discovery_timeout;
    BLUETOOTH_CONFIG  config_data = {0};
    EPGE_ENTRY_DBG(("ENGAPIBluetoothStartScan"));
    if( f_discoveryFillterMask == BT_DEVICE_FILTER_BITMASK_RCU)
    {
        if((OK == CLIENT_GetBluetoothConfig(&config_data)) &&
                (config_data.bluez_scan_start_delay))
        {
            usleep(config_data.bluez_scan_start_delay * MILISEC_TO_MICROSEC);
        }
        status = BTM_RemoveAll(BTMD_DEV_TYPE_RCU);
        SET_STATE(BT_PROCESS_STATE_REMOVE_IN_PROGRESS);
    }
    else
    {
        status = BTM_InitiateRemoteDeviceDiscovery(bluetooth_adapter_id);
        bt_discovery_timeout = CLIENT_GetBTDiscoveryTimeout();
        EPGE_DBG(("ENGAPIBluetoothStartScan:  bt_discovery_timeout = %d ",bt_discovery_timeout));
        StartBluetoothActionTimer(BT_PROCESS_STATE_SCAN_IN_PROGRESS, (ULONG)bt_discovery_timeout, NULL);
        SET_STATE(BT_PROCESS_STATE_SCAN_IN_PROGRESS);
    }
    EPGE_DBG(("ENGAPIBluetoothStartScan: BTM_InitiateRemoteDeviceDiscovery f_discoveryFillterMask = %d bluetooth_adapter_id [%u] status [%d]", f_discoveryFillterMask, bluetooth_adapter_id, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothStartScan"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothStopScan()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Stop Scan.
 ******************************************************************************/
STATUS ENGAPIBluetoothStopScan(_in_ USHORT bluetooth_adapter_id)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothStopScan"));
    BTM_RemoveAll(BTMD_DEV_TYPE_UNKNOWN);
    status = BTM_StopRemoteDeviceDiscovery(bluetooth_adapter_id);
    StopBluetoothActionTimer();
    EPGE_DBG(("ENGAPIBluetoothStopScan: BTM_StopRemoteDeviceDiscovery bluetooth_adapter_id [%u] status [%d]", bluetooth_adapter_id, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothStopScan"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothCancelScan()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Cancel Scan
 ******************************************************************************/
STATUS ENGAPIBluetoothCancelScan(_in_ USHORT bluetooth_adapter_id)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothCancelScan"));

    status = BTM_CancelRemoteDeviceDiscovery(bluetooth_adapter_id);
    StopBluetoothActionTimer();

    EPGE_DBG(("ENGAPIBluetoothCancelScan: BTM_CancelRemoteDeviceDiscovery bluetooth_adapter_id [%u] status [%d]", bluetooth_adapter_id, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothCancelScan"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothGetNumOfScannedDevices()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        num_devices
 * Returns:       STATUS
 * Description:   Get Number Of Scanned Devices
 ******************************************************************************/
STATUS ENGAPIBluetoothGetNumOfScannedDevices(_in_ USHORT bluetooth_adapter_id, _out_ USHORT * const num_devices)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothGetNumOfScannedDevices"));

    status = BTM_GetNumberOfDiscoveredDevices(bluetooth_adapter_id, num_devices);

    EPGE_DBG(("ENGAPIBluetoothGetNumOfScannedDevices: BTM_GetNumberOfDiscoveredDevices bluetooth_adapter_id [%u] num_devices [%u] status [%d]", bluetooth_adapter_id, *num_devices, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothGetNumOfScannedDevices"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothGetScannedDeviceInfo()
 * Inputs:        bluetooth_adapter_id, indx
 * Ouputs:        scanned_dev
 * Returns:       STATUS
 * Description:   Get Scanned Device Info
 ******************************************************************************/
STATUS ENGAPIBluetoothGetScannedDeviceInfo(_in_ USHORT bluetooth_adapter_id, _in_ USHORT indx, _out_ BLUETOOTH_SCANNED_DEVICE *scanned_dev)
{
    STATUS  status = ERROR;
    BTM_SCAN_RESULT scan_result;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothGetScannedDeviceInfo"));

    status = BTM_GetDiscoveredDeviceInfo(bluetooth_adapter_id, indx, &scan_result);
    if(status == OK)
    {
        scanned_dev->broadcaster = scan_result.broadcaster;
        scanned_dev->legacy_pairing_supported = scan_result.legacy_pairing;
        scanned_dev->paired = scan_result.paired;
        scanned_dev->connected = scan_result.connected;
        scanned_dev->num_services = scan_result.num_services;
        scanned_dev->device_class = scan_result.dev_class;
        scanned_dev->rssi = scan_result.rssi;
        scanned_dev->battery_percentage=scan_result.battery_percentage;
        memcpy(scanned_dev->address, scan_result.address, BTM_DEVICE_ADDRESS_LENGTH);
        memcpy(scanned_dev->friendly_name, scan_result.friendly_name, BTM_DEVICE_NAME_LENGTH);
        memcpy(scanned_dev->icon, scan_result.icon, BTM_DEVICE_ICON_NAME_LENGTH);
        memcpy(scanned_dev->name, scan_result.name, BTM_DEVICE_NAME_LENGTH);
        memcpy(scanned_dev->services, scan_result.services, BTM_MAX_SERVICES_PER_DEVICES);
        memcpy(scanned_dev->appearance,scan_result.appearance,BTM_DEVICE_APPEARANCE_NAME_LENGTH);
        EPGE_DBG(("ENGAPIBluetoothGetScannedDeviceInfo: address [%s] friendly_name [%s] num_services [%d] connected[%d] paired [%d] battery_percent_val[%d]", scanned_dev->address, scanned_dev->friendly_name, scanned_dev->num_services, scanned_dev->connected, scanned_dev->paired,scanned_dev->battery_percentage));
    }
    EPGE_EXIT_DBG(("ENGAPIBluetoothGetScannedDeviceInfo"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothStopBluetoothAdapter()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Stop Bluetooth Adapter
 ******************************************************************************/
STATUS ENGAPIBluetoothStopBluetoothAdapter(_in_ USHORT bluetooth_adapter_id)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothStopBluetoothAdapter"));
    status = BTM_StopAdapter(bluetooth_adapter_id);
    EPGE_DBG(("ENGAPIBluetoothStopBluetoothAdapter: BTM_StopAdapter bluetooth_adapter_id [%u] status [%d]", bluetooth_adapter_id, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothStopBluetoothAdapter"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothGetPairedDevices()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        remote_dev, num_devices
 * Returns:       STATUS
 * Description:   Get Paired Devices
 ******************************************************************************/
STATUS ENGAPIBluetoothGetPairedDevices(_in_ USHORT bluetooth_adapter_id, _out_ BLUETOOTH_REMOTE_DEVICE *remote_dev, _out_ USHORT * const num_devices)
{
    STATUS  status = ERROR;
    BTM_REMOTE_DEVICE btm_remote_dev[BLUETOOTH_ADAPTER_MAX_NUM_PAIRED_DEVICES];
    USHORT device_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIBluetoothGetPairedDevices"));

    status = BTM_GetPairedDevices(bluetooth_adapter_id, btm_remote_dev, num_devices);
    EPGE_DBG(("ENGAPIBluetoothGetPairedDevices: bluetooth_adapter_id [%u] num_devices [%d]", bluetooth_adapter_id, *num_devices));
    if(status != ERROR)
    {
        for(device_index = 0; device_index < *num_devices; device_index++)
        {
            memcpy(remote_dev[device_index].address, btm_remote_dev[device_index].address, BTM_DEVICE_ADDRESS_LENGTH);
        }
    }
    EPGE_EXIT_DBG(("ENGAPIBluetoothGetPairedDevices"));

    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothConnectRemoteDevice()
 * Inputs:        bluetooth_adapter_id, remote_dev
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   ConnectRemoteDevice
 ******************************************************************************/
STATUS ENGAPIBluetoothConnectRemoteDevice(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    STATUS  status = ERROR;
    UBYTE connect_required = TRUE;
    int32_t str_cmp_result = 0;
    BTM_REMOTE_DEVICE_INFO btm_remote_dev_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIBluetoothConnectRemoteDevice"));

    if (remote_dev != NULL)
    {
        status = BTM_GetRemoteDeviceInfo(bluetooth_adapter_id, (char*)remote_dev->address, &btm_remote_dev_info);
        if(status == OK)
        {
            strcmp_s((const char*)btm_remote_dev_info.icon,BTM_DEVICE_ICON_NAME_LENGTH,BTM_HEADSET_ICON,&str_cmp_result);
            EPGE_DBG(("ENGAPIBluetoothConnectRemoteDevice: btm_remote_dev_info.icon [%s] str_cmp_result [%d]", btm_remote_dev_info.icon, str_cmp_result));
            if(str_cmp_result == 0)
            {
                if(btm_remote_dev_info.connected)
                {
                    connect_required = FALSE;
                    NotifyBluetoothDeviceConnectStatus((UBYTE*)remote_dev->address,(ULONG)BTM_DEVICE_CONNECTED);
                }
                else
                {
                    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
                    status = GetAlreadyConnectedHeadsetAddress(bluetooth_adapter_id, (char*)address);
                    if(status == OK)
                    {
                        f_bt_action_data.action = BT_PROCESS_ACTION_CONNECT;
                        strcpy((char*)f_bt_action_data.address,(const char*)remote_dev->address);
                        strcpy((char*)f_action_performed_address, (const char*)address);
                        ResetActiveHeadsetDevice((const char*)address);
                        status = BTM_DisConnectRemoteDevice(bluetooth_adapter_id, (char *)address);

                        StartBluetoothActionTimer(BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS, DISCONNECT_TIMEOUT, (UBYTE*)address);
                        SET_STATE(BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS);
                        connect_required = FALSE;
                    }
                }
            }
            if( connect_required == TRUE )
            {
                SetActiveHeadsetDevice((const char*)remote_dev->address);
                status = BTM_ConnectRemoteDevice(bluetooth_adapter_id, (char *)remote_dev->address);
                StartBluetoothActionTimer(BT_PROCESS_STATE_CONNECT_IN_PROGRESS, CONNECT_TIMEOUT, (UBYTE*)remote_dev->address);
                SET_STATE(BT_PROCESS_STATE_CONNECT_IN_PROGRESS);
            }
        }
        else
        {
            NotifyBluetoothDeviceConnectStatus((UBYTE*)remote_dev->address,(ULONG)BTM_DEVICE_CONNECT_NOT_PROCESSED);
        }
    }
    EPGE_DBG(("ENGAPIBluetoothConnectRemoteDevice: bluetooth_adapter_id [%u] remote_dev->address [%s] status [%d]", bluetooth_adapter_id, remote_dev->address, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothConnectRemoteDevice"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothDisConnectRemoteDevice()
 * Inputs:        bluetooth_adapter_id, remote_dev
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Disconnect RemoteDevice
 ******************************************************************************/
STATUS ENGAPIBluetoothDisConnectRemoteDevice(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBluetoothDisConnectRemoteDevice"));

    if (remote_dev != NULL)
    {
        ResetActiveHeadsetDevice((const char*)remote_dev->address);
        status = BTM_DisConnectRemoteDevice(bluetooth_adapter_id, (char *)remote_dev->address);
        StartBluetoothActionTimer(BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS, DISCONNECT_TIMEOUT, (UBYTE*)remote_dev->address);
        SET_STATE(BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS);
        EPGE_DBG(("ENGAPIBluetoothDisConnectRemoteDevice: bluetooth_adapter_id [%u] remote_dev->address [%s] status [%d]", bluetooth_adapter_id, remote_dev->address, status));
    }
    EPGE_EXIT_DBG(("ENGAPIBluetoothDisConnectRemoteDevice"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothHandleSTBOperatingMode()
 * Inputs:        operating mode
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Handling of bluetooth module while setting operating mode (NORMAL/STANDBY)
 ******************************************************************************/
STATUS ENGAPIBluetoothHandleSTBOperatingMode(USHORT operating_mode)
{
    STATUS  status = ERROR;
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];

    EPGE_ENTRY_DBG(("ENGAPIBluetoothHandleSTBOperatingMode"));

    if(operating_mode == STANDBY_MODE || operating_mode == SHUTDOWN_MODE)
    {
        status = GetAlreadyConnectedHeadsetAddress(ADAPTER_ID, (char*)address);
        if(status == OK)
        {
            ResetActiveHeadsetDevice((const char*)address);
            status = BTM_DisConnectRemoteDevice(ADAPTER_ID, (char *)address);
            StartBluetoothActionTimer(BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS, DISCONNECT_TIMEOUT, (UBYTE*)address);
            SET_STATE(BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS);
            EPGE_DBG(("ENGAPIBluetoothHandleSTBOperatingMode: bluetooth_adapter_id [%u] operating_mode = %d remote_dev->address [%s] status [%d]", ADAPTER_ID, operating_mode, address, status));
        }
    }
    EPGE_EXIT_DBG(("ENGAPIBluetoothHandleSTBOperatingMode"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothPairRemoteDevice()
 * Inputs:        bluetooth_adapter_id, remote_dev
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   PairRemoteDevice
 ******************************************************************************/
STATUS ENGAPIBluetoothPairRemoteDevice(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    STATUS  status = ERROR;
    int32_t str_cmp_result = 0;
    UBYTE pair_required = TRUE;
    BTM_REMOTE_DEVICE_INFO btm_remote_dev_info = {0};
    EPGE_ENTRY_DBG(("ENGAPIBluetoothPairRemoteDevice"));

    if (remote_dev != NULL)
    {
        status = BTM_GetRemoteDeviceInfo(bluetooth_adapter_id, (char*)remote_dev->address, &btm_remote_dev_info);
        if(status == OK)
        {
            strcmp_s((const char*)btm_remote_dev_info.icon,BTM_DEVICE_ICON_NAME_LENGTH,BTM_HEADSET_ICON,&str_cmp_result);
            EPGE_DBG(("ENGAPIBluetoothPairRemoteDevice: btm_remote_dev_info.icon [%s] str_cmp_result [%d]", btm_remote_dev_info.icon, str_cmp_result));
            if(str_cmp_result == 0)
            {
                UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
                status = GetAlreadyConnectedHeadsetAddress(bluetooth_adapter_id, (char*)address);
                if(status == OK)
                {
                    f_bt_action_data.action = BT_PROCESS_ACTION_PAIR;
                    strcpy((char*)f_bt_action_data.address,(const char*)remote_dev->address);
                    strcpy((char*)f_action_performed_address, (const char*)address);
                    ResetActiveHeadsetDevice((const char*)address);
                    status = BTM_DisConnectRemoteDevice(bluetooth_adapter_id, (char *)address);
                    StartBluetoothActionTimer(BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS, DISCONNECT_TIMEOUT, (UBYTE*)address);
                    SET_STATE(BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS);
                    pair_required = FALSE;
                }
            }
            if( pair_required == TRUE )
            {
                status = BTM_PairRemoteDevice(bluetooth_adapter_id, (char *)remote_dev->address);
                StartBluetoothActionTimer(BT_PROCESS_STATE_PAIR_IN_PROGRESS, PAIRING_TIMEOUT, (UBYTE*)remote_dev->address);
                SET_STATE(BT_PROCESS_STATE_PAIR_IN_PROGRESS);
            }
        }
        else
        {
            NotifyBluetoothPairingStatus((BTM_ADAPTER_ID)bluetooth_adapter_id, 0, (ULONG)BTM_PAIRING_DEVICE_NOT_FOUND);
        }
    }
    EPGE_DBG(("ENGAPIBluetoothPairRemoteDevice: bluetooth_adapter_id [%u] remote_dev->address [%s] status [%d]", bluetooth_adapter_id, remote_dev->address, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothPairRemoteDevice"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothCancelPairing()
 * Inputs:        bluetooth_adapter_id, remote_dev
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Cancel pairing.
 ******************************************************************************/
STATUS ENGAPIBluetoothCancelPairing(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothCancelPairing"));
    StopBluetoothActionTimer( );
    status = BTM_CancelPairing(bluetooth_adapter_id, (char *)remote_dev->address);
    EPGE_DBG(("ENGAPIBluetoothCancelPairing: bluetooth_adapter_id [%u] remote_dev->address [%s] status [%d]", bluetooth_adapter_id, remote_dev->address, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothCancelPairing"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothRemoveRemoteDevice()
 * Inputs:        bluetooth_adapter_id, remote_dev
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   RemoveRemoteDevice
 ******************************************************************************/
STATUS ENGAPIBluetoothRemoveRemoteDevice(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBluetoothRemoveRemoteDevice"));
    ResetActiveHeadsetDevice((const char*)remote_dev->address);

    status = BTM_RemoveDevice(bluetooth_adapter_id, (char*)remote_dev->address);

    EPGE_DBG(("ENGAPIBluetoothRemoveRemoteDevice: bluetooth_adapter_id [%u] remote_dev->address [%s] status [%d]", bluetooth_adapter_id, remote_dev->address, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothRemoveRemoteDevice"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothSetPin()
 * Inputs:        bluetooth_adapter_id, remote_dev, pin
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Set pin
 ******************************************************************************/
STATUS ENGAPIBluetoothSetPin(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev, _in_ UBYTE *pin)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothSetPin"));

    status = BTM_SetPin(bluetooth_adapter_id, remote_dev->address, pin);

    EPGE_DBG(("ENGAPIBluetoothSetPin: bluetooth_adapter_id [%u] remote_dev->address [%s] pin [%s] status [%d]", bluetooth_adapter_id, remote_dev->address, pin, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothSetPin"));

    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothGetRemoteDeviceInfo()
 * Inputs:        bluetooth_adapter_id, remote_dev
 * Ouputs:        remote_dev_info
 * Returns:       STATUS
 * Description:   GetRemoteDeviceInfo
 ******************************************************************************/
STATUS ENGAPIBluetoothGetRemoteDeviceInfo(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev, _out_ BLUETOOTH_REMOTE_DEVICE_INFO *remote_dev_info)
{
    STATUS  status = ERROR;
    BTM_REMOTE_DEVICE_INFO btm_remote_dev_info;

    EPGE_ENTRY_DBG(("ENGAPIBluetoothGetRemoteDeviceInfo"));

    status = BTM_GetRemoteDeviceInfo(bluetooth_adapter_id, (char*)remote_dev->address, &btm_remote_dev_info);
    if(status == OK)
    {
        remote_dev_info->device_class = btm_remote_dev_info.dev_class;
        remote_dev_info->vendor_id = btm_remote_dev_info.vendor;
        remote_dev_info->vendor_source = btm_remote_dev_info.vendor_source;
        remote_dev_info->product_id = btm_remote_dev_info.product;
        remote_dev_info->version = btm_remote_dev_info.version;
        remote_dev_info->paired = btm_remote_dev_info.paired;
        remote_dev_info->connected = btm_remote_dev_info.connected;
        remote_dev_info->legacy_pairing_supported = btm_remote_dev_info.legacy_pairing;
        remote_dev_info->trusted = btm_remote_dev_info.trusted;
        remote_dev_info->blocked = btm_remote_dev_info.blocked;
        memcpy(remote_dev_info->address, btm_remote_dev_info.address, BTM_DEVICE_ADDRESS_LENGTH);
        memcpy(remote_dev_info->friendly_name, btm_remote_dev_info.friendly_name, BTM_DEVICE_NAME_LENGTH);
        memcpy(remote_dev_info->icon, btm_remote_dev_info.icon, BTM_DEVICE_ICON_NAME_LENGTH);
        memcpy(remote_dev_info->name, btm_remote_dev_info.name, BTM_DEVICE_NAME_LENGTH);
        memcpy(remote_dev_info->appearance,btm_remote_dev_info.appearance,BTM_DEVICE_APPEARANCE_NAME_LENGTH);
        EPGE_DBG(("ENGAPIBluetoothGetRemoteDeviceInfo: bluetooth_adapter_id [%u] remote_dev->address [%s] name [%s] friendly_name [%s]", bluetooth_adapter_id, remote_dev->address, remote_dev_info->name, remote_dev_info->friendly_name));
    }

    EPGE_EXIT_DBG(("ENGAPIBluetoothGetRemoteDeviceInfo"));

    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothSendPairingResponse()
 * Inputs:        remote_device_req_handle, pairing_resp
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   SendPairingResponse
 ******************************************************************************/
STATUS ENGAPIBluetoothSendPairingResponse(_in_ REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle, _in_ PAIRING_RESPONSE pairing_resp)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothSendPairingResponse"));
    status = BTM_SendResponse(remote_device_req_handle, pairing_resp);

    EPGE_DBG(("ENGAPIBluetoothSendPairingResponse: remote_device_req_handle [0x%X] pairing_resp [%d] status [%d]", remote_device_req_handle, pairing_resp, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothSendPairingResponse"));
    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothSendPairingPincode()
 * Inputs:        remote_device_req_handle, pincode
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   SendPairingPincode
 ******************************************************************************/
STATUS ENGAPIBluetoothSendPairingPincode(_in_ REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle, _in_ UBYTE *pincode)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIBluetoothSendPairingPinCode"));

    status = BTM_SendPincode(remote_device_req_handle, pincode);

    EPGE_DBG(("ENGAPIBluetoothSendPairingPinCode: remote_device_req_handle [0x%X] pincode [%s] status [%d]", remote_device_req_handle, pincode, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothSendPairingPinCode"));

    return status;
}

/******************************************************************************
 * Function:      ENGAPIBluetoothSendPairingPasskey()
 * Inputs:        remote_device_req_handle, passkey
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   SendPairingPasskey
 ******************************************************************************/
STATUS ENGAPIBluetoothSendPairingPasskey(_in_ REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle, _in_ ULONG passkey)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBluetoothSendPairingPassKey"));

    status = BTM_SendPasskey(remote_device_req_handle, passkey);

    EPGE_DBG(("ENGAPIBluetoothSendPairingPassKey: remote_device_req_handle [0x%X] passkey [%u] status [%d]", remote_device_req_handle, passkey, status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothSendPairingPassKey"));

    return status;
}

STATUS ENGAPIBluetoothGetCurrentRCUSWVersion(_in_ UBYTE *remote_address,_out_ UBYTE *rcu_sw_version)
{
    STATUS  status = ERROR;
    int     vendor_id = 0;
    int     major_version = 0;
    int     minor_version = 0;

    EPGE_ENTRY_DBG(("ENGAPIBluetoothGetCurrentRCUSWVersion"));
    if (remote_address != NULL && f_rcu_ota_update_is_supported &&
        (f_rcu_info.device_connect == BTM_DEVICE_CONNECTED))
    {
        status = BTM_GetRemoteSWVersion(remote_address, rcu_sw_version);
        EPGE_DBG(("ENGAPIBluetoothGetCurrentRCUSWVersion: rcu_sw_version[%s]",
            rcu_sw_version));

        if (CLIENT_IsRcuSwVersionVendorIdIgnored())
        {
            if (NUM_SW_VERSION_FIELDS == sscanf((const char *)rcu_sw_version,
                    (const char *)BT_UAPI_VER_STR_FORMAT,
                    &vendor_id, &major_version, &minor_version))
            {
                EPGE_DBG(("vendor_id[%d] major_version[%d] minor_version[%d]",
                        vendor_id, major_version, minor_version));

                /* Frame sw version with major and minor version */
                sprintf((char *)rcu_sw_version,
                        (size_t)RCU_SW_VER_DISPLAY_FORMAT,
                        major_version,
                        minor_version);
                EPGE_DBG(("ENGAPIBluetoothGetCurrentRCUSWVersion: rcu_sw_version[%s]",
                        rcu_sw_version));
            }
            else
            {
                EPGE_DBG(("sw_version format not matched, rcu_sw_version=%s",rcu_sw_version));
            }
        }
    }
    EPGE_EXIT_DBG(("ENGAPIBluetoothGetScannedDeviceInfo"));
    return status;
}

STATUS BLUETOOTH_GetRCUBatterylevelInfo(_out_ UBYTE *battery_percentage)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBluetoothGetRCUBatterylevelInfo"));
    if (battery_percentage != NULL &&
        (f_rcu_info.device_connect == BTM_DEVICE_CONNECTED) &&
        (f_rcu_info.battery_percenatge != RCU_INVALID_BATTERY_PERCENTAGE))
    {
        *battery_percentage = f_rcu_info.battery_percenatge;
        EPGE_DBG(("BLUETOOTH_GetRCUBatterylevelInfo *battery_percentage=%d",*battery_percentage));
        status = OK;
    }

    EPGE_EXIT_DBG(("ENGAPIBluetoothGetRCUBatterylevelInfo  status =%d ",status));
    return status;

}
/******************** Static Functions ******************************************************/
/* App notifier - bluetooth status*/
/* TO DO: Event posting during interactive to be handled */

/******************************************************************************
 * Function:      NotifyBluetoothPairingStatus()
 * Inputs:        adapter_id, request_handle, pairing_status
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyBluetoothPairingStatus
 ******************************************************************************/
static void NotifyBluetoothPairingStatus(_in_ USHORT adapter_id, _in_ ULONG request_handle, _in_ ULONG pairing_status)
{
    ULONG pairing_st = 0;

    EPGE_ENTRY_DBG(("NotifyBluetoothPairingStatus"));

    EPGE_DBG(("NotifyBluetoothPairingStatus: adapter_id [0x%X] request_handle [%u] pairing_status [%d]", adapter_id, request_handle, pairing_status));

    if(pairing_status == BTM_PAIRING_STATUS_SUCCEED)
    {
        pairing_st = PAIRING_RESPONSE_OK;
    }
    else if (pairing_status == BTM_PAIRING_STATUS_FAILED)
    {
        pairing_st = PAIRING_RESPONSE_NOT_OK;
    }
    else if (pairing_status == BTM_PAIRING_TIMEOUT)
    {
        EPGE_DBG(("[%s]... PAIRING STATUS TIMED OUT notification sent\n", __FUNCTION__));
        pairing_st = PAIRING_RESPONSE_TIMED_OUT;
    }
    else if(pairing_status == BTM_PAIRING_DEVICE_NOT_FOUND)
    {
        EPGE_DBG(("[%s]... PAIRING_DEVICE_NOT_FOUND notification sent\n", __FUNCTION__));
        pairing_st = PAIRING_RESPONSE_REQUEST_NOT_PROCESSED;
    }
    else
    {
        EPGE_DBG(("[%s]... INVALID PAIRING STATUS\n", __FUNCTION__));
        return;
    }

    if (NULL != f_notifyBluetoothPairnigStatusHandler)
    {
        f_notifyBluetoothPairnigStatusHandler(adapter_id, request_handle, pairing_st);
    }
    if (NULL != f_notifyTMSBluetoothPairingStatusHandler)
    {
        f_notifyTMSBluetoothPairingStatusHandler(adapter_id, request_handle, pairing_st);
}

    EPGE_EXIT_DBG(("NotifyBluetoothPairingStatus"));

}

/******************************************************************************
 * Function:      NotifyBluetoothPairingConfirmationRequest()
 * Inputs:        adapter_id, request_handle, remote_address, pairing_request, pairing_request_info
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyBluetoothPairingConfirmationRequest
 ******************************************************************************/
static void NotifyBluetoothPairingConfirmationRequest(_in_ USHORT adapter_id, _in_ ULONG request_handle, _in_ UBYTE *remote_address, _in_ ULONG pairing_request, _in_ BTM_PAIRING_REQUEST_INFO pairing_request_info)
{

    EPGE_ENTRY_DBG(("NotifyBluetoothPairingConfirmationRequest"));

    if (NULL != f_notifyBluetoothPairnigConfirmationRequestHandler)
    {
        f_notifyBluetoothPairnigConfirmationRequestHandler(adapter_id, request_handle, remote_address, pairing_request, pairing_request_info.passkey.pass_key, (UBYTE *)pairing_request_info.pincode.pincode);
    }

    EPGE_EXIT_DBG(("NotifyBluetoothPairingConfirmationRequest"));
}

/******************************************************************************
 * Function:      NotifyBluetoothDiscoveryUpdateStatus()
 * Inputs:        updateData
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyBluetoothDiscoveryUpdateStatus
 ******************************************************************************/
static void NotifyBluetoothDiscoveryUpdateStatus(_in_ BTM_PL_DISCOVERY_UPDATE_STATUS *updateData)
{

    EPGE_ENTRY_DBG(("NotifyBluetoothDiscoveryUpdateStatus"));

    EPGE_DBG(("NotifyBluetoothDiscoveryUpdateStatus: {%x} {%x}", f_notifyBluetoothDeviceDiscoveryUpdateHandler, f_notifyTMSBluetoothDeviceDiscoveryUpdateHandler));

    if (NULL != f_notifyBluetoothDeviceDiscoveryUpdateHandler)
    {
        f_notifyBluetoothDeviceDiscoveryUpdateHandler(updateData);
    }
    if (NULL != f_notifyTMSBluetoothDeviceDiscoveryUpdateHandler)
    {
        f_notifyTMSBluetoothDeviceDiscoveryUpdateHandler(updateData);
    }

    EPGE_EXIT_DBG(("NotifyBluetoothDiscoveryUpdateStatus"));
}

/******************************************************************************
 * Function:      NotifyBluetoothScanningStatus()
 * Inputs:        scanning_status, num_scanned_devices
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyBluetoothScanningStatus
 ******************************************************************************/
static void NotifyBluetoothScanningStatus(_in_ ULONG scan_id, _in_ ULONG scanning_status, _in_ ULONG num_scanned_devices)
{
    EPGE_ENTRY_DBG(("NotifyBluetoothScanningStatus"));

    EPGE_DBG(("NotifyBluetoothScanningStatus: scan_id = %x num_scanned_devices [%u] scanning_status [%d]", scan_id, num_scanned_devices, scanning_status));

    scanning_st = scanning_status;

    if (NULL != f_notifyTMSBluetoothScanningStatusHandler)
    {
        f_notifyTMSBluetoothScanningStatusHandler(scan_id, scanning_st, num_scanned_devices);
    }

    EPGE_EXIT_DBG(("NotifyBluetoothScanningStatus"));
}

/******************************************************************************
 * Function:      NotifyBluetoothDevicRemoveStatus()
 * Inputs:        remote_address, remove_status
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyBluetoothDevicRemoveStatus
 ******************************************************************************/

static void NotifyBluetoothDevicRemoveStatus(_in_ UBYTE *remote_address, _in_ ULONG remove_status)
{
    EPGE_ENTRY_DBG(("NotifyBluetoothDevicRemoveStatus"));
    EPGE_DBG(("NotifyBluetoothDevicRemoveStatus : remote_address = %s remove_status = %d", remote_address, remove_status));
    if (NULL != f_NotifyBluetoothDevicRemoveStatusHandler)
    {
        f_NotifyBluetoothDevicRemoveStatusHandler(remote_address, remove_status);
    }
    EPGE_EXIT_DBG(("NotifyBluetoothDevicRemoveStatus"));
}

/******************************************************************************
 * Function:      NotifyBluetoothDeviceConnectStatus()
 * Inputs:        remote_address, connected
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyBluetoothDeviceConnectStatus
 ******************************************************************************/
static void NotifyBluetoothDeviceConnectStatus(_in_ UBYTE *remote_address, _in_ ULONG  connected)
{
    ULONG connect_st = 0;
    EPGE_ENTRY_DBG(("NotifyBluetoothDeviceConnectStatus"));
    EPGE_DBG(("NotifyBluetoothDeviceConnectStatus : remote_address = %s connecting_status = %d", remote_address, connected));
    if(connected == BTM_DEVICE_CONNECTED)
    {
       connect_st = RESPONSE_OK;
    }
    else if(connected == BTM_DEVICE_CONNECT_TIMEOUT)
    {
        connect_st = RESPONSE_TIMED_OUT;
    }
    else if(connected == BTM_DEVICE_CONNECT_NOT_PROCESSED)
    {
        connect_st = RESPONSE_REQUEST_NOT_PROCESSED;
    }
    else if(connected == BTM_DEVICE_DISCONNECTED)
    {
        connect_st = RESPONSE_OK;
    }
    else if(connected == BTM_DEVICE_DISCONNECT_TIMEOUT)
    {
        connect_st = RESPONSE_TIMED_OUT;
    }
    else if(connected == BTM_DEVICE_DISCONNECT_NOT_PROCESSED)
    {
        connect_st = RESPONSE_REQUEST_NOT_PROCESSED;
    }
    else
    {
        EPGE_DBG(("[%s]... INVALID CONNECT STATUS\n", __FUNCTION__));
        return;
    }

    if(connected == BTM_DEVICE_CONNECTED || connected == BTM_DEVICE_CONNECT_TIMEOUT || connected == BTM_DEVICE_CONNECT_NOT_PROCESSED )
    {
        if (NULL != f_NotifyTMSBluetoothDeviceConnectStatusHandler)
        {
            f_NotifyTMSBluetoothDeviceConnectStatusHandler(remote_address,connect_st);
        }
    }
    else
    {
        if (NULL != f_NotifyTMSBluetoothDeviceDisconnectStatusHandler)
        {
            f_NotifyTMSBluetoothDeviceDisconnectStatusHandler(remote_address,connect_st);
        }
    }
    EPGE_EXIT_DBG(("NotifyBluetoothDeviceConnectStatus"));
}

/******************************************************************************
 * Function:      NotifyBluetoothDeviceAutoConnectRequest()
 * Inputs:        device_info
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyBluetoothDeviceAutoConnectRequest
 ******************************************************************************/
static void NotifyBluetoothDeviceAutoConnectRequest(_in_ BTM_REMOTE_DEVICE_INFO *device_info)
{
    EPGE_ENTRY_DBG(("NotifyBluetoothDeviceAutoConnectRequest"));
    EPGE_DBG(("NotifyBluetoothDeviceAutoConnectRequest : remote_address = %s", device_info->address));
    if (NULL != f_NotifyTMSBluetoothDeviceAutoConnectRequestHandler)
    {
        f_NotifyTMSBluetoothDeviceAutoConnectRequestHandler(device_info);
    }
    EPGE_EXIT_DBG(("NotifyBluetoothDeviceConnectStatus"));
}

/******************************************************************************
 * Function:      NotifyRCUOtaStatus()
 * Inputs:        download_percent,status,remote_address
 * Ouputs:        None
 * Returns:       None
 * Description:   NotifyRCUOtaStatus
 ******************************************************************************/
static void NotifyRCUOtaStatus(_in_ ULONG download_percent,_in_ BTM_RCU_OTA_STATUS status,_in_ UBYTE *remote_address)
{
    RCU_OTA_STATUS rcu_ota_status = 0;

    EPGE_DBG(("NotifyRCUOtaStatus : remote_address = %s upgrade_status = %d", remote_address,status));

    switch(status)
    {
        case BTM_RCU_OTA_STATUS_STARTED:
            rcu_ota_status = RCU_OTA_STATUS_STARTED;
            break;
        case BTM_RCU_OTA_STATUS_STOPPED:
            rcu_ota_status = RCU_OTA_STATUS_STOPPED;
            break;
        case BTM_RCU_OTA_STATUS_FAILED:
            rcu_ota_status = RCU_OTA_STATUS_FAILED;
            break;
        case BTM_RCU_OTA_STATUS_ABORTED:
            rcu_ota_status = RCU_OTA_STATUS_ABORTED;
            break;
        case BTM_RCU_OTA_STATUS_IN_PROGRESS:
            rcu_ota_status = RCU_OTA_STATUS_INPROGRESS;
            break;
        case BTM_RCU_OTA_STATUS_COMPLETED:
            rcu_ota_status = RCU_OTA_STATUS_COMPLETED;
            break;
        case BTM_RCU_OTA_STATUS_BATTERY_LOW:
            rcu_ota_status = RCU_OTA_STATUS_INTERRUPTED;
            break;
        case BTM_RCU_OTA_STATUS_NOT_CONNECTED:
            rcu_ota_status = RCU_OTA_STATUS_INTERRUPTED;
            break;
        default:
            rcu_ota_status = RCU_OTA_STATUS_FAILED;
            EPGE_ERROR_DBG(("[%d]... INVALID RCU_OTA STATUS",status));
            break;
    }

    f_rcu_info.ota_upgrade_status = rcu_ota_status;
    if (NULL != f_notifyTMSRCUOtaStatusHandler)
    {
        f_notifyTMSRCUOtaStatusHandler(remote_address,download_percent,rcu_ota_status);
    }
}

void BLUETOOTH_CheckRCUOtaRequired(_in_ UBYTE mode)
{
    STATUS status = NOT_OK;
    EPGE_DBG(("BLUETOOTH_CheckRCUOtaRequired: Input: mode  = %d connect[%d] rcu ota supported[%d] ", mode,f_rcu_info.device_connect,f_rcu_ota_update_is_supported));
    if(f_rcu_ota_update_is_supported)
    {
        if (mode == NORMAL_MODE)
        {
            if (f_rcu_info.device_connect == BTM_DEVICE_CONNECTED)
            {
#ifdef FEATURE_BLUEZ_GATT
                /*
                 *Make the RCU upgrade state as not initiated state and try to Acquire
                 *Gatt Resources. If the resource acquistion successful, 
                 *OTA shall get triggered
                 */
                EPGE_DBG(("RCU is in connected state,Try to acquire Gatt Resource"));
                f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_NOT_INITIATED;
                RequestForGattResource(BTMD_DEV_TYPE_RCU,BT_UUID_MAX_OFFSET);
#else
                EPGE_DBG((" Trigger the rcu ota update"));
                status = BTM_StartRcuOtaUpdate(f_rcu_info.address);
                if(status == OK)
                {
                    f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_INITIATED;
                }
#endif
            }
            else
            {
                /* when box boots up with standby mode, when we come out of standby rcu will not be in connected
                when EV_BT_CONNECT_STATUS comes we will trigger rcu update */
                if (f_rcu_info.address[0] != '\0')
                {
                    f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_NOT_INITIATED;
                    EPGE_DBG((" OTA Trigger state  = %d", f_rcu_info.ota_upgrade_status));
                }
            }
        }
        else
        {
            //In standby mode we are setting it as NONE to avoid triggering of rcu update.
            if (f_rcu_info.address[0] != '\0')
            {
                f_rcu_info.ota_upgrade_status = RCU_OTA_STATUS_NONE;
                EPGE_DBG(("In Standby mode trigger state is = %d", f_rcu_info.ota_upgrade_status));
            }
        }
    }
    EPGE_DBG(("BLUETOOTH_CheckRCUOtaRequired: Trigger status  = %d", f_rcu_info.ota_upgrade_status));
}

/******************************************************************************
 * Function:      ENGAPIRegisterTMSBluetoothPairingStatusHandler()
 * Inputs:        tmsbBluetoothPairingStatusHandler
 * Ouputs:        None
 * Returns:       None
 * Description:   Callback to notify BT pairing Status through TMS to Application
 ******************************************************************************/
void ENGAPIRegisterTMSBluetoothPairingStatusHandler(_in_ NotifyBluetoothPairingStatusCallBack tmsbBluetoothPairingStatusHandler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterTMSBluetoothPairingStatusHandler"));
    EPGE_DBG(("ENGAPIRegisterTMSBluetoothPairingStatusHandler:Input: Handler Address = 0x%x", tmsbBluetoothPairingStatusHandler));
    f_notifyTMSBluetoothPairingStatusHandler = tmsbBluetoothPairingStatusHandler;
    EPGE_EXIT_DBG(("ENGAPIRegisterTMSBluetoothPairingStatusHandler"));
}

/******************************************************************************
 * Function:      ENGAPIRegisterBluetoothDeviceDiscoveryUpdateHandler()
 * Inputs:        BluetoothDiscoveryUpdateHandler
 * Ouputs:        None
 * Returns:       None
 * Description:   Callback to notify BT device details
 ******************************************************************************/
void ENGAPIRegisterBluetoothDeviceDiscoveryUpdateHandler(
    _in_ NotifyBluetoothDiscoveryUpdateCallback BluetoothDiscoveryUpdateHandler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterBluetoothDeviceDiscoveryUpdateHandler"));
    EPGE_DBG(("ENGAPIRegisterBluetoothDeviceDiscoveryUpdateHandler:Input: Handler Address = 0x%x", BluetoothDiscoveryUpdateHandler));
    f_notifyBluetoothDeviceDiscoveryUpdateHandler = BluetoothDiscoveryUpdateHandler;
    EPGE_EXIT_DBG(("ENGAPIRegisterBluetoothDeviceDiscoveryUpdateHandler"));
}

/******************************************************************************
 * Function:      ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler()
 * Inputs:        tmsBluetoothDiscoveryUpdateHandler
 * Ouputs:        None
 * Returns:       None
 * Description:   Callback to notify BT device details through TMS to Application
 ******************************************************************************/
void ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler(
    _in_ NotifyBluetoothDiscoveryUpdateCallback tmsBluetoothDiscoveryUpdateHandler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler"));
    EPGE_DBG(("ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler:Input: Handler Address = 0x%x", tmsBluetoothDiscoveryUpdateHandler));
    f_notifyTMSBluetoothDeviceDiscoveryUpdateHandler = tmsBluetoothDiscoveryUpdateHandler;
    EPGE_EXIT_DBG(("ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler"));
}

/******************************************************************************
 * Function:      ENGAPIRegisterTMSBluetoothScanningStatusHandler()
 * Inputs:        tmsBluetoothScanningStatusHandler
 * Ouputs:        None
 * Returns:       None
 * Description:   Callback to notify BT scanning status through TMS to Application
 ******************************************************************************/
void ENGAPIRegisterTMSBluetoothScanningStatusHandler(
    _in_ NotifyBluetoothScanningStatusCallback tmsBluetoothScanningStatusHandler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterTMSBluetoothScanningStatusHandler"));
    EPGE_DBG(("ENGAPIRegisterTMSBluetoothScanningStatusHandler:Input: Handler Address = 0x%x", tmsBluetoothScanningStatusHandler));
    f_notifyTMSBluetoothScanningStatusHandler = tmsBluetoothScanningStatusHandler;
    EPGE_EXIT_DBG(("ENGAPIRegisterTMSBluetoothScanningStatusHandler"));
}

/******************************************************************************
 * Function:      ENGAPIBluetoothGetScanningStatus()
 * Inputs:        bluetooth_adapter_id
 * Ouputs:        scanning_status
 * Returns:       OK
 * Description:   gives the bluetooth scanning status
 ******************************************************************************/
STATUS ENGAPIBluetoothGetScanningStatus( _in_ USHORT bluetooth_adapter_id,  _out_ ULONG *scanning_status )
{
    STATUS  status = OK;
    EPGE_ENTRY_DBG(("ENGAPIBluetENGAPIBluetoothGetScanningStatusoothScanningStatus"));
    *scanning_status = scanning_st;
    EPGE_DBG(("ENGAPIBluetoothGetScanningStatus: = %d", *scanning_status));
    EPGE_EXIT_DBG(("ENGAPIBluetoothGetScanningStatus"));
    return status;
}

/******************************************************************************
*Function    :   ENGAPIBluetoothClearStorage
*
*Description :   This API shall clear all the data from STB ble storage path.
*                This API may be useful when Box does factory reset and erase the
*                exsisting pairing information from the Box.
*                API fails, If respective config data is not present or learing 
*                option is not enabled.
*
*Parameters  :   None.
*
*Returns     :   STATUS : Success / Failure
******************************************************************************/

STATUS ENGAPIBluetoothClearStorage()
{
    STATUS status = NOT_OK;
    BLUETOOTH_CONFIG  config_data = {0};
    EPGE_ENTRY_DBG(("ENGAPIBluetoothClearStorage"));
    if((OK == CLIENT_GetBluetoothConfig(&config_data)) &&
        (config_data.storage_deletion_enabled))
    {
        status = BTM_ClearStorageInfo(config_data.storage_path);
    }
    EPGE_DBG(("ENGAPIBluetoothClearStorage::returning status =%d",status));
    return status;
}
static STATUS GetAlreadyConnectedHeadsetAddress(USHORT bluetooth_adapter_id, char* device_address)
{
    STATUS  status = ERROR, ret_status = ERROR;
    BTM_REMOTE_DEVICE btm_remote_dev[BLUETOOTH_ADAPTER_MAX_NUM_CONNECTED_DEVICES];
    USHORT num_devices = BLUETOOTH_ADAPTER_MAX_NUM_CONNECTED_DEVICES;
    BTM_REMOTE_DEVICE_INFO btm_remote_dev_info;
    int32_t str_cmp_result = 0;
    USHORT device_index = 0;

    EPGE_ENTRY_DBG(("GetAlreadyConnectedHeadsetAddress"));

    status = BTM_GetConnectedDevices(bluetooth_adapter_id, btm_remote_dev, &num_devices);
    EPGE_DBG(("GetAlreadyConnectedHeadsetAddress: bluetooth_adapter_id [%u] num_devices [%d]", bluetooth_adapter_id, num_devices));
    if(status != ERROR)
    {
        for(device_index = 0; device_index < num_devices; device_index++)
        {
            status = BTM_GetRemoteDeviceInfo(bluetooth_adapter_id, (char*)btm_remote_dev[device_index].address, &btm_remote_dev_info);
            if(status != ERROR)
            {
                strcmp_s((const char*)btm_remote_dev_info.icon,BTM_DEVICE_ICON_NAME_LENGTH,BTM_HEADSET_ICON,&str_cmp_result);
                EPGE_DBG(("GetAlreadyConnectedHeadsetAddress: btm_remote_dev_info.icon [%s] str_cmp_result [%d]", btm_remote_dev_info.icon, str_cmp_result));
                if(str_cmp_result == 0)
                {
                    strcpy(device_address, (const char*)btm_remote_dev[device_index].address);
                    ret_status = OK;
                    break;
                }
            }
        }
    }
    EPGE_EXIT_DBG(("DisconnectAlreadyConnectedHeadset"));

    return ret_status;
}
