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
*  File Name           : trethdrv_co_if.c
*  Author              :
*  Originated          : 1 September 2016
*
*  Description         : Separate out funcitonality of trethdrv.c to support  multiple 
*                                   coexisting interfaces (under ENABLE_MULTI_IF_COEXISTENCE_SUPPORT)
*
*                                Features not supported yet:
*                                1) CABLE_RETURN_PATH
*                                2) CORE_CONFIG_NO_ETHERNET_INTERFACE
*                                3) CDI - Linux DHCP
*                                4) CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
*                                5) ENABLE_IP_HEARTBEAT_SUPPORT
*                                6) DEBUG_OVER_IP
*                                7) CORE_CONFIG_INTERNAL_CABLE_MODEM
*                                8) ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
*                                9) ENABLE_JUNGO_USB_SUPPORT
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
static BOOLEAN f_iface_select_flag[MAX_NUM_COEXISTING_INTERFACES] = {FALSE,FALSE};
static UBYTE f_interface_name[MAX_NUM_COEXISTING_INTERFACES][MAX_IFACE_NAME_LENGTH] = {{0},{0}};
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

STATUS OpenNetworkInterface(BOOLEAN dhcp_enable, NW_DEV_TYPE nw_dev_type);
static STATUS InitialiseNetworkInterface(NW_DEV_TYPE nw_dev_type);
STATUS CloseNetworkInterface(BOOLEAN forced_close, NW_DEV_TYPE nw_dev_type);
BOOLEAN IsEthernetInterfaceOpen(void);
void HandleHdiEvEthernetStatus(HDI_PL_ETHERNET_STATUS *payload);
void HandleIpEvEnDataSent(IP_PL_EN_DATA_SENT *payload);
void HandleIpEvEnDataReceived(IP_PL_EN_DATA_RECEIVED *payload);
UBYTE getDNSStartIndexFromNwDevType(NW_DEV_TYPE nw_dev_type);


static ETH_INFO eth_info[MAX_NUM_COEXISTING_INTERFACES] = {{UNKNOWN,"",0,0},{UNKNOWN,"",0,0}};
static ttUserInterface interface_handle[MAX_NUM_COEXISTING_INTERFACES] = {NULL, NULL};
static ttUserLinkLayer interface_link_layer[MAX_NUM_COEXISTING_INTERFACES] = {NULL, NULL};
static BOOLEAN  f_initialisation = TRUE, 
                             if_config[MAX_NUM_COEXISTING_INTERFACES]  = {FALSE,FALSE},   /* CQ 975389 */
                             if_open[MAX_NUM_COEXISTING_INTERFACES]  = {FALSE,FALSE},
                             f_interface_initialised[MAX_NUM_COEXISTING_INTERFACES]  = {FALSE,FALSE};

static OS_EVENT *dhcp_notify_sem[MAX_NUM_COEXISTING_INTERFACES] = {NULL, NULL};
static DHCP_PEND_STATUS dhcp_pend_status[MAX_NUM_COEXISTING_INTERFACES] = {DHCP_HAS_NOT_PENDED, DHCP_HAS_NOT_PENDED};

static OS_EVENT *tx_ready = NULL;

#ifdef TRECK_DHCP_CLIENT_CDI
static BOOLEAN route_added[MAX_NUM_COEXISTING_INTERFACES]  = {FALSE,FALSE};
#endif /* TRECK_DHCP_CLIENT_CDI */

#ifdef ENABLE_DYNAMIC_RETURNPATH
static STATUS ReInitializeNetworkInterface(NW_DEV_TYPE nw_dev_type);
#endif /* ENABLE_DYNAMIC_RETURNPATH */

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

static void RestoreTxSemCount(void);
static void GenEthDataSentEv(UBYTE *buffer);
static USHORT GetPktDataLength(ttUserInterface if_handle);
void SetEthernetInterfaceOpenStatus(BOOLEAN value, NW_DEV_TYPE nw_dev_type);
static LONG CalculateNumberOfOnes(LONG number);
void GetActiveInterfaceStatus(NW_DEV_TYPE *nw_dev_type);

#ifdef TRECK_DHCP_CLIENT_CDI
STATUS AddBroadCastEntry(NW_IFACE_NAME iface_name);
static STATUS AddIPInformation(LONG my_ip_addr, LONG ip_netmask, NW_IFACE_NAME iface_name);
static STATUS AddDefaultGateway(LONG ip_gateway, NW_IFACE_NAME iface_name);
#endif /* TRECK_DHCP_CLIENT_CDI */

#if ((defined (DISABLE_TRECK_DNS_CLIENT)) || (defined(UPDATE_DNS_INFO_IN_LINUX_CONFIG)))
static STATUS AddDnsInformation(LONG ip_dns_addr_1, LONG ip_dns_addr_2);
#endif


#if ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI)))
static STATUS ConfigEthTreckDhcp( NW_DEV_TYPE nw_dev_type);
static ULONG ConfigureTreckStackDHCPAndTrigger(NW_DEV_TYPE nw_dev_type);
static STATUS ConfigEthStaticIP(NW_DEV_TYPE nw_dev_type);
static ETH_OPERATIONAL_STATUS GetCableConnectivityStatus(NW_DEV_TYPE nw_dev_type);
/* ULive01468488 */
ETH_OPERATIONAL_STATUS GetInterfaceStatus(NW_DEV_TYPE nw_dev_type);
static void PrepareIPInfo(NW_DEV_TYPE interface_type);

#endif /* ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI))) */

void HandleIPNwDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload, NW_DEV_TYPE nw_device_type);
void HandleRetriggerIPAcquisition(void);

/* ULive01473062 */
static void PostDHCPSuccessStatus(NW_DEV_TYPE nw_dev_type) ;
IP_IF_TYPE ConvertNWDevTypeToIFType (NW_DEV_TYPE nw_dev_type);
NW_DEV_TYPE DetermineNWDevTypeFromIFHandle (ttUserInterface if_handle);
NU_INTERFACE_TYPE ConvertNWDevTypeToNUIntType (NW_DEV_TYPE nw_dev_type);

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
void SetEthDeviceStatus(ETH_OPERATIONAL_STATUS eth_op_status  , NW_DEV_TYPE nw_dev_type)
{
    if(nw_dev_type <= WIFI_DEV) /*EWC supports only ethernet or wifi as possible coexisting interfaces for now*/
    {
        eth_info[nw_dev_type].oper_state = eth_op_status;
        TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "SetEthDeviceStatus",
                       "eth_op_status : %d for Interface : %d \n", eth_op_status, nw_dev_type));
    }
}

#ifdef ENABLE_DYNAMIC_RETURNPATH
/******************************************************************************
 *
 *  Function Name : ReInitializeNetworkInterface
 *  Description   : This is used to reinit the ethernet interface.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : STATUS - OK/NOT_OK
 *
 ******************************************************************************/
 static STATUS ReInitializeNetworkInterface(NW_DEV_TYPE nw_dev_type)
 {
     HDI_STATUS hdi_status;
     STATUS status = NOT_OK;
     ULONG error_code = TM_ENOERROR;
#ifdef TRECK_DHCP_CLIENT_CDI
     NW_HW_ADDR hw_address;
#endif
#ifdef ENABLE_WIFI_SUPPORT
     BOOLEAN is_this_wifi = FALSE;
#endif /*ENABLE_WIFI_SUPPORT*/

 
     TRECK_MSG((CORE_SEVERITY_ENTRY,
                INS_FILE_LINE,
                "ReInitializeNetworkInterface",
                "start for Interface=%d",
                nw_dev_type));
     
     do
     {
         if ((NULL == interface_link_layer[nw_dev_type]) && (NULL == (interface_link_layer[nw_dev_type] = tfUseEthernet())))
         {
             TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ReInitializeNetworkInterface",
                                "tfUseEthernet() failure "));
             break;
         }
 
         if (NULL == interface_handle[nw_dev_type])
         {
            interface_handle[nw_dev_type] = tfAddInterface((char *)f_interface_name[nw_dev_type],
                                                 interface_link_layer[nw_dev_type],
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
                                    "ReInitializeNetworkInterface",
                                    "tfAddInterface() failure - %u",
                                    error_code));
                 break;
             }
         }
         else
         {
            /* Just update the interface name. */
            tfUpdateInterface(interface_handle[nw_dev_type], f_interface_name[nw_dev_type], (int *)&error_code);

             if((error_code != TM_ENOERROR) && (error_code != TM_EALREADY))
             {
                 TRECK_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "ReInitializeNetworkInterface",
                            "tfUpdateInterface() failure - %u",
                            error_code));
                 break;
             }
         }
  
#ifdef ENABLE_WIFI_SUPPORT
        status = WifiIsThisWifiDevice(f_interface_name[nw_dev_type], &is_this_wifi);
         if(OK != status)
         {
             TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReInitializeNetworkInterface",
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
            hdi_status = (OSW_STATUS)OSWEnableNetworkDeviceMonitoring(f_interface_name[nw_dev_type]);
         }
 
         if(hdi_status != OK)
         {
             TRECK_MSG((CORE_SEVERITY_NONE,
                                 INS_FILE_LINE,
                                 "ReInitializeNetworkInterface",
                                 "HDIEthernetInitialise failure "));
 
             /* Here if hdi_status is not equal to OK means lower layer is
              * failed to monitor for ETH status. So Core assumes that ethernet
              * is in OFF state
              */
             SetEthDeviceStatus(OFF, nw_dev_type);
             SetCurrentInterfaceType(IP_IF_INVALID);
             break;
         }
 
#ifdef TRECK_DHCP_CLIENT_CDI
        if(NWS_OK != NWGetIfaceHWAddr(f_interface_name[nw_dev_type], &hw_address))
         {
             TRECK_MSG((CORE_SEVERITY_NONE,
                                 INS_FILE_LINE,
                                 "ReInitializeNetworkInterface",
                                 "Unable to obtain MAC address"));
             break;
         }
         /* Time being - setting a dummy MAC address.
            This is not supposed to be used by TRECK anyways */
         eth_info[nw_dev_type].mac_addr[0] = hw_address.address.ethernet[0];
         eth_info[nw_dev_type].mac_addr[1] = hw_address.address.ethernet[1];
         eth_info[nw_dev_type].mac_addr[2] = hw_address.address.ethernet[2];
         eth_info[nw_dev_type].mac_addr[3] = hw_address.address.ethernet[3];
         eth_info[nw_dev_type].mac_addr[4] = hw_address.address.ethernet[4];
         eth_info[nw_dev_type].mac_addr[5] = hw_address.address.ethernet[5];
 
#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG
     /*
         New ip helper in linux doesnt give all the route entries
         this is just added so that we have atleast one default
         entry in the routing table and next call to
         AddDefaultGateway() doesnt fail.
     */
         if (FALSE == route_added[nw_dev_type])
         {
            /* We need to initialize the box with ip 0 before setting broadcast route */
            AddIPInformation(0x0, 0, f_interface_name[nw_dev_type]);
            AddBroadCastEntry(f_interface_name[nw_dev_type]);           
         }
#endif /* DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG */
 
         status = OK;
 
#else /*TRECK_DHCP_CLIENT_CDI*/
 
         status = OK;
 
#endif /* TRECK_DHCP_CLIENT_CDI */
 
         TRECK_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "ReInitializeNetworkInterface",\
                            "for interface=%d MAC Address = 0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x",\
                            nw_dev_type,\
                             eth_info[nw_dev_type].mac_addr[0],\
                             eth_info[nw_dev_type].mac_addr[1],\
                             eth_info[nw_dev_type].mac_addr[2],\
                             eth_info[nw_dev_type].mac_addr[3],\
                             eth_info[nw_dev_type].mac_addr[4],\
                             eth_info[nw_dev_type].mac_addr[5]));
 
     }while(FALSE);
 
     TRECK_MSG((CORE_SEVERITY_EXIT,
                        INS_FILE_LINE,
                        "ReInitializeNetworkInterface",
                        "ret_val = %d",
                         status));
 
     return status;
 }
#endif /* ENABLE_DYNAMIC_RETURNPATH */

static STATUS InitialiseNetworkInterface(NW_DEV_TYPE nw_dev_type)
{
    HDI_STATUS hdi_status;
    STATUS status = NOT_OK;
    ULONG error_code = TM_ENOERROR;
#ifdef TRECK_DHCP_CLIENT_CDI
    NW_HW_ADDR hw_address;
#endif
#ifdef ENABLE_WIFI_SUPPORT
    BOOLEAN is_this_wifi = FALSE;
#endif /*ENABLE_WIFI_SUPPORT*/


    TRECK_MSG((CORE_SEVERITY_ENTRY,
               INS_FILE_LINE,
               "InitialiseNetworkInterface",
               "start for Interface=%d",
               nw_dev_type));
    do
    {

        if(NULL != dhcp_notify_sem[nw_dev_type])
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "InitialiseNetworkInterface",
                               "Semaphore already created "));
            break;
        }

        if(NULL == (dhcp_notify_sem[nw_dev_type] = OSSemCreate(0)))
        {
            TRECK_MSG((CORE_SEVERITY_CRITICAL,
                               INS_FILE_LINE,
                               "InitialiseNetworkInterface",
                               "Semaphore creation error "));
            break;
        }

        if ((NULL == interface_link_layer[nw_dev_type]) && (NULL == (interface_link_layer[nw_dev_type] = tfUseEthernet())))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "InitialiseNetworkInterface",
                               "tfUseEthernet() failure "));
            break;
        }

        if(NULL == interface_handle[nw_dev_type])
        {
            interface_handle[nw_dev_type] = tfAddInterface((char *)f_interface_name[nw_dev_type],
                                                             interface_link_layer[nw_dev_type],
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
                               "InitialiseNetworkInterface",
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

#ifdef ENABLE_WIFI_SUPPORT
        status = WifiIsThisWifiDevice(f_interface_name[nw_dev_type], &is_this_wifi);

        if(OK != status)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitialiseNetworkInterface",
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
            hdi_status = (OSW_STATUS)OSWEnableNetworkDeviceMonitoring(f_interface_name[nw_dev_type]);
        }

        if(hdi_status != OK)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "InitialiseNetworkInterface",
                                "HDIEthernetInitialise failure "));

            /* Here if hdi_status is not equal to OK means lower layer is
             * failed to monitor for ETH status. So Core assumes that ethernet
             * is in OFF state
             */
            SetEthDeviceStatus(OFF, nw_dev_type);
            SetCurrentInterfaceType(IP_IF_INVALID);
            break;
        }

#ifdef TRECK_DHCP_CLIENT_CDI
        if(NWS_OK != NWGetIfaceHWAddr(f_interface_name[nw_dev_type], &hw_address))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "InitialiseNetworkInterface",
                                "Unable to obtain MAC address"));
            break;
        }
        /* Time being - setting a dummy MAC address.
           This is not supposed to be used by TRECK anyways */
        eth_info[nw_dev_type].mac_addr[0] = hw_address.address.ethernet[0];
        eth_info[nw_dev_type].mac_addr[1] = hw_address.address.ethernet[1];
        eth_info[nw_dev_type].mac_addr[2] = hw_address.address.ethernet[2];
        eth_info[nw_dev_type].mac_addr[3] = hw_address.address.ethernet[3];
        eth_info[nw_dev_type].mac_addr[4] = hw_address.address.ethernet[4];
        eth_info[nw_dev_type].mac_addr[5] = hw_address.address.ethernet[5];

        f_interface_initialised[nw_dev_type] = TRUE;

#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG
    /*
        New ip helper in linux doesnt give all the route entries
        this is just added so that we have atleast one default
        entry in the routing table and next call to
        AddDefaultGateway() doesnt fail.
    */
        if (FALSE == route_added[nw_dev_type])
        {
            /* We need to initialize the box with ip 0 before setting broadcast route */
            AddIPInformation(0x0, 0, f_interface_name[nw_dev_type]);
            AddBroadCastEntry(f_interface_name[nw_dev_type]);
        }
#endif /* DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG */

        status = OK;

#else /*TRECK_DHCP_CLIENT_CDI*/

        f_interface_initialised[nw_dev_type] = TRUE;
        status = OK;

#endif /* TRECK_DHCP_CLIENT_CDI */

        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "InitialiseNetworkInterface",\
                           "for interface=%d MAC Address = 0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x",\
                            nw_dev_type,\
                            eth_info[nw_dev_type].mac_addr[0],\
                            eth_info[nw_dev_type].mac_addr[1],\
                            eth_info[nw_dev_type].mac_addr[2],\
                            eth_info[nw_dev_type].mac_addr[3],\
                            eth_info[nw_dev_type].mac_addr[4],\
                            eth_info[nw_dev_type].mac_addr[5]));

    }while(FALSE);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "InitialiseNetworkInterface",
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
    return NOT_OK;
}

/******************************************************************************
 *
 *  Function Name : OpenNetworkInterface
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
STATUS OpenNetworkInterface(BOOLEAN dhcp_enable, NW_DEV_TYPE nw_dev_type)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_WIFI_SUPPORT
    BOOLEAN select_flag = FALSE;
    BOOLEAN availability_flag = FALSE;
#endif /*ENABLE_WIFI_SUPPORT*/
    TRECK_MSG((CORE_SEVERITY_ENTRY,
               INS_FILE_LINE,
               "OpenNetworkInterface",
               "DHCP - %s for Interface=%d",
               (TRUE == dhcp_enable)? "Enable" : "Disable",
               nw_dev_type));
    do
    {
#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
        if(FALSE == f_iface_select_flag[nw_dev_type])
        {
            SetEthDeviceStatus(OFF , nw_dev_type);

            TRECK_MSG((CORE_SEVERITY_ENTRY,
               INS_FILE_LINE,
               "OpenNetworkInterface",
               "f_interface_name is NULL"));
            break;
        }
#endif/* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)*/
#ifdef ENABLE_WIFI_SUPPORT
#ifndef ENABLE_DYNAMIC_RETURNPATH
        /* Check whether Wifi is selected as network device */
        status = WifiGetDeviceSelection(&select_flag);
        if(OK != status)
        {
            SetEthDeviceStatus(OFF , nw_dev_type);

            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkInterface",
                "WifiGetDeviceSelection Failed status : %d",status));
            break;
        }

        if(TRUE == select_flag)
        {
            /* Check whether Wifi is available to make network connection */
            status = WifiGetAvailableStatus(&availability_flag);
            if(OK != status)
            {
                SetEthDeviceStatus(OFF , nw_dev_type);

                TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkInterface",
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
            SetEthDeviceStatus(OFF , nw_dev_type);

            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenNetworkInterface",
                "wifi device is not available for network connection"));
            status = NOT_OK;
            break;
        }
#endif /* ENABLE_RP_DYNAMIC_SWITCHING */
#endif /*ENABLE_WIFI_SUPPORT*/
       
        /*
        For CDI boxes, we have STBs like VIASAT (PACE) and GET (KAON) CR52, which use
        cable modem where TRECK's DHCP client has to be used.
        For HDI boxes, we have STBs like DBS HD PVR, TRECK's DHCP client has to be used.
        */
#if ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI)))
        if(TRUE == dhcp_enable)
        {
            status = ConfigEthTreckDhcp(nw_dev_type);
        }
        else
        {
            status = ConfigEthStaticIP(nw_dev_type);
        }
#endif /* ((defined (TRECK_DHCP_CLIENT_CDI)) ||(!defined (CDI))) */

    }while(FALSE);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "OpenNetworkInterface",
                       "status - %d",
                       status));

    return status;
}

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
 static STATUS ConfigEthTreckDhcp(NW_DEV_TYPE nw_dev_type)
 {
     STATUS status = NOT_OK;
     NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
     ULONG error_code = TM_ENOERROR;
     UBYTE sem_err;
#ifdef TRECK_DHCP_CLIENT_CDI
     UBYTE interface_name[MAX_IFACE_NAME_LENGTH] = {0};
         NW_IFACE_INFO iface_info = {0, 0xffffffff, 0xffffffff};
#endif
     ETH_OPERATIONAL_STATUS   ethernet_cable_connectivity_status = OFF;
#ifdef ENABLE_WIFI_SUPPORT
     BOOLEAN is_this_wifi = FALSE;
#endif /*ENABLE_WIFI_SUPPORT*/
    HDI_STATUS hdi_status;

 
 
     TRECK_MSG((CORE_SEVERITY_ENTRY,
                        INS_FILE_LINE,
                        "ConfigEthTreckDhcp",
                        "START"));
     do
     {
#ifdef TRECK_DHCP_CLIENT_CDI

        /* Set for ethernet monitoring with Shim here itself, becasue if there is no connectivity, the monitoring registration with Shim (OSWEnableNetworkDeviceMonitoring)will 
           never happen and ethernet notification will never be posted from shim.
            Use case:  Boot box with flashable image, without ethernet connected. Wifi is the preferred network. ApiReturnpathconfig will be called for ethernet and since there is no
            connectivity, it will exit without registering with shim. No ethernet notification will result in no trigger of wifi also.*/
#ifdef ENABLE_WIFI_SUPPORT
        status = WifiIsThisWifiDevice(f_interface_name[nw_dev_type], &is_this_wifi);
         if(OK != status)
         {
             TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReInitializeNetworkInterface",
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
            hdi_status = (OSW_STATUS)OSWEnableNetworkDeviceMonitoring(f_interface_name[nw_dev_type]);
         }
 
         if(hdi_status != OK)
         {
             TRECK_MSG((CORE_SEVERITY_NONE,
                                 INS_FILE_LINE,
                                 "ReInitializeNetworkInterface",
                                 "HDIEthernetInitialise failure "));
 
             /* Here if hdi_status is not equal to OK means lower layer is
              * failed to monitor for ETH status. So Core assumes that ethernet
              * is in OFF state
              */
             SetEthDeviceStatus(OFF, nw_dev_type);
             SetCurrentInterfaceType(IP_IF_INVALID);
             break;
         }
         

        /* Below 2 if conditions: If the interface for which the request has come (eg: eth0), is not connected or is already up, quit here itself, otherwise the kernel route table will be overridden 
            (via AddIPInformation & AddBroadCastEntry called from PrepareIPInfo,InitialiseNetworkInterface,ReInitializeNetworkInterface) causing failure for IP traffic flow
            if there is another active interface (eg: wlan0). This use case is applicable if DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG is not defined (i.e for flashable images where 
            NFS mount=off)*/

        ethernet_cable_connectivity_status = GetCableConnectivityStatus(nw_dev_type);
 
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
             route_added[nw_dev_type] = FALSE;
#endif /* ENABLE_DYNAMIC_RETURNPATH */
             break;
         }
 
         if(TRUE == if_open[nw_dev_type])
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
         
         /*
         For CDI STBs, we use both Linux &
         TRECK IP Stack together. So, register
         Linux socket functions with SAL now.
         */
         sal_lnx_register_socket_if();
 
         /* Initialise the state to ON -Cable plug-in, plug-out for CDI isn't available yet */
         if(FALSE == route_added[nw_dev_type])
         {
             if(NOT_OK == GetIfaceNameByDevType(interface_name, nw_dev_type))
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
 
             /* ULive01468488 */
            PrepareIPInfo(nw_dev_type);
  
             route_added[nw_dev_type] = TRUE;
         }
 
#endif /* TRECK_DHCP_CLIENT_CDI */
 
         /* Initialise Ethernet once */
         if(FALSE == f_interface_initialised[nw_dev_type])
         {
             InitialiseNetworkInterface(nw_dev_type);
         }
#ifdef ENABLE_DYNAMIC_RETURNPATH
         else
         {
             /* Ethernet is already initialized, hence re-initialize if the interface
                name has already changed. */
             (void)ReInitializeNetworkInterface(nw_dev_type);
         }
#endif /* ENABLE_DYNAMIC_RETURNPATH */         
 
         error_code = ConfigureTreckStackDHCPAndTrigger(nw_dev_type);
 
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
 
         if_config[nw_dev_type] = TRUE; /* CQ 975389 */
 
         TRECK_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "ConfigEthTreckDhcp",
                            "Before sem pend"));
 
         dhcp_pend_status[nw_dev_type]=DHCP_HAS_PENDED;
 
         if(error_code == TM_EINPROGRESS)
         {
             NUUpdateIFIpStatus(ConvertNWDevTypeToNUIntType(nw_dev_type),NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS);
         }
 
         OSSemPend(dhcp_notify_sem[nw_dev_type], (CORE_IP_TRECK_DHCP_TIMEOUT * ONE_SECOND), &sem_err);
 
         if(( sem_err != OS_NO_ERR)||(FALSE == if_config[nw_dev_type]))
         {
             status = NOT_OK; /* Has to be replaced with the appropriate error code */
             TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ConfigEthTreckDhcp",
                                "DHCP Configuration timeout sem_err %d ether_if_config %d",sem_err,if_config[nw_dev_type]));
             if_config[nw_dev_type] = FALSE;
             dhcp_pend_status[nw_dev_type] = DHCP_HAS_NOT_PENDED;
             break;
         }
         if_config[nw_dev_type] = FALSE;
 
#ifdef ENABLE_WIFI_SUPPORT
        status = WifiSetDeviceState(f_interface_name[nw_dev_type], WIFI_DEV_STATE_NETWORKCONNECT);
         if(OK != status)
         {
             TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ConfigEthTreckDhcp",
                 "WifiSetDeviceState Failed status : %d",status));
         }
#endif /* ENABLE_WIFI_SUPPORT */
         SetEthernetInterfaceOpenStatus (TRUE, nw_dev_type);
         status = OK;
  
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
 
     NUUpdateIFIpStatus(ConvertNWDevTypeToNUIntType(nw_dev_type), ip_status);
 
     TRECK_MSG((CORE_SEVERITY_EXIT,
                        INS_FILE_LINE,
                        "ConfigEthTreckDhcp",
                        "status = %d \t ip_status = %d",
                        status, ip_status));
     return status;
 }

static void PrepareIPInfo(NW_DEV_TYPE interface_type)
{
#ifdef TRECK_DHCP_CLIENT_CDI
    /* We need to initialise the box with IP to 0, but we do only if we are not mounting the image
             through NFS , because if we reset the IP here image fails to be loaded  */
#ifndef DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "PrepareIPInfo",
               "AddIPInformation() called "));

    AddIPInformation(0x0, 0, f_interface_name[interface_type]);
    AddBroadCastEntry(f_interface_name[interface_type]);

#else
    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "PrepareIPInfo",
               "Image Not suitable for USB mount"));

#endif /*DISABLE_IP_INIT_TO_ZERO_FOR_DEBUG*/
#endif
}

static ULONG ConfigureTreckStackDHCPAndTrigger(NW_DEV_TYPE nw_dev_type)
{
    ULONG error_code = TM_ENOERROR;

    tfPoolCreate(interface_handle[nw_dev_type],
                    NUM_FULL_ETH_RECV_BUF,
                    NUM_SMALL_ETH_RECV_BUF,
                    TM_ETHER_MAX_PACKET_CRC,
                    ETH_SMALL_BUFFER_SIZE,
                    0,
                    TM_POOL_REFILL_IN_LINE);

        /* 4 bytes of trailer for Ethernet packet CRC */
    tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE,
                        (ttUser32Bit)ETHERNET_SEND_TRAILER_SIZE);

	tfSetIfMtu(interface_handle[nw_dev_type], eth_info[nw_dev_type].mtu);

	tfUseDhcp(interface_handle[nw_dev_type], (ttDevNotifyFuncPtr)DHCPNotifyCB);

    error_code = tfOpenInterface(interface_handle[nw_dev_type],
                                    0UL,
                                    0UL,
                                    TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                    1);

	return error_code ;
}

static ETH_OPERATIONAL_STATUS GetCableConnectivityStatus(NW_DEV_TYPE nw_dev_type)
{
    ETH_OPERATIONAL_STATUS ethernet_cable_connectivity_status = ON;

    /*CQ899404 */
    /* For internal cable modem which doesn't have ethtool support,DHCP client
        should be started with out checking for the interface status.
        The interface status gets updated after acquiring IP.
      */

    if(0 == strcmp((char *)CABLE_MODEM_IFACE_NAME, (char*)f_interface_name[nw_dev_type]))
    {
#ifndef CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP

        ethernet_cable_connectivity_status = GetInterfaceStatus(nw_dev_type);
#endif /* CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP */
    }
    else
    {
        ethernet_cable_connectivity_status = GetInterfaceStatus(nw_dev_type);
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
 static STATUS ConfigEthStaticIP(NW_DEV_TYPE nw_dev_type)
 {
     STATUS status = NOT_OK;
     NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
     ULONG error_code = TM_ENOERROR;
     char str_ipaddr[30];
     NETWORK_PARAMETERS static_ip_settings;
#ifdef TRECK_DHCP_CLIENT_CDI
     NW_LONG_T ip_netmask;
     NW_IFACE_INFO iface_info = {0};
#ifdef ENABLE_NFS_MOUNT_DBG
     NW_IFACE_INFO preset_iface_info = {0};
#endif /* ENABLE_NFS_MOUNT_DBG */
#endif /* TRECK_DHCP_CLIENT_CDI */
    IP_IF_TYPE ip_if_type = IP_IF_ETHERNET;
    UBYTE indexValue = 0;

     TRECK_MSG((CORE_SEVERITY_ENTRY,
                        INS_FILE_LINE,
                        "ConfigEthStaticIP",
                        "START",
                        "Trying to configure IP address without DHCP"));
 
     do
     {
         /* Initialise Ethernet once */
         if(FALSE == f_interface_initialised[nw_dev_type])
         {
             InitialiseNetworkInterface(nw_dev_type);
         }
         
         ip_if_type = ConvertNWDevTypeToIFType(nw_dev_type);

         if(OFF == GetEthernetInterfaceStatus(ip_if_type))
         {
             TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ConfigEthStaticIP",
                                "Interface status is OFF"));
             break;
         }
 
         if(TRUE == if_open[nw_dev_type])
         {
             /*Ethernet is already open and configured well*/
             ip_status = NU_IP_EV_IPADDR_OK;
             status = OK;
             break;
         }
 
         /* CQ1751697 - Reset the Netutils status before configuring the interface
            so that clients get the notification when we change the box IP from one
            static IP to another static IP */
 
         NUUpdateIFIpStatus(ConvertNWDevTypeToNUIntType(nw_dev_type), NU_IP_STATUS_UNKNOWN);
 
         tfPoolCreate(interface_handle[nw_dev_type],
                             NUM_FULL_ETH_RECV_BUF,
                             NUM_SMALL_ETH_RECV_BUF,
                             TM_ETHER_MAX_PACKET_CRC,
                             ETH_SMALL_BUFFER_SIZE,
                             0,
                             TM_POOL_REFILL_IN_LINE);
 
         /* 4 bytes of trailer for Ethernet packet CRC */
         tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE,
                                     (ttUser32Bit)ETHERNET_SEND_TRAILER_SIZE);
 
         tfSetIfMtu(interface_handle[nw_dev_type], eth_info[nw_dev_type].mtu);
 
         error_code = tfOpenInterface(interface_handle[nw_dev_type],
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
         GetNetworkParameters(&static_ip_settings,nw_dev_type);
         error_code = tfFinishOpenInterface(interface_handle[nw_dev_type],
                                                             inet_addr((char TM_FAR *)static_ip_settings.stb_ip_address),
                                                             inet_addr((char TM_FAR *)static_ip_settings.stb_subnet_mask));

         if(error_code)
         {
             tfCloseInterface(interface_handle[nw_dev_type]);
             tfPoolDelete(interface_handle[nw_dev_type]);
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
 

      /* Get corresponding DNS server indexes using the util function getDNSStartIndexFromNwDevType */
      indexValue = getDNSStartIndexFromNwDevType(nw_dev_type);
         dnsSetServer(inet_aton((char TM_FAR *)static_ip_settings.stb_dns_server1), indexValue);
         dnsSetServer(inet_aton((char TM_FAR *)static_ip_settings.stb_dns_server2), indexValue+1);

         /*
          * User can set static IP address alone without setting the gateway
          * and can still do basic communication(without external network).
          * So, it is better not to check the error from tfAddDefaultGateway().
          */
         tfAddDefaultGateway(interface_handle[nw_dev_type], inet_aton((char TM_FAR *)static_ip_settings.stb_gateway_address));

         SetEthernetInterfaceOpenStatus(TRUE, nw_dev_type);
 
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
        (void)NWGetInterfaceInfo(f_interface_name[nw_dev_type], &preset_iface_info);
 
         /* We should not set IP address if the same is being currently used */
         if(preset_iface_info.ip_addr != iface_info.ip_addr)
#endif  /* ENABLE_NFS_MOUNT_DBG */
         {
            if(OK != NWSetInterfaceInfo(f_interface_name[nw_dev_type], &iface_info))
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
                 tfCloseInterface(interface_handle[nw_dev_type]);
                 tfPoolDelete(interface_handle[nw_dev_type]);
                 route_added[nw_dev_type] = FALSE;
                 TRECK_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "ConfigEthStaticIP",
                                    "AddIPInformation() error \n"));
                 break;
             }
            status = AddDefaultGateway((LONG)inet_aton((char TM_FAR *)static_ip_settings.stb_gateway_address),
                                                        f_interface_name[nw_dev_type]);
 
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
 
         route_added[nw_dev_type] = FALSE;
 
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
   
         ip_status = NU_IP_EV_IPADDR_NEW_STATIC_IP;
 
     }while(FALSE);
 
     NUUpdateIFIpStatus(ConvertNWDevTypeToNUIntType(nw_dev_type), ip_status);
 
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
 *  Function Name : CloseNetworkInterface
 *  Description   : Closes the Ethernet interface.
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
 STATUS CloseNetworkInterface(BOOLEAN forced_close, NW_DEV_TYPE nw_dev_type)
 {
     STATUS ret_val = OK;
     IP_IF_TYPE ip_if_type = IP_IF_ETHERNET;
     NW_DEV_TYPE active_dev_type = INVALID_DEV;
     LONG ip_dns_addr_1, ip_dns_addr_2;
     UBYTE index;

#if ( !defined (CDI) || defined(TRECK_DHCP_CLIENT_CDI))
     LONG error_code;
#endif

     TRECK_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"CloseNetworkInterface",
                          "forced_close = %u nw_dev_type=%d ", forced_close,nw_dev_type));

     ip_if_type = ConvertNWDevTypeToIFType(nw_dev_type);

    /*Delete the IP address also.
      Issue: In fallback case (i.e non coexistence), if the second interface(eg. wifi) comes up 
      before the first one (eth) has acquired DHCP, the IP address and route entry of the first
      interface is not removed. So it is explicitly being done here.*/
    NWDelIfaceIPAddrs(f_interface_name[nw_dev_type]);

     /*
     For CDI, we have STBs like GET(KAON), which use CableModem where the
     Linux DHCP client has to be used and we have STBs like VIASAT (PACE),
     in which TRECK's DHCP client has to be used. Hence the following
     flow
     */
#if ( !defined (CDI) || defined(TRECK_DHCP_CLIENT_CDI))  /* For HDI & CDI STBs which use TRECK's DHCP client */
     if(TRUE == if_open[nw_dev_type])
     {
         if(!GetEthernetInterfaceStatus(ip_if_type) || forced_close)
         {
             if((error_code = tfCloseInterface(interface_handle[nw_dev_type])) == TM_ENOERROR)
             {
                 tfPoolDelete(interface_handle[nw_dev_type]);
                 ret_val = OK;
             }
             else
             {
                 TRECK_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "CloseNetworkInterface",
                                    "FAILURE !!!! - Error Code = %d",
                                    error_code));
             }
#ifdef ENABLE_DYNAMIC_RETURNPATH
                 if (dhcp_pend_status[nw_dev_type] == DHCP_HAS_PENDED)
                 {
                         /* Post the notification semaphore  */
                     OSSemPost(dhcp_notify_sem[nw_dev_type]);
                     dhcp_pend_status[nw_dev_type] = DHCP_HAS_NOT_PENDED;
                 }

                 if_config[nw_dev_type] = FALSE;
#endif /* ENABLE_DYNAMIC_RETURNPATH */

         }
     }
    /* CQ 975389 */
     else if(TRUE == if_config[nw_dev_type])
     {
         if((error_code = tfCloseInterface(interface_handle[nw_dev_type])) == TM_ENOERROR)
         {
             tfPoolDelete(interface_handle[nw_dev_type]);
             ret_val = OK;
         }
         else
         {
             TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "CloseNetworkInterface",
                                "FAILURE !!!! - Error Code = %d",
                                error_code));
         }

         if_config[nw_dev_type] = FALSE;
         if (dhcp_pend_status[nw_dev_type] == DHCP_HAS_PENDED)
         {
                 /* Post the notification semaphore  */
             OSSemPost(dhcp_notify_sem[nw_dev_type]);
             dhcp_pend_status[nw_dev_type] = DHCP_HAS_NOT_PENDED;
         }

         ret_val = OK;
     }
     else if(TRUE == f_interface_initialised[nw_dev_type])
     {
          /*CQ 1284606 - At the time of boot up the when the DHCPControlEnable is called the network device is not initialized.
             At this time as the CloseEthernet is called before InitialiseEthernet is called the if_handle is NULL.
         */
         tfUnConfigInterface ( interface_handle[nw_dev_type], 0 );

         ret_val = NOT_OK;
     }
     else
     {
         ret_val = NOT_OK;
     }

#ifdef TRECK_DHCP_CLIENT_CDI

     if(!GetEthernetInterfaceStatus(ip_if_type))
     {
         route_added[nw_dev_type] = FALSE;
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
                   "CloseNetworkInterface",
                   "NWDelRoutingEntry has failed for = %s",
                   f_interface_name));
     }
     else
     {
        TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "CloseNetworkInterface",
                   "NWDelRoutingEntry has successfule for = %s",
                           f_interface_name));
     }
#endif /* ENABLE_DYNAMIC_RETURNPATH && CORE_CONFIG_FORCE_REMOVE_ROUTE_ENTRY */
     }
#endif /* TRECK_DHCP_CLIENT_CDI */

#endif /* ( !defined (CDI) || defined(TRECK_DHCP_CLIENT_CDI)) */

    /* Get the active Network Device Type after the interface goes down and update DNS server IP information to kernel, if nothing is active the old DNS entries will retained in the kernel */
    GetActiveInterfaceStatus(&active_dev_type);
    if(active_dev_type != INVALID_DEV)
    {
        /* Get the start index from DNS server array based on NW_DEV_TYPE */
        index  = getDNSStartIndexFromNwDevType(active_dev_type);
        /* getDNSStartIndexFromNwDevType is expected to return valid index */
        dnsGetServer(&ip_dns_addr_1,(USHORT)index);
        /* getDNSStartIndexFromNwDevType is expected to return valid index */
        dnsGetServer(&ip_dns_addr_2,(USHORT)index+1);
        ret_val = AddDnsInformation(ip_dns_addr_1,ip_dns_addr_2);
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "CloseNetworkInterface",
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
    NW_DEV_TYPE nw_dev_type = ETHERNET_DEV;
    
    if(OK == HDIEthernetClose())
    {
        /* Revert back to default send trailer size */
        tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE, (ttUser32Bit)TM_DEF_SEND_TRAILER_SIZE);

        nw_dev_type = (if_handle == interface_handle[0]? ETHERNET_DEV : WIFI_DEV) ;
        TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "EthernetDrvClose",
                                   "nw_dev_type=%d",
                                    nw_dev_type));

        SetEthernetInterfaceOpenStatus(FALSE, nw_dev_type);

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
    TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "EthernetDrvSend",
                           "return TM_DEV_ERROR"));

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
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "EthernetDrvRecv",
                       "return TM_DEV_ERROR"));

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
    TRECK_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "EthernetDrvIoctl",
                      "return TM_DEV_OKAY"));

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
    NW_DEV_TYPE nw_dev_type = ETHERNET_DEV;

    nw_dev_type = (if_handle == interface_handle[0]? ETHERNET_DEV : WIFI_DEV) ; /*Determine the type of interface based on the if_handle*/
    TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "EthernetGetPhyAddr",
                               "nw_dev_type=%d",
                                nw_dev_type));
    
    if(TRUE == f_interface_initialised[nw_dev_type])
    {
        tm_memcpy(phy_addr, eth_info[nw_dev_type].mac_addr, TM_ETHERNET_PHY_ADDR_LEN); 
        ret_val = TM_DEV_OKAY;
    }

    return (ret_val);
}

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
    USHORT status = NOT_OK;
    BOOLEAN post_dhcp_status = TRUE;
    NW_DEV_TYPE nw_dev_type = ETHERNET_DEV;
    UBYTE indexValue = 0 ;

    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "DHCPNotifyCB",
                       "START - err_code = 0x%x",
                       err_code));
    do
    {
        /*Determine which interface the callback has arrived for in case of EWC*/
        nw_dev_type = DetermineNWDevTypeFromIFHandle(if_handle);
        
        TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "DHCPNotifyCB",
                                   "called for nw_dev_type=%d",
                                    nw_dev_type));    

        if(TM_ETIMEDOUT == err_code)
        {
            /* Now, Restart DHCP & acquire an IP address from the DHCP server */
            if(if_handle == interface_handle[0]) /*in EWC, ethernet handle stored in 0th index.*/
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
                NUUpdateIFIpStatus(ConvertNWDevTypeToNUIntType(nw_dev_type), ip_status);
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

                NUUpdateIFIpStatus(ConvertNWDevTypeToNUIntType(nw_dev_type), NU_IP_EV_IPADDR_NO_DNS);
            }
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

	  /* Get corresponding DNS server indexes using the util function getDNSStartIndexFromNwDevType */
	  indexValue = getDNSStartIndexFromNwDevType(nw_dev_type);
          dnsSetServer(boot_entry->btuDns1ServerIpAddress, indexValue);
	  dnsSetServer(boot_entry->btuDns2ServerIpAddress, indexValue+1);
		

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
            }

            if (dhcp_pend_status[nw_dev_type] == DHCP_HAS_PENDED)
            {
                /* Post the notification semaphore */
                dhcp_pend_status[nw_dev_type] = DHCP_HAS_NOT_PENDED;
                OSSemPost(dhcp_notify_sem[nw_dev_type]); /* ULive01164599 */
                post_dhcp_status = FALSE;
            }
            if (post_dhcp_status == TRUE)
            {
                {
                    PostDHCPSuccessStatus(nw_dev_type);
                }
            }

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "DHCPNotifyCB",
                       "OSQEasyPost call return status : %d",
                       status));

        }

    }while(FALSE);

    TRECK_MSG((CORE_SEVERITY_EXIT,
                       INS_FILE_LINE,
                       "DHCPNotifyCB",
                       "ip_status = %d",
                        ip_status));

    NUUpdateIFIpStatus(ConvertNWDevTypeToNUIntType(nw_dev_type), ip_status);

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
static void PostDHCPSuccessStatus(NW_DEV_TYPE nw_dev_type)
{
    IP_PL_ETHERNET_DHCP_STATUS_UPDATE ether_dhcp_status;
    USHORT status = NOT_OK;

    ether_dhcp_status.dhcp_status = DHCP_SUCCESS;
    ether_dhcp_status.if_type = nw_dev_type;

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

    TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "CORERequestEthernetRxDataBuffer",
                               "ENABLE_MULTI_IF_COEXISTENCE_SUPPORT  defined - so Returning!"));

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
void HandleIPNwDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload, NW_DEV_TYPE nw_device_type)
{
    IP_PL_INTERFACE_STATUS pl;
    NU_IP_STATUS ip_status;

    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIPNwDevStatus","enter"));

        /* Check for spurious events */
        if(eth_info[nw_device_type].oper_state != ((payload->carrier_status == NW_DEV_CARRIER_DETECTED) ? ON : OFF))           
        {               
            eth_info[nw_device_type].oper_state = ((payload->carrier_status == NW_DEV_CARRIER_DETECTED) ? ON : OFF);

#ifdef TRECK_DHCP_CLIENT_CDI
            eth_info[nw_device_type].mtu = 1500;
            eth_info[nw_device_type].q_depth = 1;
#endif
            TRECK_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HandleIPNwDevStatus",
                                "IP_EV_NW_DEV_STATUS -payload->iface_name = %s - payload->carrier_status = %d - oper_state : %s",
                                payload->iface_name,
                                payload->carrier_status,
                                (ON == eth_info[nw_device_type].oper_state) ? "ON" : "OFF"));

            if(ON == eth_info[nw_device_type].oper_state) /*assumed ethernet for ewc impln phase 1*/               
            {
                /* Send event to HTTP task to tell it the interface is UP. */
                pl.ifType = ConvertNWDevTypeToIFType(nw_device_type);
                pl.operStatus = IP_IF_UP;
                pl.event = IF_CARRIER_DETECTED;
                ip_status = NU_IP_EV_CARRIER_DETECTED;

#ifdef TRECK_DHCP_CLIENT_CDI
#ifndef CORE_CONFIG_INTERNAL_CABLE_MODEM
               /*broadcast entry need to be updated when any interface (eth0/wlan0) is UP,
                 to discover the STB in comapanion device  */
                AddBroadCastEntry(payload->iface_name);
#endif /* CORE_CONFIG_INTERNAL_CABLE_MODEM */
#endif /* TRECK_DHCP_CLIENT_CDI */
            }
            else
            {
                /* Send event to HTTP task to tell it the interface is DOWN. */
                pl.ifType = ConvertNWDevTypeToIFType(nw_device_type);
                pl.operStatus = IP_IF_DOWN;
                pl.event = IF_CARRIER_DETECTED;
                ip_status = NU_IP_EV_CARRIER_LOST;
#ifdef TRECK_DHCP_CLIENT_CDI
#ifndef CORE_CONFIG_INTERNAL_CABLE_MODEM
                /*resetting the interface to zero when interface(eth0/wlan0) is down*/
                AddIPInformation(0x0, 0, payload->iface_name);
#endif /* CORE_CONFIG_INTERNAL_CABLE_MODEM */
#endif /* TRECK_DHCP_CLIENT_CDI */
            }
            {

                NUUpdateIFIpStatus(ConvertNWDevTypeToNUIntType(nw_device_type), ip_status);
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
                    eth_info[nw_device_type].oper_state,
                    eth_info[nw_device_type].mtu,
                    eth_info[nw_device_type].q_depth));
        }

    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleIPNwDevStatus","end"));
    return;
}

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
    NW_DEV_TYPE nw_dev_type = ETHERNET_DEV; //asssuming ETHERNET for now

    TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleRetriggerIPAcquisition","enter"));

    if (ON == eth_info[nw_dev_type].oper_state)
    {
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
                            eth_info[nw_dev_type].oper_state,
                            eth_info[nw_dev_type].mtu,
                            eth_info[nw_dev_type].q_depth));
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
    /*do nothing*/
    TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "HandleIpEvEnDataSent",
                               "ENABLE_MULTI_IF_COEXISTENCE_SUPPORT  defined - do nothing"));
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
    /*do nothing*/
    TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "HandleIpEvEnDataReceived",
                               "ENABLE_MULTI_IF_COEXISTENCE_SUPPORT  defined - do nothing"));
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
    /*do nothing*/
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "RestoreTxSemCount",
                       "ENABLE_MULTI_IF_COEXISTENCE_SUPPORT  defined - do nothing"));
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
 *  Function Name : IsIpAddressAcquiredForInterface()
 *  Description   : This function checks the passed interface type and returns TRUE if IP has been
 *                  assigned to that interface
 *
 *  Input Params  : nw_dev_type
 *  Output Params : boolean : if ip acquired on IF
 *  Changes       :
 *  Returns       : TRUE if IP has been acquired by that interface
 *                  or else FALSE.
 *
 ******************************************************************************/
BOOLEAN IsIpAddressAcquiredForInterface(NW_DEV_TYPE nw_dev_type)
{
    BOOLEAN ret_value = FALSE;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
    NU_INTERFACE_TYPE interface_type = ConvertNWDevTypeToNUIntType(nw_dev_type);
    
    if(NUGetCurrentIPInterfaceStatus(interface_type, &ip_status) == OK)
    {
        if((NU_IP_EV_IPADDR_OK == ip_status)||
           (NU_IP_EV_IPADDR_ACQUIRED == ip_status)||
           (NU_IP_EV_IPADDR_NEW_IP == ip_status)||
           (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status)||
           (NU_IP_EV_IPADDR_RENEWED == ip_status))
        {
            ret_value = TRUE;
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
 USHORT GetEthernetInterfaceStatus(IP_IF_TYPE if_type)
{
    ETH_OPERATIONAL_STATUS   oper_state;

    NW_DEV_TYPE  nw_dev_type = ConvertIFTypeToNWDevType(if_type);

    oper_state = eth_info[nw_dev_type].oper_state == ON ?ON:OFF;

    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "GetEthernetInterfaceStatus",
                       "operational status = %s\n",
                       oper_state== ON?"Connected":"Not Connected"));
    return (oper_state);
}

/******************************************************************************
 *
 *  Function Name : GetActiveInterfaceStatus()
 *  Description   : Returns active interface based on eth_info.oper_state.
 *  Input Params  : NW_DEV_TYPE
 *  Output Params : NW_DEV_TYPE
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void GetActiveInterfaceStatus(NW_DEV_TYPE *nw_dev_type)
{
    UBYTE counter=0;

    if(nw_dev_type != NULL)
    {
        *nw_dev_type=INVALID_DEV;
        for(counter = 0;counter < MAX_NUM_COEXISTING_INTERFACES;counter++)
        {
            if(eth_info[counter].oper_state == ON)
            {
                *nw_dev_type=(NW_DEV_TYPE)counter;
                break;
            }
        }
    }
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
 ETH_OPERATIONAL_STATUS GetInterfaceStatus(NW_DEV_TYPE nw_dev_type)
{
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "GetInterfaceStatus",
                       "operational status = %s\n",
                       eth_info[nw_dev_type].oper_state== ON?"Connected":"Not Connected or Unknown"));


    return (eth_info[nw_dev_type].oper_state);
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
void SetEthernetInterfaceOpenStatus (BOOLEAN value,  NW_DEV_TYPE nw_dev_type)
{
    if_open[nw_dev_type] = value;
    
       TRECK_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "SetEthernetInterfaceOpenStatus" ,
                  "if_open[%d]: %s",
                  nw_dev_type,
                   if_open[nw_dev_type] == TRUE?"TRUE":"FALSE"));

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
ttUserInterface GetEthernetIfHandle(NW_DEV_TYPE nw_dev_type)
{
    ttUserInterface if_handle = NULL;

    if( NULL != interface_handle[nw_dev_type] ) 
    {
        if_handle = interface_handle[nw_dev_type];
    }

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
    ttUserIpAddress     ip_address;
    struct treck_in_addr in;
    ttUserInterface ethernet_if_handle = GetEthernetIfHandle(ETHERNET_DEV);
    
    if(ethernet_if_handle != NULL)
    {
        if( tfGetIpAddress(ethernet_if_handle, &ip_address, 0) == TM_ENOERROR )
        {
            in.s_addr = ip_address;
            strcpy(ipaddr_str,inet_ntoa(in));
            status = OK;
        }
        else
        {
            strcpy(ipaddr_str,"");
        }
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "GetEthernetIPAddress",
                           "Failed to get the IP Address\n"));
    }
    
    return status;
    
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

STATUS GetDefaultGateway(ULONG *ip_gateway, NW_DEV_TYPE nw_dev_type)
{
    STATUS ret_status = NOT_OK;
    NW_IP_ADDR ip_addr;
    NW_IFACE_NAME iface_name;

    if ( OK == GetIfaceNameByDevType(iface_name,nw_dev_type))
    {
	    if(NWS_OK == NWGetDefaultGW(iface_name, &ip_addr))
	    {
	    	if(ip_addr.type == AF_INET) 
	    	{
	    		*ip_gateway=(ULONG)ip_addr.address.ipv4_addr;
		        ret_status = OK;
		    }
	    }
    }
    TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "GetDefaultGateway",
                       "ret_status : %d for Interface : %s Default Gateway: 0x%x ", ret_status, iface_name,*ip_gateway));

    return ret_status;
}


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
STATUS AddBroadCastEntry(NW_IFACE_NAME iface_name)
{
    STATUS ret_status = NOT_OK;

    if(NWS_OK == NWSetBroadcastRoute(iface_name))
    {
        ret_status = OK;
    }

    return ret_status;
}
#endif /* End of TRECK_DHCP_CLIENT_CDI */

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
#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT     
    NW_DEV_TYPE nw_device_type;
#endif

#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    GetActiveNwDevType(&nw_device_type);
    status = GetIfaceNameByDevType(iface_name, nw_device_type);
#else    
    if((iface_name != NULL) && (f_interface_name[0] !='\0'))
    {
        memcpy((char *)iface_name, (char *)f_interface_name, MAX_IFACE_NAME_LENGTH);
        status = OK;
    }
#endif    

    return status;
}

STATUS SetIfaceNameByDevType(UBYTE *iface_name,NW_DEV_TYPE dev_type)
{
   STATUS status = NOT_OK;

    if((iface_name != NULL) && (iface_name[0] != '\0'))
    {
        memcpy((char *)f_interface_name[dev_type], (char *)iface_name, MAX_IFACE_NAME_LENGTH);
        status = OK;
#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
        f_iface_select_flag[dev_type] = TRUE;
#endif /* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)*/
	 }
    return status;
}

STATUS GetIfaceNameByDevType(UBYTE *iface_name,NW_DEV_TYPE dev_type)
{
   STATUS status = NOT_OK;

    if((iface_name != NULL) && (f_interface_name[dev_type] !='\0'))
    {
        memcpy((char *)iface_name, (char *)f_interface_name[dev_type], MAX_IFACE_NAME_LENGTH);
        status = OK;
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
}

/****************************************************************************
 *
 *  Function Name : ConvertNWDevTypeToIFType
 *  Description   : Convert the nw dev type to to the interface type
 *
 *  Input Params  : nw_dev_type
 *  Changes       : none

 *  Returns       : if_type
 *
 ****************************************************************************/

IP_IF_TYPE ConvertNWDevTypeToIFType (NW_DEV_TYPE nw_dev_type)
{
    IP_IF_TYPE if_type;

    switch (nw_dev_type)
    {
        case ETHERNET_DEV:
            if_type = IP_IF_ETHERNET;
        break;
        
        case WIFI_DEV:
            if_type = IP_IF_WIFI;
        break;
        
        default:
            if_type = IP_IF_ETHERNET; 
            IFTYPE_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ConvertIFTypeToNWDevType","ERROR nw_dev_type = %d",nw_dev_type));
        break;
    }

    return if_type;
}

/****************************************************************************
 *
 *  Function Name : DetermineNWDevTypeFromIFHandle
 *  Description   : Determine the nw dev type based on the if handle
 *
 *  Input Params  : if_handle
 *  Changes       : none

 *  Returns       : nw_dev_type
 *
 ****************************************************************************/

NW_DEV_TYPE DetermineNWDevTypeFromIFHandle (ttUserInterface if_handle)
{
    NW_DEV_TYPE nw_dev_type = ETHERNET_DEV;

    if (if_handle == interface_handle[ETHERNET_DEV])
    {
        nw_dev_type = ETHERNET_DEV;
    }
    else if (if_handle == interface_handle[WIFI_DEV])
    {
         nw_dev_type = WIFI_DEV;
    }
   
    return nw_dev_type;
}

/****************************************************************************
 *
 *  Function Name : ConvertNWDevTypeToNUIntType
 *  Description   : Convert the nw dev type to to the Netutils interface type
 *
 *  Input Params  : nw_dev_type
 *  Changes       : none

 *  Returns       : if_type
 *
 ****************************************************************************/

NU_INTERFACE_TYPE ConvertNWDevTypeToNUIntType (NW_DEV_TYPE nw_dev_type)
{
    NU_INTERFACE_TYPE nu_int_type;

    switch (nw_dev_type)
    {
        case ETHERNET_DEV:
            nu_int_type = NU_IF_TYPE_ETHERNET_0;
        break;
        
        case WIFI_DEV:
            nu_int_type = NU_IF_TYPE_WLAN_0;
        break;
        
        default:
            nu_int_type = NU_IF_TYPE_LAST_ENTRY;
            IFTYPE_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ConvertNWDevTypeToNUIntType","ERROR nw_dev_type = %d",nw_dev_type));
        break;
    }

    return nu_int_type;
}

/****************************************************************************
 *
 *  Function Name : getDNSStartIndexFromNwDevType
 *  Description   : Get DNS start index from the DNS server arry using the nw dev type
 *
 *  Input Params  : nw_dev_type
 *  Changes       : none
*   OUTPUT : 0 & 1 - will be used to store DNS servers from WiFi interface
* 		    2 & 3 position will be used to store DNS servers for Ethernet interface
 *  Returns       : if_type
 *
 ****************************************************************************/

UBYTE getDNSStartIndexFromNwDevType(NW_DEV_TYPE nw_dev_type)
{
    UBYTE indexvalue;

    switch (nw_dev_type)
    {
        case WIFI_DEV:
            indexvalue = ETHERNET_DEV * DNSMAXSERVERSPERINTERFACE;
        break;

        case ETHERNET_DEV:
            indexvalue = WIFI_DEV * DNSMAXSERVERSPERINTERFACE;
        break;

        default:
            indexvalue = ETHERNET_DEV * DNSMAXSERVERSPERINTERFACE;
            IFTYPE_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"getDNSStartIndexFromNwDevType","ERROR nw_dev_type = %d",nw_dev_type));
        break;
    }

    return indexvalue;
}

/****************************************************************************
 *
 *  Function Name : convertDNSServerIndexToIfType
 *  Description   : Get Interface type based on DNS server's array index
 *
 *  Input Params  : index
 *  Changes       : none
*   OUTPUT : index  0 & 1 - will output IP_IF_WIFI
* 		    index 2 & 3 - will output IP_IF_ETHERNET
*			otherwise 	IP_IF_INVALID
 *  Returns       : if_type
 *
 ****************************************************************************/
IP_IF_TYPE convertDNSServerIndexToIfType(UBYTE index)
{
	IP_IF_TYPE if_type;
	if( (index >= ETHERNET_DEV * DNSMAXSERVERSPERINTERFACE) && (index < (ETHERNET_DEV * DNSMAXSERVERSPERINTERFACE + DNSMAXSERVERSPERINTERFACE)))
	{
			if_type = IP_IF_WIFI;
	} else if ((index >= WIFI_DEV * DNSMAXSERVERSPERINTERFACE) && (index < (WIFI_DEV * DNSMAXSERVERSPERINTERFACE + DNSMAXSERVERSPERINTERFACE)))
	{
			if_type = IP_IF_ETHERNET;
	} else
	{
			if_type = IP_IF_INVALID;
	}
	return if_type;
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

