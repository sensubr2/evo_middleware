/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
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
*  File Name           :  wifi_device.h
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

#ifndef WIFI_DEVICE_HEADER
#define WIFI_DEVICE_HEADER

#define WIFI_SCAN_ALL_BAND_VALUE 0x00


/******************************************************************************
 *
 *  Function Name : wifiGetDeviceCapability
 *  Description   : Get wifi device capabilities corresponds to device name given
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_DEVICE_CAPS *wifi_capabilities
 *                  pointer to structure in which pnp_wifi_dev_caps info will be
 *                  filled.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetDeviceCapability(UBYTE *wifi_name, WIFI_DEVICE_CAPS *wifi_capabilities);

/******************************************************************************
 *
 *  Function Name : wifiGetNumScanResultEntries
 *  Description   : used to Get number of scan results entries
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : ULONG *num_scan_entries
 *                  pointer to num_scan_entries.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetNumScanResultEntries(UBYTE *wifi_name, ULONG *num_scan_entries);

/******************************************************************************
 *
 *  Function Name : wifiGetScanResults
 *  Description   : used to Get scan result information
 *  Input Params  : UBYTE *wifi_name
 *                  ULONG ap_info_index
 *  Output Params : WIFI_SCAN_INFO_EX *scan_informations
 *                  pointer to scan_info. In which scan info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetScanResults(UBYTE *wifi_name, ULONG ap_info_index, WIFI_AP_SCAN_INFO_EX *scan_informations);

/******************************************************************************
 *
 *  Function Name : wifiGetApInfo
 *  Description   : used to Get Access point information
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *mac_addr
 *  Output Params : WIFI_AP_INFO_EX *ap_info
 *                  pointer to ap_info. In which Aceess Point info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetApInfo(UBYTE *wifi_name, UBYTE *mac_addr, WIFI_AP_INFO_EX *ap_info);

/******************************************************************************
 *
 *  Function Name : wifiGetWpsCredentials
 *  Description   : used to Get WPS Credential information
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_AP_CREDENTIALS *credentials
 *                  pointer to credentials In which credential info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetWpsCredentials(UBYTE *wifi_name, WIFI_AP_CREDENTIALS *credentials);

/******************************************************************************
 *
 *  Function Name : wifiGenerateWpsDevicePwd
 *  Description   : used to Get WPS genearte password
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : UBYTE *device_pwd
 *                  pointer to device_pwd to which device_pwd will be copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGenerateWpsDevicePwd(UBYTE *wifi_name, UBYTE *device_pwd);

/******************************************************************************
 *
 *  Function Name : wifiGetConnectedAccessPointInfo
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
STATUS wifiGetConnectedAccessPointInfo(UBYTE *wifi_name, WIFI_AP *connected_ap);

/******************************************************************************
 *
 *  Function Name : wifiGetConnectedAccessPointInfoEx
 *  Description   : used to Get connected AP's all details
 *                  After connection is established, detail information about
 *                  the access point (Ex : Signal strength, Frequncy band), shall be
 *                  retrieved by without passing MAC address as input. This API will be
 *                  useful when MESH roaming is enabled and wifi diagonstics needs to be
 *                  shown with current AP details properly.
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_CONNECTION_INFO_EX *connected_ap_ex
 *                  pointer to which all AP info will be copied.
 *  Changes       :s
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetConnectedAccessPointInfoEx(UBYTE *wifi_name, WIFI_CONNECTION_INFO_EX *connected_ap_ex);

/* ULive01298071 */
/******************************************************************************
 *
 *  Function Name : wifiGetSignalStrengthOfConnectedAccessPoint
 *  Description   : Used to get the signal strength of the connected access point.
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : UBYTE *signal_strength
 *                  pointer to which signal strength value get copy.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetSignalStrengthOfConnectedAccessPoint(
                          UBYTE *wifi_name, UBYTE *signal_strength);
/******************************************************************************
 *
 *  Function Name : wifiScanRequest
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
STATUS wifiScanRequest(UBYTE *wifi_name, UBYTE device_number, WIFI_SCAN_REQ_INFO *scan_request_info);

/******************************************************************************
 *
 *  Function Name : wifiConnectAp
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
STATUS wifiConnectAp(UBYTE *wifi_name, UBYTE device_number, WIFI_CONNECTION_INFO *connection_info);

#ifdef FEATURE_WIFI_AP_SUPPORT

/******************************************************************************
 *
 *  Function Name : wifiConfigureAP
 *  Description   : used to cpnfigure Wifi AP
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_AP_CONFIG_PARAMS *wifi_ap_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiConfigureAP(UBYTE *wifi_name, UBYTE device_number, WIFI_AP_CONFIG_PARAMS *wifi_ap_config);
#endif


/******************************************************************************
 *
 *  Function Name : wifiStartWpsRegistration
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
STATUS wifiStartWpsRegistration(UBYTE *wifi_name, UBYTE device_number, WIFI_WPS_REGISTER_INFO *register_info);

/******************************************************************************
 *
 *  Function Name : wifiSetPowerControl
 *  Description   : set power control
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *power_state
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiSetPowerControl(UBYTE *wifi_name, UBYTE *power_state);

/******************************************************************************
 *
 *  Function Name : wifiConfigureInterface
 *  Description   : Configure interface
 *  Input Params  : UBYTE *wifi_name
 *                  WIFI_INTERFACE_CONFIG *interface_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiConfigureInterface(UBYTE *wifi_name, WIFI_INTERFACE_CONFIG *interface_config);

/******************************************************************************
 *
 *  Function Name : wifiConfigureInterfaceEx
 *  Description   : Configure interface and set Mesh roaming state
 *  Input Params  : UBYTE *wifi_name
 *                  WIFI_INTERFACE_CONFIG_EX *interface_config_ex
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiConfigureInterfaceEx(UBYTE *wifi_name, WIFI_INTERFACE_CONFIG_EX *interface_config_ex);

/******************************************************************************
 *
 *  Function Name : wifiAbortScanRequest
 *  Description   : Abort scan request
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiAbortScanRequest(UBYTE *wifi_name);

/******************************************************************************
 *
 *  Function Name : wifiDisconnectAp
 *  Description   : Disconnect from AP
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiDisconnectAp(UBYTE *wifi_name);

/******************************************************************************
 *
 *  Function Name : wifiCancelWpsRegistration
 *  Description   : Cancel WPS registration
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiCancelWpsRegistration(UBYTE *wifi_name);

#ifdef WIFI_DEFER_RESET
/******************************************************************************
 *
 *  Function Name : WifiResetParams 
 *  Description   : Reset the PNP Device global information(bus type & device state) 
 *  Input Params  : UBYTE device_number
 *  Output Params : none
 *  Changes       :
 *  Returns       : none 
 *
 ******************************************************************************/
void WifiResetParams(UBYTE device_number);
#endif

/******************************************************************************
 *
 *  Function Name : wifiGetAPBandInfo
 *  Description   : used to Get Access point band information
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *mac_addr
 *  Output Params : UBYTE *ap_band_info
 *                  pointer to where AP bandinfo will be stored.
 *                  (0 --> 2.4 Ghz)  (1 --> 5 Ghz)
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS wifiGetAPBandInfo(UBYTE *wifi_name, UBYTE *mac_addr, UBYTE *ap_band_info);

#endif /*wifi_device_header*/

