/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name                  :  osw_ether.h
*  Author                      :  
*  Originated                 :  1/July/2009
*
******************************************************************************/
/*
CQ=>ULive00664091 - GET CR#52: Cable STBs working behind 3rd party IP Routers - Merge all ER40 changes into the ER41 code base - v1.26 
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00979419-Implementation of USB Serial Modem feature support in SHIM -v2.48
*/

#ifndef _OSW_ETHER_H
#define _OSW_ETHER_H

#include "osw_iface.h"

/* This is normally defined in shim_ip_fe.h. Buf if core includes this file, then MAX_INTERFACE_NAME_LEN will
 * not be defined. Hence defining if not defined already */
#ifndef MAX_INTERFACE_NAME_LEN 
#define MAX_INTERFACE_NAME_LEN 6
#endif

#define OSW_ETH_INTERFACE_NAME "eth"

/* OSW_NETWORK_DEV_TYPE  enum */
typedef enum
{
     ETHERNET_DEVICE = 0,
     WIFI_DEVICE,
     USB_DEVICE
} OSW_NETWORK_DEV_TYPE;

typedef enum
{
     MEDIA_CARRIER_DETECTED=0,
     MEDIA_CARRIER_NOT_DETECTED
}OSW_CARRIER_STATUS;

typedef char OSWIfName[MAX_INTERFACE_NAME_LEN];

typedef struct 
{
     OSWIfName interfaceName;
     OSW_CARRIER_STATUS carrierStatus;
}OSW_NETWORK_DEVICE_STATUS;

OSW_STATUS OSWGetNetworkIfaceName(OSW_NETWORK_DEV_TYPE interface_name , unsigned int port, OSWIfName ifName);
OSW_STATUS OSWEnableNetworkDeviceMonitoring(OSWIfName ifName);
OSW_STATUS OSWDisableNetworkDeviceMonitoring(OSWIfName ifName);

#endif
