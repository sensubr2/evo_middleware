/*****************************************************************************
*  Copyright (c) 2012  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  WIFI Support
*  Task/Module Name    :  Wifi device configuration
*  File Name           :  trwifidev.h
*  Author              :  Thangarasu K
*  Originated          :  12 Jan 2012
*
*  Description         :  Wifi device configuration.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   thangarasuk  $$Date:   Jan 12 2012 15:00:28  $
******************************************************************************/

#ifndef TR_WIFIDEV_H
#define TR_WIFIDEV_H

#define WIFI_DEV_STATE_DEV_NOT_AVAILABLE    0x0
#define WIFI_DEV_STATE_DEV_AVAILABLE        0x1
#define WIFI_DEV_STATE_CONNECTED_TO_AP      0x2
#define WIFI_DEV_STATE_NETWORKCONNECT       0x3
#define WIFI_DEV_STATE_MAX_VALUE            0x4


#define ERR_WIFI_DEVICE_NOT_AVAILABLE       0x1001


/******************************************************************************
 *   Function Name   : WifiGetParam
 *   brief           : This function is used to get the wifi information based on
 *                     get_param_type.
 *                     Information such as wifi_capabilities,scan result, AP Info,
 *                     WPS Credential Info and WPS Device password.
 *
 *   param[in]       : UBYTE device_number
 *                   : WIFI_GET_PARAM_TYPE get_param_type
 *   param[in/out]   : WIFI_GET_PARAM *get_param
 *                     In this info will be get fill.
 *   return          : STATUS
 *                     OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetParam(UBYTE device_number, WIFI_GET_PARAM_TYPE get_param_type, WIFI_GET_PARAM *get_param);

/******************************************************************************
 *   Function Name     : WifiSetParam
 *
 *   brief             : Used to set the power mode and also used to configure the interface.
 *
 *   param[in]         : UBYTE device_number
 *                     : WIFI_SET_PARAM_TYPE set_param_type
 *                     : WIFI_SET_PARAM *set_param
 *   param[out]        : none
 *   return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiSetParam(UBYTE device_number, WIFI_SET_PARAM_TYPE set_param_type, WIFI_SET_PARAM *set_param);

/******************************************************************************
 *   Function Name     : PerformOperation
 *
 *   brief             : This is used to perform different wifi related operations.
 *                       The operation will be performed based on the value of operation_type.
 *
 *   param[in]         : UBYTE device_number
 *                     : WIFI_OPERATION_TYPE operation_type
 *                     : WIFI_OPERATION_PARAM *operation_param
 *
 *  \param[out]        : none
 *
 *  \return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiPerformOperation(UBYTE device_number, WIFI_OPERATION_TYPE operation_type,
                                    WIFI_OPERATION_PARAM *operation_param);

/****************************************************************************
 *
 *  Function Name      :  HandleIpEvWifiOperationTimeout
 *  Description        :  This function handles the wifi timeout events 
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void HandleIpEvWifiOperationTimeout(void);

/******************************************************************************
 *
 *  Function Name : WiFiGetDeviceName
 *  Description   : Get wifi device name corresponds to device number given
 *  Input Params  : UBYTE device_number : Device number
 *  Output Params : UBYTE *wifi_name    : Wifi device name
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS WiFiGetDeviceName(UBYTE device_number,UBYTE *wifi_name);

/******************************************************************************
 *   Function Name : WifiGetActiveWiFiDeviceName
 *   brief         : used to get the wifi_device_name which is active from the global
 *                   wifi_interface_name.
 *
 *   param[in]     : none
 *
 *   param[out]    : UBYTE* wifi_name
 *
 *   return        : STATUS
 *                 : OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetActiveWiFiDeviceName(UBYTE* wifi_name);

/******************************************************************************
 *    Function Name : WifiCheckTimerExpiry
 *    brief         : used to check weather timout expiry has happened or not.
 *
 *    param[in]     : WIFI_OPERATION_TYPE wifi_operation
 *
 *    param[out]    : none
 *
 *  \return         : STATUS
 *                  : OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiCheckTimerExpiry(WIFI_OPERATION_TYPE wifi_operation);


#ifdef FEATURE_WIFI_AP_SUPPORT

/******************************************************************************
 *   Function Name     : WifiSetDeviceStateforAccessPoint
 *
 *   brief             : This is used to set device state.
 *
 *   param[in]         : UBYTE device_state
 *                            UBYTE *wifi_name
 *
 *  \param[out]        : none
 *
 *  \return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiSetDeviceStateforAccessPoint(UBYTE* wifi_name, UBYTE device_state);

/******************************************************************************
 *   Function Name     : WifiGetAccessPointInterfaceName
 *
 *   brief             : This is interface used to get the active AP Interface name.
 *
 *  param[out]        : wifi_name
 *
 *  return            : STATUS   OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetAccessPointInterfaceName(UBYTE* wifi_name);
#endif


/******************************************************************************
 *   Function Name     : WifiSetDeviceState
 *
 *   brief             : This is used to set device state.
 *
 *   param[in]         : UBYTE device_state
 *
 *  \param[out]        : none
 *
 *  \return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiSetDeviceState(UBYTE* wifi_name, UBYTE device_state);


/******************************************************************************
 *   Function Name     : WifiGetAvailableStatus
 *
 *   brief             : This is used to get device availability
 *
 *   param[in]         : BOOLEAN *availability_flag
 *
 *  \param[out]        : none
 *
 *  \return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetAvailableStatus(BOOLEAN *availability_flag);

/******************************************************************************
 *   Function Name     : WifiSetDeviceSelection
 *
 *   brief             : This is used to set device selection
 *
 *   param[in]         : BOOLEAN select_flag
 *
 *  \param[out]        : none
 *
 *  \return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiSetDeviceSelection(BOOLEAN select_flag);

/******************************************************************************
 *   Function Name     : WifiGetDeviceSelection
 *
 *   brief             : This is used to get device selection
 *
 *   param[in]         : BOOLEAN *select_flag
 *
 *  \param[out]        : none
 *
 *  \return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiGetDeviceSelection(BOOLEAN *select_flag);


/******************************************************************************
 *   Function Name     : WifiIsThisWifiDevice
 *
 *   brief             : This is used to set device selection
 *
 *   param[in]         : UBYTE *interface_name
 *                       BOOLEAN *is_this_wifi
 *
 *  \param[out]        : none
 *
 *  \return            : STATUS
 *                       OK/NOT_OK
 *
 ******************************************************************************/
STATUS WifiIsThisWifiDevice(UBYTE *interface_name, BOOLEAN *is_this_wifi);


/******************************************************************************
 *   Function Name     : WifiIsThisWifiDevice
 *
 *   brief             : This is used to reset the global configuratin data 
 *				device_type and device_state
 *
 *   param[in]         : UBYTE device_handle 
 *
 *  \param[out]        : none
 *
 *  \return            : void
 *
 ******************************************************************************/
#ifdef WIFI_DEFER_RESET
void WifiResetParam(UBYTE device_number);
#endif

#endif /* TR_WIFIDEV_H */

