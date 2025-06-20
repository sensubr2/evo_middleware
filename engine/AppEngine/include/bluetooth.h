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
*  Task/Module Name    :  bluetooth header                                    *
*  File Name           :  bluetooth.h                                         *
*  Author              :  Ritesh                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains headers of bluetooth           *
                          operations                                          *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef BLUETOOTH_H_INCLUDED
#define BLUETOOTH_H_INCLUDED

#include "btmanager.h"

#define BLUETOOTH_DEVICE_NAME_MAX_LENGTH    (BTM_DEVICE_NAME_LENGTH)
        /*!< Maximum length of Bluetooth Adapter Name */
#define BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH    (BTM_DEVICE_ADDRESS_LENGTH)
        /*!< Maximum length of Bluetooth Adapter Address */
#define BLUETOOTH_DEVICE_ICON_MAX_LENGTH    (BTM_DEVICE_ICON_NAME_LENGTH)
        /*!< Maximum length of Bluetooth Adapter Icon */
#define BLUETOOTH_ADAPTER_MAX_NUM_SCANNED_DEVICES    (BTM_MAX_SCAN_DEVICES_PER_ADAPTER)
        /*!< Maximum Number of Bluetooth Scanned Devices */
#define BLUETOOTH_ADAPTER_MAX_NUM_PAIRED_DEVICES    (BTM_MAX_PAIRED_DEVICES_PER_ADAPTER)
        /*!< Maximum Number of Bluetooth Paired Devices */
#define BLUETOOTH_ADAPTER_MAX_NUM_CONNECTED_DEVICES    (BTM_MAX_CONNECTED_DEVICES_PER_ADAPTER)
        /*!< Maximum Number of Bluetooth Connected Devices */
#define BLUETOOTH_DEVICE_SERVICE_UUIDS_LENGTH    (BTM_DEVICE_SERVICE_UUIDS_LENGTH)
        /*!< Maximum length of Bluetooth Device's Service UUID */
#define BLUETOOTH_MAX_SERVICES_PER_DEVICES    (BTM_MAX_SERVICES_PER_DEVICES)
        /*!<  Maximum Number of services to be cached per remote device in the scan result. */
#define BLUETOOTH_MAX_PIN_LENGTH    (BTM_PINCODE_LENGTH)
        /*!<  Maximum Number of digits in pin */
#define BLUETOOTH_SCAN_ID    (0xFFFF)
        /*!<  Default Scan ID*/
#define BLUETOOTH_APPEARANCE_TYPE_LENGTH    (BTM_DEVICE_APPEARANCE_NAME_LENGTH)

typedef ULONG REMOTE_DEVICE_REQUEST_HANDLE;

typedef UBYTE BLUETOOTH_SERVICE_UUID[BLUETOOTH_DEVICE_SERVICE_UUIDS_LENGTH];
        /*!< Bluetooth Device's Service UUID e.g. 00001101-0000-1000-8000-00805F9B34FB */

typedef enum _RCU_OTA_STATUS
{
    RCU_OTA_STATUS_NONE,
    RCU_OTA_STATUS_NOT_INITIATED,
    RCU_OTA_STATUS_INITIATED,
    RCU_OTA_STATUS_STARTED,
    RCU_OTA_STATUS_INPROGRESS,
    RCU_OTA_STATUS_COMPLETED,
    RCU_OTA_STATUS_STOPPED,
    RCU_OTA_STATUS_FAILED,
    RCU_OTA_STATUS_INTERRUPTED,
    RCU_OTA_STATUS_ABORTED
}RCU_OTA_STATUS;

/* Bluetooth notification callback*/
typedef void (*NotifyBluetoothPairingStatusCallBack)(_in_ USHORT adapter_id, _in_ ULONG request_handle, _in_ ULONG pairing_status);

typedef void (*NotifyBluetoothPairingConfirmationRequestCallBack)(_in_ USHORT adapter_id, _in_ ULONG request_handle, _in_ UBYTE *remote_address, _in_ ULONG pairing_request, _in_ ULONG passkey, _in_ UBYTE *pincode);

typedef void (*NotifyBluetoothDiscoveryUpdateCallback)(_in_ BTM_PL_DISCOVERY_UPDATE_STATUS *updateData);

typedef void (*NotifyBluetoothScanningStatusCallback)(_in_ ULONG scan_id, _in_ ULONG scanning_status, _in_ ULONG num_scanned_devices);

typedef void (*NotifyBluetoothDevicRemoveStatusCallback)( _in_ UBYTE *remote_address, _in_ ULONG remove_status);

typedef void (*NotifyBluetoothDeviceConnectStatusCallack)(_in_ UBYTE *remote_address, _in_ ULONG connected);

typedef void (*NotifyBluetoothDeviceAutoConnectRequestcallback)(_in_ BTM_REMOTE_DEVICE_INFO *device_info);

typedef void (*NotifyRCUOtaStatusCallback)(_in_ UBYTE *device_address,_in_ ULONG download_percent,_in_ RCU_OTA_STATUS rcu_ota_status);


/* Bluetooth Filter */
typedef enum tag_bt_device_filter_bitmask
{
    BT_DEVICE_FILTER_BITMASK_NONE               = 0x0000,
    BT_DEVICE_FILTER_BITMASK_RCU                = 0x0001,
    BT_DEVICE_FILTER_BITMASK_HEADSET         	= 0x0002,
    BT_DEVICE_FILTER_BITMASK_HEADSET_UUID      = 0x0004,
    BT_DEVICE_FILTER_BITMASK_ALL                = 0x00FF
}BT_DEVICE_FILTER_BITMASK;

/* Bluetooth Remote Device */
typedef struct tag_bluetooth_remote_device
{
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
} BLUETOOTH_REMOTE_DEVICE;

/* Bluetooth Remote Device Info */
typedef struct tag_bluetooth_remote_device_info
{
    UBYTE blocked;
    UBYTE connected;
    UBYTE legacy_pairing_supported;
    UBYTE trusted;
    UBYTE paired;
    UINT device_class;
    USHORT product_id;
    USHORT vendor_id;
    USHORT vendor_source;
    USHORT version;
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
    UBYTE friendly_name[BLUETOOTH_DEVICE_NAME_MAX_LENGTH];
    UBYTE icon[BLUETOOTH_DEVICE_ICON_MAX_LENGTH];
    UBYTE name[BLUETOOTH_DEVICE_NAME_MAX_LENGTH];
    UBYTE appearance[BLUETOOTH_APPEARANCE_TYPE_LENGTH];
} BLUETOOTH_REMOTE_DEVICE_INFO;

/* Bluetooth Scanned Device */
typedef struct tag_bluetooth_scanned_device
{
    UBYTE broadcaster;
    UBYTE legacy_pairing_supported;
    UBYTE paired;
    UBYTE connected;
    UBYTE num_services;
    UINT device_class;
    USHORT rssi;
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
    UBYTE friendly_name[BLUETOOTH_DEVICE_NAME_MAX_LENGTH];
    UBYTE icon[BLUETOOTH_DEVICE_ICON_MAX_LENGTH];
    UBYTE name[BLUETOOTH_DEVICE_NAME_MAX_LENGTH];
    UBYTE appearance[BLUETOOTH_APPEARANCE_TYPE_LENGTH];
    UBYTE battery_percentage;
    BLUETOOTH_SERVICE_UUID services[BLUETOOTH_MAX_SERVICES_PER_DEVICES];
} BLUETOOTH_SCANNED_DEVICE;

/* Adapter States */
typedef struct tag_adapter_states
{
    UBYTE discoverable;
    UBYTE discovering;
    UBYTE pairable;
    UBYTE poweredOn;
    UINT discoverable_timeout;
    UINT pairable_timeout;
} ADAPTER_STATES;

/* Bluetooth Adapter Info */
typedef struct tag_bluetooth_adapter_info
{
    UINT device_class;
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
    UBYTE friendly_name[BLUETOOTH_DEVICE_NAME_MAX_LENGTH];
    ADAPTER_STATES adapter_states;
} BLUETOOTH_ADAPTER_INFO;

/* Adapter Property */
typedef enum adapter_property
{
    ADAPTER_PROPERTY_FRIENDLY_NAME,
    ADAPTER_PROPERTY_POWERED,
    ADAPTER_PROPERTY_DISCOVERABLE,
    ADAPTER_PROPERTY_PAIRABLE,
    ADAPTER_PROPERTY_PAIRABLE_TIMEOUT,
    ADAPTER_PROPERTY_DISCOVERABLE_TIMEOUT
} ADAPTER_PROPERTY;

/* Adapter property value */
typedef union adapter_property_val
{
    uint32_t    val_word;        /*!< Property value is a uint32 */
    uint32_t    val_bool;        /*!< Property value is a boolean */
    char        *val_str;        /*!< Property value is a string */
} ADAPTER_PROPERTY_VAL;

typedef enum tag_pairing_response
{
    PAIRING_RESPONSE_OK    = 100,
    PAIRING_RESPONSE_NOT_OK,
    PAIRING_RESPONSE_TIMED_OUT,
    PAIRING_RESPONSE_REQUEST_NOT_PROCESSED
} PAIRING_RESPONSE;

typedef enum tag_scanning_response
{
    SCAN_STARTED,
    SCAN_STOPPED,
    SCAN_TIMED_OUT,
    SCAN_FAILED,
    SCAN_IDLE
} SCANNING_STATUS;

typedef enum tag_bt_response
{
    RESPONSE_OK,
    RESPONSE_NOT_OK,
    RESPONSE_TIMED_OUT,
    RESPONSE_REQUEST_NOT_PROCESSED
} BT_RESPONSE;

typedef struct pl_remote_device_pair_request
{
    BLUETOOTH_REMOTE_DEVICE remote_dev;
    USHORT bluetooth_adapter_id;
}PL_REMOTE_DEVICE_PAIR_REQUEST;

typedef enum {
    BT_PROCESS_STATE_IDLE,
    BT_PROCESS_STATE_SCAN_IN_PROGRESS,
    BT_PROCESS_STATE_SCAN_STOP_IN_PROGRESS,
    BT_PROCESS_STATE_PAIR_IN_PROGRESS,
    BT_PROCESS_STATE_CONNECT_IN_PROGRESS,
    BT_PROCESS_STATE_DISCONNECT_IN_PROGRESS,
    BT_PROCESS_STATE_REMOVE_IN_PROGRESS,
}BT_PROCESS_STATE;

typedef struct bt_action_timer_user_data{
    BT_PROCESS_STATE state;
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
}BT_ACTION_TIMER_USER_DATA;

/******************************************************************************
Function    :   ENGAPIBluetoothInit

Description :   Registering event handler for Bluetooth events propagate via btmdispatcher context itself.

Parameters  :   Nothing

Returns     :
                Nothing
******************************************************************************/
void ENGAPIBluetoothInit(void);

/******************************************************************************
Function    :   ENGAPIBluetoothSetAutoConnect

Description :  Enable/Disable auto connect flag

Parameters  :   Nothing

Returns     :
                Nothing
******************************************************************************/
void ENGAPIBluetoothSetAutoConnect(UBYTE isAutoConnect);

/******************************************************************************
Function    :   ENGAPIBluetoothRegisterPairingStatusHandler

Description :   Gets the function pointer to be registered as Pairing status event.

Parameters  :   IN   NotifyBluetoothPairingStatusCallBack bluetoothPairingStatusHandler
                     : callback function for Pairing status event.
Returns     :
                Nothing
******************************************************************************/
void ENGAPIBluetoothRegisterPairingStatusHandler(
    _in_ NotifyBluetoothPairingStatusCallBack bluetoothPairingStatusHandler);

/******************************************************************************
Function    :   ENGAPIBluetoothRegisterPairingConfirmationRequestHandler

Description :   Gets the function pointer to be registered as Pairing Confirmation request event.

Parameters  :   IN   NotifyBluetoothPairingConfirmationRequestCallBack bluetoothPairingConfirmationRequestHandler 
                     : callback function for Pairing Confirmation request event.
Returns     :
                Nothing
******************************************************************************/
void ENGAPIBluetoothRegisterPairingConfirmationRequestHandler(
    _in_ NotifyBluetoothPairingConfirmationRequestCallBack bluetoothPairingConfirmationRequestHandler);

/******************************************************************************
Function    :   BLUETOOTH_EventHandler

Description :   Event handler for Bluetooth events.

Parameters  :   IN   ULONG event, _in_ void *payload :event and corresponding payload.
Returns     :
                OK on success NOT_OK on failure and STATUS_CONTINUE if event is not handled
******************************************************************************/
STATUS BLUETOOTH_EventHandler(_in_ ULONG event, _in_ void *payload);


/******************************************************************************
Function    :   ENGAPIBluetoothStartBluetoothAdapter

Description :   Starts bluetooth adapter.

Parameters  :   IN  USHORT bluetooth_adapter_id : Bluetooth adapter id.
Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothStartBluetoothAdapter(_in_ USHORT bluetooth_adapter_id);

/******************************************************************************
Function    :   ENGAPIBluetoothGetBluetoothAdapterInfo

Description :   Gets bluetooth adapter information.

Parameters  :   IN  USHORT bluetooth_adapter_id : Bluetooth adapter id.
                OUT BLUETOOTH_ADAPTER_INFO *bluetooth_adapter_info
Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothGetBluetoothAdapterInfo(
    _in_ USHORT bluetooth_adapter_id, _out_ BLUETOOTH_ADAPTER_INFO *bluetooth_adapter_info);

/******************************************************************************
Function    :   ENGAPIBluetoothSetBluetoothAdapterInfo

Description :   Sets bluetooth adapter property.

Parameters  :   IN  USHORT bluetooth_adapter_id : Bluetooth adapter id.
			        ADAPTER_PROPERTY adapter_property " adapter property
			       ADAPTER_PROPERTY_VAL *adapter_property_val
Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothSetBluetoothAdapterInfo(
    _in_ USHORT bluetooth_adapter_id, _in_ ADAPTER_PROPERTY adapter_property, _in_ ADAPTER_PROPERTY_VAL *adapter_property_val);

/******************************************************************************
Function    :   ENGAPIBluetoothStartScan

Description :   Starts scanning for Bluetooth remote devices.

Parameters  :   IN  USHORT bluetooth_adapter_id
Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothStartScan(_in_ USHORT bluetooth_adapter_id);

/******************************************************************************
Function    :   ENGAPIBluetoothStopScan

Description :   Stops currently running Bluetooth remote devices scan.

Parameters  :   IN  USHORT bluetooth_adapter_id
Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothStopScan(_in_ USHORT bluetooth_adapter_id);

/******************************************************************************
Function    :   ENGAPIBluetoothCancelScan

Description :   Aborts currently running Bluetooth remote devices scan.

Parameters  :   IN  USHORT bluetooth_adapter_id
Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothCancelScan(_in_ USHORT bluetooth_adapter_id);

/******************************************************************************
Function    :   ENGAPIBluetoothGetNumOfScannedDevices

Description :   Returns number of BT devices scanned.

Parameters  :   IN  USHORT bluetooth_adapter_id
                OUT USHORT * const num_devices
Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothGetNumOfScannedDevices(_in_ USHORT bluetooth_adapter_id,
                _out_ USHORT * const num_devices);

/******************************************************************************
Function    :   ENGAPIBluetoothGetScannedDeviceInfo

Description :   Returns information of scanned device from list
                of BT devices scanned.

Parameters  :   IN  USHORT bluetooth_adapter_id, USHORT indx
                OUT BLUETOOTH_SCANNED_DEVICE *scanned_dev
Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothGetScannedDeviceInfo(_in_ USHORT bluetooth_adapter_id, _in_
               USHORT indx, _out_ BLUETOOTH_SCANNED_DEVICE *scanned_dev);

/******************************************************************************
Function    :   ENGAPIBluetoothStopBluetoothAdapter

Description :   Stops the BT adapter

Parameters  :   IN  USHORT bluetooth_adapter_id

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothStopBluetoothAdapter(_in_ USHORT bluetooth_adapter_id);

/******************************************************************************
Function    :   ENGAPIBluetoothGetPairedDevices

Description :   Gets list of paired devices for adapter

Parameters  :   IN  USHORT bluetooth_adapter_id
                OUT BLUETOOTH_REMOTE_DEVICE *remote_dev, USHORT * const num_devices

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothGetPairedDevices(_in_ USHORT bluetooth_adapter_id,
       _out_ BLUETOOTH_REMOTE_DEVICE *remote_dev, _out_ USHORT * const num_devices);

/******************************************************************************
Function    :   ENGAPIBluetoothConnectRemoteDevice

Description :   Sending connect request from STB to remote device

Parameters  :   IN  USHORT bluetooth_adapter_id
                    BLUETOOTH_REMOTE_DEVICE *remote_dev

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothConnectRemoteDevice(_in_ USHORT bluetooth_adapter_id, 
           _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev);

/******************************************************************************
Function    :   ENGAPIBluetoothDisConnectRemoteDevice

Description :   Sending disconnect request from STB to remote device

Parameters  :   IN  USHORT bluetooth_adapter_id
                    BLUETOOTH_REMOTE_DEVICE *remote_dev

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothDisConnectRemoteDevice(_in_ USHORT bluetooth_adapter_id, 
           _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev);

/******************************************************************************
Function    :   ENGAPIBluetoothHandleSTBOperatingMode

Description :   Handling bluetooth module while setting operating mode (NORMAL/STANDBY)

Parameters  :   NONE

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothHandleSTBOperatingMode(_in_ USHORT operating_mode);

/******************************************************************************
Function    :   ENGAPIBluetoothPairRemoteDevice

Description :   Sends pairing request from STB to remote device

Parameters  :   IN  USHORT bluetooth_adapter_id
                    BLUETOOTH_REMOTE_DEVICE *remote_dev

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothPairRemoteDevice(_in_ USHORT bluetooth_adapter_id,
           _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev);

/******************************************************************************
Function    :   ENGAPIBluetoothCancelPairing

Description :   Cancel pairing of remote device

Parameters  :   IN  USHORT bluetooth_adapter_id
                    BLUETOOTH_REMOTE_DEVICE *remote_dev

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothCancelPairing(_in_ USHORT bluetooth_adapter_id,
           _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev);

/******************************************************************************
Function    :   ENGAPIBluetoothRemoveRemoteDevice

Description :   Remove remote device from paired list

Parameters  :   IN  USHORT bluetooth_adapter_id
                    BLUETOOTH_REMOTE_DEVICE *remote_dev

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothRemoveRemoteDevice(_in_ USHORT bluetooth_adapter_id,
          _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev);

/******************************************************************************
Function    :   ENGAPIBluetoothSetPin

Description :   Set pin for pairing device

Parameters  :   IN  USHORT bluetooth_adapter_id
                    BLUETOOTH_REMOTE_DEVICE *remote_dev
                    UBYTE *pin

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothSetPin(_in_ USHORT bluetooth_adapter_id, 
          _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev, _in_ UBYTE *pin);

/******************************************************************************
Function    :   ENGAPIBluetoothGetRemoteDeviceInfo

Description :   Get information of remote device

Parameters  :   IN  USHORT bluetooth_adapter_id
                    BLUETOOTH_REMOTE_DEVICE *remote_dev
                OUT BLUETOOTH_REMOTE_DEVICE_INFO *remote_dev_info

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothGetRemoteDeviceInfo(_in_ USHORT bluetooth_adapter_id,
    _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev, _out_ BLUETOOTH_REMOTE_DEVICE_INFO *remote_dev_info);

/******************************************************************************
Function    :   ENGAPIBluetoothSendPairingResponse

Description :   Send response to pairing request from remote device

Parameters  :   IN  REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle
                    PAIRING_RESPONSE pairing_resp

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothSendPairingResponse(_in_ REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle,
           _in_ PAIRING_RESPONSE pairing_resp);    

/******************************************************************************
Function    :   ENGAPIBluetoothSendPairingPincode

Description :   Set pincode for pairing request of type pincode

Parameters  :   IN  REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle
                    UBYTE *pincode

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothSendPairingPincode(_in_ REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle,
           _in_ UBYTE *pincode); 

/******************************************************************************
Function    :   ENGAPIBluetoothSendPairingPasskey

Description :   Set pincode for pairing request of type passkey

Parameters  :   IN  REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle
                    ULONG passkey

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothSendPairingPasskey(_in_ REMOTE_DEVICE_REQUEST_HANDLE remote_device_req_handle,
              _in_ ULONG passkey);

/******************************************************************************
Function    :   ENGAPIBluetoothSetDiscoveryFilter

Description :   Set the discovery filter for adapter

Parameters  :   IN  USHORT bluetooth_adapter_id
                    USHORT discovery_dev_type

Returns     :
                OK on success NOT_OK on failure
******************************************************************************/
STATUS ENGAPIBluetoothSetDiscoveryFilter(_in_ USHORT bluetooth_adapter_id, _in_ USHORT discovery_dev_type);

/******************************************************************************
Function    :   ENGAPIRegisterTMSBluetoothPairingStatusHandler

Description :   Gets the function pointer to be registered as Pairing status event to TMS.

Parameters  :   NotifyBluetoothPairingStatusCallBack tmsbBluetoothPairingStatusHandler
                     : TMS callback function for Pairing status event.

Returns     :
                None
******************************************************************************/

void ENGAPIRegisterTMSBluetoothPairingStatusHandler(_in_ NotifyBluetoothPairingStatusCallBack tmsbBluetoothPairingStatusHandler);

/******************************************************************************
Function    :   ENGAPIBluetoothRegisterTMSConnectStatusHandler

Description :   Gets the function pointer to be registered as connect status event to TMS.

Parameters  :   NotifyBluetoothDeviceConnectStatusCallack tmsbluetoothConnectStatusHandler
                     : TMS callback function for connect status event.

Returns     :
                None
*******************************************************************************/

void ENGAPIBluetoothRegisterTMSConnectStatusHandler(_in_ NotifyBluetoothDeviceConnectStatusCallack tmsbluetoothConnectStatusHandler);

/******************************************************************************
Function    :   ENGAPIBluetoothRegisterTMSAutoConnectRequestHandler

Description :   Gets the function pointer to be registered as auto connect status event

Parameters  :   NotifyBluetoothDeviceAutoConnectRequestcallback  tmsbluetoothAutoConnectStatusHandler

Returns     :
                None
*******************************************************************************/

void ENGAPIBluetoothRegisterTMSAutoConnectRequestHandler(_in_ NotifyBluetoothDeviceAutoConnectRequestcallback tmsbluetoothAutoConnectStatusHandler);


/**************************************************************************************
Function    :   ENGAPIBluetoothRegisterTMSDisconnectStatusHandler

Description :   Gets the function pointer to be registered as disconnect status event to TMS.

Parameters  :   NotifyBluetoothDeviceDisconnectStatusCallback tmsbluetoothDisconnectStatusHandler
                     : TMS callback function for disconnect status event.

Returns     :
                None
****************************************************************************************/

void ENGAPIBluetoothRegisterTMSDisconnectStatusHandler(_in_ NotifyBluetoothDeviceConnectStatusCallack tmsbluetoothDisconnectStatusHandler);

/**************************************************************************************
Function    :   ENGAPIBluetoothRegisterTMSRemoveStatusHandler

Description :   Gets the function pointer to be registered as remove status event to TMS.

Parameters  :   NotifyBluetoothDevicRemoveStatusCallback tmsbluetoothremovetStatusHandler
                     : TMS callback function for remove status event.

Returns     :
                None
****************************************************************************************/

void ENGAPIBluetoothRegisterTMSRemoveStatusHandler(_in_ NotifyBluetoothDevicRemoveStatusCallback tmsbluetoothremovetStatusHandler);

/******************************************************************************
Function    :   ENGAPIRegisterTMSRCUOTAStatusHandler

Description :   Gets the function pointer to be registered as rcu Ota update status event to TMS.

Parameters  :   NotifyRCUOtaUpdateStatusCallback tmsRCUOtaUpdateStatusHandler
            :   TMS callback function for rcu ota update status event.

Returns     :
                None
******************************************************************************/
void ENGAPIRegisterTMSRCUOTAStatusHandler(
        _in_ NotifyRCUOtaStatusCallback tmsRCUOtaStatusHandler);

/******************************************************************************
Function    :   ENGAPIRegisterBluetoothDeviceDiscoveryUpdateHandler

Description :   Gets the function pointer to be registered as device info event.

Parameters  :   NotifyBluetoothDiscoveryUpdateCallback BluetoothDiscoveryUpdateHandler
                     : callback function for device info event.

Returns     :
                None
******************************************************************************/
void ENGAPIRegisterBluetoothDeviceDiscoveryUpdateHandler(
        _in_ NotifyBluetoothDiscoveryUpdateCallback BluetoothDiscoveryUpdateHandler);

/******************************************************************************
Function    :   ENGAPIBluetoothGetScanningStatus

Description :   gives the scannig status value.

Parameters  :   _in_ bluetooth_adapter_id 
                    _out_ ULONG *scanning_status 

Returns     :OK/ERROR
******************************************************************************/
STATUS ENGAPIBluetoothGetScanningStatus( _in_ USHORT bluetooth_adapter_id,  _out_ ULONG *scanning_status );

/******************************************************************************
Function    :   ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler

Description :   Gets the function pointer to be registered as device info event to TMS.

Parameters  :   NotifyBluetoothDiscoveryUpdateCallback tmsBluetoothDiscoveryUpdateHandler
                     : TMS callback function for device info event.

Returns     :
                None
******************************************************************************/
void ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler(
        _in_ NotifyBluetoothDiscoveryUpdateCallback tmsBluetoothDiscoveryUpdateHandler);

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
STATUS ENGAPIBluetoothClearStorage(void);
/******************************************************************************
Function    :   ENGAPIRegisterTMSBluetoothScanningStatusHandler

Description :   Gets the function pointer to be registered as scanning status event to TMS.

Parameters  :   NotifyBluetoothScanningStatusCallback tmsBluetoothScanningStatusHandler
                     : TMS callback function for scanning status event.

Returns     :
                None
******************************************************************************/
void ENGAPIRegisterTMSBluetoothScanningStatusHandler(
        _in_ NotifyBluetoothScanningStatusCallback tmsBluetoothScanningStatusHandler);

STATUS ENGAPIBluetoothGetCurrentRCUSWVersion(
        _in_ UBYTE *remote_address,_out_ UBYTE *rcu_sw_version);

/******************************************************************************
Function    :   BLUETOOTH_GetRCUBatterylevelInfo

Description :   Gets the battery percentage level.

Parameters  :  _out_ UBYTE *battery_percentage.

Returns     :
                OK/ERROR
******************************************************************************/

STATUS BLUETOOTH_GetRCUBatterylevelInfo(_out_ UBYTE *battery_percentage);

void BLUETOOTH_CheckRCUOtaRequired(_in_ UBYTE mode);

#endif    /* BLUETOOTH_H_INCLUDED */
