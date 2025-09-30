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
*  Task/Module Name    :  Wifi information module                             *
*  File Name           :  wifi.h                                              *
*  Author              :  Kartikay Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module interacts with Core and application for *
*                         wifi information                                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT

#ifndef _WIFI_H_
#define _WIFI_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define DEFAULT_WIFI_PERSISTENT_INFO  (3)
#define WIFI_OPERATING_MODE_NONE      (0)
#define INVALID_WIFI_DEVICE_HANDLE    (0xFF)

typedef enum _WIFI_DEVICE_POWER_STATE{
    WIFI_DEVICE_POWER_STATE_NONE,
    WIFI_DEVICE_POWER_OFF,
    WIFI_DEVICE_POWER_ON,
    WIFI_DEVICE_SAME_POWER_STATE
} WIFI_DEVICE_POWER_STATE;

typedef enum _WIFI_EV_TYPE{
    WIFI_EV_INVALID,
    WIFI_EV_SCAN,
    WIFI_EV_CONNECTION,
    WIFI_EV_WPS_REGISTRATION
} WIFI_EV_TYPE;

typedef enum _AP_SIG_STRENGTH_TYPE
{
    WIFI_MAX_SIG_STRENGTH,
    WIFI_MIN_SIG_STRENGTH
} AP_SIG_STRENGTH_TYPE;

typedef enum _WIFI_TIME_OUT_TYPES
{
    WIFI_TIMEOUT_AP_SCAN,
    WIFI_TIMEOUT_AP_CONNECTION,
    WIFI_TIMEOUT_WPS_REGISTRATION
} WIFI_TIME_OUT_TYPES;

typedef enum _WIFI_STATES
{
    WIFI_STATE_IDLE,
    WIFI_STATE_SCANNING,
    WIFI_STATE_CONNECTING,
    WIFI_STATE_CONNECTED,
    WIFI_STATE_CONNECTION_DROP,
    WIFI_STATE_WPS_REGISTRATING,
    WIFI_STATE_CONNECTED_SCANNING
}WIFI_STATES;

typedef enum _WIFI_CONNECTION_TYPE
{
    WIFI_CONNECTION_TYPE_MANUAL,
    WIFI_CONNECTION_TYPE_NETWORK,
    WIFI_CONNECTION_TYPE_WPS_PIN_BASED,
    WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON
}WIFI_CONNECTION_TYPE;

typedef struct _ENG_WIFI_CONNECTION_INFO
{
    WIFI_CONNECTION_INFO connection_info;
    UBYTE connection_type;
    UBYTE wifi_enable;
    UBYTE operating_mode;
} ENG_WIFI_CONNECTION_INFO;

/*Wifi persistent information*/
typedef struct _WIFI_PERSISTENT_INFO
{
    UBYTE  encryption_key[WIFI_WPA_ASCII_KEY_MAX_LENGTH];
    UBYTE  access_point_name[WIFI_ACCESS_POINT_NAME_MAX_LENGTH];
    UBYTE  mac_address[WIFI_MAC_ADDR_MAX_LENGTH ];
    UBYTE  connection_type;    /* 0x00: network scan, 0x01: WPS PIN Based, 0x02: WPS PUSH.based, 0x03: Manual Scan*/
    UBYTE  operating_mode;     /*1 : manage mode 2: master mode*/
    UBYTE  encryption_type;
    UBYTE  wep_auth_alg;
    UBYTE  ascii_enable;
    UBYTE  wifi_enable;
} WIFI_PERSISTENT_INFO;

typedef enum _WIFI_ACCESS_POINT_FILTER
{
    WIFI_SSID_MASK_NONE = 0x00,
    WIFI_REMOVE_DUPLICATE_SSID_MASK = 0x01,
    WIFI_REMOVE_HIDDEN_SSID_MASK = 0x02,
}WIFI_ACCESS_POINT_FILTER;

/*Wifi notification callback*/
typedef void (*NotifyWifiStatusCallBack)(_in_ ULONG device_handle, _in_ ULONG event_type, _in_ ULONG event_status);

/*****************************************************************************
*
* Function Name :   WIFI_init
* Description   :   Initialises Wifi component global members
* Parameters    :   void
* Returns       :   void
*****************************************************************************/
void WIFI_Init(void);

/*****************************************************************************
*
* Function Name :   WIFI_StatusHandler
* Description   :   Callback function which notifiy the Wifi status for access
                    point scan , connection status and WPS registration registration.
*
* Parameters    :   [ULONG] event Type
                    [void*] payload which contains the desription of the event.
*
* Returns       :   void
*****************************************************************************/
STATUS WIFI_EventHandler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiRegisterStatusHandler
* Description   :   Registers a Wifi status handler for recieving the Wifi event types and
*                   status events. Application will be notified for event type and respective event
                    status.
*
* Parameters    :   NotifyWifiStatusCallBack notifyWifiStatusCallback handler for Wifi status
*
* Returns       :   void
*****************************************************************************/
void ENGAPIWifiRegisterStatusHandler(_in_ NotifyWifiStatusCallBack notifyWifiStatusCallback);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiConfigureDevice
* Description   :   Method to configure the Wifi device whether it will work as managed mode or master mode.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*                   WIFI_INTERFACE_CONFIG *interface_config - pointer to the configuration information
* Returns       :   STATUS OK - if configuration of Wifi device is success.
                            ERROR - If fails to configure the Wifi device.
*****************************************************************************/
STATUS ENGAPIWifiConfigureDevice(_in_ UBYTE device_handle, _in_ WIFI_INTERFACE_CONFIG *interface_config);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiSetPowerMode
* Description   :   Method to set the power mode for wireless interface network.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*                   UBYTE *power_state - Pointer to the power state
* Returns       :   STATUS OK - if setting power state is succesful.
                            ERROR - If fails to set the power state.
*****************************************************************************/
STATUS ENGAPIWifiSetPowerMode(_in_ UBYTE device_handle, _in_ UBYTE *power_state);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiStartScan
* Description   :   Method to start access point scan request.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*                   ULONG * time_out - pointer to time out value
* Returns       :   STATUS OK - if invocation of scan request is successful.
                            ERROR - if invocation of scan request fails.
*****************************************************************************/
STATUS ENGAPIWifiStartScan(_in_ UBYTE device_handle, _in_ ULONG time_out);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiAbortScan
* Description   :   Method to abort access point scan request.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*
* Returns       :   STATUS OK - if invocation of scan abort request is successful.
                            ERROR - if invocation of scan abort request fails.
*****************************************************************************/
STATUS ENGAPIWifiAbortScan(_in_ UBYTE device_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetScanResultNumber
* Description   :   Method to get total no of access point discovered during scan request.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*                   int * num_scan_result - pointer to total number of scan points discovered during scan.
* Returns       :   STATUS OK - if invocation of get scan result no is successful.
                            ERROR - if invocation of get scan result no fails.
*****************************************************************************/
STATUS ENGAPIWifiGetScanResultCount(_in_ UBYTE device_handle, _out_ ULONG *num_scan_result);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetScanResult
* Description   :   Method to get scan result of the scanned acces points.Each scan result contains
                    respective acces point's information.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*                   ENG_SCAN_RESULT_TYPE scan_result_type - ENG_FIRST_SCAN_RESULT or ENG_NEXT_SCAN_RESULT.
                    WIFI_SCAN_INFO_EX *wifi_scan_info - pointer to the access point information structure
* Returns       :   STATUS OK - if invocation of get scan result is successful.
                            ERROR - if invocation of get scan result fails.
*****************************************************************************/
STATUS ENGAPIWifiGetScanResult(_in_ UBYTE device_handle, _in_out_ WIFI_SCAN_INFO_EX *wifi_scan_info);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiConnectToAccessPoint
* Description   :   Method to established connection for an access point which was discovered during scan.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*                   WIFI_CONNECTION_INFO *wifi_connection_info - pointer to the wifi connection info structure
* Returns       :   STATUS OK - if invocation of Wifi connection is successful.
                            ERROR - if invocation of Wifi connection fails.
*****************************************************************************/
    STATUS ENGAPIWifiConnectToAccessPoint(_in_ UBYTE device_handle, _in_ WIFI_CONNECTION_INFO *wifi_connection_info,
                                            _in_ UBYTE connection_type);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiDisconnectFromAccessPoint
* Description   :   Method to disconnect request for an access point,if any connection request is in progress.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*
* Returns       :   STATUS OK - if invocation of Wifi disconnection is successful.
                            ERROR - if invocation of Wifi disconnection fails.
*****************************************************************************/
STATUS ENGAPIWifiDisconnectFromAccessPoint(_in_ UBYTE device_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiInitiateWpsRegistration
* Description   :   Method to initiate WPS registration for wifi network.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*                   WIFI_WPS_REGISTER_INFO *wps_register_info - pointer to the wifi WIFI_WPS_REGISTER_INFO structure
* Returns       :   STATUS OK - if invocation of Wifi WPS registration is successful.
                            ERROR - if invocation of Wifi WPS registration fails.
*****************************************************************************/
STATUS ENGAPIWifiInitiateWpsRegistration(_in_ UBYTE device_handle, _in_ WIFI_WPS_REGISTER_INFO *wps_register_info);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetWpsGeneratedPassword
* Description   :   Method to generate WPS passowrd.
*
* Parameters    :   device_handle - unique device handle for Wifi device
*                   *device_passwd - pointer to the password
* Returns       :   STATUS OK - if invocation of Wifi WPS registration is successful.
                           ERROR - if invocation of Wifi WPS registration fails.
*****************************************************************************/
STATUS ENGAPIWifiGetWpsGeneratedPassword(_in_ UBYTE device_handle, _out_ UBYTE * device_passwd);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiCancelWpsRegistration
* Description   :   Method to cancel the WPS registration, if any WPS registration request is in progress.
*
* Parameters    :   UBYTE device_handle - unique device handle for Wifi device
*
* Returns       :   STATUS OK - if invocation of cancel WPS registration is successful.
                            ERROR - if invocation of cancel WPS registration fails.
*****************************************************************************/
STATUS ENGAPIWifiCancelWpsRegistration(_in_ UBYTE device_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetPersistentInfo
* Description   :   Method to get the last successfully connected access point information.
*
* Parameters    :  [OUT] wifi_persistent_info pointer to WIFI_PERSISTENT_INFO
*
* Returns       :   STATUS OK - if function invocation is success.
                    ERROR - if function invocation gets failed.
*****************************************************************************/
STATUS ENGAPIWifiGetPersistentInfo(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiSetPersistentInfo
* Description   :   Method to set the persistent info for wifi acces point connection related information
*
* Parameters    :  [IN] wifi_persistent_info pointer to WIFI_PERSISTENT_INFO
*
* Returns       :   STATUS OK - if function invocation is success.
                    ERROR - if function invocation gets failed.
*****************************************************************************/
STATUS ENGAPIWifiSetPersistentInfo(_in_ WIFI_PERSISTENT_INFO *wifi_persistent_info);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetAccessPointInfo
* Description   :   Method to get access point info.
*
* Parameters    :   device_handle - unique device handle for Wifi device.
*                   *wifi_ap_info - access point info.
*
* Returns       :   STATUS OK - if function invocation is success.
                    ERROR - if function invocation gets failed.
*****************************************************************************/
STATUS ENGAPIWifiGetAccessPointInfo(_in_ UBYTE device_handle,_in_out_ WIFI_GET_AP_INFO_EX * wifi_ap_info);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetWpsAPCredentials
* Description   :   Method to get WPS supported AP credentials
*
* Parameters    :   device_handle - unique device handle for Wifi device.
*                   *wps_ap_credentials - credential info of WPS supported AP after WPS registration.
*
* Returns       :   STATUS OK - if function invocation is success.
                    ERROR - if function invocation gets failed.
*****************************************************************************/
STATUS ENGAPIWifiGetWpsAPCredentials(_in_ UBYTE device_handle, _out_ WIFI_AP_CREDENTIALS * wps_ap_credentials);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetAPCredentialsFromPersistentInfo
* Description   :   Method to get persistent WPS supported AP credentials
*
* Parameters    :   device_handle - unique device handle for Wifi device.
*                   *wps_ap_credentials - credential info of WPS supported AP after WPS registration.
*
* Returns       :   STATUS OK - if function invocation is success.
                    ERROR - if function invocation gets failed.
*****************************************************************************/
STATUS ENGAPIWifiGetAPCredentialsFromPersistentInfo(_in_ WIFI_PERSISTENT_INFO * wifi_persistent_info, _out_ WIFI_AP_CREDENTIALS *ap_credentials);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetAPSignalStrength
* Description   :   Get AP Received signal strength.
*
* Parameters    :   sig_strength_type - MIN / MAX.
*
* Returns       :   signal strength.
*****************************************************************************/
USHORT ENGAPIWifiGetAPSignalStrength(AP_SIG_STRENGTH_TYPE sig_strength_type);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetTimeOutValues
* Description   :   Get timeout for given wifi operation.
*
* Parameters    :   time_out_type - SCAN/CONNECT/WPS_REGISTRATION.
*
* Returns       :   timeout values in ms.
*****************************************************************************/
ULONG ENGAPIWifiGetTimeOutValues(_in_ WIFI_TIME_OUT_TYPES time_out_type);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiIsConnected
* Description   :   It tells the wifi connection status to an access point .
*
* Parameters    :   NONE
*
* Returns       :   TRUE - wifi connection is active
*****************************************************************************/
BOOLEAN ENGAPIWifiIsConnected(void);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetPowerMode
* Description   :   get power mode of connected wifi device.
*
* Parameters    :   NONE
*
* Returns       :   ON/OFF
*****************************************************************************/
UBYTE ENGAPIWifiGetPowerMode(void);

/*****************************************************************************
*
* Function Name :   WIFI_HandleDeviceAttach
* Description   :   function handles wifi operation when Wifi device gets attached.
*
* Parameters    :   wifi device handle
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_HandleDeviceAttach(_in_ UBYTE device_handle, _in_ ENG_WIFI_DEVICE_CAPS *dev_caps);

/*****************************************************************************
*
* Function Name :   WIFI_HandleDeviceDetach
* Description   :   function to  handle wifi operation when Wifi device gets detached.
*
* Parameters    :   wifi device handle
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_HandleDeviceDetach(_in_ UBYTE device_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetWifiDeviceHandle
* Description   :   function to  get the wifi device handle .
*
* Parameters    :   void
*
* Returns       :   device handle
*****************************************************************************/
UBYTE ENGAPIWifiGetWifiDeviceHandle(void);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetOperatingMode
* Description   :   function to  get the operating mode of wifi device .
*
* Parameters    :   void
*
* Returns       :   operating mode
*****************************************************************************/
UBYTE ENGAPIWifiGetOperatingMode(void);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetConnectedAPInfo
* Description   :   function to  get the information of the connected access point.
*
* Parameters    : device_handle - unique device handle for Wifi device.
*                   *connected_ap_info - access point info.
*
* Returns       :   STATUS
*****************************************************************************/
STATUS ENGAPIWifiGetConnectedAPInfo(_in_ UBYTE device_handle, _out_ WIFI_AP *connected_ap_info);

#endif /*_WIFI_H_*/
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT*/

