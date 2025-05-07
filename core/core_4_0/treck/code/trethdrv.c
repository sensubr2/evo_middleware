/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : IP Device driver Layer
*  File Name           : trEthdrv.c
*  Author              : Felix J.
*  Originated          : 22 June 2005
*
*  Description         : Ethernet interface driver for treck.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.5  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:00:28  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdiether.h"
#ifdef STBS /*CQ1279810*/
#include "trsocket.h"
#endif
#ifdef CDI
#include "shimip.h"
#include "nwtype.h"
#include "nwapi.h"
#include "osw_iface.h"
#include "osw_ether.h"
#endif

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apixdbg.h"
#ifdef ENABLE_WIFI_SUPPORT
#include "apidev.h"
#endif /*ENABLE_WIFI_SUPPORT*/

/* Intermodule includes */
#include "coretask.h"
#include "ipevent.h"
#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
#include "usbdonglecnfg.h"
#endif
#include "ip_util.h"
#include "network_dev.h"
#include "dbm_if.h"
#include "coredbg.h"
#include "netutils.h"
#include "svmdiags.h"
#include "netdiags.h"
#include "enqutils.h"
#include "core_cfg.h"
#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#endif /*ENABLE_WIFI_SUPPORT*/
/* ULive01481062 */
#include "iface_config.h"

/* Intramodule includes */
#include "trsystem.h"
#ifndef STBS /*CQ1279810*/
#include "trsocket.h"
#endif
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"
#include "trdnscl.h"
#include "trdebug.h"
#ifdef DEBUG_OVER_IP_USED
#include "ipdebug.h"
#endif /* DEBUG_OVER_IP_USED */
/* ULive01481062 */
#include "trdhcp_config.h"

/* SELECT_NETWORK_DEVICE is enabled currently for GET HDPVR(CR52) where in user has the
    freedom to select the network interface to be used through EPG screens. In this case
    f_interface_name is updated in the API call APIOfsSelectNwDevAndPort() */
#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
static BOOLEAN f_iface_select_flag = FALSE;
static UBYTE f_interface_name[MAX_IFACE_NAME_LENGTH] = {0};
#else
static UBYTE f_interface_name[MAX_IFACE_NAME_LENGTH] = DEFAULT_ETHERNET_INTERFACE;
#endif /* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH) */

#ifndef CORE_IP_TRECK_DHCP_TIMEOUT
#define CORE_IP_TRECK_DHCP_TIMEOUT (300)
#endif /* CORE_IP_TRECK_DHCP_TIMEOUT */


#define TEN_MS 1
#define ONE_SECOND (TEN_MS * 100)

#define ETHER_MIN_PACKET_SIZE  40

/* Send & Recieve Buffers */
#define NUM_FULL_ETH_RECV_BUF   96
#define NUM_SMALL_ETH_RECV_BUF  32
#define ETH_SMALL_BUFFER_SIZE   256

/* 4 bytes of trailer included for CRC
    NOTE !!! - EthernetSend doesn't work without this.. */
#define ETHERNET_SEND_TRAILER_SIZE 4

typedef enum _dhcppendstatus
{
 DHCP_HAS_NOT_PENDED = 0,
 DHCP_HAS_PENDED
}DHCP_PEND_STATUS;

typedef struct eth_info
{
  ETH_OPERATIONAL_STATUS   oper_state;    /* operational state */
  UBYTE        mac_addr[TM_ETHERNET_PHY_ADDR_LEN];
  USHORT       q_depth;   /* Driver Packet Queue depth */
  USHORT       mtu;
}ETH_INFO;

STATUS GetEthernetMacAddress(UBYTE *ethernet_mac_address);
#if (defined (OCT_USED) || defined (OIG_USED))
extern void CoreGetOOBCfgParams(OOB_CONFIG_PARAM *oct_region_info);
#endif /* (defined (OCT_USED) || defined (OIG_USED)) */

NW_DEV_TYPE GetNWDevTypeFromInterfaceName(void);
STATUS OpenEthernet(BOOLEAN dhcp_enable);
static STATUS InitialiseEthernet(void);
BOOLEAN IsEthernetInterfaceOpen(void);
STATUS CloseEthernet(BOOLEAN forced_close);
void HandleHdiEvEthernetStatus(HDI_PL_ETHERNET_STATUS *payload);
void HandleIpEvEnDataSent(IP_PL_EN_DATA_SENT *payload);
void HandleIpEvEnDataReceived(IP_PL_EN_DATA_RECEIVED *payload);
USHORT GetEthernetInterfaceStatus(void);

static ETH_INFO eth_info = {UNKNOWN,"",0,0};
static ttUserInterface ether_if_handle = NULL;
static ttUserLinkLayer ether_link_layer = NULL;
static BOOLEAN f_initialisation = TRUE,
               ether_if_config = FALSE,    /* CQ 975389 */
               ether_if_open = FALSE,
               f_ether_initialised = FALSE;

static OS_EVENT *dhcp_notify_sem = NULL;
static OS_EVENT *tx_ready = NULL;

#ifdef TRECK_DHCP_CLIENT_CDI
static BOOLEAN route_added = FALSE;
#endif /* TRECK_DHCP_CLIENT_CDI */

#ifdef ENABLE_DYNAMIC_RETURNPATH
static STATUS ReInitializeEthernet(void);
#endif /* ENABLE_DYNAMIC_RETURNPATH */

/* CQ 1115232 - Added USB ACM device support */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
static ttUserInterface nw_device_handle = NULL;
static ttUserLinkLayer device_link_layer = NULL;
static BOOLEAN nw_device_open = FALSE,
               f_nw_device_initialised = FALSE;
static OS_EVENT *dev_dhcp_notify_sem = NULL;
static DHCP_PEND_STATUS dev_dhcp_pend_status = DHCP_HAS_NOT_PENDED;
static ETH_OPERATIONAL_STATUS f_nw_device_carrier_status = OFF;
static BOOLEAN pnp_dev_route_added = FALSE;
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT */

static DHCP_PEND_STATUS dhcp_pend_status = DHCP_HAS_NOT_PENDED;

static BOOLEAN is_cm_interface = TRUE;

static LONG EthernetDrvOpen(ttUserInterface if_handle);
static LONG EthernetDrvClose(ttUserInterface if_handle);
static LONG EthernetDrvSend(ttUserInterface if_handle,
                            BYTE TM_FAR *   pdata,
                            LONG            data_len,
                            LONG            flag);
static LONG EthernetDrvRecv(ttUserInterface         if_handle,
                            BYTE TM_FAR *  TM_FAR * pdata,
                            LONG TM_FAR *           data_len,
                            ttUserBufferPtr         pbuff_handle);
static LONG EthernetDrvIoctl(ttUserInterface if_handle,
                             LONG flag,
                             void TM_FAR *poptions,
                             LONG option_len);
LONG EthernetGetPhyAddr(ttUserInterface if_handle,
                        BYTE TM_FAR *   phy_addr);
static void DHCPNotifyCB(ttUserInterface if_handle, LONG err_code);

/* CQ982191 */
#ifdef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
/* CQ899404 */
static void Update_CM_Interface_State(void);
#endif /* CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP */

static void RestoreTxSemCount(void);
static void GenEthDataSentEv(UBYTE *buffer);
static USHORT GetPktDataLength(ttUserInterface if_handle);

void SetEthernetInterfaceOpenStatus(BOOLEAN value);
static LONG CalculateNumberOfOnes(LONG number);

#ifdef TRECK_DHCP_CLIENT_CDI
static STATUS AddBroadCastEntry(NW_IFACE_NAME iface_name);
static STATUS AddIPInformation(LONG my_ip_addr, LONG ip_netmask, NW_IFACE_NAME iface_name);

#if ((defined (DISABLE_TRECK_DNS_CLIENT)) || (defined(UPDATE_DNS_INFO_IN_LINUX_CONFIG)))
static STATUS AddDnsInformation(LONG ip_dns_addr_1, LONG ip_dns_addr_2);
#endif
static STATUS AddDefaultGateway(LONG ip_gateway, NW_IFACE_NAME iface_name);
#endif /* TRECK_DHCP_CLIENT_CDI */

#if (defined (CDI) && !defined (TRECK_DHCP_CLIENT_CDI))
static STATUS ConfigEthOSDhcp();
#endif

#if ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI)))
static STATUS ConfigEthTreckDhcp(void);
static STATUS ConfigEthStaticIP(void);

static void PrepareIPInfo(void);
static ULONG ConfigureTreckStackDHCPAndTrigger(void);
static ETH_OPERATIONAL_STATUS GetCableConnectivityStatus(void);
#endif /* ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI))) */

/* ULive01468488 */
ETH_OPERATIONAL_STATUS GetInterfaceStatus(void);

#ifndef CDI
void HandleHdiEvEthernetStatus(HDI_PL_ETHERNET_STATUS *payload);
#else
void HandleIPNwDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload);
void HandleRetriggerIPAcquisition(void);
#endif

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
USHORT GetPnPNetworkDeviceCarrierStatus(void);
void SetPnPNetworkDeviceCarrierStatus(NW_DEVICE_CARRIER_STATUS carrier_status);
STATUS HandlePnPDeviceCarrierStatus(NW_DEVICE_CARRIER_STATUS carrier_status, UBYTE *interfaceName);
STATUS OpenNetworkDevice(BOOLEAN dhcp_enable, UBYTE *interface_name);
STATUS CloseNetworkDevice(UBYTE *interfaceName);
STATUS InitialiseNetworkDevice(UBYTE *interfaceName);
static LONG PnPNetworkDeviceOpen(ttUserInterface if_handle);
static LONG PnPNetworkDeviceClose(ttUserInterface if_handle);
static LONG PnPNetworkDeviceSend(ttUserInterface if_handle,
                                 BYTE TM_FAR *pdata,
                                 LONG data_len,
                                 LONG flag);
static LONG PnPNetworkDeviceRecv(ttUserInterface if_handle,
                                 BYTE TM_FAR *  TM_FAR *pdata,
                                 LONG TM_FAR *data_len,
                                 ttUserBufferPtr pbuff_handle);
void SetPnPNetworkDeviceOpenStatus(BOOLEAN value);
extern void SetCurrentInterfaceUsed(IP_INTERFACE_USED currentInterface);
extern STATUS PnPNetworkDevice_GetInfoBySubDevType(PNP_NETWORK_DEVICE_INFO **pnp_network_dev_info,
                                      PNP_NW_SUB_DEV_TYPE sub_device_type);
extern void GetCurrentInterfaceUsed(IP_INTERFACE_USED *ipInterfaceUsed);
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT */
/* ULive01473062 */
static void PostDHCPSuccessStatus() ;

/******************************************************************************
 *
 *  Function Name : GetEthInitialisedStatus
 *  Description   : This is used to get the ethernet initialisation status
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN GetEthInitialisedStatus(void)
{
    TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEthInitialisedStatus",
               "f_ether_initialised = %d", f_ether_initialised));

    return f_ether_initialised;
}

/******************************************************************************
 *
 *  Function Name : SetEthDeviceStatus
 *  Description   : This is used to set the ethernet device operation status
 *
 *  Input Params  : eth_op_status - ethernet device operation status
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetEthDeviceStatus(ETH_OPERATIONAL_STATUS  eth_op_status)
{
    eth_info.oper_state = eth_op_status;
}

/******************************************************************************
 *
 *  Function Name : GetEthDeviceStatusInfo
 *  Description   : This is used to get the ethernet operation status
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : ETH_OPERATIONAL_STATUS
 *
 ******************************************************************************/
ETH_OPERATIONAL_STATUS GetEthDeviceStatusInfo(void)
{
    return eth_info.oper_state;
}

#ifdef ENABLE_DYNAMIC_RETURNPATH
/******************************************************************************
 *
 *  Function Name : ReInitializeEthernet
 *  Description   : This is used to reinit the ethernet interface.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : STATUS - OK/NOT_OK
 *
 ******************************************************************************/
static STATUS ReInitializeEthernet(void)
{
    HDI_STATUS hdi_status;
    STATUS status = NOT_OK;
    ULONG error_code = TM_ENOERROR;
#ifdef TRECK_DHCP_CLIENT_CDI
    NW_HW_ADDR hw_address;
#ifdef CORE_CONFIG_INTERNAL_CABLE_MODEM
    NW_IFACE_INFO iface_info = {0, 0xffffffff, 0xffffffff};
#endif
#endif
#ifdef ENABLE_WIFI_SUPPORT
    BOOLEAN is_this_wifi = FALSE;
#endif /*ENABLE_WIFI_SUPPORT*/

    TRECK_MSG((CORE_SEVERITY_ENTRY,
               INS_FILE_LINE,
               "ReInitializeEthernet",
               "start"));
    do
    {
        if ((NULL == ether_link_layer) && (NULL == (ether_link_layer = tfUseEthernet())))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ReInitialiseEthernet",
                               "tfUseEthernet() failure "));
            break;
        }

        if (NULL == ether_if_handle)
        {
            ether_if_handle = tfAddInterface((char *)f_interface_name,
                                                 ether_link_layer,
                                                 (ttDevOpenCloseFuncPtr)EthernetDrvOpen,
                                                 (ttDevOpenCloseFuncPtr)EthernetDrvClose,
                                                 (ttDevSendFuncPtr)EthernetDrvSend,
                                                 (ttDevRecvFuncPtr)EthernetDrvRecv,
                                                  NULL,
                                                 (ttDevIoctlFuncPtr)EthernetDrvIoctl,
                                                 (ttDevGetPhysAddrFuncPtr)EthernetGetPhyAddr,
                                                 (int *)&error_code);

            if((error_code != TM_ENOERROR) && (error_code != TM_EALREADY))
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "ReInitializeEthernet",
                                   "tfAddInterface() failure - %u",
                                   error_code));
                break;
            }
        }
        else
        {
            /* Just update the interface name. */
            tfUpdateInterface(ether_if_handle, f_interface_name, (int *)&error_code);

            if((error_code != TM_ENOERROR) && (error_code != TM_EALREADY))
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ReInitializeEthernet",
                           "tfUpdateInterface() failure - %u",
                           error_code));
                break;
            }
        }

#ifdef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
          if(0 == strcmp((char *)CABLE_MODEM_IFACE_NAME, f_interface_name))
         {
             NWSetCurrentIface(NW_IFACE_CM);
         }
#endif /* CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP */

#ifdef ENABLE_WIFI_SUPPORT
        status = WifiIsThisWifiDevice(f_interface_name, &is_this_wifi);
        if(OK != status)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReInitializeEthernet",
                    "WifiIsThisWifiDevice is failed = %d",status));
            break;
        }
        if(TRUE == is_this_wifi)
        {
            /* OSWEnableNetworkDeviceMonitoring() is not required for WIFI */
            hdi_status = OK;
        }
        else
#endif /*ENABLE_WIFI_SUPPORT*/
        {
            hdi_status = (OSW_STATUS)OSWEnableNetworkDeviceMonitoring(f_interface_name);
        }

        if(hdi_status != OK)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ReInitializeEthernet",
                                "HDIEthernetInitialise failure "));

            /* Here if hdi_status is not equal to OK means lower layer is
             * failed to monitor for ETH status. So Core assumes that ethernet
             * is in OFF state
             */
            SetEthDeviceStatus(OFF);
            SetCurrentInterfaceType(IP_IF_INVALID);
            break;
        }

#ifdef TRECK_DHCP_CLIENT_CDI
        if(NWS_OK != NWGetIfaceHWAddr(f_interface_name, &hw_address))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ReInitializeEthernet",
                                "Unable to obtain MAC address"));
            break;
        }
        /* Time being - setting a dummy MAC address.
           This is not supposed to be used by TRECK anyways */
        eth_info.mac_addr[0] = hw_address.address.ethernet[0];
        eth_info.mac_addr[1] = hw_address.address.ethernet[1];
        eth_info.mac_addr[2] = hw_address.address.ethernet[2];
        eth_info.mac_addr[3] = hw_address.address.ethernet[3];
        eth_info.mac_addr[4] = hw_address.address.ethernet[4];
        eth_info.mac_addr[5] = hw_address.address.ethernet[5];

#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG
    /*
        New ip helper in linux doesnt give all the route entries
        this is just added so that we have atleast one default
        entry in the routing table and next call to
        AddDefaultGateway() doesnt fail.
    */
        if (FALSE == route_added)
        {
#ifndef CORE_CONFIG_INTERNAL_CABLE_MODEM
            /* We need to initialize the box with ip 0 before setting broadcast route */
            AddIPInformation(0x0, 0, f_interface_name);
            AddBroadCastEntry(f_interface_name);

#else /*CORE_CONFIG_INTERNAL_CABLE_MODEM */
            if(OK != NWSetInterfaceInfo(f_interface_name, &iface_info))
            {
                TRECK_MSG((CORE_SEVERITY_ENTRY,
                           INS_FILE_LINE,
                           "ReInitializeEthernet",
                           "NWSetInterfaceInfo() NOT OK"));
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ReInitializeEthernet",
                           "NWSetInterfaceInfo() OK"));
            }
#endif /*CORE_CONFIG_INTERNAL_CABLE_MODEM */
        }
#endif /* DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG */

        status = OK;

#else /*TRECK_DHCP_CLIENT_CDI*/

        status = OK;

#endif /* TRECK_DHCP_CLIENT_CDI */

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ReInitializeEthernet",
                           "MAC Address = 0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x",\
                            eth_info.mac_addr[0],\
                            eth_info.mac_addr[1],\
                            eth_info.mac_addr[2],\
                            eth_info.mac_addr[3],\
                            eth_info.mac_addr[4],\
                            eth_info.mac_addr[5]));

    }while(FALSE);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "ReInitializeEthernet",
                       "ret_val = %d",
                        status));

    return status;
}
#endif /* ENABLE_DYNAMIC_RETURNPATH */

static STATUS InitialiseEthernet(void)
{
    HDI_STATUS hdi_status;
    STATUS status = NOT_OK;
    ULONG error_code = TM_ENOERROR;
#ifdef TRECK_DHCP_CLIENT_CDI
    NW_HW_ADDR hw_address;
#ifdef CORE_CONFIG_INTERNAL_CABLE_MODEM
    NW_IFACE_INFO iface_info = {0, 0xffffffff, 0xffffffff};
#endif
#endif
#ifdef ENABLE_WIFI_SUPPORT
    BOOLEAN is_this_wifi = FALSE;
#endif /*ENABLE_WIFI_SUPPORT*/

    TRECK_MSG((CORE_SEVERITY_ENTRY,
               INS_FILE_LINE,
               "InitialiseEthernet",
               "start"));
    do
    {

        if(NULL != dhcp_notify_sem)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "InitialiseEthernet",
                               "Semaphore already created "));
            break;
        }

        if(NULL == (dhcp_notify_sem = OSSemCreate(0)))
        {
            TRECK_MSG((CORE_SEVERITY_CRITICAL,
                               INS_FILE_LINE,
                               "InitialiseEthernet",
                               "Semaphore creation error "));
            break;
        }

        if ((NULL == ether_link_layer) && (NULL == (ether_link_layer = tfUseEthernet())))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "InitialiseEthernet",
                               "tfUseEthernet() failure "));
            break;
        }

        if(NULL == ether_if_handle)
        {
            ether_if_handle = tfAddInterface((char *)f_interface_name,
                                                             ether_link_layer,
                                                             (ttDevOpenCloseFuncPtr)EthernetDrvOpen,
                                                             (ttDevOpenCloseFuncPtr)EthernetDrvClose,
                                                             (ttDevSendFuncPtr)EthernetDrvSend,
                                                             (ttDevRecvFuncPtr)EthernetDrvRecv,
                                                              NULL,
                                                             (ttDevIoctlFuncPtr)EthernetDrvIoctl,
                                                             (ttDevGetPhysAddrFuncPtr)EthernetGetPhyAddr,
                                                             (int *)&error_code);
        }

        if((error_code != TM_ENOERROR) && (error_code != TM_EALREADY))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "InitialiseEthernet",
                               "tfAddInterface() failure - %u",
                               error_code));
            break;
        }

#ifdef PROGRAM_MAC_ADDRESS
/* This piece of code is required for SkyLife only */
        extern HDI_STATUS HDIEthernetSetMacAddress(UBYTE *mac_address);

        /* 0x12, 0x16 used --- */
        UBYTE NewMacAddress[6] = {0x00, 0x08, 0xB9, 0x10, 0x00, 0x14};

        HDIEthernetSetMacAddress(NewMacAddress);
#endif /* PROGRAM_MAC_ADDRESS */

#ifndef CDI
        hdi_status = HDIEthernetInitialise(&eth_info.mac_addr[0]);
#else
/*CQ899404, if CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP is defined and
   f_interface_name is Cable Modem interface name then set the current iface as NW_IFACE_CM*/
#ifdef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
          if(0 == strcmp((char *)CABLE_MODEM_IFACE_NAME, f_interface_name))
         {
             NWSetCurrentIface(NW_IFACE_CM);
         }
#endif /* CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP */

#ifdef ENABLE_WIFI_SUPPORT
        status = WifiIsThisWifiDevice(f_interface_name, &is_this_wifi);
        if(OK != status)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitialiseEthernet",
                    "WifiIsThisWifiDevice is failed = %d",status));
            break;
        }
        if(TRUE == is_this_wifi)
        {
            /* OSWEnableNetworkDeviceMonitoring() is not required for WIFI */
            hdi_status = OK;
        }
        else
#endif /*ENABLE_WIFI_SUPPORT*/
        {
            hdi_status = (OSW_STATUS)OSWEnableNetworkDeviceMonitoring(f_interface_name);
        }
#endif
        if(hdi_status != OK)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "InitialiseEthernet",
                                "HDIEthernetInitialise failure "));

            /* Here if hdi_status is not equal to OK means lower layer is
             * failed to monitor for ETH status. So Core assumes that ethernet
             * is in OFF state
             */
            SetEthDeviceStatus(OFF);
            SetCurrentInterfaceType(IP_IF_INVALID);
            break;
        }

#ifdef TRECK_DHCP_CLIENT_CDI
        if(NWS_OK != NWGetIfaceHWAddr(f_interface_name, &hw_address))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "InitialiseEthernet",
                                "Unable to obtain MAC address"));
            break;
        }
        /* Time being - setting a dummy MAC address.
           This is not supposed to be used by TRECK anyways */
        eth_info.mac_addr[0] = hw_address.address.ethernet[0];
        eth_info.mac_addr[1] = hw_address.address.ethernet[1];
        eth_info.mac_addr[2] = hw_address.address.ethernet[2];
        eth_info.mac_addr[3] = hw_address.address.ethernet[3];
        eth_info.mac_addr[4] = hw_address.address.ethernet[4];
        eth_info.mac_addr[5] = hw_address.address.ethernet[5];

        f_ether_initialised = TRUE;

#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG
    /*
        New ip helper in linux doesnt give all the route entries
        this is just added so that we have atleast one default
        entry in the routing table and next call to
        AddDefaultGateway() doesnt fail.
    */
        if (FALSE == route_added)
        {
#ifndef CORE_CONFIG_INTERNAL_CABLE_MODEM
            /* We need to initialize the box with ip 0 before setting broadcast route */
            AddIPInformation(0x0, 0, f_interface_name);
            AddBroadCastEntry(f_interface_name);

#else /*CORE_CONFIG_INTERNAL_CABLE_MODEM */

/* ULive00993480: In Kaon PVR box, when CORE is calling AddIPInformation() to set manual IP,  harcoded eth1:0 is also changed. */
/* NWSetInterfaceInfo() was introduced to avoid this (CR52 - ULive00612310). But this change was done only in DHCP flow since existing cable*/
/* customers didn't have static IP requirement (ULive00674776). Hence adding these changes in static IP flow. */

            if(OK != NWSetInterfaceInfo(f_interface_name, &iface_info))
            {
                TRECK_MSG((CORE_SEVERITY_ENTRY,
                           INS_FILE_LINE,
                           "InitialiseEthernet",
                           "NWSetInterfaceInfo() NOT OK"));
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "InitialiseEthernet",
                           "NWSetInterfaceInfo() OK"));
            }
#endif /*CORE_CONFIG_INTERNAL_CABLE_MODEM */
        }
#endif /* DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG */

        status = OK;

#else /*TRECK_DHCP_CLIENT_CDI*/

        f_ether_initialised = TRUE;
        status = OK;

#endif /* TRECK_DHCP_CLIENT_CDI */

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "InitialiseEthernet",
                           "MAC Address = 0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x",\
                            eth_info.mac_addr[0],\
                            eth_info.mac_addr[1],\
                            eth_info.mac_addr[2],\
                            eth_info.mac_addr[3],\
                            eth_info.mac_addr[4],\
                            eth_info.mac_addr[5]));

    }while(FALSE);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "InitialiseEthernet",
                       "ret_val = %d",
                        status));

    return status;

}

/******************************************************************************
 *
 *  Function Name : GetEthernetMacAddress
 *  Description   : Ethernet MAC id is copied from eth_info.
 *
 *
 *
 *  Input Params  : none
 *  Output Params : ethernet_mac_address
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/

STATUS GetEthernetMacAddress(UBYTE *ethernet_mac_address)
{
    STATUS status = NOT_OK;

#if defined (CDI) && !defined(TRECK_DHCP_CLIENT_CDI)
    NW_HW_ADDR hw_address;
    NW_STATUS nw_status;

    hw_address.addressType = NW_HW_ADDR_TYPE_ETHERNET;

    nw_status = NWGetIfaceHWAddr(f_interface_name, &hw_address);

    if(NWS_OK == nw_status)
    {
        memcpy(ethernet_mac_address, &hw_address.address.ethernet[0], TM_ETHERNET_PHY_ADDR_LEN);

        status = OK;
    }

#else

    if(TRUE == f_ether_initialised)
    {
        memcpy(ethernet_mac_address, &eth_info.mac_addr[0], TM_ETHERNET_PHY_ADDR_LEN);
        status = OK;
    }

#endif

    return status;
}

/******************************************************************************
 *
 *  Function Name : OpenEthernet
 *  Description   : Opens the Ethernet interface.
 *                      This interface is 'always on' and is made ready for use, so
 *                      that IP traffic can be conveyed without further ado.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS OpenEthernet(BOOLEAN dhcp_enable)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_WIFI_SUPPORT
    BOOLEAN is_this_wifi = FALSE;
    BOOLEAN select_flag = FALSE;
    BOOLEAN availability_flag = FALSE;
#endif /*ENABLE_WIFI_SUPPORT*/
    TRECK_MSG((CORE_SEVERITY_ENTRY,
               INS_FILE_LINE,
               "OpenEthernet",
               "DHCP - %s",
               (TRUE == dhcp_enable)? "Enable" : "Disable"));
    do
    {
/* CQ2385415 - Since the ethernet Interface is not available in the STB, therefore setting the Ethernet mode to OFF. 
               There was a hang seen in driver while trying to configure ethernet interface, due to which the ethernet 
               device status was not set to OFF and AMS was not working with USB Dongle */
#ifdef CORE_CONFIG_NO_ETHERNET_INTERFACE    
        TRECK_MSG((CORE_SEVERITY_ENTRY,
               INS_FILE_LINE,
               "OpenEthernet",
               "CORE_CONFIG_NO_ETHERNET_INTERFACE defined, so set ethernet mode to OFF"));
        SetEthDeviceStatus(OFF);
        break;
#endif
        
#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
        if(FALSE == f_iface_select_flag)
        {
            SetEthDeviceStatus(OFF);

            TRECK_MSG((CORE_SEVERITY_ENTRY,
               INS_FILE_LINE,
               "OpenEthernet",
               "f_interface_name is NULL"));
            break;
        }
#endif/* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)*/
#ifdef ENABLE_WIFI_SUPPORT
#ifndef ENABLE_DYNAMIC_RETURNPATH

        /* Checking whether the  given interface is WIFI. If not WIFI device skipping 
           all the checks needed for WIFI device */
        status = WifiIsThisWifiDevice(f_interface_name, &is_this_wifi);
        if(OK != status)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenEthernet",
                    "WifiIsThisWifiDevice is failed = %d",status));
        }

        

        if(TRUE == is_this_wifi)
        {
            /* Check whether Wifi is selected as network device */
            status = WifiGetDeviceSelection(&select_flag);
            if(OK != status)
            {
                SetEthDeviceStatus(OFF);

            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenEthernet",
                "WifiGetDeviceSelection Failed status : %d",status));
            break;
            }

            if(TRUE == select_flag)
            {
                /* Check whether Wifi is available to make network connection */
                status = WifiGetAvailableStatus(&availability_flag);
                if(OK != status)
                {
                    SetEthDeviceStatus(OFF);

                    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenEthernet",
                        "WifiGetAvailableStatus Failed status : %d",status));
                    break;
                }
            }

            if((TRUE == select_flag) && (FALSE == availability_flag))
            {
                /* If the wifi device is selected as network device and
                 * it is not available for connection, do not make network connection now.
                 * network connection request will happen once wifi device is available
                 */
                SetEthDeviceStatus(OFF);

                TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenEthernet",
                    "wifi device is not available for network connection"));
                status = NOT_OK;
                break;
            }
        }
#endif /* ENABLE_RP_DYNAMIC_SWITCHING */
#endif /*ENABLE_WIFI_SUPPORT*/
        /*
        For CDI boxes, we have STBs like GET(KAON) old, which use CableModem where the
        Linux DHCP client has to be used.
        */
#if (defined (CDI) && !defined (TRECK_DHCP_CLIENT_CDI))
        status = ConfigEthOSDhcp();
#endif /* (defined (CDI) && !defined (TRECK_DHCP_CLIENT_CDI)) */

        /*
        For CDI boxes, we have STBs like VIASAT (PACE) and GET (KAON) CR52, which use
        cable modem where TRECK's DHCP client has to be used.
        For HDI boxes, we have STBs like DBS HD PVR, TRECK's DHCP client has to be used.
        */
#if ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI)))
        if(TRUE == dhcp_enable)
        {
            status = ConfigEthTreckDhcp();
        }
        else
        {
            status = ConfigEthStaticIP();
        }
#endif /* ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI))) */

    }while(FALSE);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "OpenEthernet",
                       "status - %d",
                       status));

    return status;
}

#if (defined (CDI) && !defined (TRECK_DHCP_CLIENT_CDI))
/******************************************************************************
 *
 *  Function Name : ConfigEthOSDhcp
 *  Description   : This function is for configuring the Ethernet device where in dhcp is present
 *                      in OS (Linux) stack.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS ConfigEthOSDhcp()
{

    BOOLEAN hot_plug_availability = FALSE;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    STATUS status = NOT_OK;

    TRECK_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "ConfigEthOSDhcp",
                       "START"));
    do
    {
        /*
        For CDI STBs, we use both Linux &
        TRECK IP Stack together. So, register
        Linux socket functions with SAL now
        */
        sal_lnx_register_socket_if();

        /* To get Ethernet status event, Initialise and Open are called */
        status = HDISHIM_GetHotPlugAvailability(NULL, &hot_plug_availability);

        if (OK != status)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthOSDhcp",
                               "HDISHIM_GetHotPlugAvailability() call failure"
                               "status - %d",
                               status));
            break;
        }

        if(FALSE == hot_plug_availability)
        {
            /*
            For CDI projects, which dont have treck dhcp enabled and
            dont have hot plug availability we give the ip_status as
            OK as soon we configure return path or call openethernet()
            */
            ip_status = NU_IP_EV_IPADDR_OK;
            SetEthernetInterfaceOpenStatus(TRUE);
            eth_info.oper_state = ON;
            status = OK;
            break;
        }

        if(FALSE == f_ether_initialised)
        {
            InitialiseEthernet();
        }

        /* CQ954645 - AMS Call back is not working*/
        status = NOT_OK;

         if( OFF == GetEthernetInterfaceStatus() )
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthOSDhcp",
                               "GetEthernetInterfaceStatus()"
                               "interface status - OFF"));
            break;
         }

         if(OK != HDIEthernetOpen())
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthOSDhcp",
                               "HDIEthernetOpen() call failure"));
            break;

         }

        if( ON == GetEthernetInterfaceStatus() )
        {
            /*
            For CDI projects which dont have treck dhcp enabled and
            have hot plug availability we give the ip_status as
            OK as soon we get ethernet status on.
            This is generally for Boxes having internal cable modem
            we get hotplug availability asa cm goes online.
            */
            ip_status = NU_IP_EV_IPADDR_OK;
            status = OK;
            SetEthernetInterfaceOpenStatus(TRUE);
            eth_info.oper_state = ON;
        }

    }while(FALSE);

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "ConfigEthOSDhcp",
                       "status = %d \t ip_status = %d",
                       status, ip_status));

    return (status);

}
#endif /* End of #if (defined (CDI) && !defined (TRECK_DHCP_CLIENT_CDI)) */

#if ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI)))
/******************************************************************************
 *
 *  Function Name : ConfigEthTreckDhcp
 *  Description   : This function is for configuring the Ethernet device where in dhcp is present
 *                      in Treck stack.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS ConfigEthTreckDhcp(void)
{
    STATUS status = NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    ULONG error_code = TM_ENOERROR;
    UBYTE sem_err;
#ifdef TRECK_DHCP_CLIENT_CDI
    UBYTE interface_name[MAX_IFACE_NAME_LENGTH] = {0};
        NW_IFACE_INFO iface_info = {0, 0xffffffff, 0xffffffff};
#endif
#ifdef ENABLE_WIFI_SUPPORT
		BOOLEAN is_this_wifi = FALSE;
#endif
    ETH_OPERATIONAL_STATUS   ethernet_cable_connectivity_status = OFF;


    TRECK_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "ConfigEthTreckDhcp",
                       "START"));
    do
    {
#ifdef TRECK_DHCP_CLIENT_CDI

        /*
        For CDI STBs, we use both Linux &
        TRECK IP Stack together. So, register
        Linux socket functions with SAL now.
        */
        sal_lnx_register_socket_if();

        /* Initialise the state to ON -Cable plug-in, plug-out for CDI isn't available yet */
        if(FALSE == route_added)
        {
            if(NOT_OK == GetDefaultIfaceName(interface_name))
            {

                TRECK_MSG((CORE_SEVERITY_ENTRY,
                                       INS_FILE_LINE,
                                       "ConfigEthTreckDhcp",
                                   "GetDefaultIfaceName() NOT OK"));
                break;
            }
            TRECK_MSG((CORE_SEVERITY_ENTRY,
                               INS_FILE_LINE,
                               "ConfigEthTreckDhcp",
                               "configuring for interface   <<   %s  >>",interface_name));

/* if not using internal cable mode, we have to use addipinformation() */
/* by selectively setting this route_added flag, in InitialiseEthernet() */
/* this will make addIpInformation() to be called, which will ensure that */
/* on boxes that are not using internal cable modem(GETIPPVR), we initialise */
/* the ethernet properly */
#ifndef CORE_CONFIG_INTERNAL_CABLE_MODEM

            /* ULive01468488 */
            PrepareIPInfo();

#else /*CORE_CONFIG_INTERNAL_CABLE_MODEM */

/* IMPORTANT: TO DO, implement and use a new call to set ip only */
/* At present, we are trying to set a dummy ip and netmask, ip succeeds, netmask fails, which is OK  */
/* Depending on the interface name, set an ip (0.0.0.0 , dummy ip) so that it can recieve incomming     */
/* Earlier we were using xnet lib calls, but now we are using linux ioctls to set this ip in an interface   */
/* independent way. Doing this way, other interfaces if any are not affected                        */

#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG

            if(OK != NWSetInterfaceInfo(interface_name, &iface_info))
            {
                TRECK_MSG((CORE_SEVERITY_ENTRY,
                           INS_FILE_LINE,
                           "ConfigEthTreckDhcp",
                           "NWSetInterfaceInfo() NOT OK"));
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_ENTRY,
                           INS_FILE_LINE,
                           "ConfigEthTreckDhcp",
                           "NWSetInterfaceInfo() OK"));
            }
#endif

#endif /*CORE_CONFIG_INTERNAL_CABLE_MODEM */

            route_added = TRUE;
        }
        else 
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "ConfigEthTreckDhcp",
                   "warning route_added = %d ",route_added));
        }

#endif /* TRECK_DHCP_CLIENT_CDI */

        /* Initialise Ethernet once */
        if(FALSE == f_ether_initialised)
        {
            InitialiseEthernet();
        }
#ifdef ENABLE_DYNAMIC_RETURNPATH
        else
        {
            /* Ethernet is already initialized, hence re-initialize if the interface
               name has already changed. */
            (void)ReInitializeEthernet();
        }
#endif /* ENABLE_DYNAMIC_RETURNPATH */

        ethernet_cable_connectivity_status = GetCableConnectivityStatus();

        if(ethernet_cable_connectivity_status != ON)
        {
            TRECK_MSG((CORE_SEVERITY_WARNING,
                           INS_FILE_LINE,
                           "ConfigEthTreckDhcp",
                           "Interface status is %d",
                           ethernet_cable_connectivity_status));
            status = NOT_OK;
#ifdef ENABLE_DYNAMIC_RETURNPATH
            /* Since ethernet is no more available hence update the route added as
               FALSE, so that when the interface is up, route can be added again.
               This is similar process which is done in case of CloaseEthernet()
               also. */
            route_added = FALSE;
#endif /* ENABLE_DYNAMIC_RETURNPATH */
            break;
        }

        if(TRUE == ether_if_open)
        {
            /*Ethernet is already open and configured well*/
            ip_status = NU_IP_EV_IPADDR_OK;
            status = OK;

            TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "ConfigEthTreckDhcp",
                                   "Ethernet is already open and configured well so just return"));
            break;
        }

        error_code = ConfigureTreckStackDHCPAndTrigger();

        if ((error_code != TM_EINPROGRESS) && (error_code != TM_ENOERROR))
        {
            status = (STATUS)error_code;

            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthTreckDhcp",
                               "Interface open error - 0x%x",
                                error_code));
            break;
        }

       ether_if_config = TRUE; /* CQ 975389 */

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthTreckDhcp",
                           "Before sem pend"));

        dhcp_pend_status=DHCP_HAS_PENDED;

        if(error_code == TM_EINPROGRESS)
        {
            NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0,NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS);
        }

        OSSemPend(dhcp_notify_sem, (CORE_IP_TRECK_DHCP_TIMEOUT * ONE_SECOND), &sem_err);

        if(( sem_err != OS_NO_ERR)||(FALSE == ether_if_config))
        {
            status = NOT_OK; /* Has to be replaced with the appropriate error code */
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthTreckDhcp",
                               "DHCP Configuration timeout sem_err %d ether_if_config %d",sem_err,ether_if_config));
            ether_if_config = FALSE;
            dhcp_pend_status = DHCP_HAS_NOT_PENDED;
            break;
        }
        ether_if_config = FALSE;

#ifdef ENABLE_WIFI_SUPPORT

        /* Check if the device is WIFI. IF TRUE set device state */
        status = WifiIsThisWifiDevice(f_interface_name, &is_this_wifi);
        if(OK != status)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ConfigEthTreckDhcp",
                    "WifiIsThisWifiDevice is failed = %d",status));
        }

        if(TRUE == is_this_wifi)
        {       
            status = WifiSetDeviceState(f_interface_name, WIFI_DEV_STATE_NETWORKCONNECT);
            if(OK != status)
            {
                TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ConfigEthTreckDhcp",
                    "WifiSetDeviceState Failed status : %d",status));
            }
        }
#endif /* ENABLE_WIFI_SUPPORT */
        SetEthernetInterfaceOpenStatus (TRUE);
        status = OK;

#if defined (DEBUG_OVER_IP_USED) && !defined (CDI)
        IpDebugPostEthSem();
#endif

    }while(FALSE);

    if(OK == status)
    {
        ip_status = NU_IP_EV_IPADDR_NEW_IP;
    }
    else
    {
        /* 1468488 */
        if( UNKNOWN == ethernet_cable_connectivity_status)
        {
            ip_status = NU_IP_STATUS_UNKNOWN;
        }
    }

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "ConfigEthTreckDhcp",
                       "status = %d \t ip_status = %d",
                       status, ip_status));
    return status;
}

static void PrepareIPInfo(void)
{
#ifdef TRECK_DHCP_CLIENT_CDI
    /* We need to initialise the box with IP to 0, but we do only if we are not mounting the image
             through NFS , because if we reset the IP here image fails to be loaded  */
#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "PrepareIPInfo",
               "AddIPInformation() called "));

    AddIPInformation(0x0, 0, f_interface_name);

    AddBroadCastEntry(f_interface_name);
#else
    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "PrepareIPInfo",
               "Image Not suitable for USB mount"));

#endif /*DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG*/
#endif
}

static ULONG ConfigureTreckStackDHCPAndTrigger(void)
{
    ULONG error_code = TM_ENOERROR;

    tfPoolCreate(ether_if_handle,
                    NUM_FULL_ETH_RECV_BUF,
                    NUM_SMALL_ETH_RECV_BUF,
                    TM_ETHER_MAX_PACKET_CRC,
                    ETH_SMALL_BUFFER_SIZE,
                    0,
                    TM_POOL_REFILL_IN_LINE);

        /* 4 bytes of trailer for Ethernet packet CRC */
    tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE,
                        (ttUser32Bit)ETHERNET_SEND_TRAILER_SIZE);

    tfSetIfMtu(ether_if_handle, eth_info.mtu);

    tfUseDhcp(ether_if_handle, (ttDevNotifyFuncPtr)DHCPNotifyCB);

    error_code = tfOpenInterface(ether_if_handle,
                                    0UL,
                                    0UL,
                                    TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                    1);

    TRECK_MSG((CORE_SEVERITY_NONE,
       INS_FILE_LINE,
       "ConfigureTreckStackDHCPAndTrigger",
       "error_code = %d ",error_code));
	return error_code ;
}


static ETH_OPERATIONAL_STATUS GetCableConnectivityStatus(void)
{
    ETH_OPERATIONAL_STATUS ethernet_cable_connectivity_status = ON;

    /*CQ899404 */
    /* For internal cable modem which doesn't have ethtool support,DHCP client
        should be started with out checking for the interface status.
        The interface status gets updated after acquiring IP.
      */

    if(0 == strcmp((char *)CABLE_MODEM_IFACE_NAME, (char*)f_interface_name))
    {
#ifndef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP

        ethernet_cable_connectivity_status = GetInterfaceStatus();
#endif /* CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP */
    }
    else
    {
        ethernet_cable_connectivity_status = GetInterfaceStatus();
    }

    return ethernet_cable_connectivity_status;
}


/******************************************************************************
 *
 *  Function Name : ConfigEthStaticIP
 *  Description   : This function is for configuring the Ethernet device for static ip.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS ConfigEthStaticIP(void)
{
    STATUS status = NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    ULONG error_code = TM_ENOERROR;
    char str_ipaddr[30];
    UBYTE nw_dev_type;
    NETWORK_PARAMETERS static_ip_settings;
#ifdef OIG_USED
    OOB_CONFIG_PARAM    oob_cfg_param;
#endif
#ifdef TRECK_DHCP_CLIENT_CDI
    NW_LONG_T ip_netmask;
    NW_IFACE_INFO iface_info = {0};
#ifdef ENABLE_NFS_MOUNT_DBG
    NW_IFACE_INFO preset_iface_info = {0};
#endif /* ENABLE_NFS_MOUNT_DBG */
#endif /* TRECK_DHCP_CLIENT_CDI */

    TRECK_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "ConfigEthStaticIP",
                       "START",
                       "Trying to configure IP address without DHCP"));

    do
    {
        /* Initialise Ethernet once */
        if(FALSE == f_ether_initialised)
        {
            InitialiseEthernet();
        }

        if(OFF == GetEthernetInterfaceStatus())
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthStaticIP",
                               "Interface status is OFF"));
            break;
        }

        if(TRUE == ether_if_open)
        {
            /*Ethernet is already open and configured well*/
            ip_status = NU_IP_EV_IPADDR_OK;
            status = OK;
            break;
        }

        /* CQ1751697 - Reset the Netutils status before configuring the interface
           so that clients get the notification when we change the box IP from one
           static IP to another static IP */

        NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, NU_IP_STATUS_UNKNOWN);

        tfPoolCreate(ether_if_handle,
                            NUM_FULL_ETH_RECV_BUF,
                            NUM_SMALL_ETH_RECV_BUF,
                            TM_ETHER_MAX_PACKET_CRC,
                            ETH_SMALL_BUFFER_SIZE,
                            0,
                            TM_POOL_REFILL_IN_LINE);

        /* 4 bytes of trailer for Ethernet packet CRC */
        tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE,
                                    (ttUser32Bit)ETHERNET_SEND_TRAILER_SIZE);

        tfSetIfMtu(ether_if_handle, eth_info.mtu);

        error_code = tfOpenInterface(ether_if_handle,
                                                  0,
                                                  0,
                                                  TM_DEV_IP_USER_BOOT | TM_DEV_MCAST_ENB,
                                                  1);
        if(error_code)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthStaticIP",
                               "Interface open error - 0x%x",
                                error_code));
            break;
        }
        nw_dev_type = GetNWDevTypeFromInterfaceName();
        GetNetworkParameters(&static_ip_settings,nw_dev_type);
        error_code = tfFinishOpenInterface(ether_if_handle,
                                                            inet_addr((char TM_FAR *)static_ip_settings.stb_ip_address),
                                                            inet_addr((char TM_FAR *)static_ip_settings.stb_subnet_mask));

        if(error_code)
        {
            tfCloseInterface(ether_if_handle);
            tfPoolDelete(ether_if_handle);
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthStaticIP",
                               "tfFinishOpenInterface() call failure"
                               "error_code - 0x%x",
                                error_code));
            break;
        }

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "Interface opened successfully with Static IP"));

        dnsSetServer(inet_aton((char TM_FAR *)static_ip_settings.stb_dns_server1), 0);
        dnsSetServer(inet_aton((char TM_FAR *)static_ip_settings.stb_dns_server2), 1);

        /*
         * User can set static IP address alone without setting the gateway
         * and can still do basic communication(without external network).
         * So, it is better not to check the error from tfAddDefaultGateway().
         */
        tfAddDefaultGateway(ether_if_handle, inet_aton((char TM_FAR *)static_ip_settings.stb_gateway_address));

        SetEthernetInterfaceOpenStatus(TRUE);

        status= OK;

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "Manual IP Address : %s\n",
                            static_ip_settings.stb_ip_address));
        tfInetToAscii(inet_addr((char TM_FAR *)static_ip_settings.stb_subnet_mask) , str_ipaddr);

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "Manual Subnet Mask : %s\n",
                            str_ipaddr));

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "Manual Default Gateway : %s\n",
                           static_ip_settings.stb_gateway_address));

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "Manual DNS Server 1 ==> %s\n",
                           static_ip_settings.stb_dns_server1));

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "Manual DNS Server 2 ==> %s\n",
                           static_ip_settings.stb_dns_server2));

#ifdef TRECK_DHCP_CLIENT_CDI
        ip_netmask = CalculateNumberOfOnes(inet_addr((char TM_FAR *)static_ip_settings.stb_subnet_mask));

/* ULive00993480: In Kaon PVR box, when CORE is calling AddIPInformation() to set manual IP,  harcoded eth1:0 is also */
/* changed. NWSetInterfaceInfo() was introduced to avoid this (CR52 - ULive00612310). But this change was done only in */
/* DHCP flow since existing cable customers didn't have static IP requirement (ULive00674776). Hence adding these changes */
/* in static IP flow. Earlier we were using xnet lib calls, but now we are using linux ioctls to set this ip in an interface independent way. */
/* Doing this way, other interfaces if any are not affected */

        iface_info.ip_addr = inet_addr((char TM_FAR *)static_ip_settings.stb_ip_address);
        iface_info.netmask = inet_addr((char TM_FAR *)static_ip_settings.stb_subnet_mask);
        iface_info.broadcast_addr = ( (iface_info.ip_addr) | (~(iface_info.netmask)) );

#ifdef ENABLE_NFS_MOUNT_DBG
        /* ULive00990388: [CI]CI_122 Image getting crashed while booting up */
        (void)NWGetInterfaceInfo(f_interface_name, &preset_iface_info);

        /* We should not set IP address if the same is being currently used */
        if(preset_iface_info.ip_addr != iface_info.ip_addr)
#endif  /* ENABLE_NFS_MOUNT_DBG */
        {
            if(OK != NWSetInterfaceInfo(f_interface_name, &iface_info))
            {
                TRECK_MSG((CORE_SEVERITY_ENTRY,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "NWSetInterfaceInfo() NOT OK"));
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "NWSetInterfaceInfo() OK"));
            }

            if(OK != status)
            {
                tfCloseInterface(ether_if_handle);
                tfPoolDelete(ether_if_handle);
                route_added = FALSE;
                TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "ConfigEthStaticIP",
                                   "AddIPInformation() error \n"));
                break;
            }

            status = AddDefaultGateway((LONG)inet_aton((char TM_FAR *)static_ip_settings.stb_gateway_address),
                                                        f_interface_name);
        }

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "AddDefaultGateway status = %d \n",
                           status));

        /*
        When we have a wrong gateway next time dhcp client is
        unable to send the packet out side the box.
        This would again add the required route table entry to box.
        This would happen when we have proper netmask and gateway,
        entry would be successful but next time
        when dhcp is enabled it wont allow to broadcast the packets
        */

        route_added = FALSE;

        if(OK != status)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ConfigEthStaticIP",
                                "AddDefaultGateway() error\n"));
            break;
        }

#if ((defined (DISABLE_TRECK_DNS_CLIENT)) || (defined(UPDATE_DNS_INFO_IN_LINUX_CONFIG)))

        status = AddDnsInformation((LONG)inet_aton((char TM_FAR *)static_ip_settings.stb_dns_server1),
                                                    (LONG)inet_aton((char TM_FAR *)static_ip_settings.stb_dns_server1));

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "ConfigEthStaticIP",
                           "AddDnsInformation status = %d \n",
                            status));
        if(OK != status)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ConfigEthStaticIP",
                               "AddDnsInformation() error\n"));
            break;
        }

#endif
#endif /* TRECK_DHCP_CLIENT_CDI */

        /*
        The most important thing for OCT is dns.
        Hence we schedule it only after DNS adding is successful
        */

#ifdef OIG_USED
        CoreGetOOBCfgParams(&oob_cfg_param);
        if(FALSE == oob_cfg_param.oct_over_satellite) /*OCT over IP*/
        {
            DBMAN_StartOobSi();
        }
#endif /*OIG_USED*/

#if defined (DEBUG_OVER_IP_USED) && !defined (CDI)
        IpDebugPostEthSem();
#endif

        ip_status = NU_IP_EV_IPADDR_NEW_STATIC_IP;

    }while(FALSE);

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "ConfigEthStaticIP",
                       "status = %d",
                       status));

    return status;
}
#endif  /* ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI))) */

/******************************************************************************
 *
 *  Function Name : CloseEthernet
 *  Description   : Closes the Ethernet interface.
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS CloseEthernet(BOOLEAN forced_close)
{
    STATUS ret_val = OK;

#if ( !defined (CDI) || defined(TRECK_DHCP_CLIENT_CDI))
    LONG error_code;
#endif

    TRECK_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"CloseEthernet",
                         "forced_close = %u", forced_close));
    /*
    For CDI, we have STBs like GET(KAON), which use CableModem where the
    Linux DHCP client has to be used and we have STBs like VIASAT (PACE),
    in which TRECK's DHCP client has to be used. Hence the following
    flow
    */
#if defined (CDI) && !defined(TRECK_DHCP_CLIENT_CDI)
    SetEthernetInterfaceOpenStatus(FALSE);
#elif ( !defined (CDI) || defined(TRECK_DHCP_CLIENT_CDI))  /* For HDI & CDI STBs which use TRECK's DHCP client */
    if(TRUE == ether_if_open)
    {
        if(!GetEthernetInterfaceStatus() || forced_close)
        {
            if((error_code = tfCloseInterface(ether_if_handle)) == TM_ENOERROR)
            {
                tfPoolDelete(ether_if_handle);
                ret_val = OK;
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "CloseEthernet",
                                   "FAILURE !!!! - Error Code = %d",
                                   error_code));
            }
#ifdef ENABLE_DYNAMIC_RETURNPATH
                if (dhcp_pend_status == DHCP_HAS_PENDED)
                {
                        /* Post the notification semaphore  */
                    OSSemPost(dhcp_notify_sem);
                    dhcp_pend_status = DHCP_HAS_NOT_PENDED;
                }

                ether_if_config = FALSE;
#endif /* ENABLE_DYNAMIC_RETURNPATH */

        }
        else 
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "CloseEthernet",
                       "open state tfCloseInterface not called forced_close = %d",
                       forced_close));
        }
    }
   /* CQ 975389 */
    else if(TRUE == ether_if_config)
    {
#ifndef ENABLE_DYNAMIC_RETURNPATH
        tfUnConfigInterface ( ether_if_handle, 0 );
#else
        if((error_code = tfCloseInterface(ether_if_handle)) == TM_ENOERROR)
        {
            tfPoolDelete(ether_if_handle);
            ret_val = OK;
        }
        else
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "CloseEthernet",
                               "FAILURE !!!! - Error Code = %d",
                               error_code));
        }
#endif /* ENABLE_DYNAMIC_RETURNPATH */

        ether_if_config = FALSE;
        if (dhcp_pend_status == DHCP_HAS_PENDED)
        {
                /* Post the notification semaphore  */
            OSSemPost(dhcp_notify_sem);
            dhcp_pend_status = DHCP_HAS_NOT_PENDED;
        }

        ret_val = OK;
    }
    else if(TRUE == f_ether_initialised)
    {
         /*CQ 1284606 - At the time of boot up the when the DHCPControlEnable is called the network device is not initialized.
            At this time as the CloseEthernet is called before InitialiseEthernet is called the ether_if_handle is NULL.
        */
        tfUnConfigInterface ( ether_if_handle, 0 );

        ret_val = NOT_OK;
    }
    else
    {
        ret_val = NOT_OK;
    }

#ifdef TRECK_DHCP_CLIENT_CDI
    if(!GetEthernetInterfaceStatus())
    {
        route_added = FALSE;
        /* 
         * Removing route entry for static IP configuration is not handled.
         * If dynamic switching featrure is used along with static IP configuration
         * then necessary implementation has to be done.
         */
/*ULive02396551: AV Loss & RB not accumulating issue is observed on switching the AV source */
#if defined(ENABLE_DYNAMIC_RETURNPATH) && defined(CORE_CONFIG_FORCE_REMOVE_ROUTE_ENTRY)
    if(NWS_OK != NWDelRoutingEntry(f_interface_name))
    {
       TRECK_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "CloseEthernet",
                  "NWDelRoutingEntry has failed for = %s",
                  f_interface_name));
    }
    else
    {
       TRECK_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "CloseEthernet",
                  "NWDelRoutingEntry has successfule for = %s",
                          f_interface_name));
    }
#endif /* ENABLE_DYNAMIC_RETURNPATH && CORE_CONFIG_FORCE_REMOVE_ROUTE_ENTRY */
    }
#endif /* TRECK_DHCP_CLIENT_CDI */

#endif /* ( !defined (CDI) || defined(TRECK_DHCP_CLIENT_CDI)) */

   TRECK_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "CloseEthernet",
                      "exiting - ret_val = %d",
                      ret_val));

    return (ret_val);
}

/******************************************************************************
 *
 *  Function Name : EthernetDrvOpen
 *  Description   : Driver open function. Attempts to initialise the ethernet
 *                  interface in the STB. Reserves buffers for incoming packets.
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Changes       :
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *
 ******************************************************************************/
static LONG EthernetDrvOpen(ttUserInterface if_handle)
{

    STATUS status = NOT_OK;
    LONG ret_val = TM_DEV_ERROR;

    if (OK == (status = HDIEthernetOpen()))
    {
#ifdef TRECK_DHCP_CLIENT_CDI
        ret_val = TM_DEV_OKAY;
#else
        if (tx_ready == NULL)
        {
            if((tx_ready = OSSemCreate(eth_info.q_depth)) != NULL)
            {
                ret_val = TM_DEV_OKAY;
                TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "EthernetDrvOpen",
                                   "SUCCESS !!!! "));
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "EthernetDrvOpen",
                                   "OSSemCreate failure "));
            }
        }
        else
        {
            RestoreTxSemCount();
            /* Semaphore has been created already */
            ret_val = TM_DEV_OKAY;
        }
#endif
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "EthernetDrvOpen",
                        "FAILURE !!!! EthernetDrvOpen - returned %d",
                        status));
    }
    TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "EthernetDrvOpen",
                   "ret_val = %d",
                   ret_val));
    return (ret_val);
}

/******************************************************************************
 *
 *  Function Name : EthernetDrvClose
 *  Description   : Shutdown the Ethernet interface.
 *                  Free up the packet buffers.
 *
 *  Input Params  : The interface handle.
 *  Output Params : none
 *  Changes       :
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *
 ******************************************************************************/
static LONG EthernetDrvClose(ttUserInterface if_handle)
{
    LONG ret_val = OK;

    if(OK == HDIEthernetClose())
    {
        /* Revert back to default send trailer size */
        tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE, (ttUser32Bit)TM_DEF_SEND_TRAILER_SIZE);

        SetEthernetInterfaceOpenStatus(FALSE);

        /*
        Post a message to everyone who has registered callbacks
        for changes in the Ethernet interface
        */
    }
    else
    {
        ret_val = NOT_OK;
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "EthernetDrvClose",
                           "HDIEthernetClose Failure"));
    }

    return (ret_val);
}

/******************************************************************************
 *  Function Name : EthernetDrvSend
 *  Description   : Send a packet using the Ethernet interface.
 *
 *  Input Params  : if_handle   -  The treck interface handle
 *                  pdata       -  Pointer to a packet
 *                  data_len  -  The length in bytes of the packet
 *                  flag        -  Scattered send flag
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *
 ******************************************************************************/
static LONG EthernetDrvSend(ttUserInterface if_handle,
                            BYTE TM_FAR *   pdata,
                            LONG            data_len,
                            LONG            flag)
{
#ifdef TRECK_DHCP_CLIENT_CDI
    return TM_DEV_ERROR;
#else

    LONG ret_val = TM_DEV_ERROR;
    HDI_STATUS hdi_status;
    UBYTE sem_err;

    TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       "EthernetDrvSend",
                                       "data_len = %d ",
                                       data_len));

    if (flag != TM_USER_BUFFER_LAST)
    {
        TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           "EthernetDrvSend",
                                           "Invalid flag 0x%02x",
                                           flag));
    }
    else
    {
        OSSemPend(tx_ready, (10 * ONE_SECOND), &sem_err);
        if (sem_err == OS_TIMEOUT)
        {
            RestoreTxSemCount();
            TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               "EthernetDrvSend",
                                               "Failure - OSSemPend Timeout"));
        }
        else
        {
            TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               "EthernetDrvSend",
                                               "HDIEthernetSend - before"));
            hdi_status = HDIEthernetSend((UBYTE*)pdata,
                                                         (USHORT)(data_len + ETHERNET_SEND_TRAILER_SIZE));

            TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               "EthernetDrvSend",
                                               "Trying to send data=0x%X Len=%d returned - %d",
                                               pdata, data_len, hdi_status));

            switch (hdi_status)
            {
                case HDI_EN_SEND_PENDING:
                    TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                                       INS_FILE_LINE,
                                                       "EthernetDrvSend",
                                                       "HDIEthernetSend() pending : DLength - %d",
                                                       data_len));
                    ret_val = TM_DEV_OKAY;
                    break;
                case OK:
                    TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                                       INS_FILE_LINE,
                                                       "EthernetDrvSend",
                                                       "HDIEthernetSend() Data sent : DLength - %d",
                                                       data_len));
                    OSSemPost(tx_ready);
                    GenEthDataSentEv((UBYTE*)pdata);
                    ret_val = TM_DEV_OKAY;
                    break;
                case NO_SPACE:
                case NOT_OK:
                default:
                    OSSemPost(tx_ready);
                    TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                                       INS_FILE_LINE,
                                                       "EthernetDrvSend",
                                                       "HDIEthernetSend() failed %d DLength - %d",
                                                       hdi_status, data_len));
                    break;
            }
        }
    }
    TRECK_EXTENDED_MSG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       "EthernetDrvSend",
                                       "end: ret_val = %d",
                                       ret_val));

    return (ret_val);
#endif

}

/******************************************************************************
 *
 *  Function Name : EthernetDrvRecv
 *  Description   : Receive a packet from the Ethernet interface.This is called
 *                  by the stack when it realises a packet has arrived on
 *                  this interface. The stack is notified by calling the
 *                  tfRecvInterface function.
 *
 *  Input Params  : if_handle        -  Treck interface handle
 *  Output Params : pdata            -  Incoming packet data
 *                  data_len         -  Incoming packet length
 *                  pbuff_handle     -  Buffer handle for packet.
 *  Changes       :
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *
 ******************************************************************************/
static LONG EthernetDrvRecv(ttUserInterface         if_handle,
                                                    BYTE TM_FAR *  TM_FAR * pdata,
                                                    LONG TM_FAR *           data_len,
                                                    ttUserBufferPtr         pbuff_handle)
{
#ifdef TRECK_DHCP_CLIENT_CDI
    return TM_DEV_ERROR;
#else
    LONG error_code;

    /* Pass the incoming packet up into the stack */
    error_code = tfPoolReceive(if_handle, (char **)pdata, (int *)data_len, pbuff_handle);

    return (error_code);
#endif
}

/******************************************************************************
 *
 *  Function Name : EthernetDrvIoctl
 *  Description   : Allows to perform IOCTL operations on the Ethernet.
 *
 *  Input Params  : if_handle - Treck interface handle
 *                  flag      - option type
 *                  poptions  - pointer to option data
 *                  option_len - option length
 *  Output Params : none
 *  Changes       :
 *  Returns       : TM_DEV_OKAY \ TM_DEV_ERROR
 *
 ******************************************************************************/
static LONG EthernetDrvIoctl(ttUserInterface if_handle,
                             LONG flag,
                             void TM_FAR *poptions,
                             LONG option_len)
{
#ifdef TRECK_DHCP_CLIENT_CDI
    return TM_DEV_OKAY;
#else
    LONG err_code;
    HDI_STATUS status = NOT_OK;

    switch(flag)
    {
        case TM_DEV_SET_MCAST_LIST:
            status = HDIEthernetSetMulticastList((UBYTE *)poptions, (USHORT)option_len);

            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "EthernetDrvIoctl",
                               "TRECK calling HDIEthernetSetMulticastList returned %d",
                               status));

            err_code = TM_DEV_OKAY;
            break;

        case TM_DEV_SET_ALL_MCAST:
        default:
            err_code = TM_DEV_ERROR;
        break;
    }

    return (err_code);
#endif

}

/******************************************************************************
 *
 *  Function Name : EthernetGetPhyAddr
 *  Description   : Allows the stack to discover the MAC address of the
 *                  Ethernet Interface.
 *
 *  Input Params  : if_handle - Treck interface handle
 *  Output Params : phy_addr  - The cable modem MAC address
 *  Changes       :
 *  Returns       : TM_DEV_OKAY
 *
 ******************************************************************************/
LONG EthernetGetPhyAddr(ttUserInterface if_handle,
                        BYTE TM_FAR *   phy_addr)
{
    LONG ret_val = TM_DEV_ERROR;

    if(TRUE == f_ether_initialised)
    {
        tm_memcpy(phy_addr, eth_info.mac_addr, TM_ETHERNET_PHY_ADDR_LEN);
        ret_val = TM_DEV_OKAY;
    }

    return (ret_val);
}

/* CQ982191,Update_CM_Interface_State should be under macro CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP*/
#ifdef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
/* CQ899404 */
/******************************************************************************
 *
 *  Function Name : Update_CM_Interface_State
 *  Description   : Updates the carrier state of STB connected to the Cable Modem.
 *                       This function sets the eth_info.oper_state to ON if CM is online and
 *                       sets the ip_status to CARRIER_DETECTED.
 *
 *
 *  Input Params  :  None
 *  Output Params : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void Update_CM_Interface_State(void)
{
    USHORT carrier_status = NW_MEDIA_CARRIER_OFF;
    USHORT ret_status = (USHORT)NWS_NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
    IP_PL_INTERFACE_STATUS pl;

    /* Get the carrier state from CM and set eth_info.oper_state = ON if CM is online */
    ret_status = NWGetPhysicalMediaStatus(f_interface_name, &carrier_status);

    if( (USHORT)NWS_OK == ret_status && NW_MEDIA_CARRIER_DETECTED == carrier_status )
    {

        eth_info.oper_state = ON;
#ifdef TRECK_DHCP_CLIENT_CDI
            eth_info.mtu = 1500;
            eth_info.q_depth = 1;
#endif /* TRECK_DHCP_CLIENT_CDI */

        /* Set ip_status as DETECTED */
        ip_status = NU_IP_EV_CARRIER_DETECTED;
        NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);

        memset(&pl,0,sizeof(IP_PL_INTERFACE_STATUS));

        pl.ifType = IP_IF_ETHERNET;
        pl.operStatus = IP_IF_UP;
        pl.event = IF_CARRIER_DETECTED;
        /* Notify application about the interface status */
        OSQEasyPostDlyLoop(&pl,
                           sizeof(IP_PL_INTERFACE_STATUS),
                           HTT_EV_QUEUE,
                           IP_TASK,
                           HTT_TASK,
                           IP_EV_INTERFACE_STATUS,
                           1,
                           0);
    }
    return ;

}
#endif /* CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP */

/******************************************************************************
 *
 *  Function Name : DHCPNotifyCB
 *  Description   : Callback function for DHCP completion. This is called
 *                  when we receive the ACK (Bound state). The new address is
 *                  updated in the stack automatically.
 *
 *  Input Params  : if_handle  : The interface that bound
 *                  err_code   : The status.
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void DHCPNotifyCB(ttUserInterface if_handle, LONG err_code)
{
    ttUserBtEntryPtr boot_entry = NULL;
    LONG error_code;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
#ifdef OIG_USED
    OOB_CONFIG_PARAM    oob_cfg_param;
#endif
    char ip_str[20];
#ifdef TRECK_DHCP_CLIENT_CDI
    NW_LONG_T ip_netmask;
    NW_STATUS ret_status = NWS_NOT_OK, cs_retstatus = NWS_NOT_OK;
    NW_IFACE_INFO iface_info = {0};
#ifdef ENABLE_NFS_MOUNT_DBG
    NW_IFACE_INFO preset_iface_info = {0};
#endif /* ENABLE_NFS_MOUNT_DBG */
    ttDeviceEntryPtr devEntryPtr;
#endif /* TRECK_DHCP_CLIENT_CDI */
#ifdef CORE_CONFIG_EXTERNAL_CABLE_MODEM
    IP_PL_INTERFACE_STATUS pl = {0};
#endif /* CORE_CONFIG_EXTERNAL_CABLE_MODEM */
#ifdef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
    USHORT carrier_status = NW_MEDIA_CARRIER_OFF;
#endif
    USHORT status = NOT_OK;
    BOOLEAN post_dhcp_status = TRUE;
    IP_CLIENT_SPECIFIED_DNS_DEATILS *dns_details = NULL;
    ttUserIpAddress temp_dns_addr_details[DNSMAXSERVERS];
    UBYTE dns_addr_index = 0;
    UBYTE no_of_items = 0;

    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "DHCPNotifyCB",
                       "START - err_code = 0x%x",
                       err_code));
    do
    {
        if(TM_ETIMEDOUT == err_code)
        {
            /* Now, Restart DHCP & acquire an IP address from the DHCP server */
            if(if_handle == ether_if_handle)
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "DHCPNotifyCB",
                                   "Timed out"));
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "DHCPNotifyCB",
                                   "Timed out for non-ethernet handle"));
            }

            tfCloseInterface(if_handle); /* There is a timeout we get interface open error
                                                           so we close the interface and open again */
            error_code = tfOpenInterface(if_handle,
                                                      0UL,
                                                      0UL,
                                                      TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                                      1);

            ip_status = NU_IP_EV_IPADDR_ACQ_TIMEOUT;

            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "DHCPNotifyCB",
                               "tfOpenInterface() error_code - %d",
                               error_code));
            break;
        }

        if (err_code == TM_ENOERROR)
        {
            boot_entry = tfConfGetBootEntry(if_handle, 0);
            tfInetToAscii(boot_entry->btuYiaddr, ip_str);

#if defined (DEBUG_OVER_IP_USED) && !defined (CDI)
            CORE_DBG((CORE_SEVERITY_NONE,
                             INS_FILE_LINE,
                             "DHCPNotifyCB",
                             "Got IP address : %s\n",
                             ip_str));
#endif /* #if defined (DEBUG_OVER_IP_USED) && !defined (CDI) */
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "DHCPNotifyCB",
                                "Address allocated : %s Lease Time = %u\n",
                                ip_str, boot_entry->btuDhcpLeaseTime ));
#ifdef TRECK_DHCP_CLIENT_CDI
            ip_netmask = CalculateNumberOfOnes((LONG)boot_entry->btuNetMask);
#ifdef ENABLE_NFS_MOUNT_DBG
            OSEnterCritical();
#endif /* ENABLE_NFS_MOUNT_DBG */

            devEntryPtr = (ttDeviceEntryPtr)if_handle;

            iface_info.ip_addr = boot_entry->btuYiaddr;
            iface_info.netmask = boot_entry->btuNetMask;

/* Broadcast address is calculated using the netmask and our ip address
    BroadCast Address is ip address | (not of subnet mask)
    All this is done in host byte order, no need for conversion @ this stage */
            iface_info.broadcast_addr = ( (iface_info.ip_addr) | (~(iface_info.netmask)) );


#ifdef ENABLE_NFS_MOUNT_DBG
            /* ULive00990388: [CI]CI_122 Image getting crashed while booting up */
            cs_retstatus = NWGetInterfaceInfo(devEntryPtr->devNameArray, &preset_iface_info);

            /* We should not set IP address if the same is being currently used */
            if(preset_iface_info.ip_addr != iface_info.ip_addr)
#endif  /* ENABLE_NFS_MOUNT_DBG */
            {
                cs_retstatus = NWSetInterfaceInfo(devEntryPtr->devNameArray, &iface_info);

                ret_status = AddDefaultGateway((LONG)boot_entry->btuDefRouter,
                                                devEntryPtr->devNameArray);
            }

#ifdef ENABLE_NFS_MOUNT_DBG
            OSExitCritical();
#endif  /* ENABLE_NFS_MOUNT_DBG */


            if(OK != cs_retstatus)
            {
                TRECK_MSG((CORE_SEVERITY_ENTRY,
                                   INS_FILE_LINE,
                                   "DHCPNotifyCB",
                                   "NWSetInterfaceInfo() NOT OK"));
                break;
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_ENTRY,
                                   INS_FILE_LINE,
                                   "DHCPNotifyCB",
                                   "NWSetInterfaceInfo() OK"));
            }
            /* CQ899404: Since we have started DHCP with out checking the carrier state,
                          the carrier state needs to be checked and updated based on the CM state.*/
#ifdef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
           if(!strcmp(f_interface_name, CABLE_MODEM_IFACE_NAME) )
           {
              /* This call will make sure the proper transition of IP_STATUS in netutils*/
              Update_CM_Interface_State();
           }
#endif /* CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP */

            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "DHCPNotifyCB",
                               "AddDefaultGateway ret_status = %d \n",
                               cs_retstatus));

            /* Updating the virtual interface details into kernel */

            if(NWS_NOT_OK == cs_retstatus)
            {
                ip_status = NU_IP_EV_IPADDR_NO_GATEWAY;
                /*
                Updating the status as and now this would help the caller to get
                details of all errors. If required even can be cached.
                */
                NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);
            }

            if((0==boot_entry->btuDns1ServerIpAddress)&&(0==boot_entry->btuDns2ServerIpAddress))
            {

                TRECK_MSG((CORE_SEVERITY_CRITICAL,
                           INS_FILE_LINE,
                           "DHCPNotifyCB",
                           "No DNS Available\n"));
                /*
                Updating the status as and now this would help the caller to get
                details of all errors. If required even can be cached.
                */

                /*  ip_status variable is not updated here as this would restrict us sending
                    NU_IP_EV_IPADDR_NEW_IP to netutils. Some projects dont use FQDN format for
                    server urls, hence they  dont need DNS server address, for Ex: VIASAT.
                    So we should send ip address acquisition irrespective of DNS availability.
                 */

                NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, NU_IP_EV_IPADDR_NO_DNS);
            }

            /*
            Below two parameters are used only by ipzapper for localization changes.
            These cases shouldnt be updated to caller in case of other projects.
            */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
/* CQ01109113: For Viasat, the Locale ID hardcoded in CORE_IP_CONFIG_DOC_LOCALE_ID
and OIG server address is available in client.h so neither should be retrieved from
the DHCP server if CORE_IP_CONFIG_DOC_LOCALE_ID is defined. */
#ifndef CORE_IP_CONFIG_DOC_LOCALE_ID

            if(0 == boot_entry->btuLocaleIdLength)
            {
                ip_status = NU_IP_EV_NO_LOCAL_ID;
                /*
                Updating the status as and now this would help the caller to get
                details of all errors. If required even can be cached.
                */
                NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);
            }
            if(0 == strlen(boot_entry->btuServerAddress))
            {
                ip_status = NU_IP_EV_NO_OIG;
                /*
                Updating the status as and now this would help the caller to get
                details of all errors. If required even can be cached.
                */
                NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);
            }
#endif /* CORE_IP_CONFIG_DOC_LOCALE_ID */
#endif /* ENABLE_CONFIG_DOC_SUPPORT */


#if ((defined (DISABLE_TRECK_DNS_CLIENT)) || (defined(UPDATE_DNS_INFO_IN_LINUX_CONFIG)))

            ret_status = AddDnsInformation((LONG)boot_entry->btuDns1ServerIpAddress,
                                            (LONG)boot_entry->btuDns2ServerIpAddress);

            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "DHCPNotifyCB",
                                "AddDnsInformation ret_status = %d \n",
                                ret_status));

#endif

#endif /* TRECK_DHCP_CLIENT_CDI */
            tfInetToAscii(boot_entry->btuDefRouter, ip_str);
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "DHCPNotifyCB",
                               "Gateway : %s",
                               ip_str));

            tfAddDefaultGateway(if_handle, boot_entry->btuDefRouter);

            /* memset the temp_dns_addr_details */
            memset(temp_dns_addr_details, 0, sizeof(temp_dns_addr_details));
            /* Get the dns_details from client.h */
            CLIENT_GetDNSResolverAddress(&no_of_items, &dns_details);

            if((0 != no_of_items) && (no_of_items <= DNSMAXSERVERS))
            {
                for(dns_addr_index = 0;dns_addr_index < no_of_items;dns_addr_index++)
                {
                    if((IP_ADDRESS_STATIC == dns_details[dns_addr_index].ip_addr_type) &&
                       (0 != dns_details[dns_addr_index].ip_address))
                    {
                        temp_dns_addr_details[dns_addr_index] = dns_details[dns_addr_index].ip_address;
                    }
                }
                /* 
                               * If 1st entry is static then assume that 2nd is dynamic and assign the 1st entry to 2nd entry 
                               * Later anyway update the 2nd entry if 2nd is also static.
                               */
                if(0 != temp_dns_addr_details[0])
                {
                    boot_entry->btuDns2ServerIpAddress = boot_entry->btuDns1ServerIpAddress;
                    boot_entry->btuDns1ServerIpAddress = temp_dns_addr_details[0];
                }
                /* If second entry is also static then override the second entry as well */
                if(0 != temp_dns_addr_details[1])
                {
                    boot_entry->btuDns2ServerIpAddress = temp_dns_addr_details[1];
                }
            }
            dnsSetServer(boot_entry->btuDns1ServerIpAddress, 0);
            dnsSetServer(boot_entry->btuDns2ServerIpAddress, 1);

#ifdef OIG_USED
            CoreGetOOBCfgParams(&oob_cfg_param);
            if(FALSE == oob_cfg_param.oct_over_satellite) /*OCT over IP*/
            {

                DBMAN_SetOobCfgAddrPort(boot_entry->btuOOBConfigAddress, DEFAULT_CFG_PORT);
                DBMAN_StartOobSi();

            }
#endif /*OIG_USED*/

            if(ip_status == NU_IP_STATUS_UNKNOWN)
            {
                /*
                Even though we would be posting the same event from openEthernet
                we need to do this here, since ip renwal request may not be satisfied
                and it might result in acquiring a new ip address.
                */
                ip_status = NU_IP_EV_IPADDR_NEW_IP;
            }

            /*
            Signal SNMP task to start running if this is the first time an IP address
            has been assigned to this interface
            */
            if (f_initialisation == TRUE)
            {
                OSSemPost(g_snmp_start_sem);
                f_initialisation = FALSE;
#ifdef CORE_CONFIG_EXTERNAL_CABLE_MODEM
                initCMSNMPIf();
#endif
            }

#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
            if (dev_dhcp_pend_status == DHCP_HAS_PENDED)
            {
                /* Post the notification semaphore */
                OSSemPost(dev_dhcp_notify_sem);
                dev_dhcp_pend_status = DHCP_HAS_NOT_PENDED;
                post_dhcp_status = FALSE;
            }
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI */

            if (dhcp_pend_status == DHCP_HAS_PENDED)
            {
                /* Post the notification semaphore */
                dhcp_pend_status = DHCP_HAS_NOT_PENDED;
                OSSemPost(dhcp_notify_sem); /* ULive01164599 */
                post_dhcp_status = FALSE;
            }

            if (post_dhcp_status == TRUE)
            {
            /*CQ861259: PDL - asset download stuck at 0% ..*/
            /* ULive01473062 */
    #ifdef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
                if(!strcmp(f_interface_name, CABLE_MODEM_IFACE_NAME) )
                {
                    ret_status = NWGetPhysicalMediaStatus(f_interface_name, &carrier_status);

                     if( (USHORT)NWS_OK == ret_status && NW_MEDIA_CARRIER_DETECTED == carrier_status )
                     {
                        PostDHCPSuccessStatus(); /* ULive01473062 : This will post to HTTP task,which will set ether_if_open to TRUE.When STB acquires a private IP address from CM,
                                                                     if this post is done then ether_if_open will be set to TRUE. Later when CM goes online,DHCP will start again to get a public IP.But ConfigEthTreckDhcp checks
                                                                     if ether_if_open is TRUE, DHCP will not happen and STB will not be able to acquire public IP.So post this event only after acquiring
                                                                     public IP from CM */
                     }
                }
                else
     #endif
                {
                     PostDHCPSuccessStatus();
                }
            }

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "DHCPNotifyCB",
                       "OSQEasyPost call return status : %d",
                       status));

#ifdef CORE_CONFIG_EXTERNAL_CABLE_MODEM

            pl.ifType = IP_IF_ETHERNET;
            pl.operStatus = IP_IF_UP;
            pl.event = IF_IP_ADDRESS_UPDATED;
            /*
            In case of external cable modem we would be giving the results in HTTP
            Netutils doesnt take any action when we update status with UNKOWN
            Once HTTP confirms that External CM has gone online we would give
            IP_ADDR_OK to all the observers
            */
            ip_status = NU_IP_STATUS_UNKNOWN;

            OSQEasyPostDlyLoop(&pl,
                                         sizeof(IP_PL_INTERFACE_STATUS),
                                         HTT_EV_QUEUE,
                                         IP_TASK,
                                         HTT_TASK,
                                         IP_EV_INTERFACE_STATUS,
                                         1,
                                         0);
#endif /* CORE_CONFIG_EXTERNAL_CABLE_MODEM */

        }

    }while(FALSE);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "DHCPNotifyCB",
                       "ip_status = %d",
                        ip_status));

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);

#ifdef REMOTE_PANORAMA
    if (NULL != boot_entry)
    {
        if ((NU_IP_EV_IPADDR_OK == ip_status)||
            (NU_IP_EV_IPADDR_ACQUIRED ==ip_status)||
            (NU_IP_EV_IPADDR_NEW_IP == ip_status)||
            (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status)||
            (NU_IP_EV_IPADDR_RENEWED == ip_status))
        {
            boot_entry->btuLanUpTime=OSTimeGet();
        }
        else if ((NU_IP_EV_CARRIER_LOST == ip_status) ||
                 (NU_IP_STATUS_ERROR == ip_status) ||
                 (NU_IP_STATUS_UNKNOWN == ip_status) ||
                 (NU_IP_EV_IPADDR_ACQ_TIMEOUT == ip_status) ||
                 (NU_IP_EV_IPADDR_NO_DNS == ip_status) ||
                 (NU_IP_EV_IPADDR_NO_GATEWAY == ip_status) ||
                 (NU_IP_EV_NO_LOCAL_ID == ip_status) ||
                 (NU_IP_EV_NO_OIG == ip_status) ||
                 (NU_IP_STATUS_ERROR == ip_status) ||
                 (NU_IP_STATUS_UNKNOWN == ip_status))
        {
            boot_entry->btuLanUpTime=0;
        }
    }
#endif /* REMOTE_PANORAMA */

    return;
}


/* ULive01473062 */
static void PostDHCPSuccessStatus()
{
    IP_PL_ETHERNET_DHCP_STATUS_UPDATE ether_dhcp_status;
    USHORT status = NOT_OK;

    ether_dhcp_status.dhcp_status = DHCP_SUCCESS;

    /* Post an event to http task to update the interface status */
    status = OSQEasyPost (&ether_dhcp_status,
                           sizeof (IP_PL_ETHERNET_DHCP_STATUS_UPDATE),
                           HTT_EV_QUEUE,
                           OSGetTaskID(),
                           HTT_TASK,
                           IP_EV_ETHERNET_DHCP_STATUS_UPDATE);
}

/******************************************************************************
 *
 *  Function Name : CORERequestEthernetRxDataBuffer
 *  Description   : Called by the hardware drivers to request a buffer to
 *                  place an incoming packet in. As this could be called from
 *                  within an ISR, we must use the method described in the
 *                  treck porting guide for chips that will not dismiss an
 *                  Interrupt without copying the data. The crystal LAN driver
 *                  is one such example.
 *
 *  Input Params  :
 *  Output Params : length  - Required size of the packet buffer (in bytes!)
 *                  buffer  - Address of the free buffer.
 *  Changes       :
 *  Returns       : OK/NOT_OK/NO_SPACE/PARAMETER_ERROR
 *
 ******************************************************************************/
HDI_STATUS CORERequestEthernetRxDataBuffer(USHORT length, void **buffer)
{
    HDI_STATUS hdi_status = OK;

    if(eth_info.oper_state == OFF)
    {
        hdi_status = NOT_OK;
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "CORERequestEthernetRxDataBuffer",
                           "Ethernet cable plugged out..."));
    }
    else
    {
        if ((length < ETHER_MIN_PACKET_SIZE) || (length > TM_ETHER_MAX_PACKET_CRC))
        {
            hdi_status = PARAMETER_ERROR;
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "CORERequestEthernetRxDataBuffer",
                               "PARAMETER_ERROR!"));
        }
        else
        {
            *buffer = (void *) tfPoolIsrGetBuffer(ether_if_handle, length);
            if ((*buffer) == NULL)
            {
                hdi_status = NO_SPACE;
                TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "CORERequestEthernetRxDataBuffer",
                                   "NO_SPACE !!!! ================ "));
            }
        }
    }

    if(hdi_status == OK)
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "CORERequestEthernetRxDataBuffer",
                           "PBuff=0x%X Size=%d - OK",
                           *buffer, length));
    }

    return (hdi_status);
}

/******************************************************************************
 *
 *  Function Name : COREEthernetDataReceived
 *  Description   : Called by the hardware drivers to indicate reception of a
 *                  valid packet over the Ethernet interface
 *
 *                  An IP_EV_EN_DATA_RECEIVED is sent to the IP TASK to
 *                  minimise processing in the hardware drivers context.
 *
 *  Input Params  : buffer  - Address of the buffer containing the data
 *                  length  - The number of bytes of received data
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
HDI_STATUS COREEthernetDataReceived(UBYTE *buffer, USHORT length)
{
    IP_PL_EN_DATA_RECEIVED payload;
    OS_STATUS os_status;

    payload.buffer = buffer;
    payload.length = length;

    if((os_status = OSQEasyPost(&payload,
                                              sizeof(IP_PL_EN_DATA_RECEIVED),
                                              IP_EV_QUEUE,
                                              OSGetTaskID(),
                                              IP_TASK,
                                              IP_EV_EN_DATA_RECEIVED)) != OS_NO_ERR)
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "COREEthernetDataReceived",
                           "OSQEasyPost() failure - %u",
                           os_status));
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "COREEthernetDataReceived",
                           "IP_EV_EN_DATA_RECEIVED posted buffer = 0x%X Len = %d",
                           buffer, length));
    }

    return (OK);
}

/******************************************************************************
 *
 *  Function Name : COREEthernetDataSent
 *  Description   : Called by the hardware drivers to indicate that a packet
 *                  of data has completed transmission.
 *                  An IP_EV_EN_DATA_SENT is sent to the IP TASK to minimise
 *                  processing in the hardware drivers context.
 *
 *  Input Params  : buffer  - Address of the buffer previously passed to the
 *                            driver in a call to HDIDocsisCMSend
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
HDI_STATUS COREEthernetDataSent(UBYTE *buffer)
{
    OSSemPost(tx_ready);
    GenEthDataSentEv(buffer);
    return (OK);
}

#ifndef CDI
/******************************************************************************
 *
 *  Function Name : HandleHdiEvEthernetStatus
 *  Description   : Called from the IpTask to handle this event from the
 *                  HDI Ethernet driver. The event contains the response
 *                  to a call to the driver's HDIEthernetOpen() function.
 *
 *  Input Params  : payload containing MTU, queue_depth and
 *                  HDI_STATUS
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HandleHdiEvEthernetStatus(HDI_PL_ETHERNET_STATUS *payload)
{
    IP_PL_INTERFACE_STATUS pl;
    NU_IP_STATUS ip_status;

    /* Check for spurious events */
    if(eth_info.oper_state != ((payload->status == OK) ? ON : OFF))
    {
        eth_info.oper_state = ((payload->status == OK) ? ON : OFF);
        eth_info.mtu = payload->mtu;
        eth_info.q_depth = payload->queue_depth;

        TRECK_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "HandleHdiEvEthernetStatus",
                        "HDI_EV_ETHERNET_STATUS - payload->status = %d oper_state : %s MTU = %d QD = %d",
                        payload->status,
                        (ON == eth_info.oper_state) ? "ON" : "OFF",
                        payload->mtu,
                        payload->queue_depth));

        if(eth_info.oper_state == ON)
        {
            /* Send event to HTTP task to tell it the interface is UP. */
            pl.ifType = IP_IF_ETHERNET;
            pl.operStatus = IP_IF_UP;
            pl.event = IF_CARRIER_DETECTED;
            ip_status = NU_IP_EV_CARRIER_DETECTED;
        }
        else
        {
            /* Send event to HTTP task to tell it the interface is UP. */
            pl.ifType = IP_IF_ETHERNET;
            pl.operStatus = IP_IF_DOWN;
            pl.event = IF_CARRIER_DETECTED;
            ip_status = NU_IP_EV_CARRIER_LOST;
        }

        NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);

        OSQEasyPostDlyLoop(&pl, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE,
                                       IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);
    }
    else
    {

        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "HandleHdiEvEthernetStatus",
                            "HDI_EV_ETHERNET_STATUS (State = Previous State) - oper_state : %d MTU = %d QD = %d",
                            eth_info.oper_state,
                            payload->mtu,
                            payload->queue_depth));
    }
}
#endif

#ifdef CDI
/**********************************************************************
 *
 *  Function Name : HandleIPNwDevStatus
 *  Description   : Called from the IpTask to handle IP_EV_NW_DEV_STATUS event from the
 *                      service monitor CORENotifyNetworkDeviceStatus(). This callback is called by
 *                      SHIM to notify the Network Device status. This is the response from SHIM to
 *                      a call to the SHIM function OSWEnableNetworkDeviceMonitoring().
 *
 *  Input Params  : payload containing MTU, queue_depth and
 *                  HDI_STATUS
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 **********************************************************************/
void HandleIPNwDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload)
{
    IP_PL_INTERFACE_STATUS pl;
    NU_IP_STATUS ip_status;
#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
    IP_INTERFACE_USED current_ip_interface;
    PNP_NETWORK_DEVICE_INFO *pnp_nw_dev_info = NULL;
    STATUS ret_value = NOT_OK;
#endif

    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIPNwDevStatus","enter"));

#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI

    GetCurrentInterfaceUsed(&current_ip_interface);
    if((current_ip_interface == NONE) || (current_ip_interface == ETHERNET))
    {
#endif
#if defined(SNMP_USED) && !defined(TRECK_DHCP_CLIENT_CDI)
        if(payload->carrier_status == NW_DEV_CARRIER_DETECTED)
        {
            /* Signal SNMP task to start running if this is the first time an IP address
                has been assigned to this interface
            */
            if (f_initialisation == TRUE)
            {
                OSSemPost(g_snmp_start_sem);
                f_initialisation = FALSE;
            }
        }
#endif

        /* Check for spurious events */
        if(eth_info.oper_state != ((payload->carrier_status == NW_DEV_CARRIER_DETECTED) ? ON : OFF))
        {
            eth_info.oper_state = ((payload->carrier_status == NW_DEV_CARRIER_DETECTED) ? ON : OFF);

#ifdef TRECK_DHCP_CLIENT_CDI
            eth_info.mtu = 1500;
            eth_info.q_depth = 1;
#endif
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HandleIPNwDevStatus",
                                "IP_EV_NW_DEV_STATUS -payload->iface_name = %s - payload->carrier_status = %d - oper_state : %s",
                                payload->iface_name,
                                payload->carrier_status,
                                (ON == eth_info.oper_state) ? "ON" : "OFF"));

            if(ON == eth_info.oper_state)
            {
                /* Send event to HTTP task to tell it the interface is UP. */
                pl.ifType = IP_IF_ETHERNET;
                pl.operStatus = IP_IF_UP;
                pl.event = IF_CARRIER_DETECTED;
                ip_status = NU_IP_EV_CARRIER_DETECTED;

#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
                current_ip_interface = ETHERNET;
                SetCurrentInterfaceUsed(current_ip_interface);
#endif

#ifndef TRECK_DHCP_CLIENT_CDI
                /*
                In Case of Get VOD and Aster VOD we would be getting this status once cable
                modem goes online so give status OK to all listeners
                */
                ip_status = NU_IP_EV_IPADDR_OK;
#endif

#ifdef TRECK_DHCP_CLIENT_CDI
#ifndef CORE_CONFIG_INTERNAL_CABLE_MODEM
               /*broadcast entry need to be updated when any interface (eth0/wlan0) is UP,
                 to discover the STB in comapanion device  */
                AddBroadCastEntry(f_interface_name);
#endif /* CORE_CONFIG_INTERNAL_CABLE_MODEM */
#endif /* TRECK_DHCP_CLIENT_CDI */
            }
            else
            {
                /* Send event to HTTP task to tell it the interface is DOWN. */
                pl.ifType = IP_IF_ETHERNET;
                pl.operStatus = IP_IF_DOWN;
                pl.event = IF_CARRIER_DETECTED;
                ip_status = NU_IP_EV_CARRIER_LOST;

                /* In SkyMexico IPC network interface is disabled whenever RF cable (Moca) is removed
                So in that case set ethernet interface open status to FALSE */
#ifdef ENABLE_IP_CLIENT_ONEWAY
                SetEthernetInterfaceOpenStatus(FALSE);
#endif
#ifdef TRECK_DHCP_CLIENT_CDI
#ifndef CORE_CONFIG_INTERNAL_CABLE_MODEM
                /*resetting the interface to zero when interface(eth0/wlan0) is down*/
                AddIPInformation(0x0, 0, f_interface_name);
#endif /* CORE_CONFIG_INTERNAL_CABLE_MODEM */
#endif /* TRECK_DHCP_CLIENT_CDI */
            }
#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
            if(NONE == current_ip_interface)
            {
                /* CQ2099245 - pnp_nw_dev_info should be feteched based on sub device type.*/
                ret_value = PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_ETHERNET);

                if(ret_value == OK)
                {
                    IpPnPNetworkDeviceConfig(pnp_nw_dev_info->device_name);
                }
            }
            else
            {
                SetCurrentInterfaceUsed(NONE);
            }
            /* either ethernet is plugge-in first time or plugged-out and plugged-in
                again OR Network Device config has failed, so inform app abt ip interface status */
            if(((NOT_OK == ret_value) && (NONE == current_ip_interface)) ||
                (ETHERNET == current_ip_interface))
#endif
            {
                NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);
                OSQEasyPostDlyLoop(&pl,
                                             sizeof(IP_PL_INTERFACE_STATUS),
                                             HTT_EV_QUEUE,
                                             IP_TASK,
                                             HTT_TASK,
                                             IP_EV_INTERFACE_STATUS,
                                             1,
                                             0);
            }
        }
        else
        {

            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "HandleIPNwDevStatus",
                                "IP_EV_NW_DEV_STATUS (State = Previous State) - oper_state : %d MTU = %d QD = %d",
                                eth_info.oper_state,
                                eth_info.mtu,
                                eth_info.q_depth));
        }
#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
    }
#endif

    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIPNwDevStatus","end"));
    return;
}

#if defined(ENABLE_BRIDGE_SUPPORT)
void HandleIPNwSubDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload)
{
    IP_PL_SUB_INTERFACE_STATUS pl ={0};
    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIPNwSubDevStatus","enter"));
    if( payload->carrier_status == NW_SUB_DEV_CARRIER_DETECTED)
    {
        pl.operStatus = IP_SUB_IF_UP;
        OSQEasyPostDlyLoop(&pl,
                                 sizeof(IP_PL_SUB_INTERFACE_STATUS),
                                 HTT_EV_QUEUE,
                                 IP_TASK,
                                 HTT_TASK,
                                 IP_EV_SUB_INTERFACE_STATUS,
                                 1,
                                 0);
    }
    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIPNwDevStatus","end"));
    return;
}
#endif
#ifdef RETRIGGER_IP_ACQUISITION
void RetriggerIPAcquisition() {	
    HandleRetriggerIPAcquisition();
}
#endif
/**********************************************************************
 *
 *  Function Name : HandleRetriggerIPAcquisition
 *  Description   : Called from the IpTask to handle IP_EV_GATEWAY_CONN_FAILED event from the
 *                      service monitor CORENotifyNetworkDeviceStatus(). This callback is called by
 *                      SHIM to notify the Network Device status. This is the response from SHIM to
 *                      a call to the SHIM function OSWEnableNetworkDeviceMonitoring().
 *
 *  Input Params  : payload containing MTU, queue_depth and
 *                  HDI_STATUS
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 **********************************************************************/
void HandleRetriggerIPAcquisition(void)
{
    ULONG ret_ev = 0;
    STATUS status = NOT_OK;
#ifdef ENABLE_IP_CLIENT_ONEWAY
    STATUS nu_status;
    NU_IP_STATUS ip_status;
#endif

    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleRetriggerIPAcquisition","enter"));

    if (ON == eth_info.oper_state)
    {
#ifdef ENABLE_IP_CLIENT_ONEWAY
        /* If IP address aquisition is already in progress then just return */
        nu_status = NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0,&ip_status);
        if((nu_status == OK) && (ip_status == NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleRetriggerIPAcquisition","IP aquisition is already in progress"));
            return;
        }
#endif
        /* Post to HTTP task where we will diable DHCP/static */
        status = OSQEasyPostSync(NULL,
                                0,
                                HTT_EV_QUEUE,
                                OSGetTaskID(),
                                HTT_TASK,
                                IP_EV_RETRIGGER_IP_ACQUISITION,
                                &ret_ev,
                                NULL,
                                0);
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "HandleRetriggerIPAcquisition",
                            "IP_EV_NW_DEV_STATUS (State = Previous State) - oper_state : %d MTU = %d QD = %d",
                            eth_info.oper_state,
                            eth_info.mtu,
                            eth_info.q_depth));
    }

    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleRetriggerIPAcquisition","end"));
    return;
}
#endif /* CDI */

/******************************************************************************
 *
 *  Function Name : HandleIpEvEnDataSent
 *  Description   : Called from the IpTask.
 *                  This event is a result of the hardware drivers calling the
 *                  COREEthernetDataSent function.
 *
 *  Input Params  : payload containing the buffer previously passed to the
 *                  driver in a call to HDIEthernetSend
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HandleIpEvEnDataSent(IP_PL_EN_DATA_SENT *payload)
{
    EN_NETWORK_STATUS error;
    HDI_STATUS  status;

    status = HDIEthernetSendDone(payload->buffer,
                                                  GetPktDataLength(ether_if_handle),
                                                  &error);

    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "HandleIpEvEnDataSent",
                       "HDIEthernetSendDone - ret = %d",
                       status));

    if(status != OK)
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "HandleIpEvEnDataSent",
                           "HDIEthernetSendDone failure = %d", status));
    }

    tfSendCompleteInterface(ether_if_handle, TM_DEV_SEND_COMPLETE_APP);
}

/******************************************************************************
 *
 *  Function Name : HandleIpEvEnDataReceived
 *  Description   : Called from the IpTask. The received packet is passed
 *                  up to the IP stack from here.
 *
 *  Input Params  : payload containing the buffer previously passed to the
 *                  driver in a call to CORERequestEthernetRxDataBuffer
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HandleIpEvEnDataReceived(IP_PL_EN_DATA_RECEIVED *payload)
{
#ifdef SAMSUNG_ETH
    USHORT wLen;
    pl->length = RTL8019GetFrame(payload->buffer, &wLen);
#endif

    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "HandleIpEvEnDataReceived",
                       "pbuff=0x%X size=%d",
                       payload->buffer, payload->length));

    tfRecvInterface(ether_if_handle);
}

/******************************************************************************
 *
 *  Function Name : RestoreTxSemCount
 *  Description   : Restores original semaphore count of the Tx semaphore.
 *
 *  Input Params  : None
 *  Output Params : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void RestoreTxSemCount(void)
{
    USHORT sem_count;

    for (sem_count = 0; sem_count < eth_info.q_depth; sem_count++)
    {
        OSSemPost(tx_ready);
    }
}

/******************************************************************************
 *
 *  Function Name : GenEthDataSentEv
 *  Description   : Sends the IP_EV_EN_DATA_SENT event to the IP Task which,
 *                  completes the send by calling HDIEthernetSendDone()
 *
 *  Input Params  : buffer  - Address of the buffer previously passed to the
 *                            driver in a call to HDIEthernetSend
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void GenEthDataSentEv(UBYTE *buffer)
{
    IP_PL_EN_DATA_SENT payload;

    payload.buffer = buffer;

    (void)OSQEasyPost(&payload,
                                sizeof(IP_PL_EN_DATA_SENT),
                                IP_EV_QUEUE,
                                OSGetTaskID(),
                                IP_TASK,
                                IP_EV_EN_DATA_SENT);
}

/******************************************************************************
 *
 *  Function Name : GetPktDataLength
 *  Description   : Recovers the data length of the packet at the head of the
 *                  treck send queue.
 *                  WARNING: This function is dependent on internal treck
 *                  functions which are not part of the normal treck user API.
 *
 *  Input Params  : interfaceHandle  -  Treck interface handle
 *  Output Params : none
 *  Changes       :
 *  Returns       : data length
 *
 ******************************************************************************/
static USHORT GetPktDataLength(ttUserInterface if_handle)
{
    ttPacketPtr       ppacket;
    ttDeviceEntryPtr  pdev_entry;
    USHORT data_len = 0;

    pdev_entry = (ttDeviceEntryPtr)if_handle;

    tm_call_lock_wait(&(pdev_entry->devDriverLockEntry));

    ppacket = pdev_entry->devSendQueuePtr;

    if (ppacket != TM_PACKET_NULL_PTR)
    {
        data_len = (USHORT)(ppacket->pktLinkDataLength);
    }

    tm_call_unlock(&(pdev_entry->devDriverLockEntry));

    return (data_len);
}

/******************************************************************************
 *
 *  Function Name : IsIpAddressAcquired()
 *  Description   : This function checks all the interface types and returns TRUE if IP has been
 *                  assigned to any of the interface available.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : TRUE if IP has been acquired by any of the available interface types
 *                  or else FALSE.
 *
 ******************************************************************************/
BOOLEAN IsIpAddressAcquired(void)
{
    BOOLEAN ret_value = FALSE;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
    UBYTE indx;
    NU_INTERFACE_TYPE interface_type[NU_IF_TYPE_LAST_ENTRY] = { NU_IF_TYPE_UART,
                                                                                                  NU_IF_TYPE_ETHERNET_0,
                                                                                                  NU_IF_TYPE_ETHERNET_1,
                                                                                                  NU_IF_TYPE_ETHERNET_2,
                                                                                                  NU_IF_TYPE_ETHERNET_3,
                                                                                                  NU_IF_TYPE_WLAN_0,
                                                                                                  NU_IF_TYPE_USB,
                                                                                                  NU_IF_TYPE_IPSTN,
                                                                                                  NU_IF_TYPE_EPSTN,
                                                                                                  NU_IF_TYPE_USB_CDC_ACM
                                                                                                  };


    for(indx =0; indx < NU_IF_TYPE_LAST_ENTRY; indx++)
    {
        if(NUGetCurrentIPInterfaceStatus(interface_type[indx], &ip_status) == OK)
        {
            if((NU_IP_EV_IPADDR_OK == ip_status)||
               (NU_IP_EV_IPADDR_ACQUIRED == ip_status)||
               (NU_IP_EV_IPADDR_NEW_IP == ip_status)||
               (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status)||
               (NU_IP_EV_IPADDR_RENEWED == ip_status))
            {
                ret_value = TRUE;
                break;
            }
        }
    }

    return ret_value;
}

/******************************************************************************
 *
 *  Function Name : GetEthernetInterfaceStatus()
 *  Description   : Returns whether ethernet cable is plugged in or not.
 *
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : 0 or 1
 *
 ******************************************************************************/
USHORT GetEthernetInterfaceStatus(void)
{
    ETH_OPERATIONAL_STATUS   oper_state;

    oper_state = eth_info.oper_state == ON ?ON:OFF;
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "GetEthernetInterfaceStatus",
                       "operational status = %s\n",
                       oper_state== ON?"Connected":"Not Connected"));
    return (oper_state);
}

/* ULive01468488 */
/******************************************************************************
 *
 *  Function Name : GetInterfaceStatus()
 *  Description   : Returns the value of global eth_info.oper_state
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : OFF - 0/ ON - 1/ UNKNOWN - 2
 *
 ******************************************************************************/
ETH_OPERATIONAL_STATUS GetInterfaceStatus(void)
{
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "GetInterfaceStatus",
                       "operational status = %s\n",
                       eth_info.oper_state== ON?"Connected":"Not Connected or Unknown"));


    return (eth_info.oper_state);
}


/******************************************************************************
 *
 *  Function Name : IsEthernetInterfaceOpen
 *  Description   : Returns whether ethernet i/f is usable with an IP address.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN IsEthernetInterfaceOpen(void)
{
    return ether_if_open;
}

/******************************************************************************
 *
 *  Function Name : SetEthernetInterfaceOpenStatus
 *  Description   : sets the ethernet interface open to either TRUE or FALSE
 *
 *  Input Params  : Value - TRUE/FALSE
 *  Output Params : none
 *  Changes       : ether_if_open
 *  Returns       : None
 *
 *****************************************************************************/
/*CQ861259: PDL - asset download stuck at 0% ..*/
void SetEthernetInterfaceOpenStatus(BOOLEAN value)
{
    ether_if_open = value;

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "SetEthernetInterfaceOpenStatus" ,
               "ether_if_open: %s",
               ether_if_open == TRUE?"TRUE":"FALSE"));
}

/******************************************************************************
 *
 *  Function Name : GetEthernetIfHandle()
 *  Description   : Gets the TRECK interface handle for Ethernet.
 *
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : Ethernet interface handle
 *
 ******************************************************************************/
ttUserInterface GetEthernetIfHandle(void)
{
    ttUserInterface if_handle = NULL;

#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
    IP_INTERFACE_USED currentInterfaceUsed;

    GetCurrentInterfaceUsed(&currentInterfaceUsed);

    switch(currentInterfaceUsed)
    {
        case USB_ETHERNET:
            if(f_nw_device_carrier_status == ON)
            {
                if_handle = nw_device_handle;
            }
        break;

        case ETHERNET:
        default:
            if(ON == eth_info.oper_state)
            {
                if_handle = ether_if_handle;
            }
        break;

    }
#else
    /* CQ899404 */
    if( NULL != ether_if_handle )
    {
        if_handle = ether_if_handle;
    }

#endif
    return(if_handle);
}

/******************************************************************************
 *
 *  Function Name : GetEthernetIPAddress()
 *  Description   : Gets the IP address for Ethernet interface.
 *
 *
 *  Input Params    : none
 *  Output Params  : none
 *  Changes            :
 *  Returns             : Ethernet interface IP address
 *
 ******************************************************************************/
STATUS GetEthernetIPAddress(UBYTE *ipaddr_str)
{
    STATUS status = NOT_OK;
    ttUserInterface ethernet_if_handle;
    ttUserIpAddress ip_address;

    ethernet_if_handle = (ttUserInterface)GetEthernetIfHandle();

    if(ethernet_if_handle != NULL)
    {
        if((status = tfGetIpAddress(ethernet_if_handle, &ip_address, 0)) == TM_ENOERROR)
        {
            tfInetToAscii(ip_address, (char *)ipaddr_str);

            status = OK;

            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "GetEthernetIPAddress",
                               "IP ADDR : %s\n",
                               ipaddr_str));
        }
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "GetEthernetIPAddress",
                           "Failed to get the IP Address\n"));
    }

    return (status);
}

#ifdef TRECK_DHCP_CLIENT_CDI
/******************************************************************************
 *
 *  Function Name : AddIPInformation
 *  Description   : This function adds Default Gateway entry to linux ip stack
 *                  Caller :: DhcpCBnotify() and openEthernet with false as argument
 *                  Incase of cdi boxes calls network wrapper to add route entry to
 *                  linux route entry. Inline function since it only adds few parameters
 *                  and calls network wrapper.
 *
 *  Input Params  : NW_LONG_T my_ip_addr,NW_LONG_T ip_netmask, ip address in network format.
 *                  Netmask with number of continous ones in subnet mask
 *                  iface_name - interface name
 *  Output Params : None
 *  Changes       : Initial first draft by srini
 *  Returns       : if treck dhcp used returns value from network wrapper else
 *                  returns ok.
 *
 ******************************************************************************/
static STATUS AddIPInformation(LONG my_ip_addr, LONG ip_netmask, NW_IFACE_NAME iface_name)
{
    STATUS ret_status = NOT_OK;
    NW_IP_ADDR ip_addr;

    ip_addr.type = AF_INET;
    ip_addr.address.ipv4_addr = my_ip_addr;

    if(NWS_OK == NWSetIfaceIPAddrs(iface_name,
                                                      &ip_addr,
                                                      ip_netmask))
    {
        ret_status = OK;
    }
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "AddIPInformation",
                       "ret_status : %d for Interface : %s \n", ret_status, iface_name));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : AddDefaultGateway
 *  Description   : This function adds Default Gateway entry to linux ip stack
 *                  Caller :: DhcpCBnotify() and openEthernet with false as argument
 *                  Incase of cdi boxes calls network wrapper to add route entry to
 *                  linux route entry. Inline function since it only adds few parameters
 *                  and calls network wrapper.
 *
 *  Input Params  : NW_LONG_T ip_gateway, gateway address in network format.
 *                  iface_name - interface name
 *  Output Params : Return status from network wrapper
 *  Changes       :
 *  Returns       : if treck dhcp used returns value from network wrapper else
 *                  returns ok.
 *
 ******************************************************************************/
static STATUS AddDefaultGateway(LONG ip_gateway, NW_IFACE_NAME iface_name)
{
    STATUS ret_status = NOT_OK;
    NW_IP_ADDR ip_addr;

    ip_addr.type = AF_INET;
    ip_addr.address.ipv4_addr = ip_gateway;

    if(NWS_OK == NWSetDefaultGW(iface_name, &ip_addr))
    {
        ret_status = OK;
    }
#ifndef ENABLE_NFS_MOUNT_DBG
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "AddDefaultGateway",
                       "ret_status : %d for Interface : %s \n", ret_status, iface_name));
#endif /* ENABLE_NFS_MOUNT_DBG */

    return ret_status;
}

#if ((defined (DISABLE_TRECK_DNS_CLIENT)) || (defined(UPDATE_DNS_INFO_IN_LINUX_CONFIG)))

/******************************************************************************
 *
 *  Function Name : AddDnsInformation
 *  Description   : This function adds Default Gateway entry to linux ip stack
 *                  Caller :: DhcpCBnotify() and openEthernet with false as argument
 *                  Incase of cdi boxes calls network wrapper to add route entry to
 *                  linux route entry. Inline function since it only adds few parameters
 *                  and calls network wrapper.
 *
 *  Input Params  : NW_LONG_T ip_dnsAddr1,NW_LONG_T ip_dnsAddr2, DNS address in network format.
 *
 *  Output Params : None
 *  Changes       : Initial first draft by srini
 *  Returns       : if treck dhcp used returns value from network wrapper else
 *                  returns ok.
 *
 ******************************************************************************/
static STATUS AddDnsInformation(LONG ip_dns_addr_1, LONG ip_dns_addr_2)
{
    STATUS ret_status = NOT_OK;
    NW_IP_ADDR dns_ip_addr[2] = {0, {0}};
    NW_UINT8_T num_addresses = 0;

    if(0 != ip_dns_addr_1)
    {
        num_addresses++;

        if(ip_dns_addr_2 != 0)
        {
            num_addresses++;
        }
    }

    if(num_addresses != 0)
    {
        dns_ip_addr[0].type = AF_INET;
        dns_ip_addr[1].type = AF_INET;
        dns_ip_addr[0].address.ipv4_addr = ip_dns_addr_1;
        dns_ip_addr[1].address.ipv4_addr = ip_dns_addr_2;

        if(NWS_OK == NWSetDNSServers(dns_ip_addr, num_addresses))
        {
            ret_status = OK;
        }
    }
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "AddDnsInformation",
                       "ret_status : %d  \n", ret_status));

    return ret_status;
}

#endif
/******************************************************************************
 *
 *  Function Name : AddBroadCastEntry
 *  Description   : This function adds the requried broadcast entry for allowing
 *                  Broadcast for DHCP client. This just acts as a wrapper for
 *                  function in network wrapper
 *
 *  Input Params  : None
 *
 *  Output Params : Return status from network wrapper
 *  Changes       :
 *  Returns       : if treck dhcp used returns value from network wrapper else
 *                  returns ok
 *
 ******************************************************************************/
static STATUS AddBroadCastEntry(NW_IFACE_NAME iface_name)
{
    STATUS ret_status = NOT_OK;

    if(NWS_OK == NWSetBroadcastRoute(iface_name))
    {
        ret_status = OK;
    }

    return ret_status;
}
#endif /* End of TRECK_DHCP_CLIENT_CDI */

STATUS NwInterfaceUp(UBYTE *iface_name)
{
    STATUS ret_status = NOT_OK;
    char interface_name[NW_IFACE_NAMESIZE];

#ifdef TRECK_DHCP_CLIENT_CDI
    GetDefaultIfaceName(interface_name);
    ret_status = AddBroadCastEntry(interface_name);
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "NwInterfaceUp",
                       "iface_name : %s  \n", iface_name));
#endif
    return ret_status;
}


STATUS NwInterfaceDown(UBYTE *iface_name)
{
    STATUS ret_status = NOT_OK;
    char interface_name[NW_IFACE_NAMESIZE];
    
    GetDefaultIfaceName(interface_name);
    if(NWS_OK == NWSetBroadcastRouteDown(interface_name))
    {
        ret_status = OK;
    }
    
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "NwInterfaceDown",
                       "iface_name : %s   ret_status = %d\n", iface_name,ret_status));
    return ret_status;
}
/******************************************************************************
 *
 *  Function Name : CalculateNumberOfOnes
 *  Description   : This function calculates the number of ones set in the
 *                  ULONG supplied as input.
 *
 *  Input Params  : LONG number
 *
 *  Changes       :
 *  Returns       : Returns number of ones set.
 *
 ******************************************************************************/
static LONG CalculateNumberOfOnes(LONG number)
{
    LONG count = 0;

    while(number)
    {
        count++;
        number &= (number - 1);
    }

    return count;
}
/*******************************************************************************
 *
 *  Function Name : GetDefaultIfaceName
 *  Description      : Returns the name of default interface.
 *
 *  Parameters      : iface_name [OUT] - Name of the interface
 *
 *  Changes         : None
 *  Returns          : OK         - On Success
 *                        NOT_OK  - On Failure
 ******************************************************************************/
STATUS GetDefaultIfaceName(UBYTE *iface_name)
{
    STATUS status = NOT_OK;

    if((iface_name != NULL) && (f_interface_name[0] !='\0'))
    {
        memcpy((char *)iface_name, (char *)f_interface_name, MAX_IFACE_NAME_LENGTH);
        status = OK;
        TRECK_MSG((CORE_SEVERITY_NONE,
           INS_FILE_LINE,
           "GetDefaultIfaceName",
           "iface_name [%s]",iface_name));
    }
    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "GetDefaultIfaceName",
               "status",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetIfaceNameByIndex
 *  Description      : Returns the name of default interface.
 *
 *  Parameters      : 	iface_index [ IN ] enum value of the interface
 *						iface_name [OUT] - Name of the interface
 *
 *  Changes         : None
 *  Returns          : OK         - On Success
 *                        NOT_OK  - On Failure
 ******************************************************************************/
#ifdef ENABLE_IPV6_SUPPORT
STATUS GetIfaceNameByIndex(UBYTE *iface_name,USHORT iface_index)
{
    STATUS status = NOT_OK;
    switch(iface_index)
    {
        case NW_DEFAULT_INTERFACE:
        {
            status = GetDefaultIfaceName(iface_name);
        }
        break;
        case NW_ETHERNET_0:
        case NW_WIFI:
        case NW_STB_CM_0:
 		/* Defined for future use */
        break;
    }
    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : SetDefaultIfaceName
 *  Description      : Sets the name of defualt interface.
 *
 *  Parameters      : iface_name [IN] - Name of the interface
 *
 *  Changes          : Updates the f_interface_name with proper interface name.
 *  Returns           : OK         - On Success
 *                         NOT_OK  - On Failure
 ******************************************************************************/
STATUS SetDefaultIfaceName(UBYTE *iface_name)
{
    STATUS status = NOT_OK;

    if((iface_name != NULL) && (iface_name[0] != '\0'))
    {
        memcpy((char *)f_interface_name, (char *)iface_name, MAX_IFACE_NAME_LENGTH);
        status = OK;
#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
        f_iface_select_flag = TRUE;
#endif /* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)*/
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsCableModemConfigured
 *  Description      : This function will return boolean value indicating whether
 *                         cable modem is configured or not
 *
 *
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns        : FALSE - if cable modem is not configured
 *                      TRUE  - if cable modem is configured
 ******************************************************************************/
BOOLEAN IsCableModemConfigured(void)
{
    return(is_cm_interface);
}

#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
/*******************************************************************************
 *
 *  Function Name : SetDiagInterfaceConfig
 *  Description      : This function sets interface configuration for diagnostics.
 *
 *  Parameters      : iface_name [IN] - Name of the interface
 *
 *  Changes         : updates is_cm_interface flag as per configured interface name.
 *  Returns          : None
 *
 ******************************************************************************/
void SetDiagInterfaceConfig(UBYTE *iface_name)
{
    if(0 == strcmp((char *)CABLE_MODEM_IFACE_NAME, (char *)iface_name))
    {
        is_cm_interface = TRUE;
    }
    else
    {
        is_cm_interface = FALSE;
    }
}
#endif /* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH) */

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
/******************************************************************************
 *
 *  Function Name : InitialiseNetworkDevice
 *  Description   : Createa new semaphore for dhcp configuration and
                    Initialises Interfaces
 *
 *  Input Params  : interfaceName - device interface name
 *
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
STATUS InitialiseNetworkDevice(UBYTE *interfaceName)
{
    STATUS status = NOT_OK;
    ULONG error_code = TM_ENOERROR;
#ifdef TRECK_DHCP_CLIENT_CDI
    NW_HW_ADDR hw_address;
#endif

    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "InitialiseNetworkDevice",
                       "start"));

    if((NULL == dev_dhcp_notify_sem) &&
        (interfaceName != NULL))
    {
        /* Create DHCP Notify Semaphore */
        if((dev_dhcp_notify_sem = OSSemCreate(0)) != NULL)
        {
            if (NULL == device_link_layer)
            {
                device_link_layer = tfUseEthernet();

                if(device_link_layer)
                {
                    if(NULL == nw_device_handle)
                    {
                        nw_device_handle = tfAddInterface((BYTE *)interfaceName,
                                                          device_link_layer,
                                                          (ttDevOpenCloseFuncPtr)PnPNetworkDeviceOpen,
                                                          (ttDevOpenCloseFuncPtr)PnPNetworkDeviceClose,
                                                          (ttDevSendFuncPtr)PnPNetworkDeviceSend,
                                                          (ttDevRecvFuncPtr)PnPNetworkDeviceRecv,
                                                           NULL,
                                                          (ttDevIoctlFuncPtr)EthernetDrvIoctl,
                                                          (ttDevGetPhysAddrFuncPtr)EthernetGetPhyAddr,
                                                          (int *)&error_code);

                        if((error_code != TM_ENOERROR) && (error_code != TM_EALREADY))
                        {
                            TRECK_MSG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               "InitialiseNetworkDevice",
                                               "tfAddInterface() failure - %u",
                                       error_code));
                        }
                        else
                        {
#ifdef TRECK_DHCP_CLIENT_CDI
                            if((NWS_OK == NWInitialise()) &&
                               (NWS_OK == NWGetIfaceHWAddr(interfaceName,
                                                           &hw_address)))
                            {
                                /* Time being - setting a dummy MAC address.
                                   This is not supposed to be used by TRECK anyways */
                                eth_info.mac_addr[0] = hw_address.address.ethernet[0];
                                eth_info.mac_addr[1] = hw_address.address.ethernet[1];
                                eth_info.mac_addr[2] = hw_address.address.ethernet[2];
                                eth_info.mac_addr[3] = hw_address.address.ethernet[3];
                                eth_info.mac_addr[4] = hw_address.address.ethernet[4];
                                eth_info.mac_addr[5] = hw_address.address.ethernet[5];

                                f_nw_device_initialised = TRUE;

#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG
                                /*
                                    New ip helper in linux doesnt give all the route entries
                                    this is just added so that we have atleast one default
                                    entry in the routing table and next call to
                                    AddDefaultGateway() doesnt fail.
                                */
                                if (FALSE == pnp_dev_route_added)
                                {
                                    AddIPInformation(0x0, 0, interfaceName);/*We need to initialize the box with ip 0
                                                          before setting broadcast route*/
                                    AddBroadCastEntry(interfaceName);
                                }
#endif
                                status = OK;
                            }
                            else
                            {
                                TRECK_MSG((CORE_SEVERITY_NONE,
                                                   INS_FILE_LINE,
                                                   "InitialiseNetworkDevice",
                                                   "Unable to obtain MAC address"));

                                status = NOT_OK;
                            }
#else
                                f_nw_device_initialised = TRUE;
                                status = OK;
#endif

                                TRECK_MSG((CORE_SEVERITY_NONE,
                                                   INS_FILE_LINE,
                                                   "InitialiseNetworkDevice",
                                                   "MAC Address = 0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x",\
                                                    eth_info.mac_addr[0],\
                                                    eth_info.mac_addr[1],\
                                                    eth_info.mac_addr[2],\
                                                    eth_info.mac_addr[3],\
                                                    eth_info.mac_addr[4],\
                                                    eth_info.mac_addr[5]));
                        }
                    }
                }
                else
                {
                    TRECK_MSG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       "InitialiseNetworkDevice",
                                       "tfUseEthernet() failure "));
                }
            }
        }
        else
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "InitialiseNetworkDevice",
                               "Semaphore creation error "));
        }
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "InitialiseNetworkDevice",
                           "Semaphore already created "));
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "InitialiseNetworkDevice",
                       "ret_val = %d",
                        status));

    return status;
}

/******************************************************************************
 *
 *  Function Name : OpenNetworkDevice
 *  Description   : 1. If the carrier state is unknown then call shim interface
                       to start monitoring for the carrier state on particular
                       interface given by f_interface_name.
                    2. If the carrier state is ON then try to configure DHCP
 *
 *  Input Params  : interfaceName[IN]- pnp device interface name(ex: eth1, eth0)
 *  Output Params : NONE
 *  Changes       : NONE
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS OpenNetworkDevice(BOOLEAN dhcp_enable, UBYTE *interface_name)
{
    STATUS ret_val = NOT_OK;
    ULONG error_code = TM_ENOERROR;
    UBYTE sem_err;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
#ifdef TRECK_DHCP_CLIENT_CDI
    NW_STATUS ret_status;
#endif
#ifdef ENABLE_WIFI_SUPPORT
    BOOLEAN is_this_wifi = FALSE;
    BOOLEAN select_flag = FALSE;
    BOOLEAN availability_flag = FALSE;
#endif /*ENABLE_WIFI_SUPPORT*/

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "OpenNetworkDevice",
               "DHCP - %s",
               (TRUE == dhcp_enable)? "Enable" : "Disable"));

#ifdef ENABLE_WIFI_SUPPORT
    do
    {
        ret_val = OK;

         TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OpenNetworkDevice",
         "InterfaceName : %s",interface_name ));
        
        /* Checking whether the  given interface is WIFI. If not WIFI device skipping 
           all the checks needed for WIFI device */
        ret_val = WifiIsThisWifiDevice(interface_name, &is_this_wifi);
        if(OK != ret_val)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkDevice",
                    "WifiIsThisWifiDevice is failed = %d",ret_val));
        }

        
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OpenNetworkDevice",
                 "is_this_wifi : %d",is_this_wifi ));
        
        if(TRUE == is_this_wifi)
        {
            /* Check whether Wifi is selected as network device */
            ret_val = WifiGetDeviceSelection(&select_flag);
            if(OK != ret_val)
            {
                TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkDevice",
                    "WifiGetDeviceSelection Failed status : %d",ret_val));
                break;
            }

            if(TRUE == select_flag)
            {
                /* Check whether Wifi is available to make network connection */
                ret_val = WifiGetAvailableStatus(&availability_flag);
                if(OK != ret_val)
                {
                    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkDevice",
                        "WifiGetAvailableStatus Failed status : %d",ret_val));
                    break;
                }
            }

            if((TRUE == select_flag) && (FALSE == availability_flag))
            {
                /* If the wifi device is selected as network device and
                 * it is not available for connection, do not make network connection now.
                 * network connection request will happen once wifi device is available
                 */
                TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkDevice",
                    "wifi device is not available for network connection"));
                ret_val = NOT_OK;
                break;
            }
        }
    }
    while(FALSE);
    if(OK != ret_val)
    {
        TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkDevice",
            "wifi device is not available for network connection now"));
    }
    else
#endif /*ENABLE_WIFI_SUPPORT*/
    if(interface_name != NULL)
    {
#ifdef TRECK_DHCP_CLIENT_CDI

       /* For CDI STBs, we use both Linux &
          TRECK IP Stack together. So, register
          Linux socket functions with SAL now */
        sal_lnx_register_socket_if();

        /* Initialise the state to ON -
           Cable plug-in, plug-out for CDI isn't available yet */
        if(dhcp_enable && ! pnp_dev_route_added)
        {
#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG
            AddIPInformation(0x0, 0, interface_name);/*We need to initialize the box with ip 0
                                      before setting broadcast route*/
           ret_status =  AddBroadCastEntry(interface_name);
           if(ret_status == OK)
           {
               pnp_dev_route_added = TRUE;
           }
#endif

        }
#endif

        if(FALSE == f_nw_device_initialised)
        {
            /*
                initialise device link layer , add interfaces ,network initialise etc
            */
            ret_val = InitialiseNetworkDevice(interface_name);
        }

        if(GetPnPNetworkDeviceCarrierStatus() == OFF)
        {

#ifdef ENABLE_WIFI_SUPPORT
           if(FALSE == is_this_wifi) /* OSWEnableNetworkDeviceMonitoring() is not required for WIFI */
#endif /*ENABLE_WIFI_SUPPORT*/
/* CQ 1115232  OSWEnableNetworkDeviceMonitoring is used for CDI boxes only */
#ifdef CDI
            {
                /*
                    Inform shim to start monitoring the network device for carrier status
                */
                TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "OpenNetworkDevice",
                           "calling OSWEnableNetworkDeviceMonitoring"));


                ret_val = (OSW_STATUS)OSWEnableNetworkDeviceMonitoring(interface_name);
                TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "OpenNetworkDevice",
                           "OSWEnableNetworkDeviceMonitoring ret_val = %d ",ret_val));
                 /*
                    OpenNetworkDevice should return OK if interface is successfully configured
                    else it should return NOT_OK. we are storing value of OSWEnableNetworkDeviceMonitoring()
                    so that we can get the same in logs for our reference.
                 */
            }
            ret_val = NOT_OK;
#endif
        }
        else
        {
            if(FALSE == nw_device_open)
            {
                tfPoolCreate(nw_device_handle,
                             NUM_FULL_ETH_RECV_BUF,
                             NUM_SMALL_ETH_RECV_BUF,
                             TM_ETHER_MAX_PACKET_CRC,
                             ETH_SMALL_BUFFER_SIZE,
                             0,
                             TM_POOL_REFILL_IN_LINE);

                /* 4 bytes of trailer for Ethernet packet CRC */
                tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE, (ttUser32Bit)ETHERNET_SEND_TRAILER_SIZE);

                tfSetIfMtu(nw_device_handle, eth_info.mtu);

                if(dhcp_enable)
                {
                    tfUseDhcp(nw_device_handle, (ttDevNotifyFuncPtr)DHCPNotifyCB);

                    error_code = tfOpenInterface(nw_device_handle,
                                                 0UL,
                                                 0UL,
                                                 TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                                 1);

                    if ((error_code != TM_EINPROGRESS) && (error_code != TM_ENOERROR))
                    {
                        ret_val = (USHORT)error_code;

                        TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "OpenNetworkDevice",
                                   "Interface open error - %d",
                                    error_code));
                    }
                    else
                    {
                        TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "OpenNetworkDevice",
                                   "Before sem pend"));

                        dev_dhcp_pend_status = DHCP_HAS_PENDED;

                        if(error_code == TM_EINPROGRESS)
                        {
                            NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_1,
                                               NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS);
                        }

                        /* changed from them timeout value 300 seconds to 30 seconds */
                        OSSemPend(dev_dhcp_notify_sem, (300 * ONE_SECOND), &sem_err);

                        if ((sem_err == OS_NO_ERR) && (f_nw_device_carrier_status == ON))
                        {
#ifdef ENABLE_WIFI_SUPPORT
                            if(TRUE == is_this_wifi)
                            {
                                ret_val = WifiSetDeviceState(f_interface_name, WIFI_DEV_STATE_NETWORKCONNECT);
                                if(OK != ret_val)
                                {
                                    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkDevice",
                                                    "WifiSetDeviceState Failed status : %d",ret_val));
                                }
                            }
#endif /*ENABLE_WIFI_SUPPORT*/
                            SetPnPNetworkDeviceOpenStatus(TRUE);
                            ret_val = OK;
                        }
                        else
                        {
                            tfCloseInterface(nw_device_handle);
                            tfPoolDelete(nw_device_handle);
                            ret_val = NOT_OK; /* Has to be replaced with the appropriate error code */
                            TRECK_MSG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       "OpenNetworkDevice",
                                       "DHCP Configuration timeout"));
                        }
                    }
                }
                else
                {
                        TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "OpenNetworkDevice",
                                   "DHCP Enable is FALSE "));

                }
#if defined (DEBUG_OVER_IP_USED) && !defined (CDI)
                if ((error_code != TM_EINPROGRESS) && (error_code != TM_ENOERROR))
                {
                    IpDebugPostEthSem();
                }
#endif
                if(ret_val == OK)
                {
                    ip_status = NU_IP_EV_IPADDR_NEW_IP;
                }
            }
            else
            {
    /*Ethernet is already open and configured well*/
                ip_status = NU_IP_EV_IPADDR_OK;
                ret_val = OK;
            }
        }
    }

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_1, ip_status);

    TRECK_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "OpenNetworkDevice",
                  " ret_val = %d",
                  ret_val));

    return ret_val;
}

/******************************************************************************
 *
 *  Function Name : CloseNetworkDevice
 *  Description   : close the interfaces opened and delete the pool created
 *
 *  Input Params  : interfaceName[IN]- pnp device interface name(ex: eth1)
 *
 *  Changes       : nw_device_open to FALSE
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
STATUS CloseNetworkDevice(UBYTE *interfaceName)
{
    STATUS ret_value = NOT_OK;

    if(interfaceName != NULL)
    {
        ret_value = (USHORT)tfCloseInterface(nw_device_handle);

        if(ret_value == OK)
        {
             tfPoolDelete(nw_device_handle);

             ret_value = OK;
        }
        else
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "CloseNetworkDevice",
                          " tfCloseInterface ret_val = %d",
                          ret_value));
        }
    }

    if(!GetPnPNetworkDeviceCarrierStatus())
    {
        pnp_dev_route_added = FALSE;
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "CloseNetworkDevice",
               " ret_val = %d",
               ret_value));

    return ret_value;
}

/******************************************************************************
 *
 *  Function Name : PnPNetworkDeviceOpen
 *  Description   : In OpenNetworkdevice func, we are enabling monitoring of
                    network device carrier status.So need to do anything here.
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Changes       :
 *  Returns       : TM_DEV_OKAY
 *
 ******************************************************************************/
static LONG PnPNetworkDeviceOpen(ttUserInterface if_handle)
{
    return TM_DEV_OKAY;
}

/******************************************************************************
 *
 *  Function Name : PnPNetworkDeviceClose
 *  Description   : In CloseNetworkDevice func, we are disabling monitoring of
                    network device carrier status.So need to do anything here.
 *
 *  Input Params  : Treck interface handle
 *  Output Params : NONE
 *  Changes       :
 *  Returns       : TM_DEV_OKAY
 *
 ******************************************************************************/
static LONG PnPNetworkDeviceClose(ttUserInterface if_handle)
{
    SetPnPNetworkDeviceOpenStatus(FALSE);

    return TM_DEV_OKAY;
}
/******************************************************************************
 *
 *  Function Name : PnPNetworkDeviceSend
 *  Description   : Nothing to do, just return error.
 *
 *  Input Params  : if_handle   -  The treck interface handle
 *                  pdata       -  Pointer to a packet
 *                  data_len    -  The length in bytes of the packet
 *                  flag        -  Scattered send flag
 *  Output Params : NONE
 *  Changes       :
 *  Returns       : TM_DEV_ERROR
 *
 ******************************************************************************/
static LONG PnPNetworkDeviceSend(ttUserInterface if_handle,
                                 BYTE TM_FAR *pdata,
                                 LONG data_len,
                                 LONG flag)
{
    return TM_DEV_ERROR;
}
/******************************************************************************
 *
 *  Function Name : PnPNetworkDeviceRecv
 *  Description   : Nothing to do, just return error.
 *
 *  Input Params  : if_handle   -  The treck interface handle
 *                  pdata       -  Pointer to a packet
 *                  data_len  -  The length in bytes of the packet
 *                  flag        -  Scattered send flag
 *  Output Params : NONE
 *  Changes       :
 *  Returns       : TM_DEV_ERROR
 *
 ******************************************************************************/
static LONG PnPNetworkDeviceRecv(ttUserInterface if_handle,
                                 BYTE TM_FAR *  TM_FAR * pdata,
                                 LONG TM_FAR *data_len,
                                 ttUserBufferPtr pbuff_handle)
{
    return TM_DEV_ERROR;
}

/******************************************************************************
 *
 *  Function Name : HandlePnPDeviceCarrierStatus
 *  Description   : If the carrier status is ON then configure DHCP
                    If the carrie status is OFF then close the interfaces
                    opened before.
 *
 *  Input Params  : carrier-status[IN]- carrier status of network device
                    interfaceName[IN]- pnp device interface name(ex: eth1)
 *  Output Params : NONE
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS HandlePnPDeviceCarrierStatus(NW_DEVICE_CARRIER_STATUS carrier_status,
                                                                        UBYTE *interfaceName)
{
    STATUS ret_val = NOT_OK;
    IP_INTERFACE_USED currentIpInterface;

    /* Get Current IP Interface in USE */
    GetCurrentInterfaceUsed(&currentIpInterface);

    if(interfaceName != NULL)
    {
        if(f_nw_device_carrier_status != ((carrier_status == OK) ? ON : OFF))
        {
            f_nw_device_carrier_status = ((carrier_status == OK) ? ON : OFF);

            /* Update the ethernet device status */
            SetEthDeviceStatus(f_nw_device_carrier_status);

            if((OFF == f_nw_device_carrier_status) && !(NONE == currentIpInterface))
            {
                /* usb_ethernet is plugged-out , close treck interfaces opened */
                ret_val = IpPnPNetworkDeviceHangUp(FALSE,interfaceName);

            }
            else if(f_nw_device_carrier_status == ON)
            {
                /* set current interface used to usb_ethernet */
                SetCurrentInterfaceUsed(USB_ETHERNET);

                /* USB_ETHERNET is plugged-in , do dhcp configuration */
                ret_val = IpPnPNetworkDeviceConfig(interfaceName);

            }
        }
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "HandlePnPDeviceCarrierStatus",
               "ret_val = %d \n",
               ret_val));

    return ret_val;
}

/******************************************************************************
 *
 *  Function Name : GetPnPNetworkDeviceCarrierStatus
 *  Description   : returns pnp network device carrier status
 *
 *  Changes       : NONE
 *  Returns       : ON /OFF
 *
 ******************************************************************************/
USHORT GetPnPNetworkDeviceCarrierStatus(void)
{
    USHORT carrier_status;

    carrier_status = (USHORT)((f_nw_device_carrier_status == ON)?ON:OFF);

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "GetPnPNetworkDeviceCarrierStatus",
               "f_nw_device_carrier_status = %d \n",
               f_nw_device_carrier_status));

    return carrier_status;
}

/******************************************************************************
 *
 *  Function Name : SetPnPNetworkDeviceCarrierStatus
 *  Description   : Set pnp network device carrier status to ON/OFF
 *
 *  Input Params  :carrier_status[IN] - pnp device carrier status
 *  Changes       : f_nw_device_carrier_status

 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
void SetPnPNetworkDeviceCarrierStatus(NW_DEVICE_CARRIER_STATUS carrier_status)
{
    if(f_nw_device_carrier_status != ((carrier_status == NW_DEV_CARRIER_DETECTED) ? ON : OFF))
    {
        f_nw_device_carrier_status = ((carrier_status == NW_DEV_CARRIER_DETECTED) ? ON : OFF);
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "SetPnPNetworkDeviceCarrierStatus",
               "f_nw_device_carrier_status = %d \n",
               f_nw_device_carrier_status));

}

/****************************************************************************
 *
 *  Function Name : SetPnPNetworkDeviceOpenStatus
 *  Description   : Sets pnp network device open status to TRUE/FALSE
 *
 *  Input Params  : value[IN] - pnp device open status
 *  Changes       : nw_device_open

 *  Returns       : none
 *
 ****************************************************************************/
/*CQ861259: PDL - asset download stuck at 0% ..*/
void SetPnPNetworkDeviceOpenStatus(BOOLEAN value)
{
    nw_device_open = value;

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "SetPnPNetworkDeviceOpenStatus" ,
               "nw_device_open: %s",
               nw_device_open == TRUE?"TRUE":"FALSE"));
}

#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI */
/******************************************************************************
 *
 *  Function Name : GetNWDevTypeFromInterfaceName
 *  Description   : THis function maps interface name to device type. 
 *
 *  Input Params  : NONE
 *  Output Params : NONE
 *  Changes       :
 *  Returns       : return type of ENUM NW_DEVICE_TYPE
 *
 ******************************************************************************/
NW_DEV_TYPE GetNWDevTypeFromInterfaceName(void)
{
    NW_DEV_TYPE nw_dev_type = ETHERNET_DEV;

    if(strcmp(f_interface_name,"eth0") == 0)
    {
        nw_dev_type = ETHERNET_DEV;
    }
    else if(strcmp(f_interface_name,"eth1") == 0)
    {
        nw_dev_type = MOCA_DEV;
    }
    else if(strcmp(f_interface_name,"br0") == 0)
    {
        nw_dev_type = BRIDGE_DEV;
    }
    else if(strcmp(f_interface_name,"wlan0") == 0)
    {
        nw_dev_type = WIFI_DEV;
    }
    return nw_dev_type;
}

/****************************************************************************
 *
 *  Function Name : CloseNetwork
 *  Description   : Close the network drivers
 *
 *  Input Params  : none
 *  Changes       :

 *  Returns       : none
 *
 ****************************************************************************/
void CloseNetwork(void)
{
    NWTerminate(); /* CQ1289146 */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
    f_nw_device_initialised = FALSE;
#endif
}

