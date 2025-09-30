
/*Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

    

/*
Panorama API parameter list file
*/

#ifndef PAN_PARAMS_H
#define PAN_PARAMS_H

#include "panmw_common.h"

/* param naming conventions
PAN_PARAM_<I|U|B|S|I64|D>_<param_name>
param_name will optionally have 'i's for indicating indexes required for getting the param
*/

/* Decription: Device model and version */
#define PAN_PARAM_S_INFO_HW_VERSION                                              ((PAN_PARAM)1U)

/* Decription: Device manufacturer */
#define PAN_PARAM_S_INFO_MANUFACTURER                                            ((PAN_PARAM)2U)

/* Decription: Unique identifier of manufacturer */
#define PAN_PARAM_S_INFO_MANUFACTURER_OUI                                        ((PAN_PARAM)3U)

/* Decription: Device Product Class */
#define PAN_PARAM_S_INFO_PRODUCT_CLASS                                           ((PAN_PARAM)4U)

/* Decription: Device unique identifier */
#define PAN_PARAM_S_INFO_SERIAL_NUMBER                                           ((PAN_PARAM)5U)

/* Decription: Device software version */
#define PAN_PARAM_S_INFO_SW_VERSION                                              ((PAN_PARAM)6U)

/* Decription:  */
#define PAN_PARAM_S_X_NDS_COM_APPVERSION                                         ((PAN_PARAM)7U)

/* Decription:  */
#define PAN_PARAM_S_X_NDS_COM_DRMVERSION                                         ((PAN_PARAM)8U)

/* Decription:  */
#define PAN_PARAM_S_X_NDS_COM_SDKVERSION                                         ((PAN_PARAM)9U)

/* Decription: 3G IP address */
#define PAN_PARAM_S_3G_IPADDRESS                                                 ((PAN_PARAM)10U)

/* Decription: Active IP Address used for connection */
#define PAN_PARAM_S_ACTIVE_LAN_IP                                                ((PAN_PARAM)11U)

/* Decription: Active IP Address used for connection */
#define PAN_PARAM_S_ACTIVE_MACADDRESS                                            ((PAN_PARAM)12U)

/* Decription: Wireless or 3G */
#define PAN_PARAM_S_IP_CONNECTION_TYPE                                           ((PAN_PARAM)13U)

/* Decription: Cursor ot touch oriented */
#define PAN_PARAM_S_SCREEN_INPUT_CAPABILITIES                                    ((PAN_PARAM)14U)

/* Decription: Screen orientation */
#define PAN_PARAM_S_SCREEN_ORIENTATION                                           ((PAN_PARAM)15U)

/* Decription: screen resolution */
#define PAN_PARAM_S_SCREEN_RESOLUTION                                            ((PAN_PARAM)16U)

/* Decription: Device processor type */
#define PAN_PARAM_S_SYSTEM_INFO_CPU                                              ((PAN_PARAM)17U)

/* Decription: Device operating System */
#define PAN_PARAM_S_SYSTEM_INFO_OS                                               ((PAN_PARAM)18U)

/* Decription: Account ID */
#define PAN_PARAM_S_USER_ACCOUNT_ID                                              ((PAN_PARAM)19U)

/* Decription: Demografic location */
#define PAN_PARAM_S_USER_LOCATION                                                ((PAN_PARAM)20U)

/* Decription: device ip connection speed */
#define PAN_PARAM_U_WLAN_CONNECTION_SPEED                                        ((PAN_PARAM)21U)

/* Decription: Type of encryption  */
#define PAN_PARAM_S_WLAN_ENCRYPTION                                              ((PAN_PARAM)22U)

/* Decription: WiFi IP address */
#define PAN_PARAM_S_WLAN_IPADDRESS                                               ((PAN_PARAM)23U)

/* Decription: WiFi MAC address */
#define PAN_PARAM_S_WLAN_MACADDRESS                                              ((PAN_PARAM)24U)

/* Decription:  */
#define PAN_PARAM_U_WLAN_SSID                                                    ((PAN_PARAM)25U)

/* Decription: WiFi signal strength */
#define PAN_PARAM_U_WLAN_SIGNAL_STRENGTH                                         ((PAN_PARAM)26U)

#define PAN_PARAM_S_EVENT_CODE													 ((PAN_PARAM)27U)
#define PAN_PARAM_S_EVENT_DESCRIPTION											 ((PAN_PARAM)28U)

#define PAN_PARAM_S_CONNECTION_TYPE                                              ((PAN_PARAM)29U)
#define PAN_PARAM_S_CONTENT_SOURCE                                               ((PAN_PARAM)30U)
#define PAN_PARAM_I_BITRATE                                                      ((PAN_PARAM)31U)
#define PAN_PARAM_I_BANDWIDTH                                                    ((PAN_PARAM)32U)
#define PAN_PARAM_I_BUFFER_DURATION                                              ((PAN_PARAM)33U)


#define PAN_SAMPLER_EVENT_LOG                                                    ((PANDB_Sampler)1U)
#define PAN_SAMPLER_PERFORMANCE_LOG                                              ((PANDB_Sampler)2U)

#endif /* PAN_PARAMS_H */
