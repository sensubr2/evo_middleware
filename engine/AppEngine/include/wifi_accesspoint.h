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
*  Task/Module Name    :  Wifi ap information module                             *
*  File Name           :  wifi_accesspoint.h                                              *
*  Author              :  Ramesh Babu H                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module interacts with Core and application for *
*                         wifi ap information                                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifndef _WIFI_ACCESS_POINT_H_
#define _WIFI_ACCESS_POINT_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef enum _WIFI_STATES_AP
{
    WIFI_STATE_AP_IDLE,
    WIFI_STATE_AP_BROADCASTING,
    WIFI_STATE_AP_REGISTERING,
}WIFI_STATES_AP;

typedef struct _WIFI_AP_CONFIG_INFO
{
    WIFI_SSID ap_ssid;
    WIFI_WPAASCII_KEY key;
    UBYTE frequency_band;
    ULONG ap_channel;
    BOOLEAN enable;
} WIFI_AP_CONFIG_INFO;

/*****************************************************************************
*
* Function Name :   ENGAPIWifiAccessPointGetWifiDeviceHandle
* Description   :   Method to Get the handle of  Access point.
*
* Parameters    :   None

* Returns       :   STATUS OK - Getting the device handle
                            ERROR - if Device handle fails
*****************************************************************************/
UBYTE ENGAPIWifiAccessPointGetWifiDeviceHandle(void);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiAccessPointGetConfigParams
* Description   :   Method to Get the config parameters required for the UI to display.
*
* Parameters    :   [OUT] ENG_WIFI_AP_CONFIG_PARAMS - Pointer to structure to fetch the
*                         values.

* Returns       :   STATUS OK - Successfully Getting the config parameters
                            ERROR - Unable to get the config parameters
*****************************************************************************/
STATUS ENGAPIWifiAccessPointGetConfigParams(
    _out_ ENG_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiAccessPointSetConfigParams
* Description   :   Method to Set the config parameters set from the UI. This is a paired API and
*                        needs to be followed by Setoperating mode. The Actual values get set
*                        to device only after setting the operating mode.
*
* Parameters    :   [in] ENG_WIFI_AP_CONFIG_PARAMS - Pointer to structure to fetch the values.

* Returns       :   STATUS OK - Successfully setting the config parameters
                            ERROR - Unable to set the config parameters
*****************************************************************************/
STATUS ENGAPIWifiAccessPointSetConfigParams(
    _in_ ENG_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiAccessPointGetOperatingStatus
* Description   :   Method to Get the operating status required for the UI to display.
*
* Parameters    :   [OUT] ENG_WIFI_AP_CONFIG_PARAMS - To fetch the enable/disable status.
*
* Returns       :   STATUS OK - Successfully Getting the config opearting parameters
                            ERROR - Unable to get the config opearating parameters
*****************************************************************************/
STATUS ENGAPIWifiAccessPointGetOperatingStatus(
        _out_ WIFI_ACCESS_POINT_OPERATING_STATUS *wifi_ap_operating_status);

/*****************************************************************************
*
* Function Name :   ENGAPIWifiAccessPointSetOperatingStatus
* Description   :   Method to Set the operating status from the UI. This is a paired API and
*                        will be followed by ENGAPIWifiAccessPointSetConfigParams.
*                        The Actual values get set  to device and values are also updated in NVRAM.
*
* Parameters    :   [in] WIFI_ACCESS_POINT_OPERATING_STATUS - Enable or Disable.

* Returns       :   STATUS OK - Successfully setting the operating status.
                            ERROR - Unable to set the Operating parameters
*****************************************************************************/
STATUS ENGAPIWifiAccessPointSetOperatingStatus(
    _in_ WIFI_ACCESS_POINT_OPERATING_STATUS wifi_ap_operating_status);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_Init
* Description   :   Initialises Wifi AP component global members
* Parameters    :   void
* Returns       :    void
*****************************************************************************/
void WIFI_ACCESSPOINT_Init(void);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_HandleDeviceAttach
* Description   :   function handles wifi accesspoint operation when Wifi device gets attached.
*
* Parameters    :   [IN] device_handle  - handle to the WIFI AP Device
*                        [IN]dev_caps - Captabality structure
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_ACCESSPOINT_HandleDeviceAttach(_in_ UBYTE device_handle,
            _in_ ENG_WIFI_DEVICE_CAPS *dev_caps);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_HandleDeviceDetach
* Description   :   function to  handle wifi operation when Wifi device gets detached.
*
* Parameters    :   [IN] device_handle - wifi ap device handle
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_ACCESSPOINT_HandleDeviceDetach(_in_ UBYTE device_handle);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_IsPreferredInterfaceMaster
* Description   :   Function to  handle Preferred interface is matching with the user selected interface
*
* Parameters    :   [IN] wifi device ap handle
*
* Returns       :   BOOLEAN TRUE or FALSE
*****************************************************************************/
BOOLEAN WIFI_ACCESSPOINT_IsPreferredInterfaceMaster(_in_ UBYTE device_handle);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_SetPowerMode
* Description   :   Function to  set the power mode of the AP
*
* Parameters    :   device_handle,power_state
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_ACCESSPOINT_SetPowerMode(_in_ UBYTE device_handle,
            _in_ UBYTE *power_state);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_ConfigureInterface
* Description   :   Function to configure the AP Device
*
* Parameters    :   device_handle,WIFI_INTERFACE_CONFIG
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_ACCESSPOINT_ConfigureInterface(_in_ UBYTE device_handle,
            _in_ WIFI_INTERFACE_CONFIG * interface_config);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_SetDeviceOperatingMode
* Description   :   function to  change the WIFI operating mode
*                   If Wifi device is operating as AccessPoint then it can be changed as WIFI STA
*                   If Wifi device is operating as WIFI STA then it can be changed as AccessPoint
*
* Parameters    :   device_handle - WIFI device handle
*                         operating_mode - New Operating Mode
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_ACCESSPOINT_SetDeviceOperatingMode(_in_ UBYTE device_handle, _in_ UBYTE operating_mode);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_ReConfigureInterface_AP
* Description   :   This function is to reconfigure the Interface. This is virtual Detach and
*                        configuring the Interfcae. The Pluggable device is not detached and only
*                        the reconfiguring of the interface takes place.
*
* Parameters    :   device_handle - WIFI device handle
*
* Returns       :   STATUS OK or ERROR
*****************************************************************************/
STATUS WIFI_ACCESSPOINT_ReConfigureInterface_AP(_in_ UBYTE device_handle);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_GetWifiDeviceAttachStatus
* Description   :   Method to Get the device attach status of Access point.
*
* Parameters    :   None

* Returns       :   TRUE - device attached, FALSE - not attached
*****************************************************************************/

BOOLEAN WIFI_ACCESSPOINT_GetWifiDeviceAttachStatus(void);

/*****************************************************************************
*
* Function Name :   WIFI_ACCESSPOINT_GetWifiDeviceCapabilities
* Description   :   Method to Get the Access point device capabilities cached.
*
* Parameters    :   None

* Returns       :   STATUS OK - Getting the device capabilites
                            ERROR - if Device capabilities call fails
*****************************************************************************/
STATUS WIFI_ACCESSPOINT_GetWifiDeviceCapabilities(_in_ ENG_WIFI_DEVICE_CAPS * device_capability);
#endif /*_WIFI_ACCESS_POINT_H_*/

