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
*  Project Name        : Core 3.5
*  Task/Module Name    : IP Interface Handling
*  File Name           : tripifac.c
*  Author              : Jeremy Samways
*  Originated          :
*
*  Description         : Functions for configuring opening/closing connections
*                        using a dial-up modem & PPP or cable modem etc.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.19  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:00:42  $
*
******************************************************************************/

/*lint -e10 -e19 -e609*/
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "ucos.h"
#include "trsocket.h"
#include "trasn1.h"
#include "hditype.h"
#include "hdievent.h"
#include "apitype.h"
#include "apiofs.h"
#include "apisvm.h"
#include "ip_util.h"
#include "hdicable.h"
#include "apiinit.h"
#include "apidev.h"
#include "svmdiags.h"

/*Intermodule Includes*/
#include "core_cfg.h"
#include "netutils.h"
#include "ipevent.h"

#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
#include "usbdonglecnfg.h"
#endif
#include "network_dev.h"

/*Intramodule Includes*/
#include "trdvbdrv.h"
#include "apixdbg.h"
#include "coredbg.h"

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
#include "ipevent.h"
#include "osw_iface.h"
#include "osw_ether.h"
#endif  /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT*/

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
#include "ual.h"
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT */

#ifdef NORTH_AMERICAN_CABLE
#include "cmdiags.h"
#include "coretask.h"
#include "apievent.h"
/*lint +e10 +e19 +e609*/

#define API_WAIT_TICKS  (5)
#define API_TRY_TIMES   (3)

void SetIpAddress(ULONG ipAddress);
void SetDNSAddress(ULONG ipAddress);
void SetDHCPAddress(ULONG ipAddress);
void SetDefaultGW(ULONG ipAddress);
void SetNetMask(ULONG ipAddress);
void SetMacAddress(UBYTE *macAddress);
void SetCMacAddress(UBYTE *macAddress);
void SetExtMacAddress(UBYTE *macAddress);
void SetCmStatus(CABLE_MODEM_STATUS status);

#endif

#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#endif

extern STATUS CoreGetPnPDeviceInfoByName(UBYTE *device_name, PNP_DEVICE_INFO_EX *pnp_dev_info);

DIAG_HANDLER_STATUS IpIfaceDiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type,
        DIAGNOSTIC_PARAMETER* diagnostic_parameter);

#define BIT(n)  (1UL << n)    /* where 0 <= n <= 31 */

typedef enum if_status
{
  UNCONFIGURED = 0,
  CONFIGURED,
  RUNNING,
  FAILED
} IF_STATUS;

typedef struct ipIface_struct
{
  int             ifLoop;       /* interface number of LOOPBACK interface */
  IF_STATUS       ifStatus;     /* moves between adjacent states only are allowed */
  ULONG           ifConfigured; /* bitmap of types config'd */
  int             ifNum;
  struct in_addr  myIpAddress;
  struct in_addr  hisIpAddress;
  CONNECTION_SPEEDS connection_speed;
  IP_NETWK_IFACE  *pCfg;

#ifdef NORTH_AMERICAN_CABLE
  UBYTE		  mac_address[6];		/* Hardware address eg. USB for UEC */
  UBYTE		  cmac_address[6];	/* CMAC (DOCSIS) address */
  UBYTE		  ext_mac_address[6];	/* CPE mac address eg. Ethernet for UEC */
  CABLE_MODEM_STATUS cm_status;

  struct in_addr  dnsIpAddress;
  struct in_addr  dhcpIpAddress;
  struct in_addr  defaultGWIpAddress;
  struct in_addr  netMask;

#endif
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
   IP_INTERFACE_USED current_interface_in_use;
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT */

} IP_IFACE;

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
typedef struct usb_cdc_info
{
    UBYTE device_name[MAX_DEVICE_NAME_LEN];
    ULONG vendor_id;
    ULONG product_id;
}USB_CDC_INFO;
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) */

/* CQ 862939 - Porting USBWare MNT changes to main */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
extern STATUS MHCMWIF_OpenUSBGSMEthernet(GSM_CONN_PARAM *config_param);
extern STATUS MHCMWIF_CloseUSBGSMEthernet(void);
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT */

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
extern BOOLEAN MHCMWIF_IsThisConnectedUsbModem(UBYTE* dev_name);
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT) */

/* IP interface type to Priority mapping Eg. if_type 0 has priority 0 */
static UBYTE ip_if_priority_map_table[32];

/* Priority to Interface type mapping Eg. priority 0 slot is occupied by if_type 0 */
static UBYTE ip_priority_if_map_table[32];

/* Interface Configurations saved here */
static IP_NETWK_IFACE f_rs232_cfg;
static IP_NETWK_IFACE f_ext_pstn_cfg;
static IP_NETWK_IFACE f_int_pstn_cfg;
static IP_NETWK_IFACE f_cable_modem_cfg;
static IP_NETWK_IFACE f_ethernet_cfg;
static IP_NETWK_IFACE f_usb_cdc_cfg;
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
static USB_CDC_INFO f_usb_cdc_info;
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) */

static IP_IFACE f_ip_interface;

extern STATUS OpenCableModem(void);
extern STATUS CloseCableModem(void);
extern STATUS OpenRs232(IP_NETWK_IFACE *pCfg);
extern STATUS ConnectIntPstn(IP_NETWK_IFACE *pCfg);
extern STATUS ConnectExtPstn(IP_NETWK_IFACE *pCfg);
extern STATUS ConnectUsbCdcAcm(IP_NETWK_IFACE *pCfg);/* CQ 1115232 - Added USB ACM device support */
extern STATUS ClosePPPInterface(void);
extern STATUS OpenEthernet(BOOLEAN dhcp_enable);
extern STATUS CloseEthernet(BOOLEAN forced_close);
extern void SetEthernetInterfaceOpenStatus (BOOLEAN value);


/* Forward References */
static STATUS SelectPreferredInterface(void);
static STATUS CloseCurrentInterface(void);
static BOOLEAN IsManualIPConfigured(NW_DEV_TYPE nw_dev_type);

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
static PNP_NETWORK_DEVICE_INFO f_pnp_network_dev_info[MAX_NUMBER_OF_PNP_NW_DEVICES];
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || (ENABLE_JUNGO_USB_SUPPORT) || (ENABLE_WIFI_SUPPORT) */

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
extern STATUS OpenNetworkDevice(BOOLEAN dhcp_enable, UBYTE *dev_name);
extern STATUS CloseNetworkDevice(UBYTE *devName);
extern void SetPnPNetworkDeviceOpenStatus (BOOLEAN value);
extern void SetPnPNetworkDeviceCarrierStatus(NW_DEVICE_CARRIER_STATUS carrier_status);
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI */

/* CQ 862939 - Porting USBWare MNT changes to main */
#ifdef ENABLE_JUNGO_USB_SUPPORT
extern STATUS MHCMWIF_OpenUsbEthernet(BOOLEAN dhcp_enable);
extern STATUS MHCMWIF_OpenUsbExtPstn(IP_NETWK_IFACE * pCfg);
extern STATUS MHCMWIF_CloseUsbEthernet(void);
#endif

#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
/* ULive01731433 : [MHCore] : Porting to Main : ULive01473739 : Making use of active return path for AMS.*/
extern STATUS CloseHttpAllClientSockets(void);

static STATUS CheckConfigurationRequirement(IP_IF_TYPE ifType, BOOLEAN *IsConfigRequired);
#endif

extern STATUS MHCMWIF_SetUsbModemName(UBYTE* dev_name);

#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
static STATUS ModifyConfigBasedOnAvailability(IP_NETWK_IFACE *pConfig);
#endif
static void GetCurrNwDevType(NW_DEVICE_TYPE *nw_device_type, NW_DEVICE_DONGLE_SUB_TYPE *nw_device_dongle_sub_type);

static STATUS GetNwDevInfo(NW_DEVICE_INFO *nw_device_info);

static STATUS PnPNetworkDevice_IsThisSubTypeAvailable(BOOLEAN *is_device_available,
                                            PNP_NW_SUB_DEV_TYPE sub_device_type);


/****************************************************************************
 * SetCurrentInterfaceType
 *
 * This function is used to set set the currently used network interface type
 *
 * Inputs:        if_type Interface Type
 * Returns:       none
 * Side effects:  none
 ****************************************************************************/
void SetCurrentInterfaceType(IP_IF_TYPE if_type)
{
    if(NULL != f_ip_interface.pCfg)
    {
        f_ip_interface.pCfg->ifType = if_type;
    }
}

/****************************************************************************
 * SetInterfaceFailed
 *
 * This function is called from handleHdiEvModemConnectionLost() when the
 * connection has been lost.
 * If the phone line has been pulled out (or the interface
 * has gone down for some other reason), we need to be able to indicate this
 * to any task polling a socket, so that we can process the HTTP event queue.
 *
 * Inputs:        none
 * Returns:       none
 * Side effects:  none
 ****************************************************************************/
void SetInterfaceFailed(void)
{
    if (f_ip_interface.ifStatus == RUNNING)
    {
        f_ip_interface.ifStatus = FAILED;
    }
}

/****************************************************************************
 * InterfaceFailed
 *
 * This function may be called from any task to determine if the interface
 * is down.
 * See also SetInterfaceFailed().
 *
 * Inputs:        none
 * Returns:       TRUE  - if interface is not up and running
 *                FALSE - otherwise
 * Side effects:  none
 ****************************************************************************/
BOOLEAN InterfaceFailed(void)
{
    return ((BOOLEAN)(f_ip_interface.ifStatus != RUNNING));
}


/* ***********************************************************************
 * Function used by low speed data task to determine whether any low speed
 * data can be echoed on the RS232 port. If this function returns TRUE,
 * the RS232 port is in use for PPP, so any low speed data will be
 * silently discarded.
 */
BOOLEAN uartIsOpen(int minor_number)
{
  BOOLEAN result = FALSE;
  /* for pclint warning */
  minor_number = minor_number;


  if (f_ip_interface.ifStatus != UNCONFIGURED)
  {
    IP_NETWK_IFACE *pCfg;

    pCfg = f_ip_interface.pCfg;

    if ((pCfg != 0) &&
        ((pCfg->ifType == IP_IF_RS232) || (pCfg->ifType == IP_IF_EXT_PSTN)))
    {
      result = TRUE;
    }
  }

  return (result);
}


/*=========================================================================
 * IpIfaceInit
 *
 * Module initialisation - must be called before any other functions here.
 *
 * Inputs:        none
 * Returns:       status       OK if successful
 *                             NOT_OK if Loopback interface not opened
 * Side effects:  opens the Loopback interface
 *=======================================================================*/
STATUS IpIfaceInit(void)
{
  STATUS ret = OK;

  /* IP interface type to Priority mapping */
  ip_if_priority_map_table[IP_IF_RS232] = 0;
  ip_if_priority_map_table[IP_IF_CABLE] = 2;
  ip_if_priority_map_table[IP_IF_EXT_PSTN] = 3;
  ip_if_priority_map_table[IP_IF_INT_PSTN] = 4;
  ip_if_priority_map_table[IP_IF_ETHERNET] = 1;
  ip_if_priority_map_table[IP_IF_ETHERNET_OVER_USB_CDC] = 5;

  /* Priority to Interface type mapping */
  ip_priority_if_map_table[0] = (UBYTE)IP_IF_RS232;
  ip_priority_if_map_table[1] = (UBYTE)IP_IF_ETHERNET;
  ip_priority_if_map_table[2] = (UBYTE)IP_IF_CABLE;
  ip_priority_if_map_table[3] = (UBYTE)IP_IF_EXT_PSTN;
  ip_priority_if_map_table[4] = (UBYTE)IP_IF_INT_PSTN;
  ip_priority_if_map_table[5] = (UBYTE)IP_IF_ETHERNET_OVER_USB_CDC;

  InitPPPDriver();

  f_ip_interface.ifLoop = -1;
  f_ip_interface.ifStatus = UNCONFIGURED;
  f_ip_interface.ifConfigured = 0;
  f_ip_interface.ifNum = -1;
  f_ip_interface.pCfg = 0;

  f_rs232_cfg.ifType = IP_IF_RS232;

  f_ext_pstn_cfg.ifType = IP_IF_EXT_PSTN;


  f_int_pstn_cfg.ifType = IP_IF_INT_PSTN;

  f_cable_modem_cfg.ifType = IP_IF_CABLE;

#ifdef NORTH_AMERICAN_CABLE
  memset(f_ip_interface.mac_address, 0, 6); /* Hardware address */
  f_ip_interface.cm_status = RANGING;
#endif

#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
  f_ip_interface.current_interface_in_use = NONE;
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI */

  SVM_RegisterDiagnosticHandler(IpIfaceDiagnosticsHandler);

  return ret;
}

/*=========================================================================
 * IpIfaceInfo
 *
 * This function is called by the HTTPC task to find out whether we have
 * an open IP connection. It is also called by the ipMainTask at startup
 * to discover the interface number (when it is opened/attached)
 *
 * Inputs:        pIpIfInfo   structure to receive result
 * Outputs:       pIpIfInfo   contains interface type:
 *                             RS232    direct serial connection (not implemented)
 *                             EXT_PSTN external PSTN modem
 *                             INT_PSTN internal (HDI) modem
 *                             CABLE    (internal) cable modem
 *                            and operational status:
 *                             UP       IP interface is ready
 *                             DOWN     IP interface is not connected
 *                            and interface number (as used in RTIP calls)
 * Returns:       OK if successful or NOT_OK if no interface exists (yet)
 * Side effects:  none
 *=======================================================================*/
STATUS IpIfaceInfo(IP_IF_INFO *pIpIfInfo)
{
  STATUS ret = NOT_OK;

  if (f_ip_interface.ifStatus != UNCONFIGURED)
  {
    IP_NETWK_IFACE *pCfg;

    pCfg = f_ip_interface.pCfg;

    if (pCfg)
    {
      pIpIfInfo->ifNum = f_ip_interface.ifNum;
      pIpIfInfo->ifType = pCfg->ifType;
      pIpIfInfo->operStatus = (f_ip_interface.ifStatus == RUNNING) ? IP_IF_UP : IP_IF_DOWN;
      ret = OK;
    }
  }

  return ret;
}

#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
/****************************************************************************
 * CheckConfigurationRequirement
 *
 * This function will  be called from IpIfaceConfig to Check Configuration Requirement
 * 
 *
 * Inputs:        ifType
 * Returns:      OK if successful or NOT_OK if no Configuration exists (yet)
 * Side effects:  none
 ****************************************************************************/
static STATUS CheckConfigurationRequirement(IP_IF_TYPE ifType, BOOLEAN *IsConfigRequired)
{
    STATUS status = OK;
    ETH_OPERATIONAL_STATUS eth_op_status;
    BOOLEAN is_dongle_device_available = FALSE;

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CheckConfigurationRequirement",
               "entry ifType : %d", ifType));

    *IsConfigRequired = TRUE;

    /*
     * If config request comes for IP_IF_ETHERNET/IP_IF_ETHERNET_OVER_USB_CDC
     * then perform all the logic
     */
    if((IP_IF_ETHERNET == ifType) || (IP_IF_ETHERNET_OVER_USB_CDC == ifType))
    {
        /*
            Check the device availability,
                If unknown, allow
                If ON, allow
                If off, select from PNP
        */

        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckConfigurationRequirement",
                   "f_ip_interface.ifStatus : %d", f_ip_interface.ifStatus));

        if (RUNNING == f_ip_interface.ifStatus)
        {
            IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CheckConfigurationRequirement",
                "network device is already happened"));

            /* Some network device is already used, we need not configure again with other */
            *IsConfigRequired = FALSE;
        }
        else
        {
            /* Get the ethernet device operational status */
            eth_op_status = GetEthDeviceStatusInfo();

            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckConfigurationRequirement",
                       "GetEthDeviceStatusInfo eth_status_info.eth_op_status : %d",
                       eth_op_status));

            if((OFF == eth_op_status) &&
               (OK == PnPNetworkDevice_IsThisSubTypeAvailable(&is_dongle_device_available, PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ACM) &&
               (TRUE == is_dongle_device_available)))
            {
                /* Ethernet is not available, however dongle is availbale */
#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
                /* Dongle parameter shall be read when dial */
                *IsConfigRequired = FALSE;
#else
                if(IP_IF_ETHERNET_OVER_USB_CDC != ifType)
                {
                    /* Ethernet is not available, hence dongle parameter needs given while configuration*/
                    status = NOT_OK;
                }
#endif
            }
        }
    }
    return status;
}
#endif


#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
/******************************************************************************
 *
 *  Function Name : ModifyConfigBasedOnAvailability
 *  Description   : This is the new logic added in Core to support multiple
 *                  dongles based on availability of the dongles/ethernet.
 *                  Note:Ethernet has highest priority.
 *
 *  Input Params  : pConfig - Return path config values
 *  Output Params : pConfig - Return path config values
 *  Changes       : none
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS ModifyConfigBasedOnAvailability(IP_NETWK_IFACE *pConfig)
{
    STATUS status = OK;
    ETH_OPERATIONAL_STATUS eth_op_status;
    USB_DONGLE_CFG usb_dongle_config_info;
    UBYTE device_name[MAX_LENGTH_DEVICE_NAME] = {0};

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ModifyConfigBasedOnAvailability",
               "entry ifType : %d", pConfig->ifType));

    /*
     * If config request comes for IP_IF_ETHERNET/IP_IF_ETHERNET_OVER_USB_CDC
     * then perform all the logic
     */
    if((IP_IF_ETHERNET == pConfig->ifType) || (IP_IF_ETHERNET_OVER_USB_CDC == pConfig->ifType))
    {
        /*
            Check the device availability,
                If unknown, allow
                If ON, allow
                If off, select from PNP
        */

        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ModifyConfigBasedOnAvailability",
                   "f_ip_interface.ifStatus : %d", f_ip_interface.ifStatus));

        if (RUNNING == f_ip_interface.ifStatus)
        {
            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ModifyConfigBasedOnAvailability",
                "network device is already happened"));

            /* Some network device is already used, we need not configure again with other */
            status = NOT_OK;
        }
        else
        {
#ifdef CDI
            /* Get the ethernet device operational status */
            eth_op_status = GetEthDeviceStatusInfo();

            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ModifyConfigBasedOnAvailability",
                       "GetEthDeviceStatusInfo eth_status_info.eth_op_status : %d",
                       eth_op_status));

            if(OFF != eth_op_status)
            {
                /* Since Ethernet device is available/unknown (on boot up case), let us use this */
                pConfig->ifType = IP_IF_ETHERNET;
            }
            else
#endif
            {
                memset(&usb_dongle_config_info, 0, sizeof(USB_DONGLE_CFG));
                /* Based on the priority select the pnp device to configure the return path */
                status = USBDongleCnfg_SelectUsbDongleForRPConfig(device_name, &usb_dongle_config_info);

                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ModifyConfigBasedOnAvailability",
                           "USBDongleCnfg_SelectUsbDongleForRPConfig status : %d", status));

                if(OK == status)
                {
                    /*
                     * if status is OK, then ifType is IP_IF_ETHERNET_OVER_USB_CDC
                     * because pnp network device is available to configure
                    */
                    pConfig->ifType = IP_IF_ETHERNET_OVER_USB_CDC;

                    /* get the diale informations using the dialer index */
                    status = USBDongleCnfg_GetDialInfo(usb_dongle_config_info.dial_info_index, &(pConfig->un_cfg.usbGSM));
                    if(OK == status)
                    {
                        TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ModifyConfigBasedOnAvailability",
                                   "[0] = %d, %s, %d : [1] = %d, %s, %d : [2] = %d, %s, %d : [3] = %d, %s, %d",
                                   pConfig->un_cfg.usbGSM.config_array[0].config_type,
                                   pConfig->un_cfg.usbGSM.config_array[0].config_string,
                                   pConfig->un_cfg.usbGSM.config_array[0].config_length,
                                   pConfig->un_cfg.usbGSM.config_array[1].config_type,
                                   pConfig->un_cfg.usbGSM.config_array[1].config_string,
                                   pConfig->un_cfg.usbGSM.config_array[1].config_length,
                                   pConfig->un_cfg.usbGSM.config_array[2].config_type,
                                   pConfig->un_cfg.usbGSM.config_array[2].config_string,
                                   pConfig->un_cfg.usbGSM.config_array[2].config_length,
                                   pConfig->un_cfg.usbGSM.config_array[3].config_type,
                                   pConfig->un_cfg.usbGSM.config_array[3].config_string,
                                   pConfig->un_cfg.usbGSM.config_array[3].config_length));

                        /* set the selected device name to global for later usage */
                        status = MHCMWIF_SetUsbModemName(device_name);
                        if (OK != status)
                        {
                            TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ModifyConfigBasedOnAvailability",
                                "MHCMWIF_SetUsbModemName is failed"));
                        }
                    }
                    else
                    {
                        TRECK_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ModifyConfigBasedOnAvailability",
                                    "USBDongleCnfg_GetDialInfo is failed status = %d", status));
                    }
                }
            }
        }
    }
    return status;
}
#endif

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
/******************************************************************************
 *
 *  Function Name : PnPNetworkDevice_CheckAndCloseDongle
 *  Description   : This function will hang up the session if running interface
 *                  is USB_CDC and the same dongle is detached.
 *
 *  Input Params  : pnp_dev_info
 *  Output Params : none
 *  Changes       : none
 *  Returns       : f_eth_device_status_info
 *
 ******************************************************************************/
STATUS PnPNetworkDevice_CheckAndCloseDongle(IP_PL_PNP_DEVICE_INFO * pnp_dev_info)
{
    STATUS status = NOT_OK;

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PnPNetworkDevice_CheckAndCloseDongle", "entry"));
    /*
     * If running interface is USB_CDC and same dongle is detached, close the connection
     */

    if ((NULL != f_ip_interface.pCfg) &&
        (IP_IF_ETHERNET_OVER_USB_CDC == f_ip_interface.pCfg->ifType) &&
        (f_ip_interface.ifStatus     == RUNNING) &&
        (TRUE == MHCMWIF_IsThisConnectedUsbModem(pnp_dev_info->device_name)))
    {
        (void)IpIfaceHangUp();
        status = OK;
    }

    TRECK_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PnPNetworkDevice_CheckAndCloseDongle",
               "exit status = %d", status));

    return status;
}

/******************************************************************************
 *
 *  Function Name : PnPNetworkDevice_IsUsbDongleSelected
 *  Description   : This function is used to check whether any usb dongle is
 *                  getting used for connection
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN PnPNetworkDevice_IsUsbDongleSelected(void)
{
    if(NULL == f_ip_interface.pCfg)
    {
        return (FALSE);
    }
    else
    {
        return ((IP_IF_ETHERNET_OVER_USB_CDC == f_ip_interface.pCfg->ifType)?TRUE:FALSE);
    }
}
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT) */

/*=========================================================================
 * IpIfaceConfig
 *
 * This function saves a copy of the configuration info for the interface.
 * It may be called more than once if there are alternative interfaces.
 *
 * On exit, the preferred interface (of those configured) is open/attached.
 *
 * If the interface to be configured is currently open, it will be closed,
 * reconfigured and reopened.
 *
 * Inputs:        pConfig         configuration parameters
 * Returns:       status          OK if successful, NOT_OK if failed
 * Side effects:  If an interface is open on entry, and this call
 *                configures that interface, then any open TCP connections
 *                will be terminated..
 *=======================================================================*/
STATUS IpIfaceConfig(IP_NETWK_IFACE *pConfig)
{
    STATUS             ret = OK;
#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
    BOOLEAN  IsConfigRequired = TRUE;
#endif

    IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IpIfaceConfig",
        "enter ifType = %d, f_ip_interface.ifStatus = %d",pConfig->ifType, f_ip_interface.ifStatus));

#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
    /* Check whether configuration is required for the requested interface type */
    ret = CheckConfigurationRequirement(pConfig->ifType, &IsConfigRequired);
    if ((FALSE == IsConfigRequired) || (NOT_OK == ret))
    {
        return ret;
    }
#endif

    /* If current selected interface is of same or lower 'priority' as/than
     the one we are now (re)configuring, close it before setting the
     configuration and then open the highest priority interface available */
    if (f_ip_interface.ifStatus == RUNNING &&
        ip_if_priority_map_table[f_ip_interface.pCfg->ifType] > ip_if_priority_map_table[pConfig->ifType])
    {
        CloseCurrentInterface();
    }

        /* Update the configuration for the appropriate interface */
        switch (pConfig->ifType)
        {
            case IP_IF_RS232:
                memcpy(&f_rs232_cfg, pConfig, sizeof(IP_NETWK_IFACE));
                f_ip_interface.ifConfigured |= BIT(IP_IF_RS232);
                f_ip_interface.ifStatus = CONFIGURED;
                break;

            case IP_IF_ETHERNET:
                memcpy(&f_ethernet_cfg, pConfig, sizeof(IP_NETWK_IFACE));
                f_ip_interface.ifConfigured |= BIT(IP_IF_ETHERNET);
                f_ip_interface.ifStatus = CONFIGURED;
                break;

            case IP_IF_ETHERNET_OVER_USB_CDC:
                memcpy(&f_usb_cdc_cfg, pConfig, sizeof(IP_NETWK_IFACE));
                f_ip_interface.ifConfigured |= BIT(IP_IF_ETHERNET_OVER_USB_CDC);
                f_ip_interface.ifStatus = CONFIGURED;
                break;

            case IP_IF_CABLE:
                memcpy(&f_cable_modem_cfg, pConfig, sizeof(IP_NETWK_IFACE));
                f_ip_interface.ifConfigured |= BIT(IP_IF_CABLE);
                f_ip_interface.ifStatus = CONFIGURED;
                break;

            case IP_IF_EXT_PSTN:
                memcpy(&f_ext_pstn_cfg, pConfig, sizeof(IP_NETWK_IFACE));
                f_ip_interface.ifConfigured |= BIT(IP_IF_EXT_PSTN);
                f_ip_interface.ifStatus = CONFIGURED;
                break;

            case IP_IF_INT_PSTN:
                memcpy(&f_int_pstn_cfg, pConfig, sizeof(IP_NETWK_IFACE));
                f_ip_interface.ifConfigured |= BIT(IP_IF_INT_PSTN);
                f_ip_interface.ifStatus = CONFIGURED;
                break;

            default:
                ret = NOT_OK;
                break;
        }

        if (ret == OK)
        {
            ret = SelectPreferredInterface();
        }

  IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IpIfaceConfig",
    "exit status= %d, f_ip_interface.ifStatus = %d",ret, f_ip_interface.ifStatus));

  return ret;
}

/****************************************************************************
 * UpdateEthernetDhcpStatus
 *
 * This function is called from ActionHttpUpdateEthernetDhcpStatus() when the
 * DHCP configuration is successful/failure. Updates the ip interface status
 * only if the current configured interface is ETHERNET/USB_ETHERNET.
 * If DHCP is success then sets the ip interface to RUNNING and sets the
 * flag ether_if_open & nw_device_open flags to TRUE.
 *
 * Inputs:        dhcp_status (SUCCESS/FAILURE)
 * Returns:       None
 * Side effects:  None
 ****************************************************************************/
/*CQ861259: PDL - asset download stuck at 0% ..*/
void UpdateEthernetDhcpStatus(DHCP_STATUS dhcp_status)
{
    BOOLEAN proceed = FALSE;

    do
    {
        /* we are setting ether_if_open & nw_device_open flag
           to FALSE in EtherDrvClose & PnPNetworkDeviceClose .
           so dont do anything here...*/
        if (DHCP_FAILED == dhcp_status)
            break;

        if ((f_ip_interface.ifConfigured & BIT((int)IP_IF_ETHERNET))
#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
        &&  (ETHERNET == f_ip_interface.current_interface_in_use)
#endif
            )
        {
            /* sets ether_if_open flag to TRUE */
            SetEthernetInterfaceOpenStatus(TRUE);

            f_ip_interface.ifNum = 0;
            f_ip_interface.ifStatus = RUNNING;

            /* ULive01481039 */
            ActionCommLinkConnected();

            break;
        }
#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
        if (USB_ETHERNET == f_ip_interface.current_interface_in_use)
        {
           /* sets nw_device_open flag to TRUE */
            SetPnPNetworkDeviceOpenStatus (TRUE);

            f_ip_interface.ifNum = 1; /* 0 for ethernet, 1 for USB_ETHERNET*/
            f_ip_interface.ifStatus = RUNNING;

            /* ULive01481039 */
            ActionCommLinkConnected();

            break;
        }
#endif

    }while(proceed);
}

/*=========================================================================
 * IpIfaceGetConfig
 *
 * This function returns a copy of the configuration info for the interface.
 *
 * Inputs:        cfg             Pointer to the structure where the
 *                                configuration information is stored.
 *                if_type         Interface type for which configuration
 *                                info is requested.
 * Output :                       Configuration information copied into
 *                                the supplied pointer.
 * Returns:       status          OK if successful, NOT_OK if failed
 *=======================================================================*/
STATUS IpIfaceGetConfig(IP_IF_TYPE if_type, IP_NETWK_IFACE *cfg)
{
  STATUS ret = OK;

  /* Check whether this interface is configured */
  if(f_ip_interface.ifConfigured & BIT(if_type))
  {
    /* Update the configuration for the appropriate interface */
    switch (if_type)
    {
      case IP_IF_RS232:
        memcpy(cfg, &f_rs232_cfg, sizeof(IP_NETWK_IFACE));
        break;

      case IP_IF_ETHERNET:
        memcpy(cfg, &f_ethernet_cfg, sizeof(IP_NETWK_IFACE));
        break;

      case IP_IF_ETHERNET_OVER_USB_CDC:
        memcpy(cfg, &f_usb_cdc_cfg, sizeof(IP_NETWK_IFACE));
        break;

      case IP_IF_CABLE:
        memcpy(cfg, &f_cable_modem_cfg, sizeof(IP_NETWK_IFACE));
        break;

      case IP_IF_EXT_PSTN:
        memcpy(cfg, &f_ext_pstn_cfg, sizeof(IP_NETWK_IFACE));
        break;

      case IP_IF_INT_PSTN:
        memcpy(cfg, &f_int_pstn_cfg, sizeof(IP_NETWK_IFACE));
        break;


      default:
        ret = NOT_OK;
        break;
    }
  }
  else
  {
    ret = NOT_OK;
  }

  return ret;
}

/*==============================================================================
 * GetNwDevInfo
 *
 * This function returns the currently or previously connected network info.
 *
 * Input/Output:  nw_device_info  Pointer to the structure where the
 *                                network device information is stored.
 *                                the supplied pointer.
 * Returns:       status          OK if successful, ERROR if failed
 *============================================================================*/
static STATUS GetNwDevInfo(NW_DEVICE_INFO *nw_device_info)
{
    STATUS status = ERROR;
    USB_CONFIG *usb_cfg_dest = NULL;
    USB_CONFIG *usb_cfg_src = NULL;
    UBYTE config_count = MAX_USB_GSM_CONFIG_PARAMMS;

    if (nw_device_info && (UNCONFIGURED != f_ip_interface.ifStatus))
    {
        status = OK;
        GetCurrNwDevType(&nw_device_info->device_type, &nw_device_info->dongle_sub_type);

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
        if (NW_DEVICE_DONGLE_SUB_TYPE_MODEM == nw_device_info->dongle_sub_type)
        {
            usb_cfg_dest = nw_device_info->device_info.dongle_modem_info.config.config_array;
            usb_cfg_src = f_ip_interface.pCfg->un_cfg.usbGSM.config_array;

            while(config_count--)
            {
                if (usb_cfg_src->config_type >= USB_GSM_APN &&  usb_cfg_src->config_type <= USB_GSM_DIAL_STRING)
                {
                    *usb_cfg_dest = *usb_cfg_src;
                }
                usb_cfg_src++;
                usb_cfg_dest++;
            }

            nw_device_info->device_info.dongle_modem_info.vendor_id = f_usb_cdc_info.vendor_id;
            nw_device_info->device_info.dongle_modem_info.product_id = f_usb_cdc_info.product_id;
        }
#ifdef ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT	
        else if (NW_DEVICE_DONGLE_SUB_TYPE_ETHERNET == nw_device_info->dongle_sub_type)
        {
            IP_NETWK_IFACE pConfig;
            memset(&pConfig, 0, sizeof(IP_NETWK_IFACE));
            USBDongleCnfg_GetDialInfo(0, &(pConfig.un_cfg.usbGSM));                
            usb_cfg_dest = nw_device_info->device_info.dongle_modem_info.config.config_array;
            usb_cfg_src = &pConfig.un_cfg.usbGSM.config_array;
            while(config_count--)
            {
                if (usb_cfg_src->config_type >= USB_GSM_APN &&  usb_cfg_src->config_type <= USB_GSM_DIAL_STRING)
                {
                    *usb_cfg_dest = *usb_cfg_src;
                }
                usb_cfg_src++;
                usb_cfg_dest++;
            }
            nw_device_info->device_info.dongle_modem_info.vendor_id = f_usb_cdc_info.vendor_id;
            nw_device_info->device_info.dongle_modem_info.product_id = f_usb_cdc_info.product_id;
        }
#endif	/* ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT */	
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) */

        nw_device_info->is_active = (RUNNING == f_ip_interface.ifStatus) ? TRUE : FALSE;
    }

    return status;
}

/*==============================================================================
 * IpIfaceDiagnosticsHandler
 *
 * Provides the diagnostic information based on the diagnostic type.
 *
 * Arguments In  : diagnotic_type - The type of diagnostic parameter to get
 * Modifies      : diagnostic_parameter - The returned parameter
 * Returns       : HANDLED_OK if successful or HANDLED_ERROR if parameter could not be obtained.
 *                 NOT_HANDLED if the dianostic type is not handled.
 ******************************************************************************/
DIAG_HANDLER_STATUS IpIfaceDiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type,
        DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    STATUS status = ERROR;
    DIAG_HANDLER_STATUS diag_status = NOT_HANDLED;

    if (diagnostic_parameter)
    {
        switch(diagnostic_type)
        {
            case NW_DEV_INFO:
                status = GetNwDevInfo(&diagnostic_parameter->nw_device_info);
                diag_status = (status == OK) ? HANDLED_OK : HANDLED_ERROR;
                break;

            default:
                diag_status = NOT_HANDLED;
        }
    }

    return diag_status;
}

/*=========================================================================
 * SelectPreferredInterface
 *
 * Selects the 'preferred' interface type from those available.
 *
 * With combinations of the 4 interface types there are 16 combinations
 * to consider, but we simplify things by selecting the first we can
 * in the priority order defined by the actual values of the interface type
 * enum (lowest value is highest priority).
 *
 * Assumes no interface is currently open. Some interfaces are opened on
 * selection (these are 'always on' interfaces) others require a separate
 * 'dial' operation.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
static STATUS SelectPreferredInterface(void)
{
  USHORT if_type;
  STATUS ret = NOT_OK;   /* default */
  NW_DEV_TYPE nw_dev_type;
  OOB_CONFIG_PARAM oob_cfg_param;

  IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SelectPreferredInterface","enter"));

  for (if_type = 0; if_type < 32; ++if_type) /* break out on success */
  {
    if (f_ip_interface.ifConfigured & BIT(ip_priority_if_map_table[if_type]))
    {

      IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SelectPreferredInterface",
        "enter if_type = %d,  f_ip_interface.ifStatus = %d", if_type, f_ip_interface.ifStatus));

      switch (ip_priority_if_map_table[if_type])
      {
      case IP_IF_RS232:
        f_ip_interface.pCfg = &f_rs232_cfg;
        ret = OpenRs232(f_ip_interface.pCfg);
        if (ret == OK)
        {
          f_ip_interface.ifNum = 0;
          f_ip_interface.myIpAddress.s_addr = getMyIpAddress();
          f_ip_interface.hisIpAddress.s_addr = getHisIpAddress();
          f_ip_interface.ifStatus = RUNNING;
        }
        break;

      case IP_IF_CABLE:
        f_ip_interface.pCfg = &f_cable_modem_cfg;
        ret = OpenCableModem();
        if (ret == OK)
        {
          f_ip_interface.ifNum = 0;
          f_ip_interface.ifStatus = RUNNING;
        }
        break;

      case IP_IF_EXT_PSTN:
        f_ip_interface.pCfg = &f_ext_pstn_cfg;
        f_ip_interface.ifNum = -1;  /* Interface is NOT yet open */
        ret = OK;
        break;

      case IP_IF_INT_PSTN:
        f_ip_interface.pCfg = &f_int_pstn_cfg;
        f_ip_interface.ifNum = -1;  /* Interface is NOT yet open */
        ret = OK;
        break;
#ifndef ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT
      case IP_IF_ETHERNET_OVER_USB_CDC:
        f_ip_interface.pCfg = &f_usb_cdc_cfg;
        f_ip_interface.ifNum = -1;  /* Interface is NOT yet open */
        ret = OK;
        break;
#endif
      case IP_IF_ETHERNET:
        f_ip_interface.pCfg = &f_ethernet_cfg;
        CoreGetOOBCfgParams(&oob_cfg_param);
/* CQ 862939 - Porting USBWare MNT changes to main */
#if !defined(ENABLE_JUNGO_USB_SUPPORT)
        /* dhcp must be selected based on each interface*/
        nw_dev_type = GetNWDevTypeFromInterfaceName();
        oob_cfg_param.dhcp_enable = IsManualIPConfigured(nw_dev_type);
        ret = OpenEthernet(oob_cfg_param.dhcp_enable);
#elif defined(ENABLE_JUNGO_USB_ECM_SUPPORT)
        ret = MHCMWIF_OpenUsbEthernet(oob_cfg_param.dhcp_enable);
#endif
        if (ret == OK)
        {
          f_ip_interface.ifNum = 0;
          f_ip_interface.ifStatus = RUNNING;
        }
        break;

      default:
        ret = NOT_OK;
        break;
      }

      IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SelectPreferredInterface",
        "done if_type = %d,  f_ip_interface.ifStatus = %d", if_type, f_ip_interface.ifStatus));

      if (ret == OK)
      {
        break;              /* interface is open/selected */
      }
    }
  }

  return ret;
}

/*****************************************************************************
 *
 *  Function Name : IsManualIPConfigured
 *  Description   : This function to validate given device had set with static IP or not
 *  Input Params  : nw_dev_type is selected device type
 *
 *  Output Params : none
 *  Changes       : none
 *  Returns       : TRUE: If static IP is set else FALSE
 *
 ****************************************************************************/
static BOOLEAN IsManualIPConfigured(NW_DEV_TYPE nw_dev_type)
{
    NETWORK_PARAMETERS net_params;
    BOOLEAN status = FALSE;

    memset(&net_params,0,sizeof(NETWORK_PARAMETERS));
    GetNetworkParameters(&net_params,nw_dev_type);
    if(!strlen(net_params.stb_ip_address))
    {
        status = TRUE;
    }
    else
    {
        status = FALSE;
    }
    return status;
}

/*=========================================================================
 * IpIfaceDial
 *
 * This function is called by the HTTP task to connect a configured PSTN
 * interface.
 *
 * It checks that the interface is configured and of the correct type,
 * then calls the appropriate function to make the connection.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
STATUS IpIfaceDial(void)
{
  STATUS ret = NOT_OK;
  NU_INTERFACE_TYPE interface_type = NU_IF_TYPE_LAST_ENTRY;
  NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;

  if (f_ip_interface.ifStatus == CONFIGURED)
  {
    switch (f_ip_interface.pCfg->ifType)
    {
    case IP_IF_INT_PSTN:

#ifdef CDI
      sal_treck_register_socket_if();
#endif
      ret = ConnectIntPstn(f_ip_interface.pCfg);
      f_ip_interface.connection_speed = getModemSpeed();
      interface_type = NU_IF_TYPE_IPSTN;
      break;

    case IP_IF_EXT_PSTN:
#ifdef CDI
      sal_treck_register_socket_if();
#endif

      ret = ConnectExtPstn(f_ip_interface.pCfg);

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
      ret = MHCMWIF_OpenUsbExtPstn(f_ip_interface.pCfg);
#endif
	  interface_type = NU_IF_TYPE_EPSTN;
      break;

    case IP_IF_ETHERNET_OVER_USB_CDC:
      f_ip_interface.pCfg = &f_usb_cdc_cfg;
      ret = OK;
      break;

    default:
      SetExtendedError(FAULT_CONFIG, ERR_UNKNOWN_IF);
      break;
    }
  }
  else
  {
    if((f_ip_interface.ifStatus == RUNNING) && ((IP_IF_ETHERNET == f_ip_interface.pCfg->ifType)))
    {
        ret = OK;
    }
    else
    	{
	    SetExtendedError(FAULT_CONFIG, ERR_NOT_CONFIGURED);
    	}
  }

  if (ret == OK)
  {
    ip_status = NU_IP_EV_IPADDR_OK;
    SetExtendedError(FAULT_PPP_OPEN, NO_ERROR);
    f_ip_interface.ifNum = 0;
    f_ip_interface.myIpAddress.s_addr = getMyIpAddress();
    f_ip_interface.hisIpAddress.s_addr = getHisIpAddress();
    f_ip_interface.ifStatus = RUNNING;
  }

  /*For ethernet we have more states and we would be updating from a different place*/
  if((NU_IF_TYPE_EPSTN == interface_type) ||
      (NU_IF_TYPE_IPSTN == interface_type))
  {
     (void)NUUpdateIFIpStatus(interface_type,ip_status);
  }

  return ret;
}

STATUS IpIfaceDialEx(IP_IF_TYPE if_type)
{
    STATUS ret = NOT_OK;
    OOB_CONFIG_PARAM oob_cfg_param;
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
    UBYTE   i;
    STATUS status = NOT_OK;
    GSM_CONN_PARAM config_param;
    PNP_NETWORK_DEVICE_INFO * pnp_network_dev_info = NULL;
#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT*/

    NU_INTERFACE_TYPE interface_type = NU_IF_TYPE_LAST_ENTRY;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    PNP_DEVICE_INFO_EX pnp_dev_info;
#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
    IP_NETWK_IFACE ip_config;
#endif /* ENABLE_MULTIPLE_USB_DONGLES_SUPPORT */

    IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IpIfaceDialEx",
        "enter ifType = %d, f_ip_interface.ifStatus = %d",if_type, f_ip_interface.ifStatus));

#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
/* ULive01731433 : [MHCore] : Porting to Main : ULive01473739 : Making use of active return path for AMS.*/

/* If already some other network device is active no need to dial for new interface.
 * Make use of the existing return path.
 */
    if (f_ip_interface.ifStatus == RUNNING)
    {
        return OK;
    }
#endif


    if (f_ip_interface.ifStatus == RUNNING &&
        (IP_IF_ETHERNET != f_ip_interface.pCfg->ifType || IP_IF_ETHERNET != if_type))
    {
        CloseCurrentInterface();
    }

#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
    if((IP_IF_ETHERNET_OVER_USB_CDC == if_type) ||
       (IP_IF_ETHERNET == if_type))
    {
        memset(&ip_config, 0, sizeof(IP_NETWK_IFACE));
        /*
         * reset the global f_usb_cdc_cfg here and this will be updated with proper
         * values if ModifyConfigBasedOnAvailability() returns OK
         */
        memset(&f_usb_cdc_cfg, 0, sizeof(IP_NETWK_IFACE));
        /* Check the availability for the interface requested by client */
        ip_config.ifType = if_type;

        ret = ModifyConfigBasedOnAvailability(&ip_config);

        if((OK == ret) && (IP_IF_ETHERNET_OVER_USB_CDC == ip_config.ifType))
        {
            if_type = ip_config.ifType;
            /* CQ2323440 - Setting the interface configured as USB_CDC because the same was not set in IPIfaceConfig method */
            f_ip_interface.ifConfigured |= BIT(IP_IF_ETHERNET_OVER_USB_CDC);
            memcpy(&f_usb_cdc_cfg, &ip_config, sizeof(IP_NETWK_IFACE));
        }
    }
    ret = NOT_OK;
#endif /* ENABLE_MULTIPLE_USB_DONGLES_SUPPORT */

    switch (if_type)
    {
        case IP_IF_INT_PSTN:
#ifdef CDI
            sal_treck_register_socket_if();
#endif
            f_ip_interface.pCfg = &f_int_pstn_cfg;
            ret = ConnectIntPstn(f_ip_interface.pCfg);

            f_ip_interface.connection_speed = getModemSpeed();
            interface_type = NU_IF_TYPE_IPSTN;
            break;

        case IP_IF_EXT_PSTN:
#ifdef CDI
            sal_treck_register_socket_if();
#endif
            f_ip_interface.pCfg = &f_ext_pstn_cfg;

            ret = ConnectExtPstn(f_ip_interface.pCfg);
            interface_type = NU_IF_TYPE_EPSTN;

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
            ret = MHCMWIF_OpenUsbExtPstn(f_ip_interface.pCfg);
#endif
            break;

        case IP_IF_ETHERNET:
            if (IP_IF_ETHERNET != f_ip_interface.pCfg->ifType)
            {
                f_ip_interface.pCfg = &f_ethernet_cfg;
                CoreGetOOBCfgParams(&oob_cfg_param);
/* CQ 862939 - Porting USBWare MNT changes to main */
#if !defined(ENABLE_JUNGO_USB_SUPPORT)
                ret = OpenEthernet(oob_cfg_param.dhcp_enable);
#elif defined(ENABLE_JUNGO_USB_ECM_SUPPORT)
                ret = MHCMWIF_OpenUsbEthernet(oob_cfg_param.dhcp_enable);
#endif
            }
            /* CQ954645 - AMS Call back is not working*/
            else if (RUNNING == f_ip_interface.ifStatus)
            {
                ret = OK;
            }

            break;
        case IP_IF_ETHERNET_OVER_USB_CDC: /* CQ 1115232 - Added USB ACM device support */
            f_ip_interface.pCfg = &f_usb_cdc_cfg;
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
            /*
             * for PNP_SUB_DEV_TYPE_USB_CDC_GSM_ACM and PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ECM
             * currently support is not available. In future if the requirement comes
             * to support we need to add the corresponding code
             */
            if(OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_network_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM))
            {

                IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IpIfaceDialEx",
                    "PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM is selected"));

                for (i=0;i<MAX_USB_GSM_CONFIG_PARAMMS;i++)
                {
                    if (f_usb_cdc_cfg.un_cfg.usbGSM.config_array[i].config_type == USB_GSM_APN)
                    {
                        config_param.apn_name = (char *)(f_usb_cdc_cfg.un_cfg.usbGSM.config_array[i].config_string);
                    }
                    else if (f_usb_cdc_cfg.un_cfg.usbGSM.config_array[i].config_type == USB_GSM_USERNAME)
                    {
                        config_param.user_name  = (char *)(f_usb_cdc_cfg.un_cfg.usbGSM.config_array[i].config_string);
                    }
                    else if(f_usb_cdc_cfg.un_cfg.usbGSM.config_array[i].config_type == USB_GSM_PASSWORD)
                    {
                        config_param.password   = (char *)(f_usb_cdc_cfg.un_cfg.usbGSM.config_array[i].config_string);
                    }
                    else
                    {
                        config_param.dial_string   = (char *)(f_usb_cdc_cfg.un_cfg.usbGSM.config_array[i].config_string);
                    }
                }
                ret = MHCMWIF_OpenUSBGSMEthernet(&config_param);
            }
            else if(OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_network_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ACM))
            {
#ifdef CDI
                /* Incase of ACM device, PPP link layer is used. This is available only in TRECK.
                 * Hence TRECK SAL layer needs to be selected
                 */
                sal_treck_register_socket_if();
#endif
                ret = ConnectUsbCdcAcm(&f_usb_cdc_cfg);
                interface_type = NU_IF_TYPE_USB_CDC_ACM;
            }

            if (pnp_network_dev_info)
            {
                memcpy(f_usb_cdc_info.device_name, pnp_network_dev_info->device_name, MAX_DEVICE_NAME_LEN);
                status = CoreGetPnPDeviceInfoByName(pnp_network_dev_info->device_name, &pnp_dev_info);
                if (OK == status)
                {
                    f_usb_cdc_info.vendor_id = pnp_dev_info.device_info.usb_device_info.vendor_id;
                    f_usb_cdc_info.product_id = pnp_dev_info.device_info.usb_device_info.product_id;
                }
            }

#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT*/
        break;
        default:
            SetExtendedError(FAULT_CONFIG, ERR_UNKNOWN_IF);
            break;
    }

    if (ret == OK)
    {
        ip_status = NU_IP_EV_IPADDR_OK;
        SetExtendedError(FAULT_PPP_OPEN, NO_ERROR);
        f_ip_interface.ifNum = 0;
        f_ip_interface.myIpAddress.s_addr = getMyIpAddress();
        f_ip_interface.hisIpAddress.s_addr = getHisIpAddress();
        f_ip_interface.ifStatus = RUNNING;
    }

/*For ethernet we have more states and we would be updating from a different place*/
    if((NU_IF_TYPE_EPSTN == interface_type) ||
        (NU_IF_TYPE_IPSTN == interface_type)||
        (NU_IF_TYPE_USB_CDC_ACM == interface_type))
    {
         (void)NUUpdateIFIpStatus(interface_type,ip_status);
    }

    IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IpIfaceDialEx","exit = %d",ret));

    return ret;
}
/*=========================================================================
 * IpIfaceHangUp
 *
 * This function terminates a PPP connection using a PSTN modem.
 *
 * The call will be successful only if a PSTN modem is in use and a
 * previous call to IpIfaceDial() has been successful.
 *
 * Inputs:        none
 * Returns:       status      OK if successful, NOT_OK if failed
 * Side effects:  none
 *=======================================================================*/
STATUS IpIfaceHangUp(void)
{
  STATUS ret = NOT_OK;

  if (f_ip_interface.ifStatus != UNCONFIGURED)
  {
    switch (f_ip_interface.pCfg->ifType)
    {
    case IP_IF_EXT_PSTN:
    case IP_IF_INT_PSTN:
    case IP_IF_ETHERNET_OVER_USB_CDC:

      ret = CloseCurrentInterface();
      /* Select the preferred interface (eg. maybe Cable is now available) */
      (void) SelectPreferredInterface();
      break;

    case IP_IF_ETHERNET:
/* CQ 862939 - Porting USBWare MNT changes to main */
#if !defined(ENABLE_JUNGO_USB_SUPPORT)
#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
/* ULive01731433 : [MHCore] : Porting to Main : ULive01473739 : Making use of active return path for AMS.*/
        CloseHttpAllClientSockets();
#endif
        ret = CloseEthernet(FALSE);
#elif defined(ENABLE_JUNGO_USB_ECM_SUPPORT)
        ret = MHCMWIF_CloseUsbEthernet();
#endif
        break;
    default:
        break;
    }
  }

  return ret;
}


/*=========================================================================
 * CloseCurrentInterface
 *
 * Closes the current interface.
 *
 * Inputs:        none
 * Returns:       OK if successful,
 *                NOT_OK if closure unsuccessful
 * Side effects:  none
 *=======================================================================*/
static STATUS CloseCurrentInterface(void)
{
  STATUS ret = NOT_OK;
  NU_INTERFACE_TYPE interface_type = NU_IF_TYPE_LAST_ENTRY;
  NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
  PNP_NETWORK_DEVICE_INFO *pnp_network_dev_info = NULL;
#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT*/

  /* update netutil interface type here only
    for External PSTN & internal PSTN */
  switch (f_ip_interface.pCfg->ifType)
  {
    case IP_IF_EXT_PSTN:
        interface_type = NU_IF_TYPE_EPSTN;
        break;

    case IP_IF_INT_PSTN:
        interface_type = NU_IF_TYPE_IPSTN;
        break;

    default:
      break;
  }

  switch (f_ip_interface.pCfg->ifType)
  {
  case IP_IF_RS232:
  case IP_IF_EXT_PSTN:
  case IP_IF_INT_PSTN:
    ret = ClosePPPInterface();
    break;

  case IP_IF_CABLE:
/*TODO :- add a if type for cable ret path*/
    ret = CloseCableModem();
    break;

  case IP_IF_ETHERNET:
/* CQ 862939 - Porting USBWare MNT changes to main */
#if !defined(ENABLE_JUNGO_USB_SUPPORT)
    ret = CloseEthernet(TRUE);
#elif defined(ENABLE_JUNGO_USB_ECM_SUPPORT)
    ret = MHCMWIF_CloseUsbEthernet();
#endif
    break;
    case IP_IF_ETHERNET_OVER_USB_CDC:
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
        if(OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_network_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM))
        {
            ret = MHCMWIF_CloseUSBGSMEthernet();
        }
        else if(OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_network_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ACM))
        {
            interface_type = NU_IF_TYPE_USB_CDC_ACM;
            ret = ClosePPPInterface();
        }
        /* reset the inuse flag */
        PnPNetworkDevice_ResetIsDongleInUse();
#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT*/
    break;

  default:
        ret = NOT_OK;
    break;

  }

  if (ret == OK)
  {
    f_ip_interface.ifNum = -1;
    f_ip_interface.myIpAddress.s_addr = 0;
    f_ip_interface.hisIpAddress.s_addr = 0;
    f_ip_interface.ifStatus = CONFIGURED;
  }

  /*For ethernet we have more states and we would be updating from a different place*/
  if((NU_IF_TYPE_EPSTN == interface_type) ||
        (NU_IF_TYPE_IPSTN == interface_type)||
        (NU_IF_TYPE_USB_CDC_ACM == interface_type))
  {
   (void)NUUpdateIFIpStatus(interface_type,ip_status);
  }

  return ret;
}

/*==============================================================================
 * GetCurrNwDevType
 *
 * This function returns the currently or previously connected network device and sub type.
 *
 * Input/Output:  nw_device_type  Pointer to netork device type
 *                nw_device_dongle_sub_type Pointer to netork device sub type.
 *
 * Returns:       status OK if successful, ERROR if failed
 *============================================================================*/
static void GetCurrNwDevType(NW_DEVICE_TYPE *nw_device_type,
        NW_DEVICE_DONGLE_SUB_TYPE *nw_device_dongle_sub_type)
{
    IP_IF_TYPE ip_if_type = IP_IF_INVALID;
#ifdef ENABLE_WIFI_SUPPORT
    STATUS status = ERROR;
    BOOLEAN wifi_select_flag = FALSE;
#endif /* ENABLE_WIFI_SUPPORT */

    if(NULL != f_ip_interface.pCfg)
    {
        ip_if_type = f_ip_interface.pCfg->ifType;
    }

    *nw_device_type = NW_DEVICE_TYPE_NONE;
    *nw_device_dongle_sub_type = NW_DEVICE_DONGLE_SUB_TYPE_NONE;

    /*
     * If ip_if_type is ethernet then check the interface status also
     * If interface status is RUNNING then only update the nw_device_type
     * as ethernet else look for the next option.
     */
    if ((IP_IF_ETHERNET == ip_if_type) &&
        (f_ip_interface.ifStatus == RUNNING))
    {
        *nw_device_type = NW_DEVICE_TYPE_ETHERNET;
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
        if (USB_ETHERNET == f_ip_interface.current_interface_in_use)
        {
            *nw_device_type = NW_DEVICE_TYPE_DONGLE;
            *nw_device_dongle_sub_type = NW_DEVICE_DONGLE_SUB_TYPE_ETHERNET;
        }
        else if (USB_GSM == f_ip_interface.current_interface_in_use)
        {
            *nw_device_type = NW_DEVICE_TYPE_DONGLE;
            *nw_device_dongle_sub_type = NW_DEVICE_DONGLE_SUB_TYPE_MODEM;
        }
#ifdef ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT
        else
        {
#endif
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT */
#ifdef ENABLE_WIFI_SUPPORT
        status = WifiGetDeviceSelection(&wifi_select_flag);
        if (OK == status && wifi_select_flag == TRUE)
        {
            *nw_device_type = NW_DEVICE_TYPE_DONGLE;
            *nw_device_dongle_sub_type = NW_DEVICE_DONGLE_SUB_TYPE_WIFI;
        }
#endif /* ENABLE_WIFI_SUPPORT */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
#ifdef ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT
        }
#endif /* ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT */
#endif
    }
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
#ifndef ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT
    else if (IP_IF_ETHERNET_OVER_USB_GSM == ip_if_type)
    {
        *nw_device_type = NW_DEVICE_TYPE_DONGLE;
        *nw_device_dongle_sub_type = NW_DEVICE_DONGLE_SUB_TYPE_MODEM;
    }
#endif
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT */
}

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
/****************************************************************************
 * PnPNetworkDevice_GetSlotToUpdate
 *
 * This function is used update the PnP network devices
 *
 * Params  : [out] slot_number  - index of f_pnp_network_dev_info array
 *           [in]  update_flag  - will decide whether slot needs for update/clear
 *           [in]  sub_dev_type - This is used only for update_flag == FALSE
 *
 * Returns :       none
 ****************************************************************************/
STATUS PnPNetworkDevice_GetSlotToUpdate(UBYTE *slot_number,
                                        BOOLEAN update_flag, PNP_NW_SUB_DEV_TYPE sub_dev_type)
{
    STATUS ret_status = NOT_OK;
    UBYTE  run        = 0;

    if(TRUE == update_flag)
    {
        for(run = 0;run < MAX_NUMBER_OF_PNP_NW_DEVICES;run++)
        {
            if(PNP_SUB_DEV_TYPE_NONE == f_pnp_network_dev_info[run].sub_device_type)
            {
                *slot_number = run;
                ret_status = OK;
                break;
            }
        }
    }
    else if(FALSE == update_flag)
    {
        for(run = 0;run < MAX_NUMBER_OF_PNP_NW_DEVICES;run++)
        {
            if(sub_dev_type == f_pnp_network_dev_info[run].sub_device_type)
            {
                *slot_number = run;
                ret_status = OK;
                break;
            }
        }
    }

    return (ret_status);
}

/******************************************************************************
 *
 *  Function Name : PnPNetworkDevice_SetInfo
 *  Description   : Update pnp network device info on device plugged in
 *
 *  Input Params  : pnp_network_dev_info[IN] - PNP Network device details
 *  Output Params : none
 *  Changes       : f_pnp_network_dev_info structure
 *
 ******************************************************************************/
void PnPNetworkDevice_SetInfo(PNP_NETWORK_DEVICE_INFO pnp_network_dev_info)
{
    STATUS status = NOT_OK;
    UBYTE slot_number = 0xFF;

    status = PnPNetworkDevice_GetSlotToUpdate(&slot_number, TRUE, pnp_network_dev_info.sub_device_type);

    if(OK == status)
    {
        /* store usb info into memory */
        memset(f_pnp_network_dev_info[slot_number].device_name, 0, MAX_DEVICE_NAME_LEN);

        memcpy(&f_pnp_network_dev_info[slot_number], &pnp_network_dev_info, sizeof(PNP_NETWORK_DEVICE_INFO));

        /* This will be set to TRUE when the dongle is used to configure the Return Path */
        f_pnp_network_dev_info[slot_number].is_dongle_in_use = FALSE;

        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PnPNetworkDevice_SetInfo",
                   "devName : %s  Event: %d Device_type: %d SubDevType: %d is_device_in_use = %d",
                   f_pnp_network_dev_info[slot_number].device_name,
                   f_pnp_network_dev_info[slot_number].pnp_event,
                   f_pnp_network_dev_info[slot_number].device_type,
                   f_pnp_network_dev_info[slot_number].sub_device_type,
                   f_pnp_network_dev_info[slot_number].is_dongle_in_use));
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "PnPNetworkDevice_SetInfo no slot to update",
                   "status = %d", status));
    }
}

/******************************************************************************
 *
 *  Function Name : PnPNetworkDevice_ResetIsDongleInUse
 *  Description   : This function Resets the is_dongle_in_use flag to FALSE
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *
 ******************************************************************************/
void PnPNetworkDevice_ResetIsDongleInUse(void)
{
    UBYTE run = 0;

    for(run = 0;run < MAX_NUMBER_OF_PNP_NW_DEVICES;run++)
    {
        f_pnp_network_dev_info[run].is_dongle_in_use = FALSE;
    }
}

/******************************************************************************
 *
 *  Function Name : PnPNetworkDevice_ResetInfo
 *  Description   : Reset pnp network device info on device plugged out
 *
 *  Input Params  : pnp_network_dev_info[IN] - PNP Network device details
 *  Output Params : NONE
 *  Changes       : f_pnp_network_dev_info structure
 *
 ******************************************************************************/
void PnPNetworkDevice_ResetInfo(PNP_NW_SUB_DEV_TYPE pnp_sub_dev_type)
{
    STATUS status      = NOT_OK;
    UBYTE  slot_number = 0xFF;

    status = PnPNetworkDevice_GetSlotToUpdate(&slot_number, FALSE, pnp_sub_dev_type);

    if(OK == status)
    {
        memset(&f_pnp_network_dev_info[slot_number], 0, sizeof(PNP_NETWORK_DEVICE_INFO));
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "PnPNetworkDevice_ResetInfo didn't get slot!!!!",
                   "status = %d", status));
    }
}
/****************************************************************************
 * PnPNetworkDevice_IsThisSubTypeAvailable
 *
 * This function will  be called from CheckConfigurationRequirement to Check PnPNetworkDevice sub yype avaible
 * 
 *
 * Inputs:        sub_device_type
 * Returns:      OK if successful or NOT_OK if no Configuration exists (yet)
 * Side effects:  none
 ****************************************************************************/

static STATUS PnPNetworkDevice_IsThisSubTypeAvailable(BOOLEAN *is_device_available,
                                            PNP_NW_SUB_DEV_TYPE sub_device_type)
{
    STATUS ret_value = NOT_OK;
    UBYTE run = 0;

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PnPNetworkDevice_IsThisSubTypeAvailable",
               "sub_device_type : %d", sub_device_type));

    if(NULL != is_device_available)
    {
        *is_device_available = FALSE;

        for(run = 0;run < MAX_NUMBER_OF_PNP_NW_DEVICES;run++)
        {
            if((f_pnp_network_dev_info[run].sub_device_type == sub_device_type) &&
               (PNP_NW_DEV_PLUGGED == f_pnp_network_dev_info[run].pnp_event))
            {
                *is_device_available = TRUE;
                ret_value = OK;
                break;
            }
        }
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PnPNetworkDevice_IsThisSubTypeAvailable",
                   "is_device_available = %d",*is_device_available));
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PnPNetworkDevice_IsThisSubTypeAvailable",
                   "pnp_network_dev_info is NULL"));
    }

    TRECK_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PnPNetworkDevice_IsThisSubTypeAvailable exit",
               "ret_value : %d", ret_value));

    return ret_value;
}

/******************************************************************************
 *
 *  Function Name : PnPNetworkDevice_GetInfoBySubDevType
 *  Description   : returns pnp network device info if the pnp device
                    is plugged-in based on the sub device type which is in use.
 *
 *  Input Params  : sub_device_type - pnp nw sub device type
 *  Output Params : pnp_network_dev_info - ptr to buffer where pnp device info to
                    be copied
 *  Changes       : NONE
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS PnPNetworkDevice_GetInfoBySubDevType(PNP_NETWORK_DEVICE_INFO **pnp_network_dev_info,
                                            PNP_NW_SUB_DEV_TYPE sub_device_type)
{
    STATUS ret_value = NOT_OK;
    UBYTE run = 0;

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PnPNetworkDevice_GetInfoBySubDevType",
               "sub_device_type : %d", sub_device_type));

    if(NULL != pnp_network_dev_info)
    {
        for(run = 0;run < MAX_NUMBER_OF_PNP_NW_DEVICES;run++)
        {
            if(
#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
                (TRUE == f_pnp_network_dev_info[run].is_dongle_in_use) &&
#endif /* ENABLE_MULTIPLE_USB_DONGLES_SUPPORT */
               (f_pnp_network_dev_info[run].sub_device_type == sub_device_type) &&
               (PNP_NW_DEV_PLUGGED == f_pnp_network_dev_info[run].pnp_event))
            {
                *pnp_network_dev_info = &f_pnp_network_dev_info[run];
                ret_value = OK;
                break;
            }

            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PnPNetworkDevice_GetInfoBySubDevType",
                       "is_dongle_in_use : %d pnp_dev_status : %s, f_pnp_network_dev_info[run].sub_device_type = %d, run = %d",
                       f_pnp_network_dev_info[run].is_dongle_in_use,
                       (f_pnp_network_dev_info[run].pnp_event == PNP_NW_DEV_PLUGGED)?"PLUGGED-IN":"PLUGGED-OUT",
                       f_pnp_network_dev_info[run].sub_device_type, run));
        }
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PnPNetworkDevice_GetInfoBySubDevType",
                   "pnp_network_dev_info is NULL"));
    }

    TRECK_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PnPNetworkDevice_GetInfoBySubDevType exit",
               "ret_value : %d", ret_value));

    return ret_value;
}

/******************************************************************************
 *
 *  Function Name : PnPNetworkDevice_GetInfoByDevName
 *  Description   : returns pnp network device info if the pnp device
                    is plugged-in based on device name.
 *
 *  Input Params  : dev_name - pnp nw device name
 *  Output Params : pnp_network_dev_info - ptr to buffer where pnp device info to
                    be copied
 *  Changes       : NONE
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS PnPNetworkDevice_GetInfoByDevName(PNP_NETWORK_DEVICE_INFO **pnp_network_dev_info,
                                        UBYTE *dev_name)
{
    STATUS ret_value = NOT_OK;
    UBYTE run = 0;

    TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PnPNetworkDevice_GetInfoByDevName",
               "dev_name : %s", dev_name));

    if(NULL != pnp_network_dev_info)
    {
        for(run = 0;run < MAX_NUMBER_OF_PNP_NW_DEVICES;run++)
        {
            if((0 == strcmp((const char *)f_pnp_network_dev_info[run].device_name, (const char *)dev_name)) &&
               (PNP_NW_DEV_PLUGGED == f_pnp_network_dev_info[run].pnp_event))
            {
                *pnp_network_dev_info = &f_pnp_network_dev_info[run];
                ret_value = OK;
                break;
            }

            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PnPNetworkDevice_GetInfoByDevName",
                       "pnp_dev_status : %s, f_pnp_network_dev_info[run].device_name = %s, run = %d",
                       (f_pnp_network_dev_info[run].pnp_event == PNP_NW_DEV_PLUGGED)?"PLUGGED-IN":"PLUGGED-OUT",
                       f_pnp_network_dev_info[run].device_name, run));
        }
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PnPNetworkDevice_GetInfoByDevName",
                   "pnp_network_dev_info is NULL"));
    }

    TRECK_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PnPNetworkDevice_GetInfoByDevName exit",
               "ret_value : %d", ret_value));

    return ret_value;
}

#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || (ENABLE_JUNGO_USB_SUPPORT) || (ENABLE_WIFI_SUPPORT) */

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
/******************************************************************************
 *
 *  Function Name : GetCurrentInterfaceUsed
 *  Description   : Returns current IP interface in USE
 *
 *  Input Params  : NONE
 *  Output Params : currentInterface[OUT] - current interface to be returned
 *  Changes       : NONE
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
void GetCurrentInterfaceUsed(IP_INTERFACE_USED *currentInterface)
{
    if (currentInterface != NULL)
    {
        *currentInterface = f_ip_interface.current_interface_in_use;

        TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "GetCurrentInterfaceUsed",
                   "currentInterface Set to : %d", *currentInterface));
    }
}

/******************************************************************************
 *
 *  Function Name : SetCurrentInterfaceUsed
 *  Description   : Sets the current interface in use
 *
 *  Input Params  : currentInterface[IN] - current interface to be set
 *  Output Params : NONE
 *  Changes       : NONE
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
void SetCurrentInterfaceUsed(IP_INTERFACE_USED currentInterface)
{
    f_ip_interface.current_interface_in_use = currentInterface;

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "SetCurrentInterfaceUsed",
               "currentInterface Set to : %d", currentInterface));

}

/******************************************************************************
 *
 *  Function Name : IsEthernetInterfaceConfigured
 *  Description   : Returns TRUE/FALSE if the ETHERNET is configured/NotConfigured
 *
 *  Input Params  : NONE
 *  Output Params : NONE
 *  Changes       : NONE
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
BOOLEAN IsEthernetInterfaceConfigured(void)
{
    BOOLEAN ret_val = FALSE;

    if(f_ip_interface.ifConfigured & BIT(IP_IF_ETHERNET))
    {
        ret_val = TRUE;
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "IsEthernetInterfaceConfigured",
               "configured : %s", (ret_val == TRUE)?"TRUE":"FALSE"));

    return ret_val;
}

/******************************************************************************
 *
 *  Function Name : IpPnPNetworkDeviceConfig
 *  Description   : PnP device is plugged-in, iform shim to monitor
                    carrier-state of the device and configure the pnp device.
 *
 *  Input Params  :devInterfaceName[IN] - interface name of the device pluged-in
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS IpPnPNetworkDeviceConfig(UBYTE *devInterfaceName)
{
    STATUS ret_value = NOT_OK;

    if(devInterfaceName != NULL)
    {
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IpPnPNetworkDeviceConfig",
            "devInterfaceName : %s",devInterfaceName ));

        ret_value = OpenNetworkDevice(TRUE, devInterfaceName);
        if(ret_value == OK)
        {
            f_ip_interface.ifNum = 1; /*Zero for Ethernet and One for USB ethernet*/
            f_ip_interface.ifStatus = RUNNING;
        }
        else
        {
            f_ip_interface.ifNum = -1;
            f_ip_interface.ifStatus = CONFIGURED;
        }
    }
    else
    {
        ret_value = ILLEGAL_PARAMETER;
    }
    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "IpPnPNetworkDeviceConfig",
               "ret_value : %d", ret_value));

    return ret_value;
}

/******************************************************************************
 *
 *  Function Name : IpPnPNetworkDeviceHangUp
 *  Description   : PNP device is plugged-out inform shim to stop
                    monitoring the pnp device for carrier state and close all
                    interfaces opened before for the requested pnp device.
 *
 *  Input Params  : devInterfaceName[IN] - device interface name
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/

STATUS IpPnPNetworkDeviceHangUp(BOOLEAN stopMonitoringCarrier,UBYTE *devInterfaceName)
{
    STATUS ret_value = NOT_OK;

    if(devInterfaceName!= NULL)
    {
        /* stop monitoring PNP network device for carrier state */
        if(TRUE == stopMonitoringCarrier)
        {
#ifdef CDI
            ret_value = (STATUS)OSWDisableNetworkDeviceMonitoring((char*)devInterfaceName);
#endif
            SetPnPNetworkDeviceCarrierStatus(NW_DEV_CARRIER_NOT_DETECTED);
        }

        ret_value = CloseNetworkDevice(devInterfaceName);

        if(OK == ret_value)
        {
            f_ip_interface.ifNum = -1;
            f_ip_interface.ifStatus = CONFIGURED;
        }
    }
    else
    {
        ret_value = ILLEGAL_PARAMETER;
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "IpPnPNetworkDeviceHangUp",
               "ret_value : %d", ret_value));

    return ret_value;
}

#ifdef ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT	
/******************************************************************************
 *
 *  Function Name : UpdateUsbCdcInfo
 *  Description   : Update Product Id and Vendor Id from
 *                  Device Interface Name
 *  Input Params  : devInterfaceName[IN] - interface name of the device pluged-in
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
 
void UpdateUsbCdcInfo(UBYTE *devInterfaceName)
{
    STATUS status = NOT_OK;
    PNP_DEVICE_INFO_EX pnp_dev_info;

    status = CoreGetPnPDeviceInfoByName(devInterfaceName, &pnp_dev_info);
    
    if (OK == status)
    {
        memcpy(f_usb_cdc_info.device_name, devInterfaceName, MAX_DEVICE_NAME_LEN);
        f_usb_cdc_info.vendor_id = pnp_dev_info.device_info.usb_device_info.vendor_id;
        f_usb_cdc_info.product_id = pnp_dev_info.device_info.usb_device_info.product_id;
    }   
}

#endif /*ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT*/

#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT */

#ifdef NORTH_AMERICAN_CABLE
/**************************************************************************
  NOTE:

  The following functions provide an abstraction from the drivers and allow
  the diagnostics to obtain the network configuration. When the interface
  is configured (either DHCP or statically) the drivers call the set
  functions and keep a record of the config in the interface structure in
  this module. The diagnostics then call the Get functions when the data is
  required.
 **************************************************************************/

/*=========================================================================
 * GetIpAddress
 *
 * Gets the current IP address.
 *
 * Outputs:       diag - union containing the IP address
 * Side effects:  none
 *=======================================================================*/
void GetIpAddress(DIAGNOSTIC_PARAMETER *diag)
{
	diag->ip_address = htonl(f_ip_interface.myIpAddress.s_addr);
}
/*=========================================================================
 * GetDNSAddress
 *
 * Gets the current DNS server IP address.
 *
 * Outputs:       diag - union containing the IP address
 * Side effects:  none
 *=======================================================================*/
void GetDNSAddress(DIAGNOSTIC_PARAMETER *diag)
{
	diag->ip_address = htonl(f_ip_interface.dnsIpAddress.s_addr);
}
/*=========================================================================
 * GetDHCPAddress
 *
 * Gets the current DHCP relay IP address.
 *
 * Outputs:       diag - union containing the IP address
 * Side effects:  none
 *=======================================================================*/
void GetDHCPAddress(DIAGNOSTIC_PARAMETER *diag)
{
	diag->ip_address = htonl(f_ip_interface.dhcpIpAddress.s_addr);
}
/*=========================================================================
 * GetDefaultGW
 *
 * Gets the current default gateway IP address.
 *
 * Outputs:       diag - union containing the IP address
 * Side effects:  none
 *=======================================================================*/
void GetDefaultGW(DIAGNOSTIC_PARAMETER *diag)
{
	diag->ip_address = htonl(f_ip_interface.defaultGWIpAddress.s_addr);
}
/*=========================================================================
 * GetNetMask
 *
 * Gets the current sub network mask.
 *
 * Outputs:       diag - union containing the IP address
 * Side effects:  none
 *=======================================================================*/
void GetNetMask(DIAGNOSTIC_PARAMETER *diag)
{
	diag->ip_address = htonl(f_ip_interface.netMask.s_addr);
}
/*=========================================================================
 * GetMacAddress
 *
 * Gets the MAC address.
 *
 * Outputs:       diag - union containing the MAC address
 * Side effects:  none
 *=======================================================================*/
void GetMacAddress(DIAGNOSTIC_PARAMETER *diag)
{
	memcpy(diag->mac_address, f_ip_interface.mac_address, 6);
}
/*=========================================================================
 * GetCMacAddress
 *
 * Gets the CMAC address - This is the mac address of the DOCSIS rf i/f
 *
 * Outputs:       diag - union containing the MAC address
 * Side effects:  none
 *=======================================================================*/
void GetCMacAddress(DIAGNOSTIC_PARAMETER *diag)
{
	memcpy(diag->mac_address, f_ip_interface.cmac_address, 6);
}
/*=========================================================================
 * GetExtMacAddress
 *
 * Gets the external MAC address - Ethernet for UEC
 *
 * Outputs:       diag - union containing the MAC address
 * Side effects:  none
 *=======================================================================*/
void GetExtMacAddress(DIAGNOSTIC_PARAMETER *diag)
{
	memcpy(diag->mac_address, f_ip_interface.ext_mac_address, 6);
}
/*=========================================================================
 * GetCMStatus
 *
 * Gets the Cable modems status.
 *
 * Outputs:       diag - union that contains the Cable modem status
 * Side effects:  none
 *=======================================================================*/
void GetCMStatus(DIAGNOSTIC_PARAMETER *diag)
{
	diag->docsis_cm_status = f_ip_interface.cm_status;
}
/*=========================================================================
 * SetIpAddress
 *
 * Sets the current IP address - called by the driver when DHCP completes
 *
 * Inputs :		  the configured Ip address
 * Outputs:       none
 * Side effects:  none
 *=======================================================================*/
void SetIpAddress(ULONG ip_address)
{
	f_ip_interface.myIpAddress.s_addr = ip_address;
}
/*=========================================================================
 * SetDNSAddress
 *
 * Gets the current IP address.
 *
 * Inputs :		  Address of the first DNS server
 * Outputs:       none
 * Side effects:  none
 *=======================================================================*/
void SetDNSAddress(ULONG ipAddress)
{
	f_ip_interface.dnsIpAddress.s_addr = ipAddress;
}
/*=========================================================================
 * SetDHCPAddress
 *
 * Sets the current IP address
 *
 * Inputs :		  The configured DHCP relay Ip address
 * Outputs:       none
 * Side effects:  none
 *=======================================================================*/
void SetDHCPAddress(ULONG ipAddress)
{
	f_ip_interface.dhcpIpAddress.s_addr = ipAddress;
}
/*=========================================================================
 * SetDefaultGW
 *
 * Sets the default gateway address IP address.
 *
 * Inputs :		  The IP address of the default gateway
 * Outputs:       diag - union containing the IP address
 * Side effects:  none
 *=======================================================================*/
void SetDefaultGW(ULONG ipAddress)
{
	f_ip_interface.defaultGWIpAddress.s_addr = ipAddress;
}
/*=========================================================================
 * SetNetMask
 *
 * Gets the current sub net mask address.
 *
 * Inputs :		  The sub network mask
 * Outputs:       none
 * Side effects:  none
 *=======================================================================*/
void SetNetMask(ULONG ipAddress)
{
	f_ip_interface.netMask.s_addr = ipAddress;
}
/*=========================================================================
 * SetMacAddress
 *
 * Gets the MAC address.
 *
 * Inputs :		  The hardware address of the set top box
 * Outputs:       none
 * Side effects:  none
 *=======================================================================*/
void SetMacAddress(UBYTE *mac_address)
{
	memcpy(f_ip_interface.mac_address, mac_address, 6);
}
/*=========================================================================
 * SetMacAddress
 *
 * Gets the MAC address.
 *
 * Inputs :		  The hardware address of the DOCSIS RF interface
 * Outputs:       diag - union containing the MAC address
 * Side effects:  none
 *=======================================================================*/
void SetCMacAddress(UBYTE *mac_address)
{
	memcpy(f_ip_interface.cmac_address, mac_address, 6);
}
/*=========================================================================
 * SetMacAddress
 *
 * Gets the MAC address.
 *
 * Inputs :		  The hardware address of the CPE interface
 * Outputs:       diag - union containing the MAC address
 * Side effects:  none
 *=======================================================================*/
void SetExtMacAddress(UBYTE *mac_address)
{
	memcpy(f_ip_interface.ext_mac_address, mac_address, 6);
}
/*=========================================================================
 * SetCmStatus
 *
 * Gets the Cable modems status.
 *
 * Inputs:        The current cable modem status
 * Side effects:  none
 *=======================================================================*/
void SetCmStatus(CABLE_MODEM_STATUS status)
{
    PL_OFS_COMM_LINK_STATUS app_payload;

    f_ip_interface.cm_status = status;

    /* now inform the application of the cable modem status */

    if (status == REGISTERED)
    {
        app_payload.conx_state = MODEM_IS_CONNECTED;
    }
    else
    {
        app_payload.conx_state = MODEM_NOT_CONNECTED;
    }

    OSQEasyPostDlyLoop(&app_payload, sizeof(app_payload), APP_EV_QUEUE, IP_TASK, APP_TASK, EV_OFS_COMM_LINK_STATUS, API_WAIT_TICKS, API_TRY_TIMES);

}

#endif

