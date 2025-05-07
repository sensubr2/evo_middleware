/*****************************************************************************
*  Copyright (c) 2002 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core Phase 3.5
*  Task/Module Name    :    httpc
*  File Name           :    httpip.h
*  Author              :    R.Mckee
*  Creation Date       :    20/11/2002
*
*  Description         :    HTTP IP interface function prototypes.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   MCKEER  $$Date:   Nov 26 2002 11:21:24  $
*
******************************************************************************/

#ifndef HTTPIP_H_INCLUDED
#define HTTPIP_H_INCLUDED

#include <string.h>
#include <ctype.h>

#include "type.h"
#include "device.h"

#include "apitype.h"
#include "ucos.h"
#include "coretask.h"
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#include "apirtc.h"
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#include "ofs.h"
#include "ofsevent.h"   /* HTTP/OFS events & payloads */
#include "rtc.h"        /*Real Time Clock function prototypes and definitions */
#include "httpcevt.h"   /* HTTPC events & payloads */
#include "apisvm.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "ipevent.h"

#include "netutils.h"   /*For UPdating IF status when we are connected behind cable modem*/

typedef struct http_comm_link_param
{
    HTTPFNCLBK          client_id;
    IP_IF_TYPE          ip_iface;
    MODEM_CONNECTION    conn_status;
}HTTP_COMM_LINK_PARAM;

/* CQ 1115232 - Added USB ACM device support */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined (ENABLE_WIFI_SUPPORT)
void StorePnPNetworkDeviceInfo(IP_PL_PNP_DEVICE_INFO * pnp_dev_info);
void UpdateUSBCDCECMDeviceStatus(IP_PL_PNP_DEVICE_INFO * pnp_dev_info);
void UpdateUSBCDCACMDeviceStatus(IP_PL_PNP_DEVICE_INFO * pnp_dev_info);
void UpdateEthernetDeviceStatus(IP_PL_PNP_DEVICE_INFO * pnp_dev_info);
extern void GetCurrentInterfaceUsed(IP_INTERFACE_USED *currentInterface);
extern STATUS HandlePnPDeviceCarrierStatus(NW_DEVICE_CARRIER_STATUS carrier_status, UBYTE *interfaceName);
extern BOOLEAN IsEthernetInterfaceConfigured(void);
#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT*/

extern void ActionHttpOpen(HTTP_PL_OPEN_COMM_LINK *payload);
extern void ActionHttpOpenEx(HTTP_PL_OPEN_COMM_LINK *payload);
extern void ActionHttpClose(HTTP_PL_CLOSE_COMM_LINK *payload);
extern void ActionHttpConfigReturnPath(HTTP_PL_RETURN_PATH_CONFIGURATION *payload);
extern void ActionIpInterfaceStatus(IP_PL_INTERFACE_STATUS *payload);
extern void ActionRetriggerIPAcquisition(OS_EVENT *mailbox, USHORT mailbox_count);
extern void ActionHttpUpdateEthernetDhcpStatus(IP_PL_ETHERNET_DHCP_STATUS_UPDATE *payload);
BOOLEAN IsIpAvailable(void);
void ActionCommLinkStatus(HTTP_COMM_LINK_PARAM *comm_link);

/* CQ 1115232 - Added USB ACM device support */
#if defined(ENABLE_USB_ETHERNET_SUtrecksockePPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI)
void ActionHttpUpdatePnPDeviceCarrierStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload);
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI  || ENABLE_JUNGO_USB_SUPPORT */

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
void ActionHttpUpdatePnPNetworkDevice(IP_PL_PNP_DEVICE_INFO *pnpDevInfo);
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI  || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT*/
#endif /* HTTPIP_H_INCLUDED */

