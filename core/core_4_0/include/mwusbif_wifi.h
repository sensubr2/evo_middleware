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
*  Task/Module Name    :  
*  File Name           :  mwusbif_wifi.h
*  Author              :  Goutam Hegde
*  Originated          :  13/12/2011
*
*  Description         :  
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   Goutam  $$Date:   Dec 13 2011 14:39:28  $
******************************************************************************/

#ifndef MW_USBIF_WIFI_H
#define MW_USBIF_WIFI_H

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetDeviceCapability
 *  Description   : Get Device capabilities of wifi device
 *  Input Params  : UBYTE* wifi_name
 *  Output Params : WIFI_DEVICE_CAPS *wifi_capabilities
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetDeviceCapability(UBYTE *wifi_name, WIFI_DEVICE_CAPS *wifi_capabilities);

/******************************************************************************
 *   Function Name : MHCMWIF_WifiGetNumScanResultEntries
 *   Description   : used to Get number of scan results entries
 *   Input Params  : UBYTE *wifi_name
 *   Output Params : ULONG *num_scan_entries
 *                   pointer to num_scan_entries.
 *   Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetNumScanResultEntries(UBYTE *wifi_name, ULONG *num_scan_entries);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetScanResults
 *  Description   : used to Get scan result information
 *  Input Params  : UBYTE *wifi_name
 *                  ULONG ap_info_index
 *  Output Params : WIFI_SCAN_INFO_EX *scan_informations
 *                  pointer to scan_info. In which scan info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetScanResults(UBYTE *wifi_name, ULONG ap_info_index, WIFI_AP_SCAN_INFO_EX *scan_informations);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetApInfo
 *  Description   : used to Get Access point information
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *mac_addr
 *  Output Params : WIFI_AP_INFO_EX *ap_info
 *                  pointer to ap_info. In which Aceess Point info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetApInfo(UBYTE *wifi_name, UBYTE *mac_addr, WIFI_AP_INFO_EX *ap_info);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetWpsCredentials
 *  Description   : used to Get WPS Credential information
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_AP_CREDENTIALS *credentials
 *                  pointer to credentials In which credential info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetWpsCredentials(UBYTE *wifi_name, WIFI_AP_CREDENTIALS *credentials);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGenerateWpsDevicePwd
 *  Description   : used to Get WPS genearte password
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : UBYTE *device_pwd
 *                  pointer to device_pwd to which device_pwd will be copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGenerateWpsDevicePwd(UBYTE *wifi_name, UBYTE *device_pwd);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetConnectedAccessPointInfo
 *  Description   : used to Get connected AP MAC addr and SSID
 *                  After connection is established, detail information about 
 *                  the access point (Ex : Signal strength), shall be retrieved by 
 *                  using MAC address. However in case of Manual method, MAC address 
 *                  is not mandatory parameter only SSID is enough. Since SSID is 
 *                  not a unique identifier, it is not possible get Access point 
 *                  information with SSID. This API gets MAC address and SSID of 
 *                  the connected AP
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_AP *connected_ap
 *                  pointer to which AP MAC addr and SSID will be copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetConnectedAccessPointInfo(UBYTE *wifi_name, WIFI_AP *connected_ap);

/* ULive01298071 */
/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetSignalStrengthOfConnectedAccessPoint
 *  Description   : Used to Get the signal strength of the connected access
 *                  point.
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : UBYTE *signal_strength
 *                  pointer to which signal strength will get copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetSignalStrengthOfConnectedAccessPoint(
                         UBYTE *wifi_name,
                         UBYTE *signal_strength);
/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiScanRequest
 *  Description   : used to start the scan process
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE band
 *                  UBYTE device_number
 *                  WIFI_SCAN_REQ_INFO *scan_request_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiScanRequest(UBYTE *wifi_name, UBYTE device_number, WIFI_SCAN_REQ_INFO *scan_request_info);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiConnectAp
 *  Description   : used to the process of connect
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_CONNECTION_INFO *connection_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiConnectAp(UBYTE *wifi_name, UBYTE device_number, WIFI_CONNECTION_INFO *connection_info);


#ifdef FEATURE_WIFI_AP_SUPPORT
/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiConfigureAP
 *  Description   : used to the process of Wifi AP config
 *  Input Params  : 
 *                  UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_AP_CONFIG_PARAMS *wifi_ap_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                      OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiConfigureAP(UBYTE *wifi_name, UBYTE device_number, WIFI_AP_CONFIG_PARAMS *wifi_ap_config);

#endif


/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiStartWpsRegistration
 *  Description   : used to start wps registration
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_WPS_REGISTER_INFO *register_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiStartWpsRegistration(UBYTE *wifi_name, UBYTE device_number, WIFI_WPS_REGISTER_INFO *register_info);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiCancelWpsRegistration
 *  Description   : Cancel WPS registration
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiCancelWpsRegistration(UBYTE *wifi_name);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiSetPowerControl
 *  Description   : set power control
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiSetPowerControl(UBYTE *wifi_name, UBYTE *power_state);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiConfigureInterface
 *  Description   : Configure interface
 *  Input Params  : UBYTE *wifi_name
 *                  WIFI_INTERFACE_CONFIG *interface_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiConfigureInterface(UBYTE *wifi_name, WIFI_INTERFACE_CONFIG *interface_config);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiConfigureInterfaceEx
 *  Description   : Configure interface and set mesh roaming state
 *  Input Params  : UBYTE *wifi_name
 *                  WIFI_INTERFACE_CONFIG *interface_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiConfigureInterfaceEx(UBYTE *wifi_name, WIFI_INTERFACE_CONFIG_EX *interface_config_ex);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiAbortScanRequest
 *  Description   : Abort scan request
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiAbortScanRequest(UBYTE *wifi_name);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiDisconnectAp
 *  Description   : Disconnect from AP
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiDisconnectAp(UBYTE *wifi_name);

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiCancelWpsRegistration
 *  Description   : Cancel WPS registration
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiCancelWpsRegistration(UBYTE *wifi_name);

#ifdef WIFI_DEFER_RESET
/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiResetParam
 *  Description   : Reset the Global PNPdevice Information (bus_type and
		    device state attributes)  
 *  Input Params  : UBYTE device_number 
 *  Output Params : none
 *  Changes       :
 *  Returns       : none 
 *
 ******************************************************************************/
void MHCMWIF_WifiResetParam(UBYTE device_number);

#endif

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetAPBandInfo
 *  Description   : Fetches the AP operating band freq from driver (2.4/5Ghz) 
 *  Input Params  : UBYTE* wifi_name - name of the wifi interface
 *                  UBYTE *mac_addr - Mac address of the AP
 *  Output Params : UBYTE *wifi_band_info - Band information of AP (0 -> 2.4 Ghz)
 *                  (1 -> 5 Ghz)
 *  Changes       :
 *  Returns       : none 
 *
 ******************************************************************************/

STATUS MHCMWIF_WifiGetAPBandInfo(UBYTE *wifi_name,UBYTE *mac_addr, UBYTE *wifi_band_info);

#endif

